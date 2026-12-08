#include "VisorHealthWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"
#include "BattleRoyale/core/Character/ICharacter.h"
#include "BattleRoyale/core/Character/Components/HurtComponent.h"

namespace
{
	const FVector2D HEALTH_MODULE_SIZE(400.0f, 92.0f);

	// Health states, from the mockups: healthy blue, hurt amber, critical red.
	const FLinearColor HEALTHY = FLinearColor::FromSRGBColor(FColor(30, 150, 255));
	const FLinearColor HURT = FLinearColor::FromSRGBColor(FColor(255, 176, 32));
	const FLinearColor CRITICAL = FLinearColor::FromSRGBColor(FColor(255, 42, 58));
	const FLinearColor CRITICAL_TEXT = FLinearColor::FromSRGBColor(FColor(0xFF, 0x6B, 0x78));
	const FLinearColor HURT_TEXT = FLinearColor::FromSRGBColor(FColor(0xFF, 0xD2, 0x7A));
	constexpr float HURT_START = 0.60f;
	constexpr float HURT_FULL = 0.35f;
	constexpr float CRITICAL_THRESHOLD = 0.25f;
	constexpr float VISUALS_RATE = 1.0f / 30.0f;
	constexpr float DAMAGE_FLASH_DURATION = 0.35f;
}

UVisorHealthWidget::UVisorHealthWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Bottom-left corner of the visor.
	Anchors = FAnchors(0.0f, 1.0f);
	Alignment = FVector2D(0.0f, 1.0f);
	Position = FVector2D(32.0f, -32.0f);
}

TSharedRef<SWidget> UVisorHealthWidget::RebuildWidget()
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

