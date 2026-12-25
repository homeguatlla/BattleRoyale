// Fill out your copyright notice in the Description page of Project Settings.

#include "CharacterHUD.h"

#include "IGameHUD.h"
#include "IHealthHUD.h"
#include "IPickupHUD.h"
#include "ISquadHUD.h"
#include "ISuitModeHUD.h"
#include "IPlayerHUD.h"
#include "ISkillsHUD.h"
#include "IWeaponHUD.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/PickableObjects/IPickupObject.h"
#include "Kismet/GameplayStatics.h"
#include "Visor/VisorLayer.h"

const FString CHARACTER_HUD_NAME("CharacterHUD");

ACharacterHUD::ACharacterHUD()
{

}

void ACharacterHUD::Initialize(
	int hudIndex, 
	APlayerController* playerController, 
	TArray<TSubclassOf<UUserWidget>> widgetsClasses,
	UVisorLayer* visorLayer)
{
	for (const TSubclassOf<UUserWidget>& widgetClass : widgetsClasses)
	{
		if (UUserWidget* widget = UVisorLayer::CreateHUDWidget(hudIndex, CHARACTER_HUD_NAME, playerController, widgetClass, visorLayer))
		{
			mHUDWidgets.Add(widget);
		}
	}

	BindToDelegate();
}

void ACharacterHUD::CollapseWidgets(const TArray<FName>& widgetNames)
{
	for (const FName& widgetName : widgetNames)
	{
		UWidget* foundWidget = nullptr;
		for (const UUserWidget* hudWidget : mHUDWidgets)
		{
			foundWidget = hudWidget ? hudWidget->GetWidgetFromName(widgetName) : nullptr;
			if (foundWidget)
			{
				break;
			}
		}

		if (!foundWidget)
		{
			UE_LOG(LogTemp, Warning, TEXT("ACharacterHUD::CollapseWidgets widget '%s' not found"), *widgetName.ToString());
			continue;
		}
		if (!mCollapsedWidgets.Contains(foundWidget))
		{
			mCollapsedWidgets.Add(foundWidget, foundWidget->GetVisibility());
		}
		foundWidget->SetVisibility(ESlateVisibility::Collapsed);
		UE_LOG(LogTemp, Log, TEXT("ACharacterHUD::CollapseWidgets collapsed %s (%s)"), *widgetName.ToString(), *foundWidget->GetClass()->GetName());
	}
}

void ACharacterHUD::RestoreCollapsedWidgets()
{
	for (const TPair<UWidget*, ESlateVisibility>& entry : mCollapsedWidgets)
	{
		if (entry.Key)
		{
			entry.Key->SetVisibility(entry.Value);
		}
	}
	mCollapsedWidgets.Reset();
}

void ACharacterHUD::BindToDelegate()
{
	const auto gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(this->GetWorld()));
	if (gameInstance)
	{
		const auto eventDispatcher = gameInstance->GetEventDispatcher();

		eventDispatcher->OnEquippedWeapon.AddDynamic(this, &ThisClass::OnEquippedWeapon);

		eventDispatcher->OnUnEquippedWeapon.AddDynamic(this, &ThisClass::OnUnEquippedWeapon);
		eventDispatcher->OnRefreshCrosshair.AddDynamic(this, &ThisClass::OnRefreshCrosshair);
		eventDispatcher->OnRefreshHealth.AddDynamic(this, &ThisClass::OnRefreshHealthReceived);
		eventDispatcher->OnRefreshAmmo.AddDynamic(this, &ThisClass::OnRefreshAmmo);
		eventDispatcher->OnRefreshTotalAmmo.AddDynamic(this, &ThisClass::OnRefreshTotalAmmo);
		
		eventDispatcher->OnPlayerDead.AddDynamic(this, &ThisClass::OnPlayerDead);
		eventDispatcher->OnRefreshNumKills.AddDynamic(this, &ThisClass::OnRefreshNumKills);

		eventDispatcher->OnGameStarted.AddDynamic(this, &ThisClass::OnGameStarted);

		eventDispatcher->OnInitializeSkills.AddDynamic(this, &ThisClass::OnInitializeSkills);
		eventDispatcher->OnStartSkillCooldown.AddDynamic(this, &ThisClass::OnStartSkillCoolDown);
		eventDispatcher->OnStopSkillCooldown.AddDynamic(this, &ThisClass::OnStopSkillCoolDown);
		eventDispatcher->OnToggleSkillsPanel.AddDynamic(this, &ThisClass::OnToggleSkillsPanel);

		eventDispatcher->OnShowPickupPrompt.AddDynamic(this, &ThisClass::OnShowPickupPrompt);
		eventDispatcher->OnHidePickupPrompt.AddDynamic(this, &ThisClass::OnHidePickupPrompt);
		eventDispatcher->OnRefreshPickupMarkers.AddDynamic(this, &ThisClass::OnRefreshPickupMarkers);

		eventDispatcher->OnSuitModeChanged.AddDynamic(this, &ThisClass::OnSuitModeChanged);

		eventDispatcher->OnRefreshSquad.AddDynamic(this, &ThisClass::OnRefreshSquad);
	}
}

