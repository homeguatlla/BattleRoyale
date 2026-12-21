// Fill out your copyright notice in the Description page of Project Settings.


#include "BattleRoyaleGameInstance.h"

#include "Engine/LocalPlayer.h"
#include "core/PlayerController/PendingLevelPlayerController.h"

UEventDispatcher* UBattleRoyaleGameInstance::GetEventDispatcher()
{
	return
		IsValid(mEventDispatcher) ?
		mEventDispatcher :
		mEventDispatcher = NewObject<UEventDispatcher>(this, FName("EventDispatcher"));
}

int32 UBattleRoyaleGameInstance::AddLocalPlayer(ULocalPlayer* newPlayer, FPlatformUserId userId)
{
	// On clients the engine spawns this class after loading a map, until the server replicates the real controller.
	if (newPlayer)
	{
		newPlayer->PendingLevelPlayerControllerClass = APendingLevelPlayerController::StaticClass();
	}

	return Super::AddLocalPlayer(newPlayer, userId);
}
