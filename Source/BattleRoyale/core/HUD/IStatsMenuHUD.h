#pragma once
#include "BattleRoyale/core/Utils/Stats/MatchStatsData.h"
#include "BattleRoyale/core/Utils/Stats/PlayerStatsData.h"
#include "IStatsMenuHUD.generated.h"

UINTERFACE(Blueprintable)
class BATTLEROYALE_API UStatsMenuHUD : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALE_API IStatsMenuHUD
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Menu Stats HUD")
	void OnShowStatsScreen(const FPlayerStatsData& playerStatsData);
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Menu Stats HUD")
	void OnHideStatsScreen();
	// The match is over for the local player: result and stats of its team.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Menu Stats HUD")
	void OnShowMatchStats(const FMatchStatsData& matchStats);
};