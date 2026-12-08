#include "VisorSkillsWidget.h"

#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"

#include "VisorRing.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	constexpr float SKILLS_TICK_RATE = 1.0f / 30.0f;
	constexpr float SKILLS_DISC_SIZE = 64.0f;
	constexpr float SKILLS_ICON_SIZE = 44.0f;
	constexpr float SKILLS_RING_THICKNESS = 3.0f;
	constexpr float SKILLS_SLOT_SPACING = 18.0f;
	constexpr float SKILLS_READY_FLASH_DURATION = 0.6f;
	constexpr float SKILLS_SWEEP_ALPHA = 0.55f;
	// The icon steps back while the number is on top of it.
	constexpr float SKILLS_COOLDOWN_ICON_OPACITY = 0.45f;
	constexpr float SKILLS_HINT_DURATION = 1.5f;
	constexpr float SKILLS_HINT_FADE_DURATION = 0.4f;
}

UVisorSkillsWidget::UVisorSkillsWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Bottom centre of the visor, between health (left) and weapon (right).
	Anchors = FAnchors(0.5f, 1.0f);
	Alignment = FVector2D(0.5f, 1.0f);
	Position = FVector2D(0.0f, -24.0f);
}

TSharedRef<SWidget> UVisorSkillsWidget::RebuildWidget()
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

void UVisorSkillsWidget::NativeDestruct()
{
	StopTicking();
	Super::NativeDestruct();
}

void UVisorSkillsWidget::BuildTree()
{
	UVerticalBox* column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	WidgetTree->RootWidget = column;

	mSlotsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Slots"));
	column->AddChildToVerticalBox(mSlotsRow)->SetHorizontalAlignment(HAlign_Center);

	// Dark pill behind the hint so the small text reads over any background.
	UBorder* hint = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Hint"));
	hint->SetBrush(visor::MakeRoundedBrush(visor::WithAlpha(FLinearColor::Black, 0.5f), FLinearColor::Transparent, 0.0f, 4.0f));
	hint->SetPadding(FMargin(8.0f, 1.0f));
	UVerticalBoxSlot* hintSlot = column->AddChildToVerticalBox(hint);
	hintSlot->SetHorizontalAlignment(HAlign_Center);
	hintSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	mHint = hint;

	mHintText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HintText"));
	mHintText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 12, 100));
	mHintText->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
	hint->SetContent(mHintText);
	RefreshHint();
}

void UVisorSkillsWidget::OnInitializeSkills_Implementation(const TArray<FSkillData>& skills)
{
	if (!mSlotsRow)
	{
		return;
	}

	// Every character notifies its skills on BeginPlay: keep the running cooldowns when nothing changed.
	bool isSameSkills = skills.Num() == mSlots.Num();
	for (int32 i = 0; isSameSkills && i < skills.Num(); ++i)
	{
		isSameSkills = skills[i].Tag == mSlots[i].tag;
	}
	if (isSameSkills && !skills.IsEmpty())
	{
		return;
	}

	mSlotsRow->ClearChildren();
	mSlots.Reset();
	for (const FSkillData& skill : skills)
	{
		AddSlot(skill);
	}
	RefreshHint();
}

