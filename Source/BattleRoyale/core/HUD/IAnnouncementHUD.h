#pragma once

#include "IAnnouncementHUD.generated.h"

UINTERFACE(Blueprintable)
class BATTLEROYALE_API UAnnouncementHUD : public UInterface
{
	GENERATED_BODY()
};

/**
 * One-off messages about the match (as opposed to the match state shown all the time).
 */
class BATTLEROYALE_API IAnnouncementHUD
{
	GENERATED_BODY()

public:
	// Any death in the match, sent to every player.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Announcement HUD")
	void OnAnnounceNewDeath(const FString& killerName, const FString& victimName);

	// The local player killed victimName (also announced through OnAnnounceNewDeath).
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Announcement HUD")
	void OnAnnounceLocalKill(const FString& victimName);

	// The local player died. killerName is empty when unknown (no killer, or its announcement has not
	// arrived yet): the event is sent again with the name once it arrives.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Announcement HUD")
	void OnAnnounceLocalDeath(const FString& killerName);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Announcement HUD")
	void OnAnnouncePlayerWon();

	// The dead local player now spectates the teammate targetName.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Announcement HUD")
	void OnAnnounceSpectating(const FString& targetName);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Announcement HUD")
	void OnAnnounceTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers);
};
