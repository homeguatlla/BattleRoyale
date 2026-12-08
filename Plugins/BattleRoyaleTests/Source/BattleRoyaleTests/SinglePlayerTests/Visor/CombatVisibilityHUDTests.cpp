#include "CoreMinimal.h"
#include "VisorTestMocks.h"
#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "BattleRoyale/core/Abilities/Skills/SkillData.h"
#include "BattleRoyale/core/HUD/ISkillsHUD.h"
#include "BattleRoyale/core/HUD/ISuitModeHUD.h"
#include "BattleRoyale/core/HUD/Visor/VisorHealthWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorKillBannerWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorKillFeedWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorMatchStateWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorPickupPromptWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorPingWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorSkillsWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorStyle.h"
#include "BattleRoyale/core/HUD/Visor/VisorSuitModeWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorWeaponWidget.h"
#include "Blueprint/UserWidget.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Suit/SuitTestUtils.h"

// Level 3: in combat the visor modules fade to their combat visibility and the suit mode marks show.

namespace
{
	constexpr float COMBAT_HUD_TEST_TOLERANCE = 0.02f;
	// Longer than the default fade, so the fade is over.
	constexpr float COMBAT_HUD_TEST_FADE_WAIT = 0.6f;

	template<class TWidget>
	TWidget* CombatHUDTestCreateModule(const ACharacterBase* character)
	{
		auto* playerController = Cast<APlayerController>(character->GetController());
		auto* module = playerController ? CreateWidget<TWidget>(playerController, TWidget::StaticClass()) : nullptr;
		// Builds the widget tree, as when the visor draws it.
		if (module)
			module->TakeWidget();
		return module;
	}

	// Waits and then checks the module opacity.
	void CombatHUDTestCheckOpacityLater(FAutomationTestBase* test, UVisorModuleWidget* module, float waitTime, float expectedOpacity, const FString& what)
	{
		auto weakModule = MakeWeakObjectPtr(module);
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(waitTime));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([test, weakModule, expectedOpacity, what]()
		{
			if (test->TestTrue(TEXT("Module still valid"), weakModule.IsValid()))
				test->TestEqual(*what, weakModule->GetRenderOpacity(), expectedOpacity, COMBAT_HUD_TEST_TOLERANCE);
			return true;
		}));
	}
}

