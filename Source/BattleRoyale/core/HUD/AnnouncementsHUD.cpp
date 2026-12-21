// Fill out your copyright notice in the Description page of Project Settings.

#include "AnnouncementsHUD.h"
#include "IAnnouncementHUD.h"
#include "ISuitModeHUD.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Visor/VisorLayer.h"

const FString ANNOUNCEMENTS_HUD_NAME("AnnouncementsHUD");

void AAnnouncementsHUD::Initialize(
	int hudIndex,
	APlayerController* playerController,
	TArray<TSubclassOf<UUserWidget>> widgetClasses,
	UVisorLayer* visorLayer)
{
	mPlayerController = playerController;
	for (const TSubclassOf<UUserWidget>& widgetClass : widgetClasses)
	{
		if (UUserWidget* widget = UVisorLayer::CreateHUDWidget(hudIndex, ANNOUNCEMENTS_HUD_NAME, playerController, widgetClass, visorLayer))
		{
			mHUDWidgets.Add(widget);
		}
	}

	BindToDelegate();
}

void AAnnouncementsHUD::BindToDelegate()
{
	const auto gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(GetWorld()));
	if (gameInstance)
	{
		const auto eventDispatcher = gameInstance->GetEventDispatcher();

		eventDispatcher->OnAnnounceNewDeath.AddUniqueDynamic(this, &ThisClass::OnAnnounceNewDeath);
		eventDispatcher->OnPlayerDead.AddUniqueDynamic(this, &ThisClass::OnPlayerDead);
		eventDispatcher->OnAnnouncePlayerWon.AddUniqueDynamic(this, &ThisClass::OnAnnouncePlayerWon);
		eventDispatcher->OnSpectatingChanged.AddUniqueDynamic(this, &ThisClass::OnSpectatingChanged);
		eventDispatcher->OnAnnounceTeamsAndPlayersAlive.AddUniqueDynamic(this, &ThisClass::OnAnnounceTeamsAndPlayersAlive);
		eventDispatcher->OnSuitModeChanged.AddUniqueDynamic(this, &ThisClass::OnSuitModeChanged);
	}
}

bool AAnnouncementsHUD::IsLocalPlayer(const FString& nickName) const
{
	// Deaths are announced by nickname only (multicast from the killer's player state).
	const APlayerState* playerState = mPlayerController.IsValid() ? mPlayerController->PlayerState : nullptr;
	const IIPlayerState* localPlayerState = Cast<IIPlayerState>(playerState);
	return localPlayerState && !nickName.IsEmpty() && localPlayerState->GetPlayerNickName() == nickName;
}

void AAnnouncementsHUD::OnAnnounceNewDeath(const FString& killerName, const FString& victimName)
{
	const bool hasKiller = !killerName.IsEmpty() && killerName != victimName;
	const bool isLocalKill = hasKiller && IsLocalPlayer(killerName);
	const bool isLocalDeathWithKiller = hasKiller && IsLocalPlayer(victimName);
	if (isLocalDeathWithKiller)
	{
		mLocalKillerName = killerName;
	}

	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(UAnnouncementHUD::StaticClass()))
		{
			IAnnouncementHUD::Execute_OnAnnounceNewDeath(widget, killerName, victimName);
			if (isLocalKill)
			{
				IAnnouncementHUD::Execute_OnAnnounceLocalKill(widget, victimName);
			}
			// The death screen is already up without the killer: complete it.
			if (isLocalDeathWithKiller && mIsLocalPlayerDead)
			{
				IAnnouncementHUD::Execute_OnAnnounceLocalDeath(widget, killerName);
			}
		}
	}
}

void AAnnouncementsHUD::OnPlayerDead()
{
	if (mIsLocalPlayerDead)
	{
		return;
	}

	mIsLocalPlayerDead = true;
	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(UAnnouncementHUD::StaticClass()))
		{
			IAnnouncementHUD::Execute_OnAnnounceLocalDeath(widget, mLocalKillerName);
		}
	}
}

void AAnnouncementsHUD::OnSpectatingChanged(const FString& targetName)
{
	UE_LOG(LogTemp, Warning, TEXT("[SpectateDbg] AnnouncementsHUD OnSpectatingChanged %s, %d widgets"), *targetName, mHUDWidgets.Num()); // TEMP
	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(UAnnouncementHUD::StaticClass()))
		{
			IAnnouncementHUD::Execute_OnAnnounceSpectating(widget, targetName);
		}
	}
}

void AAnnouncementsHUD::OnAnnouncePlayerWon()
{
	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(UAnnouncementHUD::StaticClass()))
		{
			IAnnouncementHUD::Execute_OnAnnouncePlayerWon(widget);
		}
	}
}

void AAnnouncementsHUD::OnAnnounceTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers)
{
	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(UAnnouncementHUD::StaticClass()))
		{
			IAnnouncementHUD::Execute_OnAnnounceTeamsAndPlayersAlive(widget, numTeams, numPlayers);
		}
	}
}

void AAnnouncementsHUD::OnSuitModeChanged(ESuitMode suitMode)
{
	ISuitModeHUD::NotifySuitModeChanged(mHUDWidgets, suitMode);
}
