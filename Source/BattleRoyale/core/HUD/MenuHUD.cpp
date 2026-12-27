// Fill out your copyright notice in the Description page of Project Settings.

#include "MenuHUD.h"

#include "ICounterDownMenuHUD.h"
#include "IGameHUD.h"
#include "IStatsMenuHUD.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/GameMode/IGameState.h"
#include "BattleRoyale/core/Utils/UtilsLibrary.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/MatchStatsWidget.h"

const FString MENU_HUD_NAME("MenuHUD");

namespace
{
	// Above the visor layer and the legacy HUD widgets.
	constexpr int32 MATCH_STATS_Z_ORDER = 20;
	// Any non-empty interaction makes the player state leave the match.
	const FString MENU_HUD_EXIT_ACTION("Exit");
}

AMenuHUD::AMenuHUD()
{

}

void AMenuHUD::Initialize(
	int hudIndex, 
	APlayerController* playerController, 
	TArray<TSubclassOf<UUserWidget>> widgetsClasses)
{
	mPlayerController = playerController;
	for (const auto& widgetClass : widgetsClasses)
	{
		if (!widgetClass)
			continue;

		if (widgetClass->IsChildOf(UMatchStatsWidget::StaticClass()))
		{
			mMatchStatsWidget = utils::UtilsLibrary::CreateHUDFromClass<UUserWidget, UMatchStatsWidget>(
				hudIndex, MENU_HUD_NAME, playerController, widgetClass, true, MATCH_STATS_Z_ORDER);
			mMatchStatsWidget->OnBackToMenuRequested.AddUObject(this, &ThisClass::OnBackToMenuRequested);
		}
		else if (!mHUDWidget)
		{
			mHUDWidget = utils::UtilsLibrary::CreateHUDFromClass<UUserWidget>(hudIndex, MENU_HUD_NAME, playerController, widgetClass);
		}
	}

	BindToDelegate();
}

void AMenuHUD::BindToDelegate()
{
	const auto gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(this->GetWorld()));
	if (gameInstance)
	{
		const auto eventDispatcher = gameInstance->GetEventDispatcher();
		eventDispatcher->OnGameStarted.AddDynamic(this, &ThisClass::OnGameStarted);
		eventDispatcher->OnGameOver.AddDynamic(this, &ThisClass::OnGameOver);
		
		eventDispatcher->OnRefreshCountDown.AddDynamic(this, &ThisClass::OnRefreshCountDown);
		eventDispatcher->OnFinishCountDown.AddDynamic(this, &ThisClass::OnFinishCountDown);
		eventDispatcher->OnSetVisibilityCountDown.AddDynamic(this, &ThisClass::OnSetVisibilityCountDown);

		eventDispatcher->OnShowStatsScreen.AddDynamic(this, &ThisClass::OnShowStatsScreen);
		eventDispatcher->OnHideStatsScreen.AddDynamic(this, &ThisClass::OnHideStatsScreen);
		eventDispatcher->OnShowMatchStats.AddDynamic(this, &ThisClass::OnShowMatchStats);
		eventDispatcher->OnMatchEnded.AddDynamic(this, &ThisClass::OnMatchEnded);
	}
}

void AMenuHUD::OnGameStarted()
{
	if (DoesLegacyWidgetImplement(UGameHUD::StaticClass()))
	{
		IGameHUD::Execute_OnGameStarted(mHUDWidget);
	}
}

void AMenuHUD::OnGameOver()
{
	if (mMatchStatsWidget)
	{
		CollapseLegacyWidget();
		return;
	}

	if (DoesLegacyWidgetImplement(UGameHUD::StaticClass()))
	{
		IGameHUD::Execute_OnGameOver(mHUDWidget);
	}
}

void AMenuHUD::OnRefreshCountDown(float time)
{
	if(DoesLegacyWidgetImplement(UCounterDownMenuHUD::StaticClass()))
	{
		ICounterDownMenuHUD::Execute_OnRefreshCountDown(mHUDWidget, time);
	}
}

void AMenuHUD::OnFinishCountDown()
{
	if(DoesLegacyWidgetImplement(UCounterDownMenuHUD::StaticClass()))
	{
		ICounterDownMenuHUD::Execute_OnFinishCountDown(mHUDWidget);
	}
}

void AMenuHUD::OnSetVisibilityCountDown(bool visible)
{
	if(DoesLegacyWidgetImplement(UCounterDownMenuHUD::StaticClass()))
	{
		ICounterDownMenuHUD::Execute_OnSetVisibilityCountDown(mHUDWidget, visible);
	}
}

void AMenuHUD::OnShowStatsScreen(const FPlayerStatsData& playerStatsData)
{
	if (mMatchStatsWidget)
	{
		CollapseLegacyWidget();
		return;
	}

	if(DoesLegacyWidgetImplement(UStatsMenuHUD::StaticClass()))
	{
		IStatsMenuHUD::Execute_OnShowStatsScreen(mHUDWidget, playerStatsData);
	}
}

void AMenuHUD::OnHideStatsScreen()
{
	if(DoesLegacyWidgetImplement(UStatsMenuHUD::StaticClass()))
	{
		IStatsMenuHUD::Execute_OnHideStatsScreen(mHUDWidget);
	}
}

void AMenuHUD::OnShowMatchStats(const FMatchStatsData& matchStats)
{
	if (mPlayerController)
		mPlayerController->SetShowMouseCursor(true);
	if (!mMatchStatsWidget)
		return;

	CollapseLegacyWidget();
	IStatsMenuHUD::Execute_OnShowMatchStats(mMatchStatsWidget, matchStats);
	if (mPlayerController)
	{
		FInputModeUIOnly inputMode;
		inputMode.SetWidgetToFocus(mMatchStatsWidget->TakeWidget());
		mPlayerController->SetInputMode(inputMode);
	}
}

void AMenuHUD::OnMatchEnded()
{
	if (mMatchStatsWidget)
		mMatchStatsWidget->NotifyMatchEnded();
}

void AMenuHUD::OnBackToMenuRequested() const
{
	if (auto* gameState = Cast<IIGameState>(GetWorld()->GetGameState()))
		gameState->PlayerInteraction(mPlayerController, MENU_HUD_EXIT_ACTION);
}

void AMenuHUD::CollapseLegacyWidget() const
{
	if (mHUDWidget)
		mHUDWidget->SetVisibility(ESlateVisibility::Collapsed);
}

bool AMenuHUD::DoesLegacyWidgetImplement(const UClass* interfaceClass) const
{
	return mHUDWidget && mHUDWidget->GetClass()->ImplementsInterface(interfaceClass);
}
