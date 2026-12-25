// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/PickableObjects/Weapons/IWeapon.h"
#include "Blueprint/UserWidget.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "BattleRoyale/core/Team/SquadMemberData.h"
#include "CharacterHUD.generated.h"

class UVisorLayer;

/**
 * Basic character HUD.
 * Owns one widget per class in its widget list and forwards every game event to each widget that
 * implements the matching I*HUD interface. Visor modules (UVisorModuleWidget) are placed on the visor
 * layer; any other widget goes to the viewport.
 */

UCLASS()
class BATTLEROYALE_API ACharacterHUD : public AActor
{
	GENERATED_BODY()

public:
	ACharacterHUD();

	void Initialize(int hudIndex, APlayerController* playerController, TArray<TSubclassOf<UUserWidget>> CharacterHUDWidgetClasses, UVisorLayer* visorLayer);

	// Collapses the named widgets inside the HUD widgets (legacy parts already replaced by a visor module).
	void CollapseWidgets(const TArray<FName>& widgetNames);
	// Gives back to every collapsed widget the visibility it had before.
	void RestoreCollapsedWidgets();

private:
	void BindToDelegate();

	template<class TFunction>
	void ForEachWidgetImplementing(const UClass* interfaceClass, TFunction&& function) const;

	UFUNCTION()
	void OnEquippedWeapon(TScriptInterface<IWeapon> weapon);
	UFUNCTION()
	void OnUnEquippedWeapon();
	UFUNCTION()
	void OnRefreshCrosshair(float spread, AActor* targetActor, bool isAiming, bool isMagazineAlmostEmpty);
	UFUNCTION()
	void OnRefreshHealthReceived(float health);
	UFUNCTION()
	void OnRefreshAmmo(int32 ammo, int32 magazineCapacity);
	UFUNCTION()
	void OnRefreshTotalAmmo(int32 totalAmmo);
	UFUNCTION()
	void OnPlayerDead();
	UFUNCTION()
	void OnRefreshNumKills(int numKills);
	UFUNCTION()
	void OnGameStarted();
	UFUNCTION()
	void OnInitializeSkills(const TArray<FSkillData>& skills);
	UFUNCTION()
	void OnStartSkillCoolDown(const FGameplayTag& skillTag);
	UFUNCTION()
	void OnStopSkillCoolDown(const FGameplayTag& skillTag);
	UFUNCTION()
	void OnToggleSkillsPanel();
	UFUNCTION()
	void OnShowPickupPrompt(const FPickupPromptData& data);
	UFUNCTION()
	void OnHidePickupPrompt();
	UFUNCTION()
	void OnRefreshPickupMarkers(const TArray<FPickupMarkerData>& markers);
	UFUNCTION()
	void OnSuitModeChanged(ESuitMode suitMode);
	UFUNCTION()
	void OnRefreshSquad(const TArray<FSquadMemberData>& members);

	UPROPERTY()
	TArray<UUserWidget*> mHUDWidgets;

	UPROPERTY()
	TMap<UWidget*, ESlateVisibility> mCollapsedWidgets;
};

template<class TFunction>
void ACharacterHUD::ForEachWidgetImplementing(const UClass* interfaceClass, TFunction&& function) const
{
	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(interfaceClass))
		{
			function(widget);
		}
	}
}
