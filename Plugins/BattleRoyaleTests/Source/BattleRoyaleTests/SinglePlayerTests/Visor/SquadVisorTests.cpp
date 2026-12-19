#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/ISquadHUD.h"
#include "BattleRoyale/core/HUD/ISuitModeHUD.h"
#include "BattleRoyale/core/HUD/Visor/VisorSquadWidget.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Squad/SquadTestUtils.h"

// Level 3: the squad module of the visor shows the teammates broadcast by the squad component.

namespace
{
	UVisorSquadWidget* SquadVisorTestCreateModule(const ACharacterBase* character)
	{
		auto* playerController = Cast<APlayerController>(character->GetController());
		auto* module = playerController ? CreateWidget<UVisorSquadWidget>(playerController, UVisorSquadWidget::StaticClass()) : nullptr;
		// Builds the widget tree, as when the visor draws it.
		if (module)
			module->TakeWidget();
		return module;
	}

	FSquadMemberData SquadVisorTestMakeMember(int32 playerId, const FString& name, float health)
	{
		FSquadMemberData member;
		member.PlayerId = playerId;
		member.Name = name;
		member.Health = health;
		member.MaxHealth = 100.0f;
		member.IsDead = health <= 0.0f;
		return member;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_SquadRefreshed_Then_OneRowPerTeammate,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_SquadRefreshed_Then_OneRowPerTeammate",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_SquadRefreshed_Then_OneRowPerTeammate::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = SquadVisorTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	ISquadHUD::Execute_OnRefreshSquad(module, { SquadVisorTestMakeMember(1, TEXT("Alpha"), 60.4f), SquadVisorTestMakeMember(2, TEXT("Bravo"), 100.0f) });

	if (!TestEqual(TEXT("Two rows"), module->GetNumShownMembers(), 2))
		return true;
	TestEqual(TEXT("First name"), module->GetMemberNameText(0).ToString(), FString(TEXT("Alpha")));
	TestEqual(TEXT("First health, whole number"), module->GetMemberValueText(0).ToString(), FString(TEXT("60")));
	TestEqual(TEXT("Second name"), module->GetMemberNameText(1).ToString(), FString(TEXT("Bravo")));
	TestEqual(TEXT("Second health"), module->GetMemberValueText(1).ToString(), FString(TEXT("100")));
	TestTrue(TEXT("Shown"), module->GetVisibility() != ESlateVisibility::Collapsed && module->GetVisibility() != ESlateVisibility::Hidden);

	// More teammates than rows: only the first rows are shown.
	TArray<FSquadMemberData> manyMembers;
	for (int32 i = 0; i < UVisorSquadWidget::NUM_ROWS + 1; ++i)
		manyMembers.Add(SquadVisorTestMakeMember(i, FString::Printf(TEXT("Mate%d"), i), 100.0f));
	ISquadHUD::Execute_OnRefreshSquad(module, manyMembers);
	TestEqual(TEXT("At most NUM_ROWS rows"), module->GetNumShownMembers(), UVisorSquadWidget::NUM_ROWS);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateDead_Then_RowShowsDeadLabel,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateDead_Then_RowShowsDeadLabel",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateDead_Then_RowShowsDeadLabel::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = SquadVisorTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	ISquadHUD::Execute_OnRefreshSquad(module, { SquadVisorTestMakeMember(1, TEXT("Alpha"), 0.0f) });

	if (!TestEqual(TEXT("The dead teammate keeps its row"), module->GetNumShownMembers(), 1))
		return true;
	TestTrue(TEXT("Row marked dead"), module->IsMemberDead(0));
	TestEqual(TEXT("Dead label instead of health"), module->GetMemberValueText(0).ToString(), FString(TEXT("MUERTO")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_NoTeammates_Then_ModuleCollapsed,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_NoTeammates_Then_ModuleCollapsed",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_NoTeammates_Then_ModuleCollapsed::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = SquadVisorTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	TestEqual(TEXT("Collapsed before any squad"), module->GetVisibility(), ESlateVisibility::Collapsed);

	ISquadHUD::Execute_OnRefreshSquad(module, { SquadVisorTestMakeMember(1, TEXT("Alpha"), 100.0f) });
	ISquadHUD::Execute_OnRefreshSquad(module, {});

	TestEqual(TEXT("Collapsed when the squad empties"), module->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("No rows"), module->GetNumShownMembers(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_DispatcherBroadcastsSquad_Then_VisorSquadModuleUpdated,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_DispatcherBroadcastsSquad_Then_VisorSquadModuleUpdated",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_DispatcherBroadcastsSquad_Then_VisorSquadModuleUpdated::RunTest(const FString& Parameters)
{
	// Needs UVisorSquadWidget in CharacterHUDWidgetClasses of the HUD Blueprint.
	SUIT_TEST_GET_CHARACTER(character);
	auto* eventDispatcher = SquadTestGetEventDispatcher(character);
	if (!TestNotNull(TEXT("Event dispatcher"), eventDispatcher))
		return false;

	eventDispatcher->OnRefreshSquad.Broadcast({ SquadVisorTestMakeMember(1, TEXT("Alpha"), 75.0f) });

	TArray<UUserWidget*> widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(character->GetWorld(), widgets, UVisorSquadWidget::StaticClass(), false);
	if (!TestTrue(TEXT("The HUD has a visor squad module"), widgets.Num() > 0))
		return true;
	for (const auto* widget : widgets)
	{
		const auto* module = Cast<UVisorSquadWidget>(widget);
		if (TestNotNull(TEXT("Squad module"), module) && TestEqual(*FString::Printf(TEXT("%s rows"), *module->GetName()), module->GetNumShownMembers(), 1))
			TestEqual(*FString::Printf(TEXT("%s name"), *module->GetName()), module->GetMemberNameText(0).ToString(), FString(TEXT("Alpha")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_InCombat_Then_SquadModuleIsSecondary,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_InCombat_Then_SquadModuleIsSecondary",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_InCombat_Then_SquadModuleIsSecondary::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Squad combat visibility"), GetDefault<UVisorSquadWidget>()->CombatVisibility, EVisorCombatVisibility::Secondary);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateHurtInCombat_Then_ModuleFlashes,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateHurtInCombat_Then_ModuleFlashes",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateHurtInCombat_Then_ModuleFlashes::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = SquadVisorTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;
	ISquadHUD::Execute_OnRefreshSquad(module, { SquadVisorTestMakeMember(1, TEXT("Alpha"), 100.0f) });
	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);

	// Same squad again: no news, no flash.
	ISquadHUD::Execute_OnRefreshSquad(module, { SquadVisorTestMakeMember(1, TEXT("Alpha"), 100.0f) });
	TestFalse(TEXT("No flash without news"), module->IsFlashing());

	ISquadHUD::Execute_OnRefreshSquad(module, { SquadVisorTestMakeMember(1, TEXT("Alpha"), 40.0f) });
	TestTrue(TEXT("Flashes when a teammate is hurt"), module->IsFlashing());
	return true;
}

// Squad rows: health bar, damage trail, hit flash and critical box.

namespace
{
	constexpr float SQUAD_ROW_TEST_TOLERANCE = 0.001f;

	void SquadRowTestRefresh(UVisorSquadWidget* module, float health)
	{
		ISquadHUD::Execute_OnRefreshSquad(module, { SquadVisorTestMakeMember(1, TEXT("Alpha"), health) });
	}
}

#define SQUAD_ROW_TEST_MODULE(module) \
	SUIT_TEST_GET_CHARACTER(character); \
	auto* module = SquadVisorTestCreateModule(character); \
	if (!TestNotNull(TEXT("Module created"), module)) \
		return false;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateHurt_Then_RowHealthBarMatchesFraction,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateHurt_Then_RowHealthBarMatchesFraction",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateHurt_Then_RowHealthBarMatchesFraction::RunTest(const FString& Parameters)
{
	SQUAD_ROW_TEST_MODULE(module);
	SquadRowTestRefresh(module, 100.0f);
	TestEqual(TEXT("Full health bar"), module->GetMemberHealthFraction(0), 1.0f, SQUAD_ROW_TEST_TOLERANCE);

	SquadRowTestRefresh(module, 40.0f);
	TestEqual(TEXT("Bar follows the health"), module->GetMemberHealthFraction(0), 0.4f, SQUAD_ROW_TEST_TOLERANCE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateHurt_Then_RowShowsDamageTrail,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateHurt_Then_RowShowsDamageTrail",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateHurt_Then_RowShowsDamageTrail::RunTest(const FString& Parameters)
{
	SQUAD_ROW_TEST_MODULE(module);
	SquadRowTestRefresh(module, 100.0f);
	SquadRowTestRefresh(module, 40.0f);

	TestEqual(TEXT("The trail starts at the health before the hit"), module->GetMemberTrailFraction(0), 1.0f, SQUAD_ROW_TEST_TOLERANCE);
	TestEqual(TEXT("The bar is already at the new health"), module->GetMemberHealthFraction(0), 0.4f, SQUAD_ROW_TEST_TOLERANCE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_DamageTrailTimeElapses_Then_TrailReachesHealth,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_DamageTrailTimeElapses_Then_TrailReachesHealth",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_DamageTrailTimeElapses_Then_TrailReachesHealth::RunTest(const FString& Parameters)
{
	SQUAD_ROW_TEST_MODULE(module);
	SquadRowTestRefresh(module, 100.0f);
	SquadRowTestRefresh(module, 40.0f);

	module->AdvanceVisuals(UVisorSquadWidget::DAMAGE_TRAIL_DURATION * 0.5f);
	const auto halfwayTrail = module->GetMemberTrailFraction(0);
	TestTrue(TEXT("Halfway, the trail is draining"), halfwayTrail < 1.0f - SQUAD_ROW_TEST_TOLERANCE && halfwayTrail > 0.4f + SQUAD_ROW_TEST_TOLERANCE);

	module->AdvanceVisuals(UVisorSquadWidget::DAMAGE_TRAIL_DURATION);
	TestEqual(TEXT("Drained to the health"), module->GetMemberTrailFraction(0), 0.4f, SQUAD_ROW_TEST_TOLERANCE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateHurt_Then_RowValueFlashes,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateHurt_Then_RowValueFlashes",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateHurt_Then_RowValueFlashes::RunTest(const FString& Parameters)
{
	SQUAD_ROW_TEST_MODULE(module);
	SquadRowTestRefresh(module, 100.0f);
	SquadRowTestRefresh(module, 40.0f);
	TestTrue(TEXT("Flashing after the hit"), module->IsMemberHit(0));

	module->AdvanceVisuals(UVisorSquadWidget::HIT_FLASH_DURATION + 0.05f);
	TestFalse(TEXT("The flash fades on its own"), module->IsMemberHit(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateHealed_Then_NoDamageTrail,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateHealed_Then_NoDamageTrail",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateHealed_Then_NoDamageTrail::RunTest(const FString& Parameters)
{
	SQUAD_ROW_TEST_MODULE(module);
	SquadRowTestRefresh(module, 40.0f);
	SquadRowTestRefresh(module, 80.0f);

	TestEqual(TEXT("Bar at the healed value"), module->GetMemberHealthFraction(0), 0.8f, SQUAD_ROW_TEST_TOLERANCE);
	TestEqual(TEXT("No trail"), module->GetMemberTrailFraction(0), 0.8f, SQUAD_ROW_TEST_TOLERANCE);
	TestFalse(TEXT("No flash"), module->IsMemberHit(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateFirstShown_Then_NoDamageTrail,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateFirstShown_Then_NoDamageTrail",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateFirstShown_Then_NoDamageTrail::RunTest(const FString& Parameters)
{
	SQUAD_ROW_TEST_MODULE(module);
	SquadRowTestRefresh(module, 40.0f);
	TestEqual(TEXT("First teammate: no trail"), module->GetMemberTrailFraction(0), 0.4f, SQUAD_ROW_TEST_TOLERANCE);
	TestFalse(TEXT("First teammate: no flash"), module->IsMemberHit(0));

	// A second teammate joins later, already hurt.
	ISquadHUD::Execute_OnRefreshSquad(module, { SquadVisorTestMakeMember(1, TEXT("Alpha"), 40.0f), SquadVisorTestMakeMember(2, TEXT("Bravo"), 50.0f) });
	if (!TestEqual(TEXT("Two rows"), module->GetNumShownMembers(), 2))
		return true;
	TestEqual(TEXT("Joining teammate: no trail"), module->GetMemberTrailFraction(1), 0.5f, SQUAD_ROW_TEST_TOLERANCE);
	TestFalse(TEXT("Joining teammate: no flash"), module->IsMemberHit(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateAtCriticalThreshold_Then_RowIsCritical,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateAtCriticalThreshold_Then_RowIsCritical",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateAtCriticalThreshold_Then_RowIsCritical::RunTest(const FString& Parameters)
{
	SQUAD_ROW_TEST_MODULE(module);
	SquadRowTestRefresh(module, 26.0f);
	TestFalse(TEXT("Above the threshold: not critical"), module->IsMemberCritical(0));

	SquadRowTestRefresh(module, 25.0f);
	TestTrue(TEXT("At the threshold: critical"), module->IsMemberCritical(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadVisorTest_When_TeammateDead_Then_RowIsNotCritical,
	"BattleRoyale.SinglePlayer.Visor.Squad.When_TeammateDead_Then_RowIsNotCritical",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadVisorTest_When_TeammateDead_Then_RowIsNotCritical::RunTest(const FString& Parameters)
{
	SQUAD_ROW_TEST_MODULE(module);
	SquadRowTestRefresh(module, 10.0f);
	SquadRowTestRefresh(module, 0.0f);

	TestTrue(TEXT("Row marked dead"), module->IsMemberDead(0));
	TestFalse(TEXT("Dead shows MUERTO, not the critical box"), module->IsMemberCritical(0));
	return true;
}

#undef SQUAD_ROW_TEST_MODULE

#endif
#endif
