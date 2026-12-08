#include "VisorKillBannerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/TextBlock.h"

namespace
{
	constexpr float KILL_BANNER_POP_DURATION = 0.15f;
	constexpr float KILL_BANNER_POP_SCALE = 1.2f;
	constexpr float KILL_BANNER_FADE_DURATION = 0.5f;
	constexpr float KILL_BANNER_SLASH_HEIGHT = 26.0f;
	const FMargin KILL_BANNER_PADDING(26.0f, 8.0f);
	const FMargin KILL_BANNER_BADGE_PADDING(10.0f, 2.0f);
}

UVisorKillBannerWidget::UVisorKillBannerWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Above the crosshair, clear of the match state bar at the top centre.
	Anchors = FAnchors(0.5f, 0.3f);
	Alignment = FVector2D(0.5f, 0.5f);
	Position = FVector2D::ZeroVector;
	// In combat the banner in the middle of the screen gets in the way.
	CombatVisibility = EVisorCombatVisibility::Hidden;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UVisorKillBannerWidget::BuildTree()
{
	UOverlay* panel = MakeAngledPanel(TEXT("Banner"), visor::PANEL_FILL, visor::HIGHLIGHT, 0.35f);
	WidgetTree->RootWidget = panel;

	UHorizontalBox* row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));

	UBorder* badge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Badge"));
	badge->SetBrush(visor::MakeRoundedBrush(visor::HIGHLIGHT, visor::HIGHLIGHT, 0.0f, 2.0f));
	badge->SetPadding(KILL_BANNER_BADGE_PADDING);
	badge->SetContent(MakeText(TEXT("BadgeText"), TEXT("BAJA"), visor::Font(TEXT("ChakraPetch-Bold"), 16, 120), visor::INK));
	Cast<UHorizontalBoxSlot>(row->AddChild(badge))->SetVerticalAlignment(VAlign_Center);

	UHorizontalBoxSlot* slashSlot = Cast<UHorizontalBoxSlot>(row->AddChild(MakeSlash(TEXT("Slash"), visor::HIGHLIGHT, KILL_BANNER_SLASH_HEIGHT)));
	slashSlot->SetVerticalAlignment(VAlign_Center);
	slashSlot->SetPadding(FMargin(14.0f, 0.0f));

	mVictimText = MakeText(TEXT("Victim"), FString(), visor::Font(TEXT("ChakraPetch-Bold"), 24), visor::TEXT_MAIN);
	Cast<UHorizontalBoxSlot>(row->AddChild(mVictimText))->SetVerticalAlignment(VAlign_Center);

	mStreakText = MakeText(TEXT("Streak"), FString(), visor::Font(TEXT("ChakraPetch-Bold"), 20), visor::HIGHLIGHT);
	mStreakText->SetVisibility(ESlateVisibility::Collapsed);
	UHorizontalBoxSlot* streakSlot = Cast<UHorizontalBoxSlot>(row->AddChild(mStreakText));
	streakSlot->SetVerticalAlignment(VAlign_Center);
	streakSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));

	SetAngledPanelContent(panel, row, KILL_BANNER_PADDING);
}

void UVisorKillBannerWidget::OnAnnounceLocalKill_Implementation(const FString& victimName)
{
	if (!mVictimText)
	{
		return;
	}

	// A kill while the banner is still up chains a streak.
	mStreak = IsVisible() ? mStreak + 1 : 1;
	mAge = 0.0f;

	mVictimText->SetText(FText::FromString(victimName));
	mStreakText->SetText(FText::FromString(FString::Printf(TEXT("x%d"), mStreak)));
	mStreakText->SetVisibility(mStreak > 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	SetVisibility(ESlateVisibility::HitTestInvisible);
	TickAnimation(0.0f);
	StartAnimation();
}

void UVisorKillBannerWidget::TickAnimation(float deltaTime)
{
	mAge += deltaTime;
	if (mAge >= BannerDuration)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		mStreak = 0;
		StopAnimation();
		return;
	}

	const float pop = FMath::Clamp(mAge / KILL_BANNER_POP_DURATION, 0.0f, 1.0f);
	const float scale = FMath::Lerp(KILL_BANNER_POP_SCALE, 1.0f, 1.0f - FMath::Square(1.0f - pop));
	SetRenderScale(FVector2D(scale));
	SetRenderOpacity(FMath::Clamp((BannerDuration - mAge) / KILL_BANNER_FADE_DURATION, 0.0f, 1.0f));
}
