// Copyright Epic Games, Inc. All Rights Reserved.

#include "BattleRoyaleHUD.h"

//#include "AutomationBlueprintFunctionLibrary.h"
#include "AnnouncementsHUD.h"
#include "CharacterHUD.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/Utils/UtilsLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Logging/LogMacros.h"
#include "Visor/VisorLayer.h"

namespace
{
	const FString VISOR_LAYER_NAME("VisorLayer");
	// Above the legacy HUD widgets, which use small z-orders.
	constexpr int32 VISOR_LAYER_Z_ORDER = 10;
}

ABattleRoyaleHUD::ABattleRoyaleHUD()
{
	VisorLayerClass = UVisorLayer::StaticClass();
}

void ABattleRoyaleHUD::BeginPlay()
{
	Super::BeginPlay();

	if (CharacterHUDWidgetClasses.Num() <= 0)
	{
		//if(!UAutomationBlueprintFunctionLibrary::AreAutomatedTestsRunning()) doesn't work
		{
			UE_LOG(LogTemp, Warning, TEXT("ABattleRoyaleHUD::BeginPlay Character HUD has no widgets defined"));
		}

		return;
	}

	// Created first: the domain HUDs add their visor modules to it.
	if (VisorLayerClass)
	{
		mVisorLayer = utils::UtilsLibrary::CreateHUDFromClass<UVisorLayer>(
			0,
			VISOR_LAYER_NAME,
			GetOwningPlayerController(),
			VisorLayerClass,
			true,
			VISOR_LAYER_Z_ORDER);
		mVisorLayer->SetVisibility(ESlateVisibility::Collapsed);
		if (const auto gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(GetWorld())))
		{
			gameInstance->GetEventDispatcher()->OnGameStarted.AddUniqueDynamic(this, &ThisClass::OnGameStarted);
			gameInstance->GetEventDispatcher()->OnShowMatchStats.AddUniqueDynamic(this, &ThisClass::OnShowMatchStats);
		}
	}

	mCharacterHUD = CreateHUD<ACharacterHUD>(CharacterHUDWidgetClasses, mVisorLayer);
	mAnnouncementsHUD = CreateHUD<AAnnouncementsHUD>(AnnouncementsHUDWidgetClasses, mVisorLayer);
	mMenuHUD = CreateHUD<AMenuHUD>(MenuHUDWidgetClasses);
	mInventoryHUD = CreateHUD<AInventoryHUD>(MaxInventoryItems, InventoryHUDWidgetClasses, mVisorLayer);
	mNetworkHUD = CreateHUD<ANetworkHUD>(NetworkHUDWidgetClasses, mVisorLayer);
	mMatchStateHUD = CreateHUD<AMatchStateHUD>(MatchStateHUDWidgetClasses, mVisorLayer);

	if (mVisorLayer)
	{
		mCharacterHUD->CollapseWidgets(LegacyWidgetsReplacedByVisor);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ABattleRoyaleHUD::BeginPlay no visor layer (VisorLayerClass is None), legacy HUD kept"));
	}
}

void ABattleRoyaleHUD::OnGameStarted()
{
	if (mVisorLayer)
	{
		mVisorLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void ABattleRoyaleHUD::OnShowMatchStats(const FMatchStatsData& matchStats)
{
	if (mVisorLayer)
		mVisorLayer->SetVisibility(ESlateVisibility::Collapsed);
}

void ABattleRoyaleHUD::ToggleVisorHUD()
{
	if (!mVisorLayer || !mCharacterHUD)
	{
		return;
	}

	if (mVisorLayer->IsVisible())
	{
		mVisorLayer->SetVisibility(ESlateVisibility::Collapsed);
		mCharacterHUD->RestoreCollapsedWidgets();
	}
	else
	{
		mVisorLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
		mCharacterHUD->CollapseWidgets(LegacyWidgetsReplacedByVisor);
	}
}

void ABattleRoyaleHUD::VisorArc(float arcAngle)
{
	if (mVisorLayer)
	{
		mVisorLayer->SetArcAngle(arcAngle);
		mVisorLayer->ApplyProjection();
	}
}

void ABattleRoyaleHUD::VisorCurve(float verticalCurve)
{
	if (mVisorLayer)
	{
		mVisorLayer->SetVerticalCurve(verticalCurve);
		mVisorLayer->ApplyProjection();
	}
}

void ABattleRoyaleHUD::VisorGlow(float strength, float radius)
{
	if (mVisorLayer)
	{
		mVisorLayer->SetGlow(strength, radius);
		mVisorLayer->ApplyProjection();
	}
}

void ABattleRoyaleHUD::VisorHealth(float health)
{
	// Same path as a real health change, so every health widget reacts to it.
	if (const auto gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(GetWorld())))
	{
		gameInstance->GetEventDispatcher()->OnRefreshHealth.Broadcast(health);
	}
}

void ABattleRoyaleHUD::VisorMode(int32 mode)
{
	if (auto* gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(GetWorld())))
		gameInstance->GetEventDispatcher()->OnSuitModeChanged.Broadcast(mode == 1 ? ESuitMode::Combat : ESuitMode::Normal);
}
