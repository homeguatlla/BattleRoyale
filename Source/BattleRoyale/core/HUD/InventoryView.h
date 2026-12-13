#pragma once

#include "CoreMinimal.h"
#include "InventoryView.generated.h"

class UTexture2D;

// What the HUD needs to know about one stowed inventory item.
USTRUCT(BlueprintType)
struct BATTLEROYALE_API FInventoryItemFacts
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 Id = -1;
	UPROPERTY(BlueprintReadWrite)
	FName Name;
	UPROPERTY(BlueprintReadWrite)
	int32 Value = 0;
	UPROPERTY(BlueprintReadWrite)
	bool IsWeapon = false;
	UPROPERTY(BlueprintReadWrite)
	bool IsAmmo = false;
	UPROPERTY(BlueprintReadWrite)
	bool CanBeEquipped = false;
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UTexture2D> Icon = nullptr;
};

// One slot of the inventory as the visor draws it.
USTRUCT(BlueprintType)
struct BATTLEROYALE_API FInventorySlotView
{
	GENERATED_BODY()

	bool IsEmpty() const { return Id < 0; }

	UPROPERTY(BlueprintReadWrite)
	int32 Id = -1;
	UPROPERTY(BlueprintReadWrite)
	FName Name;
	UPROPERTY(BlueprintReadWrite)
	int32 Value = 0;
	// Used on its own (ammo): no actions but drop.
	UPROPERTY(BlueprintReadWrite)
	bool IsAuto = false;
	// Left click equips it (heal cells).
	UPROPERTY(BlueprintReadWrite)
	bool IsEquippable = false;
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<UTexture2D> Icon = nullptr;
	// Item slot taken by a stowed weapon: the bag capacity is shared.
	UPROPERTY(BlueprintReadWrite)
	bool IsLocked = false;
};

// The stowed inventory split into the visor slots: weapons first, then the other items.
USTRUCT(BlueprintType)
struct BATTLEROYALE_API FInventoryView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	TArray<FInventorySlotView> WeaponSlots;
	UPROPERTY(BlueprintReadWrite)
	TArray<FInventorySlotView> ItemSlots;
	// Stowed weapons and items together cannot exceed it.
	UPROPERTY(BlueprintReadWrite)
	int32 Capacity = 0;
};
