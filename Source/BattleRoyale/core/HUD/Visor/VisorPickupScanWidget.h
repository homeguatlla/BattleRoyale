#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/IPickupHUD.h"
#include "BattleRoyale/core/HUD/PickupPromptData.h"
#include "VisorPickupScanWidget.generated.h"

class APlayerController;
class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UTextBlock;
class UVisorBoxMarks;
class UWidget;

/**
 * Pickup scan of the helmet visor, fed by ACharacterHUD through IPickupHUD: the visor locks the object
 * the local player can pick up (3D corner marks on its box), draws a leader line to an ID card that types
 * "IDENTIFICANDO..." and then the object name and amount, next to the pickup key. Only in normal suit
 * mode: in combat the pickup prompt pill is enough. It covers the whole visor and is drawn on it, so it is curved like the
 * rest of the HUD; the marks are placed with the visor projection so they land on the object.
 */
UCLASS()
class BATTLEROYALE_API UVisorPickupScanWidget : public UVisorModuleWidget, public IPickupHUD
{
	GENERATED_BODY()

public:
	UVisorPickupScanWidget(const FObjectInitializer& objectInitializer);

	virtual void OnShowPickupPrompt_Implementation(const FPickupPromptData& data) override;
	virtual void OnHidePickupPrompt_Implementation() override;
	virtual void OnSuitModeChanged_Implementation(ESuitMode suitMode) override;

	// Seconds the card shows "IDENTIFICANDO..." before typing the object.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup", meta = (ClampMin = "0"))
	float IdentifyTime = 0.6f;

	// Characters typed per second.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup", meta = (ClampMin = "1"))
	float TypingSpeed = 30.0f;

	// Key shown when the pickup key can't be read from the character's input mapping.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup")
	FText KeyLabel = FText::FromString(TEXT("F"));

	// Scanning an object: normal mode, a target, and the object still lying in the world.
	bool IsScanVisible() const;
	// Text the card shows right now (typing included), one line per card row.
	const FString& GetCardText() const { return mCardText; }
	// Pickup key the card shows.
	FText GetKeyText() const;
	// The card opens to the left of the object: it doesn't fit on the right.
	bool IsCardOnLeft() const { return mIsCardOnLeft; }
	// Centre of the brackets in visor UV (0..1).
	const FVector2D& GetBracketsPosition() const { return mBracketsPosition; }
	// Visor box around the projected object box (visor UV): the card and the distance hang from it.
	const FBox2D& GetBracketsBox() const { return mBracketsBox; }
	// The object box corners projected on the visor (visor UV), in GetPickupBoxCorners order.
	const TArray<FVector2D>& GetBoxMarkPoints() const { return mBoxMarkPoints; }
	// The 3D corner marks are drawn: not when a corner is behind the camera.
	bool AreBoxMarksVisible() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& myGeometry, float deltaTime) override;
	virtual void NativeDestruct() override;
	virtual void ApplyModeColours() override;

private:
	void BuildTree();
	void BuildBoxMarks();
	UBorder* AddLine(UCanvasPanel* canvas, const FName& name, const FVector2D& position, const FVector2D& size);
	// Projects the object on the visor and moves the scan over it.
	void UpdateTarget();
	void PlaceOnVisor();
	// Leader line and card, to the right of the object or mirrored to its left.
	void PlaceLeader();
	void RefreshVisibility();
	// The scanned object was picked up (attached to someone) or destroyed.
	bool IsPickableGone() const;
	void RefreshKeyText();
	void RefreshCardText();
	void OnTypingTimer();
	void StopTyping();

	UPROPERTY()
	UCanvasPanel* mGroupCanvas = nullptr;
	UPROPERTY()
	UWidget* mGroup = nullptr;
	UPROPERTY()
	UVisorBoxMarks* mBoxMarks = nullptr;
	UPROPERTY()
	UCanvasPanelSlot* mDistanceSlot = nullptr;
	UPROPERTY()
	UCanvasPanelSlot* mLeaderSlot = nullptr;
	UPROPERTY()
	UCanvasPanel* mLeaderCanvas = nullptr;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mAccentLines;
	UPROPERTY()
	UBorder* mLeaderDiagonal = nullptr;
	UPROPERTY()
	UBorder* mLeaderHorizontal = nullptr;
	UPROPERTY()
	UBorder* mCard = nullptr;
	UPROPERTY()
	UTextBlock* mKeyText = nullptr;
	UPROPERTY()
	UTextBlock* mCardTitleText = nullptr;
	UPROPERTY()
	UTextBlock* mCardDetailText = nullptr;
	UPROPERTY()
	UTextBlock* mDistanceText = nullptr;

	FPickupPromptData mData;
	FString mCardText;
	FVector2D mBracketsPosition = FVector2D(0.5f, 0.5f);
	FBox2D mBracketsBox = FBox2D(FVector2D(0.5f, 0.5f), FVector2D(0.5f, 0.5f));
	TArray<FVector2D> mBoxMarkPoints;
	bool mHasTarget = false;
	// The data came from an object in the world (FPickupPromptData::Pickable): follow it.
	bool mIsTrackingPickable = false;
	bool mIsTargetOnScreen = false;
	bool mIsScanVisible = false;
	bool mAreBoxMarksVisible = false;
	bool mIsCardOnLeft = false;
	// Seconds since the object was locked.
	float mScanTime = 0.0f;
	FTimerHandle mTypingTimer;
};
