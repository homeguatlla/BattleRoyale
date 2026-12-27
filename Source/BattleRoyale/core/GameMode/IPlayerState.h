// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "BattleRoyale/core/GameplayAbilitySystem/IAbilitySystemInterfaceBase.h"
#include "PlayerState/FSM/States/PlayerStateStates.h"
#include "IPlayerState.generated.h"

class UGameModeConfigurationInfo;
class IICharacter;
// This class does not need to be modified.
UINTERFACE(Blueprintable, meta = (CannotImplementInterfaceInBlueprint))
class UIPlayerState : public UAbilitySystemInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class BATTLEROYALE_API IIPlayerState: public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	virtual void Initialize(const UGameModeConfigurationInfo* gameModeConfiguration) = 0;
	virtual const UGameModeConfigurationInfo* GetGameModeConfiguration() const = 0;
	
	virtual IIAbilitySystemInterfaceBase* GetAbilitySystemComponentInterface() const = 0;
	virtual bool IsAlive() const = 0;
	virtual bool IsPlayerReplicated() const = 0;
	
	virtual void SetTeamId(int teamId) = 0;
	virtual int GetTeamId() const = 0;
	
	virtual FString GetPlayerNickName() const = 0;

	virtual void AddKill() = 0;
	virtual int GetNumKills() const = 0;

	virtual void OnGameStartedServer() = 0;

	virtual void ShowStatsScreen() const = 0;
	virtual void HideStatsScreen() const = 0;
	// Server: sends the result and the stats of its team to the player, who opens the stats screen.
	virtual void SendMatchStatsServer() = 0;
	// Server: the player died. When it was the last one of its team, fixes the final place of the team.
	virtual void NotifyDeathServer() = 0;
	virtual void SetKillerNameServer(const FString& killerName) = 0;
	
	virtual void ShowVictoryScreen() const = 0;
	virtual void ShowDeathScreen() const = 0;

	virtual void Restart() = 0;
	
	//TODO estos métodos probablemente deberían estar en un player state más específico del battle royale
	//o si el equipo ganador lo ponemos en un atributo de gas pues igual ya se podrá consultar de una manera
	//más genérica.
	virtual void SetAsWinner() = 0;
	virtual bool DidPlayerWin() const = 0;

	virtual void PlayerInteraction(const FString& action) = 0;
	virtual FString GetPlayerInteraction() const = 0;
	virtual void ResetPlayerInteraction() = 0;

	virtual float GetTimeBetweenEndOfGameAndStatsScreen() const = 0;
	
	virtual IICharacter* GetCharacter() const = 0;

	virtual void NotifyRefreshHealth(float health) const = 0;
	virtual void NotifyAnnouncementOfNewDeathToAll(const FString& killerName, const FString& victimName) const = 0;
	virtual void NotifyNumKillsToSelf() = 0;
	virtual void NotifyGameOverServer(bool hasMatchEnded, bool isWinner) = 0;
	virtual void NotifyNumTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers) = 0;
	virtual void ForceFSMStateClient(BRPlayerStateFSM::PlayerStateState state) = 0;

	// Any teammate still alive (the squad decides whether a dead player spectates or the team is out).
	virtual bool HasLivingTeammate() const = 0;
	// Server: points the player's camera at a living teammate (keeps the current one while alive) and tells the client.
	virtual void SpectateTeammateServer() = 0;
};
