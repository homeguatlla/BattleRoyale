#pragma once

#include "CoreMinimal.h"
#include "VisorAnnouncementWidget.h"
#include "VisorKillBannerWidget.generated.h"

class UTextBlock;

/**
 * Kill banner of the helmet visor, above the crosshair: shown for BannerDuration when the local player kills
 * someone. Kills chained while it is shown restart it and count up a streak (x2, x3...).
 */
UCLASS()
class BATTLEROYALE_API UVisorKillBannerWidget : public UVisorAnnouncementWidget
{
	GENERATED_BODY()

public:
	UVisorKillBannerWidget(const FObjectInitializer& objectInitializer);

	virtual void OnAnnounceLocalKill_Implementation(const FString& victimName) override;

	// Seconds the banner stays, fade-out included.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Kill Banner")
	float BannerDuration = 2.5f;

protected:
	virtual void BuildTree() override;
	virtual void TickAnimation(float deltaTime) override;

private:
	UPROPERTY()
	UTextBlock* mVictimText = nullptr;
	UPROPERTY()
	UTextBlock* mStreakText = nullptr;

	float mAge = 0.0f;
	int32 mStreak = 0;
};
