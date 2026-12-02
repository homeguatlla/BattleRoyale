#include "VisorAnnouncementWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	// Shear of the angled cuts, in degrees.
	constexpr float ANNOUNCEMENT_SHEAR_ANGLE = -16.0f;
	constexpr float ANNOUNCEMENT_ANIMATION_RATE = 1.0f / 30.0f;
	constexpr float ANNOUNCEMENT_PANEL_RADIUS = 3.0f;
	constexpr float ANNOUNCEMENT_GLOW_RADIUS = 10.0f;
	constexpr float ANNOUNCEMENT_GLOW_SPREAD = 4.0f;
	constexpr float ANNOUNCEMENT_SLASH_WIDTH = 3.0f;

	constexpr float ANNOUNCEMENT_BAND_ALPHA = 0.35f;
	constexpr float ANNOUNCEMENT_BAND_EDGE_THICKNESS = 2.0f;
	constexpr float ANNOUNCEMENT_BAND_EDGE_ALPHA = 0.8f;
	const FMargin ANNOUNCEMENT_BAND_CONTENT_PADDING(0.0f, 18.0f);
	constexpr float ANNOUNCEMENT_BAND_OPEN_DURATION = 0.25f;
	constexpr float ANNOUNCEMENT_BAND_CONTENT_DELAY = 0.15f;
	constexpr float ANNOUNCEMENT_BAND_CONTENT_DURATION = 0.35f;
	constexpr float ANNOUNCEMENT_BAND_CONTENT_SCALE = 1.3f;
	// Blink while appearing, like a hologram losing signal.
	constexpr float ANNOUNCEMENT_BAND_FLICKER_FREQUENCY = 30.0f;

	FWidgetTransform MakeAnnouncementShear()
	{
		FWidgetTransform transform;
		transform.Shear = FVector2D(ANNOUNCEMENT_SHEAR_ANGLE, 0.0f);
		return transform;
	}
}

TSharedRef<SWidget> UVisorAnnouncementWidget::RebuildWidget()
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

void UVisorAnnouncementWidget::NativeDestruct()
{
	StopAnimation();
	Super::NativeDestruct();
}

void UVisorAnnouncementWidget::StartAnimation()
{
	UWorld* world = GetWorld();
	if (world && !world->GetTimerManager().IsTimerActive(mAnimationTimer))
	{
		world->GetTimerManager().SetTimer(
			mAnimationTimer,
			FTimerDelegate::CreateWeakLambda(this, [this]() { TickAnimation(ANNOUNCEMENT_ANIMATION_RATE); }),
			ANNOUNCEMENT_ANIMATION_RATE,
			true);
	}
}

void UVisorAnnouncementWidget::StopAnimation()
{
	if (const UWorld* world = GetWorld())
	{
		world->GetTimerManager().ClearTimer(mAnimationTimer);
	}
}

UOverlay* UVisorAnnouncementWidget::MakeAngledPanel(const FString& name, const FLinearColor& fill, const FLinearColor& outline, float glowAlpha)
{
	UOverlay* overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName(name));

	UBorder* glowBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), FName(name + TEXT("Glow")));
	glowBorder->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(outline, glowAlpha), ANNOUNCEMENT_GLOW_SPREAD, ANNOUNCEMENT_GLOW_RADIUS));
	glowBorder->SetRenderTransform(MakeAnnouncementShear());
	UOverlaySlot* glowSlot = overlay->AddChildToOverlay(glowBorder);
	glowSlot->SetHorizontalAlignment(HAlign_Fill);
	glowSlot->SetVerticalAlignment(VAlign_Fill);
	glowSlot->SetPadding(FMargin(-ANNOUNCEMENT_GLOW_SPREAD));

	UBorder* panelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), FName(name + TEXT("Panel")));
	panelBorder->SetBrush(visor::MakeRoundedBrush(fill, outline, 1.5f, ANNOUNCEMENT_PANEL_RADIUS));
	panelBorder->SetRenderTransform(MakeAnnouncementShear());
	UOverlaySlot* panelSlot = overlay->AddChildToOverlay(panelBorder);
	panelSlot->SetHorizontalAlignment(HAlign_Fill);
	panelSlot->SetVerticalAlignment(VAlign_Fill);

	return overlay;
}

void UVisorAnnouncementWidget::SetAngledPanelContent(UOverlay* panel, UWidget* content, const FMargin& contentPadding)
{
	UOverlaySlot* contentSlot = panel->AddChildToOverlay(content);
	contentSlot->SetHorizontalAlignment(HAlign_Center);
	contentSlot->SetVerticalAlignment(VAlign_Center);
	contentSlot->SetPadding(contentPadding);
}

