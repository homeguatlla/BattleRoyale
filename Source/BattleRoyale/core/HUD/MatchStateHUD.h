#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "MatchStateHUD.generated.h"

class UVisorLayer;

/**
 * Match state HUD: players and teams alive and the local player's kills.
 * Owns one widget per class in its widget list and forwards the events to each widget implementing
 * IMatchStatusHUD. Visor modules are placed on the visor layer; any other widget goes to the viewport.
 */
UCLASS()
class BATTLEROYALE_API AMatchStateHUD : public AActor
{
	GENERATED_BODY()

public:
	void Initialize(int hudIndex, APlayerController* playerController, TArray<TSubclassOf<UUserWidget>> widgetClasses, UVisorLayer* visorLayer);

private:
	void BindToDelegate();
	// Teams only make sense when the game mode puts more than one player per team.
	bool IsTeamMatch() const;

	UFUNCTION()
	void OnTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers);
	UFUNCTION()
	void OnRefreshNumKills(int numKills);
	UFUNCTION()
	void OnSuitModeChanged(ESuitMode suitMode);

	UPROPERTY()
	TArray<UUserWidget*> mHUDWidgets;

	TWeakObjectPtr<APlayerController> mPlayerController;
};
