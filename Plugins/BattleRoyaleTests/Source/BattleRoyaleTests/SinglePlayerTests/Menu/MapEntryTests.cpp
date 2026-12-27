#include "CoreMinimal.h"
#include "BattleRoyale/core/PlayerController/PlayerControllerBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Squad/SquadTestUtils.h"

// Level 3: what a player finds when a map opens after the main menu.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMapEntryTest_When_MapHasNoGameHUD_Then_ScreenDoesNotStayBlack,
	"BattleRoyale.SinglePlayer.Menu.MapEntry.When_MapHasNoGameHUD_Then_ScreenDoesNotStayBlack",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMapEntryTest_When_MapHasNoGameHUD_Then_ScreenDoesNotStayBlack::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* playerController = Cast<APlayerControllerBase>(character->GetController());
	auto* gameState = character->GetWorld()->GetGameState();
	if (!TestNotNull(TEXT("Player controller"), playerController) || !TestNotNull(TEXT("Game state"), gameState))
		return false;

	// As in the lobby: the game mode has the plain engine HUD, which is not there yet when the player enters.
	gameState->GameModeClass = AGameModeBase::StaticClass();
	playerController->MyHUD = nullptr;
	playerController->ReceivedPlayer();
	TestTrue(TEXT("Black until the HUD is ready"), playerController->PlayerCameraManager->bEnableFading);

	playerController->MyHUD = character->GetWorld()->SpawnActor<AHUD>();
	static_cast<AActor*>(playerController)->Tick(0.01f);
	TestTrue(TEXT("The black fades out"), playerController->PlayerCameraManager->FadeTimeRemaining > 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMapEntryTest_When_MapOpensAfterAMenu_Then_GameInputWorks,
	"BattleRoyale.SinglePlayer.Menu.MapEntry.When_MapOpensAfterAMenu_Then_GameInputWorks",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMapEntryTest_When_MapOpensAfterAMenu_Then_GameInputWorks::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* playerController = Cast<APlayerControllerBase>(character->GetController());
	auto* viewport = character->GetWorld()->GetGameViewport();
	if (!TestNotNull(TEXT("Player controller"), playerController) || !TestNotNull(TEXT("Viewport"), viewport))
		return false;

	// The menu leaves the viewport like this.
	playerController->SetInputMode(FInputModeUIOnly());
	TestTrue(TEXT("The menu takes the input"), viewport->IgnoreInput());

	playerController->ReceivedPlayer();
	TestFalse(TEXT("The input is still ignored"), viewport->IgnoreInput());
	return true;
}

#endif
#endif
