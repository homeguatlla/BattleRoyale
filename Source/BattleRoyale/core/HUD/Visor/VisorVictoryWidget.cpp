#include "VisorVictoryWidget.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

UVisorVictoryWidget::UVisorVictoryWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Whole width, slightly above the centre.
	Anchors = FAnchors(0.0f, 0.4f, 1.0f, 0.4f);
	Alignment = FVector2D(0.5f, 0.5f);
	Position = FVector2D::ZeroVector;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UVisorVictoryWidget::BuildTree()
{
	UVerticalBox* column = BuildBand(visor::HIGHLIGHT);

	UTextBlock* title = MakeText(TEXT("Title"), TEXT("VICTORIA"), visor::Font(TEXT("ChakraPetch-Bold"), 56, 200), visor::HIGHLIGHT);
	column->AddChildToVerticalBox(title)->SetHorizontalAlignment(HAlign_Center);

	UTextBlock* subtitle = MakeText(TEXT("Subtitle"), TEXT("FIN DE LA PARTIDA"), visor::Font(TEXT("ChakraPetch-SemiBold"), 14, 300), visor::TEXT_SUB);
	column->AddChildToVerticalBox(subtitle)->SetHorizontalAlignment(HAlign_Center);
}

void UVisorVictoryWidget::OnAnnouncePlayerWon_Implementation()
{
	if (IsVisible())
	{
		return;
	}

	mAge = 0.0f;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	TickAnimation(0.0f);
	StartAnimation();
}

void UVisorVictoryWidget::TickAnimation(float deltaTime)
{
	mAge += deltaTime;
	if (AnimateBand(mAge, false))
	{
		StopAnimation();
	}
}
