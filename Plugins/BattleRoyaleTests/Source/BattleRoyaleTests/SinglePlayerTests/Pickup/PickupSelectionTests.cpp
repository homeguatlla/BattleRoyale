#include "CoreMinimal.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Character/Components/InventoryComponent.h"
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

#if WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

// The server selects the pickable the player is looking at, within reach and in sight.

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

	struct FPickupSelectionTestScene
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

		const UObject* GetSelected() const
		{
			return Character->GetPickupSelectorComponent()->GetSelectedPickableObject().GetObject();
		}

		bool IsSelected(int index) const
		{
			return Pickables[index].IsValid() && GetSelected() == Pickables[index].Get();
		}
	};

	using FPickupSelectionTestStep = TFunction<void(FPickupSelectionTestScene&)>;

	// Runs the steps in order, giving the selection time to update after each one.
	bool PickupSelectionTestRun(FAutomationTestBase* test, const TArray<FPickupSelectionTestStep>& steps)
	{
		auto* world = AutomationOpenMap(PICKUP_SELECTION_TEST_MAP, true) ? GetAnyGameWorld() : nullptr;
		auto* character = world ? Cast<ACharacterBase>(UGameplayStatics::GetPlayerCharacter(world, 0)) : nullptr;
		if (!test->TestNotNull(TEXT("Player character"), character) || !test->TestNotNull(TEXT("Controller"), character->GetController()))
			return false;

		character->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		character->SetActorLocation(PICKUP_SELECTION_TEST_LOCATION, false, nullptr, ETeleportType::TeleportPhysics);

		auto scene = MakeShared<FPickupSelectionTestScene>();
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_PickableWithinReach_Then_ItCanBeSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_PickableWithinReach_Then_ItCanBeSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_PickableWithinReach_Then_ItCanBeSelected::RunTest(const FString& Parameters)
{
	return PickupSelectionTestRun(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH); },
		[this](auto& scene) { TestTrue(TEXT("Pickable selected"), scene.IsSelected(0)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_PickableBeyondReach_Then_NotSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_PickableBeyondReach_Then_NotSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_PickableBeyondReach_Then_NotSelected::RunTest(const FString& Parameters)
{
	return PickupSelectionTestRun(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH); },
		[this](auto& scene)
		{
			TestTrue(TEXT("Selected within reach"), scene.IsSelected(0));
			if (scene.Pickables[0].IsValid())
				scene.PlacePickable(scene.Pickables[0].Get(), scene.GetPointAt(0.0, 0.0, PICKUP_SELECTION_TEST_OUT_OF_REACH));
		},
		[this](auto& scene) { TestNull(TEXT("Selected beyond reach"), scene.GetSelected()); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_SeveralPickablesInReach_Then_TheOneLookedAtIsSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_SeveralPickablesInReach_Then_TheOneLookedAtIsSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_SeveralPickablesInReach_Then_TheOneLookedAtIsSelected::RunTest(const FString& Parameters)
{
	return PickupSelectionTestRun(this, {
		[](auto& scene)
		{
			// The closest one is not the one looked at.
			scene.AddPickable(20.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(-20.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH * 0.5);
			scene.Look(20.0, 0.0);
		},
		[this](auto& scene)
		{
			TestTrue(TEXT("Right one selected"), scene.IsSelected(0));
			scene.Look(-20.0, 0.0);
		},
		[this](auto& scene) { TestTrue(TEXT("Left one selected"), scene.IsSelected(1)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_LookingDownAtPickable_Then_CameraPitchCounts,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_LookingDownAtPickable_Then_CameraPitchCounts",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_LookingDownAtPickable_Then_CameraPitchCounts::RunTest(const FString& Parameters)
{
	return PickupSelectionTestRun(this, {
		[](auto& scene)
		{
			scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(0.0, -50.0, PICKUP_SELECTION_TEST_IN_REACH);
		},
		[this](auto& scene)
		{
			TestTrue(TEXT("Front one selected"), scene.IsSelected(0));
			scene.Look(0.0, -50.0);
		},
		[this](auto& scene) { TestTrue(TEXT("Low one selected"), scene.IsSelected(1)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_TwoPickablesAlmostEquallyCentered_Then_SelectionDoesNotFlicker,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_TwoPickablesAlmostEquallyCentered_Then_SelectionDoesNotFlicker",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_TwoPickablesAlmostEquallyCentered_Then_SelectionDoesNotFlicker::RunTest(const FString& Parameters)
{
	return PickupSelectionTestRun(this, {
		[](auto& scene)
		{
			scene.AddPickable(10.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(-10.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.Look(10.0, 0.0);
		},
		[this](auto& scene)
		{
			TestTrue(TEXT("Right one selected"), scene.IsSelected(0));
			// The left one is now barely closer to the center (9 degrees against 11).
			scene.Look(-1.0, 0.0);
		},
		[this](auto& scene)
		{
			TestTrue(TEXT("Right one still selected"), scene.IsSelected(0));
			scene.Look(-10.0, 0.0);
		},
		[this](auto& scene) { TestTrue(TEXT("Left one selected when clearly looked at"), scene.IsSelected(1)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_WallBetweenPlayerAndPickable_Then_NotSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_WallBetweenPlayerAndPickable_Then_NotSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_WallBetweenPlayerAndPickable_Then_NotSelected::RunTest(const FString& Parameters)
{
	return PickupSelectionTestRun(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH); },
		[this](auto& scene)
		{
			TestTrue(TEXT("Selected without wall"), scene.IsSelected(0));
			// The cube is 100 cm wide: a thin wall half way to the pickable.
			const FTransform transform(FRotator::ZeroRotator, scene.GetPointAt(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH * 0.5), FVector(0.1, 5.0, 5.0));
			auto* wall = scene.Character->GetWorld()->template SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), transform);
			wall->SetMobility(EComponentMobility::Movable);
			wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, PICKUP_SELECTION_TEST_WALL_MESH));
			wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
			wall->FinishSpawning(transform);
		},
		[this](auto& scene) { TestNull(TEXT("Selected behind the wall"), scene.GetSelected()); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_PickableInReachButNotLookedAt_Then_NotSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_PickableInReachButNotLookedAt_Then_NotSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_PickableInReachButNotLookedAt_Then_NotSelected::RunTest(const FString& Parameters)
{
	return PickupSelectionTestRun(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH); },
		[this](auto& scene)
		{
			TestTrue(TEXT("Selected when looked at"), scene.IsSelected(0));
			scene.Look(180.0, 0.0);
		},
		[this](auto& scene) { TestNull(TEXT("Selected behind the player"), scene.GetSelected()); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_SelectedPickableIsPickedUp_Then_NextOneIsSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_SelectedPickableIsPickedUp_Then_NextOneIsSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_SelectedPickableIsPickedUp_Then_NextOneIsSelected::RunTest(const FString& Parameters)
{
	return PickupSelectionTestRun(this, {
		[](auto& scene)
		{
			scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(15.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
		},
		[this](auto& scene)
		{
			if (!TestTrue(TEXT("First one selected"), scene.IsSelected(0)))
				return;
			auto* inventory = scene.Character->template FindComponentByClass<UInventoryComponent>();
			TestTrue(TEXT("First one picked up"), inventory && inventory->PickupObjectServer(scene.Character->GetPickupSelectorComponent()->GetSelectedPickableObject()));
		},
		[this](auto& scene) { TestTrue(TEXT("Next one selected"), scene.IsSelected(1)); }
	});
}

#endif
#endif