// Fade

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_ModuleEntersCombat_Then_FadesToItsCombatOpacity,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_ModuleEntersCombat_Then_FadesToItsCombatOpacity",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_ModuleEntersCombat_Then_FadesToItsCombatOpacity::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = CombatHUDTestCreateModule<UVisorSecondaryModuleMock>(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);

	TestTrue(TEXT("Fades, not instant"), module->GetRenderOpacity() > 0.9f);
	CombatHUDTestCheckOpacityLater(this, module, COMBAT_HUD_TEST_FADE_WAIT, visor::COMBAT_SECONDARY_OPACITY, TEXT("Faded to secondary"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_ModuleBackToNormal_Then_FadesToFull,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_ModuleBackToNormal_Then_FadesToFull",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_ModuleBackToNormal_Then_FadesToFull::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = CombatHUDTestCreateModule<UVisorSecondaryModuleMock>(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);
	CombatHUDTestCheckOpacityLater(this, module, COMBAT_HUD_TEST_FADE_WAIT, visor::COMBAT_SECONDARY_OPACITY, TEXT("Faded in combat"));

	auto weakModule = MakeWeakObjectPtr(module);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([weakModule]()
	{
		if (weakModule.IsValid())
			ISuitModeHUD::Execute_OnSuitModeChanged(weakModule.Get(), ESuitMode::Normal);
		return true;
	}));
	CombatHUDTestCheckOpacityLater(this, module, COMBAT_HUD_TEST_FADE_WAIT, 1.0f, TEXT("Full in normal"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_SecondaryFlashes_Then_FullThenFadesBack,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_SecondaryFlashes_Then_FullThenFadesBack",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_SecondaryFlashes_Then_FullThenFadesBack::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = CombatHUDTestCreateModule<UVisorSecondaryModuleMock>(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);
	CombatHUDTestCheckOpacityLater(this, module, COMBAT_HUD_TEST_FADE_WAIT, visor::COMBAT_SECONDARY_OPACITY, TEXT("Faded in combat"));

	auto weakModule = MakeWeakObjectPtr(module);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakModule]()
	{
		if (!weakModule.IsValid())
			return true;
		weakModule->Flash();
		TestTrue(TEXT("Flashing"), weakModule->IsFlashing());
		return true;
	}));
	// The mock flashes for 0.5 s: full in the middle of the flash, faded again after it.
	CombatHUDTestCheckOpacityLater(this, module, 0.3f, 1.0f, TEXT("Full while flashing"));
	CombatHUDTestCheckOpacityLater(this, module, module->FlashDuration + COMBAT_HUD_TEST_FADE_WAIT, visor::COMBAT_SECONDARY_OPACITY, TEXT("Faded after the flash"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_ModuleCreatedInCombat_Then_StartsAtCombatOpacity,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_ModuleCreatedInCombat_Then_StartsAtCombatOpacity",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_ModuleCreatedInCombat_Then_StartsAtCombatOpacity::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	combatComponent->NotifyTriggerPulledServer();
	const auto* module = CombatHUDTestCreateModule<UVisorSecondaryModuleMock>(character);

	if (!TestNotNull(TEXT("Module created"), module))
		return false;
	TestEqual(TEXT("No fade: already secondary"), module->GetRenderOpacity(), visor::COMBAT_SECONDARY_OPACITY, COMBAT_HUD_TEST_TOLERANCE);
	return true;
}

// Shipped modules

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_ShippedModules_Then_CombatVisibilityAsDesigned,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_ShippedModules_Then_CombatVisibilityAsDesigned",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_ShippedModules_Then_CombatVisibilityAsDesigned::RunTest(const FString& Parameters)
{
	const TArray<TPair<const UVisorModuleWidget*, EVisorCombatVisibility>> expected = {
		{ GetDefault<UVisorHealthWidget>(), EVisorCombatVisibility::Essential },
		{ GetDefault<UVisorWeaponWidget>(), EVisorCombatVisibility::Essential },
		{ GetDefault<UVisorPickupPromptWidget>(), EVisorCombatVisibility::Essential },
		{ GetDefault<UVisorSkillsWidget>(), EVisorCombatVisibility::Essential },
		{ GetDefault<UVisorSuitModeWidget>(), EVisorCombatVisibility::Essential },
		{ GetDefault<UVisorMatchStateWidget>(), EVisorCombatVisibility::Secondary },
		{ GetDefault<UVisorKillFeedWidget>(), EVisorCombatVisibility::Secondary },
		{ GetDefault<UVisorPingWidget>(), EVisorCombatVisibility::Hidden },
		{ GetDefault<UVisorKillBannerWidget>(), EVisorCombatVisibility::Hidden }
	};
	for (const auto& [module, combatVisibility] : expected)
		TestEqual(*module->GetClass()->GetName(), module->CombatVisibility, combatVisibility);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_KillFeedEntryInCombat_Then_KillFeedFlashes,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_KillFeedEntryInCombat_Then_KillFeedFlashes",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_KillFeedEntryInCombat_Then_KillFeedFlashes::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* killFeed = CombatHUDTestCreateModule<UVisorKillFeedWidget>(character);
	if (!TestNotNull(TEXT("Kill feed created"), killFeed))
		return false;

	ISuitModeHUD::Execute_OnSuitModeChanged(killFeed, ESuitMode::Combat);
	// IAnnouncementHUD is not exported from the game module: call the implementation directly.
	killFeed->OnAnnounceNewDeath_Implementation(TEXT("Killer"), TEXT("Victim"));

	TestTrue(TEXT("Flashing"), killFeed->IsFlashing());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_Combat_Then_SkillsToggleHintHidden,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_Combat_Then_SkillsToggleHintHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_Combat_Then_SkillsToggleHintHidden::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* skills = CombatHUDTestCreateModule<UVisorSkillsWidget>(character);
	if (!TestNotNull(TEXT("Skills created"), skills))
		return false;
	const FSkillData skill(nullptr, FGameplayTag::RequestGameplayTag(TAG_SKILL_SMOKE), 10.0f, nullptr, FText::FromString(TEXT("Q")));
	ISkillsHUD::Execute_OnInitializeSkills(skills, { skill });

	// Precondition: in normal mode toggling the panel shows the hint.
	ISkillsHUD::Execute_OnToggleSkillsPanel(skills);
	if (!TestTrue(TEXT("Hint shown in normal mode"), skills->IsToggleHintVisible()))
		return false;

	ISuitModeHUD::Execute_OnSuitModeChanged(skills, ESuitMode::Combat);
	TestFalse(TEXT("Hint hidden when combat starts"), skills->IsToggleHintVisible());
	ISkillsHUD::Execute_OnToggleSkillsPanel(skills);
	TestFalse(TEXT("Hint hidden when toggling in combat"), skills->IsToggleHintVisible());
	return true;
}

// Suit mode marks

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_Normal_Then_SuitModeTagHidden,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_Normal_Then_SuitModeTagHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_Normal_Then_SuitModeTagHidden::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	const auto* suitModeWidget = CombatHUDTestCreateModule<UVisorSuitModeWidget>(character);
	if (!TestNotNull(TEXT("Suit mode widget created"), suitModeWidget))
		return false;

	TestFalse(TEXT("No tag"), suitModeWidget->IsModeTagVisible());
	TestEqual(TEXT("No corners"), suitModeWidget->GetNumVisibleCorners(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHUDTest_When_Combat_Then_SuitModeTagShowsCombateAndCorners,
	"BattleRoyale.SinglePlayer.Visor.CombatVisibility.HUD.When_Combat_Then_SuitModeTagShowsCombateAndCorners",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCombatHUDTest_When_Combat_Then_SuitModeTagShowsCombateAndCorners::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* suitModeWidget = CombatHUDTestCreateModule<UVisorSuitModeWidget>(character);
	if (!TestNotNull(TEXT("Suit mode widget created"), suitModeWidget))
		return false;

	ISuitModeHUD::Execute_OnSuitModeChanged(suitModeWidget, ESuitMode::Combat);

	TestTrue(TEXT("Tag shown"), suitModeWidget->IsModeTagVisible());
	TestEqual(TEXT("Tag text"), suitModeWidget->GetModeTagText().ToString(), FString(TEXT("COMBATE")));
	TestEqual(TEXT("Four corners"), suitModeWidget->GetNumVisibleCorners(), 4);
	return true;
}

#endif
#endif