void UVisorSkillsWidget::AddSlot(const FSkillData& skill)
{
	const FString slotName = FString::Printf(TEXT("Skill%d"), mSlots.Num());
	FSkillSlot& skillSlot = mSlots.AddDefaulted_GetRef();
	skillSlot.tag = skill.Tag;
	skillSlot.cooldown = skill.Cooldown;

	UVerticalBox* slotColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName(slotName));
	UHorizontalBoxSlot* rowSlot = mSlotsRow->AddChildToHorizontalBox(slotColumn);
	rowSlot->SetPadding(FMargin(SKILLS_SLOT_SPACING * 0.5f, 0.0f));
	rowSlot->SetVerticalAlignment(VAlign_Bottom);
	skillSlot.root = slotColumn;

	USizeBox* discSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(slotName + TEXT("Size")));
	discSize->SetWidthOverride(SKILLS_DISC_SIZE);
	discSize->SetHeightOverride(SKILLS_DISC_SIZE);
	slotColumn->AddChildToVerticalBox(discSize)->SetHorizontalAlignment(HAlign_Center);

	UOverlay* discOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), FName(slotName + TEXT("Overlay")));
	discSize->AddChild(discOverlay);

	UBorder* disc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), FName(slotName + TEXT("Disc")));
	UOverlaySlot* discSlot = discOverlay->AddChildToOverlay(disc);
	discSlot->SetHorizontalAlignment(HAlign_Fill);
	discSlot->SetVerticalAlignment(VAlign_Fill);
	skillSlot.disc = disc;

	// The icon, or the key in big letters when the skill has no icon yet.
	UWidget* iconWidget = nullptr;
	if (skill.Icon)
	{
		USizeBox* iconSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(slotName + TEXT("IconSize")));
		iconSize->SetWidthOverride(SKILLS_ICON_SIZE);
		iconSize->SetHeightOverride(SKILLS_ICON_SIZE);
		UImage* icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), FName(slotName + TEXT("Icon")));
		icon->SetBrushFromTexture(skill.Icon);
		icon->SetColorAndOpacity(visor::TEXT_MAIN);
		iconSize->AddChild(icon);
		iconWidget = iconSize;
	}
	else
	{
		UTextBlock* keyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(slotName + TEXT("IconKey")));
		keyText->SetText(skill.KeyLabel);
		keyText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 22));
		keyText->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
		iconWidget = keyText;
	}
	UOverlaySlot* iconSlot = discOverlay->AddChildToOverlay(iconWidget);
	iconSlot->SetHorizontalAlignment(HAlign_Center);
	iconSlot->SetVerticalAlignment(VAlign_Center);
	skillSlot.icon = iconWidget;

	// Above the icon: the sweep darkens the part of the icon still cooling down.
	UVisorRing* ring = WidgetTree->ConstructWidget<UVisorRing>(UVisorRing::StaticClass(), FName(slotName + TEXT("Ring")));
	ring->SetDiameter(SKILLS_DISC_SIZE);
	ring->SetThickness(SKILLS_RING_THICKNESS);
	ring->SetSweepColor(visor::WithAlpha(FLinearColor::Black, SKILLS_SWEEP_ALPHA));
	UOverlaySlot* ringSlot = discOverlay->AddChildToOverlay(ring);
	ringSlot->SetHorizontalAlignment(HAlign_Fill);
	ringSlot->SetVerticalAlignment(VAlign_Fill);
	skillSlot.ring = ring;

	UTextBlock* countdown = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(slotName + TEXT("Countdown")));
	// Dark outline so the number reads over the icon (both are light).
	FSlateFontInfo countdownFont = visor::Font(TEXT("ChakraPetch-Bold"), 26);
	countdownFont.OutlineSettings.OutlineSize = 3;
	countdownFont.OutlineSettings.OutlineColor = visor::WithAlpha(FLinearColor::Black, 0.85f);
	countdown->SetFont(countdownFont);
	countdown->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
	UOverlaySlot* countdownSlot = discOverlay->AddChildToOverlay(countdown);
	countdownSlot->SetHorizontalAlignment(HAlign_Center);
	countdownSlot->SetVerticalAlignment(VAlign_Center);
	skillSlot.countdown = countdown;

	if (!skill.KeyLabel.IsEmpty())
	{
		UBorder* keyBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), FName(slotName + TEXT("KeyBadge")));
		skillSlot.keyBadge = keyBadge;
		keyBadge->SetPadding(FMargin(6.0f, 0.0f));
		UTextBlock* keyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(slotName + TEXT("Key")));
		keyText->SetText(skill.KeyLabel);
		keyText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 11));
		keyText->SetColorAndOpacity(FSlateColor(visor::INK));
		keyBadge->SetContent(keyText);
		UVerticalBoxSlot* badgeSlot = slotColumn->AddChildToVerticalBox(keyBadge);
		badgeSlot->SetHorizontalAlignment(HAlign_Center);
		badgeSlot->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
	}

	RefreshSlot(skillSlot);
}

void UVisorSkillsWidget::OnStartSkillCooldown_Implementation(const FGameplayTag& skillTag)
{
	FSkillSlot* skillSlot = mSlots.FindByPredicate([&skillTag](const FSkillSlot& candidate) { return candidate.tag == skillTag; });
	if (!skillSlot || skillSlot->cooldown <= 0.0f)
	{
		return;
	}

	skillSlot->remaining = skillSlot->cooldown;
	skillSlot->readyFlash = 0.0f;
	RefreshSlot(*skillSlot);
	ShowHint();
}

void UVisorSkillsWidget::ApplyModeColours()
{
	for (const FSkillSlot& skillSlot : mSlots)
	{
		RefreshSlot(skillSlot);
	}
	RefreshHint();
}

void UVisorSkillsWidget::OnToggleSkillsPanel_Implementation()
{
	mIsExpanded = !mIsExpanded;
	for (const FSkillSlot& skillSlot : mSlots)
	{
		RefreshSlot(skillSlot);
	}
	ShowHint();
}

void UVisorSkillsWidget::ShowHint()
{
	mHintTime = SKILLS_HINT_DURATION;
	RefreshHint();
	StartTicking();
}

void UVisorSkillsWidget::TickCooldowns()
{
	bool isAnyActive = false;
	for (FSkillSlot& skillSlot : mSlots)
	{
		if (skillSlot.remaining > 0.0f)
		{
			skillSlot.remaining = FMath::Max(0.0f, skillSlot.remaining - SKILLS_TICK_RATE);
			if (skillSlot.remaining <= 0.0f)
			{
				skillSlot.readyFlash = 1.0f;
			}
			RefreshSlot(skillSlot);
		}
		else if (skillSlot.readyFlash > 0.0f)
		{
			skillSlot.readyFlash = FMath::Max(0.0f, skillSlot.readyFlash - SKILLS_TICK_RATE / SKILLS_READY_FLASH_DURATION);
			RefreshSlot(skillSlot);
		}
		isAnyActive |= skillSlot.remaining > 0.0f || skillSlot.readyFlash > 0.0f;
	}

	if (mHintTime > 0.0f)
	{
		mHintTime = FMath::Max(0.0f, mHintTime - SKILLS_TICK_RATE);
		isAnyActive = true;
	}
	RefreshHint();

	if (!isAnyActive)
	{
		StopTicking();
	}
}

