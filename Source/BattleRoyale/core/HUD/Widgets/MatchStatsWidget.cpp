#include "MatchStatsWidget.h"

#include "BattleRoyale/core/HUD/Visor/VisorStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/SlateTypes.h"

namespace
{
	const FMargin MATCH_STATS_SCREEN_PADDING(96.0f, 84.0f);
	constexpr float MATCH_STATS_BLUR_STRENGTH = 20.0f;
	constexpr float MATCH_STATS_DARKEN_ALPHA = 0.6f;
	const FLinearColor MATCH_STATS_PANEL_FILL = FLinearColor::FromSRGBColor(FColor(8, 20, 34, 204));
	constexpr float MATCH_STATS_PANEL_RADIUS = 20.0f;
	constexpr float MATCH_STATS_ROW_HEIGHT = 88.0f;
	constexpr float MATCH_STATS_ROW_RADIUS = 10.0f;
	constexpr float MATCH_STATS_LOCAL_ROW_ALPHA = 0.14f;
	const FMargin MATCH_STATS_CELL_PADDING(28.0f, 0.0f);
	// Widths of name, kills, damage and time alive.
	constexpr float MATCH_STATS_COLUMN_WEIGHTS[] = { 2.2f, 1.0f, 1.0f, 1.4f };

	constexpr float MATCH_STATS_BUTTON_WIDTH = 450.0f;
	constexpr float MATCH_STATS_BUTTON_HEIGHT = 90.0f;
	// The arrow tip is a square turned 45 degrees behind the right edge and flattened.
	constexpr float MATCH_STATS_BUTTON_TIP_FLATTEN = 0.68f;

	const TCHAR* MATCH_STATS_FONT_BOLD = TEXT("ChakraPetch-Bold");
	const TCHAR* MATCH_STATS_FONT_SEMIBOLD = TEXT("ChakraPetch-SemiBold");
	const TCHAR* MATCH_STATS_FONT_TEXT = TEXT("BarlowSemiCondensed-SemiBold");

	FString FormatMatchTime(float seconds)
	{
		const auto totalSeconds = FMath::FloorToInt32(seconds);
		return FString::Printf(TEXT("%02d:%02d"), totalSeconds / 60, totalSeconds % 60);
	}