void UVisorHealthWidget::BuildTree()
{
	// Only the module itself: its placement comes from UVisorModuleWidget and UVisorLayer.
	USizeBox* moduleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ModuleSize"));
	moduleSize->SetWidthOverride(HEALTH_MODULE_SIZE.X);
	moduleSize->SetHeightOverride(HEALTH_MODULE_SIZE.Y);
	WidgetTree->RootWidget = moduleSize;

	UOverlay* overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("ModuleOverlay"));
	moduleSize->AddChild(overlay);

	mGlowBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Glow"));
	UOverlaySlot* glowSlot = overlay->AddChildToOverlay(mGlowBorder);
	glowSlot->SetHorizontalAlignment(HAlign_Fill);
	glowSlot->SetVerticalAlignment(VAlign_Fill);
	glowSlot->SetPadding(FMargin(-6.0f));

	mPanelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	mPanelBorder->SetPadding(FMargin(16.0f, 12.0f));
	UOverlaySlot* panelSlot = overlay->AddChildToOverlay(mPanelBorder);
	panelSlot->SetHorizontalAlignment(HAlign_Fill);
	panelSlot->SetVerticalAlignment(VAlign_Fill);

	UHorizontalBox* row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	mPanelBorder->SetContent(row);

	USizeBox* badgeSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("BadgeSize"));
	badgeSize->SetWidthOverride(36.0f);
	badgeSize->SetHeightOverride(36.0f);
	UHorizontalBoxSlot* badgeSlot = row->AddChildToHorizontalBox(badgeSize);
	badgeSlot->SetVerticalAlignment(VAlign_Center);
	badgeSlot->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));

	mBadgeBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Badge"));
	mBadgeBorder->SetHorizontalAlignment(HAlign_Center);
	mBadgeBorder->SetVerticalAlignment(VAlign_Center);
	badgeSize->AddChild(mBadgeBorder);

	UTextBlock* badgeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("BadgeText"));
	badgeText->SetText(FText::FromString(TEXT("1")));
	badgeText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 16));
	badgeText->SetColorAndOpacity(FSlateColor(visor::INK));
	mBadgeBorder->SetContent(badgeText);

	UVerticalBox* column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	UHorizontalBoxSlot* columnSlot = row->AddChildToHorizontalBox(column);
	columnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	columnSlot->SetVerticalAlignment(VAlign_Center);

	UHorizontalBox* header = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Header"));
	UVerticalBoxSlot* headerSlot = column->AddChildToVerticalBox(header);
	headerSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));

	mNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Name"));
	mNameText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 18));
	mNameText->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
	mNameText->SetShadowOffset(FVector2D(0.0f, 1.0f));
	mNameText->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	mNameText->SetClipping(EWidgetClipping::ClipToBounds);
	UHorizontalBoxSlot* nameSlot = header->AddChildToHorizontalBox(mNameText);
	nameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	nameSlot->SetVerticalAlignment(VAlign_Bottom);
	nameSlot->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));

	mCriticalTag = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CriticalTag"));
	mCriticalTag->SetPadding(FMargin(8.0f, 1.0f));
	mCriticalTag->SetBrush(visor::MakeRoundedBrush(CRITICAL, FLinearColor::Transparent, 0.0f, 4.0f));
	mCriticalTag->SetVisibility(ESlateVisibility::Collapsed);
	UHorizontalBoxSlot* tagSlot = header->AddChildToHorizontalBox(mCriticalTag);
	tagSlot->SetVerticalAlignment(VAlign_Center);
	tagSlot->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));

	UTextBlock* criticalText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CriticalText"));
	criticalText->SetText(FText::FromString(TEXT("CRÍTICA")));
	criticalText->SetFont(visor::Font(TEXT("BarlowSemiCondensed-SemiBold"), 12));
	criticalText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	mCriticalTag->SetContent(criticalText);

	mValueText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Value"));
	mValueText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 26));
	mValueText->SetShadowOffset(FVector2D(0.0f, 1.0f));
	UHorizontalBoxSlot* valueSlot = header->AddChildToHorizontalBox(mValueText);
	valueSlot->SetVerticalAlignment(VAlign_Bottom);

	USizeBox* barSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("BarSize"));
	barSize->SetHeightOverride(16.0f);
	column->AddChildToVerticalBox(barSize);

	mHealthBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("HealthBar"));
	barSize->AddChild(mHealthBar);

	FProgressBarStyle barStyle;
	barStyle.BackgroundImage = visor::MakeRoundedBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), FLinearColor::Transparent, 0.0f, 8.0f);
	barStyle.FillImage = visor::MakeRoundedBrush(FLinearColor::White, FLinearColor::Transparent, 0.0f, 8.0f);
	barStyle.MarqueeImage = barStyle.FillImage;
	mHealthBar->SetWidgetStyle(barStyle);

	RefreshHealth(mHealth, false);
}

