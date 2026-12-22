#include "CoreMinimal.h"
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"
#include "BattleRoyaleTests/TestUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Rendering/SkeletalMeshRenderData.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

// Every pickable blueprint falls to the ground when it is dropped, and can be picked up where it lands.

namespace
{
	const auto PICKABLE_DROP_TEST_MAP = TEXT("/Game/Maps/SampleTest.SampleTest");
	const auto PICKABLE_DROP_TEST_FLOOR_MESH = TEXT("/Engine/BasicShapes/Cube.Cube");
	// The test floor is far above the map, so nothing else is in the way.
	constexpr double PICKABLE_DROP_TEST_FLOOR_TOP = 20000.0;
	constexpr double PICKABLE_DROP_TEST_FALL_HEIGHT = 300.0;
	constexpr double PICKABLE_DROP_TEST_SEPARATION = 500.0;
	// Highest center of a landed object over the floor.
	constexpr double PICKABLE_DROP_TEST_LANDED_HEIGHT = 60.0;
	constexpr float PICKABLE_DROP_TEST_LANDING_SECONDS = 3.0f;
	constexpr double PICKABLE_DROP_TEST_BOUNDS_TOLERANCE = 1.0;

	const TArray<FString> PICKABLE_DROP_TEST_CLASSES = {
		TEXT("/Game/Core/Blueprints/Weapons/Ammo/BP_LightAmmo.BP_LightAmmo_C"),
		TEXT("/Game/Core/Blueprints/Weapons/Ammo/BP_HeavyAmmo.BP_HeavyAmmo_C"),
		TEXT("/Game/Core/Blueprints/Pickups/BP_EnergyCell.BP_EnergyCell_C"),
		TEXT("/Game/Core/Blueprints/Weapons/AssaultRifle/BP_AssaultRifle.BP_AssaultRifle_C"),
		TEXT("/Game/Core/Blueprints/Weapons/GrenadeLauncher/BP_GrenadeLauncher.BP_GrenadeLauncher_C")
	};

	UWorld* PickableDropTestOpenMap()
	{
		return AutomationOpenMap(PICKABLE_DROP_TEST_MAP, true) ? GetAnyGameWorld() : nullptr;
	}

