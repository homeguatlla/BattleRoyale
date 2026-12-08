#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "UObject/Interface.h"
#include "ISuitModeHUD.generated.h"

class UUserWidget;

UINTERFACE()
class USuitModeHUD : public UInterface
{
	GENERATED_BODY()
};

// HUD widgets that change with the local player's suit mode (USuitComponent decides it).
class BATTLEROYALE_API ISuitModeHUD
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Suit HUD")
	void OnSuitModeChanged(ESuitMode suitMode);

	// Tells the widgets of a domain HUD that implement this interface.
	static void NotifySuitModeChanged(const TArray<UUserWidget*>& widgets, ESuitMode suitMode);
};
