#pragma once

// Helpers shared by the pickup detection tests. Include it inside the WITH_DEV_AUTOMATION_TESTS block.

#include "CoreMinimal.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Character/Components/PickupSelectorComponent.h"
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"
#include "BattleRoyaleTests/TestUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
	const auto PICKUP_SELECTION_TEST_MAP = TEXT("/Game/Maps/SampleTest.SampleTest");
	const auto PICKUP_SELECTION_TEST_WALL_MESH = TEXT("/Engine/BasicShapes/Cube.Cube");
	const auto PICKUP_SELECTION_TEST_PICKABLE = TEXT("/Game/Core/Blueprints/Weapons/Ammo/BP_LightAmmo.BP_LightAmmo_C");
	// Far above the map, so nothing else is in the way.
	const FVector PICKUP_SELECTION_TEST_LOCATION(0.0, 0.0, 20000.0);
	constexpr float PICKUP_SELECTION_TEST_STEP_SECONDS = 0.3f;
	constexpr double PICKUP_SELECTION_TEST_IN_REACH = 250.0;
	constexpr double PICKUP_SELECTION_TEST_OUT_OF_REACH = 400.0;

	struct FPickupTestScene
	{
		TWeakObjectPtr<ACharacterBase> Character;
		TArray<TWeakObjectPtr<APickableObjectBase>> Pickables;

		// Location seen from the eyes in that direction.
		FVector GetPointAt(double yaw, double pitch, double distance) const
		{
			return Character->GetPawnViewLocation() + FRotator(pitch, yaw, 0.0).Vector() * distance;
		}

		void Look(double yaw, double pitch) const
		{
			Character->GetController()->SetControlRotation(FRotator(pitch, yaw, 0.0));
		}

		void PlacePickable(APickableObjectBase* pickable, const FVector& center) const
		{
			const auto offset = pickable->GetMesh()->Bounds.Origin - pickable->GetActorLocation();
			pickable->SetActorLocation(center - offset, false, nullptr, ETeleportType::TeleportPhysics);
		}

		// Dropped as in the game, but it floats in place.
		void AddPickable(double yaw, double pitch, double distance)
		{
			auto* pickableClass = LoadClass<APickableObjectBase>(nullptr, PICKUP_SELECTION_TEST_PICKABLE);
			const auto center = GetPointAt(yaw, pitch, distance);
			auto* pickable = pickableClass ? Character->GetWorld()->SpawnActor<APickableObjectBase>(pickableClass, FTransform(center)) : nullptr;
			if (pickable)
			{
				pickable->OnDropped();
				pickable->GetMesh()->SetEnableGravity(false);
				PlacePickable(pickable, center);
			}
			Pickables.Add(MakeWeakObjectPtr(pickable));
		}

		// A thin wall across that direction.
		void AddWall(double yaw, double pitch, double distance) const
		{
			// The cube is 100 cm wide.
			const FTransform transform(FRotator(pitch, yaw, 0.0), GetPointAt(yaw, pitch, distance), FVector(0.1, 5.0, 5.0));
			auto* wall = Character->GetWorld()->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), transform);
			wall->SetMobility(EComponentMobility::Movable);
			wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, PICKUP_SELECTION_TEST_WALL_MESH));
			wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			wall->FinishSpawning(transform);
		}

		const UObject* GetSelected() const
		{
			return Character->GetPickupSelectorComponent()->GetSelectedPickableObject().GetObject();
		}

		bool IsSelected(int index) const
		{
			return Pickables[index].IsValid() && GetSelected() == Pickables[index].Get();
		}
	};

	using FPickupTestStep = TFunction<void(FPickupTestScene&)>;

	// Runs the steps in order, giving the selection time to update after each one.
	bool PickupTestRunSteps(FAutomationTestBase* test, const TArray<FPickupTestStep>& steps)
	{
		auto* world = AutomationOpenMap(PICKUP_SELECTION_TEST_MAP, true) ? GetAnyGameWorld() : nullptr;
		auto* character = world ? Cast<ACharacterBase>(UGameplayStatics::GetPlayerCharacter(world, 0)) : nullptr;
		if (!test->TestNotNull(TEXT("Player character"), character) || !test->TestNotNull(TEXT("Controller"), character->GetController()))
			return false;

		character->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		character->SetActorLocation(PICKUP_SELECTION_TEST_LOCATION, false, nullptr, ETeleportType::TeleportPhysics);

		auto scene = MakeShared<FPickupTestScene>();
		scene->Character = MakeWeakObjectPtr(character);
		scene->Look(0.0, 0.0);
		for (const auto& step : steps)
		{
			ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([test, scene, step]()
			{
				if (test->TestTrue(TEXT("Character still valid"), scene->Character.IsValid()))
					step(*scene);
				return true;
			}));
			ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKUP_SELECTION_TEST_STEP_SECONDS));
		}
		return true;
	}
}