	void SetMatchStatsTextOrCollapse(UTextBlock* textBlock, const FString& text)
	{
		textBlock->SetText(FText::FromString(text));
		textBlock->SetVisibility(text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

UMatchStatsWidget::UMatchStatsWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Until the match is over for the local player.
	SetVisibility(ESlateVisibility::Collapsed);
	// AMenuHUD gives it the keyboard focus when it opens.
	SetIsFocusable(true);
}

TSharedRef<SWidget> UMatchStatsWidget::RebuildWidget()
{
	if (!WidgetTree)
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	if (!WidgetTree->RootWidget)
		BuildTree();
	return Super::RebuildWidget();
}

void UMatchStatsWidget::BuildTree()
{
	auto* root = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = root;

	auto* blur = WidgetTree->ConstructWidget<UBackgroundBlur>();
	blur->SetBlurStrength(MATCH_STATS_BLUR_STRENGTH);
	auto* blurSlot = root->AddChildToOverlay(blur);
	blurSlot->SetHorizontalAlignment(HAlign_Fill);
	blurSlot->SetVerticalAlignment(VAlign_Fill);

	auto* darken = WidgetTree->ConstructWidget<UBorder>();
	darken->SetBrushColor(visor::WithAlpha(FLinearColor::Black, MATCH_STATS_DARKEN_ALPHA));
	darken->SetPadding(MATCH_STATS_SCREEN_PADDING);
	darken->SetHorizontalAlignment(HAlign_Fill);
	darken->SetVerticalAlignment(VAlign_Fill);
	auto* darkenSlot = root->AddChildToOverlay(darken);
	darkenSlot->SetHorizontalAlignment(HAlign_Fill);
	darkenSlot->SetVerticalAlignment(VAlign_Fill);

	auto* column = WidgetTree->ConstructWidget<UVerticalBox>();
	darken->SetContent(column);
	BuildHeader(column);
	BuildPanel(column);
	BuildFooter(column);
}

void UMatchStatsWidget::BuildHeader(UVerticalBox* column)
{
	auto* header = WidgetTree->ConstructWidget<UHorizontalBox>();
	column->AddChildToVerticalBox(header);

	auto* result = WidgetTree->ConstructWidget<UVerticalBox>();
	header->AddChildToHorizontalBox(result)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	mTitleText = MakeText(FString(), visor::Font(MATCH_STATS_FONT_BOLD, 74.0f, 50), visor::DANGER);
	result->AddChildToVerticalBox(mTitleText);
	mSubtitleText = MakeText(FString(), visor::Font(MATCH_STATS_FONT_TEXT, 20.0f), visor::TEXT_SUB);
	result->AddChildToVerticalBox(mSubtitleText);

	auto* place = WidgetTree->ConstructWidget<UVerticalBox>();
	header->AddChildToHorizontalBox(place);
	auto* placeNumbers = WidgetTree->ConstructWidget<UHorizontalBox>();
	place->AddChildToVerticalBox(placeNumbers)->SetHorizontalAlignment(HAlign_Right);
	mPlacementText = MakeText(FString(), visor::Font(MATCH_STATS_FONT_BOLD, 84.0f), visor::TEXT_MAIN);
	placeNumbers->AddChildToHorizontalBox(mPlacementText);
	mNumTeamsText = MakeText(FString(), visor::Font(MATCH_STATS_FONT_SEMIBOLD, 30.0f), visor::TEXT_SUB);
	auto* numTeamsSlot = placeNumbers->AddChildToHorizontalBox(mNumTeamsText);
	numTeamsSlot->SetVerticalAlignment(VAlign_Bottom);
	numTeamsSlot->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 20.0f));
	auto* placeLabel = MakeText(TEXT("Puesto"), visor::Font(MATCH_STATS_FONT_TEXT, 18.0f), visor::TEXT_SUB);
	place->AddChildToVerticalBox(placeLabel)->SetHorizontalAlignment(HAlign_Right);
}

void UMatchStatsWidget::BuildPanel(UVerticalBox* column)
{
	auto* panel = WidgetTree->ConstructWidget<UBorder>();
	panel->SetBrush(visor::MakeRoundedBrush(MATCH_STATS_PANEL_FILL, visor::ACCENT, 1.5f, MATCH_STATS_PANEL_RADIUS));
	panel->SetPadding(FMargin(36.0f, 18.0f, 36.0f, 24.0f));
	column->AddChildToVerticalBox(panel)->SetPadding(FMargin(0.0f, 48.0f, 0.0f, 0.0f));

	mRows = WidgetTree->ConstructWidget<UVerticalBox>();
	panel->SetContent(mRows);
}

void UMatchStatsWidget::BuildFooter(UVerticalBox* column)
{
	auto* footer = WidgetTree->ConstructWidget<UHorizontalBox>();
	auto* footerSlot = column->AddChildToVerticalBox(footer);
	footerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	footerSlot->SetVerticalAlignment(VAlign_Bottom);

	mWaitText = MakeText(FString(), visor::Font(MATCH_STATS_FONT_TEXT, 20.0f), visor::TEXT_SUB);
	auto* waitSlot = footer->AddChildToHorizontalBox(mWaitText);
	waitSlot->SetVerticalAlignment(VAlign_Center);

	// Keeps the button on the right when there is no text.
	auto* gap = WidgetTree->ConstructWidget<USizeBox>();
	footer->AddChildToHorizontalBox(gap)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	mBackToMenu = MakeBackToMenuButton();
	footer->AddChildToHorizontalBox(mBackToMenu);
}

