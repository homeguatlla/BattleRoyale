#include "VisorPickupPromptWidget.h"

#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	// Pill from the mockups: 38 px high, 12 px corners, key disc of 28 px.
	constexpr float PICKUP_PILL_HEIGHT = 38.0f;
	constexpr float PICKUP_PILL_RADIUS = 12.0f;
	constexpr float PICKUP_KEY_SIZE = 28.0f;
	constexpr float PICKUP_GLOW_SPREAD = 5.0f;
	constexpr float PICKUP_TICK_RATE = 1.0f / 30.0f;
	// Seconds of a full fade in / out.
	constexpr float PICKUP_FADE_IN_TIME = 0.12f;
	constexpr float PICKUP_FADE_OUT_TIME = 0.2f;
}

UVisorPickupPromptWidget::UVisorPickupPromptWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Down and right of the crosshair, as in the mockups (50, 62 px from the screen centre).
	Anchors = FAnchors(0.5f, 0.5f);
	Alignment = FVector2D(0.0f, 0.0f);
	Position = FVector2D(50.0f, 62.0f);
	SetVisibility(ESlateVisibility::Collapsed);
}

TSharedRef<SWidget> UVisorPickupPromptWidget::RebuildWidget()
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

void UVisorPickupPromptWidget::NativeDestruct()
{
	if (const UWorld* world = GetWorld())
	{
		world->GetTimerManager().ClearTimer(mFadeTimer);
	}
	Super::NativeDestruct();
}

void UVisorPickupPromptWidget::BuildTree()
{
	UOverlay* overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("PromptOverlay"));
	WidgetTree->RootWidget = overlay;

	UBorder* glow = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Glow"));
	mGlow = glow;
	UOverlaySlot* glowSlot = overlay->AddChildToOverlay(glow);
	glowSlot->SetHorizontalAlignment(HAlign_Fill);
	glowSlot->SetVerticalAlignment(VAlign_Fill);
	glowSlot->SetPadding(FMargin(-PICKUP_GLOW_SPREAD));

	USizeBox* pillSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PillSize"));
	pillSize->SetHeightOverride(PICKUP_PILL_HEIGHT);
	overlay->AddChildToOverlay(pillSize);

	UBorder* pill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Pill"));
	mPill = pill;
	pill->SetPadding(FMargin(5.0f, 0.0f, 22.0f, 0.0f));
	pill->SetVerticalAlignment(VAlign_Center);
	pillSize->AddChild(pill);

	UHorizontalBox* row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	pill->SetContent(row);

	// Key disc.
	row->AddChildToHorizontalBox(MakeKeyDisc(PICKUP_KEY_SIZE, mKeyText))->SetVerticalAlignment(VAlign_Center);
	mKeyText->SetText(KeyLabel);

	// "Recoger" + object name.
	mActionText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Action"));
	mActionText->SetFont(visor::Font(TEXT("ChakraPetch-SemiBold"), 17));
	mActionText->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
	mActionText->SetShadowOffset(FVector2D(0.0f, 1.0f));
	mActionText->SetText(ActionLabel);
	UHorizontalBoxSlot* actionSlot = row->AddChildToHorizontalBox(mActionText);
	actionSlot->SetVerticalAlignment(VAlign_Center);
	actionSlot->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 0.0f));

	mObjectText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Object"));
	mObjectText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 17));
	mObjectText->SetColorAndOpacity(FSlateColor(visor::HIGHLIGHT));
	mObjectText->SetShadowOffset(FVector2D(0.0f, 1.0f));
	UHorizontalBoxSlot* objectSlot = row->AddChildToHorizontalBox(mObjectText);
	objectSlot->SetVerticalAlignment(VAlign_Center);
	objectSlot->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
	ApplyModeColours();
	ApplyOpacity();
}

void UVisorPickupPromptWidget::OnShowPickupPrompt_Implementation(const FPickupPromptData& data)
{
	if (!mObjectText)
		return;

	// Pickable names are asset-like ("AssaultRifle"): show them as "Assault Rifle".
	const auto objectName = data.Name.IsNone() ? FString() : FName::NameToDisplayString(data.Name.ToString(), false);
	mObjectText->SetText(FText::FromString(objectName));
	mObjectText->SetVisibility(objectName.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	mKeyText->SetText(UGameplayBlueprintFunctionLibrary::GetInputKeyLabel(GetOwningPlayerPawn(),
		GET_FUNCTION_NAME_CHECKED(ACharacterBase, OnInputActionPickUp), KeyLabel));
	mActionText->SetText(ActionLabel);

	mHasTarget = true;
	RefreshPrompt();
}

void UVisorPickupPromptWidget::OnHidePickupPrompt_Implementation()
{
	mHasTarget = false;
	RefreshPrompt();
}

void UVisorPickupPromptWidget::OnSuitModeChanged_Implementation(ESuitMode suitMode)
{
	Super::OnSuitModeChanged_Implementation(suitMode);
	RefreshPrompt();
}

void UVisorPickupPromptWidget::RefreshPrompt()
{
	const auto isShown = mHasTarget && GetSuitMode() == ESuitMode::Combat;
	if (isShown)
		SetVisibility(ESlateVisibility::HitTestInvisible);
	FadeTo(isShown ? 1.0f : 0.0f);
}

void UVisorPickupPromptWidget::ApplyOpacity()
{
	// On the contents: the opacity of the module itself follows the suit mode (UVisorModuleWidget).
	if (WidgetTree && WidgetTree->RootWidget)
		WidgetTree->RootWidget->SetRenderOpacity(mOpacity);
}

void UVisorPickupPromptWidget::FadeTo(float targetOpacity)
{
	mTargetOpacity = targetOpacity;
	const UWorld* world = GetWorld();
	if (!world)
	{
		mOpacity = targetOpacity;
		ApplyOpacity();
		return;
	}
	if (!world->GetTimerManager().IsTimerActive(mFadeTimer))
	{
		world->GetTimerManager().SetTimer(mFadeTimer, this, &ThisClass::TickFade, PICKUP_TICK_RATE, true);
	}
}

void UVisorPickupPromptWidget::TickFade()
{
	const float fadeTime = mTargetOpacity > mOpacity ? PICKUP_FADE_IN_TIME : PICKUP_FADE_OUT_TIME;
	mOpacity = FMath::FInterpConstantTo(mOpacity, mTargetOpacity, PICKUP_TICK_RATE, 1.0f / fadeTime);
	ApplyOpacity();

	if (FMath::IsNearlyEqual(mOpacity, mTargetOpacity))
	{
		mOpacity = mTargetOpacity;
		if (mOpacity <= 0.0f)
		{
			SetVisibility(ESlateVisibility::Collapsed);
		}
		if (const UWorld* world = GetWorld())
		{
			world->GetTimerManager().ClearTimer(mFadeTimer);
		}
	}
}

void UVisorPickupPromptWidget::ApplyModeColours()
{
	if (mGlow)
		mGlow->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(mAccent, 0.18f),
			PICKUP_GLOW_SPREAD, PICKUP_PILL_RADIUS + PICKUP_GLOW_SPREAD));
	if (mPill)
		mPill->SetBrush(visor::MakeRoundedBrush(mPanelFill, mAccent, 1.5f, PICKUP_PILL_RADIUS));
}
