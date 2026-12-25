#pragma once

#include "CoreMinimal.h"
#include "PickupMarkerData.h"
#include "PickupPromptData.h"
#include "UObject/Interface.h"
#include "IPickupHUD.generated.h"

UINTERFACE()
class UPickupHUD : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALE_API IPickupHUD
{
	GENERATED_BODY()

public:
	// The local player can pick up this object now.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Pickup HUD")
	void OnShowPickupPrompt(const FPickupPromptData& data);

	// There is nothing to pick up anymore.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Pickup HUD")
	void OnHidePickupPrompt();

	// The objects the local player sees around, the closest to the crosshair first. It can include the
	// one of the prompt.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Pickup HUD")
	void OnRefreshPickupMarkers(const TArray<FPickupMarkerData>& markers);
};
