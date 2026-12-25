#pragma once

#include "CoreMinimal.h"
#include "PickupMarkerData.generated.h"

class UTexture2D;

// What the HUD needs to know about an object the local player can see lying around.
USTRUCT(BlueprintType)
struct FPickupMarkerData
{
	GENERATED_BODY()

	// Asset-like name ("AssaultRifle").
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	FName Name;

	// Null when the object has none.
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<UTexture2D> Icon = nullptr;

	// The object in the world, to follow it and to notice when it is picked up.
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	TWeakObjectPtr<AActor> Pickable;

	// 1 next to the player, 0 at the furthest distance with markers.
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	float Proximity = 0.0f;

	// The player looks straight at it. One object at most.
	UPROPERTY(BlueprintReadOnly, Category = "Pickup")
	bool IsLookedAt = false;
};
