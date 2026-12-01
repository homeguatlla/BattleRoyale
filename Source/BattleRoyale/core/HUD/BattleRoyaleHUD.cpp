// Copyright Epic Games, Inc. All Rights Reserved.

#include "BattleRoyaleHUD.h"

//#include "AutomationBlueprintFunctionLibrary.h"
#include "AnnouncementsHUD.h"
#include "CharacterHUD.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/Utils/UtilsLibrary.h"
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
	}

	mCharacterHUD = CreateHUD<ACharacterHUD>(CharacterHUDWidgetClasses, mVisorLayer);
	mAnnouncementsHUD = CreateHUD<AAnnouncementsHUD>(AnnouncementsHUDWidgetClasses);
	mMenuHUD = CreateHUD<AMenuHUD>(MenuHUDWidgetClasses);
	mInventoryHUD = CreateHUD<AInventoryHUD>(MaxInventoryItems, InventoryHUDWidgetClasses);
	mNetworkHUD = CreateHUD<ANetworkHUD>(NetworkHUDWidgetClasses, mVisorLayer);

	if (mVisorLayer)
	{
		mCharacterHUD->CollapseWidgets(LegacyWidgetsReplacedByVisor);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ABattleRoyaleHUD::BeginPlay no visor layer (VisorLayerClass is None), legacy HUD kept"));
	}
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
