#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "BattleRoyale/core/GameplayEffects/SuitCombatGameplayEffect.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Level 1: pure rules of the suit modes, no world needed.

namespace
{
	FGameplayTagContainer SuitTestMakeTags(std::initializer_list<FName> tagNames)
	{
		FGameplayTagContainer tags;
		for (const FName& tagName : tagNames)
		{
			tags.AddTag(FGameplayTag::RequestGameplayTag(tagName));
		}
		return tags;
	}
}

// ResolveSuitMode

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_NoTags_Then_Normal,
	"BattleRoyale.SinglePlayer.Suit.Rules.ResolveSuitMode.When_NoTags_Then_Normal",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_NoTags_Then_Normal::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("No tags is normal mode"),
		UGameplayBlueprintFunctionLibrary::ResolveSuitMode(FGameplayTagContainer()), ESuitMode::Normal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_OnlyUnrelatedTags_Then_Normal,
	"BattleRoyale.SinglePlayer.Suit.Rules.ResolveSuitMode.When_OnlyUnrelatedTags_Then_Normal",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_OnlyUnrelatedTags_Then_Normal::RunTest(const FString& Parameters)
{
	const auto tags = SuitTestMakeTags({ TAG_STATE_AIMING, TAG_STATE_SPRINTING });
	TestEqual(TEXT("Tags that are not suit modes keep normal mode"),
		UGameplayBlueprintFunctionLibrary::ResolveSuitMode(tags), ESuitMode::Normal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_CombatTag_Then_Combat,
	"BattleRoyale.SinglePlayer.Suit.Rules.ResolveSuitMode.When_CombatTag_Then_Combat",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_CombatTag_Then_Combat::RunTest(const FString& Parameters)
{
	const auto tags = SuitTestMakeTags({ TAG_STATE_SUIT_COMBAT });
	TestEqual(TEXT("Combat tag is combat mode"),
		UGameplayBlueprintFunctionLibrary::ResolveSuitMode(tags), ESuitMode::Combat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_CombatAndUnrelatedTags_Then_Combat,
	"BattleRoyale.SinglePlayer.Suit.Rules.ResolveSuitMode.When_CombatAndUnrelatedTags_Then_Combat",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_CombatAndUnrelatedTags_Then_Combat::RunTest(const FString& Parameters)
{
	const auto tags = SuitTestMakeTags({ TAG_STATE_AIMING, TAG_STATE_SUIT_COMBAT, TAG_STATE_SPRINTING });
	TestEqual(TEXT("Other tags don't hide the combat mode"),
		UGameplayBlueprintFunctionLibrary::ResolveSuitMode(tags), ESuitMode::Combat);
	return true;
}

// USuitCombatGameplayEffect configuration

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_CombatEffectCreated_Then_HasSetByCallerDuration,
	"BattleRoyale.SinglePlayer.Suit.Rules.CombatEffect.When_Created_Then_HasSetByCallerDuration",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_CombatEffectCreated_Then_HasSetByCallerDuration::RunTest(const FString& Parameters)
{
	const auto* effect = GetDefault<USuitCombatGameplayEffect>();
	TestEqual(TEXT("Has a duration"), effect->DurationPolicy, EGameplayEffectDurationType::HasDuration);
	TestEqual(TEXT("Duration given by SetByCaller"),
		effect->DurationMagnitude.GetMagnitudeCalculationType(), EGameplayEffectMagnitudeCalculation::SetByCaller);
	TestEqual(TEXT("SetByCaller tag is Data.Suit.CombatDuration"),
		effect->DurationMagnitude.GetSetByCallerFloat().DataTag, FGameplayTag::RequestGameplayTag(TAG_DATA_SUIT_COMBAT_DURATION));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_CombatEffectCreated_Then_GrantsCombatTag,
	"BattleRoyale.SinglePlayer.Suit.Rules.CombatEffect.When_Created_Then_GrantsCombatTag",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_CombatEffectCreated_Then_GrantsCombatTag::RunTest(const FString& Parameters)
{
	const auto* effect = GetDefault<USuitCombatGameplayEffect>();
	TestTrue(TEXT("Grants State.Suit.Combat"),
		effect->GetGrantedTags().HasTagExact(FGameplayTag::RequestGameplayTag(TAG_STATE_SUIT_COMBAT)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_CombatEffectCreated_Then_StacksToOneRefreshingDuration,
	"BattleRoyale.SinglePlayer.Suit.Rules.CombatEffect.When_Created_Then_StacksToOneRefreshingDuration",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_CombatEffectCreated_Then_StacksToOneRefreshingDuration::RunTest(const FString& Parameters)
{
	const auto* effect = GetDefault<USuitCombatGameplayEffect>();
	TestEqual(TEXT("Stacks per target"), effect->StackingType, EGameplayEffectStackingType::AggregateByTarget);
	TestEqual(TEXT("A single stack"), effect->StackLimitCount, 1);
	TestEqual(TEXT("Applying it again refreshes the duration"),
		effect->StackDurationRefreshPolicy, EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication);
	return true;
}

// IsHealthChangeDamage

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_HealthDecreasesByEffect_Then_IsDamage,
	"BattleRoyale.SinglePlayer.Suit.Rules.IsHealthChangeDamage.When_HealthDecreasesByEffect_Then_IsDamage",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_HealthDecreasesByEffect_Then_IsDamage::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("100 -> 90 by an effect is damage"),
		UGameplayBlueprintFunctionLibrary::IsHealthChangeDamage(100.0f, 90.0f, true));
	TestTrue(TEXT("Down to 0 is damage too"),
		UGameplayBlueprintFunctionLibrary::IsHealthChangeDamage(10.0f, 0.0f, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_HealthIncreasesOrStays_Then_IsNotDamage,
	"BattleRoyale.SinglePlayer.Suit.Rules.IsHealthChangeDamage.When_HealthIncreasesOrStays_Then_IsNotDamage",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_HealthIncreasesOrStays_Then_IsNotDamage::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Healing is not damage"),
		UGameplayBlueprintFunctionLibrary::IsHealthChangeDamage(50.0f, 60.0f, true));
	TestFalse(TEXT("Spawn initialisation (0 -> 100) is not damage"),
		UGameplayBlueprintFunctionLibrary::IsHealthChangeDamage(0.0f, 100.0f, true));
	TestFalse(TEXT("No change is not damage"),
		UGameplayBlueprintFunctionLibrary::IsHealthChangeDamage(100.0f, 100.0f, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitRulesTest_When_NotFromEffect_Then_IsNotDamage,
	"BattleRoyale.SinglePlayer.Suit.Rules.IsHealthChangeDamage.When_NotFromEffect_Then_IsNotDamage",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitRulesTest_When_NotFromEffect_Then_IsNotDamage::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("A decrease without a gameplay effect (e.g. replication) is not damage"),
		UGameplayBlueprintFunctionLibrary::IsHealthChangeDamage(100.0f, 90.0f, false));
	return true;
}

#endif
#endif
