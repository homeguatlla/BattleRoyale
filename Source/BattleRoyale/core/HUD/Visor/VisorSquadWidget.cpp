#include "VisorSquadWidget.h"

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
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	// Narrow card docked above the health module (400 x 92 at 32 px from the bottom-left corner).
	constexpr float SQUAD_VISOR_WIDTH = 260.0f;
	constexpr float SQUAD_VISOR_MARGIN = 32.0f;
	constexpr float SQUAD_VISOR_ABOVE_HEALTH = 32.0f + 92.0f + 14.0f;
	constexpr float SQUAD_VISOR_RADIUS = 14.0f;
	constexpr float SQUAD_VISOR_OUTLINE = 2.0f;
	constexpr float SQUAD_VISOR_GLOW_SPREAD = 6.0f;
	constexpr float SQUAD_VISOR_GLOW_ALPHA = 0.18f;
	constexpr float SQUAD_VISOR_ROW_GAP = 4.0f;
	// Dead teammates' names fade so the living ones read first.
	constexpr float SQUAD_VISOR_DEAD_NAME_ALPHA = 0.5f;
	const FLinearColor SQUAD_VISOR_TEXT_SHADOW(0.0f, 0.0f, 0.0f, 0.6f);
	const TCHAR* SQUAD_VISOR_DEAD_LABEL = TEXT("MUERTO");
	constexpr float SQUAD_VISOR_VISUALS_RATE = 1.0f / 30.0f;
	constexpr float SQUAD_VISOR_BAR_HEIGHT = 4.0f;
	constexpr float SQUAD_VISOR_ROW_RADIUS = 8.0f;
	// Critical rows breathe like the own health panel (about twice per second).
	constexpr float SQUAD_VISOR_CRITICAL_PULSE_HZ = 1.8f;
	const FLinearColor SQUAD_VISOR_BAR_BACKGROUND(0.0f, 0.0f, 0.0f, 0.45f);
}

UVisorSquadWidget::UVisorSquadWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	Anchors = FAnchors(0.0f, 1.0f);
	Alignment = FVector2D(0.0f, 1.0f);
	Position = FVector2D(SQUAD_VISOR_MARGIN, -SQUAD_VISOR_ABOVE_HEALTH);
	// In combat only the own health matters at a glance; news about a teammate flashes it.
	CombatVisibility = EVisorCombatVisibility::Secondary;
	// Nothing to show until there are teammates (solo games never show it).
	SetVisibility(ESlateVisibility::Collapsed);
}

void UVisorSquadWidget::OnRefreshSquad_Implementation(const TArray<FSquadMemberData>& members)
{
	TArray<FSquadMemberData> shownMembers(members.GetData(), FMath::Min(members.Num(), NUM_ROWS));
	const auto hasBadNews = HasBadNews(shownMembers);
	mRowVisuals = MakeRowVisuals(shownMembers);
	mMembers = MoveTemp(shownMembers);

	SetVisibility(mMembers.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	Refresh();
	if (hasBadNews)
		Flash();
}

int32 UVisorSquadWidget::GetNumShownMembers() const
{
	return mMembers.Num();
}

FText UVisorSquadWidget::GetMemberNameText(int32 rowIndex) const
{
	return mMembers.IsValidIndex(rowIndex) ? FText::FromString(mMembers[rowIndex].Name) : FText::GetEmpty();
}

FText UVisorSquadWidget::GetMemberValueText(int32 rowIndex) const
{
	if (!mMembers.IsValidIndex(rowIndex))
		return FText::GetEmpty();
	const auto& member = mMembers[rowIndex];
	return member.IsDead ? FText::FromString(SQUAD_VISOR_DEAD_LABEL) : FText::AsNumber(FMath::FloorToInt32(member.Health));
}

bool UVisorSquadWidget::IsMemberDead(int32 rowIndex) const
{
	return mMembers.IsValidIndex(rowIndex) && mMembers[rowIndex].IsDead;
}

float UVisorSquadWidget::GetMemberHealthFraction(int32 rowIndex) const
{
	return mMembers.IsValidIndex(rowIndex) ? mMembers[rowIndex].GetHealthFraction() : 0.0f;
}

float UVisorSquadWidget::GetMemberTrailFraction(int32 rowIndex) const
{
	return mRowVisuals.IsValidIndex(rowIndex) ? mRowVisuals[rowIndex].TrailFraction : 0.0f;
}

bool UVisorSquadWidget::IsMemberHit(int32 rowIndex) const
{
	return mRowVisuals.IsValidIndex(rowIndex) && mRowVisuals[rowIndex].HitTimeLeft > 0.0f;
}

bool UVisorSquadWidget::IsMemberCritical(int32 rowIndex) const
{
	if (!mMembers.IsValidIndex(rowIndex))
		return false;
	const auto& member = mMembers[rowIndex];
	return !member.IsDead && member.MaxHealth > 0.0f && visor::IsHealthCritical(member.GetHealthFraction());
}

void UVisorSquadWidget::AdvanceVisuals(float deltaSeconds)
{
	mVisualsTime += deltaSeconds;
	for (int32 i = 0; i < mRowVisuals.Num(); ++i)
	{
		auto& visuals = mRowVisuals[i];
		visuals.TrailFraction = FMath::Max(GetMemberHealthFraction(i), visuals.TrailFraction - visuals.TrailDrainRate * deltaSeconds);
		visuals.HitTimeLeft = FMath::Max(0.0f, visuals.HitTimeLeft - deltaSeconds);
	}
	RefreshRows();
}

void UVisorSquadWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (const auto* world = GetWorld())
	{
		world->GetTimerManager().SetTimer(mVisualsTimer, FTimerDelegate::CreateUObject(this, &ThisClass::TickVisuals), SQUAD_VISOR_VISUALS_RATE, true);
	}
}

