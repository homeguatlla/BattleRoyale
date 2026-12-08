#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/IHealthHUD.h"
#include "VisorHealthWidget.generated.h"

class UBorder;
class UTextBlock;
class UProgressBar;

/**
 * Health module of the helmet visor, fed by ACharacterHUD through IHealthHUD.
 * The widget tree is built in code so it can be tested without any Widget Blueprint.
 *
 * The panel gets louder as health drops: blue (healthy) -> amber (hurt) -> red (critical, pulsing,
 * CRÍTICA tag), and flashes every time damage is taken.
 */
UCLASS()
class BATTLEROYALE_API UVisorHealthWidget : public UVisorModuleWidget, public IHealthHUD
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Visor")
	float MaxHealth = 100.0f;

	UVisorHealthWidget(const FObjectInitializer& objectInitializer);

	virtual void OnRefreshHealth_Implementation(float health) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void ApplyModeColours() override { ApplyStyle(); }

private:
	void BuildTree();
	void ApplyStyle();
	void TickVisuals();
	void RefreshName();
	void RefreshHealth(float health, bool isDamageFlashAllowed);

	UPROPERTY()
	UBorder* mGlowBorder = nullptr;
	UPROPERTY()
	UBorder* mPanelBorder = nullptr;
	UPROPERTY()
	UBorder* mBadgeBorder = nullptr;
	UPROPERTY()
	UBorder* mCriticalTag = nullptr;
	UPROPERTY()
	UTextBlock* mNameText = nullptr;
	UPROPERTY()
	UTextBlock* mValueText = nullptr;
	UPROPERTY()
	UProgressBar* mHealthBar = nullptr;

	float mHealth = 100.0f;
	FString mShownName;

	FTimerHandle mVisualsTimer;
	float mVisualsTime = 0.0f;
	float mDamageFlash = 0.0f;
};
