// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <functional>

#include "CoreMinimal.h"
#include "BattleRoyale/core/Attributes/AttributeSetHealth.h"
#include "Components/ActorComponent.h"
#include "HurtComponent.generated.h"

// Server: health went down because of a gameplay effect. amount > 0.
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnDamaged, float /*amount*/, AActor* /*instigator*/);


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BATTLEROYALE_API UHurtComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHurtComponent();
	
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;
	void InitializeServer();
	// Server: from now on health losses are reported with OnDamaged. Called once the character attributes
	// are initialised, so setting the starting health doesn't count as damage.
	void StartReportingDamageServer();
	bool RegisterToHealthAttributeDelegate(std::function<void(const FOnAttributeChangeData& data)> callback) const;
	void SetInvulnerableServer(bool isInvulnerable);
	virtual bool IsAlive() const { return GetCurrentHealth() > 0.0f; }
	float GetCurrentHealth() const;
	bool IsReady() const;
	void Dissolve() const;
	bool IsHealthFull() const;
	
	FOnDamaged OnDamaged;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Hurt")
	TSubclassOf<UGameplayEffect> InitializeHurtEffect;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Hurt")
	TSubclassOf<UGameplayEffect> DissolveEffect;
	
private:
	// Implement IAbilitySystemInterface
	virtual class IIAbilitySystemInterfaceBase* GetAbilitySystemComponent() const;
	void CacheAbilitySystemComponent();
	// Server: turns the raw Health attribute changes into OnDamaged.
	void OnHealthAttributeChanged(const FOnAttributeChangeData& data) const;
	FDelegateHandle mHealthChangedHandle;
	
	UFUNCTION(Server, Reliable)
	void ServerSetInvulnerable(bool isInvulnerable);
	
	FActiveGameplayEffectHandle mInvulnerableEffectHandle;

	UPROPERTY(EditAnywhere, Category = "Hurt")
	TSubclassOf<UGameplayEffect> InvulnerableEffect;

	UPROPERTY()
	TScriptInterface<IIAbilitySystemInterfaceBase> mAbilitySystemComponent = nullptr;
};