void UVisorSquadWidget::NativeDestruct()
{
	if (const auto* world = GetWorld())
	{
		world->GetTimerManager().ClearTimer(mVisualsTimer);
	}
	Super::NativeDestruct();
}

void UVisorSquadWidget::TickVisuals()
{
	// Only animate while something moves: a trail, a hit flash or a critical row's pulse.
	for (int32 i = 0; i < mRowVisuals.Num(); ++i)
	{
		if (IsMemberHit(i) || IsMemberCritical(i) || mRowVisuals[i].TrailFraction > GetMemberHealthFraction(i))
		{
			AdvanceVisuals(SQUAD_VISOR_VISUALS_RATE);
			return;
		}
	}
}

TArray<UVisorSquadWidget::FRowVisuals> UVisorSquadWidget::MakeRowVisuals(const TArray<FSquadMemberData>& newMembers) const
{
	TArray<FRowVisuals> rowVisuals;
	rowVisuals.Reserve(newMembers.Num());
	for (const auto& newMember : newMembers)
	{
		const auto newFraction = newMember.GetHealthFraction();
		FRowVisuals visuals;
		visuals.TrailFraction = newFraction;

		const auto oldIndex = mMembers.IndexOfByPredicate([&newMember](const FSquadMemberData& member) { return member.PlayerId == newMember.PlayerId; });
		// A teammate shown for the first time is not a hit.
		if (oldIndex != INDEX_NONE && mRowVisuals.IsValidIndex(oldIndex))
		{
			const auto& oldVisuals = mRowVisuals[oldIndex];
			const auto oldFraction = mMembers[oldIndex].GetHealthFraction();
			// Keep a trail that is still draining, so quick hits stack into one longer trail.
			visuals.TrailFraction = FMath::Max(newFraction, FMath::Max(oldVisuals.TrailFraction, oldFraction));
			visuals.TrailDrainRate = oldVisuals.TrailDrainRate;
			visuals.HitTimeLeft = oldVisuals.HitTimeLeft;
			if (newFraction < oldFraction)
			{
				visuals.TrailDrainRate = (visuals.TrailFraction - newFraction) / DAMAGE_TRAIL_DURATION;
				visuals.HitTimeLeft = HIT_FLASH_DURATION;
			}
			else if (oldVisuals.TrailFraction <= oldFraction)
			{
				// Healed with no trail running: nothing to drain.
				visuals.TrailFraction = newFraction;
			}
		}
		rowVisuals.Add(visuals);
	}
	return rowVisuals;
}

TSharedRef<SWidget> UVisorSquadWidget::RebuildWidget()
{
	if (!WidgetTree)
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	if (!WidgetTree->RootWidget)
		BuildTree();
	return Super::RebuildWidget();
}

void UVisorSquadWidget::ApplyModeColours()
{
	Refresh();
}

