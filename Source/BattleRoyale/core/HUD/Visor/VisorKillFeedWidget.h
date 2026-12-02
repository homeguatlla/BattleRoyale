#pragma once

#include "CoreMinimal.h"
#include "VisorAnnouncementWidget.h"
#include "VisorKillFeedWidget.generated.h"

class UVerticalBox;

/**
 * Kill feed of the helmet visor, at the top right: one angled entry "killer / victim" per death in the match.
 * Entries slide in, fade out after EntryDuration and are capped at MaxEntries (the oldest goes first).
 * Entries involving the local player are highlighted.
 */
UCLASS()
class BATTLEROYALE_API UVisorKillFeedWidget : public UVisorAnnouncementWidget
{
	GENERATED_BODY()

public:
	UVisorKillFeedWidget(const FObjectInitializer& objectInitializer);

	virtual void OnAnnounceNewDeath_Implementation(const FString& killerName, const FString& victimName) override;

	UPROPERTY(EditDefaultsOnly, Category = "Visor|Kill Feed")
	int32 MaxEntries = 5;

	// Seconds an entry stays, fade-out included.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Kill Feed")
	float EntryDuration = 6.0f;

protected:
	virtual void BuildTree() override;
	virtual void TickAnimation(float deltaTime) override;

private:
	struct FKillFeedEntry
	{
		TWeakObjectPtr<UWidget> widget;
		float age = 0.0f;
	};

	UWidget* MakeEntry(const FString& killerName, const FString& victimName);
	void RemoveEntry(int32 index);
	FString GetLocalPlayerNickName() const;

	UPROPERTY()
	UVerticalBox* mEntriesBox = nullptr;

	TArray<FKillFeedEntry> mEntries;
	int32 mNumEntriesCreated = 0;
};
