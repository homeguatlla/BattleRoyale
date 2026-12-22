#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "BattleRoyale/core/Abilities/Skills/SkillBase.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyaleTests/TestUtils.h"
#include "Kismet/GameplayStatics.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

// The skills granted to the player character on the SampleTest map: each one only respects its own cooldown.

namespace
{
	const auto SKILL_COOLDOWN_TEST_MAP = TEXT("/Game/Maps/SampleTest.SampleTest");

	UAbilitySystemComponent* SkillCooldownTestOpenMapAndGetASC()
	{
		// Forced reload: a previous test may have left a skill on cooldown.
		if (!AutomationOpenMap(SKILL_COOLDOWN_TEST_MAP, true))
			return nullptr;

		auto* world = GetAnyGameWorld();
		const auto* character = world ? Cast<ACharacterBase>(UGameplayStatics::GetPlayerCharacter(world, 0)) : nullptr;
		const auto* abilitySystemInterface = character ? character->GetAbilitySystemComponent() : nullptr;
		return abilitySystemInterface ? abilitySystemInterface->GetAbilitySystemComponent() : nullptr;
	}

	// Sends the input event of a skill and returns whether the skill was committed (cost and cooldown applied).
	bool SkillCooldownTestLaunch(UAbilitySystemComponent* abilitySystemComponent, const FName& inputEvent, const FName& skill)
	{
		const auto skillTag = FGameplayTag::RequestGameplayTag(skill);
		auto wasCommitted = false;
		const auto handle = abilitySystemComponent->AbilityCommittedCallbacks.AddLambda([&wasCommitted, skillTag](UGameplayAbility* ability)
		{
			wasCommitted |= ability->AbilityTags.HasTagExact(skillTag);
		});

		FGameplayEventData eventData;
		eventData.EventTag = FGameplayTag::RequestGameplayTag(inputEvent);
		abilitySystemComponent->HandleGameplayEvent(eventData.EventTag, &eventData);

		abilitySystemComponent->AbilityCommittedCallbacks.Remove(handle);
		return wasCommitted;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkillCooldownTest_When_SmokeOnCooldown_Then_ShieldDomeActivates,
	"BattleRoyale.SinglePlayer.Skills.When_SmokeOnCooldown_Then_ShieldDomeActivates",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSkillCooldownTest_When_SmokeOnCooldown_Then_ShieldDomeActivates::RunTest(const FString& Parameters)
{
	auto* abilitySystemComponent = SkillCooldownTestOpenMapAndGetASC();
	if (!TestNotNull(TEXT("Ability system component"), abilitySystemComponent))
		return false;

	if (!TestTrue(TEXT("Smoke launched"), SkillCooldownTestLaunch(abilitySystemComponent, TAG_EVENT_INPUT_SKILL_1, TAG_SKILL_SMOKE)))
		return false;

	TestTrue(TEXT("Shield dome launched during the smoke cooldown"),
		SkillCooldownTestLaunch(abilitySystemComponent, TAG_EVENT_INPUT_SKILL_2, TAG_SKILL_SHIELD_DOME));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkillCooldownTest_When_ShieldDomeOnCooldown_Then_SmokeActivates,
	"BattleRoyale.SinglePlayer.Skills.When_ShieldDomeOnCooldown_Then_SmokeActivates",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSkillCooldownTest_When_ShieldDomeOnCooldown_Then_SmokeActivates::RunTest(const FString& Parameters)
{
	auto* abilitySystemComponent = SkillCooldownTestOpenMapAndGetASC();
	if (!TestNotNull(TEXT("Ability system component"), abilitySystemComponent))
		return false;

	if (!TestTrue(TEXT("Shield dome launched"), SkillCooldownTestLaunch(abilitySystemComponent, TAG_EVENT_INPUT_SKILL_2, TAG_SKILL_SHIELD_DOME)))
		return false;

	TestTrue(TEXT("Smoke launched during the shield dome cooldown"),
		SkillCooldownTestLaunch(abilitySystemComponent, TAG_EVENT_INPUT_SKILL_1, TAG_SKILL_SMOKE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkillCooldownTest_When_SkillOnCooldown_Then_SameSkillDoesNotActivate,
	"BattleRoyale.SinglePlayer.Skills.When_SkillOnCooldown_Then_SameSkillDoesNotActivate",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSkillCooldownTest_When_SkillOnCooldown_Then_SameSkillDoesNotActivate::RunTest(const FString& Parameters)
{
	const TArray<TPair<FName, FName>> skills = {
		{ TAG_EVENT_INPUT_SKILL_1, TAG_SKILL_SMOKE },
		{ TAG_EVENT_INPUT_SKILL_2, TAG_SKILL_SHIELD_DOME }
	};
	for (const auto& [inputEvent, skill] : skills)
	{
		// A fresh map for each skill, so that only its own cooldown can block it.
		auto* abilitySystemComponent = SkillCooldownTestOpenMapAndGetASC();
		if (!TestNotNull(TEXT("Ability system component"), abilitySystemComponent))
			return false;

		TestTrue(*FString::Printf(TEXT("%s launched"), *skill.ToString()),
			SkillCooldownTestLaunch(abilitySystemComponent, inputEvent, skill));
		TestFalse(*FString::Printf(TEXT("%s launched again during its cooldown"), *skill.ToString()),
			SkillCooldownTestLaunch(abilitySystemComponent, inputEvent, skill));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSkillCooldownTest_When_DefaultSkillsLoaded_Then_CooldownTagsAreUnique,
	"BattleRoyale.SinglePlayer.Skills.When_DefaultSkillsLoaded_Then_CooldownTagsAreUnique",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSkillCooldownTest_When_DefaultSkillsLoaded_Then_CooldownTagsAreUnique::RunTest(const FString& Parameters)
{
	const auto* abilitySystemComponent = SkillCooldownTestOpenMapAndGetASC();
	if (!TestNotNull(TEXT("Ability system component"), abilitySystemComponent))
		return false;

	auto numSkills = 0;
	FGameplayTagContainer usedTags;
	for (const auto& spec : abilitySystemComponent->GetActivatableAbilities())
	{
		const auto* skill = Cast<USkillBase>(spec.Ability);
		if (!skill)
			continue;

		++numSkills;
		const auto* cooldownTags = skill->GetCooldownTags();
		if (!TestTrue(*FString::Printf(TEXT("%s has a cooldown tag"), *skill->GetName()), cooldownTags && !cooldownTags->IsEmpty()))
			continue;

		TestFalse(*FString::Printf(TEXT("%s shares its cooldown tag %s with another skill"), *skill->GetName(), *cooldownTags->ToStringSimple()),
			usedTags.HasAny(*cooldownTags));
		usedTags.AppendTags(*cooldownTags);
	}
	TestTrue(TEXT("The character has several skills"), numSkills > 1);
	return true;
}

#endif
#endif
