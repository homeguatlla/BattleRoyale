#include "CoreMinimal.h"
#include "BattleRoyale/core/Team/SquadMemberData.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Level 1: pure squad rules, no world.

namespace
{
	constexpr int32 SQUAD_RULES_TEST_LOCAL_TEAM = 1;
	constexpr int32 SQUAD_RULES_TEST_ENEMY_TEAM = 2;
	constexpr float SQUAD_RULES_TEST_TOLERANCE = 0.001f;

	FSquadPlayerFacts SquadRulesTestMakePlayer(int32 playerId, int32 teamId, const FString& name, float health = 100.0f, bool isLocalPlayer = false)
	{
		FSquadPlayerFacts player;
		player.PlayerId = playerId;
		player.TeamId = teamId;
		player.Name = name;
		player.Health = health;
		player.MaxHealth = 100.0f;
		player.IsLocalPlayer = isLocalPlayer;
		return player;
	}

	FSquadPlayerFacts SquadRulesTestMakeLocalPlayer()
	{
		return SquadRulesTestMakePlayer(1, SQUAD_RULES_TEST_LOCAL_TEAM, TEXT("Me"), 100.0f, true);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadRulesTest_When_PlayersOfSeveralTeams_Then_OnlyTeammatesListed,
	"BattleRoyale.SinglePlayer.Squad.Rules.When_PlayersOfSeveralTeams_Then_OnlyTeammatesListed",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadRulesTest_When_PlayersOfSeveralTeams_Then_OnlyTeammatesListed::RunTest(const FString& Parameters)
{
	const TArray<FSquadPlayerFacts> players = {
		SquadRulesTestMakeLocalPlayer(),
		SquadRulesTestMakePlayer(2, SQUAD_RULES_TEST_LOCAL_TEAM, TEXT("Mate")),
		SquadRulesTestMakePlayer(3, SQUAD_RULES_TEST_ENEMY_TEAM, TEXT("Enemy")),
	};

	const auto members = UGameplayBlueprintFunctionLibrary::MakeSquadMembers(SQUAD_RULES_TEST_LOCAL_TEAM, players);

	if (TestEqual(TEXT("One teammate"), members.Num(), 1))
		TestEqual(TEXT("The teammate"), members[0].Name, FString(TEXT("Mate")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadRulesTest_When_LocalPlayerInList_Then_NotListedAsTeammate,
	"BattleRoyale.SinglePlayer.Squad.Rules.When_LocalPlayerInList_Then_NotListedAsTeammate",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadRulesTest_When_LocalPlayerInList_Then_NotListedAsTeammate::RunTest(const FString& Parameters)
{
	const TArray<FSquadPlayerFacts> players = {
		SquadRulesTestMakePlayer(2, SQUAD_RULES_TEST_LOCAL_TEAM, TEXT("Mate")),
		SquadRulesTestMakeLocalPlayer(),
	};

	const auto members = UGameplayBlueprintFunctionLibrary::MakeSquadMembers(SQUAD_RULES_TEST_LOCAL_TEAM, players);

	TestEqual(TEXT("Only the teammate"), members.Num(), 1);
	TestFalse(TEXT("The local player is not listed"),
		members.ContainsByPredicate([](const FSquadMemberData& member) { return member.Name == TEXT("Me"); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadRulesTest_When_TeammatesListed_Then_OrderIsStable,
	"BattleRoyale.SinglePlayer.Squad.Rules.When_TeammatesListed_Then_OrderIsStable",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadRulesTest_When_TeammatesListed_Then_OrderIsStable::RunTest(const FString& Parameters)
{
	// The match lists the players in any order: the rows must not move between refreshes.
	const TArray<FSquadPlayerFacts> players = {
		SquadRulesTestMakePlayer(7, SQUAD_RULES_TEST_LOCAL_TEAM, TEXT("Seven")),
		SquadRulesTestMakeLocalPlayer(),
		SquadRulesTestMakePlayer(3, SQUAD_RULES_TEST_LOCAL_TEAM, TEXT("Three")),
		SquadRulesTestMakePlayer(5, SQUAD_RULES_TEST_LOCAL_TEAM, TEXT("Five")),
	};
	auto reordered = players;
	Swap(reordered[0], reordered[3]);

	const auto members = UGameplayBlueprintFunctionLibrary::MakeSquadMembers(SQUAD_RULES_TEST_LOCAL_TEAM, players);
	const auto membersReordered = UGameplayBlueprintFunctionLibrary::MakeSquadMembers(SQUAD_RULES_TEST_LOCAL_TEAM, reordered);

	if (!TestEqual(TEXT("Three teammates"), members.Num(), 3) || !TestEqual(TEXT("Three teammates reordered"), membersReordered.Num(), 3))
		return true;
	TestEqual(TEXT("First by player id"), members[0].PlayerId, 3);
	TestEqual(TEXT("Second by player id"), members[1].PlayerId, 5);
	TestEqual(TEXT("Third by player id"), members[2].PlayerId, 7);
	for (int32 i = 0; i < members.Num(); ++i)
		TestEqual(*FString::Printf(TEXT("Same row %d whatever the input order"), i), membersReordered[i].PlayerId, members[i].PlayerId);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadRulesTest_When_TeammateHealthIsZero_Then_MarkedDead,
	"BattleRoyale.SinglePlayer.Squad.Rules.When_TeammateHealthIsZero_Then_MarkedDead",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadRulesTest_When_TeammateHealthIsZero_Then_MarkedDead::RunTest(const FString& Parameters)
{
	const TArray<FSquadPlayerFacts> players = {
		SquadRulesTestMakeLocalPlayer(),
		SquadRulesTestMakePlayer(2, SQUAD_RULES_TEST_LOCAL_TEAM, TEXT("Alive"), 35.0f),
		SquadRulesTestMakePlayer(3, SQUAD_RULES_TEST_LOCAL_TEAM, TEXT("Dead"), 0.0f),
	};

	const auto members = UGameplayBlueprintFunctionLibrary::MakeSquadMembers(SQUAD_RULES_TEST_LOCAL_TEAM, players);

	if (!TestEqual(TEXT("Two teammates"), members.Num(), 2))
		return true;
	TestFalse(TEXT("Alive teammate"), members[0].IsDead);
	TestEqual(TEXT("Alive teammate health"), members[0].Health, 35.0f, SQUAD_RULES_TEST_TOLERANCE);
	TestTrue(TEXT("Dead teammate"), members[1].IsDead);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadRulesTest_When_HealthOverMax_Then_FractionClamped,
	"BattleRoyale.SinglePlayer.Squad.Rules.When_HealthOverMax_Then_FractionClamped",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadRulesTest_When_HealthOverMax_Then_FractionClamped::RunTest(const FString& Parameters)
{
	FSquadMemberData member;
	member.MaxHealth = 100.0f;

	member.Health = 40.0f;
	TestEqual(TEXT("Health over max"), member.GetHealthFraction(), 0.4f, SQUAD_RULES_TEST_TOLERANCE);
	member.Health = 130.0f;
	TestEqual(TEXT("Over max clamped to 1"), member.GetHealthFraction(), 1.0f, SQUAD_RULES_TEST_TOLERANCE);
	member.Health = -5.0f;
	TestEqual(TEXT("Below zero clamped to 0"), member.GetHealthFraction(), 0.0f, SQUAD_RULES_TEST_TOLERANCE);
	member.MaxHealth = 0.0f;
	member.Health = 50.0f;
	TestEqual(TEXT("Unknown max gives 0"), member.GetHealthFraction(), 0.0f, SQUAD_RULES_TEST_TOLERANCE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadRulesTest_When_PlayingSolo_Then_NoTeammates,
	"BattleRoyale.SinglePlayer.Squad.Rules.When_PlayingSolo_Then_NoTeammates",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadRulesTest_When_PlayingSolo_Then_NoTeammates::RunTest(const FString& Parameters)
{
	// Solo: every other player is on a team of their own.
	const TArray<FSquadPlayerFacts> players = {
		SquadRulesTestMakeLocalPlayer(),
		SquadRulesTestMakePlayer(2, SQUAD_RULES_TEST_ENEMY_TEAM, TEXT("Enemy A")),
		SquadRulesTestMakePlayer(3, SQUAD_RULES_TEST_ENEMY_TEAM + 1, TEXT("Enemy B")),
	};

	const auto members = UGameplayBlueprintFunctionLibrary::MakeSquadMembers(SQUAD_RULES_TEST_LOCAL_TEAM, players);

	TestEqual(TEXT("No teammates"), members.Num(), 0);
	TestEqual(TEXT("No teammates with only the local player"),
		UGameplayBlueprintFunctionLibrary::MakeSquadMembers(SQUAD_RULES_TEST_LOCAL_TEAM, { SquadRulesTestMakeLocalPlayer() }).Num(), 0);
	return true;
}

#endif
#endif