void UVisorHealthWidget::ApplyStyle()
{
	if (!mPanelBorder)
	{
		return;
	}

	const float percent = MaxHealth > 0.0f ? FMath::Clamp(mHealth / MaxHealth, 0.0f, 1.0f) : 0.0f;
	const float hurt = FMath::Clamp((HURT_START - percent) / (HURT_START - HURT_FULL), 0.0f, 1.0f);
	const float critical = FMath::Clamp((HURT_FULL - percent) / (HURT_FULL - CRITICAL_THRESHOLD), 0.0f, 1.0f);
	const bool isCritical = percent <= CRITICAL_THRESHOLD;
	// Critical: the whole panel breathes about twice per second.
	const float pulse = isCritical ? 0.5f + 0.5f * FMath::Sin(mVisualsTime * 2.0f * PI * 1.8f) : 0.0f;

	const FLinearColor stateColor = FMath::Lerp(FMath::Lerp(mAccent, HURT, hurt), CRITICAL, critical);
	// Healthy follows the suit mode (blue in normal, red in combat).
	const FLinearColor healthy = GetSuitMode() == ESuitMode::Combat ? visor::WithAlpha(mPanelFill, 1.0f) : HEALTHY;
	const FLinearColor fillColor = FMath::Lerp(FMath::Lerp(healthy, HURT, hurt), CRITICAL, critical);
	float fillAlpha = FMath::Lerp(FMath::Lerp(0.30f, 0.34f, hurt), 0.52f, critical) + pulse * 0.22f;
	FLinearColor fill = visor::WithAlpha(fillColor, fillAlpha);
	if (mDamageFlash > 0.0f)
	{
		fill = FMath::Lerp(fill, FLinearColor(1.0f, 1.0f, 1.0f, 0.75f), mDamageFlash * 0.55f);
	}

	mGlowBorder->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(stateColor, 0.18f + pulse * 0.35f), 6.0f + pulse * 4.0f, 24.0f));
	mPanelBorder->SetBrush(visor::MakeRoundedBrush(fill, stateColor, 2.0f + critical, 18.0f));
	mBadgeBorder->SetBrush(visor::MakeRoundedBrush(stateColor, visor::WithAlpha(stateColor, 0.6f), 2.0f, 18.0f));

	const FLinearColor textColor = isCritical ? FLinearColor::White : FMath::Lerp(visor::TEXT_MAIN, HURT_TEXT, hurt);
	const FLinearColor barColor = FMath::Lerp(FMath::Lerp(visor::TEXT_MAIN, HURT, hurt), CRITICAL_TEXT, critical);
	mValueText->SetColorAndOpacity(FSlateColor(textColor));
	mHealthBar->SetFillColorAndOpacity(barColor);
	mCriticalTag->SetVisibility(isCritical ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UVisorHealthWidget::OnRefreshHealth_Implementation(float health)
{
	RefreshHealth(health, true);
}

void UVisorHealthWidget::RefreshHealth(float health, bool isDamageFlashAllowed)
{
	if (isDamageFlashAllowed && health < mHealth)
	{
		mDamageFlash = 1.0f;
	}
	mHealth = health;
	if (!mValueText)
	{
		return;
	}

	const float percent = MaxHealth > 0.0f ? FMath::Clamp(health / MaxHealth, 0.0f, 1.0f) : 0.0f;
	mValueText->SetText(FText::AsNumber(FMath::RoundToInt(health)));
	mHealthBar->SetPercent(percent);
	ApplyStyle();
}

void UVisorHealthWidget::RefreshName()
{
	// On clients the player state (and its name) replicates after the HUD is created.
	const APlayerController* playerController = GetOwningPlayer();
	const APlayerState* playerState = playerController ? playerController->PlayerState : nullptr;
	const FString name = playerState && !playerState->GetPlayerName().IsEmpty() ? playerState->GetPlayerName() : FString(TEXT("Jugador"));
	if (mNameText && name != mShownName)
	{
		mShownName = name;
		mNameText->SetText(FText::FromString(name));
	}
}

void UVisorHealthWidget::TickVisuals()
{
	mVisualsTime += VISUALS_RATE;
	RefreshName();
	const bool isCritical = MaxHealth > 0.0f && mHealth / MaxHealth <= CRITICAL_THRESHOLD;
	if (mDamageFlash > 0.0f || isCritical)
	{
		mDamageFlash = FMath::Max(0.0f, mDamageFlash - VISUALS_RATE / DAMAGE_FLASH_DURATION);
		ApplyStyle();
	}
}

void UVisorHealthWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const APlayerController* playerController = GetOwningPlayer();
	RefreshName();

	// Health is only broadcast on change, so start from the pawn's current value (without a flash).
	// The health attributes may not exist yet (ASC not initialized/replicated): the first broadcast fills it then.
	const IICharacter* character = Cast<IICharacter>(playerController ? playerController->GetPawn() : nullptr);
	const UHurtComponent* hurtComponent = character ? character->GetHurtComponent() : nullptr;
	if (hurtComponent && hurtComponent->IsReady())
	{
		RefreshHealth(character->GetCurrentHealth(), false);
	}

	if (const UWorld* world = GetWorld())
	{
		world->GetTimerManager().SetTimer(mVisualsTimer, FTimerDelegate::CreateUObject(this, &ThisClass::TickVisuals), VISUALS_RATE, true);
	}
}

void UVisorHealthWidget::NativeDestruct()
{
	if (const UWorld* world = GetWorld())
	{
		world->GetTimerManager().ClearTimer(mVisualsTimer);
	}

	Super::NativeDestruct();
}
