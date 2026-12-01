#pragma once

#include "IWeaponHUD.generated.h"

UINTERFACE(Blueprintable)
class BATTLEROYALE_API UWeaponHUD : public UInterface
{
	GENERATED_BODY()
};

class ICrosshair;

class IWeaponHUD
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Weapon HUD")
	void OnEquippedWeapon(const TScriptInterface<ICrosshair>& crosshair, FName weaponName);
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Weapon HUD")
	void OnUnEquippedWeapon();
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Weapon HUD")
	void OnRefreshAmmo(int32 ammo, int32 magazineCapacity);
	// Ammo of the equipped weapon's type carried outside the magazine.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Weapon HUD")
	void OnRefreshTotalAmmo(int32 totalAmmo);
};