#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "BattleRoyale/core/Attributes/AttributeSetHealth.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"
#include "BattleRoyale/core/Utils/UtilsLibrary.h"
#include "BattleRoyaleTests/TestUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

// Dropped pickables are loot, not obstacles: shots, explosions and characters go through them without moving them.

namespace
{
	const auto PICKABLE_SHOT_TEST_MAP = TEXT("/Game/Maps/SampleTest.SampleTest");
	const auto PICKABLE_SHOT_TEST_FLOOR_MESH = TEXT("/Engine/BasicShapes/Cube.Cube");
	const auto PICKABLE_SHOT_TEST_GRENADE = TEXT("/Game/Core/Blueprints/Weapons/Projectiles/BP_GrenadeLauncherProjectile.BP_GrenadeLauncherProjectile_C");
	const auto PICKABLE_SHOT_TEST_BULLET = TEXT("/Game/Core/Blueprints/Weapons/Projectiles/BP_AssaultRifleBullet.BP_AssaultRifleBullet_C");
	// Far above the map, so nothing else is in the way.
	constexpr double PICKABLE_SHOT_TEST_HEIGHT = 20000.0;
	constexpr double PICKABLE_SHOT_TEST_SEPARATION = 400.0;
	// The projectiles start this far from the object.
	constexpr double PICKABLE_SHOT_TEST_SHOT_DISTANCE = 100.0;
	constexpr double PICKABLE_SHOT_TEST_MOVE_TOLERANCE = 2.0;
	constexpr float PICKABLE_SHOT_TEST_SHOT_SECONDS = 0.5f;
	// The grenade launcher keeps settling for a while after it lands.
	constexpr float PICKABLE_SHOT_TEST_LANDING_SECONDS = 5.0f;
	constexpr double PICKABLE_SHOT_TEST_WALK_TIMEOUT = 10.0;
	constexpr double PICKABLE_SHOT_TEST_EXPLOSION_DISTANCE = 120.0;
	constexpr float PICKABLE_SHOT_TEST_EXPLOSION_RADIUS = 300.0f;

	const TArray<FString> PICKABLE_SHOT_TEST_CLASSES = {
		TEXT("/Game/Core/Blueprints/Weapons/Ammo/BP_LightAmmo.BP_LightAmmo_C"),
		TEXT("/Game/Core/Blueprints/Weapons/Ammo/BP_HeavyAmmo.BP_HeavyAmmo_C"),
		TEXT("/Game/Core/Blueprints/Pickups/BP_EnergyCell.BP_EnergyCell_C"),
		TEXT("/Game/Core/Blueprints/Weapons/AssaultRifle/BP_AssaultRifle.BP_AssaultRifle_C"),
		TEXT("/Game/Core/Blueprints/Weapons/GrenadeLauncher/BP_GrenadeLauncher.BP_GrenadeLauncher_C")
	};

	struct FPickableShotTestShot
	{
		TWeakObjectPtr<APickableObjectBase> Pickable;
		TWeakObjectPtr<AActor> Projectile;
		FVector PickableStart = FVector::ZeroVector;
		FString Name;
	};

	ACharacterBase* PickableShotTestOpenMapAndGetCharacter()
	{
		auto* world = AutomationOpenMap(PICKABLE_SHOT_TEST_MAP, true) ? GetAnyGameWorld() : nullptr;
		return world ? Cast<ACharacterBase>(UGameplayStatics::GetPlayerCharacter(world, 0)) : nullptr;
	}

	// Dropped as in the game, with the center of its mesh on the location.
	APickableObjectBase* PickableShotTestDrop(UWorld* world, const FString& classPath, const FVector& center, bool isFloating)
	{
		auto* pickableClass = LoadClass<APickableObjectBase>(nullptr, *classPath);
		auto* pickable = pickableClass ? world->SpawnActor<APickableObjectBase>(pickableClass, FTransform(center)) : nullptr;
		if (!pickable)
			return nullptr;

		const auto bounds = pickable->GetMesh()->CalcBounds(pickable->GetMesh()->GetComponentTransform());
		pickable->SetActorLocation(center + center - bounds.Origin);
		pickable->OnDropped();
		if (isFloating)
			pickable->GetMesh()->SetEnableGravity(false);
		return pickable;
	}