void ACharacterHUD::OnEquippedWeapon(TScriptInterface<IWeapon> weapon)
{
	const IPickupObject* pickupObject = Cast<IPickupObject>(weapon.GetInterface());
	const FName weaponName = pickupObject ? pickupObject->GetPickableName() : NAME_None;
	ForEachWidgetImplementing(UWeaponHUD::StaticClass(), [&weapon, weaponName](UUserWidget* widget)
	{
		IWeaponHUD::Execute_OnEquippedWeapon(widget, weapon->GetCrosshairWidget(), weaponName);
	});
}

void ACharacterHUD::OnUnEquippedWeapon()
{
	ForEachWidgetImplementing(UWeaponHUD::StaticClass(), [](UUserWidget* widget)
	{
		IWeaponHUD::Execute_OnUnEquippedWeapon(widget);
	});
}

void ACharacterHUD::OnRefreshCrosshair(float spread, AActor* targetActor, bool isAiming, bool isMagazineAlmostEmpty)
{
	ForEachWidgetImplementing(UPlayerHUD::StaticClass(), [&](UUserWidget* widget)
	{
		IPlayerHUD::Execute_OnRefreshCrosshair(widget, spread, targetActor, isAiming, isMagazineAlmostEmpty);
	});
}

void ACharacterHUD::OnRefreshHealthReceived(float health)
{
	ForEachWidgetImplementing(UHealthHUD::StaticClass(), [health](UUserWidget* widget)
	{
		IHealthHUD::Execute_OnRefreshHealth(widget, health);
	});
}

void ACharacterHUD::OnRefreshAmmo(int32 ammo, int32 magazineCapacity)
{
	ForEachWidgetImplementing(UWeaponHUD::StaticClass(), [ammo, magazineCapacity](UUserWidget* widget)
	{
		IWeaponHUD::Execute_OnRefreshAmmo(widget, ammo, magazineCapacity);
	});
}

void ACharacterHUD::OnRefreshTotalAmmo(int32 totalAmmo)
{
	ForEachWidgetImplementing(UWeaponHUD::StaticClass(), [totalAmmo](UUserWidget* widget)
	{
		IWeaponHUD::Execute_OnRefreshTotalAmmo(widget, totalAmmo);
	});
}

void ACharacterHUD::OnPlayerDead()
{
	ForEachWidgetImplementing(UPlayerHUD::StaticClass(), [](UUserWidget* widget)
	{
		IPlayerHUD::Execute_OnPlayerDead(widget);
	});
}

void ACharacterHUD::OnRefreshNumKills(int numKills)
{
	ForEachWidgetImplementing(UPlayerHUD::StaticClass(), [numKills](UUserWidget* widget)
	{
		IPlayerHUD::Execute_OnRefreshNumKills(widget, numKills);
	});
}

void ACharacterHUD::OnGameStarted()
{
	ForEachWidgetImplementing(UGameHUD::StaticClass(), [](UUserWidget* widget)
	{
		IGameHUD::Execute_OnGameStarted(widget);
	});
}

void ACharacterHUD::OnInitializeSkills(const TArray<FSkillData>& skills)
{
	ForEachWidgetImplementing(USkillsHUD::StaticClass(), [&skills](UUserWidget* widget)
	{
		ISkillsHUD::Execute_OnInitializeSkills(widget, skills);
	});
}

void ACharacterHUD::OnStartSkillCoolDown(const FGameplayTag& skillTag)
{
	ForEachWidgetImplementing(USkillsHUD::StaticClass(), [&skillTag](UUserWidget* widget)
	{
		ISkillsHUD::Execute_OnStartSkillCooldown(widget, skillTag);
	});
}

void ACharacterHUD::OnStopSkillCoolDown(const FGameplayTag& skillTag)
{
	ForEachWidgetImplementing(USkillsHUD::StaticClass(), [&skillTag](UUserWidget* widget)
	{
		ISkillsHUD::Execute_OnStopSkillCooldown(widget, skillTag);
	});
}

void ACharacterHUD::OnToggleSkillsPanel()
{
	ForEachWidgetImplementing(USkillsHUD::StaticClass(), [](UUserWidget* widget)
	{
		ISkillsHUD::Execute_OnToggleSkillsPanel(widget);
	});
}

void ACharacterHUD::OnShowPickupPrompt(const FPickupPromptData& data)
{
	ForEachWidgetImplementing(UPickupHUD::StaticClass(), [&data](UUserWidget* widget)
	{
		IPickupHUD::Execute_OnShowPickupPrompt(widget, data);
	});
}

void ACharacterHUD::OnHidePickupPrompt()
{
	ForEachWidgetImplementing(UPickupHUD::StaticClass(), [](UUserWidget* widget)
	{
		IPickupHUD::Execute_OnHidePickupPrompt(widget);
	});
}

void ACharacterHUD::OnRefreshPickupMarkers(const TArray<FPickupMarkerData>& markers)
{
	ForEachWidgetImplementing(UPickupHUD::StaticClass(), [&markers](UUserWidget* widget)
	{
		IPickupHUD::Execute_OnRefreshPickupMarkers(widget, markers);
	});
}

void ACharacterHUD::OnSuitModeChanged(ESuitMode suitMode)
{
	ISuitModeHUD::NotifySuitModeChanged(mHUDWidgets, suitMode);
}

void ACharacterHUD::OnRefreshSquad(const TArray<FSquadMemberData>& members)
{
	ForEachWidgetImplementing(USquadHUD::StaticClass(), [&members](UUserWidget* widget)
	{
		ISquadHUD::Execute_OnRefreshSquad(widget, members);
	});
}
