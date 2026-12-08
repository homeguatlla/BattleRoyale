#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/IPickupHUD.h"
#include "VisorPickupPromptWidget.generated.h"

class UBorder;
class UTextBlock;

/**
 * Pickup prompt of the helmet visor ("[F] Recoger <object>"), fed by ACharacterHUD through IPickupHUD.
 * A rounded pill down and right of the crosshair, shown while the pickup indicator selects an object.
 * Fades in and out.
 */
UCLASS()
class BATTLEROYALE_API UVisorPickupPromptWidget : public UVisorModuleWidget, public IPickupHUD
{
	GENERATED_BODY()

public:
	UVisorPickupPromptWidget(const FObjectInitializer& objectInitializer);

	virtual void OnShowPickupPrompt_Implementation(const FPickupPromptData& data) override;
	virtual void OnHidePickupPrompt_Implementation() override;

	// Key shown when the pickup key can't be read from the character's input mapping.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup")
	FText KeyLabel = FText::FromString(TEXT("F"));

	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup")
	FText ActionLabel = FText::FromString(TEXT("Recoger"));

protected:
	virtual void ApplyModeColours() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

private:
	void BuildTree();
	void FadeTo(float targetOpacity);
	void TickFade();

	UPROPERTY()
	UTextBlock* mKeyText = nullptr;
	UPROPERTY()
	UTextBlock* mActionText = nullptr;
	UPROPERTY()
	UTextBlock* mObjectText = nullptr;

	float mOpacity = 0.0f;
	float mTargetOpacity = 0.0f;
	FTimerHandle mFadeTimer;
	UPROPERTY()
	UBorder* mGlow = nullptr;
	UPROPERTY()
	UBorder* mPill = nullptr;
};
