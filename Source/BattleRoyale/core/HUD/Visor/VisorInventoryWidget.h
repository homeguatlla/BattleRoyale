#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/HoldToConfirm.h"
#include "BattleRoyale/core/HUD/InventoryView.h"
#include "VisorInventoryWidget.generated.h"

class UBorder;
class UImage;
class UOverlay;
class UVisorDissolve;
class UCanvasPanel;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnInventorySlotRequest, int32 /*itemId*/);

// Visor module: the stowed inventory, on two wings at the sides of the visor (stowed weapons on the
// left, items on the right) so it curves with the helmet like the other modules. The mouse is found
// on the curved visor through the inverse projection; left click equips a heal cell, holding right
// click drops an item.
// Slots are indexed weapons first, then items. It only asks (OnEquipRequested / OnDropRequested):
// the inventory HUD turns the requests into gameplay.
UCLASS()
class BATTLEROYALE_API UVisorInventoryWidget : public UVisorModuleWidget
{
	GENERATED_BODY()

public:
	UVisorInventoryWidget(const FObjectInitializer& objectInitializer);

	static constexpr int32 NUM_WEAPON_SLOTS = 2;
	// Most item slots drawn (two rows); the bag capacity can show fewer.
	static constexpr int32 NUM_ITEM_SLOTS = 7;

	void ShowInventory(const FInventoryView& view);
	void HideInventory();
	bool IsInventoryShown() const { return mIsShown; }

	int32 GetNumSlots() const { return mSlots.Num(); }
	FText GetSlotNameText(int32 slotIndex) const;
	FText GetSlotValueText(int32 slotIndex) const;
	bool IsSlotLocked(int32 slotIndex) const;
	// Bag use over capacity, e.g. "6/7".
	FText GetCapacityText() const;
	// The icon the slot draws, null when it draws none.
	UTexture2D* GetSlotIcon(int32 slotIndex) const;
	// Where the slot is drawn on the flat visor, in visor UV (0..1).
	FBox2D GetSlotVisorRect(int32 slotIndex) const;
	// The wing that holds the slot.
	FBox2D GetWingVisorRect(int32 slotIndex) const;
	// Where the detail card of the slot goes: next to the slot's wing, towards the centre.
	FBox2D GetDetailVisorRect(int32 slotIndex) const;
	// Line from the hovered slot to its detail card (start, elbow, end); empty without a card.
	TArray<FVector2D> GetLeaderVisorPoints() const;
	// The name as the slot draws it: two-word item names go in two lines.
	FText GetSlotDrawnNameText(int32 slotIndex) const;
	// What an empty weapon slot says; empty for the other slots.
	FText GetSlotHintText(int32 slotIndex) const;

	// Pointer already in visor UV (the mouse is converted with the projection while shown).
	void SetPointerVisorPoint(const FVector2D& visorUV);
	void PressPointer(const FKey& button);
	void ReleasePointer(const FKey& button);
	int32 GetHoveredSlot() const { return mHoveredSlot; }
	float GetDropProgress() const { return mDropHold.GetProgress(); }

	bool IsDetailVisible() const;
	FText GetDetailNameText() const;
	FText GetDetailActionsText() const;

	FOnInventorySlotRequest OnEquipRequested;
	FOnInventorySlotRequest OnDropRequested;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;
	virtual void ApplyModeColours() override;

private:
	void BuildTree();
	void AddSlot(UCanvasPanel* canvas, const FBox2D& visorRect, bool isWeapon);
	// Bordered panel with the visor glow placed on the visor rect; returns its holder.
	UWidget* AddPanel(UCanvasPanel* canvas, const FBox2D& visorRect, UBorder*& outPanel, UBorder*& outGlow);
	UTextBlock* AddText(const TCHAR* fontFace, float size, const FLinearColor& colour, const FName& name = NAME_None);
	static void PlaceInVisorRect(UWidget* widget, UCanvasPanel* canvas, const FBox2D& visorRect);

	// Shrinks the text to the width it gets instead of cutting it.
	UWidget* WrapInShrinkBox(UWidget* content);

	const FInventorySlotView* GetSlotView(int32 slotIndex) const;
	void SetHoveredSlot(int32 slotIndex);
	void CancelDrop();
	// The hold is complete: takes the item away at once and asks for the drop.
	void ConfirmDrop();
	// Leaves the slots as they will be without the item: the ones after it move up.
	void RemoveItemFromSlots(int32 itemId);
	void Refresh();
	void RefreshLeader();
	void RefreshDissolve();
	// Follows the hold while right click is down; rewinds fast when released early.
	void UpdateDissolve(float deltaTime);

	void OnInputTimer();
	void PollMouse();

	// Slot views, weapons then items.
	TArray<FInventorySlotView> mSlots;
	TArray<FBox2D> mSlotRects;
	bool mIsShown = false;

	int32 mHoveredSlot = INDEX_NONE;
	int32 mCapacity = 0;
	int32 mLeftPressedSlot = INDEX_NONE;
	int32 mDropSlot = INDEX_NONE;
	FHoldToConfirm mDropHold;
	// Drops asked for that the bag still has: on a client the server takes a moment to remove them.
	TArray<int32> mPendingDropIds;
	// Slot and amount (0..1) of the dissolve drawn, which can still be rewinding after a release.
	int32 mDissolveSlot = INDEX_NONE;
	float mDissolveProgress = 0.0f;

	FTimerHandle mInputTimer;
	double mLastInputTime = 0.0;
	FVector2D mLastMouseVisorUV = FVector2D(-1.0);
	bool mWasLeftDown = false;
	bool mWasRightDown = false;

	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mSlotBorders;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mSlotNames;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mSlotValues;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mSlotTags;
	// Weapon slots only.
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mWeaponHints;
	UPROPERTY()
	TArray<TObjectPtr<UImage>> mSlotIcons;
	UPROPERTY()
	UImage* mLeaderVertical = nullptr;
	UPROPERTY()
	UImage* mLeaderHorizontal = nullptr;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mSlotGlows;
	UPROPERTY()
	UWidget* mDetailPanel = nullptr;
	UPROPERTY()
	UBorder* mDetailGlow = nullptr;
	// Left wing (weapons) and right wing (items).
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mWingPanels;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mWingGlows;
	UPROPERTY()
	UOverlay* mDissolveHolder = nullptr;
	UPROPERTY()
	UVisorDissolve* mDissolve = nullptr;
	UPROPERTY()
	UTextBlock* mDropLabel = nullptr;
	UPROPERTY()
	UCanvasPanel* mCanvas = nullptr;
	UPROPERTY()
	UBorder* mDetail = nullptr;
	UPROPERTY()
	UTextBlock* mDetailName = nullptr;
	UPROPERTY()
	UTextBlock* mDetailSub = nullptr;
	UPROPERTY()
	UTextBlock* mDetailActions = nullptr;
	UPROPERTY()
	UTextBlock* mTitle = nullptr;
	UPROPERTY()
	UTextBlock* mCapacityLabel = nullptr;
};
