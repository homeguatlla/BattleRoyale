// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PendingLevelPlayerController.generated.h"

/**
 * Placeholder controller the engine spawns on clients right after loading a map, until the server
 * replicates the real one (ULocalPlayer::SpawnPlayActor). It keeps the screen black so clients don't
 * see the map before the game HUD (and its countdown background) is ready.
 */
UCLASS(NotBlueprintable, Transient)
class BATTLEROYALE_API APendingLevelPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void PostInitializeComponents() override;
};
