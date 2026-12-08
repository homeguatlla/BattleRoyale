// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "NetworkHUD.generated.h"

class UVisorLayer;

/**
 * Network HUD (connection quality). Owns one widget per class in its widget list and forwards the
 * connectivity events to each widget implementing IConnectivityHUD. Visor modules are placed on the
 * visor layer; any other widget goes to the viewport.
 */
UCLASS()
class BATTLEROYALE_API ANetworkHUD : public AActor
{
	GENERATED_BODY()

public:
	void Initialize(int hudIndex, APlayerController* playerController, TArray<TSubclassOf<UUserWidget>> widgetClasses, UVisorLayer* visorLayer);

private:
	void BindToDelegate();
	
	UFUNCTION()
	void OnShowConnectivity(int ping);
	UFUNCTION()
	void OnSuitModeChanged(ESuitMode suitMode);

	UPROPERTY()
	TArray<UUserWidget*> mHUDWidgets;
};
