#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/IAnnouncementHUD.h"
#include "VisorAnnouncementWidget.generated.h"

class UOverlay;
class UTextBlock;
class UVerticalBox;

/**
 * Base of the visor announcement modules (kill feed, kill banner, victory), fed by AAnnouncementsHUD through
 * IAnnouncementHUD. Every event is ignored by default: each module overrides the ones it shows.
 * Announcements are events, so they use the angled-cut panels of the visor style.
 */
UCLASS(Abstract)
class BATTLEROYALE_API UVisorAnnouncementWidget : public UVisorModuleWidget, public IAnnouncementHUD
{
	GENERATED_BODY()

public:
	virtual void OnAnnounceNewDeath_Implementation(const FString& killerName, const FString& victimName) override {}
	virtual void OnAnnounceLocalKill_Implementation(const FString& victimName) override {}
	virtual void OnAnnounceLocalDeath_Implementation(const FString& killerName) override {}
	virtual void OnAnnouncePlayerWon_Implementation() override {}
	virtual void OnAnnounceSpectating_Implementation(const FString& targetName) override {}
	virtual void OnAnnounceTeamsAndPlayersAlive_Implementation(uint8 numTeams, uint8 numPlayers) override {}

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

	// Builds the widget tree; WidgetTree->RootWidget must be set.
	virtual void BuildTree() PURE_VIRTUAL(UVisorAnnouncementWidget::BuildTree, );
	// Called at a fixed rate while the animation timer runs; deltaTime is that rate.
	virtual void TickAnimation(float deltaTime) {}

	void StartAnimation();
	void StopAnimation();

	// Angled-cut panel: a sheared rounded box (with glow) behind content that stays upright.
	// Returns the overlay the content goes into; the content slot gets contentPadding.
	UOverlay* MakeAngledPanel(const FString& name, const FLinearColor& fill, const FLinearColor& outline, float glowAlpha);
	// Adds content over a panel made by MakeAngledPanel.
	void SetAngledPanelContent(UOverlay* panel, UWidget* content, const FMargin& contentPadding);
	// Thin sheared bar, used as a separator inside angled panels.
	UWidget* MakeSlash(const FString& name, const FLinearColor& color, float height);
	UTextBlock* MakeText(const FString& name, const FString& text, const FSlateFontInfo& font, const FLinearColor& color);

	// Dark band across the whole width with thin edge lines, for the end-of-match announcements (the module
	// needs horizontally stretched anchors). Sets the root widget; returns the column the texts go into.
	UVerticalBox* BuildBand(const FLinearColor& edgeColor);
	// Opens the band vertically, then fades and zooms its content in; flicker makes the content blink while
	// appearing. age is the time since the band was shown. Returns true once finished.
	bool AnimateBand(float age, bool flicker);

private:
	void AddBandEdgeLine(UOverlay* band, const TCHAR* name, EVerticalAlignment edge, const FLinearColor& color);

	FTimerHandle mAnimationTimer;

	UPROPERTY()
	UWidget* mBand = nullptr;
	UPROPERTY()
	UWidget* mBandContent = nullptr;
};
