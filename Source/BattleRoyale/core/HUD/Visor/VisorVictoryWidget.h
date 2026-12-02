#pragma once

#include "CoreMinimal.h"
#include "VisorAnnouncementWidget.h"
#include "VisorVictoryWidget.generated.h"

/**
 * Victory announcement of the helmet visor: a dark band across the whole width with "VICTORIA" in the
 * centre. Appears when the local player (or team) wins and stays until the match is left.
 */
UCLASS()
class BATTLEROYALE_API UVisorVictoryWidget : public UVisorAnnouncementWidget
{
	GENERATED_BODY()

public:
	UVisorVictoryWidget(const FObjectInitializer& objectInitializer);

	virtual void OnAnnouncePlayerWon_Implementation() override;

protected:
	virtual void BuildTree() override;
	virtual void TickAnimation(float deltaTime) override;

private:
	float mAge = 0.0f;
};
