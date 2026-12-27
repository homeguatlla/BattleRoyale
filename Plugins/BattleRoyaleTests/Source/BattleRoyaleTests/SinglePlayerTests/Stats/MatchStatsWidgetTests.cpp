#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/BattleRoyaleHUD.h"
#include "BattleRoyale/core/HUD/IStatsMenuHUD.h"
#include "BattleRoyale/core/HUD/Visor/VisorLayer.h"
#include "BattleRoyale/core/HUD/Widgets/MatchStatsWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Squad/SquadTestUtils.h"

// Level 3: what the stats screen shows, and how it takes over the visor and the mouse.

namespace
{
	UMatchStatsWidget* MatchStatsTestCreateWidget(const ACharacterBase* character)
	{
		auto* playerController = Cast<APlayerController>(character->GetController());
		auto* widget = playerController ? CreateWidget<UMatchStatsWidget>(playerController, UMatchStatsWidget::StaticClass()) : nullptr;
		// Builds the widget tree, as when it is added to the viewport.
		if (widget)
			widget->TakeWidget();
		return widget;
	}

	FMatchStatsData MatchStatsTestMakeStats(bool didWin, int32 numPlayers)
	{
		FMatchStatsData stats;
		stats.DidWin = didWin;
		stats.Placement = didWin ? 1 : 3;
		stats.NumTeams = 12;
		stats.KillerName = didWin ? FString() : FString(TEXT("Vortex"));
		for (auto i = 0; i < numPlayers; ++i)
		{
			auto& player = stats.Players.AddDefaulted_GetRef();
			player.Name = FString::Printf(TEXT("Player%d"), i);
			player.IsLocalPlayer = i == 0;
		}
		return stats;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsWidgetTest_When_TeamLost_Then_EliminatedTitleAndKillerAreShown,
	"BattleRoyale.SinglePlayer.Stats.Widget.When_TeamLost_Then_EliminatedTitleAndKillerAreShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsWidgetTest_When_TeamLost_Then_EliminatedTitleAndKillerAreShown::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MatchStatsTestCreateWidget(character);
	if (!TestNotNull(TEXT("Stats widget"), widget))
		return false;

	IStatsMenuHUD::Execute_OnShowMatchStats(widget, MatchStatsTestMakeStats(false, 3));
	TestEqual(TEXT("Squad title"), widget->GetTitle(), FString(TEXT("EQUIPO ELIMINADO")));
	TestTrue(TEXT("Names the killer"), widget->GetSubtitle().Contains(TEXT("Vortex")));

	IStatsMenuHUD::Execute_OnShowMatchStats(widget, MatchStatsTestMakeStats(false, 1));
	TestEqual(TEXT("Solo title"), widget->GetTitle(), FString(TEXT("ELIMINADO")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsWidgetTest_When_TeamWon_Then_VictoryTitleIsShown,
	"BattleRoyale.SinglePlayer.Stats.Widget.When_TeamWon_Then_VictoryTitleIsShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsWidgetTest_When_TeamWon_Then_VictoryTitleIsShown::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MatchStatsTestCreateWidget(character);
	if (!TestNotNull(TEXT("Stats widget"), widget))
		return false;

	IStatsMenuHUD::Execute_OnShowMatchStats(widget, MatchStatsTestMakeStats(true, 3));
	TestEqual(TEXT("Victory title"), widget->GetTitle(), FString(TEXT("VICTORIA")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsWidgetTest_When_PlayingSolo_Then_TeamTotalIsHidden,
	"BattleRoyale.SinglePlayer.Stats.Widget.When_PlayingSolo_Then_TeamTotalIsHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsWidgetTest_When_PlayingSolo_Then_TeamTotalIsHidden::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MatchStatsTestCreateWidget(character);
	if (!TestNotNull(TEXT("Stats widget"), widget))
		return false;

	IStatsMenuHUD::Execute_OnShowMatchStats(widget, MatchStatsTestMakeStats(false, 3));
	TestTrue(TEXT("A squad has a total"), widget->IsTeamTotalShown());

	IStatsMenuHUD::Execute_OnShowMatchStats(widget, MatchStatsTestMakeStats(false, 1));
	TestFalse(TEXT("A single player has none"), widget->IsTeamTotalShown());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsWidgetTest_When_StatsAreShown_Then_VisorIsHiddenAndCursorIsVisible,
	"BattleRoyale.SinglePlayer.Stats.HUD.When_StatsAreShown_Then_VisorIsHiddenAndCursorIsVisible",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsWidgetTest_When_StatsAreShown_Then_VisorIsHiddenAndCursorIsVisible::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* eventDispatcher = SquadTestGetEventDispatcher(character);
	const auto* playerController = Cast<APlayerController>(character->GetController());
	const auto* hud = playerController ? playerController->GetHUD<ABattleRoyaleHUD>() : nullptr;
	auto* visorLayer = hud ? hud->GetVisorLayer() : nullptr;
	if (!TestNotNull(TEXT("Event dispatcher"), eventDispatcher) || !TestNotNull(TEXT("Visor layer"), visorLayer))
		return false;
	// As during the match.
	visorLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	TestFalse(TEXT("No cursor while playing"), playerController->ShouldShowMouseCursor());

	eventDispatcher->OnShowMatchStats.Broadcast(MatchStatsTestMakeStats(false, 3));

	TestFalse(TEXT("The visor is hidden"), visorLayer->IsVisible());
	TestTrue(TEXT("The cursor is visible"), playerController->ShouldShowMouseCursor());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsWidgetTest_When_StatsAreShown_Then_LegacyStatsAreHidden,
	"BattleRoyale.SinglePlayer.Stats.HUD.When_StatsAreShown_Then_LegacyStatsAreHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsWidgetTest_When_StatsAreShown_Then_LegacyStatsAreHidden::RunTest(const FString& Parameters)
{
	// Needs UMatchStatsWidget in the menu widget classes of the HUD Blueprint.
	SUIT_TEST_GET_CHARACTER(character);
	auto* eventDispatcher = SquadTestGetEventDispatcher(character);
	if (!TestNotNull(TEXT("Event dispatcher"), eventDispatcher))
		return false;

	// In the order of a real death.
	eventDispatcher->OnGameOver.Broadcast();
	eventDispatcher->OnPlayerDead.Broadcast();
	eventDispatcher->OnShowStatsScreen.Broadcast(FPlayerStatsData());
	eventDispatcher->OnShowMatchStats.Broadcast(MatchStatsTestMakeStats(false, 3));

	TArray<UUserWidget*> widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(character->GetWorld(), widgets, UUserWidget::StaticClass(), true);
	auto isNewScreenVisible = false;
	for (const auto* widget : widgets)
	{
		AddInfo(FString::Printf(TEXT("On screen: %s, visible: %d"), *widget->GetName(), widget->IsVisible()));
		if (widget->IsA<UMatchStatsWidget>())
			isNewScreenVisible = widget->IsVisible();
		else if (widget->GetClass()->ImplementsInterface(UStatsMenuHUD::StaticClass()))
			TestFalse(*FString::Printf(TEXT("%s is visible"), *widget->GetClass()->GetName()), widget->IsVisible());
	}
	TestTrue(TEXT("The new screen is visible"), isNewScreenVisible);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsWidgetTest_When_BackToMenuIsPressed_Then_ExitIsRequestedOnce,
	"BattleRoyale.SinglePlayer.Stats.Widget.When_BackToMenuIsPressed_Then_ExitIsRequestedOnce",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsWidgetTest_When_BackToMenuIsPressed_Then_ExitIsRequestedOnce::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MatchStatsTestCreateWidget(character);
	if (!TestNotNull(TEXT("Stats widget"), widget))
		return false;
	auto numRequests = 0;
	widget->OnBackToMenuRequested.AddLambda([&numRequests]() { ++numRequests; });

	IStatsMenuHUD::Execute_OnShowMatchStats(widget, MatchStatsTestMakeStats(false, 3));
	widget->RequestBackToMenu();
	widget->RequestBackToMenu();

	TestEqual(TEXT("A double click leaves once"), numRequests, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsWidgetTest_When_HostIsOutBeforeTheEnd_Then_BackToMenuWaitsForTheMatchEnd,
	"BattleRoyale.SinglePlayer.Stats.Widget.When_HostIsOutBeforeTheEnd_Then_BackToMenuWaitsForTheMatchEnd",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsWidgetTest_When_HostIsOutBeforeTheEnd_Then_BackToMenuWaitsForTheMatchEnd::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MatchStatsTestCreateWidget(character);
	if (!TestNotNull(TEXT("Stats widget"), widget))
		return false;
	auto stats = MatchStatsTestMakeStats(false, 3);
	stats.CanLeave = false;

	IStatsMenuHUD::Execute_OnShowMatchStats(widget, stats);
	TestFalse(TEXT("No button while the others play"), widget->IsBackToMenuShown());

	widget->SetCanLeave(true);
	TestTrue(TEXT("Button once the match has ended"), widget->IsBackToMenuShown());
	return true;
}

#endif
#endif
