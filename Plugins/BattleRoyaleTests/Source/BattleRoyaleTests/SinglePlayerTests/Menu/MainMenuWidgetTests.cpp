#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/Widgets/MainMenuWidget.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Squad/SquadTestUtils.h"

// Level 3: what the main menu shows and what it asks for. The sessions are not involved.

namespace
{
	UMainMenuWidget* MainMenuTestCreateWidget(const ACharacterBase* character)
	{
		auto* playerController = Cast<APlayerController>(character->GetController());
		auto* widget = playerController ? CreateWidget<UMainMenuWidget>(playerController, UMainMenuWidget::StaticClass()) : nullptr;
		// Builds the widget tree, as when it is added to the viewport.
		if (widget)
			widget->TakeWidget();
		return widget;
	}

	int32 MainMenuTestCountRequestsOfDoubleClick(UMainMenuWidget* widget, EMainMenuEntry entry)
	{
		auto numRequests = 0;
		const auto handle = widget->OnEntryRequested.AddLambda([&numRequests, entry](EMainMenuEntry requested)
		{
			if (requested == entry)
				++numRequests;
		});
		widget->PressEntry(entry);
		widget->PressEntry(entry);
		widget->OnEntryRequested.Remove(handle);
		return numRequests;
	}

	void MainMenuTestFailureUnlocks(FAutomationTestBase& test, UMainMenuWidget* widget, EMainMenuStatus busy, EMainMenuStatus failure, const FString& expectedText)
	{
		widget->SetStatus(busy);
		widget->SetStatus(failure);
		test.TestEqual(TEXT("Status"), widget->GetStatusText(), expectedText);
		test.TestTrue(TEXT("Play is unlocked"), widget->IsEntryEnabled(EMainMenuEntry::Play));
		test.TestTrue(TEXT("Create is unlocked"), widget->IsEntryEnabled(EMainMenuEntry::CreateMatch));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_MenuOpens_Then_PlayerNameAndVersionAreShown,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_MenuOpens_Then_PlayerNameAndVersionAreShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_MenuOpens_Then_PlayerNameAndVersionAreShown::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	widget->SetPlayer(TEXT("Michelle"), TEXT("0.1"));
	TestEqual(TEXT("Player name"), widget->GetPlayerName(), FString(TEXT("Michelle")));
	TestTrue(TEXT("Version"), widget->GetVersion().Contains(TEXT("0.1")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_MenuOpens_Then_NoStatusIsShown,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_MenuOpens_Then_NoStatusIsShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_MenuOpens_Then_NoStatusIsShown::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	TestTrue(TEXT("No status"), widget->GetStatusText().IsEmpty());
	TestTrue(TEXT("Play is ready"), widget->IsEntryEnabled(EMainMenuEntry::Play));
	TestTrue(TEXT("Create is ready"), widget->IsEntryEnabled(EMainMenuEntry::CreateMatch));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_MenuOpens_Then_EntriesWithoutActionAreDisabled,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_MenuOpens_Then_EntriesWithoutActionAreDisabled",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_MenuOpens_Then_EntriesWithoutActionAreDisabled::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	auto numRequests = 0;
	widget->OnEntryRequested.AddLambda([&numRequests](EMainMenuEntry) { ++numRequests; });
	for (const auto entry : { EMainMenuEntry::FindMatches, EMainMenuEntry::Character, EMainMenuEntry::Statistics, EMainMenuEntry::Options })
	{
		const auto name = UEnum::GetValueAsString(entry);
		TestTrue(*FString::Printf(TEXT("%s is shown"), *name), widget->IsEntryShown(entry));
		TestFalse(*FString::Printf(TEXT("%s is enabled"), *name), widget->IsEntryEnabled(entry));
		widget->PressEntry(entry);
	}
	TestEqual(TEXT("They ask for nothing"), numRequests, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_PlayIsPressed_Then_SearchIsRequestedOnce,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_PlayIsPressed_Then_SearchIsRequestedOnce",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_PlayIsPressed_Then_SearchIsRequestedOnce::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	TestEqual(TEXT("A double click searches once"), MainMenuTestCountRequestsOfDoubleClick(widget, EMainMenuEntry::Play), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_CreateIsPressed_Then_CreationIsRequestedOnce,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_CreateIsPressed_Then_CreationIsRequestedOnce",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_CreateIsPressed_Then_CreationIsRequestedOnce::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	TestEqual(TEXT("A double click creates once"), MainMenuTestCountRequestsOfDoubleClick(widget, EMainMenuEntry::CreateMatch), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_MenuIsBusy_Then_PlayAndCreateAreLockedAndStatusIsShown,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_MenuIsBusy_Then_PlayAndCreateAreLockedAndStatusIsShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_MenuIsBusy_Then_PlayAndCreateAreLockedAndStatusIsShown::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	const TPair<EMainMenuStatus, FString> busyStatuses[] = {
		{ EMainMenuStatus::Searching, TEXT("Buscando partida…") },
		{ EMainMenuStatus::Creating, TEXT("Creando partida…") } };
	for (const auto& [status, text] : busyStatuses)
	{
		widget->SetStatus(status);
		TestEqual(TEXT("Status"), widget->GetStatusText(), text);
		TestFalse(TEXT("Play is enabled"), widget->IsEntryEnabled(EMainMenuEntry::Play));
		TestFalse(TEXT("Create is enabled"), widget->IsEntryEnabled(EMainMenuEntry::CreateMatch));
		TestTrue(TEXT("Quit is enabled"), widget->IsEntryEnabled(EMainMenuEntry::Quit));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_NoMatchIsFound_Then_ItIsShownAndButtonsAreUnlocked,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_NoMatchIsFound_Then_ItIsShownAndButtonsAreUnlocked",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_NoMatchIsFound_Then_ItIsShownAndButtonsAreUnlocked::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	MainMenuTestFailureUnlocks(*this, widget, EMainMenuStatus::Searching, EMainMenuStatus::NoMatchFound, TEXT("No hay partidas abiertas"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_JoinFails_Then_ErrorIsShownAndButtonsAreUnlocked,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_JoinFails_Then_ErrorIsShownAndButtonsAreUnlocked",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_JoinFails_Then_ErrorIsShownAndButtonsAreUnlocked::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	MainMenuTestFailureUnlocks(*this, widget, EMainMenuStatus::Searching, EMainMenuStatus::JoinFailed, TEXT("No se ha podido entrar en la partida"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_CreationFails_Then_ErrorIsShownAndButtonsAreUnlocked,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_CreationFails_Then_ErrorIsShownAndButtonsAreUnlocked",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_CreationFails_Then_ErrorIsShownAndButtonsAreUnlocked::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	MainMenuTestFailureUnlocks(*this, widget, EMainMenuStatus::Creating, EMainMenuStatus::CreationFailed, TEXT("No se ha podido crear la partida"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainMenuWidgetTest_When_QuitIsPressed_Then_QuitIsRequested,
	"BattleRoyale.SinglePlayer.Menu.Widget.When_QuitIsPressed_Then_QuitIsRequested",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMainMenuWidgetTest_When_QuitIsPressed_Then_QuitIsRequested::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* widget = MainMenuTestCreateWidget(character);
	if (!TestNotNull(TEXT("Main menu widget"), widget))
		return false;

	auto numRequests = 0;
	widget->OnEntryRequested.AddLambda([&numRequests](EMainMenuEntry entry) { numRequests += entry == EMainMenuEntry::Quit ? 1 : 0; });
	// Also while busy: a search can take long.
	widget->SetStatus(EMainMenuStatus::Searching);
	widget->PressEntry(EMainMenuEntry::Quit);
	TestEqual(TEXT("Quit requests"), numRequests, 1);
	return true;
}

#endif
#endif
