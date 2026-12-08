#include "CoreMinimal.h"
#include "SuitTestMocks.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/HUD/BattleRoyaleHUD.h"
#include "BattleRoyale/core/HUD/ISuitModeHUD.h"
#include "BattleRoyale/core/HUD/Visor/VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorStyle.h"
#include "BattleRoyale/core/Utils/EventDispatcher.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "SuitTestUtils.h"

// Level 3: the visor modules follow the local player's suit mode.

namespace
{
	TArray<UVisorModuleWidget*> SuitHUDTestGetVisorModules(UWorld* world)
	{
		TArray<UUserWidget*> widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(world, widgets, UVisorModuleWidget::StaticClass(), false);
		TArray<UVisorModuleWidget*> modules;
		for (auto* widget : widgets)
		{
			if (auto* module = Cast<UVisorModuleWidget>(widget))
				modules.Add(module);
		}
		return modules;
	}

	// Every visor module of the HUD is in the mode, with its colours. Fails if the HUD has no visor modules.
	void SuitHUDTestCheckModules(FAutomationTestBase& test, UWorld* world, ESuitMode expectedMode)
	{
		const auto modules = SuitHUDTestGetVisorModules(world);
		test.TestTrue(TEXT("The HUD has visor modules"), modules.Num() > 0);

		const auto isCombat = expectedMode == ESuitMode::Combat;
		const auto& expectedAccent = isCombat ? visor::ACCENT_COMBAT : visor::ACCENT;
		for (const auto* module : modules)
		{
			test.TestEqual(*FString::Printf(TEXT("%s mode"), *module->GetName()), module->GetSuitMode(), expectedMode);
			test.TestEqual(*FString::Printf(TEXT("%s accent"), *module->GetName()), module->GetAccent(), expectedAccent);
		}
	}

	ABattleRoyaleHUD* SuitHUDTestGetHUD(const ACharacterBase* character)
	{
		const auto* playerController = Cast<APlayerController>(character->GetController());
		return playerController ? Cast<ABattleRoyaleHUD>(playerController->GetHUD()) : nullptr;
	}
}

// Visor module alone

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitHUDTest_When_ModuleReceivesCombat_Then_UsesCombatColours,
	"BattleRoyale.SinglePlayer.Suit.HUD.When_ModuleReceivesCombat_Then_UsesCombatColours",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitHUDTest_When_ModuleReceivesCombat_Then_UsesCombatColours::RunTest(const FString& Parameters)
{
	auto* module = NewObject<USuitModeModuleMock>();

	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);

	TestEqual(TEXT("Mode"), module->GetSuitMode(), ESuitMode::Combat);
	TestEqual(TEXT("Accent"), module->GetAccent(), visor::ACCENT_COMBAT);
	TestEqual(TEXT("Panel fill"), module->GetPanelFill(), visor::PANEL_FILL_COMBAT);
	TestEqual(TEXT("Repainted once"), module->NumRepaints, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitHUDTest_When_ModuleReceivesSameModeTwice_Then_RepaintsOnce,
	"BattleRoyale.SinglePlayer.Suit.HUD.When_ModuleReceivesSameModeTwice_Then_RepaintsOnce",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitHUDTest_When_ModuleReceivesSameModeTwice_Then_RepaintsOnce::RunTest(const FString& Parameters)
{
	auto* module = NewObject<USuitModeModuleMock>();

	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);
	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);

	TestEqual(TEXT("Repainted once"), module->NumRepaints, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitHUDTest_When_ModuleBackToNormal_Then_RestoresNormalColours,
	"BattleRoyale.SinglePlayer.Suit.HUD.When_ModuleBackToNormal_Then_RestoresNormalColours",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitHUDTest_When_ModuleBackToNormal_Then_RestoresNormalColours::RunTest(const FString& Parameters)
{
	auto* module = NewObject<USuitModeModuleMock>();

	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);
	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Normal);

	TestEqual(TEXT("Mode"), module->GetSuitMode(), ESuitMode::Normal);
	TestEqual(TEXT("Accent"), module->GetAccent(), visor::ACCENT);
	TestEqual(TEXT("Panel fill"), module->GetPanelFill(), visor::PANEL_FILL);
	TestEqual(TEXT("Repainted on both changes"), module->NumRepaints, 2);
	return true;
}

