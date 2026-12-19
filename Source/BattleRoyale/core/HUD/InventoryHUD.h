// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Blueprint/UserWidget.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "InventoryHUD.generated.h"

class UInventoryBagVisual;
class UVisorInventoryWidget;
class UVisorLayer;
class IPickupObject;
struct FInventoryArray;
/**
 * 
 */
UCLASS()
class BATTLEROYALE_API AInventoryHUD : public AActor
{
	GENERATED_BODY()

public:	
	// A UVisorInventoryWidget class goes to the visor; any other class is the legacy inventory widget.
	void Initialize(int maxInventoryItems, int hudIndex, APlayerController* playerController, TArray<TSubclassOf<UUserWidget>> widgetClasses, UVisorLayer* visorLayer = nullptr);

private:
	void BindToDelegate();
	
	UFUNCTION()
	void OnShowInventoryScreen(const TScriptInterface<IIInventoryBag> inventoryBag, const TScriptInterface<IPickupObject> equippedObject);

	UFUNCTION()
	void OnHideInventoryScreen();

	UFUNCTION()
	void OnRefreshInventory(const TScriptInterface<IIInventoryBag> inventoryBag);

	UFUNCTION()
	void OnSuitModeChanged(ESuitMode suitMode);

	void ShowOnVisor(const TScriptInterface<IIInventoryBag>& inventoryBag) const;
	// The visor module reads the mouse: cursor shown while the inventory is open.
	void SetMouseForInventory(bool isInventoryOpen) const;
	void OnVisorDropRequested(int32 itemId) const;
	void OnVisorEquipRequested(int32 itemId) const;
public:
	UPROPERTY()
	UUserWidget* mHUDWidget;

	UPROPERTY()
	UInventoryBagVisual* inventoryBagVisual;

private:
	UPROPERTY()
	TObjectPtr<UVisorInventoryWidget> mVisorInventory;
	// Stowed weapons and items together (UInventoryComponent::MaxInventoryItems).
	int32 mInventoryCapacity = 0;
	UPROPERTY()
	TObjectPtr<APlayerController> mPlayerController;
};
