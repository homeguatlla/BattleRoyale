#pragma once

#include "CoreMinimal.h"
#include "PickupPromptData.generated.h"

// What the HUD needs to know about the object the local player can pick up.
USTRUCT(BlueprintType)
struct FPickupPromptData
{
	GENERATED_BODY()

	// Asset-like name ("AssaultRifle").
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	FName Name;

	// Centre of the object's meshes (its pivot when it has none).
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	FVector Location = FVector::ZeroVector;

	// Half size of the box around the object's meshes, in cm, along the object's own axes (Rotation).
	// Zero when it has none.
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	FVector Extent = FVector::ZeroVector;

	// Orientation of the box: the object's rotation, so the box fits the object however it lies.
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	FQuat Rotation = FQuat::Identity;

	// The object in the world, to follow it while it moves and to notice when it is picked up. Null in
	// data not made from an object.
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	TWeakObjectPtr<AActor> Pickable;

	// Ammo, units... depends on the object.
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	int32 Value = 0;
};
