// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerStateBase.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/Attributes/AttributeSetHealth.h"
#include "BattleRoyale/core/Character/ICharacter.h"
#include "BattleRoyale/core/GameMode/GameModeCommon.h"
#include "BattleRoyale/core/GameMode/IMultiplayerGameState.h"
#include "BattleRoyale/core/GameMode/MultiplayerGameMode.h"
#include "BattleRoyale/core/Utils/FSM/StatesMachineFactory.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "GameFramework/GameState.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"


APlayerStateBase::APlayerStateBase() :
mTeamId(0),
mNumKills(0),
mDidWin(false),
mPlayerInteraction("")
{
	mAbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponentBase>(TEXT("AbilitySystemComponent"));
	mAbilitySystemComponent->SetIsReplicated(true);
	//mAbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// AbilitySystemComponent needs to be updated at a high frequency.
	//NetUpdateFrequency = 100.0f;
	
	PrimaryActorTick.bCanEverTick = true;
	SetActorTickEnabled(false);
}

void APlayerStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APlayerStateBase, mTeamId);
}

void APlayerStateBase::BeginPlay()
{
	Super::BeginPlay();
	NotifyPlayersChanged();
}

void APlayerStateBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	NotifyPlayersChanged();
}

void APlayerStateBase::SetTeamId(int teamId)
{
	mTeamId = teamId;
	NotifyPlayersChanged();
}

void APlayerStateBase::OnRep_TeamId()
{
	NotifyPlayersChanged();
}

void APlayerStateBase::NotifyPlayersChanged() const
{
	// Also called while the world tears down, when the game instance may be gone,
	// and from tests whose player states live outside any world.
	if (!GetWorld())
		return;

	auto* gameInstance = Cast<UBattleRoyaleGameInstance>(GetGameInstance());
	if (auto* eventDispatcher = gameInstance ? gameInstance->GetEventDispatcher() : nullptr)
		eventDispatcher->OnPlayersChanged.Broadcast();
}

void APlayerStateBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	mStatesMachineController.Update(DeltaSeconds);
}

void APlayerStateBase::Initialize(const UGameModeConfigurationInfo* gameModeConfiguration)
{
	mGameModeConfiguration = gameModeConfiguration;
}

bool APlayerStateBase::IsAlive() const
{
	if(const auto character = GetCharacter())
	{
		return character->IsAlive();
	}
	
	return false;
}

bool APlayerStateBase::IsPlayerReplicated() const
{
	if(const auto character = GetCharacter())
	{
		return character->IsCharacterValid();
	}

	return false;
}

IICharacter* APlayerStateBase::GetCharacter() const
{
	if(GetPawn() && GetPawn()->Implements<UICharacter>())
	{
		return Cast<IICharacter>(GetPawn());
	}
	
	return nullptr;
}

void APlayerStateBase::SetAsWinner()
{
	mDidWin = true;
}

bool APlayerStateBase::DidPlayerWin() const
{
	return mDidWin;
}

void APlayerStateBase::PlayerInteraction(const FString& action)
{
	mPlayerInteraction = action;
}

FString APlayerStateBase::GetPlayerInteraction() const
{
	return mPlayerInteraction;
}

void APlayerStateBase::ResetPlayerInteraction()
{
	mPlayerInteraction.Empty();
}

void APlayerStateBase::NotifyRefreshHealth(float health) const
{
	ClientRefreshHealth(health);
}

void APlayerStateBase::NotifyAnnouncementOfNewDeathToAll(const FString& killerName, const FString& victimName) const
{
	MulticastAnnouncementOfNewDeath(killerName, victimName);
}

void APlayerStateBase::NotifyNumKillsToSelf()
{
	ClientRefreshNumKills(GetNumKills());
}

