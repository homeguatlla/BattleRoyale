#include "VisorPingWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

namespace
{
	// Signal icon from the mockups: 4 bars, 2 px wide, 3 px apart, growing up to 14 px.
	constexpr int32 NUM_SIGNAL_BARS = 4;
	constexpr float SIGNAL_BAR_WIDTH = 2.0f;
	constexpr float SIGNAL_BAR_GAP = 3.0f;
	const float SIGNAL_BAR_HEIGHTS[NUM_SIGNAL_BARS] = { 3.0f, 6.0f, 9.0f, 12.0f };
	constexpr float SIGNAL_ICON_HEIGHT = 14.0f;
	constexpr float UNLIT_BAR_ALPHA = 0.35f;
}

UVisorPingWidget::UVisorPingWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Top-left corner of the visor.
	Anchors = FAnchors(0.0f, 0.0f);
	Alignment = FVector2D(0.0f, 0.0f);
	Position = FVector2D(32.0f, 24.0f);
	// In combat the suit mode tag takes this corner.
	CombatVisibility = EVisorCombatVisibility::Hidden;
	// Nothing to show until the first ping arrives.
	SetVisibility(ESlateVisibility::Collapsed);
}

TSharedRef<SWidget> UVisorPingWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	}
	if (!WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return Super::RebuildWidget();
}

void UVisorPingWidget::BuildTree()
{
	UHorizontalBox* row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	WidgetTree->RootWidget = row;

	USizeBox* iconSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SignalIconSize"));
	iconSize->SetHeightOverride(SIGNAL_ICON_HEIGHT);
	UHorizontalBoxSlot* iconSlot = row->AddChildToHorizontalBox(iconSize);
	iconSlot->SetVerticalAlignment(VAlign_Center);

	UHorizontalBox* signalIcon = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SignalIcon"));
	iconSize->AddChild(signalIcon);

	mSignalBars.Reset();
	for (int32 i = 0; i < NUM_SIGNAL_BARS; ++i)
	{
		USizeBox* barSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		barSize->SetWidthOverride(SIGNAL_BAR_WIDTH);
		barSize->SetHeightOverride(SIGNAL_BAR_HEIGHTS[i]);
		UHorizontalBoxSlot* barSlot = signalIcon->AddChildToHorizontalBox(barSize);
		barSlot->SetVerticalAlignment(VAlign_Bottom);
		barSlot->SetPadding(FMargin(i == 0 ? 0.0f : SIGNAL_BAR_GAP, 0.0f, 0.0f, 0.0f));

		UBorder* bar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		barSize->AddChild(bar);
		mSignalBars.Add(bar);
	}

	mPingText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Ping"));
	mPingText->SetFont(visor::Font(TEXT("ChakraPetch-SemiBold"), 13, 80));
	mPingText->SetShadowOffset(FVector2D(0.0f, 1.0f));
	UHorizontalBoxSlot* pingSlot = row->AddChildToHorizontalBox(mPingText);
	pingSlot->SetVerticalAlignment(VAlign_Center);
	pingSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
}

void UVisorPingWidget::OnShowConnectivity_Implementation(int ping)
{
	if (!mPingText)
	{
		return;
	}

	const int32 numLitBars = GetNumLitBars(ping);
	// A single bar means a bad connection: worth a warning.
	const FLinearColor color = numLitBars <= 1 ? visor::HIGHLIGHT : visor::TEXT_SUB;

	mPingText->SetText(FText::FromString(FString::Printf(TEXT("%d MS"), ping)));
	mPingText->SetColorAndOpacity(FSlateColor(color));
	for (int32 i = 0; i < mSignalBars.Num(); ++i)
	{
		mSignalBars[i]->SetBrushColor(i < numLitBars ? color : visor::WithAlpha(color, UNLIT_BAR_ALPHA));
	}

	SetVisibility(ESlateVisibility::HitTestInvisible);
}

int32 UVisorPingWidget::GetNumLitBars(int ping) const
{
	for (int32 i = 0; i < SignalBarPingLimits.Num(); ++i)
	{
		if (ping <= SignalBarPingLimits[i])
		{
			return FMath::Max(NUM_SIGNAL_BARS - i, 1);
		}
	}
	return 1;
}