	// Fires both projectiles at floating dropped pickables and calls onShot for each one afterwards.
	bool PickableShotTestFire(FAutomationTestBase* test, TFunction<void(const FPickableShotTestShot&)> onShot)
	{
		auto* character = PickableShotTestOpenMapAndGetCharacter();
		if (!test->TestNotNull(TEXT("Player character"), character))
			return false;

		auto* world = character->GetWorld();
		TArray<FPickableShotTestShot> shots;
		for (const auto* projectilePath : { PICKABLE_SHOT_TEST_BULLET, PICKABLE_SHOT_TEST_GRENADE })
		{
			auto* projectileClass = LoadClass<AActor>(nullptr, projectilePath);
			if (!test->TestNotNull(projectilePath, projectileClass))
				return false;

			for (const auto& classPath : PICKABLE_SHOT_TEST_CLASSES)
			{
				const FVector center(shots.Num() * PICKABLE_SHOT_TEST_SEPARATION, 0.0, PICKABLE_SHOT_TEST_HEIGHT);
				auto* pickable = PickableShotTestDrop(world, classPath, center, true);
				if (!test->TestNotNull(*classPath, pickable))
					return false;

				FActorSpawnParameters spawnParameters;
				spawnParameters.Instigator = character;
				spawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				// Along Y, towards the pickable.
				auto* projectile = world->SpawnActor<AActor>(projectileClass, center - FVector(0.0, PICKABLE_SHOT_TEST_SHOT_DISTANCE, 0.0),
					FRotator(0.0, 90.0, 0.0), spawnParameters);
				if (!test->TestNotNull(TEXT("Projectile"), projectile))
					return false;

				FPickableShotTestShot shot;
				shot.Pickable = MakeWeakObjectPtr(pickable);
				shot.Projectile = MakeWeakObjectPtr(projectile);
				shot.PickableStart = pickable->GetActorLocation();
				shot.Name = pickable->GetName() + TEXT(" shot by ") + projectileClass->GetName();
				shots.Add(shot);
			}
		}

		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKABLE_SHOT_TEST_SHOT_SECONDS));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([test, shots, onShot]()
		{
			for (const auto& shot : shots)
			{
				if (test->TestTrue(*FString::Printf(TEXT("%s still exists"), *shot.Name), shot.Pickable.IsValid()))
					onShot(shot);
			}
			return true;
		}));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableShotTest_When_ProjectileHitsDroppedPickable_Then_PickableDoesNotMove,
	"BattleRoyale.SinglePlayer.Pickup.Shot.When_ProjectileHitsDroppedPickable_Then_PickableDoesNotMove",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableShotTest_When_ProjectileHitsDroppedPickable_Then_PickableDoesNotMove::RunTest(const FString& Parameters)
{
	return PickableShotTestFire(this, [this](const FPickableShotTestShot& shot)
	{
		const auto distance = FVector::Dist(shot.PickableStart, shot.Pickable->GetActorLocation());
		TestTrue(*FString::Printf(TEXT("%s stays in place (moved %.1f)"), *shot.Name, distance), distance < PICKABLE_SHOT_TEST_MOVE_TOLERANCE);
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableShotTest_When_ProjectileHitsDroppedPickable_Then_ProjectileGoesThrough,
	"BattleRoyale.SinglePlayer.Pickup.Shot.When_ProjectileHitsDroppedPickable_Then_ProjectileGoesThrough",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableShotTest_When_ProjectileHitsDroppedPickable_Then_ProjectileGoesThrough::RunTest(const FString& Parameters)
{
	return PickableShotTestFire(this, [this](const FPickableShotTestShot& shot)
	{
		TestTrue(*FString::Printf(TEXT("%s goes through"), *shot.Name),
			shot.Projectile.IsValid() && shot.Projectile->GetActorLocation().Y > PICKABLE_SHOT_TEST_SHOT_DISTANCE);
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableShotTest_When_CharacterWalksOverDroppedPickable_Then_PickableDoesNotMove,
	"BattleRoyale.SinglePlayer.Pickup.Shot.When_CharacterWalksOverDroppedPickable_Then_PickableDoesNotMove",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableShotTest_When_CharacterWalksOverDroppedPickable_Then_PickableDoesNotMove::RunTest(const FString& Parameters)
{
	auto* character = PickableShotTestOpenMapAndGetCharacter();
	if (!TestNotNull(TEXT("Player character"), character))
		return false;

	auto* world = character->GetWorld();
	// The cube is 100 cm wide and its pivot is in the center.
	const FTransform floorTransform(FRotator::ZeroRotator, FVector(0.0, 0.0, PICKABLE_SHOT_TEST_HEIGHT - 50.0), FVector(100.0, 100.0, 1.0));
	auto* floor = world->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(), floorTransform);
	floor->SetMobility(EComponentMobility::Movable);
	floor->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, PICKABLE_SHOT_TEST_FLOOR_MESH));
	floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	floor->FinishSpawning(floorTransform);

	auto pickables = MakeShared<TArray<TWeakObjectPtr<APickableObjectBase>>>();
	for (const auto& classPath : PICKABLE_SHOT_TEST_CLASSES)
	{
		const FVector center((pickables->Num() + 1) * PICKABLE_SHOT_TEST_SEPARATION, 0.0, PICKABLE_SHOT_TEST_HEIGHT + 60.0);
		auto* pickable = PickableShotTestDrop(world, classPath, center, false);
		if (!TestNotNull(*classPath, pickable))
			return false;
		pickables->Add(MakeWeakObjectPtr(pickable));
	}
	character->SetActorLocation(FVector(0.0, 0.0, PICKABLE_SHOT_TEST_HEIGHT + 120.0), false, nullptr, ETeleportType::TeleportPhysics);

	auto weakCharacter = MakeWeakObjectPtr(character);
	auto starts = MakeShared<TArray<FVector>>();
	auto nextPickable = MakeShared<int32>(0);
	auto walkStart = MakeShared<double>(0.0);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKABLE_SHOT_TEST_LANDING_SECONDS));
	// Walks to the center of each pickable, one after the other.
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakCharacter, pickables, starts, nextPickable, walkStart]()
	{
		if (!TestTrue(TEXT("Character still valid"), weakCharacter.IsValid()))
			return true;
		if (starts->IsEmpty())
		{
			*walkStart = FPlatformTime::Seconds();
			for (const auto& pickable : *pickables)
				starts->Add(pickable.IsValid() ? pickable->GetActorLocation() : FVector::ZeroVector);
		}
		if (!pickables->IsValidIndex(*nextPickable))
			return true;
		if (!TestTrue(TEXT("Every pickable reached in time"), FPlatformTime::Seconds() - *walkStart < PICKABLE_SHOT_TEST_WALK_TIMEOUT))
			return true;

		const auto& pickable = (*pickables)[*nextPickable];
		if (!TestTrue(TEXT("Pickable still valid"), pickable.IsValid()))
			return true;
		const auto toPickable = (pickable->GetMesh()->Bounds.Origin - weakCharacter->GetActorLocation()) * FVector(1.0, 1.0, 0.0);
		if (toPickable.Size() < 20.0)
			++*nextPickable;
		else
			weakCharacter->AddMovementInput(toPickable.GetSafeNormal(), 1.0f, true);
		return false;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, pickables, starts]()
	{
		for (auto i = 0; i < pickables->Num() && starts->IsValidIndex(i); ++i)
		{
			const auto& pickable = (*pickables)[i];
			if (!TestTrue(TEXT("Pickable still exists"), pickable.IsValid()))
				continue;
			const auto distance = FVector::Dist((*starts)[i], pickable->GetActorLocation());
			TestTrue(*FString::Printf(TEXT("%s stays in place (moved %.1f)"), *pickable->GetName(), distance), distance < PICKABLE_SHOT_TEST_MOVE_TOLERANCE);
		}
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickableShotTest_When_ExplosionBehindDroppedPickable_Then_ItDoesNotBlockDamage,
	"BattleRoyale.SinglePlayer.Pickup.Shot.When_ExplosionBehindDroppedPickable_Then_ItDoesNotBlockDamage",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickableShotTest_When_ExplosionBehindDroppedPickable_Then_ItDoesNotBlockDamage::RunTest(const FString& Parameters)
{
	// The damage effect of the grenade itself.
	const auto* grenadeClass = LoadClass<AActor>(nullptr, PICKABLE_SHOT_TEST_GRENADE);
	const auto* damageProperty = grenadeClass ? FindFProperty<FClassProperty>(grenadeClass, TEXT("DamageEffect")) : nullptr;
	if (!TestNotNull(TEXT("Damage effect property"), damageProperty))
		return false;
	const TSubclassOf<UGameplayEffect> damageEffect = Cast<UClass>(damageProperty->GetObjectPropertyValue_InContainer(grenadeClass->GetDefaultObject()));
	if (!TestNotNull(TEXT("Damage effect"), damageEffect.Get()))
		return false;

	for (const auto& classPath : PICKABLE_SHOT_TEST_CLASSES)
	{
		// A fresh map: full health for each explosion.
		auto* character = PickableShotTestOpenMapAndGetCharacter();
		auto* abilitySystemComponent = utils::UtilsLibrary::GetAbilitySystemComponent(character);
		if (!TestNotNull(TEXT("Ability system component"), abilitySystemComponent))
			return false;

		character->SetActorLocation(FVector(0.0, 0.0, PICKABLE_SHOT_TEST_HEIGHT), false, nullptr, ETeleportType::TeleportPhysics);
		const auto target = character->GetActorLocation();
		const auto explosion = target + FVector(PICKABLE_SHOT_TEST_EXPLOSION_DISTANCE, 0.0, 0.0);
		if (!TestNotNull(*classPath, PickableShotTestDrop(character->GetWorld(), classPath, (target + explosion) * 0.5, true)))
			return false;

		const auto healthBefore = abilitySystemComponent->GetNumericAttribute(UAttributeSetHealth::GetHealthAttribute());
		utils::UtilsLibrary::ApplyRadialDamage(character->GetWorld(), character, nullptr, explosion, PICKABLE_SHOT_TEST_EXPLOSION_RADIUS,
			{ damageEffect }, { UEngineTypes::ConvertToObjectType(ECC_Pawn) }, UEngineTypes::ConvertToTraceType(ECC_Visibility));
		TestTrue(*FString::Printf(TEXT("Damage goes through %s"), *classPath),
			abilitySystemComponent->GetNumericAttribute(UAttributeSetHealth::GetHealthAttribute()) < healthBefore);
	}
	return true;
}

#endif
#endif