UWidget* UMatchStatsWidget::MakeBackToMenuButton()
{
	auto* size = WidgetTree->ConstructWidget<USizeBox>();
	size->SetWidthOverride(MATCH_STATS_BUTTON_WIDTH);
	size->SetHeightOverride(MATCH_STATS_BUTTON_HEIGHT);
	auto* layers = WidgetTree->ConstructWidget<UOverlay>();
	size->AddChild(layers);

	const auto tipSide = MATCH_STATS_BUTTON_HEIGHT / UE_SQRT_2;
	const auto tipWidth = MATCH_STATS_BUTTON_HEIGHT * 0.5f * MATCH_STATS_BUTTON_TIP_FLATTEN;

	auto* tipSize = WidgetTree->ConstructWidget<USizeBox>();
	tipSize->SetWidthOverride(tipSide);
	tipSize->SetHeightOverride(tipSide);
	tipSize->SetRenderScale(FVector2D(MATCH_STATS_BUTTON_TIP_FLATTEN, 1.0));
	mButtonTip = WidgetTree->ConstructWidget<UBorder>();
	mButtonTip->SetRenderTransformAngle(45.0f);
	tipSize->AddChild(mButtonTip);
	auto* tipSlot = layers->AddChildToOverlay(tipSize);
	tipSlot->SetHorizontalAlignment(HAlign_Right);
	tipSlot->SetVerticalAlignment(VAlign_Center);
	// Centred on the right edge of the body.
	tipSlot->SetPadding(FMargin(0.0f, 0.0f, tipWidth - tipSide * 0.5f, 0.0f));

	mButtonBody = WidgetTree->ConstructWidget<UBorder>();
	mButtonBody->SetPadding(FMargin(34.0f, 0.0f));
	mButtonBody->SetVerticalAlignment(VAlign_Center);
	auto* label = MakeText(TEXT("VOLVER AL MENÚ"), visor::Font(MATCH_STATS_FONT_BOLD, 24.0f, 30), visor::INK);
	label->SetShadowOffset(FVector2D::ZeroVector);
	mButtonBody->SetContent(label);
	auto* bodySlot = layers->AddChildToOverlay(mButtonBody);
	bodySlot->SetHorizontalAlignment(HAlign_Fill);
	bodySlot->SetVerticalAlignment(VAlign_Fill);
	bodySlot->SetPadding(FMargin(0.0f, 0.0f, tipWidth, 0.0f));
	SetButtonColour(visor::ACCENT);

	// Invisible, on top of the drawn shape: only takes the mouse.
	auto* button = WidgetTree->ConstructWidget<UButton>();
	FButtonStyle style;
	style.SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource()).SetDisabled(FSlateNoResource());
	button->SetStyle(style);
	button->OnClicked.AddUniqueDynamic(this, &ThisClass::OnButtonClicked);
	button->OnHovered.AddUniqueDynamic(this, &ThisClass::OnButtonHovered);
	button->OnUnhovered.AddUniqueDynamic(this, &ThisClass::OnButtonUnhovered);
	auto* buttonSlot = layers->AddChildToOverlay(button);
	buttonSlot->SetHorizontalAlignment(HAlign_Fill);
	buttonSlot->SetVerticalAlignment(VAlign_Fill);
	return size;
}

UTextBlock* UMatchStatsWidget::MakeText(const FString& text, const FSlateFontInfo& font, const FLinearColor& color)
{
	auto* textBlock = WidgetTree->ConstructWidget<UTextBlock>();
	textBlock->SetText(FText::FromString(text));
	textBlock->SetFont(font);
	textBlock->SetColorAndOpacity(FSlateColor(color));
	textBlock->SetShadowOffset(FVector2D(0.0, 1.0));
	return textBlock;
}

void UMatchStatsWidget::OnShowMatchStats_Implementation(const FMatchStatsData& matchStats)
{
	mStats = matchStats;
	// Shown before being in the viewport: the texts must exist.
	TakeWidget();
	RefreshResult();
	RefreshRows();
	RefreshFooter();
	SetVisibility(ESlateVisibility::Visible);
}

