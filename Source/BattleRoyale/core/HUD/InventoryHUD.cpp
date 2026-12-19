// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryHUD.h"
#include "IInventoryHUD.h"
#include "ISuitModeHUD.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/PickableObjects/IPickupObject.h"
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"
#include "BattleRoyale/core/Utils/UtilsLibrary.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryBagVisual.h"
#include "Kismet/GameplayStatics.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Character/Components/IInventoryComponent.h"
#include "BattleRoyale/core/HUD/Visor/VisorInventoryWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorLayer.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"

// CharacterBase.h brings the Windows GetObject macro (OnlineSubsystemSteam headers); undef it so it
// does not leak into the next files of this unity build block (TScriptInterface::GetObject).
#undef GetObject

const FString INVENTORY_HUD_NAME("InventoryHUD");

void AInventoryHUD::Initialize(int maxInventoryItems, int hudIndex, APlayerController* playerController,
	TArray<TSubclassOf<UUserWidget>> widgetClasses, UVisorLayer* visorLayer)
{
	mPlayerController = playerController;
	mInventoryCapacity = maxInventoryItems;
	for (const auto& widgetClass : widgetClasses)
	{
		auto* widget = UVisorLayer::CreateHUDWidget(hudIndex, INVENTORY_HUD_NAME, playerController, widgetClass, visorLayer);
		if (auto* visorInventory = Cast<UVisorInventoryWidget>(widget))
		{
			mVisorInventory = visorInventory;
			mVisorInventory->OnDropRequested.AddUObject(this, &ThisClass::OnVisorDropRequested);
			mVisorInventory->OnEquipRequested.AddUObject(this, &ThisClass::OnVisorEquipRequested);
		}
		else if (widget && !mHUDWidget)
		{
			mHUDWidget = widget;
		}
	}

	inventoryBagVisual = NewObject<UInventoryBagVisual>();
	inventoryBagVisual->Initialize(maxInventoryItems);
	BindToDelegate();
}

void AInventoryHUD::BindToDelegate()
{
	const auto gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(this->GetWorld()));
	if (gameInstance)
	{
		const auto eventDispatcher = gameInstance->GetEventDispatcher();
		eventDispatcher->OnShowInventoryScreen.AddDynamic(this, &ThisClass::OnShowInventoryScreen);
		eventDispatcher->OnHideInventoryScreen.AddDynamic(this, &ThisClass::OnHideInventoryScreen);
		eventDispatcher->OnRefreshInventory.AddDynamic(this, &ThisClass::OnRefreshInventory);
		eventDispatcher->OnSuitModeChanged.AddDynamic(this, &ThisClass::OnSuitModeChanged);
	}
}

void AInventoryHUD::OnSuitModeChanged(ESuitMode suitMode)
{
	if (mVisorInventory)
		ISuitModeHUD::Execute_OnSuitModeChanged(mVisorInventory, suitMode);
}

void AInventoryHUD::OnShowInventoryScreen(const TScriptInterface<IIInventoryBag> inventoryBag, const TScriptInterface<IPickupObject> equippedObject)
{
	// The equipped object is in the hand (weapon module), not in the stowed inventory.
	if (mVisorInventory)
	{
		ShowOnVisor(inventoryBag);
		SetMouseForInventory(true);
	}

	if (mHUDWidget && mHUDWidget->GetClass()->ImplementsInterface(UIInventoryHUD::StaticClass()))
	{
		inventoryBagVisual->Refresh(inventoryBag);

		APickableObjectBase* pickableObject = nullptr;

		// GetObject collides with the Windows GDI macro (GetObjectA/W) leaked into this
		// unity build block via OnlineSubsystemSteam headers; undef it before calling.
#undef GetObject
		if(const auto object = equippedObject.GetObject())
			pickableObject = Cast<APickableObjectBase>(object);
		
		IIInventoryHUD::Execute_OnShowInventoryOnScreen(mHUDWidget, inventoryBagVisual, pickableObject);
	}
}

void AInventoryHUD::OnHideInventoryScreen()
{
	if (mVisorInventory)
	{
		mVisorInventory->HideInventory();
		SetMouseForInventory(false);
	}

	if (mHUDWidget && mHUDWidget->GetClass()->ImplementsInterface(UIInventoryHUD::StaticClass()))
	{
		IIInventoryHUD::Execute_OnHideInventoryOnScreen(mHUDWidget);
	}
}

void AInventoryHUD::OnRefreshInventory(const TScriptInterface<IIInventoryBag> inventoryBag)
{
	if (mVisorInventory && mVisorInventory->IsInventoryShown())
		ShowOnVisor(inventoryBag);

	if (mHUDWidget && mHUDWidget->GetClass()->ImplementsInterface(UIInventoryHUD::StaticClass()))
	{
		inventoryBagVisual->Refresh(inventoryBag);
		IIInventoryHUD::Execute_OnRefreshInventory(mHUDWidget, inventoryBagVisual);
	}
}

void AInventoryHUD::ShowOnVisor(const TScriptInterface<IIInventoryBag>& inventoryBag) const
{
	const auto items = UGameplayBlueprintFunctionLibrary::MakeInventoryItemFacts(inventoryBag);
	mVisorInventory->ShowInventory(UGameplayBlueprintFunctionLibrary::MakeInventoryView(
		items, UVisorInventoryWidget::NUM_WEAPON_SLOTS, FMath::Min(mInventoryCapacity, UVisorInventoryWidget::NUM_ITEM_SLOTS)));
}

void AInventoryHUD::SetMouseForInventory(bool isInventoryOpen) const
{
	if (!mPlayerController)
		return;

	mPlayerController->SetShowMouseCursor(isInventoryOpen);
	if (isInventoryOpen)
	{
		// The game keeps its input (moving, closing the inventory); the visor never takes the clicks
		// (it is hit test invisible), the module reads them from the player controller.
		FInputModeGameAndUI inputMode;
		inputMode.SetHideCursorDuringCapture(false);
		inputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
		mPlayerController->SetInputMode(inputMode);
	}
	else
	{
		mPlayerController->SetInputMode(FInputModeGameOnly());
	}
}

void AInventoryHUD::OnVisorDropRequested(int32 itemId) const
{
	const auto* character = mPlayerController ? Cast<IICharacter>(mPlayerController->GetCharacter()) : nullptr;
	if (!character)
		return;
	if (const auto inventoryComponent = character->GetInventoryComponent())
		inventoryComponent->OnDropInventoryItem(itemId);
}

void AInventoryHUD::OnVisorEquipRequested(int32 itemId) const
{
	// Same as the equip heal item key: the ability equips the heal cell.
	if (const auto* character = mPlayerController ? Cast<ACharacterBase>(mPlayerController->GetCharacter()) : nullptr)
		character->OnInputActionEquipHealItem();
}
