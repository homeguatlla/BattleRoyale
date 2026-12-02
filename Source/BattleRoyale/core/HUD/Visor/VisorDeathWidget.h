#pragma once

#include "CoreMinimal.h"
#include "VisorAnnouncementWidget.h"
#include "VisorDeathWidget.generated.h"

class UTextBlock;

/**
 * Death announcement of the helmet visor: a dark band across the whole width with "ELIMINADO" and who
 * killed the local player (when known). Stays until the match is left. Replaces the legacy death screen.
 */
UCLASS()
class BATTLEROYALE_API UVisorDeathWidget : public UVisorAnnouncementWidget
{
	GENERATED_BODY()

public:
	UVisorDeathWidget(const FObjectInitializer& objectInitializer);

	virtual void OnAnnounceLocalDeath_Implementation(const FString& killerName) override;

protected:
	virtual void BuildTree() override;
	virtual void TickAnimation(float deltaTime) override;

private:
	UPROPERTY()
	UTextBlock* mKillerText = nullptr;

	float mAge = 0.0f;
};
