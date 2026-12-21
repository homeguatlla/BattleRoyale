// Fill out your copyright notice in the Description page of Project Settings.
#include "PlayerControllerBase.h"

#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/GameMode/PlayerState/PlayerStateBase.h"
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

	ServerRequestServerTime(GetWorld()->GetTimeSeconds());

	// Until the game HUD has created its widgets nothing covers the map: hide it so clients don't see it
	// before the countdown background.
	if(!IsGameHUDReady() && PlayerCameraManager)
	{
		PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
		UE_LOG(LogTemp, Warning, TEXT("[CountdownDbg] %s %s frame=%llu t=%.3f"), GetNetMode() == NM_Client ? TEXT("Client") : TEXT("Server"), TEXT("PC fade start"), (uint64)GFrameCounter, GetWorld() ? GetWorld()->GetTimeSeconds() : -1.0); // TEMP
		mIsWaitingForGameHUD = true;
	}
}

bool APlayerControllerBase::IsGameHUDReady() const
{
	// Clients get a placeholder AHUD (SpawnDefaultHUD) until ClientSetHUD arrives, and the game HUD
	// creates its widgets in BeginPlay, which on clients waits until the GameState has replicated.
	return MyHUD && MyHUD->GetClass() != AHUD::StaticClass() && MyHUD->HasActorBegunPlay();
}

void APlayerControllerBase::StopFadeWhenGameHUDIsReady()
{
	if(!mIsWaitingForGameHUD || !IsGameHUDReady())
		return;

	mIsWaitingForGameHUD = false;
	if(PlayerCameraManager)
	{
		PlayerCameraManager->StopCameraFade();
		UE_LOG(LogTemp, Warning, TEXT("[CountdownDbg] %s %s frame=%llu t=%.3f"), GetNetMode() == NM_Client ? TEXT("Client") : TEXT("Server"), TEXT("PC fade stop"), (uint64)GFrameCounter, GetWorld() ? GetWorld()->GetTimeSeconds() : -1.0); // TEMP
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