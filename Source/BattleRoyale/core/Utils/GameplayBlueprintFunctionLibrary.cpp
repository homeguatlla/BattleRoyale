// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayBlueprintFunctionLibrary.h"

#include "BattleRoyale/core/HUD/Visor/VisorStyle.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Utils/Input/InputMappingContextWithBindings.h"
#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Inventory/InventoryItemStaticData.h"
#include "BattleRoyale/core/Character/ICharacter.h"
#include "BattleRoyale/core/Character/Components/HurtComponent.h"
#include "BattleRoyale/core/Character/Components/IInventoryComponent.h"
#include "BattleRoyale/core/PickableObjects/IPickupObject.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"
#include "GameFramework/Actor.h"
#include "BattleRoyale/core/HUD/Visor/VisorProjection.h"
#include "BattleRoyale/core/PickableObjects/Ammo/Ammo.h"
#include "BattleRoyale/core/PickableObjects/Weapons/IWeapon.h"
#include "BattleRoyale/core/Utils/Inventory/IInventoryBag.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryArrayItem.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryItemInstance.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryItemStaticData.h"
#include "AbilitySystemComponent.h"
#include "BattleRoyale/core/Attributes/AttributeSetHealth.h"
#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"

// CharacterBase.h brings the Windows GetObject macro (OnlineSubsystemSteam headers), which turns
// TScriptInterface::GetObject into GetObjectW; it shows up whenever the unity build groups this file
// after one that includes them.
#undef GetObject

UMaterialInstanceDynamic* UGameplayBlueprintFunctionLibrary::CreateAndAssignMaterialInstanceDynamicToMeshFromActor(AActor* actor)
{
	UMaterialInstanceDynamic* dynamicMaterial = nullptr;

	if(actor != nullptr)
	{
		const auto meshComponent = actor->FindComponentByClass<USkeletalMeshComponent>();
		if(meshComponent != nullptr)
		{ 
			return CreateAndAssignMaterialInstanceDynamicToMesh(meshComponent);
		}
	}

	check(dynamicMaterial != nullptr);

	return dynamicMaterial;
}

UMaterialInstanceDynamic* UGameplayBlueprintFunctionLibrary::CreateAndAssignMaterialInstanceDynamicToMesh(USkeletalMeshComponent* meshComponent)
{
	UMaterialInstanceDynamic* dynamicMaterial = nullptr;

	if(meshComponent != nullptr)
	{ 
		const auto material = meshComponent->GetMaterial(0);
		if(material != nullptr)
		{ 
			dynamicMaterial = UMaterialInstanceDynamic::Create(material, NULL);
			if(dynamicMaterial != nullptr)
			{
				meshComponent->SetMaterial(0, dynamicMaterial);
			}
		}
	}
	
	check(dynamicMaterial != nullptr);

	return dynamicMaterial;
}

void UGameplayBlueprintFunctionLibrary::SetMaterialColor(UMaterialInstanceDynamic* dynamicMaterial, const FName& parameterName, const FColor& color)
{
	dynamicMaterial->SetVectorParameterValue(parameterName, color);
}

const UInventoryItemStaticData* UGameplayBlueprintFunctionLibrary::GetInventoryItemStaticData(
	TSubclassOf<UInventoryItemStaticData> inventoryItemStaticDataClass)
{
	if(!IsValid(inventoryItemStaticDataClass))
		return nullptr;

	return GetDefault<UInventoryItemStaticData>(inventoryItemStaticDataClass);
}

FVector UGameplayBlueprintFunctionLibrary::GenerateRandomPointAtDistanceOf(const FVector& origin, float distance, bool upSemiSector)
{
	const auto radius = FMath::RandRange(0.0f, distance);
	const auto u = FMath::RandRange(0.0f, PI * 2.0f);
	auto minorVRange = upSemiSector ? 0.0f : -PI * 0.5f;
	const auto v = FMath::RandRange(minorVRange, PI * 0.5f);

	return origin + FVector(
		radius * FMath::Cos(v) * FMath::Cos(u),
		radius * FMath::Cos(v) * FMath::Sin(u),
		radius * FMath::Sin(v));
}

