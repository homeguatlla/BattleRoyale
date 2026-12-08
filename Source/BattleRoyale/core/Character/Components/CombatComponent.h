// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "IGunComponent.h"
#include "PickupSelectorComponent.h"
#include "BattleRoyale/core/PickableObjects/Ammo/AmmoTypes.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"

class UInventoryComponent;
class IPickupObject;
class UBattleRoyaleGameInstance;
class ACharacterBase;
class IWeapon;

DECLARE_MULTICAST_DELEGATE(FOnTriggerPulled);
DECLARE_MULTICAST_DELEGATE(FOnTriggerReleased);

USTRUCT()
struct BATTLEROYALE_API FShootingData
{
	GENERATED_BODY()
	
	FVector targetLocation;
	UPROPERTY()
	AActor* targetActor;
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BATTLEROYALE_API UCombatComponent : public UActorComponent, public IGunComponent
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatComponent", meta = (AllowPrivateAccess = "true"))
	float MaxShootingDistance = 100000.0f;
	
	/** AnimMontage to play each time we fire */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatComponent", meta = (AllowPrivateAccess = "true"))
	UAnimMontage* ShootingAnimation;

	/** AnimMontage to play each time we fire */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CombatComponent", meta = (AllowPrivateAccess = "true"))
	UAnimMontage* ReloadAnimation;
    	
	UPROPERTY(EditDefaultsOnly, Category = "CombatComponent")
	bool IsDebugEnabled { false };
	
	UPROPERTY(EditAnywhere, Category = "CombatComponent")
	float ZoomedFOV = 30.0f;
	
	UPROPERTY(EditAnywhere, Category = "CombatComponent")
	float ZoomInterpolationFOV = 20.0f;
	
	UPROPERTY(EditAnywhere, Category = "CombatComponent")
	float MagazineAlmostEmptyPercentage = 0.2f;

	static const float CAMERA_RELATIVE_Y_OFFSET_TO_ALIGN_CAMERA_WITH_WEAPON_STANDUP;
	static const float CAMERA_RELATIVE_Y_OFFSET_TO_ALIGN_CAMERA_WITH_WEAPON_CROUCH;
	
public:	
	// Sets default values for this component's properties
	UCombatComponent();
	
	virtual void InitializeComponent() override;

	// Server: the shoot ability started (the trigger is pulled) / ended (released). Raised by the ability.
	virtual void NotifyTriggerPulledServer() override;
	virtual void NotifyTriggerReleasedServer() override;
	FOnTriggerPulled OnTriggerPulled;
	FOnTriggerReleased OnTriggerReleased;
	
	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual TScriptInterface<IWeapon> GetEquippedWeapon() const override;

	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual bool HasWeaponEquipped() const override { return GetEquippedWeapon() != nullptr; }

	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual bool CanShoot() const override;
	virtual void Shoot() override;
	virtual bool IsAutomaticFiring() const override { return mIsAutomaticFireOn; }
	virtual void ReleaseTrigger() override;
	virtual UAnimMontage* GetShootingMontage() const override { return ShootingAnimation; }
	virtual UAnimMontage* GetReloadingMontage() const override { return ReloadAnimation; }

	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual bool IsReloading() const override;
	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual bool IsAiming() const override{ return mIsAiming; }
	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual void StartAiming() override;
	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual void StopAiming() override;
	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual bool CanAim() const override;
	UFUNCTION(BlueprintCallable, Category = "IGunComponent")
	virtual FVector GetShootingTargetLocation() const override;

	virtual bool CanReload(const TScriptInterface<IIInventoryComponent> inventoryComponent) const override;
	virtual void Reload(TScriptInterface<IIInventoryComponent> inventoryComponent) override;
	virtual bool CanSwapWeapons(const TScriptInterface<IIInventoryComponent> inventoryComponent) const override;
	virtual void SwapWeaponsServer(const TScriptInterface<IIInventoryComponent> inventoryComponent) override;
	
	virtual void SetupLeftHandSocketTransform(const ACharacterBase* character) const override;

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
private:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	bool IsInputPressedByActionName(const FName& ActionName, const APlayerController* PlayerController) const;
	
	FShootingData CalculateShootingTargetData() const;
	float CalculateCrosshairSpread() const;
	void CalculateInterpolatedFOVAndCameraLocation(float DeltaTime);
	bool IsMagazineAlmostEmpty() const;
	
	UBattleRoyaleGameInstance* GetGameInstance() const;
	void SetCameraFOV(float fov);
	void SetCameraRelativeLocation(const FVector& location);

	void StartAutomaticFireTimer();
	void OnAutomaticFire() ;
	void ShootOnce() const;

	virtual bool UnEquipWeapon() override;
	bool EquipWeapon(TScriptInterface<IWeapon> weapon);
	void OnEquippedWeapon(TScriptInterface<IWeapon> weapon, int32 totalAmmo);
	void OnPickedOrDroppedUpAmmo(EAmmoType type, int32 totalAmmo);
	void OnDroppedPickableObject();
	void OnDroppedWeapon(bool isEquipped);
	void OnUnEquipWeapon(TScriptInterface<IWeapon> weapon);
	
	//RPCs don't support TScriptInterfaces as a parameter
	UFUNCTION(Server, Reliable)
	void ServerReload(UInventoryComponent* inventoryComponent);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastNotifyTotalAmmo(int GetTotalAmmoOfType);
	
	void DebugDrawAiming() const;
	
	UPROPERTY()
	TScriptInterface<IWeapon> mEquippedWeapon = nullptr;
	
	bool mIsAutomaticFireOn = false;
	FTimerHandle mAutomaticFireTimer;
	
	UPROPERTY()
	ACharacterBase* mCharacter;
	
	/**
	 * Aiming and FOV
	 */
	UPROPERTY(Replicated)
	bool mIsAiming = false;
	
	float mDefaultFOV;
	float mCurrentFOV;
	
	FVector mDefaultCameraRelativeLocation;
	FVector mCurrentCameraRelativeLocation;

	float mAimWalkSpeed;
};
