#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/IMatchStatusHUD.h"
#include "VisorMatchStateWidget.generated.h"

class UBorder;
class UPanelWidget;
class USizeBox;
class UTextBlock;
class UWidget;

/**
 * Match state module of the helmet visor, fed by AMatchStateHUD through IMatchStatusHUD: players alive,
 * teams alive (team matches only) and the local player's kills, at the top centre.
 * Hidden until the first alive count arrives.
 */
UCLASS()
class BATTLEROYALE_API UVisorMatchStateWidget : public UVisorModuleWidget, public IMatchStatusHUD
{
	GENERATED_BODY()

public:
	UVisorMatchStateWidget(const FObjectInitializer& objectInitializer);

	virtual void OnRefreshAlive_Implementation(int32 numPlayersAlive, int32 numTeamsAlive, bool isTeamMatch) override;
	virtual void OnRefreshNumKills_Implementation(int32 numKills) override;

protected:
	virtual void ApplyModeColours() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildTree();
	// Adds a number over a label; returns the number text.
	UTextBlock* AddStat(UPanelWidget* row, const TCHAR* name, const TCHAR* label, const FLinearColor& numberColor, UWidget*& outColumn);
	UWidget* AddSeparator(UPanelWidget* row);

	UPROPERTY()
	USizeBox* mModuleSize = nullptr;
	UPROPERTY()
	UTextBlock* mPlayersAliveText = nullptr;
	UPROPERTY()
	UTextBlock* mTeamsAliveText = nullptr;
	UPROPERTY()
	UTextBlock* mKillsText = nullptr;
	// Teams column and its separator, collapsed when every player is a team of its own.
	UPROPERTY()
	UWidget* mTeamsColumn = nullptr;
	UPROPERTY()
	UWidget* mTeamsSeparator = nullptr;
	UPROPERTY()
	UBorder* mGlowBorder = nullptr;
	UPROPERTY()
	UBorder* mPanelBorder = nullptr;
	UPROPERTY()
	UBorder* mBottomLine = nullptr;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mSeparators;
};
