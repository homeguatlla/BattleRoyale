// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/Utils/Stats/PlayerStatsData.h"
#include "Blueprint/UserWidget.h"
#include "MenuHUD.generated.h"

class UMatchStatsWidget;

/**
 * Basic Menu HUD
 */

UCLASS()
class BATTLEROYALE_API AMenuHUD : public AActor
{
	GENERATED_BODY()

public:
	AMenuHUD();

	// A UMatchStatsWidget class is the stats screen; any other class is the legacy menu widget, whose own
	// stats panel is only used when there is no UMatchStatsWidget.
	void Initialize(int hudIndex, APlayerController* playerController, TArray<TSubclassOf<UUserWidget>> MenuHUDWidgetClasses);

private:
	void BindToDelegate();

	UFUNCTION()
	void OnGameStarted();
	UFUNCTION()
	void OnGameOver();
	UFUNCTION()
	void OnRefreshCountDown(float time);
	UFUNCTION()
	void OnFinishCountDown();
	UFUNCTION()
	void OnSetVisibilityCountDown(bool visible);
	UFUNCTION()
	void OnShowStatsScreen(const FPlayerStatsData& playerStatsData);
	UFUNCTION()
	void OnHideStatsScreen();
	UFUNCTION()
	void OnShowMatchStats(const FMatchStatsData& matchStats);
	UFUNCTION()
	void OnMatchEnded();

	void OnBackToMenuRequested() const;
	// Once the local player is out or has won, the visor and UMatchStatsWidget replace the whole legacy menu.
	void CollapseLegacyWidget() const;
	bool DoesLegacyWidgetImplement(const UClass* interfaceClass) const;
	
public:
	UPROPERTY()
	UUserWidget* mHUDWidget;

private:
	UPROPERTY()
	TObjectPtr<UMatchStatsWidget> mMatchStatsWidget;
	UPROPERTY()
	TObjectPtr<APlayerController> mPlayerController;
};
