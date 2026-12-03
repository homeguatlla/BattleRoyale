// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/Abilities/GameplayAbilityBase.h"
#include "BattleRoyale/core/HUD/Widgets/Skills/SkillWidget.h"
#include "SkillBase.generated.h"

class UTexture2D;

UCLASS()
class BATTLEROYALE_API USkillBase : public UGameplayAbilityBase
{
	GENERATED_BODY()

public:
	USkillBase();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	TSubclassOf<USkillWidget> GetWidgetHUD() const { return WidgetHUD; }
	UTexture2D* GetIcon() const { return Icon; }
	const FText& GetKeyLabel() const { return KeyLabel; }
	float GetCooldownDuration() const;
	
private:
	void NotifyOnStartSkillCooldown(const TWeakObjectPtr<AActor> avatarActor) const;
	void NotifyOnStopSkillCooldown(const TWeakObjectPtr<AActor> avatarActor) const;
	

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<USkillWidget> WidgetHUD;

	// Icon of the skill on the visor HUD.
	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	TObjectPtr<UTexture2D> Icon = nullptr;

	// Key shown under the skill on the visor HUD, e.g. "Q". It has to match the input mapping.
	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	FText KeyLabel;
};