void UVisorSquadWidget::BuildTree()
{
	auto* moduleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ModuleSize"));
	moduleSize->SetWidthOverride(SQUAD_VISOR_WIDTH);
	WidgetTree->RootWidget = moduleSize;

	// Same build as the other visor panels: a soft glow just outside a bordered panel.
	auto* overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	moduleSize->SetContent(overlay);
	mGlow = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Glow"));
	auto* glowSlot = overlay->AddChildToOverlay(mGlow);
	glowSlot->SetHorizontalAlignment(HAlign_Fill);
	glowSlot->SetVerticalAlignment(VAlign_Fill);
	glowSlot->SetPadding(FMargin(-SQUAD_VISOR_GLOW_SPREAD));
	mPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	mPanel->SetPadding(FMargin(16.0f, 10.0f, 16.0f, 12.0f));
	auto* panelSlot = overlay->AddChildToOverlay(mPanel);
	panelSlot->SetHorizontalAlignment(HAlign_Fill);
	panelSlot->SetVerticalAlignment(VAlign_Fill);

	auto* box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	mPanel->SetContent(box);

	auto makeText = [this](const TCHAR* fontFace, float size, int32 letterSpacing = 0)
	{
		auto* text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		text->SetFont(visor::Font(fontFace, size, letterSpacing));
		text->SetShadowOffset(FVector2D(0.0f, 1.0f));
		text->SetShadowColorAndOpacity(SQUAD_VISOR_TEXT_SHADOW);
		return text;
	};

	mTitle = makeText(TEXT("ChakraPetch-Bold"), 11, 120);
	mTitle->SetText(FText::FromString(TEXT("ESCUADRA")));
	box->AddChildToVerticalBox(mTitle)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));

	FProgressBarStyle trailStyle;
	trailStyle.BackgroundImage = visor::MakeRoundedBrush(SQUAD_VISOR_BAR_BACKGROUND, FLinearColor::Transparent, 0.0f, SQUAD_VISOR_BAR_HEIGHT);
	trailStyle.FillImage = visor::MakeRoundedBrush(FLinearColor::White, FLinearColor::Transparent, 0.0f, SQUAD_VISOR_BAR_HEIGHT);
	trailStyle.MarqueeImage = trailStyle.FillImage;
	// The health bar draws over the trail, so only its fill shows.
	auto healthStyle = trailStyle;
	healthStyle.BackgroundImage = visor::MakeRoundedBrush(FLinearColor::Transparent, FLinearColor::Transparent, 0.0f, SQUAD_VISOR_BAR_HEIGHT);

	for (int32 i = 0; i < NUM_ROWS; ++i)
	{
		// Each row sits in its own box, which turns red when the teammate is critical.
		auto* rowBox = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		rowBox->SetPadding(FMargin(8.0f, 3.0f, 8.0f, 5.0f));
		box->AddChildToVerticalBox(rowBox)->SetPadding(FMargin(-8.0f, SQUAD_VISOR_ROW_GAP, -8.0f, 0.0f));
		auto* rowContent = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		rowBox->SetContent(rowContent);

		auto* row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		rowContent->AddChildToVerticalBox(row);

		auto* name = makeText(TEXT("ChakraPetch-Bold"), 15);
		name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
		name->SetClipping(EWidgetClipping::ClipToBounds);
		auto* nameSlot = row->AddChildToHorizontalBox(name);
		nameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		nameSlot->SetVerticalAlignment(VAlign_Center);

		auto* value = makeText(TEXT("ChakraPetch-Bold"), 18);
		auto* valueSlot = row->AddChildToHorizontalBox(value);
		valueSlot->SetVerticalAlignment(VAlign_Center);
		valueSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));

		auto* barSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		barSize->SetHeightOverride(SQUAD_VISOR_BAR_HEIGHT);
		rowContent->AddChildToVerticalBox(barSize)->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 0.0f));
		auto* barOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		barSize->SetContent(barOverlay);
		auto* trailBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		trailBar->SetWidgetStyle(trailStyle);
		auto* trailSlot = barOverlay->AddChildToOverlay(trailBar);
		trailSlot->SetHorizontalAlignment(HAlign_Fill);
		trailSlot->SetVerticalAlignment(VAlign_Fill);
		auto* healthBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		healthBar->SetWidgetStyle(healthStyle);
		auto* healthSlot = barOverlay->AddChildToOverlay(healthBar);
		healthSlot->SetHorizontalAlignment(HAlign_Fill);
		healthSlot->SetVerticalAlignment(VAlign_Fill);

		mRows.Add(rowBox);
		mRowNames.Add(name);
		mRowValues.Add(value);
		mRowBars.Add(barSize);
		mRowHealthBars.Add(healthBar);
		mRowTrailBars.Add(trailBar);
	}
	Refresh();
}

