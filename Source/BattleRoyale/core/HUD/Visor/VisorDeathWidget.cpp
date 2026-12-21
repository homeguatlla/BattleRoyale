#include "VisorDeathWidget.h"

#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	// While spectating, the band moves up to a thin strip near the top edge of the visor.
	constexpr float DEATH_BAND_COMPACT_ANCHOR_Y = 0.1f;
}

UVisorDeathWidget::UVisorDeathWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Whole width, slightly above the centre (same place as the victory band).
	Anchors = FAnchors(0.0f, 0.4f, 1.0f, 0.4f);
	Alignment = FVector2D(0.5f, 0.5f);
	Position = FVector2D::ZeroVector;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UVisorDeathWidget::BuildTree()
{
	UVerticalBox* column = BuildBand(visor::DANGER);

	mTitleText = MakeText(TEXT("Title"), TEXT("ELIMINADO"), visor::Font(TEXT("ChakraPetch-Bold"), 56, 200), visor::DANGER);
	column->AddChildToVerticalBox(mTitleText)->SetHorizontalAlignment(HAlign_Center);

	mKillerText = MakeText(TEXT("Killer"), FString(), visor::Font(TEXT("ChakraPetch-SemiBold"), 16, 150), visor::TEXT_MAIN);
	mKillerText->SetVisibility(ESlateVisibility::Collapsed);
	column->AddChildToVerticalBox(mKillerText)->SetHorizontalAlignment(HAlign_Center);

	mSpectatingText = MakeText(TEXT("Spectating"), FString(), visor::Font(TEXT("ChakraPetch-Bold"), 18, 150), visor::TEXT_MAIN);
	mSpectatingText->SetVisibility(ESlateVisibility::Collapsed);
	column->AddChildToVerticalBox(mSpectatingText)->SetHorizontalAlignment(HAlign_Center);
}

void UVisorDeathWidget::OnAnnounceLocalDeath_Implementation(const FString& killerName)
{
	if (!mKillerText)
	{
		return;
	}

	mKillerText->SetText(FText::FromString(FString::Printf(TEXT("por %s"), *killerName)));
	// The compact strip (spectating) shows only its own line.
	mKillerText->SetVisibility(killerName.IsEmpty() || mIsCompact ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	// Sent again when the killer's name arrives: only fill it in.
	if (IsVisible())
	{
		return;
	}

	mAge = 0.0f;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	TickAnimation(0.0f);
	StartAnimation();
}

void UVisorDeathWidget::OnAnnounceSpectating_Implementation(const FString& targetName)
{
	mSpectatingLabel = FString::Printf(TEXT("ELIMINADO \u00B7 OBSERVANDO A %s"), *targetName);
	mIsCompact = true;
	if (!mSpectatingText)
		return;

	mTitleText->SetVisibility(ESlateVisibility::Collapsed);
	mKillerText->SetVisibility(ESlateVisibility::Collapsed);
	mSpectatingText->SetText(FText::FromString(mSpectatingLabel));
	mSpectatingText->SetVisibility(ESlateVisibility::HitTestInvisible);

	// The module sits on the visor canvas: move it up so the spectated match shows.
	if (auto* canvasSlot = Cast<UCanvasPanelSlot>(Slot))
	{
		canvasSlot->SetAnchors(FAnchors(0.0f, DEATH_BAND_COMPACT_ANCHOR_Y, 1.0f, DEATH_BAND_COMPACT_ANCHOR_Y));
		canvasSlot->SetAlignment(FVector2D(0.5f, 0.0f));
	}

	if (!IsVisible())
	{
		mAge = 0.0f;
		SetVisibility(ESlateVisibility::HitTestInvisible);
		TickAnimation(0.0f);
		StartAnimation();
	}
}

bool UVisorDeathWidget::IsCompact() const
{
	return mIsCompact;
}

FString UVisorDeathWidget::GetSpectatingText() const
{
	return mSpectatingLabel;
}

void UVisorDeathWidget::TickAnimation(float deltaTime)
{
	mAge += deltaTime;
	if (AnimateBand(mAge, true))
	{
		StopAnimation();
	}
}