void UVisorSkillsWidget::RefreshSlot(const FSkillSlot& skillSlot) const
{
	if (auto* keyBadge = skillSlot.keyBadge.Get())
		keyBadge->SetBrush(visor::MakeRoundedBrush(mAccent, FLinearColor::Transparent, 0.0f, 3.0f));

	UWidget* root = skillSlot.root.Get();
	UBorder* disc = skillSlot.disc.Get();
	UVisorRing* ring = skillSlot.ring.Get();
	UWidget* icon = skillSlot.icon.Get();
	UTextBlock* countdown = skillSlot.countdown.Get();
	if (!root || !disc || !ring || !icon || !countdown)
	{
		return;
	}

	const bool isOnCooldown = skillSlot.remaining > 0.0f;
	const bool isVisible = mIsExpanded || isOnCooldown || skillSlot.readyFlash > 0.0f;
	root->SetVisibility(isVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	if (isOnCooldown)
	{
		// Clock-like: the elapsed part of the ring lights up and the dark sweep over the remaining part
		// retreats clockwise, with the seconds left in the middle.
		const float remainingPercent = skillSlot.cooldown > 0.0f ? skillSlot.remaining / skillSlot.cooldown : 0.0f;
		disc->SetBrush(visor::MakeRoundedBrush(visor::WithAlpha(mAccent, 0.12f), FLinearColor::Transparent, 0.0f, SKILLS_DISC_SIZE * 0.5f));
		ring->SetPercent(1.0f - remainingPercent);
		ring->SetArcColor(mAccent);
		ring->SetTrackColor(visor::WithAlpha(visor::TEXT_SUB, 0.25f));
		ring->SetSweepPercent(remainingPercent);
		icon->SetRenderOpacity(SKILLS_COOLDOWN_ICON_OPACITY);
		countdown->SetText(FText::AsNumber(FMath::CeilToInt(skillSlot.remaining)));
		countdown->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	else
	{
		// Ready: full accent ring, brighter for a moment right after the cooldown ends.
		const float fillAlpha = FMath::Lerp(0.16f, 0.55f, skillSlot.readyFlash);
		disc->SetBrush(visor::MakeRoundedBrush(visor::WithAlpha(mAccent, fillAlpha), FLinearColor::Transparent, 0.0f, SKILLS_DISC_SIZE * 0.5f));
		ring->SetPercent(1.0f);
		ring->SetArcColor(mAccent);
		ring->SetTrackColor(FLinearColor::Transparent);
		ring->SetSweepPercent(0.0f);
		icon->SetRenderOpacity(1.0f);
		countdown->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool UVisorSkillsWidget::IsToggleHintVisible() const
{
	return mHint && mHint->GetVisibility() != ESlateVisibility::Hidden && mHint->GetRenderOpacity() > 0.0f;
}

void UVisorSkillsWidget::RefreshHint() const
{
	if (!mHint || !mHintText)
	{
		return;
	}

	// Hidden (not collapsed) so the skills above don't move when it shows. Only next to visible skills.
	const bool isAnySkillVisible = mIsExpanded || mSlots.ContainsByPredicate([](const FSkillSlot& skillSlot)
	{
		return skillSlot.remaining > 0.0f || skillSlot.readyFlash > 0.0f;
	});
	// In combat the hint is noise: the player already knows the key.
	const bool isShown = mHintTime > 0.0f && isAnySkillVisible && GetSuitMode() == ESuitMode::Normal;
	mHint->SetVisibility(isShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	mHint->SetRenderOpacity(FMath::Clamp(mHintTime / SKILLS_HINT_FADE_DURATION, 0.0f, 1.0f));

	const TCHAR* action = mIsExpanded ? TEXT("OCULTAR") : TEXT("HABILIDADES");
	const auto keyLabel = UGameplayBlueprintFunctionLibrary::GetInputKeyLabel(GetOwningPlayerPawn(),
		GET_FUNCTION_NAME_CHECKED(ACharacterBase, OnInputActionToggleSkills), ToggleKeyLabel);
	mHintText->SetText(FText::FromString(FString::Printf(TEXT("[%s] %s"), *keyLabel.ToString(), action)));
}

void UVisorSkillsWidget::StartTicking()
{
	UWorld* world = GetWorld();
	if (world && !world->GetTimerManager().IsTimerActive(mTickTimer))
	{
		world->GetTimerManager().SetTimer(mTickTimer, FTimerDelegate::CreateUObject(this, &ThisClass::TickCooldowns), SKILLS_TICK_RATE, true);
	}
}

void UVisorSkillsWidget::StopTicking()
{
	if (const UWorld* world = GetWorld())
	{
		world->GetTimerManager().ClearTimer(mTickTimer);
	}
}
