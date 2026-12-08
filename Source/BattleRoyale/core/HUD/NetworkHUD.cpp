// Fill out your copyright notice in the Description page of Project Settings.


#include "NetworkHUD.h"

#include "IConnectivityHUD.h"
#include "ISuitModeHUD.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Visor/VisorLayer.h"

const FString NETWORK_HUD_NAME("NetworkHUD");

void ANetworkHUD::Initialize(
	int hudIndex,
	APlayerController* playerController,
	TArray<TSubclassOf<UUserWidget>> widgetClasses,
	UVisorLayer* visorLayer)
{
	for (const TSubclassOf<UUserWidget>& widgetClass : widgetClasses)
	{
		if (UUserWidget* widget = UVisorLayer::CreateHUDWidget(hudIndex, NETWORK_HUD_NAME, playerController, widgetClass, visorLayer))
		{
			mHUDWidgets.Add(widget);
		}
	}
	
	BindToDelegate();
}

void ANetworkHUD::BindToDelegate()
{
	const auto gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(this->GetWorld()));
	if (gameInstance)
	{
		const auto eventDispatcher = gameInstance->GetEventDispatcher();
		eventDispatcher->OnShowConnectivity.AddDynamic(this, &ThisClass::OnShowConnectivity);
		eventDispatcher->OnSuitModeChanged.AddDynamic(this, &ThisClass::OnSuitModeChanged);
	}
}

void ANetworkHUD::OnShowConnectivity(int ping)
{
	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(UConnectivityHUD::StaticClass()))
		{
			IConnectivityHUD::Execute_OnShowConnectivity(widget, ping);
		}
	}
}

void ANetworkHUD::OnSuitModeChanged(ESuitMode suitMode)
{
	ISuitModeHUD::NotifySuitModeChanged(mHUDWidgets, suitMode);
}