// HUD forwarding

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitHUDTest_When_DispatcherBroadcastsCombat_Then_EveryVisorModuleIsCombat,
	"BattleRoyale.SinglePlayer.Suit.HUD.When_DispatcherBroadcastsCombat_Then_EveryVisorModuleIsCombat",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitHUDTest_When_DispatcherBroadcastsCombat_Then_EveryVisorModuleIsCombat::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* gameInstance = Cast<UBattleRoyaleGameInstance>(character->GetGameInstance());
	if (!TestNotNull(TEXT("Game instance"), gameInstance))
		return false;

	gameInstance->GetEventDispatcher()->OnSuitModeChanged.Broadcast(ESuitMode::Combat);

	SuitHUDTestCheckModules(*this, character->GetWorld(), ESuitMode::Combat);
	return true;
}

// Suit to visor

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitHUDTest_When_SuitEntersCombat_Then_VisorModulesAreCombat,
	"BattleRoyale.SinglePlayer.Suit.HUD.When_SuitEntersCombat_Then_VisorModulesAreCombat",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitHUDTest_When_SuitEntersCombat_Then_VisorModulesAreCombat::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	combatComponent->NotifyTriggerPulledServer();

	SuitHUDTestCheckModules(*this, character->GetWorld(), ESuitMode::Combat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitHUDTest_When_CombatHoldExpires_Then_VisorModulesAreNormal,
	"BattleRoyale.SinglePlayer.Suit.HUD.When_CombatHoldExpires_Then_VisorModulesAreNormal",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitHUDTest_When_CombatHoldExpires_Then_VisorModulesAreNormal::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	suitComponent->CombatHoldTime = 0.2f;
	combatComponent->NotifyTriggerPulledServer();
	SuitHUDTestCheckModules(*this, character->GetWorld(), ESuitMode::Combat);

	auto weakCharacter = MakeWeakObjectPtr(character);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakCharacter]()
	{
		if (TestTrue(TEXT("Character still valid"), weakCharacter.IsValid()))
			SuitHUDTestCheckModules(*this, weakCharacter->GetWorld(), ESuitMode::Normal);
		return true;
	}));
	return true;
}

// Console command

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitHUDTest_When_VisorModeConsoleCommand_Then_ModulesChangeButSuitDoesNot,
	"BattleRoyale.SinglePlayer.Suit.HUD.When_VisorModeConsoleCommand_Then_ModulesChangeButSuitDoesNot",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitHUDTest_When_VisorModeConsoleCommand_Then_ModulesChangeButSuitDoesNot::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* hud = SuitHUDTestGetHUD(character);
	if (!TestNotNull(TEXT("Battle royale HUD"), hud))
		return false;

	hud->VisorMode(1);

	SuitHUDTestCheckModules(*this, character->GetWorld(), ESuitMode::Combat);
	TestEqual(TEXT("The suit stays normal"), suitComponent->GetSuitMode(), ESuitMode::Normal);
	TestFalse(TEXT("No combat tag"), SuitTestHasCombatTag(character));
	return true;
}

// Modules created late

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitHUDTest_When_ModuleCreatedDuringCombat_Then_StartsInCombat,
	"BattleRoyale.SinglePlayer.Suit.HUD.When_ModuleCreatedDuringCombat_Then_StartsInCombat",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitHUDTest_When_ModuleCreatedDuringCombat_Then_StartsInCombat::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* playerController = Cast<APlayerController>(character->GetController());
	if (!TestNotNull(TEXT("Player controller"), playerController))
		return false;

	combatComponent->NotifyTriggerPulledServer();
	auto* module = CreateWidget<USuitModeModuleMock>(playerController, USuitModeModuleMock::StaticClass());

	if (!TestNotNull(TEXT("Module created"), module))
		return false;
	TestEqual(TEXT("Mode"), module->GetSuitMode(), ESuitMode::Combat);
	TestEqual(TEXT("Accent"), module->GetAccent(), visor::ACCENT_COMBAT);
	return true;
}

#endif
#endif