bool UGameplayBlueprintFunctionLibrary::CanCharacterHealWith(const TScriptInterface<IICharacter>& character, TSubclassOf<UInventoryItemStaticData> InventoryItemHealStaticData)
{
	if (!character)
		return false;

	const auto hurtComponent = character->GetHurtComponent();
	if (!hurtComponent)
		return false;

	if (hurtComponent->IsHealthFull())
		return false;

	const auto inventoryComponent = character->GetInventoryComponent();
	if (!inventoryComponent)
		return false;
	
	if (!inventoryComponent->HasItemOfType(InventoryItemHealStaticData))
		return false;
	
	return true;
}

ESuitMode UGameplayBlueprintFunctionLibrary::ResolveSuitMode(const FGameplayTagContainer& tags)
{
	// Highest priority first.
	if (tags.HasTagExact(FGameplayTag::RequestGameplayTag(TAG_STATE_SUIT_COMBAT)))
		return ESuitMode::Combat;
	return ESuitMode::Normal;
}

bool UGameplayBlueprintFunctionLibrary::IsHealthChangeDamage(float oldHealth, float newHealth, bool isFromGameplayEffect)
{
	return isFromGameplayEffect && newHealth < oldHealth;
}

FPickupPromptData UGameplayBlueprintFunctionLibrary::MakePickupPromptData(const TScriptInterface<IPickupObject>& pickable)
{
	FPickupPromptData data;
	if (const auto* pickableObject = pickable.GetInterface())
	{
		data.Name = pickableObject->GetPickableName();
		data.Location = pickableObject->GetLocation();
		data.Value = pickableObject->GetValue();
	}

	auto* actor = Cast<AActor>(pickable.GetObject());
	if (!actor)
		return data;
	data.Pickable = actor;

	// The visible volume: only the meshes (the pickup collision sphere is much bigger than the object),
	// measured along the object's own axes so the box fits the object however it lies.
	auto frame = FTransform(actor->GetActorQuat(), actor->GetActorLocation());
	FBox meshesBounds(ForceInit);

	// A dropped pickable simulates physics: its skeleton moves, not the actor. Follow the root bone.
	const auto* pickableBase = Cast<APickableObjectBase>(actor);
	const auto* skeletalMesh = pickableBase ? pickableBase->GetMesh() : nullptr;
	const auto* skeletalAsset = skeletalMesh && skeletalMesh->IsVisible() ? skeletalMesh->GetSkeletalMeshAsset() : nullptr;
	if (skeletalAsset && skeletalAsset->GetRefSkeleton().GetNum() > 0)
	{
		// Where the component would be if the whole skeleton moved with its root bone.
		const auto& rootReferencePose = skeletalAsset->GetRefSkeleton().GetRefBonePose()[0];
		const auto componentPose = rootReferencePose.Inverse() * skeletalMesh->GetBoneTransform(0);
		frame = FTransform(componentPose.GetRotation(), componentPose.GetLocation());
		const auto scale = componentPose.GetScale3D();
		const auto importedBounds = skeletalAsset->GetImportedBounds();
		meshesBounds += FBox::BuildAABB(importedBounds.Origin * scale, importedBounds.BoxExtent * scale.GetAbs());
	}
	else
	{
		skeletalMesh = nullptr;
	}

	actor->ForEachComponent<UMeshComponent>(false, [&meshesBounds, &frame, skeletalMesh](const UMeshComponent* mesh)
	{
		if (mesh != skeletalMesh && mesh->IsVisible())
			meshesBounds += mesh->CalcBounds(mesh->GetComponentTransform().GetRelativeTransform(frame)).GetBox();
	});
	if (!meshesBounds.IsValid)
		return data;
	data.Location = frame.TransformPosition(meshesBounds.GetCenter());
	data.Extent = meshesBounds.GetExtent();
	data.Rotation = frame.GetRotation();
	return data;
}

TArray<FVector> UGameplayBlueprintFunctionLibrary::GetPickupBoxCorners(const FPickupPromptData& data)
{
	TArray<FVector> corners;
	corners.Reserve(8);
	for (auto index = 0; index < 8; ++index)
	{
		const auto signs = FVector(index & 1 ? 1.0 : -1.0, index & 2 ? 1.0 : -1.0, index & 4 ? 1.0 : -1.0);
		corners.Add(data.Location + data.Rotation.RotateVector(data.Extent * signs));
	}
	return corners;
}

FText UGameplayBlueprintFunctionLibrary::GetInputKeyLabel(const APawn* pawn, const FName& functionName, const FText& fallback)
{
	const auto* character = Cast<ACharacterBase>(pawn);
	const auto* mappingContext = character ? character->GetDefaultMappingContext() : nullptr;
	const auto key = mappingContext ? mappingContext->FindKeyBoundTo(functionName) : FKey();
	return key.IsValid() ? key.GetDisplayName(false) : fallback;
}

