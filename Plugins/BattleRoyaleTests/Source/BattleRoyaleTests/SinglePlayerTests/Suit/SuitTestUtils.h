#pragma once

// Helpers shared by the suit tests. Include it inside the WITH_DEV_AUTOMATION_TESTS block.

#include "CoreMinimal.h"
#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Character/Components/CombatComponent.h"
#include "BattleRoyale/core/Character/Components/HurtComponent.h"
#include "BattleRoyale/core/Character/Components/SuitComponent.h"
#include "BattleRoyale/core/GameplayAbilitySystem/IAbilitySystemInterfaceBase.h"
#include "BattleRoyaleTests/TestUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
	const auto SUIT_TEST_MAP = TEXT("/Game/Maps/SampleTest.SampleTest");

	ACharacterBase* SuitTestOpenMapAndGetCharacter()
	{
		// Forced reload: a previous test may have left the player in combat or dead.
		if (!AutomationOpenMap(SUIT_TEST_MAP, true))
		{
			UE_LOG(LogTemp, Error, TEXT("Suit tests: failed to load %s"), SUIT_TEST_MAP);
			return nullptr;
		}
		auto* world = GetAnyGameWorld();
		return world ? Cast<ACharacterBase>(UGameplayStatics::GetPlayerCharacter(world, 0)) : nullptr;
	}

	UCombatComponent* SuitTestGetCombatComponent(const ACharacterBase* character)
	{
		return Cast<UCombatComponent>(character->GetGunComponent().GetObject());
	}

	bool SuitTestHasCombatTag(const ACharacterBase* character)
	{
		const auto* abilitySystem = character->GetAbilitySystemComponentBase();
		return abilitySystem && abilitySystem->HasGameplayTag(FGameplayTag::RequestGameplayTag(TAG_STATE_SUIT_COMBAT));
	}

	void SuitTestApplyEffect(const ACharacterBase* character, TSubclassOf<UGameplayEffect> effectClass)
	{
		if (auto* abilitySystem = character->GetAbilitySystemComponentBase())
		{
			abilitySystem->ApplyGameplayEffectToSelf(effectClass);
		}
	}
}

// Every test needs the player character with its components.
#define SUIT_TEST_GET_CHARACTER(characterVariable) \
	auto* characterVariable = SuitTestOpenMapAndGetCharacter(); \
	if (!TestNotNull(TEXT("Player character on the test map"), characterVariable)) { return false; } \
	auto* combatComponent = SuitTestGetCombatComponent(characterVariable); \
	auto* hurtComponent = characterVariable->GetHurtComponent(); \
	auto* suitComponent = characterVariable->GetSuitComponent(); \
	if (!TestNotNull(TEXT("Combat component"), combatComponent) \
		|| !TestNotNull(TEXT("Hurt component"), hurtComponent) \
		|| !TestNotNull(TEXT("Suit component"), suitComponent)) { return false; } 	(void)combatComponent; (void)hurtComponent; (void)suitComponent;
