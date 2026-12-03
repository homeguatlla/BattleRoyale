// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BattleRoyale/core/Abilities/Skills/SkillData.h"
#include "ISkillsHUD.generated.h"


UINTERFACE()
class USkillsHUD : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALE_API ISkillsHUD
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Skills HUD")
	void OnInitializeSkills(const TArray<FSkillData>& skills);

	// The skill was activated: its cooldown (FSkillData::Cooldown) starts.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Skills HUD")
	void OnStartSkillCooldown(const FGameplayTag& skillTag);

	// The skill's ability ended (not its cooldown).
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Skills HUD")
	void OnStopSkillCooldown(const FGameplayTag& skillTag);

	// Show/hide the full skills panel.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Skills HUD")
	void OnToggleSkillsPanel();
};
