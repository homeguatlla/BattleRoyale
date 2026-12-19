#include "CoreMinimal.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "SquadTestUtils.h"

// Level 2: the squad component on the player controller follows the local player's teammates and
// broadcasts EventDispatcher OnRefreshSquad. Other players are PlayerStates spawned on the test map.

namespace
{
	constexpr float SQUAD_COMPONENT_TEST_TOLERANCE = 0.01f;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadComponentTest_When_TeammateJoins_Then_SquadRefreshed,
	"BattleRoyale.SinglePlayer.Squad.SquadComponent.When_TeammateJoins_Then_SquadRefreshed",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadComponentTest_When_TeammateJoins_Then_SquadRefreshed::RunTest(const FString& Parameters)
{
	SQUAD_TEST_SETUP(character);

	SquadTestSpawnPlayer(world, localTeamId, TEXT("Mate"), 80.0f, 0);

	TestTrue(TEXT("Squad broadcast"), listener->NumRefreshes > 0);
	const auto* mate = SquadTestFindMember(listener->LastMembers, TEXT("Mate"));
	if (TestNotNull(TEXT("Teammate in the broadcast squad"), mate))
		TestEqual(TEXT("Teammate health"), mate->Health, 80.0f, SQUAD_COMPONENT_TEST_TOLERANCE);
	TestNotNull(TEXT("Teammate in the component squad"), SquadTestFindMember(squadComponent->GetSquadMembers(), TEXT("Mate")));
	SQUAD_TEST_END();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadComponentTest_When_EnemyJoins_Then_SquadUnchanged,
	"BattleRoyale.SinglePlayer.Squad.SquadComponent.When_EnemyJoins_Then_SquadUnchanged",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadComponentTest_When_EnemyJoins_Then_SquadUnchanged::RunTest(const FString& Parameters)
{
	SQUAD_TEST_SETUP(character);
	SquadTestSpawnPlayer(world, localTeamId, TEXT("Mate"), 100.0f, 0);

	SquadTestSpawnPlayer(world, localTeamId + 1, TEXT("Enemy"), 100.0f, 1);

	TestEqual(TEXT("Only the teammate"), squadComponent->GetSquadMembers().Num(), 1);
	TestNull(TEXT("Enemy not in the squad"), SquadTestFindMember(squadComponent->GetSquadMembers(), TEXT("Enemy")));
	TestNull(TEXT("Enemy not broadcast"), SquadTestFindMember(listener->LastMembers, TEXT("Enemy")));
	SQUAD_TEST_END();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadComponentTest_When_TeammateTakesDamage_Then_SquadHealthUpdated,
	"BattleRoyale.SinglePlayer.Squad.SquadComponent.When_TeammateTakesDamage_Then_SquadHealthUpdated",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadComponentTest_When_TeammateTakesDamage_Then_SquadHealthUpdated::RunTest(const FString& Parameters)
{
	SQUAD_TEST_SETUP(character);
	auto* mate = SquadTestSpawnPlayer(world, localTeamId, TEXT("Mate"), 100.0f, 0);
	if (!TestNotNull(TEXT("Teammate spawned"), mate))
		return false;
	const auto numRefreshesBefore = listener->NumRefreshes;

	SquadTestSetHealth(mate, 45.0f);

	TestTrue(TEXT("Squad broadcast again"), listener->NumRefreshes > numRefreshesBefore);
	const auto* member = SquadTestFindMember(listener->LastMembers, TEXT("Mate"));
	if (TestNotNull(TEXT("Teammate in the squad"), member))
	{
		TestEqual(TEXT("New health"), member->Health, 45.0f, SQUAD_COMPONENT_TEST_TOLERANCE);
		TestFalse(TEXT("Still alive"), member->IsDead);
	}
	SQUAD_TEST_END();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadComponentTest_When_TeammateDies_Then_SquadShowsDead,
	"BattleRoyale.SinglePlayer.Squad.SquadComponent.When_TeammateDies_Then_SquadShowsDead",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadComponentTest_When_TeammateDies_Then_SquadShowsDead::RunTest(const FString& Parameters)
{
	SQUAD_TEST_SETUP(character);
	auto* mate = SquadTestSpawnPlayer(world, localTeamId, TEXT("Mate"), 30.0f, 0);
	if (!TestNotNull(TEXT("Teammate spawned"), mate))
		return false;

	SquadTestSetHealth(mate, 0.0f);

	const auto* member = SquadTestFindMember(listener->LastMembers, TEXT("Mate"));
	if (TestNotNull(TEXT("A dead teammate stays in the squad"), member))
		TestTrue(TEXT("Dead"), member->IsDead);
	SQUAD_TEST_END();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadComponentTest_When_TeammateLeaves_Then_RemovedFromSquad,
	"BattleRoyale.SinglePlayer.Squad.SquadComponent.When_TeammateLeaves_Then_RemovedFromSquad",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadComponentTest_When_TeammateLeaves_Then_RemovedFromSquad::RunTest(const FString& Parameters)
{
	SQUAD_TEST_SETUP(character);
	auto* mate = SquadTestSpawnPlayer(world, localTeamId, TEXT("Mate"), 100.0f, 0);
	SquadTestSpawnPlayer(world, localTeamId, TEXT("Stays"), 100.0f, 1);
	if (!TestNotNull(TEXT("Teammate spawned"), mate))
		return false;

	mate->Destroy();

	TestNull(TEXT("Gone from the broadcast squad"), SquadTestFindMember(listener->LastMembers, TEXT("Mate")));
	TestNotNull(TEXT("The other teammate stays"), SquadTestFindMember(listener->LastMembers, TEXT("Stays")));
	TestEqual(TEXT("One teammate left"), squadComponent->GetSquadMembers().Num(), 1);
	SQUAD_TEST_END();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadComponentTest_When_TeamIdArrivesLate_Then_SquadRebuilt,
	"BattleRoyale.SinglePlayer.Squad.SquadComponent.When_TeamIdArrivesLate_Then_SquadRebuilt",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadComponentTest_When_TeamIdArrivesLate_Then_SquadRebuilt::RunTest(const FString& Parameters)
{
	SQUAD_TEST_SETUP(character);
	// Joins on another team, as a client sees a player before its replicated team id.
	auto* mate = SquadTestSpawnPlayer(world, localTeamId + 1, TEXT("Mate"), 100.0f, 0);
	if (!TestNotNull(TEXT("Player spawned"), mate))
		return false;
	TestNull(TEXT("Not a teammate yet"), SquadTestFindMember(squadComponent->GetSquadMembers(), TEXT("Mate")));

	mate->SetTeamId(localTeamId);

	TestNotNull(TEXT("Teammate once the team id arrives"), SquadTestFindMember(listener->LastMembers, TEXT("Mate")));
	TestNotNull(TEXT("Teammate in the component squad"), SquadTestFindMember(squadComponent->GetSquadMembers(), TEXT("Mate")));
	SQUAD_TEST_END();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSquadComponentTest_When_LocalPlayerDies_Then_SquadStillTracked,
	"BattleRoyale.SinglePlayer.Squad.SquadComponent.When_LocalPlayerDies_Then_SquadStillTracked",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSquadComponentTest_When_LocalPlayerDies_Then_SquadStillTracked::RunTest(const FString& Parameters)
{
	SQUAD_TEST_SETUP(character);
	auto* mate = SquadTestSpawnPlayer(world, localTeamId, TEXT("Mate"), 100.0f, 0);
	if (!TestNotNull(TEXT("Teammate spawned"), mate))
		return false;

	character->DieServer();
	SquadTestSetHealth(mate, 20.0f);

	const auto* member = SquadTestFindMember(listener->LastMembers, TEXT("Mate"));
	if (TestNotNull(TEXT("Teammate still followed"), member))
		TestEqual(TEXT("Health after the local death"), member->Health, 20.0f, SQUAD_COMPONENT_TEST_TOLERANCE);
	SQUAD_TEST_END();
	return true;
}

#endif
#endif
