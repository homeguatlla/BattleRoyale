#include "VisorMatchStateWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	// From the mockups: a 358 x 68 panel holding three equal columns.
	constexpr float MATCH_STATE_COLUMN_WIDTH = 119.0f;
	constexpr float MATCH_STATE_HEIGHT = 68.0f;
	const FVector2D MATCH_STATE_BOTTOM_LINE_SIZE(80.0f, 4.0f);
	const FVector2D MATCH_STATE_SEPARATOR_SIZE(1.0f, 38.0f);
	constexpr float MATCH_STATE_SEPARATOR_ALPHA = 0.6f;
}

UVisorMatchStateWidget::UVisorMatchStateWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Top centre of the visor.
	Anchors = FAnchors(0.5f, 0.0f);
	Alignment = FVector2D(0.5f, 0.0f);
	Position = FVector2D(0.0f, 6.0f);
	CombatVisibility = EVisorCombatVisibility::Secondary;
	// Nothing to show until the first alive count arrives.
	SetVisibility(ESlateVisibility::Collapsed);
}

TSharedRef<SWidget> UVisorMatchStateWidget::RebuildWidget()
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

void UVisorMatchStateWidget::BuildTree()
{
	mModuleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ModuleSize"));
	mModuleSize->SetWidthOverride(MATCH_STATE_COLUMN_WIDTH * 3.0f);
	mModuleSize->SetMinDesiredHeight(MATCH_STATE_HEIGHT);
	WidgetTree->RootWidget = mModuleSize;

	UOverlay* overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("ModuleOverlay"));
	mModuleSize->AddChild(overlay);

	UBorder* glowBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Glow"));
	mGlowBorder = glowBorder;
	UOverlaySlot* glowSlot = overlay->AddChildToOverlay(glowBorder);
	glowSlot->SetHorizontalAlignment(HAlign_Fill);
	glowSlot->SetVerticalAlignment(VAlign_Fill);
	glowSlot->SetPadding(FMargin(-6.0f));

	UBorder* panelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	mPanelBorder = panelBorder;
	panelBorder->SetPadding(FMargin(0.0f, 4.0f));
	UOverlaySlot* panelSlot = overlay->AddChildToOverlay(panelBorder);
	panelSlot->SetHorizontalAlignment(HAlign_Fill);
	panelSlot->SetVerticalAlignment(VAlign_Fill);

	USizeBox* bottomLineSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("BottomLineSize"));
	bottomLineSize->SetWidthOverride(MATCH_STATE_BOTTOM_LINE_SIZE.X);
	bottomLineSize->SetHeightOverride(MATCH_STATE_BOTTOM_LINE_SIZE.Y);
	UOverlaySlot* bottomLineSlot = overlay->AddChildToOverlay(bottomLineSize);
	bottomLineSlot->SetHorizontalAlignment(HAlign_Center);
	bottomLineSlot->SetVerticalAlignment(VAlign_Bottom);
	bottomLineSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 1.0f));

	UBorder* bottomLine = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BottomLine"));
	mBottomLine = bottomLine;
	bottomLineSize->AddChild(bottomLine);

	UHorizontalBox* row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	panelBorder->SetContent(row);

	UWidget* playersColumn = nullptr;
	mPlayersAliveText = AddStat(row, TEXT("PlayersAlive"), TEXT("VIVOS"), visor::TEXT_MAIN, playersColumn);
	mTeamsSeparator = AddSeparator(row);
	mTeamsAliveText = AddStat(row, TEXT("TeamsAlive"), TEXT("EQUIPOS"), visor::TEXT_MAIN, mTeamsColumn);
	AddSeparator(row);
	UWidget* killsColumn = nullptr;
	mKillsText = AddStat(row, TEXT("Kills"), TEXT("BAJAS"), visor::HIGHLIGHT, killsColumn);
	mKillsText->SetText(FText::AsNumber(0));
	ApplyModeColours();
}

UTextBlock* UVisorMatchStateWidget::AddStat(UPanelWidget* row, const TCHAR* name, const TCHAR* label, const FLinearColor& numberColor, UWidget*& outColumn)
{
	UVerticalBox* column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName(FString(name) + TEXT("Column")));
	UHorizontalBoxSlot* columnSlot = Cast<UHorizontalBoxSlot>(row->AddChild(column));
	columnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	columnSlot->SetVerticalAlignment(VAlign_Center);
	outColumn = column;

	UTextBlock* numberText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(name));
	numberText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 30));
	numberText->SetColorAndOpacity(FSlateColor(numberColor));
	numberText->SetShadowOffset(FVector2D(0.0f, 1.0f));
	UVerticalBoxSlot* numberSlot = column->AddChildToVerticalBox(numberText);
	numberSlot->SetHorizontalAlignment(HAlign_Center);

	UTextBlock* labelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(FString(name) + TEXT("Label")));
	labelText->SetText(FText::FromString(label));
	labelText->SetFont(visor::Font(TEXT("ChakraPetch-SemiBold"), 11, 160));
	labelText->SetColorAndOpacity(FSlateColor(visor::TEXT_SUB));
	UVerticalBoxSlot* labelSlot = column->AddChildToVerticalBox(labelText);
	labelSlot->SetHorizontalAlignment(HAlign_Center);

	return numberText;
}

UWidget* UVisorMatchStateWidget::AddSeparator(UPanelWidget* row)
{
	USizeBox* separatorSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	separatorSize->SetWidthOverride(MATCH_STATE_SEPARATOR_SIZE.X);
	separatorSize->SetHeightOverride(MATCH_STATE_SEPARATOR_SIZE.Y);
	UHorizontalBoxSlot* separatorSlot = Cast<UHorizontalBoxSlot>(row->AddChild(separatorSize));
	separatorSlot->SetVerticalAlignment(VAlign_Center);

	UBorder* separator = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	mSeparators.Add(separator);
	separatorSize->AddChild(separator);
	return separatorSize;
}

void UVisorMatchStateWidget::OnRefreshAlive_Implementation(int32 numPlayersAlive, int32 numTeamsAlive, bool isTeamMatch)
{
	if (!mPlayersAliveText)
	{
		return;
	}

	mPlayersAliveText->SetText(FText::AsNumber(numPlayersAlive));
	mTeamsAliveText->SetText(FText::AsNumber(numTeamsAlive));

	const ESlateVisibility teamsVisibility = isTeamMatch ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	mTeamsColumn->SetVisibility(teamsVisibility);
	mTeamsSeparator->SetVisibility(teamsVisibility);
	mModuleSize->SetWidthOverride(MATCH_STATE_COLUMN_WIDTH * (isTeamMatch ? 3.0f : 2.0f));

	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UVisorMatchStateWidget::OnRefreshNumKills_Implementation(int32 numKills)
{
	if (mKillsText)
	{
		mKillsText->SetText(FText::AsNumber(numKills));
	}
}

void UVisorMatchStateWidget::ApplyModeColours()
{
	if (mGlowBorder)
		mGlowBorder->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(mAccent, 0.18f), 6.0f, 24.0f));
	if (mPanelBorder)
		mPanelBorder->SetBrush(visor::MakeRoundedBrush(mPanelFill, mAccent, 2.0f, 18.0f));
	if (mBottomLine)
		mBottomLine->SetBrushColor(mAccent);
	for (const auto& separator : mSeparators)
	{
		if (separator)
			separator->SetBrushColor(visor::WithAlpha(mAccent, MATCH_STATE_SEPARATOR_ALPHA));
	}
}
