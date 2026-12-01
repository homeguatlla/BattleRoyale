#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/IConnectivityHUD.h"
#include "VisorPingWidget.generated.h"

class UBorder;
class UTextBlock;

/**
 * Ping module of the helmet visor, fed by ANetworkHUD through IConnectivityHUD: signal bars and the
 * ping in milliseconds in the top-left corner. Turns to the highlight colour on a bad connection.
 * Hidden until the first ping arrives.
 */
UCLASS()
class BATTLEROYALE_API UVisorPingWidget : public UVisorModuleWidget, public IConnectivityHUD
{
	GENERATED_BODY()

public:
	// Highest ping (ms) for each number of lit bars, from 4 bars down to 2; above the last one only 1 bar is lit.
	UPROPERTY(EditAnywhere, Category = "Visor")
	TArray<int32> SignalBarPingLimits = { 30, 80, 150 };

	UVisorPingWidget(const FObjectInitializer& objectInitializer);

	virtual void OnShowConnectivity_Implementation(int ping) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildTree();
	int32 GetNumLitBars(int ping) const;

	UPROPERTY()
	TArray<UBorder*> mSignalBars;
	UPROPERTY()
	UTextBlock* mPingText = nullptr;
};
