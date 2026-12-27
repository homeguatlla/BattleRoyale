#pragma once

#include "CoreMinimal.h"
#include "MenuWidgetBase.h"
#include "MainMenuWidget.generated.h"

class UArrowButtonWidget;
class UButton;
class UCanvasPanel;
class UTexture2D;
class UVerticalBox;

UENUM()
enum class EMainMenuEntry : uint8
{
	Play,
	CreateMatch,
	FindMatches,
	Character,
	Statistics,
	Options,
	Quit
};

UENUM()
enum class EMainMenuStatus : uint8
{
	Idle,
	Searching,
	Creating,
	NoMatchFound,
	SearchFailed,
	JoinFailed,
	CreationFailed
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMainMenuEntryRequested, EMainMenuEntry);

/**
 * Main menu (mockup Doc/UI/Mockups/MainMenu.dc.html). It only paints and asks: the sessions are handled
 * by whoever listens to OnEntryRequested, who answers with SetStatus.
 */
UCLASS()
class BATTLEROYALE_API UMainMenuWidget : public UMenuWidgetBase
{
	GENERATED_BODY()

public:
	UMainMenuWidget(const FObjectInitializer& objectInitializer);

	void SetPlayer(const FString& playerName, const FString& version);
	void SetStatus(EMainMenuStatus status);

	// What a click on the entry does. Disabled entries ignore it.
	void PressEntry(EMainMenuEntry entry);

	FString GetPlayerName() const;
	FString GetVersion() const;
	// Empty when there is nothing to tell.
	FString GetStatusText() const;
	bool IsEntryShown(EMainMenuEntry entry) const;
	bool IsEntryEnabled(EMainMenuEntry entry) const;

	FOnMainMenuEntryRequested OnEntryRequested;

protected:
	virtual void BuildTree() override;

private:
	void BuildShade(UCanvasPanel* root);
	void BuildEntries(UCanvasPanel* root);
	void BuildPlayer(UCanvasPanel* root);
	UButton* AddEntry(UVerticalBox* column, EMainMenuEntry entry, const FString& label);
	bool IsBusy() const;
	void RefreshStatus();

	UFUNCTION()
	void OnCreateMatchClicked();
	UFUNCTION()
	void OnQuitClicked();

	UPROPERTY()
	TObjectPtr<UTexture2D> mShadeTexture;
	UPROPERTY()
	TObjectPtr<UArrowButtonWidget> mPlayButton;
	// Every entry but Play.
	UPROPERTY()
	TMap<EMainMenuEntry, TObjectPtr<UButton>> mEntryButtons;
	UPROPERTY()
	TObjectPtr<UTextBlock> mStatusText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mPlayerNameText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mPlayerInitialsText;
	UPROPERTY()
	TObjectPtr<UTextBlock> mVersionText;

	EMainMenuStatus mStatus = EMainMenuStatus::Idle;
};
