#include "MainMenuHUD.h"

#include "BattleRoyale/core/GameMode/SessionsOnlineSubsystem/IOnlineGameSession.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GeneralProjectSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/MainMenuWidget.h"

void AMainMenuHUD::BeginPlay()
{
	Super::BeginPlay();

	auto* playerController = GetOwningPlayerController();
	if (!playerController || !playerController->IsLocalController())
		return;

	mMainMenuWidget = CreateWidget<UMainMenuWidget>(playerController, UMainMenuWidget::StaticClass());
	const auto* playerState = playerController->PlayerState.Get();
	mMainMenuWidget->SetPlayer(
		playerState ? playerState->GetPlayerName() : FString(),
		GetDefault<UGeneralProjectSettings>()->ProjectVersion);
	mMainMenuWidget->OnEntryRequested.AddUObject(this, &ThisClass::OnEntryRequested);
	mMainMenuWidget->AddToViewport();

	FInputModeUIOnly inputMode;
	inputMode.SetWidgetToFocus(mMainMenuWidget->TakeWidget());
	playerController->SetInputMode(inputMode);
	playerController->SetShowMouseCursor(true);

	if (auto* onlineGameSession = GetOnlineGameSession())
		onlineGameSession->GetOnSessionRequestFailed().AddUObject(this, &ThisClass::OnSessionRequestFailed);
	else
		UE_LOG(LogTemp, Error, TEXT("AMainMenuHUD: the game mode of this map has no online sessions"));
}

IOnlineGameSession* AMainMenuHUD::GetOnlineGameSession() const
{
	return Cast<IOnlineGameSession>(GetWorld()->GetAuthGameMode());
}

void AMainMenuHUD::OnEntryRequested(EMainMenuEntry entry)
{
	if (entry == EMainMenuEntry::Quit)
	{
		UKismetSystemLibrary::QuitGame(this, GetOwningPlayerController(), EQuitPreference::Quit, false);
		return;
	}

	auto* onlineGameSession = GetOnlineGameSession();
	if (entry == EMainMenuEntry::Play)
	{
		if (onlineGameSession)
			onlineGameSession->FindSessions();
		else
			OnSessionRequestFailed(ESessionRequestFailure::Search);
	}
	else if (entry == EMainMenuEntry::CreateMatch)
	{
		if (onlineGameSession)
			onlineGameSession->CreateSession(false);
		else
			OnSessionRequestFailed(ESessionRequestFailure::Creation);
	}
}

void AMainMenuHUD::OnSessionRequestFailed(ESessionRequestFailure failure)
{
	switch (failure)
	{
	case ESessionRequestFailure::NoMatchFound: mMainMenuWidget->SetStatus(EMainMenuStatus::NoMatchFound); break;
	case ESessionRequestFailure::Search: mMainMenuWidget->SetStatus(EMainMenuStatus::SearchFailed); break;
	case ESessionRequestFailure::Join: mMainMenuWidget->SetStatus(EMainMenuStatus::JoinFailed); break;
	case ESessionRequestFailure::Creation: mMainMenuWidget->SetStatus(EMainMenuStatus::CreationFailed); break;
	}
}