void APlayerStateBase::NotifyGameOverServer(bool hasMatchEnded, bool isWinner)
{
	if(isWinner)
	{
		SetAsWinner();
	}
	
	if(hasMatchEnded)
	{
		//TODO enter spectator mode	
		StopTimeAliveServer();
		ClientNotifyMatchEnded();
	}
	ClientNotifyGameOver(isWinner);
}

void APlayerStateBase::NotifyNumTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers)
{
	ClientNotifyTeamsAndPlayersAlive(numTeams, numPlayers);
}

void APlayerStateBase::ShowVictoryScreen() const
{
	const auto playerController = GetPlayerController();
	if(playerController && playerController->IsLocalController())
	{
		GetEventDispatcher()->OnAnnouncePlayerWon.Broadcast();
	}
}

bool APlayerStateBase::HasLivingTeammate() const
{
	return UGameplayBlueprintFunctionLibrary::GetSquadMembers(this).ContainsByPredicate([](const FSquadMemberData& member) { return !member.IsDead; });
}

namespace
{
	constexpr float SPECTATE_CAMERA_BLEND_TIME = 0.5f;
}

void APlayerStateBase::SpectateTeammateServer()
{
	const auto targetId = UGameplayBlueprintFunctionLibrary::PickSpectateTarget(UGameplayBlueprintFunctionLibrary::GetSquadMembers(this), mSpectateTargetId);
	auto* playerController = GetPlayerController();
	const auto* gameState = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (targetId == INDEX_NONE || !playerController || !gameState)
		return;

	const auto* targetPlayerStatePtr = gameState->PlayerArray.FindByPredicate([targetId](const TObjectPtr<APlayerState>& playerState) { return playerState && playerState->GetPlayerId() == targetId; });
	const auto* targetPlayerState = targetPlayerStatePtr ? targetPlayerStatePtr->Get() : nullptr;
	auto* targetPawn = targetPlayerState ? targetPlayerState->GetPawn() : nullptr;
	if (!targetPawn || (targetId == mSpectateTargetId && playerController->GetViewTarget() == targetPawn))
		return;

	mSpectateTargetId = targetId;
	// On the server this also sends the new view target to the owning client.
	playerController->SetViewTargetWithBlend(targetPawn, SPECTATE_CAMERA_BLEND_TIME);
	ClientNotifySpectating(targetPlayerState->GetPlayerName());
}

void APlayerStateBase::ClientNotifySpectating_Implementation(const FString& targetName)
{
	if (auto* eventDispatcher = GetEventDispatcher())
		eventDispatcher->OnSpectatingChanged.Broadcast(targetName);
}

void APlayerStateBase::ShowDeathScreen() const
{
	const auto playerController = GetPlayerController();
	if(playerController && playerController->IsLocalController())
	{
		GetEventDispatcher()->OnPlayerDead.Broadcast();
	}
}

void APlayerStateBase::OnGameStartedServer()
{
	mMatchStartTime = GetWorld()->GetTimeSeconds();
	mTimeAliveEnd.Reset();
	mDamageDealt = 0.0f;
	mTeamPlacement = 0;
	mKillerName.Empty();
	if (const auto* gameState = Cast<IIMultiplayerGameState>(GetWorld()->GetGameState()))
		mNumTeamsInMatch = gameState->GetNumTeams();

	MulticastCreateStatesMachine();
	SetActorTickEnabled(true);
	
	//Notify refresh health and is client rpc, so clients will refresh live ui
	const auto attributeSet = mAbilitySystemComponent->GetAttributeSetHealth();
	if(ensure(attributeSet))
	{
		NotifyRefreshHealth(mAbilitySystemComponent->GetAttributeSetHealth()->GetHealth());	
	}
}

void APlayerStateBase::ClientNotifyGameOver_Implementation(bool isWinner)
{
	if(isWinner)
	{
		SetAsWinner();
	}
	
	//Notify game over event
	GetEventDispatcher()->OnGameOver.Broadcast();
}