void UMatchStatsWidget::RefreshResult()
{
	const auto isSolo = mStats.Players.Num() <= 1;
	FString title;
	FString subtitle;
	if (mStats.DidWin)
	{
		title = TEXT("VICTORIA");
		subtitle = isSolo ? TEXT("Eres el último en pie") : TEXT("Sois el último equipo en pie");
	}
	else
	{
		title = isSolo ? TEXT("ELIMINADO") : TEXT("EQUIPO ELIMINADO");
		if (!mStats.KillerName.IsEmpty())
			subtitle = FString::Printf(TEXT("Eliminado por %s"), *mStats.KillerName);
	}

	mTitleText->SetText(FText::FromString(title));
	mTitleText->SetColorAndOpacity(FSlateColor(mStats.DidWin ? visor::HIGHLIGHT : visor::DANGER));
	SetMatchStatsTextOrCollapse(mSubtitleText, subtitle);
	mPlacementText->SetText(FText::AsNumber(mStats.Placement));
	SetMatchStatsTextOrCollapse(mNumTeamsText, mStats.NumTeams > 0 ? FString::Printf(TEXT("/ %d"), mStats.NumTeams) : FString());
}

void UMatchStatsWidget::RefreshRows()
{
	mRows->ClearChildren();
	mTotalRow = nullptr;

	const auto headerFont = visor::Font(MATCH_STATS_FONT_SEMIBOLD, 16.0f);
	const auto nameFont = visor::Font(MATCH_STATS_FONT_TEXT, 23.0f);
	const auto numberFont = visor::Font(MATCH_STATS_FONT_BOLD, 28.0f);

	auto* header = WidgetTree->ConstructWidget<UBorder>();
	header->SetBrushColor(FLinearColor::Transparent);
	header->SetPadding(FMargin(0.0f, 14.0f));
	mRows->AddChildToVerticalBox(header);
	AddCells(header, MakeText(TEXT("Jugador"), headerFont, visor::ACCENT), { TEXT("Bajas"), TEXT("Daño"), TEXT("Tiempo con vida") }, headerFont, visor::ACCENT);

	for (const auto& player : mStats.Players)
	{
		auto* nameCell = WidgetTree->ConstructWidget<UHorizontalBox>();
		nameCell->AddChildToHorizontalBox(MakeText(player.Name, nameFont, visor::TEXT_MAIN))->SetVerticalAlignment(VAlign_Center);
		if (player.IsLocalPlayer)
		{
			auto* tag = WidgetTree->ConstructWidget<UBorder>();
			tag->SetBrush(visor::MakeRoundedBrush(visor::ACCENT, visor::ACCENT, 0.0f, 4.0f));
			tag->SetPadding(FMargin(10.0f, 2.0f));
			auto* tagText = MakeText(TEXT("Tú"), visor::Font(MATCH_STATS_FONT_TEXT, 15.0f), visor::INK);
			tagText->SetShadowOffset(FVector2D::ZeroVector);
			tag->SetContent(tagText);
			auto* tagSlot = nameCell->AddChildToHorizontalBox(tag);
			tagSlot->SetVerticalAlignment(VAlign_Center);
			tagSlot->SetPadding(FMargin(16.0f, 0.0f, 0.0f, 0.0f));
		}

		auto* row = AddRow(player.IsLocalPlayer ? visor::WithAlpha(visor::ACCENT, MATCH_STATS_LOCAL_ROW_ALPHA) : FLinearColor::Transparent);
		AddCells(row, nameCell,
			{ FString::FromInt(player.NumKills), FString::FromInt(FMath::RoundToInt32(player.DamageDealt)), FormatMatchTime(player.TimeAlive) },
			numberFont, visor::TEXT_MAIN);
	}

	if (mStats.Players.Num() > 1)
	{
		mTotalRow = AddRow(FLinearColor::Transparent);
		AddCells(mTotalRow, MakeText(TEXT("Total del equipo"), nameFont, visor::TEXT_SUB),
			{ FString::FromInt(mStats.GetTotalKills()), FString::FromInt(FMath::RoundToInt32(mStats.GetTotalDamage())), FString() },
			numberFont, visor::TEXT_SUB);
	}
}

