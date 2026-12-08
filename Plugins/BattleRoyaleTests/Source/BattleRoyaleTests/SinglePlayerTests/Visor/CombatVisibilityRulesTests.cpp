#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/Visor/VisorStyle.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Level 1: how much each visor module shows in each suit mode.

namespace
{
	constexpr float COMBAT_VISIBILITY_TEST_TOLERANCE = 1.0e-3f;

	float CombatVisibilityTestOpacity(ESuitMode suitMode, EVisorCombatVisibility combatVisibility, bool isFlashing = false)
	{
		return UGameplayBlueprintFunctionLibrary::GetVisorModuleOpacity(suitMode, combatVisibility, isFlashing);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatVisibilityRulesTest_When_NormalMode_Then_EveryModuleFullyVisible,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.Rules.When_NormalMode_Then_EveryModuleFullyVisible",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatVisibilityRulesTest_When_NormalMode_Then_EveryModuleFullyVisible::RunTest(const FString& Parameters)
{
	for (const auto combatVisibility : { EVisorCombatVisibility::Essential, EVisorCombatVisibility::Secondary, EVisorCombatVisibility::Hidden })
	{
		const auto what = FString::Printf(TEXT("Visibility %d"), static_cast<int32>(combatVisibility));
		TestEqual(*what, CombatVisibilityTestOpacity(ESuitMode::Normal, combatVisibility), 1.0f, COMBAT_VISIBILITY_TEST_TOLERANCE);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatVisibilityRulesTest_When_CombatAndEssential_Then_FullyVisible,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.Rules.When_CombatAndEssential_Then_FullyVisible",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatVisibilityRulesTest_When_CombatAndEssential_Then_FullyVisible::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Essential"), CombatVisibilityTestOpacity(ESuitMode::Combat, EVisorCombatVisibility::Essential), 1.0f, COMBAT_VISIBILITY_TEST_TOLERANCE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatVisibilityRulesTest_When_CombatAndSecondary_Then_Faded,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.Rules.When_CombatAndSecondary_Then_Faded",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatVisibilityRulesTest_When_CombatAndSecondary_Then_Faded::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Secondary"), CombatVisibilityTestOpacity(ESuitMode::Combat, EVisorCombatVisibility::Secondary),
		visor::COMBAT_SECONDARY_OPACITY, COMBAT_VISIBILITY_TEST_TOLERANCE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatVisibilityRulesTest_When_CombatAndSecondaryFlashing_Then_FullyVisible,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.Rules.When_CombatAndSecondaryFlashing_Then_FullyVisible",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatVisibilityRulesTest_When_CombatAndSecondaryFlashing_Then_FullyVisible::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Secondary flashing"), CombatVisibilityTestOpacity(ESuitMode::Combat, EVisorCombatVisibility::Secondary, true),
		1.0f, COMBAT_VISIBILITY_TEST_TOLERANCE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatVisibilityRulesTest_When_CombatAndHidden_Then_InvisibleEvenFlashing,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.Rules.When_CombatAndHidden_Then_InvisibleEvenFlashing",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatVisibilityRulesTest_When_CombatAndHidden_Then_InvisibleEvenFlashing::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Hidden"), CombatVisibilityTestOpacity(ESuitMode::Combat, EVisorCombatVisibility::Hidden), 0.0f, COMBAT_VISIBILITY_TEST_TOLERANCE);
	TestEqual(TEXT("Hidden flashing"), CombatVisibilityTestOpacity(ESuitMode::Combat, EVisorCombatVisibility::Hidden, true), 0.0f, COMBAT_VISIBILITY_TEST_TOLERANCE);
	return true;
}

#endif
#endif