void APlayerStateBase::ShowStatsScreen() const
{
	const auto playerController = GetPlayerController();
	if(!playerController || !playerController->IsLocalController())
	{
		return;
	}
	//TODO no sé si sería mejor poner las stats dentro del gameover y listos
	//Porque este evento de stats screen es un poco raro, no es genérico de la IPlayerState
	//Notify game stats event
	FPlayerStatsData data;
	data.mNumKills = mNumKills;
	data.mTeamId = mTeamId;
	data.mPlayerName = GetPlayerNickName();
	
	GetEventDispatcher()->OnShowStatsScreen.Broadcast(data);
}

void APlayerStateBase::HideStatsScreen() const
{
	const auto playerController = GetPlayerController();
	if(!playerController || !playerController->IsLocalController())
	{
		return;
	}
	GetEventDispatcher()->OnHideStatsScreen.Broadcast();
}

void APlayerStateBase::Restart()
{
	//TODO esto no me gusta. Tendría que estar quizá en el gameinstance
	//además que la ruta del mapa está hardcodeada. No creo que se pueda obtener del gamemode.
	//Hay que poner esta información en un dataasset de configuración de gamemode??
	AGameModeCommon::DestroyGameSession();
	auto multiplayerConfiguration = mGameModeConfiguration->GetMultiplayerConfigurationInfo();
	auto levelMap = multiplayerConfiguration->GetMapsPath().ToString() + multiplayerConfiguration->GetMainMapName().ToString();
	UGameplayStatics::OpenLevel(this, FName(levelMap), true);
}

void APlayerStateBase::ForceFSMStateClient(BRPlayerStateFSM::PlayerStateState state)
{
	ClientForceFSMState(static_cast<int>(state));
}

void APlayerStateBase::BeginDestroy()
{
	if(!HasAuthority())
	{
		AGameModeCommon::DestroyGameSession();
	}
	Super::BeginDestroy();
}

void APlayerStateBase::ClientRefreshHealth_Implementation(float health) const
{
	GetEventDispatcher()->OnRefreshHealth.Broadcast(health);
}

void APlayerStateBase::ClientRefreshNumKills_Implementation(int numKills)
{
	mNumKills = numKills;
	GetEventDispatcher()->OnRefreshNumKills.Broadcast(numKills);
}

void APlayerStateBase::MulticastAnnouncementOfNewDeath_Implementation(const FString& killerName, const FString& victimName) const
{
	GetEventDispatcher()->OnAnnounceNewDeath.Broadcast(killerName, victimName);
}

void APlayerStateBase::ClientForceFSMState_Implementation(int state)
{
	mStatesMachineController.ForceState(0, static_cast<BRPlayerStateFSM::PlayerStateState>(state));
}

void APlayerStateBase::ClientNotifyTeamsAndPlayersAlive_Implementation(uint8 numTeams, uint8 numPlayers)
{
	GetEventDispatcher()->OnAnnounceTeamsAndPlayersAlive.Broadcast(numTeams, numPlayers);
}

void APlayerStateBase::CreateStatesMachine()
{
	mPlayerStateFSMContext = std::make_shared<BRPlayerStateFSM::PlayerStateContext>(
		GetWorld(),
		this,
		GetCharacter(),
		GetEventDispatcher());
	
	BattleRoyale::StatesMachineFactory factory;
	
	const auto fsmType = HasAuthority() ? FSMType::PLAYER_STATE_SERVER : FSMType::PLAYER_STATE_CLIENT;
	
	mStatesMachineController.AddMachine(
		std::move(factory.CreatePlayerStateFSM(fsmType, mPlayerStateFSMContext)));
}

void APlayerStateBase::MulticastCreateStatesMachine_Implementation()
{
	CreateStatesMachine();
}

APlayerController* APlayerStateBase::GetPlayerController() const
{
	if(auto controller = GetOwningController())
		return Cast<APlayerController>(controller);
	
	return nullptr;
}