UBorder* UMatchStatsWidget::AddRow(const FLinearColor& fill)
{
	auto* height = WidgetTree->ConstructWidget<USizeBox>();
	height->SetHeightOverride(MATCH_STATS_ROW_HEIGHT);
	mRows->AddChildToVerticalBox(height);

	auto* row = WidgetTree->ConstructWidget<UBorder>();
	row->SetBrush(visor::MakeRoundedBrush(fill, FLinearColor::Transparent, 0.0f, MATCH_STATS_ROW_RADIUS));
	row->SetPadding(FMargin(0.0f));
	row->SetVerticalAlignment(VAlign_Center);
	height->AddChild(row);
	return row;
}

void UMatchStatsWidget::AddCells(UBorder* row, UWidget* nameCell, const TArray<FString>& values, const FSlateFontInfo& font, const FLinearColor& color)
{
	auto* cells = WidgetTree->ConstructWidget<UHorizontalBox>();
	row->SetContent(cells);

	const auto addCell = [cells](UWidget* cell, int32 columnIndex, EHorizontalAlignment alignment)
	{
		auto* cellSlot = cells->AddChildToHorizontalBox(cell);
		FSlateChildSize size(ESlateSizeRule::Fill);
		size.Value = MATCH_STATS_COLUMN_WEIGHTS[columnIndex];
		cellSlot->SetSize(size);
		cellSlot->SetHorizontalAlignment(alignment);
		cellSlot->SetVerticalAlignment(VAlign_Center);
		cellSlot->SetPadding(MATCH_STATS_CELL_PADDING);
	};

	addCell(nameCell, 0, HAlign_Left);
	for (auto i = 0; i < values.Num(); ++i)
		addCell(MakeText(values[i], font, color), i + 1, HAlign_Right);
}

void UMatchStatsWidget::RefreshFooter()
{
	if (!mBackToMenu)
		return;

	mBackToMenu->SetVisibility(mStats.CanLeave ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	FString wait;
	if (!mStats.CanLeave)
		wait = TEXT("Esperando al final de la partida");
	else if (!mStats.HasMatchEnded)
		wait = TEXT("La partida sigue en curso");
	SetMatchStatsTextOrCollapse(mWaitText, wait);
}

void UMatchStatsWidget::RequestBackToMenu()
{
	if (mWasExitRequested || !mStats.CanLeave)
		return;

	mWasExitRequested = true;
	OnBackToMenuRequested.Broadcast();
}

void UMatchStatsWidget::SetCanLeave(bool canLeave)
{
	mStats.CanLeave = canLeave;
	RefreshFooter();
}

void UMatchStatsWidget::NotifyMatchEnded()
{
	mStats.HasMatchEnded = true;
	SetCanLeave(true);
}

FString UMatchStatsWidget::GetTitle() const
{
	return mTitleText ? mTitleText->GetText().ToString() : FString();
}

FString UMatchStatsWidget::GetSubtitle() const
{
	return mSubtitleText ? mSubtitleText->GetText().ToString() : FString();
}

bool UMatchStatsWidget::IsTeamTotalShown() const
{
	return mTotalRow != nullptr;
}

bool UMatchStatsWidget::IsBackToMenuShown() const
{
	return mBackToMenu && mBackToMenu->GetVisibility() == ESlateVisibility::Visible;
}

void UMatchStatsWidget::SetButtonColour(const FLinearColor& color)
{
	mButtonBody->SetBrushColor(color);
	mButtonTip->SetBrushColor(color);
}

void UMatchStatsWidget::OnButtonClicked()
{
	RequestBackToMenu();
}

void UMatchStatsWidget::OnButtonHovered()
{
	SetButtonColour(FLinearColor::White);
}

void UMatchStatsWidget::OnButtonUnhovered()
{
	SetButtonColour(visor::ACCENT);
}