TArray<uint8> UGameplayBlueprintFunctionLibrary::GetPickupBoxVisibleEdges(const FPickupPromptData& data, const FVector& cameraLocation)
{
	// Face (axis, side) faces the camera when the camera is beyond that face, in the box's own space.
	const auto localCamera = data.Rotation.UnrotateVector(cameraLocation - data.Location);
	const auto isFaceVisible = [&localCamera, &data](int32 axis, bool isPositiveSide)
	{
		return isPositiveSide ? localCamera[axis] > data.Extent[axis] : localCamera[axis] < -data.Extent[axis];
	};

	TArray<uint8> visibleEdges;
	visibleEdges.Reserve(8);
	for (auto corner = 0; corner < 8; ++corner)
	{
		uint8 mask = 0;
		for (auto edgeAxis = 0; edgeAxis < 3; ++edgeAxis)
		{
			// The edge lies on the two faces of the other axes, on the corner's side.
			const auto otherAxis1 = (edgeAxis + 1) % 3;
			const auto otherAxis2 = (edgeAxis + 2) % 3;
			if (isFaceVisible(otherAxis1, (corner >> otherAxis1) & 1) || isFaceVisible(otherAxis2, (corner >> otherAxis2) & 1))
				mask |= 1 << edgeAxis;
		}
		visibleEdges.Add(mask);
	}
	return visibleEdges;
}

double UGameplayBlueprintFunctionLibrary::GetViewAngle(const FVector& eyesLocation, const FVector& viewDirection, const FVector& target)
{
	const auto cosine = viewDirection.Dot((target - eyesLocation).GetSafeNormal());
	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(cosine, -1.0, 1.0)));
}

bool UGameplayBlueprintFunctionLibrary::IsPickableInSight(const AActor& viewer, const FVector& eyesLocation, const AActor& pickableActor, const FVector& pickableCenter)
{
	FCollisionQueryParams params(SCENE_QUERY_STAT(PickupInSight), false, &viewer);
	params.AddIgnoredActor(&pickableActor);
	return !viewer.GetWorld()->LineTraceTestByChannel(eyesLocation, pickableCenter, ECC_Visibility, params);
}

bool UGameplayBlueprintFunctionLibrary::ShouldShowPickupScan(ESuitMode suitMode, bool hasTarget)
{
	return hasTarget && suitMode == ESuitMode::Normal;
}

float UGameplayBlueprintFunctionLibrary::GetVisorModuleOpacity(ESuitMode suitMode, EVisorCombatVisibility combatVisibility, bool isFlashing)
{
	if (suitMode == ESuitMode::Normal)
		return 1.0f;
	switch (combatVisibility)
	{
	case EVisorCombatVisibility::Secondary:
		return isFlashing ? 1.0f : visor::COMBAT_SECONDARY_OPACITY;
	case EVisorCombatVisibility::Hidden:
		return 0.0f;
	default:
		return 1.0f;
	}
}

FInventoryView UGameplayBlueprintFunctionLibrary::MakeInventoryView(const TArray<FInventoryItemFacts>& items, int32 numWeaponSlots, int32 capacity)
{
	const auto numItemSlots = capacity;
	FInventoryView view;
	view.Capacity = FMath::Max(capacity, 0);
	view.WeaponSlots.SetNum(FMath::Max(numWeaponSlots, 0));
	view.ItemSlots.SetNum(FMath::Max(numItemSlots, 0));

	int32 numWeapons = 0;
	int32 numItems = 0;
	for (const auto& item : items)
	{
		auto& slots = item.IsWeapon ? view.WeaponSlots : view.ItemSlots;
		auto& numUsed = item.IsWeapon ? numWeapons : numItems;
		if (!slots.IsValidIndex(numUsed))
			continue;

		auto& slot = slots[numUsed++];
		slot.Id = item.Id;
		slot.Name = item.Name;
		slot.Value = item.Value;
		slot.IsAuto = item.IsAmmo;
		slot.Icon = item.Icon;
		// Weapons are swapped with the mouse wheel; ammo is used on its own.
		slot.IsEquippable = item.CanBeEquipped && !item.IsWeapon && !item.IsAmmo;
	}
	// Stowed weapons take bag capacity too: one item slot each, from the end.
	auto numToLock = items.FilterByPredicate([](const FInventoryItemFacts& item) { return item.IsWeapon; }).Num();
	for (auto i = view.ItemSlots.Num() - 1; i >= 0 && numToLock > 0; --i)
	{
		if (!view.ItemSlots[i].IsEmpty())
			break;
		view.ItemSlots[i].IsLocked = true;
		--numToLock;
	}
	return view;
}

