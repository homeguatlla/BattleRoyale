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
#include "GameFramework/Actor.h"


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

	const auto* actor = Cast<AActor>(pickable.GetObject());
	if (!actor)
		return data;

	// The visible volume: only the meshes (the pickup collision sphere is much bigger than the object),
	// measured along the actor's own axes so the box fits the object however it lies.
	const auto actorFrame = FTransform(actor->GetActorQuat(), actor->GetActorLocation());
	FBox meshesBounds(ForceInit);
	actor->ForEachComponent<UMeshComponent>(false, [&meshesBounds, &actorFrame](const UMeshComponent* mesh)
	{
		if (mesh->IsVisible())
			meshesBounds += mesh->CalcBounds(mesh->GetComponentTransform().GetRelativeTransform(actorFrame)).GetBox();
	});
	if (!meshesBounds.IsValid)
		return data;
	data.Location = actorFrame.TransformPosition(meshesBounds.GetCenter());
	data.Extent = meshesBounds.GetExtent();
	data.Rotation = actorFrame.GetRotation();
	return data;
}

TArray<FVector> UGameplayBlueprintFunctionLibrary::GetPickupBoxCorners(const FPickupPromptData& data)
{
	// TODO(TDD)
	return {};
}

FText UGameplayBlueprintFunctionLibrary::GetInputKeyLabel(const APawn* pawn, const FName& functionName, const FText& fallback)
{
	const auto* character = Cast<ACharacterBase>(pawn);
	const auto* mappingContext = character ? character->GetDefaultMappingContext() : nullptr;
	const auto key = mappingContext ? mappingContext->FindKeyBoundTo(functionName) : FKey();
	return key.IsValid() ? key.GetDisplayName(false) : fallback;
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
