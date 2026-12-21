// Fill out your copyright notice in the Description page of Project Settings.

#include "PendingLevelPlayerController.h"

#include "Camera/PlayerCameraManager.h"

void APendingLevelPlayerController::PostInitializeComponents()
{
	// Super spawns the camera manager.
	Super::PostInitializeComponents();

	if (PlayerCameraManager)
	{
		PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
	}
}
