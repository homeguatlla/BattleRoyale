#include "CoreMinimal.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "SquadTestUtils.h"

// Level 2: the player state knows whether its squad still has someone alive (SampleTest map, spawned players).

namespace
{
	APlayerStateBase* SpectateTestGetLocalPlayerState(const ACharacterBase* character)
	{
		return Cast<APlayerStateBase>(character->GetPlayerState());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectatePlayerStateTest_When_TeammateAlive_Then_HasLivingTeammate,
	"BattleRoyale.SinglePlayer.Squad.Spectate.When_TeammateAlive_Then_HasLivingTeammate",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectatePlayerStateTest_When_TeammateAlive_Then_HasLivingTeammate::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	const auto* localPlayerState = SpectateTestGetLocalPlayerState(character);
	if (!TestNotNull(TEXT("Local player state"), localPlayerState))
		return false;
	const auto localTeamId = SquadTestGetLocalTeamId(character);

	SquadTestSpawnPlayer(character->GetWorld(), localTeamId + 1, TEXT("Enemy"), 100.0f, 0);
	TestFalse(TEXT("An enemy alive is not a teammate"), localPlayerState->HasLivingTeammate());

	SquadTestSpawnPlayer(character->GetWorld(), localTeamId, TEXT("Mate"), 40.0f, 1);
	TestTrue(TEXT("A hurt teammate is alive"), localPlayerState->HasLivingTeammate());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectatePlayerStateTest_When_AllTeammatesDead_Then_NoLivingTeammate,
	"BattleRoyale.SinglePlayer.Squad.Spectate.When_AllTeammatesDead_Then_NoLivingTeammate",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectatePlayerStateTest_When_AllTeammatesDead_Then_NoLivingTeammate::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	const auto* localPlayerState = SpectateTestGetLocalPlayerState(character);
	if (!TestNotNull(TEXT("Local player state"), localPlayerState))
		return false;
	const auto localTeamId = SquadTestGetLocalTeamId(character);

	const auto* alpha = SquadTestSpawnPlayer(character->GetWorld(), localTeamId, TEXT("Alpha"), 100.0f, 0);
	const auto* bravo = SquadTestSpawnPlayer(character->GetWorld(), localTeamId, TEXT("Bravo"), 100.0f, 1);
	if (!TestNotNull(TEXT("Alpha"), alpha) || !TestNotNull(TEXT("Bravo"), bravo))
		return false;
	TestTrue(TEXT("Both alive"), localPlayerState->HasLivingTeammate());

	SquadTestSetHealth(alpha, 0.0f);
	TestTrue(TEXT("One teammate left"), localPlayerState->HasLivingTeammate());

	SquadTestSetHealth(bravo, 0.0f);
	TestFalse(TEXT("The whole squad is down"), localPlayerState->HasLivingTeammate());
	return true;
}

#endif
#endif
