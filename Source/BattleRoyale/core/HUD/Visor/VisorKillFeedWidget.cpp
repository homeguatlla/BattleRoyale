#include "VisorKillFeedWidget.h"

#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

namespace
{
	constexpr float KILL_FEED_SLIDE_DURATION = 0.2f;
	constexpr float KILL_FEED_SLIDE_DISTANCE = 48.0f;
	constexpr float KILL_FEED_FADE_DURATION = 0.8f;
	constexpr float KILL_FEED_ENTRY_SPACING = 6.0f;
	constexpr float KILL_FEED_SLASH_HEIGHT = 16.0f;
	const FMargin KILL_FEED_ENTRY_PADDING(18.0f, 5.0f);
}

UVisorKillFeedWidget::UVisorKillFeedWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Top right of the visor (the ping sits at the top left).
	Anchors = FAnchors(1.0f, 0.0f);
	Alignment = FVector2D(1.0f, 0.0f);
	Position = FVector2D(-40.0f, 24.0f);
	// Faded in combat; a new death shows it fully for a moment.
	CombatVisibility = EVisorCombatVisibility::Secondary;
}

void UVisorKillFeedWidget::BuildTree()
{
	mEntriesBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Entries"));
	WidgetTree->RootWidget = mEntriesBox;
}

void UVisorKillFeedWidget::OnAnnounceNewDeath_Implementation(const FString& killerName, const FString& victimName)
{
	Flash();
	if (!mEntriesBox)
	{
		return;
	}

	while (mEntries.Num() >= FMath::Max(1, MaxEntries))
	{
		RemoveEntry(0);
	}

	UWidget* entry = MakeEntry(killerName, victimName);
	UVerticalBoxSlot* entrySlot = mEntriesBox->AddChildToVerticalBox(entry);
	entrySlot->SetHorizontalAlignment(HAlign_Right);
	entrySlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, KILL_FEED_ENTRY_SPACING));

	FKillFeedEntry& newEntry = mEntries.AddDefaulted_GetRef();
	newEntry.widget = entry;
	TickAnimation(0.0f);
	StartAnimation();
}

UWidget* UVisorKillFeedWidget::MakeEntry(const FString& killerName, const FString& victimName)
{
	const FString localName = GetLocalPlayerNickName();
	const bool isLocalKiller = !localName.IsEmpty() && killerName == localName;
	const bool isLocalVictim = !localName.IsEmpty() && victimName == localName;
	// Deaths without a killer (e.g. the zone) arrive with an empty name or the victim's own name.
	const bool hasKiller = !killerName.IsEmpty() && killerName != victimName;

	const FString entryName = FString::Printf(TEXT("Entry%d"), mNumEntriesCreated++);
	const FLinearColor outline = isLocalKiller || isLocalVictim ? visor::HIGHLIGHT : visor::WithAlpha(mAccent, 0.7f);
	UOverlay* panel = MakeAngledPanel(entryName, mPanelFill, outline, isLocalKiller ? 0.35f : 0.15f);

	UHorizontalBox* row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), FName(entryName + TEXT("Row")));
	const FSlateFontInfo nameFont = visor::Font(TEXT("ChakraPetch-SemiBold"), 15);

	if (hasKiller)
	{
		UTextBlock* killerText = MakeText(entryName + TEXT("Killer"), killerName, nameFont, isLocalKiller ? visor::HIGHLIGHT : visor::TEXT_MAIN);
		Cast<UHorizontalBoxSlot>(row->AddChild(killerText))->SetVerticalAlignment(VAlign_Center);

		UHorizontalBoxSlot* slashSlot = Cast<UHorizontalBoxSlot>(row->AddChild(MakeSlash(entryName + TEXT("Slash"), mAccent, KILL_FEED_SLASH_HEIGHT)));
		slashSlot->SetVerticalAlignment(VAlign_Center);
		slashSlot->SetPadding(FMargin(10.0f, 0.0f));
	}

	UTextBlock* victimText = MakeText(entryName + TEXT("Victim"), victimName, nameFont, isLocalVictim ? visor::HIGHLIGHT : visor::TEXT_SUB);
	Cast<UHorizontalBoxSlot>(row->AddChild(victimText))->SetVerticalAlignment(VAlign_Center);

	SetAngledPanelContent(panel, row, KILL_FEED_ENTRY_PADDING);
	return panel;
}

void UVisorKillFeedWidget::TickAnimation(float deltaTime)
{
	for (int32 i = mEntries.Num() - 1; i >= 0; --i)
	{
		FKillFeedEntry& entry = mEntries[i];
		entry.age += deltaTime;
		UWidget* widget = entry.widget.Get();
		if (!widget || entry.age >= EntryDuration)
		{
			RemoveEntry(i);
			continue;
		}

		const float slideIn = FMath::Clamp(entry.age / KILL_FEED_SLIDE_DURATION, 0.0f, 1.0f);
		const float fadeOut = FMath::Clamp((EntryDuration - entry.age) / KILL_FEED_FADE_DURATION, 0.0f, 1.0f);
		const float slideEase = 1.0f - FMath::Square(1.0f - slideIn);
		widget->SetRenderTranslation(FVector2D((1.0f - slideEase) * KILL_FEED_SLIDE_DISTANCE, 0.0f));
		widget->SetRenderOpacity(FMath::Min(slideIn, fadeOut));
	}

	if (mEntries.IsEmpty())
	{
		StopAnimation();
	}
}

void UVisorKillFeedWidget::RemoveEntry(int32 index)
{
	if (UWidget* widget = mEntries[index].widget.Get())
	{
		widget->RemoveFromParent();
	}
	mEntries.RemoveAt(index);
}

FString UVisorKillFeedWidget::GetLocalPlayerNickName() const
{
	const APlayerController* playerController = GetOwningPlayer();
	const IIPlayerState* playerState = Cast<IIPlayerState>(playerController ? playerController->PlayerState : nullptr);
	return playerState ? playerState->GetPlayerNickName() : FString();
}