void UVisorSquadWidget::Refresh()
{
	if (!mPanel)
		return;

	mPanel->SetBrush(visor::MakeRoundedBrush(mPanelFill, mAccent, SQUAD_VISOR_OUTLINE, SQUAD_VISOR_RADIUS));
	mGlow->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(mAccent, SQUAD_VISOR_GLOW_ALPHA),
		SQUAD_VISOR_GLOW_SPREAD, SQUAD_VISOR_RADIUS + SQUAD_VISOR_GLOW_SPREAD));
	mTitle->SetColorAndOpacity(FSlateColor(mAccent));
	RefreshRows();
}

void UVisorSquadWidget::RefreshRows()
{
	if (!mPanel)
		return;

	// Same colour language as the own health module: white bar, amber when hurt, red when critical.
	const auto pulse = 0.5f + 0.5f * FMath::Sin(mVisualsTime * 2.0f * PI * SQUAD_VISOR_CRITICAL_PULSE_HZ);
	for (int32 i = 0; i < mRows.Num(); ++i)
	{
		const auto isShown = mMembers.IsValidIndex(i);
		mRows[i]->SetVisibility(isShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (!isShown)
			continue;

		const auto isDead = IsMemberDead(i);
		const auto isCritical = IsMemberCritical(i);
		const auto fraction = GetMemberHealthFraction(i);
		const auto hurt = visor::GetHealthHurtAmount(fraction);
		const auto critical = visor::GetHealthCriticalAmount(fraction);
		const auto hit = mRowVisuals.IsValidIndex(i) ? mRowVisuals[i].HitTimeLeft / HIT_FLASH_DURATION : 0.0f;

		mRowNames[i]->SetText(GetMemberNameText(i));
		mRowNames[i]->SetColorAndOpacity(FSlateColor(isDead ? visor::WithAlpha(visor::TEXT_MAIN, SQUAD_VISOR_DEAD_NAME_ALPHA) : visor::TEXT_MAIN));

		auto valueColor = isDead ? visor::DANGER
			: isCritical ? visor::HEALTH_CRITICAL_TEXT
			: FMath::Lerp(visor::TEXT_MAIN, visor::HEALTH_HURT_TEXT, hurt);
		// A hit flashes the number white-hot, then it settles back.
		if (!isDead)
			valueColor = FMath::Lerp(valueColor, FLinearColor::White, hit);
		mRowValues[i]->SetText(GetMemberValueText(i));
		mRowValues[i]->SetColorAndOpacity(FSlateColor(valueColor));
		mRowValues[i]->SetRenderScale(FVector2D(1.0f + 0.15f * hit));

		mRowBars[i]->SetVisibility(isDead ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		mRowHealthBars[i]->SetPercent(fraction);
		mRowHealthBars[i]->SetFillColorAndOpacity(FMath::Lerp(FMath::Lerp(visor::TEXT_MAIN, visor::HEALTH_HURT, hurt), visor::HEALTH_CRITICAL_TEXT, critical));
		// The lost health stays lit in amber while it drains.
		mRowTrailBars[i]->SetPercent(GetMemberTrailFraction(i));
		mRowTrailBars[i]->SetFillColorAndOpacity(FMath::Lerp(visor::HEALTH_HURT, FLinearColor::White, hit * 0.5f));

		auto rowFill = FLinearColor::Transparent;
		auto rowOutline = FLinearColor::Transparent;
		if (isCritical)
		{
			rowFill = visor::WithAlpha(visor::HEALTH_CRITICAL, 0.22f + 0.18f * pulse);
			rowOutline = visor::WithAlpha(visor::HEALTH_CRITICAL, 0.65f + 0.35f * pulse);
		}
		else if (hit > 0.0f)
		{
			rowFill = visor::WithAlpha(visor::HEALTH_HURT, 0.25f * hit);
		}
		mRows[i]->SetBrush(visor::MakeRoundedBrush(rowFill, rowOutline, 1.5f, SQUAD_VISOR_ROW_RADIUS));
	}
}

bool UVisorSquadWidget::HasBadNews(const TArray<FSquadMemberData>& newMembers) const
{
	return newMembers.ContainsByPredicate([this](const FSquadMemberData& newMember)
	{
		const auto* oldMember = mMembers.FindByPredicate([&newMember](const FSquadMemberData& member) { return member.PlayerId == newMember.PlayerId; });
		return oldMember && ((newMember.IsDead && !oldMember->IsDead) || newMember.Health < oldMember->Health);
	});
}
