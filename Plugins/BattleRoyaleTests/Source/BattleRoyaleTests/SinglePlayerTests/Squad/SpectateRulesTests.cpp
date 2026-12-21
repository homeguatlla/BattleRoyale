#include "CoreMinimal.h"
#include "BattleRoyale/core/Team/SquadMemberData.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Level 1: pure spectate rules (who to watch, where the chase camera goes), no world.

namespace
{
	constexpr double SPECTATE_RULES_TEST_TOLERANCE = 0.01;

	FSquadMemberData SpectateRulesTestMakeMate(int32 playerId, const FString& name, bool isDead = false)
	{
		FSquadMemberData member;
		member.PlayerId = playerId;
		member.Name = name;
		member.MaxHealth = 100.0f;
		member.Health = isDead ? 0.0f : 100.0f;
		member.IsDead = isDead;
		return member;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectateRulesTest_When_TeammatesAlive_Then_FirstAliveTeammateIsTarget,
	"BattleRoyale.SinglePlayer.Squad.Spectate.When_TeammatesAlive_Then_FirstAliveTeammateIsTarget",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectateRulesTest_When_TeammatesAlive_Then_FirstAliveTeammateIsTarget::RunTest(const FString& Parameters)
{
	const TArray<FSquadMemberData> teammates = {
		SpectateRulesTestMakeMate(2, TEXT("Alpha"), true),
		SpectateRulesTestMakeMate(3, TEXT("Bravo")),
		SpectateRulesTestMakeMate(4, TEXT("Charlie")) };

	TestEqual(TEXT("Not spectating yet: the first alive teammate"), UGameplayBlueprintFunctionLibrary::PickSpectateTarget(teammates, INDEX_NONE), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectateRulesTest_When_CurrentTargetAlive_Then_TargetKept,
	"BattleRoyale.SinglePlayer.Squad.Spectate.When_CurrentTargetAlive_Then_TargetKept",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectateRulesTest_When_CurrentTargetAlive_Then_TargetKept::RunTest(const FString& Parameters)
{
	const TArray<FSquadMemberData> teammates = { SpectateRulesTestMakeMate(2, TEXT("Alpha")), SpectateRulesTestMakeMate(3, TEXT("Bravo")) };

	TestEqual(TEXT("The camera does not jump while the target lives"), UGameplayBlueprintFunctionLibrary::PickSpectateTarget(teammates, 3), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectateRulesTest_When_CurrentTargetDies_Then_NextAliveTeammateIsTarget,
	"BattleRoyale.SinglePlayer.Squad.Spectate.When_CurrentTargetDies_Then_NextAliveTeammateIsTarget",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectateRulesTest_When_CurrentTargetDies_Then_NextAliveTeammateIsTarget::RunTest(const FString& Parameters)
{
	const TArray<FSquadMemberData> teammates = {
		SpectateRulesTestMakeMate(2, TEXT("Alpha")),
		SpectateRulesTestMakeMate(3, TEXT("Bravo"), true),
		SpectateRulesTestMakeMate(4, TEXT("Charlie")) };
	TestEqual(TEXT("The next alive one after the dead target"), UGameplayBlueprintFunctionLibrary::PickSpectateTarget(teammates, 3), 4);

	const TArray<FSquadMemberData> lastDies = {
		SpectateRulesTestMakeMate(2, TEXT("Alpha")),
		SpectateRulesTestMakeMate(3, TEXT("Bravo")),
		SpectateRulesTestMakeMate(4, TEXT("Charlie"), true) };
	TestEqual(TEXT("Wraps to the start of the list"), UGameplayBlueprintFunctionLibrary::PickSpectateTarget(lastDies, 4), 2);

	const TArray<FSquadMemberData> targetLeft = { SpectateRulesTestMakeMate(2, TEXT("Alpha")) };
	TestEqual(TEXT("A target that left the match is replaced"), UGameplayBlueprintFunctionLibrary::PickSpectateTarget(targetLeft, 9), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectateRulesTest_When_NoTeammateAlive_Then_NoTarget,
	"BattleRoyale.SinglePlayer.Squad.Spectate.When_NoTeammateAlive_Then_NoTarget",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectateRulesTest_When_NoTeammateAlive_Then_NoTarget::RunTest(const FString& Parameters)
{
	const TArray<FSquadMemberData> allDead = { SpectateRulesTestMakeMate(2, TEXT("Alpha"), true), SpectateRulesTestMakeMate(3, TEXT("Bravo"), true) };
	TestEqual(TEXT("All teammates dead"), UGameplayBlueprintFunctionLibrary::PickSpectateTarget(allDead, 2), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("Playing solo"), UGameplayBlueprintFunctionLibrary::PickSpectateTarget({}, INDEX_NONE), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectateRulesTest_When_ChaseViewComputed_Then_CameraBehindAndAboveTarget,
	"BattleRoyale.SinglePlayer.Squad.Spectate.When_ChaseViewComputed_Then_CameraBehindAndAboveTarget",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectateRulesTest_When_ChaseViewComputed_Then_CameraBehindAndAboveTarget::RunTest(const FString& Parameters)
{
	const FVector pivot(100.0, 200.0, 300.0);
	// Looking along +Y, level.
	const FRotator aim(0.0, 90.0, 0.0);
	FVector location;
	FRotator rotation;
	UGameplayBlueprintFunctionLibrary::ComputeChaseView(pivot, aim, 300.0f, 40.0f, location, rotation);

	TestEqual(TEXT("Behind the target, arm length away"), location, FVector(100.0, -100.0, 340.0), SPECTATE_RULES_TEST_TOLERANCE);
	TestTrue(TEXT("Looks where the target looks"), rotation.Equals(aim, 0.01));
	return true;
}

#endif
#endif
