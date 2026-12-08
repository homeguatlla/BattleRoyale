#include "MatchStateHUD.h"

#include "IMatchStatusHUD.h"
#include "ISuitModeHUD.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "BattleRoyale/core/GameMode/BattleRoyale/BattleRoyaleConfigurationInfo.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "Visor/VisorLayer.h"

const FString MATCH_STATE_HUD_NAME("MatchStateHUD");

void AMatchStateHUD::Initialize(
	int hudIndex,
	APlayerController* playerController,
	TArray<TSubclassOf<UUserWidget>> widgetClasses,
	UVisorLayer* visorLayer)
{
	mPlayerController = playerController;
	for (const TSubclassOf<UUserWidget>& widgetClass : widgetClasses)
	{
		if (UUserWidget* widget = UVisorLayer::CreateHUDWidget(hudIndex, MATCH_STATE_HUD_NAME, playerController, widgetClass, visorLayer))
		{
			mHUDWidgets.Add(widget);
		}
	}

	BindToDelegate();
}

void AMatchStateHUD::BindToDelegate()
{
	const auto gameInstance = Cast<UBattleRoyaleGameInstance>(UGameplayStatics::GetGameInstance(GetWorld()));
	if (gameInstance)
	{
		const auto eventDispatcher = gameInstance->GetEventDispatcher();
		eventDispatcher->OnAnnounceTeamsAndPlayersAlive.AddUniqueDynamic(this, &ThisClass::OnTeamsAndPlayersAlive);
		eventDispatcher->OnRefreshNumKills.AddUniqueDynamic(this, &ThisClass::OnRefreshNumKills);
		eventDispatcher->OnSuitModeChanged.AddUniqueDynamic(this, &ThisClass::OnSuitModeChanged);
	}
}

bool AMatchStateHUD::IsTeamMatch() const
{
	// The server sends the game mode configuration to every player state.
	const APlayerState* playerState = mPlayerController.IsValid() ? mPlayerController->PlayerState : nullptr;
	const IIPlayerState* matchPlayerState = Cast<IIPlayerState>(playerState);
	const UBattleRoyaleConfigurationInfo* configuration = matchPlayerState
		? Cast<UBattleRoyaleConfigurationInfo>(matchPlayerState->GetGameModeConfiguration())
		: nullptr;
	return configuration && configuration->GetNumPlayersPerTeam() > 1;
}

void AMatchStateHUD::OnTeamsAndPlayersAlive(uint8 numTeams, uint8 numPlayers)
{
	const bool isTeamMatch = IsTeamMatch();
	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(UMatchStatusHUD::StaticClass()))
		{
			IMatchStatusHUD::Execute_OnRefreshAlive(widget, numPlayers, numTeams, isTeamMatch);
		}
	}
}

void AMatchStateHUD::OnRefreshNumKills(int numKills)
{
	for (UUserWidget* widget : mHUDWidgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(UMatchStatusHUD::StaticClass()))
		{
			IMatchStatusHUD::Execute_OnRefreshNumKills(widget, numKills);
		}
	}
}

void AMatchStateHUD::OnSuitModeChanged(ESuitMode suitMode)
{
	ISuitModeHUD::NotifySuitModeChanged(mHUDWidgets, suitMode);
}
