#include "CoreMinimal.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Squad/SquadTestUtils.h"
#include "BattleRoyaleTests/SinglePlayerTests/Suit/SuitTestMocks.h"

// Level 2: the server records the stats of each player (SampleTest map, spawned players).

namespace
{
	// The test map has no game mode configuration, which the player state needs once its player is dead:
	// call it before the test ends, so the next tick finds the player alive.
	void StatsTestReviveLocalPlayer(const APlayerStateBase* localPlayerState)
	{
		SquadTestSetHealth(localPlayerState, SQUAD_TEST_MAX_HEALTH);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsPlayerStateTest_When_EnemyIsDamaged_Then_DamageIsAddedToTheShooter,
	"BattleRoyale.SinglePlayer.Stats.PlayerState.When_EnemyIsDamaged_Then_DamageIsAddedToTheShooter",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsPlayerStateTest_When_EnemyIsDamaged_Then_DamageIsAddedToTheShooter::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	const auto* shooter = SquadTestSpawnPlayer(character->GetWorld(), SquadTestGetLocalTeamId(character) + 1, TEXT("Shooter"), 100.0f, 0);
	if (!TestNotNull(TEXT("Shooter"), shooter))
		return false;

	// The damage mock takes 10 health.
	shooter->GetAbilitySystemComponentInterface()->ApplyGameplayEffectToTarget(UDamageEffectMock::StaticClass(), character);
	shooter->GetAbilitySystemComponentInterface()->ApplyGameplayEffectToTarget(UDamageEffectMock::StaticClass(), character);

	TestEqual(TEXT("Both hits add up"), shooter->GetDamageDealt(), 20.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsPlayerStateTest_When_HitExceedsHealth_Then_OnlyRemainingHealthCounts,
	"BattleRoyale.SinglePlayer.Stats.PlayerState.When_HitExceedsHealth_Then_OnlyRemainingHealthCounts",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsPlayerStateTest_When_HitExceedsHealth_Then_OnlyRemainingHealthCounts::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	const auto* localPlayerState = Cast<APlayerStateBase>(character->GetPlayerState());
	const auto* shooter = SquadTestSpawnPlayer(character->GetWorld(), SquadTestGetLocalTeamId(character) + 1, TEXT("Shooter"), 100.0f, 0);
	if (!TestNotNull(TEXT("Local player state"), localPlayerState) || !TestNotNull(TEXT("Shooter"), shooter))
		return false;

	SquadTestSetHealth(localPlayerState, 4.0f);
	shooter->GetAbilitySystemComponentInterface()->ApplyGameplayEffectToTarget(UDamageEffectMock::StaticClass(), character);

	TestEqual(TEXT("A hit of 10 on 4 health"), shooter->GetDamageDealt(), 4.0f);
	StatsTestReviveLocalPlayer(localPlayerState);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMatchStatsPlayerStateTest_When_OtherTeamsFallLater_Then_PlacementDoesNotChange,
	"BattleRoyale.SinglePlayer.Stats.PlayerState.When_OtherTeamsFallLater_Then_PlacementDoesNotChange",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMatchStatsPlayerStateTest_When_OtherTeamsFallLater_Then_PlacementDoesNotChange::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* localPlayerState = Cast<APlayerStateBase>(character->GetPlayerState());
	const auto localTeamId = SquadTestGetLocalTeamId(character);
	const auto* alpha = SquadTestSpawnPlayer(character->GetWorld(), localTeamId + 1, TEXT("Alpha"), 100.0f, 0);
	const auto* bravo = SquadTestSpawnPlayer(character->GetWorld(), localTeamId + 2, TEXT("Bravo"), 100.0f, 1);
	if (!TestNotNull(TEXT("Local player state"), localPlayerState) || !TestNotNull(TEXT("Alpha"), alpha) || !TestNotNull(TEXT("Bravo"), bravo))
		return false;

	SquadTestSetHealth(localPlayerState, 0.0f);
	localPlayerState->NotifyTeamEliminatedServer();
	TestEqual(TEXT("Third, with two teams alive"), localPlayerState->GetTeamPlacement(), 3);

	SquadTestSetHealth(alpha, 0.0f);
	localPlayerState->NotifyTeamEliminatedServer();
	TestEqual(TEXT("Still third after another team falls"), localPlayerState->GetTeamPlacement(), 3);
	StatsTestReviveLocalPlayer(localPlayerState);
	return true;
}

#endif
#endif
