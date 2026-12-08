#include "VisorSuitModeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"

namespace
{
	// Same corner as the ping, which hides in combat.
	const FVector2D SUIT_MODE_TAG_POSITION(32.0f, 24.0f);
	constexpr float SUIT_MODE_CORNER_MARGIN = 20.0f;
	constexpr float SUIT_MODE_CORNER_ARM = 40.0f;
	constexpr float SUIT_MODE_CORNER_THICKNESS = 2.0f;
	constexpr float SUIT_MODE_CORNER_ALPHA = 0.7f;
}

UVisorSuitModeWidget::UVisorSuitModeWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// The whole visor: the brackets sit in its corners.
	Anchors = FAnchors(0.0f, 0.0f, 1.0f, 1.0f);
	Alignment = FVector2D::ZeroVector;
	Position = FVector2D::ZeroVector;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

bool UVisorSuitModeWidget::IsModeTagVisible() const
{
	return mTag && mTag->GetVisibility() != ESlateVisibility::Collapsed;
}

FText UVisorSuitModeWidget::GetModeTagText() const
{
	return mTagText ? mTagText->GetText() : FText::GetEmpty();
}

int32 UVisorSuitModeWidget::GetNumVisibleCorners() const
{
	return mCorners.FilterByPredicate([](const TObjectPtr<UWidget>& corner)
	{
		return corner && corner->GetVisibility() != ESlateVisibility::Collapsed;
	}).Num();
}

TSharedRef<SWidget> UVisorSuitModeWidget::RebuildWidget()
{
	if (!WidgetTree)
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	if (!WidgetTree->RootWidget)
		BuildTree();
	return Super::RebuildWidget();
}

void UVisorSuitModeWidget::ApplyModeColours()
{
	if (mTag)
		mTag->SetBrush(visor::MakeRoundedBrush(visor::WithAlpha(mAccent, 0.85f), FLinearColor::Transparent, 0.0f, 3.0f));
	for (const auto& line : mCornerLines)
		line->SetBrushColor(visor::WithAlpha(mAccent, SUIT_MODE_CORNER_ALPHA));
	RefreshMarks();
}

void UVisorSuitModeWidget::BuildTree()
{
	auto* canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = canvas;

	mTag = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Tag"));
	mTag->SetPadding(FMargin(8.0f, 1.0f));
	auto* tagSlot = canvas->AddChildToCanvas(mTag);
	tagSlot->SetAutoSize(true);
	tagSlot->SetPosition(SUIT_MODE_TAG_POSITION);

	mTagText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TagText"));
	mTagText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 12, 200));
	mTagText->SetColorAndOpacity(FSlateColor(visor::INK));
	mTagText->SetText(FText::FromString(TEXT("COMBATE")));
	mTag->SetContent(mTagText);

	for (const auto& corner : { FVector2D(0.0f, 0.0f), FVector2D(1.0f, 0.0f), FVector2D(0.0f, 1.0f), FVector2D(1.0f, 1.0f) })
		AddCorner(canvas, corner);

	ApplyModeColours();
}

void UVisorSuitModeWidget::AddCorner(UCanvasPanel* canvas, const FVector2D& corner)
{
	// A square in the visor corner with an L along its outer sides.
	auto* cornerCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	auto* cornerSlot = canvas->AddChildToCanvas(cornerCanvas);
	cornerSlot->SetAnchors(FAnchors(corner.X, corner.Y));
	cornerSlot->SetAlignment(corner);
	cornerSlot->SetAutoSize(false);
	cornerSlot->SetSize(FVector2D(SUIT_MODE_CORNER_ARM));
	cornerSlot->SetPosition(FVector2D(SUIT_MODE_CORNER_MARGIN) * (FVector2D(1.0f) - corner * 2.0f));
	mCorners.Add(cornerCanvas);

	const auto edge = SUIT_MODE_CORNER_ARM - SUIT_MODE_CORNER_THICKNESS;
	AddLine(cornerCanvas, FVector2D(0.0f, corner.Y * edge), FVector2D(SUIT_MODE_CORNER_ARM, SUIT_MODE_CORNER_THICKNESS));
	AddLine(cornerCanvas, FVector2D(corner.X * edge, 0.0f), FVector2D(SUIT_MODE_CORNER_THICKNESS, SUIT_MODE_CORNER_ARM));
}

UBorder* UVisorSuitModeWidget::AddLine(UCanvasPanel* canvas, const FVector2D& position, const FVector2D& size)
{
	auto* line = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	mCornerLines.Add(line);
	auto* lineSlot = canvas->AddChildToCanvas(line);
	lineSlot->SetAutoSize(false);
	lineSlot->SetPosition(position);
	lineSlot->SetSize(size);
	return line;
}

void UVisorSuitModeWidget::RefreshMarks()
{
	const auto visibility = GetSuitMode() == ESuitMode::Combat ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (mTag)
		mTag->SetVisibility(visibility);
	for (const auto& corner : mCorners)
		corner->SetVisibility(visibility);
}