TArray<FInventoryItemFacts> UGameplayBlueprintFunctionLibrary::MakeInventoryItemFacts(const TScriptInterface<IIInventoryBag>& bag)
{
	TArray<FInventoryItemFacts> facts;
	if (!bag)
		return facts;

	bag->PerformActionForEachItem([&facts](UInventoryArrayItem* inventoryItem) -> bool
	{
		// The array can arrive before its items are replicated.
		const auto* itemInstance = inventoryItem ? inventoryItem->mInventoryItem : nullptr;
		const auto* staticData = itemInstance ? itemInstance->GetStaticData() : nullptr;
		if (!staticData)
			return false;

		FInventoryItemFacts item;
		item.Id = inventoryItem->GetID();
		item.Name = staticData->GetItemName();
		item.Value = itemInstance->GetValue1();
		item.CanBeEquipped = staticData->CanBeEquipped();
		item.Icon = staticData->GetIcon();
		if (const auto* pickable = staticData->GetPickableObject())
		{
			item.IsWeapon = pickable->Implements<UWeapon>();
			item.IsAmmo = pickable->IsA<AAmmo>();
		}
		facts.Add(item);
		return false;
	});
	return facts;
}

int32 UGameplayBlueprintFunctionLibrary::FindInventorySlotAtScreen(const FVisorProjection& projection, const TArray<FBox2D>& slotVisorRects, const FVector2D& screenUV)
{
	// What the player sees under the cursor is what is drawn at this point of the flat visor.
	const auto visorUV = projection.ScreenToVisor(screenUV);
	return slotVisorRects.IndexOfByPredicate([&visorUV](const FBox2D& rect) { return rect.bIsValid && rect.IsInside(visorUV); });
}

TArray<FSquadMemberData> UGameplayBlueprintFunctionLibrary::MakeSquadMembers(int32 localTeamId, const TArray<FSquadPlayerFacts>& players)
{
	auto teammates = players.FilterByPredicate([localTeamId](const FSquadPlayerFacts& player)
	{
		return !player.IsLocalPlayer && player.TeamId == localTeamId;
	});
	teammates.Sort([](const FSquadPlayerFacts& a, const FSquadPlayerFacts& b)
	{
		return a.PlayerId != b.PlayerId ? a.PlayerId < b.PlayerId : a.Name < b.Name;
	});

	TArray<FSquadMemberData> members;
	members.Reserve(teammates.Num());
	for (const auto& teammate : teammates)
	{
		auto& member = members.AddDefaulted_GetRef();
		member.PlayerId = teammate.PlayerId;
		member.Name = teammate.Name;
		member.Health = teammate.Health;
		member.MaxHealth = teammate.MaxHealth;
		// No max health yet means the attributes have not arrived: not dead, just unknown.
		member.IsDead = teammate.MaxHealth > 0.0f && teammate.Health <= 0.0f;
	}
	return members;
}

TArray<FSquadMemberData> UGameplayBlueprintFunctionLibrary::GetSquadMembers(const APlayerState* localPlayerState)
{
	const auto* world = localPlayerState ? localPlayerState->GetWorld() : nullptr;
	const auto* gameState = world ? world->GetGameState() : nullptr;
	const auto* localGamePlayerState = Cast<IIPlayerState>(localPlayerState);
	if (!gameState || !localGamePlayerState)
		return {};

	TArray<FSquadPlayerFacts> players;
	for (const auto& playerStatePtr : gameState->PlayerArray)
	{
		const auto* playerState = playerStatePtr.Get();
		if (IsValid(playerState) && !playerState->IsActorBeingDestroyed())
			players.Add(MakeSquadPlayerFacts(playerState, localPlayerState));
	}
	return MakeSquadMembers(localGamePlayerState->GetTeamId(), players);
}

