#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "IMatchStatusHUD.generated.h"

UINTERFACE(Blueprintable)
class UMatchStatusHUD : public UInterface
{
	GENERATED_BODY()
};

/**
 * State of the match shown all the time (as opposed to one-off announcements).
 */
class BATTLEROYALE_API IMatchStatusHUD
{
	GENERATED_BODY()

public:
	// isTeamMatch is false when every player is a team of its own: numTeamsAlive then equals numPlayersAlive.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Match State")
	void OnRefreshAlive(int32 numPlayersAlive, int32 numTeamsAlive, bool isTeamMatch);

	// Kills of the local player.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Match State")
	void OnRefreshNumKills(int32 numKills);
};
