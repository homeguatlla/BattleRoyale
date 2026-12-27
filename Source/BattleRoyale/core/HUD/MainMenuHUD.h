#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MainMenuHUD.generated.h"

class IOnlineGameSession;
class UMainMenuWidget;
enum class EMainMenuEntry : uint8;
enum class ESessionRequestFailure : uint8;

/**
 * HUD of the main menu map: shows UMainMenuWidget and passes what it asks for to the sessions of the game mode.
 */
UCLASS()
class BATTLEROYALE_API AMainMenuHUD : public AHUD
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

private:
	IOnlineGameSession* GetOnlineGameSession() const;
	void OnEntryRequested(EMainMenuEntry entry);
	void OnSessionRequestFailed(ESessionRequestFailure failure);

	UPROPERTY()
	TObjectPtr<UMainMenuWidget> mMainMenuWidget;
};