int32 UGameplayBlueprintFunctionLibrary::PickSpectateTarget(const TArray<FSquadMemberData>& teammates, int32 currentTargetId)
{
	const auto currentIndex = teammates.IndexOfByPredicate([currentTargetId](const FSquadMemberData& member) { return member.PlayerId == currentTargetId; });
	if (currentIndex != INDEX_NONE && !teammates[currentIndex].IsDead)
		return currentTargetId;

	// From the one after the current target (or the start), around the whole list once.
	const auto startIndex = currentIndex == INDEX_NONE ? 0 : currentIndex + 1;
	for (int32 offset = 0; offset < teammates.Num(); ++offset)
	{
		const auto& member = teammates[(startIndex + offset) % teammates.Num()];
		if (!member.IsDead)
			return member.PlayerId;
	}
	return INDEX_NONE;
}

void UGameplayBlueprintFunctionLibrary::ComputeChaseView(const FVector& pivot, const FRotator& aimRotation, float armLength, float height, FVector& outLocation, FRotator& outRotation)
{
	outLocation = pivot - aimRotation.Vector() * armLength + FVector(0.0, 0.0, height);
	outRotation = aimRotation;
}

FSquadPlayerFacts UGameplayBlueprintFunctionLibrary::MakeSquadPlayerFacts(const APlayerState* playerState, const APlayerState* localPlayerState)
{
	FSquadPlayerFacts facts;
	if (!playerState)
		return facts;

	facts.PlayerId = playerState->GetPlayerId();
	facts.Name = playerState->GetPlayerName();
	facts.IsLocalPlayer = playerState == localPlayerState;
	if (const auto* gamePlayerState = Cast<IIPlayerState>(playerState))
	{
		facts.TeamId = gamePlayerState->GetTeamId();
		if (const auto* abilitySystem = gamePlayerState->GetAbilitySystemComponent())
		{
			facts.Health = abilitySystem->GetNumericAttribute(UAttributeSetHealth::GetHealthAttribute());
			facts.MaxHealth = abilitySystem->GetNumericAttribute(UAttributeSetHealth::GetMaxHealthAttribute());
		}
	}
	return facts;
}

int32 UGameplayBlueprintFunctionLibrary::GetTeamPlacement(bool didWin, int32 numOtherTeamsAlive)
{
	if (didWin)
		return 1;
	// Everyone may fall at once: a team that did not win is never first.
	return FMath::Max(numOtherTeamsAlive, 1) + 1;
}

float UGameplayBlueprintFunctionLibrary::GetTimeAlive(float matchStartTime, const TOptional<float>& deathTime, float now)
{
	return FMath::Max(deathTime.Get(now) - matchStartTime, 0.0f);
}

FMatchStatsData UGameplayBlueprintFunctionLibrary::MakeMatchStats(int32 localPlayerId, const TArray<FMatchPlayerFacts>& players)
{
	FMatchStatsData stats;
	const auto* localPlayer = players.FindByPredicate([localPlayerId](const FMatchPlayerFacts& player) { return player.PlayerId == localPlayerId; });
	if (!localPlayer)
		return stats;

	auto squad = players.FilterByPredicate([localPlayer](const FMatchPlayerFacts& player) { return player.TeamId == localPlayer->TeamId; });
	squad.Sort([localPlayerId](const FMatchPlayerFacts& a, const FMatchPlayerFacts& b)
	{
		const auto isLocalA = a.PlayerId == localPlayerId;
		const auto isLocalB = b.PlayerId == localPlayerId;
		return isLocalA != isLocalB ? isLocalA : a.PlayerId < b.PlayerId;
	});

	stats.Players.Reserve(squad.Num());
	for (const auto& player : squad)
	{
		auto& row = stats.Players.AddDefaulted_GetRef();
		row.Name = player.Name;
		row.NumKills = player.NumKills;
		row.DamageDealt = player.DamageDealt;
		row.TimeAlive = player.TimeAlive;
		row.IsLocalPlayer = player.PlayerId == localPlayerId;
	}
	return stats;
}

int32 UGameplayBlueprintFunctionLibrary::GetNumOtherTeamsAlive(const APlayerState* playerState)
{
	const auto* world = playerState ? playerState->GetWorld() : nullptr;
	const auto* gameState = world ? world->GetGameState() : nullptr;
	const auto* gamePlayerState = Cast<IIPlayerState>(playerState);
	if (!gameState || !gamePlayerState)
		return 0;

	TSet<int32> teamsAlive;
	for (const auto& otherPlayerState : gameState->PlayerArray)
	{
		const auto player = MakeSquadPlayerFacts(otherPlayerState.Get(), playerState);
		if (player.Health > 0.0f && player.TeamId != gamePlayerState->GetTeamId())
			teamsAlive.Add(player.TeamId);
	}
	return teamsAlive.Num();
}