UEventDispatcher* APlayerStateBase::GetEventDispatcher() const
{
	const auto gameInstance = Cast<UBattleRoyaleGameInstance>(GetGameInstance());
	return gameInstance->GetEventDispatcher();
}

void APlayerStateBase::NotifyTeamEliminatedServer()
{
	if (mTeamPlacement == 0)
		mTeamPlacement = UGameplayBlueprintFunctionLibrary::GetTeamPlacement(mDidWin, UGameplayBlueprintFunctionLibrary::GetNumOtherTeamsAlive(this));
}

void APlayerStateBase::NotifyDeathServer()
{
	StopTimeAliveServer();
	const auto* gameState = GetWorld()->GetGameState();
	if (!gameState || HasLivingTeammate())
		return;

	// The teammates who died before may open their stats later, when more teams have fallen.
	for (const auto& playerState : gameState->PlayerArray)
	{
		auto* teammate = Cast<APlayerStateBase>(playerState.Get());
		if (teammate && teammate->GetTeamId() == mTeamId)
			teammate->NotifyTeamEliminatedServer();
	}
}

void APlayerStateBase::StopTimeAliveServer()
{
	// Tests use player states that live outside any world.
	const auto* world = GetWorld();
	if (world && !mTimeAliveEnd.IsSet())
		mTimeAliveEnd = world->GetTimeSeconds();
}

FMatchPlayerFacts APlayerStateBase::MakeMatchPlayerFacts() const
{
	FMatchPlayerFacts facts;
	facts.PlayerId = GetPlayerId();
	facts.TeamId = mTeamId;
	facts.Name = GetPlayerNickName();
	facts.NumKills = mNumKills;
	facts.DamageDealt = mDamageDealt;
	facts.TimeAlive = UGameplayBlueprintFunctionLibrary::GetTimeAlive(mMatchStartTime, mTimeAliveEnd, GetWorld()->GetTimeSeconds());
	return facts;
}

bool APlayerStateBase::HasMatchEnded() const
{
	const auto* gameState = GetWorld()->GetGameState<AGameState>();
	return gameState && gameState->HasMatchEnded();
}

void APlayerStateBase::SendMatchStatsServer()
{
	const auto* gameState = GetWorld()->GetGameState();
	if (!gameState)
		return;

	TArray<FMatchPlayerFacts> players;
	for (const auto& playerState : gameState->PlayerArray)
	{
		if (const auto* player = Cast<APlayerStateBase>(playerState.Get()))
			players.Add(player->MakeMatchPlayerFacts());
	}

	if (!mDidWin)
		NotifyTeamEliminatedServer();

	auto stats = UGameplayBlueprintFunctionLibrary::MakeMatchStats(GetPlayerId(), players);
	stats.DidWin = mDidWin;
	stats.Placement = mDidWin ? UGameplayBlueprintFunctionLibrary::GetTeamPlacement(true, 0) : mTeamPlacement;
	stats.NumTeams = mNumTeamsInMatch;
	stats.KillerName = mKillerName;
	stats.HasMatchEnded = HasMatchEnded();
	// The match runs in the host's game: leaving before the end would close it for everyone.
	const auto isHost = GetNetMode() == NM_ListenServer && IsLocalPlayer();
	stats.CanLeave = !isHost || stats.HasMatchEnded;
	ClientShowMatchStats(stats);
}

void APlayerStateBase::ClientShowMatchStats_Implementation(const FMatchStatsData& matchStats)
{
	if (IsLocalPlayer())
		GetEventDispatcher()->OnShowMatchStats.Broadcast(matchStats);
}

void APlayerStateBase::ClientNotifyMatchEnded_Implementation()
{
	if (IsLocalPlayer())
		GetEventDispatcher()->OnMatchEnded.Broadcast();
}

bool APlayerStateBase::IsLocalPlayer() const
{
	const auto* playerController = GetPlayerController();
	return playerController && playerController->IsLocalController();
}
