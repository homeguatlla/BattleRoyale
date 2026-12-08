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
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"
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
