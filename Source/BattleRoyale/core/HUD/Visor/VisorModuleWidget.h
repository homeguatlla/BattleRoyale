#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VisorStyle.h"
#include "BattleRoyale/core/HUD/ISuitModeHUD.h"
#include "VisorCombatVisibility.h"
#include "Widgets/Layout/Anchors.h"
#include "VisorModuleWidget.generated.h"

class USizeBox;
class UTextBlock;

class UVisorLayer;

/**
 * Base of every module drawn on the helmet visor (UVisorLayer). A domain HUD that finds a module
 * among its widget classes adds it to the visor instead of the viewport; the module says where it goes.
 * It follows the local player's suit mode (ISuitModeHUD): the module tints itself with the mode colours
 * and, in combat, fades to its CombatVisibility so the visor keeps the screen clear.
 */
UCLASS(Abstract)
class BATTLEROYALE_API UVisorModuleWidget : public UUserWidget, public ISuitModeHUD
{
	GENERATED_BODY()

public:
	virtual void OnSuitModeChanged_Implementation(ESuitMode suitMode) override;

	ESuitMode GetSuitMode() const { return mSuitMode; }
	const FLinearColor& GetAccent() const { return mAccent; }
	const FLinearColor& GetPanelFill() const { return mPanelFill; }

	// The visor the module is drawn on (set by UVisorLayer::AddModule). Null outside a visor.
	void SetVisorLayer(UVisorLayer* visorLayer);
	UVisorLayer* GetVisorLayer() const;

	UPROPERTY(EditDefaultsOnly, Category = "Visor|Placement")
	FAnchors Anchors;

	UPROPERTY(EditDefaultsOnly, Category = "Visor|Placement")
	FVector2D Alignment = FVector2D::ZeroVector;

	// Offset from the anchor, in screen units. With horizontally stretched anchors X is the margin on both sides.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Placement")
	FVector2D Position = FVector2D::ZeroVector;

	// How much the module shows in combat mode.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Combat")
	EVisorCombatVisibility CombatVisibility = EVisorCombatVisibility::Essential;

	// Seconds the module takes to fade to the opacity of a new suit mode.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Combat", meta = (ClampMin = "0"))
	float FadeTime = 0.25f;

	// Seconds a secondary module stays fully visible when it has news in combat.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Combat", meta = (ClampMin = "0"))
	float FlashDuration = 2.0f;

	// The module has news: a faded secondary module shows fully for FlashDuration.
	void Flash();
	bool IsFlashing() const;

protected:
	// Starts with the local player's current suit mode, so a module created during a combat is red already.
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	// The suit mode changed and mAccent / mPanelFill hold its colours: repaint the widgets that use them.
	// The tree may not be built yet: check the widgets.
	virtual void ApplyModeColours() {}

	// Light disc with the key of an action, for the widget tree of the module.
	USizeBox* MakeKeyDisc(float size, UTextBlock*& outKeyText);

	// Where the visor shows a world location, in visor UV (0..1). False when it is behind the camera.
	bool ProjectToVisor(const APlayerController& playerController, const FVector& location, FVector2D& outVisorUV) const;

	// Colours of the current suit mode. Build the tree with them.
	FLinearColor mAccent = visor::ACCENT;
	FLinearColor mPanelFill = visor::PANEL_FILL;

private:
	void SetSuitMode(ESuitMode suitMode);
	float GetTargetOpacity() const;
	// Fades the module towards its target opacity (world timer: a widget only ticks while painted).
	void StartFading();
	void OnFadeTimer();

	ESuitMode mSuitMode = ESuitMode::Normal;
	// Seconds left of the current flash.
	float mFlashTime = 0.0f;
	FTimerHandle mFadeTimer;
	TWeakObjectPtr<UVisorLayer> mVisorLayer;
};
