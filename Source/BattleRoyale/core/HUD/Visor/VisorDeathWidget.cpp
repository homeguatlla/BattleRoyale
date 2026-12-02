#include "VisorDeathWidget.h"

#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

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

	UTextBlock* title = MakeText(TEXT("Title"), TEXT("ELIMINADO"), visor::Font(TEXT("ChakraPetch-Bold"), 56, 200), visor::DANGER);
	column->AddChildToVerticalBox(title)->SetHorizontalAlignment(HAlign_Center);

	mKillerText = MakeText(TEXT("Killer"), FString(), visor::Font(TEXT("ChakraPetch-SemiBold"), 16, 150), visor::TEXT_MAIN);
	mKillerText->SetVisibility(ESlateVisibility::Collapsed);
	column->AddChildToVerticalBox(mKillerText)->SetHorizontalAlignment(HAlign_Center);
}

void UVisorDeathWidget::OnAnnounceLocalDeath_Implementation(const FString& killerName)
{
	if (!mKillerText)
	{
		return;
	}

	mKillerText->SetText(FText::FromString(FString::Printf(TEXT("por %s"), *killerName)));
	mKillerText->SetVisibility(killerName.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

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

void UVisorDeathWidget::TickAnimation(float deltaTime)
{
	mAge += deltaTime;
	if (AnimateBand(mAge, true))
	{
		StopAnimation();
	}
}
