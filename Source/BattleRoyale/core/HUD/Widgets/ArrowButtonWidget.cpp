#include "ArrowButtonWidget.h"

#include "BattleRoyale/core/HUD/Visor/VisorStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Styling/SlateTypes.h"

namespace
{
	constexpr float ARROW_BUTTON_WIDTH = 450.0f;
	constexpr float ARROW_BUTTON_HEIGHT = 90.0f;
	// The arrow tip is a square turned 45 degrees behind the right edge and flattened.
	constexpr float ARROW_BUTTON_TIP_FLATTEN = 0.68f;
	// Opaque: a transparent button would show the square of the tip.
	const FLinearColor ARROW_BUTTON_LOCKED_COLOUR = FLinearColor::FromSRGBColor(FColor(32, 118, 138));
}

void UArrowButtonWidget::Setup(const FString& label, float fontSize, int32 letterSpacing)
{
	mLabel = label;
	mFontSize = fontSize;
	mLetterSpacing = letterSpacing;
}

void UArrowButtonWidget::SetLocked(bool isLocked)
{
	mIsLocked = isLocked;
	if (mButton)
		RefreshLocked();
}

void UArrowButtonWidget::RefreshLocked()
{
	mButton->SetIsEnabled(!mIsLocked);
	SetColour(mIsLocked ? ARROW_BUTTON_LOCKED_COLOUR : visor::ACCENT);
}

void UArrowButtonWidget::BuildTree()
{
	auto* size = WidgetTree->ConstructWidget<USizeBox>();
	WidgetTree->RootWidget = size;
	size->SetWidthOverride(ARROW_BUTTON_WIDTH);
	size->SetHeightOverride(ARROW_BUTTON_HEIGHT);
	auto* layers = WidgetTree->ConstructWidget<UOverlay>();
	size->AddChild(layers);

	const auto tipSide = ARROW_BUTTON_HEIGHT / UE_SQRT_2;
	const auto tipWidth = ARROW_BUTTON_HEIGHT * 0.5f * ARROW_BUTTON_TIP_FLATTEN;

	auto* tipSize = WidgetTree->ConstructWidget<USizeBox>();
	tipSize->SetWidthOverride(tipSide);
	tipSize->SetHeightOverride(tipSide);
	tipSize->SetRenderScale(FVector2D(ARROW_BUTTON_TIP_FLATTEN, 1.0));
	mTip = WidgetTree->ConstructWidget<UBorder>();
	mTip->SetRenderTransformAngle(45.0f);
	tipSize->AddChild(mTip);
	auto* tipSlot = layers->AddChildToOverlay(tipSize);
	tipSlot->SetHorizontalAlignment(HAlign_Right);
	tipSlot->SetVerticalAlignment(VAlign_Center);
	// Centred on the right edge of the body.
	tipSlot->SetPadding(FMargin(0.0f, 0.0f, tipWidth - tipSide * 0.5f, 0.0f));

	mBody = WidgetTree->ConstructWidget<UBorder>();
	mBody->SetPadding(FMargin(34.0f, 0.0f));
	mBody->SetVerticalAlignment(VAlign_Center);
	auto* label = MakeText(mLabel, visor::Font(TEXT("ChakraPetch-Bold"), mFontSize, mLetterSpacing), visor::INK);
	label->SetShadowOffset(FVector2D::ZeroVector);
	mBody->SetContent(label);
	auto* bodySlot = layers->AddChildToOverlay(mBody);
	bodySlot->SetHorizontalAlignment(HAlign_Fill);
	bodySlot->SetVerticalAlignment(VAlign_Fill);
	bodySlot->SetPadding(FMargin(0.0f, 0.0f, tipWidth, 0.0f));

	// Invisible, on top of the drawn shape: only takes the mouse.
	mButton = WidgetTree->ConstructWidget<UButton>();
	FButtonStyle style;
	style.SetNormal(FSlateNoResource()).SetHovered(FSlateNoResource()).SetPressed(FSlateNoResource()).SetDisabled(FSlateNoResource());
	mButton->SetStyle(style);
	mButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnButtonClicked);
	mButton->OnHovered.AddUniqueDynamic(this, &ThisClass::OnButtonHovered);
	mButton->OnUnhovered.AddUniqueDynamic(this, &ThisClass::OnButtonUnhovered);
	auto* buttonSlot = layers->AddChildToOverlay(mButton);
	buttonSlot->SetHorizontalAlignment(HAlign_Fill);
	buttonSlot->SetVerticalAlignment(VAlign_Fill);
	RefreshLocked();
}

void UArrowButtonWidget::SetColour(const FLinearColor& color)
{
	mBody->SetBrushColor(color);
	mTip->SetBrushColor(color);
}

void UArrowButtonWidget::OnButtonClicked()
{
	OnPressed.Broadcast();
}

void UArrowButtonWidget::OnButtonHovered()
{
	if (!mIsLocked)
		SetColour(FLinearColor::White);
}

void UArrowButtonWidget::OnButtonUnhovered()
{
	if (!mIsLocked)
		SetColour(visor::ACCENT);
}
