#include "CoreMinimal.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "BattleRoyale/core/Utils/Stats/MatchStatsData.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Level 1: pure rules of the match stats, no world.

namespace
{
	constexpr int32 STATS_RULES_TEST_LOCAL_TEAM = 1;
	constexpr int32 STATS_RULES_TEST_ENEMY_TEAM = 2;
	constexpr int32 STATS_RULES_TEST_LOCAL_PLAYER_ID = 5;

	FMatchPlayerFacts StatsRulesTestMakePlayer(int32 playerId, int32 teamId, const FString& name, int32 numKills, float damageDealt)
	{
		FMatchPlayerFacts player;
		player.PlayerId = playerId;
		player.TeamId = teamId;
		player.Name = name;
		player.NumKills = numKills;
		player.DamageDealt = damageDealt;
		return player;
	}

	TArray<FMatchPlayerFacts> StatsRulesTestMakePlayers()
	{
		return {
			StatsRulesTestMakePlayer(3, STATS_RULES_TEST_ENEMY_TEAM, TEXT("Enemy"), 9, 900.0f),
			StatsRulesTestMakePlayer(7, STATS_RULES_TEST_LOCAL_TEAM, TEXT("Seven"), 1, 240.0f),
			StatsRulesTestMakePlayer(STATS_RULES_TEST_LOCAL_PLAYER_ID, STATS_RULES_TEST_LOCAL_TEAM, TEXT("Me"), 4, 612.0f),
			StatsRulesTestMakePlayer(2, STATS_RULES_TEST_LOCAL_TEAM, TEXT("Two"), 2, 388.0f),
		};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsRulesTest_When_TeamIsEliminated_Then_PlacementIsTeamsAlivePlusOne,
	"BattleRoyale.SinglePlayer.Stats.Rules.When_TeamIsEliminated_Then_PlacementIsTeamsAlivePlusOne",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsRulesTest_When_TeamIsEliminated_Then_PlacementIsTeamsAlivePlusOne::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Two teams left"), UGameplayBlueprintFunctionLibrary::GetTeamPlacement(false, 2), 3);
	TestEqual(TEXT("Only the winner left"), UGameplayBlueprintFunctionLibrary::GetTeamPlacement(false, 1), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsRulesTest_When_TeamWins_Then_PlacementIsFirst,
	"BattleRoyale.SinglePlayer.Stats.Rules.When_TeamWins_Then_PlacementIsFirst",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsRulesTest_When_TeamWins_Then_PlacementIsFirst::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("The winner is first"), UGameplayBlueprintFunctionLibrary::GetTeamPlacement(true, 0), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsRulesTest_When_PlayerDied_Then_TimeAliveStopsAtDeath,
	"BattleRoyale.SinglePlayer.Stats.Rules.When_PlayerDied_Then_TimeAliveStopsAtDeath",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsRulesTest_When_PlayerDied_Then_TimeAliveStopsAtDeath::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("From the match start to the death"), UGameplayBlueprintFunctionLibrary::GetTimeAlive(30.0f, 100.0f, 500.0f), 70.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsRulesTest_When_PlayerIsAlive_Then_TimeAliveRunsUntilNow,
	"BattleRoyale.SinglePlayer.Stats.Rules.When_PlayerIsAlive_Then_TimeAliveRunsUntilNow",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsRulesTest_When_PlayerIsAlive_Then_TimeAliveRunsUntilNow::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("From the match start to now"), UGameplayBlueprintFunctionLibrary::GetTimeAlive(30.0f, TOptional<float>(), 500.0f), 470.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsRulesTest_When_StatsAreBuilt_Then_OnlyTheSquadIsListedWithLocalPlayerFirst,
	"BattleRoyale.SinglePlayer.Stats.Rules.When_StatsAreBuilt_Then_OnlyTheSquadIsListedWithLocalPlayerFirst",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsRulesTest_When_StatsAreBuilt_Then_OnlyTheSquadIsListedWithLocalPlayerFirst::RunTest(const FString& Parameters)
{
	const auto stats = UGameplayBlueprintFunctionLibrary::MakeMatchStats(STATS_RULES_TEST_LOCAL_PLAYER_ID, StatsRulesTestMakePlayers());

	if (!TestEqual(TEXT("The three players of the squad"), stats.Players.Num(), 3))
		return false;
	TestEqual(TEXT("The local player first"), stats.Players[0].Name, FString(TEXT("Me")));
	TestTrue(TEXT("Marked as the local player"), stats.Players[0].IsLocalPlayer);
	TestEqual(TEXT("Kills"), stats.Players[0].NumKills, 4);
	TestEqual(TEXT("Damage"), stats.Players[0].DamageDealt, 612.0f);
	TestEqual(TEXT("Then by player id"), stats.Players[1].Name, FString(TEXT("Two")));
	TestEqual(TEXT("Last player id"), stats.Players[2].Name, FString(TEXT("Seven")));
	TestFalse(TEXT("A teammate is not the local player"), stats.Players[1].IsLocalPlayer);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsRulesTest_When_StatsAreBuilt_Then_TotalsAddUpTheSquad,
	"BattleRoyale.SinglePlayer.Stats.Rules.When_StatsAreBuilt_Then_TotalsAddUpTheSquad",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsRulesTest_When_StatsAreBuilt_Then_TotalsAddUpTheSquad::RunTest(const FString& Parameters)
{
	const auto stats = UGameplayBlueprintFunctionLibrary::MakeMatchStats(STATS_RULES_TEST_LOCAL_PLAYER_ID, StatsRulesTestMakePlayers());

	TestEqual(TEXT("Kills without the enemy's"), stats.GetTotalKills(), 7);
	TestEqual(TEXT("Damage without the enemy's"), stats.GetTotalDamage(), 1240.0f);
	return true;
}

#endif
#endif