UWidget* UVisorAnnouncementWidget::MakeSlash(const FString& name, const FLinearColor& color, float height)
{
	USizeBox* slashSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(name));
	slashSize->SetWidthOverride(ANNOUNCEMENT_SLASH_WIDTH);
	slashSize->SetHeightOverride(height);
	slashSize->SetRenderTransform(MakeAnnouncementShear());

	UBorder* slash = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), FName(name + TEXT("Fill")));
	slash->SetBrushColor(color);
	slashSize->AddChild(slash);
	return slashSize;
}

UTextBlock* UVisorAnnouncementWidget::MakeText(const FString& name, const FString& text, const FSlateFontInfo& font, const FLinearColor& color)
{
	UTextBlock* textBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(name));
	textBlock->SetText(FText::FromString(text));
	textBlock->SetFont(font);
	textBlock->SetColorAndOpacity(FSlateColor(color));
	textBlock->SetShadowOffset(FVector2D(0.0f, 1.0f));
	return textBlock;
}

UVerticalBox* UVisorAnnouncementWidget::BuildBand(const FLinearColor& edgeColor)
{
	UOverlay* root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = root;

	UOverlay* band = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Band"));
	UOverlaySlot* bandSlot = root->AddChildToOverlay(band);
	bandSlot->SetHorizontalAlignment(HAlign_Fill);
	bandSlot->SetVerticalAlignment(VAlign_Fill);
	mBand = band;

	UBorder* bandFill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BandFill"));
	bandFill->SetBrushColor(visor::WithAlpha(FLinearColor::Black, ANNOUNCEMENT_BAND_ALPHA));
	UOverlaySlot* fillSlot = band->AddChildToOverlay(bandFill);
	fillSlot->SetHorizontalAlignment(HAlign_Fill);
	fillSlot->SetVerticalAlignment(VAlign_Fill);

	AddBandEdgeLine(band, TEXT("TopLine"), VAlign_Top, edgeColor);
	AddBandEdgeLine(band, TEXT("BottomLine"), VAlign_Bottom, edgeColor);

	UVerticalBox* column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	UOverlaySlot* columnSlot = root->AddChildToOverlay(column);
	columnSlot->SetHorizontalAlignment(HAlign_Center);
	columnSlot->SetVerticalAlignment(VAlign_Center);
	columnSlot->SetPadding(ANNOUNCEMENT_BAND_CONTENT_PADDING);
	mBandContent = column;

	return column;
}

void UVisorAnnouncementWidget::AddBandEdgeLine(UOverlay* band, const TCHAR* name, EVerticalAlignment edge, const FLinearColor& color)
{
	USizeBox* lineSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(name));
	lineSize->SetHeightOverride(ANNOUNCEMENT_BAND_EDGE_THICKNESS);
	UOverlaySlot* lineSlot = band->AddChildToOverlay(lineSize);
	lineSlot->SetHorizontalAlignment(HAlign_Fill);
	lineSlot->SetVerticalAlignment(edge);

	UBorder* line = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), FName(FString(name) + TEXT("Fill")));
	line->SetBrushColor(visor::WithAlpha(color, ANNOUNCEMENT_BAND_EDGE_ALPHA));
	lineSize->AddChild(line);
}

bool UVisorAnnouncementWidget::AnimateBand(float age, bool flicker)
{
	if (!mBand || !mBandContent)
	{
		return true;
	}

	const float bandOpen = FMath::Clamp(age / ANNOUNCEMENT_BAND_OPEN_DURATION, 0.0f, 1.0f);
	mBand->SetRenderScale(FVector2D(1.0f, 1.0f - FMath::Square(1.0f - bandOpen)));

	const float contentAppear = FMath::Clamp((age - ANNOUNCEMENT_BAND_CONTENT_DELAY) / ANNOUNCEMENT_BAND_CONTENT_DURATION, 0.0f, 1.0f);
	const float contentEase = 1.0f - FMath::Square(1.0f - contentAppear);
	const float blink = flicker && contentAppear < 1.0f ? 0.6f + 0.4f * FMath::Abs(FMath::Sin(age * ANNOUNCEMENT_BAND_FLICKER_FREQUENCY)) : 1.0f;
	mBandContent->SetRenderScale(FVector2D(FMath::Lerp(ANNOUNCEMENT_BAND_CONTENT_SCALE, 1.0f, contentEase)));
	mBandContent->SetRenderOpacity(contentAppear * blink);

	return bandOpen >= 1.0f && contentAppear >= 1.0f;
}
