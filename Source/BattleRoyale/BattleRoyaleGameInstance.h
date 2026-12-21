// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "core/Utils/EventDispatcher.h"
#include "Engine/GameInstance.h"
#include "BattleRoyaleGameInstance.generated.h"

/**
 * 
 */
UCLASS()
class BATTLEROYALE_API UBattleRoyaleGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UEventDispatcher* GetEventDispatcher();

	using Super::AddLocalPlayer;
	// Gives local players a placeholder controller that keeps the screen black while a client joins.
	virtual int32 AddLocalPlayer(ULocalPlayer* newPlayer, FPlatformUserId userId) override;

private:	

	UPROPERTY(Transient)
	UEventDispatcher* mEventDispatcher;
};
