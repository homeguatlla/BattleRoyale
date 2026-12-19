#pragma once

// Helpers shared by the squad tests. Include it inside the WITH_DEV_AUTOMATION_TESTS block.

#include "CoreMinimal.h"
#include "SquadTestMocks.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/Attributes/AttributeSetHealth.h"
#include "BattleRoyale/core/GameMode/PlayerState/PlayerStateBase.h"
#include "BattleRoyale/core/PlayerController/PlayerControllerBase.h"
#include "BattleRoyale/core/Team/SquadComponent.h"
#include "BattleRoyale/core/Utils/EventDispatcher.h"
#include "BattleRoyaleTests/SinglePlayerTests/Suit/SuitTestUtils.h"

namespace
{
	constexpr float SQUAD_TEST_MAX_HEALTH = 100.0f;
	// Far from the ids the engine gives, so the spawned players never share one with the local player.
	constexpr int32 SQUAD_TEST_FIRST_PLAYER_ID = 1000;

	// Non-const actor: the game instance of a const actor is const, and GetEventDispatcher is not.
	UEventDispatcher* SquadTestGetEventDispatcher(AActor* actor)
	{
		auto* gameInstance = actor ? Cast<UBattleRoyaleGameInstance>(actor->GetGameInstance()) : nullptr;
		return gameInstance ? gameInstance->GetEventDispatcher() : nullptr;
	}

	int32 SquadTestGetLocalTeamId(const ACharacterBase* character)
	{
		const auto* playerState = Cast<APlayerStateBase>(character->GetPlayerState());
		return playerState ? playerState->GetTeamId() : 0;
	}

	// Another player of the match: a PlayerState with a team, a name and health on its ASC.
	// The team is set last, as a late replicated team id would arrive.
	APlayerStateBase* SquadTestSpawnPlayer(UWorld* world, int32 teamId, const FString& name, float health, int32 playerIndex)
	{
		auto* playerState = world->SpawnActor<APlayerStateBase>();
		if (!playerState)
			return nullptr;
		playerState->SetPlayerId(SQUAD_TEST_FIRST_PLAYER_ID + playerIndex);
		playerState->SetPlayerName(name);
		if (auto* abilitySystem = playerState->GetAbilitySystemComponent())
		{
			abilitySystem->AddAttributeSetSubobject(NewObject<UAttributeSetHealth>(playerState));
			abilitySystem->SetNumericAttributeBase(UAttributeSetHealth::GetMaxHealthAttribute(), SQUAD_TEST_MAX_HEALTH);
			abilitySystem->SetNumericAttributeBase(UAttributeSetHealth::GetHealthAttribute(), health);
		}
		playerState->SetTeamId(teamId);
		return playerState;
	}

	void SquadTestSetHealth(const APlayerStateBase* playerState, float health)
	{
		if (auto* abilitySystem = playerState->GetAbilitySystemComponent())
			abilitySystem->SetNumericAttributeBase(UAttributeSetHealth::GetHealthAttribute(), health);
	}

	USquadComponent* SquadTestGetSquadComponent(const ACharacterBase* character)
	{
		const auto* playerController = Cast<APlayerControllerBase>(character->GetController());
		return playerController ? playerController->GetSquadComponent() : nullptr;
	}

	const FSquadMemberData* SquadTestFindMember(const TArray<FSquadMemberData>& members, const FString& name)
	{
		return members.FindByPredicate([&name](const FSquadMemberData& member) { return member.Name == name; });
	}
}

// Every component test needs the player character, its squad component and a listener on OnRefreshSquad.
// Call SQUAD_TEST_END at the end to stop listening.
#define SQUAD_TEST_SETUP(characterVariable) \
	SUIT_TEST_GET_CHARACTER(characterVariable); \
	auto* squadComponent = SquadTestGetSquadComponent(characterVariable); \
	auto* eventDispatcher = SquadTestGetEventDispatcher(characterVariable); \
	if (!TestNotNull(TEXT("Squad component"), squadComponent) || !TestNotNull(TEXT("Event dispatcher"), eventDispatcher)) { return false; } \
	auto* listener = NewObject<USquadListenerMock>(); \
	eventDispatcher->OnRefreshSquad.AddDynamic(listener, &USquadListenerMock::OnRefreshSquad); \
	auto* world = characterVariable->GetWorld(); \
	const auto localTeamId = SquadTestGetLocalTeamId(characterVariable); \
	(void)squadComponent; (void)world; (void)localTeamId;

#define SQUAD_TEST_END() eventDispatcher->OnRefreshSquad.RemoveAll(listener);
