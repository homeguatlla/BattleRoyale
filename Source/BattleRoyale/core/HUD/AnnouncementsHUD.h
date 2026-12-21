// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "AnnouncementsHUD.generated.h"

class UVisorLayer;

/**
 * Announcements HUD
 * To show messages not related to the character but to the game (deaths, the local player's kills, victory).
 * Owns one widget per class in its widget list and forwards the events to each widget implementing
 * IAnnouncementHUD. Visor modules are placed on the visor layer; any other widget goes to the viewport.
 */
UCLASS()
class BATTLEROYALE_API AAnnouncementsHUD : public AActor
{
	GENERATED_BODY()

public:
	void Initialize(int hudIndex, APlayerController* playerController, TArray<TSubclassOf<UUserWidget>> widgetClasses, UVisorLayer* visorLayer);

private:
	void BindToDelegate();
	bool IsLocalPlayer(const FString& nickName) const;

	UFUNCTION()
	void OnAnnounceNewDeath(const FString& killerName, const FString& victimName);

	UFUNCTION()
	void OnPlayerDead();

	UFUNCTION()
	void OnAnnouncePlayerWon();
	UFUNCTION()
	void OnSpectatingChanged(const FString& targetName);

	UFUNCTION()
	void OnAnnounceTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers);

	UFUNCTION()
	void OnSuitModeChanged(ESuitMode suitMode);

	UPROPERTY()
	TArray<UUserWidget*> mHUDWidgets;

	TWeakObjectPtr<APlayerController> mPlayerController;

	// The local death (OnPlayerDead) and its announcement (with the killer) arrive in any order.
	FString mLocalKillerName;
	bool mIsLocalPlayerDead = false;
};
