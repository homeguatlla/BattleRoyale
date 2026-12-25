#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/PickupMarkerData.h"
#include "Components/ActorComponent.h"
#include "PickupMarkersComponent.generated.h"

class ACharacterBase;

/**
 * Finds the pickable objects the local player sees around, further than they can be picked up, and
 * raises OnRefreshPickupMarkers in the EventDispatcher (HUD). Only information for the player: each
 * machine does it for its own character and nothing is replicated. What can be picked up is decided by
 * the server (UPickupSelectorComponent).
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class BATTLEROYALE_API UPickupMarkersComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPickupMarkersComponent();

	// Furthest distance (cm) from the character to an object with a marker.
	UPROPERTY(EditAnywhere, Category = "PickupMarkers", meta = (ClampMin = "1"))
	float MarkerRange = 1200.0f;

	// Most markers at once: the closest to the centre of the view.
	UPROPERTY(EditAnywhere, Category = "PickupMarkers", meta = (ClampMin = "0"))
	int32 MaxMarkers = 6;

	// Furthest angle (degrees) from the centre of the view to the object that counts as looked at.
	UPROPERTY(EditAnywhere, Category = "PickupMarkers", meta = (ClampMin = "0", ClampMax = "180"))
	float MaxLookedAtAngle = 5.0f;

	// Seconds between searches.
	UPROPERTY(EditAnywhere, Category = "PickupMarkers", meta = (ClampMin = "0.01"))
	float RefreshInterval = 0.2f;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;

	// The closest to the centre of the view first.
	const TArray<FPickupMarkerData>& GetMarkers() const { return mMarkers; }

private:
	void RefreshMarkers();
	void SetMarkers(const TArray<FPickupMarkerData>& markers);
	TArray<FPickupMarkerData> FindMarkers(const ACharacterBase& character) const;

	UPROPERTY(Transient)
	TArray<FPickupMarkerData> mMarkers;
	FTimerHandle mRefreshTimer;
};
