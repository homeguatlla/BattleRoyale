// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "BattleRoyale/core/GameMode/Configuration/GameModeConfigurationInfo.h"
#include "BattleRoyale/core/GameplayAbilitySystem/AbilitySystemComponentBase.h"
#include "BattleRoyale/core/Utils/EventDispatcher.h"
#include "BattleRoyale/core/Utils/FSM/StatesMachineController.h"
#include "BattleRoyale/core/Utils/Stats/MatchStatsData.h"
#include "FSM/PlayerStateContext.h"
#include "FSM/States/PlayerStateStates.h"
#include "GameFramework/PlayerState.h"
#include "PlayerStateBase.generated.h"


class UAttributeSetHealth;
/**
 * 
 */
UCLASS()
class BATTLEROYALE_API APlayerStateBase : public APlayerState, public IIPlayerState
{
	GENERATED_BODY()

public:
	
	APlayerStateBase();
	virtual void Tick(float DeltaSeconds) override;
	
	virtual void Initialize(const UGameModeConfigurationInfo* gameModeConfiguration) override;
	virtual const UGameModeConfigurationInfo* GetGameModeConfiguration() const override { return mGameModeConfiguration; }
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return mAbilitySystemComponent; }
	virtual IIAbilitySystemInterfaceBase* GetAbilitySystemComponentInterface() const override { return Cast<IIAbilitySystemInterfaceBase>(mAbilitySystemComponent); }
	virtual bool IsAlive() const override;
	
	virtual bool IsPlayerReplicated() const override;
	
	// Replicated: clients need it to know their squad. Tells everyone the players changed.
	virtual void SetTeamId(int teamId) override;
	virtual int GetTeamId() const override { return mTeamId; }
	virtual FString GetPlayerNickName() const override { return GetPlayerName(); }
	virtual void AddKill() override { mNumKills++; }
	virtual int GetNumKills() const override { return mNumKills; }

	// Server: health this player took from enemies in the match.
	float GetDamageDealt() const { return mDamageDealt; }
	void AddDamageDealtServer(float damage) { mDamageDealt += damage; }
	// Server: the whole team is out; its place is fixed the first time and later calls do not change it.
	void NotifyTeamEliminatedServer();
	// Server: final place of the team, 0 while it is still playing.
	int32 GetTeamPlacement() const { return mTeamPlacement; }

	virtual void SetAsWinner() override;
	virtual bool DidPlayerWin() const override;

	virtual void PlayerInteraction(const FString& action) override;
	virtual FString GetPlayerInteraction() const override;
	virtual void ResetPlayerInteraction() override;
	
	virtual IICharacter* GetCharacter() const override;

	virtual void NotifyRefreshHealth(float health) const override;
	virtual void NotifyAnnouncementOfNewDeathToAll(const FString& killerName, const FString& victimName) const override;
	virtual void NotifyNumKillsToSelf() override;
	virtual void NotifyGameOverServer(bool hasMatchEnded, bool isWinner) override;
	virtual void NotifyNumTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers) override;
	
	virtual void OnGameStartedServer() override;
	virtual void ShowStatsScreen() const override;
	virtual void HideStatsScreen() const override;
	virtual void SendMatchStatsServer() override;
	virtual void NotifyDeathServer() override;
	virtual void SetKillerNameServer(const FString& killerName) override { mKillerName = killerName; }

	virtual float GetTimeBetweenEndOfGameAndStatsScreen() const override { return mGameModeConfiguration->GetTimeBetweenEndOfGameAndStatsScreen(); }
	
	virtual void ShowVictoryScreen() const override;
	virtual void ShowDeathScreen() const override;

	virtual void Restart() override;
	virtual void ForceFSMStateClient(BRPlayerStateFSM::PlayerStateState state) override;

	virtual bool HasLivingTeammate() const override;
	virtual void SpectateTeammateServer() override;

	virtual void BeginDestroy() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnRep_TeamId();
	// EventDispatcher OnPlayersChanged: this player joined, left or changed team.
	void NotifyPlayersChanged() const;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastAnnouncementOfNewDeath(const FString& killerName, const FString& victimName) const;

	UFUNCTION(Client, Reliable)
	void ClientRefreshHealth(float health) const;
	
	UFUNCTION(Client, Unreliable)
	void ClientRefreshNumKills(int numKills);
	
	UFUNCTION(Client, Unreliable)
	void ClientNotifyGameOver(bool isWinner);

	UFUNCTION(Client, Reliable)
	void ClientShowMatchStats(const FMatchStatsData& matchStats);

	UFUNCTION(Client, Reliable)
	void ClientNotifyMatchEnded();

	UFUNCTION(Client, Reliable)
	void ClientForceFSMState(int state);

	UFUNCTION(Client, Unreliable)
	void ClientNotifyTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers);

	void CreateStatesMachine();
	
	UFUNCTION(NetMulticast, Reliable)
	void MulticastCreateStatesMachine();
	
	APlayerController* GetPlayerController() const;
	bool IsLocalPlayer() const;

	// Server: the time alive stops counting at the death or at the end of the match, whichever comes first.
	void StopTimeAliveServer();
	FMatchPlayerFacts MakeMatchPlayerFacts() const;
	bool HasMatchEnded() const;

	UFUNCTION(Client, Reliable)
	void ClientNotifySpectating(const FString& targetName);

	// Player id of the spectated teammate, INDEX_NONE when not spectating.
	int32 mSpectateTargetId = INDEX_NONE;
	UEventDispatcher* GetEventDispatcher() const;
	
	UPROPERTY()
	const UGameModeConfigurationInfo* mGameModeConfiguration;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = AbilitySystemComponent, meta = (AllowPrivateAccess = "true"))
	UAbilitySystemComponentBase* mAbilitySystemComponent = nullptr;
	
	UPROPERTY(ReplicatedUsing = OnRep_TeamId)
	int32 mTeamId;
	int mNumKills;
	float mDamageDealt = 0.0f;
	int32 mTeamPlacement = 0;
	// Server only, world time in seconds.
	float mMatchStartTime = 0.0f;
	TOptional<float> mTimeAliveEnd;
	// Teams when the match started: players who leave don't change it.
	int32 mNumTeamsInMatch = 0;
	FString mKillerName;
	bool mDidWin;
	
	//States machine to control the player state
	StatesMachineController<BRPlayerStateFSM::PlayerStateState, BRPlayerStateFSM::PlayerStateContext> mStatesMachineController;
	std::shared_ptr<BRPlayerStateFSM::PlayerStateContext> mPlayerStateFSMContext;
	
	FString mPlayerInteraction;
};
