#include "VisorModuleWidget.h"

#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Character/Components/SuitComponent.h"
#include "VisorLayer.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace
{
	constexpr float VISOR_MODULE_FADE_RATE = 1.0f / 60.0f;
}

void UVisorModuleWidget::OnSuitModeChanged_Implementation(ESuitMode suitMode)
{
	if (suitMode == mSuitMode)
		return;
	SetSuitMode(suitMode);
	ApplyModeColours();
	StartFading();
}

void UVisorModuleWidget::SetVisorLayer(UVisorLayer* visorLayer)
{
	mVisorLayer = visorLayer;
}

UVisorLayer* UVisorModuleWidget::GetVisorLayer() const
{
	return mVisorLayer.Get();
}

USizeBox* UVisorModuleWidget::MakeKeyDisc(float size, UTextBlock*& outKeyText)
{
	auto* keySize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("KeySize"));
	keySize->SetWidthOverride(size);
	keySize->SetHeightOverride(size);

	auto* keyDisc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("KeyDisc"));
	keyDisc->SetBrush(visor::MakeRoundedBrush(visor::TEXT_MAIN, FLinearColor::Transparent, 0.0f, size * 0.5f));
	keyDisc->SetPadding(FMargin(0.0f));
	keyDisc->SetHorizontalAlignment(HAlign_Center);
	keyDisc->SetVerticalAlignment(VAlign_Center);
	keySize->AddChild(keyDisc);

	outKeyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Key"));
	outKeyText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 14));
	outKeyText->SetColorAndOpacity(FSlateColor(visor::INK));
	keyDisc->SetContent(outKeyText);
	return keySize;
}

bool UVisorModuleWidget::ProjectToVisor(const APlayerController& playerController, const FVector& location, FVector2D& outVisorUV) const
{
	int32 viewportWidth = 0;
	int32 viewportHeight = 0;
	playerController.GetViewportSize(viewportWidth, viewportHeight);
	FVector2D screenPosition;
	if (viewportWidth <= 0 || viewportHeight <= 0 || !playerController.ProjectWorldLocationToScreen(location, screenPosition))
		return false;

	const auto screenUV = FVector2D(screenPosition.X / viewportWidth, screenPosition.Y / viewportHeight);
	// Placed where the visor projection shows it over the point (flat when not on a visor).
	const auto* visorLayer = GetVisorLayer();
	outVisorUV = visorLayer ? visorLayer->GetProjection().ScreenToVisor(screenUV) : screenUV;
	return true;
}

void UVisorModuleWidget::Flash()
{
	mFlashTime = FlashDuration;
	StartFading();
}

bool UVisorModuleWidget::IsFlashing() const
{
	return mFlashTime > 0.0f;
}

void UVisorModuleWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	const auto* character = Cast<ACharacterBase>(GetOwningPlayerPawn());
	if (const auto* suitComponent = character ? character->GetSuitComponent() : nullptr)
		SetSuitMode(suitComponent->GetSuitMode());
	// No fade on creation: a module created during a combat starts at its combat opacity.
	SetRenderOpacity(GetTargetOpacity());
}

void UVisorModuleWidget::NativeDestruct()
{
	if (const auto* world = GetWorld())
		world->GetTimerManager().ClearTimer(mFadeTimer);
	Super::NativeDestruct();
}

void UVisorModuleWidget::SetSuitMode(ESuitMode suitMode)
{
	mSuitMode = suitMode;
	const auto isCombat = suitMode == ESuitMode::Combat;
	mAccent = isCombat ? visor::ACCENT_COMBAT : visor::ACCENT;
	mPanelFill = isCombat ? visor::PANEL_FILL_COMBAT : visor::PANEL_FILL;
}

float UVisorModuleWidget::GetTargetOpacity() const
{
	return UGameplayBlueprintFunctionLibrary::GetVisorModuleOpacity(mSuitMode, CombatVisibility, IsFlashing());
}

void UVisorModuleWidget::StartFading()
{
	const auto* world = GetWorld();
	if (!world)
	{
		SetRenderOpacity(GetTargetOpacity());
		return;
	}
	if (!world->GetTimerManager().IsTimerActive(mFadeTimer))
		world->GetTimerManager().SetTimer(mFadeTimer, this, &UVisorModuleWidget::OnFadeTimer, VISOR_MODULE_FADE_RATE, true);
}

void UVisorModuleWidget::OnFadeTimer()
{
	mFlashTime = FMath::Max(0.0f, mFlashTime - VISOR_MODULE_FADE_RATE);

	const auto targetOpacity = GetTargetOpacity();
	const auto step = FadeTime > 0.0f ? VISOR_MODULE_FADE_RATE / FadeTime : 1.0f;
	const auto opacity = FMath::Abs(targetOpacity - GetRenderOpacity()) <= step
		? targetOpacity
		: GetRenderOpacity() + FMath::Sign(targetOpacity - GetRenderOpacity()) * step;
	SetRenderOpacity(opacity);

	if (opacity == targetOpacity && !IsFlashing())
		GetWorld()->GetTimerManager().ClearTimer(mFadeTimer);
}
