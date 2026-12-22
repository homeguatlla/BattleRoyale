// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "IInventoryItemInstance.h"
#include "BattleRoyale/core/Utils/NetworkObject.h"
#include "UObject/Object.h"
#include "InventoryItemInstance.generated.h"

class IPickupObject;
class UInventoryItemStaticData;
/**
 * 
 */
UCLASS(BlueprintType, Blueprintable)
class BATTLEROYALE_API UInventoryItemInstance : public UNetworkObject, public IIInventoryItemInstance
{
	GENERATED_BODY()

public:
	virtual void Initialize(TSubclassOf<UInventoryItemStaticData> itemStaticClass, int value1, int value2) override;
	virtual const UInventoryItemStaticData* GetStaticData() const override;
	virtual const TSubclassOf<UInventoryItemStaticData> GetStaticDataClass() const override { return mStaticDataClass; }
	virtual int GetValue1() const override { return mValue1; }
	virtual void UpdateValue1(int newValue) override;
	virtual int GetValue2() const override { return mValue2; }
	virtual void UpdateValue2(int newValue) override;

private:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UFUNCTION()
	void OnRep_ItemData() const { NotifyReplicated(); }
	
	UPROPERTY(ReplicatedUsing=OnRep_ItemData)
	TSubclassOf<UInventoryItemStaticData> mStaticDataClass;
	
	UPROPERTY(ReplicatedUsing=OnRep_ItemData)
	int mValue1 = 0;
	UPROPERTY(ReplicatedUsing=OnRep_ItemData)
	int mValue2 = 0;
};
