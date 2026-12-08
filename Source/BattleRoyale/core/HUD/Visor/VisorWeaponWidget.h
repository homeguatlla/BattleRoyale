#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/IWeaponHUD.h"
#include "VisorWeaponWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UTextBlock;

/**
 * Weapon module of the helmet visor, fed by ACharacterHUD through IWeaponHUD: equipped weapon name,
 * magazine ammo over its capacity, carried ammo and a bar with one cell per bullet.
 * Hidden while no weapon is equipped; asks to reload when the magazine runs low.
 */
UCLASS()
class BATTLEROYALE_API UVisorWeaponWidget : public UVisorModuleWidget, public IWeaponHUD
{
	GENERATED_BODY()

public:
	// Share of the magazine under which the module asks to reload (UCombatComponent uses the same default).
	UPROPERTY(EditAnywhere, Category = "Visor")
	float LowAmmoPercentage = 0.2f;

	UVisorWeaponWidget(const FObjectInitializer& objectInitializer);

	virtual void OnEquippedWeapon_Implementation(const TScriptInterface<ICrosshair>& crosshair, FName weaponName) override;
	virtual void OnUnEquippedWeapon_Implementation() override;
	virtual void OnRefreshAmmo_Implementation(int32 ammo, int32 magazineCapacity) override;
	virtual void OnRefreshTotalAmmo_Implementation(int32 totalAmmo) override;

protected:
	virtual void ApplyModeColours() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void BuildTree();
	void ShowWeapon(FName weaponName);
	void RefreshAmmo(int32 ammo, int32 magazineCapacity);
	void RebuildMagazineCells();

	UPROPERTY()
	UTextBlock* mWeaponNameText = nullptr;
	UPROPERTY()
	UTextBlock* mAmmoText = nullptr;
	UPROPERTY()
	UTextBlock* mCapacityText = nullptr;
	UPROPERTY()
	UBorder* mReloadTag = nullptr;
	UPROPERTY()
	UTextBlock* mTotalAmmoText = nullptr;
	UPROPERTY()
	UHorizontalBox* mMagazineBox = nullptr;
	UPROPERTY()
	TArray<UBorder*> mMagazineCells;

	int32 mAmmo = 0;
	int32 mMagazineCapacity = 0;
	UPROPERTY()
	UBorder* mGlowBorder = nullptr;
	UPROPERTY()
	UBorder* mPanelBorder = nullptr;
	UPROPERTY()
	UBorder* mTopLine = nullptr;
};
