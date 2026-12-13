// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "InventoryItemStaticData.generated.h"


class APickableObjectBase;
class UGameplayEffect;
class UTexture2D;

UCLASS(Blueprintable, BlueprintType)
class BATTLEROYALE_API UInventoryItemStaticData : public UObject
{
	GENERATED_BODY()

public:
	
	UInventoryItemStaticData(){}
	UInventoryItemStaticData(const FName& name, TSubclassOf<APickableObjectBase> pickableObjectClass);
	UFUNCTION(BlueprintCallable)
	FName GetItemName() const { return mName; }
	TSubclassOf<APickableObjectBase> GetPickupObjectClass() const { return mPickupObjectClass;}
	UFUNCTION(BlueprintCallable)
	TSubclassOf<UUserWidget> GetItemWidgetClass() const { return mWidget; }
	UFUNCTION(BlueprintCallable)
	UTexture2D* GetIcon() const { return mIcon; }
	UFUNCTION(BlueprintCallable)
	int GetValue() const { return mValue; }
	UFUNCTION(Blueprintable)
	bool CanBeEquipped() const { return mCanBeEquipped; }
	UFUNCTION(Blueprintable)
	bool CanBeConsumed() const { return mCanBeConsumed; }
	UFUNCTION(Blueprintable)
	APickableObjectBase* GetPickableObject() const;
	UFUNCTION(Blueprintable)
	TSubclassOf<UGameplayEffect> GetEffectOnConsume() const { return mEffectOnConsume; }
	
private:
	UPROPERTY(EditDefaultsOnly, meta=(DisplayName="Name"))
	FName mName;

	UPROPERTY(EditDefaultsOnly, meta=(DisplayName="Pickup Object Class (Visual)"))
	TSubclassOf<APickableObjectBase> mPickupObjectClass;

	UPROPERTY(EditDefaultsOnly, meta=(DisplayName="UI Widget (Visual)"))
	TSubclassOf<UUserWidget> mWidget = nullptr;

	// Drawn in the visor inventory slot, tinted with the visor colour (a light silhouette works best).
	UPROPERTY(EditDefaultsOnly, meta=(DisplayName="Icon (Visor)"))
	TObjectPtr<UTexture2D> mIcon = nullptr;
	
	UPROPERTY(EditDefaultsOnly, meta=(DisplayName="Can be equipped"))
	bool mCanBeEquipped = false;

	UPROPERTY(EditDefaultsOnly, meta=(DisplayName="Can be consumed"))
	bool mCanBeConsumed = false;
	
	UPROPERTY(EditDefaultsOnly, meta=(DisplayName = "Value"))
	int mValue = 0;

	UPROPERTY(EditDefaultsOnly, meta=(DisplayName="Effect on consume"))
	TSubclassOf<UGameplayEffect> mEffectOnConsume;
	
	//TODO maybe here or in a subclass
	//we can add new abilities, so could be a property array of GameplayAbility.
};
