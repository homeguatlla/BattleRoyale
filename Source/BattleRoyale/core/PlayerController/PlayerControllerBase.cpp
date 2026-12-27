// Fill out your copyright notice in the Description page of Project Settings.
#include "PlayerControllerBase.h"

#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/GameMode/PlayerState/PlayerStateBase.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "BattleRoyale/core/Team/SquadComponent.h"
#include "PlayerCameraManagerBase.h"


class UMultiplayerSessionsSubsystem;

APlayerControllerBase::APlayerControllerBase()
{
	mSquadComponent = CreateDefaultSubobject<USquadComponent>(TEXT("SquadComponent"));
	// Chases the spectated teammate in third person (a Blueprint child must not override this class).
	PlayerCameraManagerClass = APlayerCameraManagerBase::StaticClass();
}

void APlayerControllerBase::ClientEnableInput_Implementation(bool enable)
{
	SetIgnoreLookInput(!enable);
	SetIgnoreMoveInput(!enable);
}

void APlayerControllerBase::EnableInput(bool enable)
{
	ClientEnableInput(enable);
}

float APlayerControllerBase::GetServerTime() const
{
	const auto currentTime = GetWorld()->GetTimeSeconds();
	
	if(HasAuthority())
	{
		return currentTime;
	}
	else
	{
		return currentTime + mClientServerDelta;
	}
}

void APlayerControllerBase::ReceivedPlayer()
{
	Super::ReceivedPlayer();

	if(!IsLocalController())
		return;

	// The viewport outlives the map: the UI only mode of the menus would leave the next one without input.
	SetInputMode(FInputModeGameOnly());

	ServerRequestServerTime(GetWorld()->GetTimeSeconds());

	// Until the game HUD has created its widgets nothing covers the map: hide it so clients don't see it
	// before the countdown background.
	if(!IsGameHUDReady() && PlayerCameraManager)
	{
		PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
		mIsWaitingForGameHUD = true;
	}
}

bool APlayerControllerBase::IsGameHUDReady() const
{
	const auto* gameState = GetWorld()->GetGameState();
	const auto* gameMode = gameState ? gameState->GetDefaultGameMode() : nullptr;
	if(!gameMode)
		return false;
	// Nothing to wait for, e.g. in the lobby.
	if(!gameMode->HUDClass)
		return true;

	// Clients get a placeholder AHUD (SpawnDefaultHUD) until ClientSetHUD arrives, and the game HUD
	// creates its widgets in BeginPlay, which on clients waits until the GameState has replicated.
	return MyHUD && MyHUD->IsA(gameMode->HUDClass) && MyHUD->HasActorBegunPlay();
}

void APlayerControllerBase::StopFadeWhenGameHUDIsReady()
{
	if(!mIsWaitingForGameHUD || !IsGameHUDReady())
		return;

	mIsWaitingForGameHUD = false;
	if(PlayerCameraManager)
	{
		// Fade out instead of cutting: the new widgets get painted before the map shows through.
		PlayerCameraManager->StartCameraFade(1.0f, 0.0f, HUDReadyFadeOutDuration, FLinearColor::Black, false, false);
	}
}

void APlayerControllerBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	
	CheckTimeSync(DeltaSeconds);
	StopFadeWhenGameHUDIsReady();
	if(IsLocalController())
	{
		CheckConnectivity();
	}
}

void APlayerControllerBase::CheckTimeSync(float DeltaSeconds)
{
	mTimeSyncRunningTime += DeltaSeconds;
	if(IsLocalController() && mTimeSyncRunningTime > mTimeSyncFrequency)
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
		mTimeSyncRunningTime = 0.0f;
	}
}

void APlayerControllerBase::CheckConnectivity() const
{
	const auto gameInstance = Cast<UBattleRoyaleGameInstance>(GetGameInstance());
	check(gameInstance);

	const auto playerState = GetPlayerState<APlayerStateBase>();
	if(!playerState)
	{
		return;
	}

	const auto ping = playerState->GetPingInMilliseconds();

	const auto eventDispatcher = gameInstance->GetEventDispatcher();
	check(eventDispatcher);
	
	eventDispatcher->OnShowConnectivity.Broadcast(ping);
}

void APlayerControllerBase::ServerRequestServerTime_Implementation(float timeOfClientRequest)
{
	const auto serverTimeOfReceipt = GetWorld()->GetTimeSeconds();
	ClientReportServerTime(timeOfClientRequest, serverTimeOfReceipt);
}

void APlayerControllerBase::ClientReportServerTime_Implementation(float timeOfClientRequest,
	float timeServerReceivedClientRequest)
{
	const auto currentTime = GetWorld()->GetTimeSeconds();
	const auto roundTripTime = currentTime - timeOfClientRequest;
	const auto currentServerTime = timeServerReceivedClientRequest + 0.5f * roundTripTime;
	mClientServerDelta = currentServerTime - currentTime;
}