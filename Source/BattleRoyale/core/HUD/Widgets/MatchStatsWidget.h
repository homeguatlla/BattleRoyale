#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/IStatsMenuHUD.h"
#include "Blueprint/UserWidget.h"
#include "MatchStatsWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UOverlay;
class UTextBlock;
class UVerticalBox;

/**
 * Stats screen shown when the match is over for the local player (mockup Doc/UI/Mockups/StatsScreen.html):
 * result, place, a row per squad member and the button back to the menu. It is a menu, outside the helmet
 * visor. It only paints FMatchStatsData; leaving is requested through OnBackToMenuRequested.
 */
UCLASS()
class BATTLEROYALE_API UMatchStatsWidget : public UUserWidget, public IStatsMenuHUD
{
	GENERATED_BODY()

public:
	UMatchStatsWidget(const FObjectInitializer& objectInitializer);

	virtual void OnShowMatchStats_Implementation(const FMatchStatsData& matchStats) override;

	// What the button does; only the first request counts.
	void RequestBackToMenu();
	// The host can leave once the match has ended for everyone.
	void SetCanLeave(bool canLeave);
	void NotifyMatchEnded();

	FString GetTitle() const;
	FString GetSubtitle() const;
	bool IsTeamTotalShown() const;
	bool IsBackToMenuShown() const;

	FSimpleMulticastDelegate OnBackToMenuRequested;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void BuildTree();
	void BuildHeader(UVerticalBox* column);
	void BuildPanel(UVerticalBox* column);
	void BuildFooter(UVerticalBox* column);
	UWidget* MakeBackToMenuButton();
	UTextBlock* MakeText(const FString& text, const FSlateFontInfo& font, const FLinearColor& color);

	void RefreshResult();
	void RefreshRows();
	void RefreshFooter();
	UBorder* AddRow(const FLinearColor& fill);
	void AddCells(UBorder* row, UWidget* nameCell, const TArray<FString>& values, const FSlateFontInfo& font, const FLinearColor& color);
	void SetButtonColour(const FLinearColor& color);

	UFUNCTION()
	void OnButtonClicked();
	UFUNCTION()
	void OnButtonHovered();
	UFUNCTION()
	void OnButtonUnhovered();

	UPROPERTY()
	TObjectPtr<UTextBlock> mTitleText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mSubtitleText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mPlacementText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mNumTeamsText;
	UPROPERTY()
	TObjectPtr<UVerticalBox> mRows;
	// Null when playing solo.
	UPROPERTY()
	TObjectPtr<UBorder> mTotalRow;
	UPROPERTY()
	TObjectPtr<UTextBlock> mWaitText;
	UPROPERTY()
	TObjectPtr<UWidget> mBackToMenu;
	UPROPERTY()
	TObjectPtr<UBorder> mButtonBody;
	UPROPERTY()
	TObjectPtr<UBorder> mButtonTip;

	FMatchStatsData mStats;
	bool mWasExitRequested = false;
};