	void PickableDropTestSpawnFloor(UWorld* world)
	{
		// The cube is 100 cm wide and its pivot is in the center.
		const FTransform transform(FRotator::ZeroRotator, FVector(0.0, 0.0, PICKABLE_DROP_TEST_FLOOR_TOP - 50.0), FVector(100.0, 100.0, 1.0));
		auto* floor = world->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), transform);
		floor->SetMobility(EComponentMobility::Movable);
		floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, PICKABLE_DROP_TEST_FLOOR_MESH));
		floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		floor->FinishSpawning(transform);
	}

	// Same steps as UInventoryComponent::DropItem.
	APickableObjectBase* PickableDropTestDrop(UWorld* world, const FString& classPath, int index)
	{
		auto* pickableClass = LoadClass<APickableObjectBase>(nullptr, *classPath);
		if (!pickableClass)
			return nullptr;

		auto* pickable = world->SpawnActorDeferred<APickableObjectBase>(pickableClass, FTransform(), nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		pickable->SetActorLocation(FVector(index * PICKABLE_DROP_TEST_SEPARATION, 0.0,
			PICKABLE_DROP_TEST_FLOOR_TOP + PICKABLE_DROP_TEST_FALL_HEIGHT));
		pickable->OnDropped();
		pickable->FinishSpawning(FTransform());
		return pickable;
	}

	bool PickableDropTestHasLanded(const APickableObjectBase* pickable)
	{
		const auto height = pickable->GetMesh()->Bounds.Origin.Z - PICKABLE_DROP_TEST_FLOOR_TOP;
		return height > 0.0 && height < PICKABLE_DROP_TEST_LANDED_HEIGHT;
	}

	// Drops all the pickables and calls onLanded with each one once they have had time to land.
	bool PickableDropTestCheckLanded(FAutomationTestBase* test, TFunction<void(const APickableObjectBase*)> onLanded)
	{
		auto* world = PickableDropTestOpenMap();
		if (!test->TestNotNull(TEXT("World"), world))
			return false;

		PickableDropTestSpawnFloor(world);
		TArray<TWeakObjectPtr<APickableObjectBase>> pickables;
		for (auto i = 0; i < PICKABLE_DROP_TEST_CLASSES.Num(); ++i)
		{
			auto* pickable = PickableDropTestDrop(world, PICKABLE_DROP_TEST_CLASSES[i], i);
			if (!test->TestNotNull(*PICKABLE_DROP_TEST_CLASSES[i], pickable))
				return false;
			pickables.Add(MakeWeakObjectPtr(pickable));
		}

		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKABLE_DROP_TEST_LANDING_SECONDS));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([test, pickables, onLanded]()
		{
			for (const auto& pickable : pickables)
			{
				if (test->TestTrue(TEXT("Pickable still exists"), pickable.IsValid()))
					onLanded(pickable.Get());
			}
			return true;
		}));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableDropTest_When_PickableDropped_Then_MeshSimulatesPhysics,
	"BattleRoyale.SinglePlayer.Pickup.Drop.When_PickableDropped_Then_MeshSimulatesPhysics",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableDropTest_When_PickableDropped_Then_MeshSimulatesPhysics::RunTest(const FString& Parameters)
{
	auto* world = PickableDropTestOpenMap();
	if (!TestNotNull(TEXT("World"), world))
		return false;

	for (auto i = 0; i < PICKABLE_DROP_TEST_CLASSES.Num(); ++i)
	{
		const auto* pickable = PickableDropTestDrop(world, PICKABLE_DROP_TEST_CLASSES[i], i);
		if (TestNotNull(*PICKABLE_DROP_TEST_CLASSES[i], pickable))
			TestTrue(*FString::Printf(TEXT("%s simulates physics"), *pickable->GetName()), pickable->GetMesh()->IsSimulatingPhysics());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableDropTest_When_PickableDropped_Then_ItFallsToTheGround,
	"BattleRoyale.SinglePlayer.Pickup.Drop.When_PickableDropped_Then_ItFallsToTheGround",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableDropTest_When_PickableDropped_Then_ItFallsToTheGround::RunTest(const FString& Parameters)
{
	return PickableDropTestCheckLanded(this, [this](const APickableObjectBase* pickable)
	{
		TestTrue(*FString::Printf(TEXT("%s is on the ground (height %.1f)"), *pickable->GetName(),
			pickable->GetMesh()->Bounds.Origin.Z - PICKABLE_DROP_TEST_FLOOR_TOP), PickableDropTestHasLanded(pickable));
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableDropTest_When_DroppedObjectLanded_Then_DetectionAreaIsWithIt,
	"BattleRoyale.SinglePlayer.Pickup.Drop.When_DroppedObjectLanded_Then_DetectionAreaIsWithIt",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableDropTest_When_DroppedObjectLanded_Then_DetectionAreaIsWithIt::RunTest(const FString& Parameters)
{
	return PickableDropTestCheckLanded(this, [this](const APickableObjectBase* pickable)
	{
		const auto* area = pickable->FindComponentByClass<USphereComponent>();
		if (!TestNotNull(TEXT("Detection area"), area))
			return;

		TestTrue(*FString::Printf(TEXT("%s has landed"), *pickable->GetName()), PickableDropTestHasLanded(pickable));
		TestTrue(*FString::Printf(TEXT("%s detection area is enabled"), *pickable->GetName()), area->IsQueryCollisionEnabled());
		const auto distance = FVector::Dist(area->GetComponentLocation(), pickable->GetMesh()->Bounds.Origin);
		TestTrue(*FString::Printf(TEXT("%s is inside its detection area (distance %.1f, radius %.1f)"), *pickable->GetName(),
			distance, area->GetScaledSphereRadius()), distance < area->GetScaledSphereRadius());
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableDropTest_When_PickableCreated_Then_MovementIsReplicated,
	"BattleRoyale.SinglePlayer.Pickup.Drop.When_PickableCreated_Then_MovementIsReplicated",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableDropTest_When_PickableCreated_Then_MovementIsReplicated::RunTest(const FString& Parameters)
{
	for (const auto& classPath : PICKABLE_DROP_TEST_CLASSES)
	{
		const auto* pickableClass = LoadClass<APickableObjectBase>(nullptr, *classPath);
		if (TestNotNull(*classPath, pickableClass))
			TestTrue(*FString::Printf(TEXT("%s replicates its movement"), *pickableClass->GetName()),
				pickableClass->GetDefaultObject<APickableObjectBase>()->IsReplicatingMovement());
	}
	return true;
}

// The pickup brackets and the physics rely on the mesh bounds: they must match what is drawn.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableDropTest_When_PickableHasMesh_Then_BoundsMatchItsVertices,
	"BattleRoyale.SinglePlayer.Pickup.Drop.When_PickableHasMesh_Then_BoundsMatchItsVertices",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableDropTest_When_PickableHasMesh_Then_BoundsMatchItsVertices::RunTest(const FString& Parameters)
{
	for (const auto& classPath : PICKABLE_DROP_TEST_CLASSES)
	{
		const auto* pickableClass = LoadClass<APickableObjectBase>(nullptr, *classPath);
		if (!TestNotNull(*classPath, pickableClass))
			continue;

		const auto* mesh = pickableClass->GetDefaultObject<APickableObjectBase>()->GetMesh()->GetSkeletalMeshAsset();
		const auto* renderData = mesh ? mesh->GetResourceForRendering() : nullptr;
		if (!TestTrue(*FString::Printf(TEXT("%s has a mesh to draw"), *pickableClass->GetName()), renderData && renderData->LODRenderData.Num() > 0))
			continue;

		FBox verticesBox(ForceInit);
		const auto& positions = renderData->LODRenderData[0].StaticVertexBuffers.PositionVertexBuffer;
		for (uint32 i = 0; i < positions.GetNumVertices(); ++i)
			verticesBox += FVector(positions.VertexPosition(i));

		const auto bounds = mesh->GetImportedBounds();
		TestEqual(*FString::Printf(TEXT("%s bounds center"), *pickableClass->GetName()), bounds.Origin, verticesBox.GetCenter(), PICKABLE_DROP_TEST_BOUNDS_TOLERANCE);
		TestEqual(*FString::Printf(TEXT("%s bounds half size"), *pickableClass->GetName()), bounds.BoxExtent, verticesBox.GetExtent(), PICKABLE_DROP_TEST_BOUNDS_TOLERANCE);
	}
	return true;
}

#endif
#endif
