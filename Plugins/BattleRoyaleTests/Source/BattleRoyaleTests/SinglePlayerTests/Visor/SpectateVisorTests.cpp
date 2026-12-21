#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/IAnnouncementHUD.h"
#include "BattleRoyale/core/HUD/Visor/VisorDeathWidget.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Squad/SquadTestUtils.h"

// Level 3: while the dead player spectates a teammate, the death band shrinks and names the teammate.

namespace
{
	UVisorDeathWidget* SpectateVisorTestCreateDeathModule(const ACharacterBase* character)
	{
		auto* playerController = Cast<APlayerController>(character->GetController());
		auto* module = playerController ? CreateWidget<UVisorDeathWidget>(playerController, UVisorDeathWidget::StaticClass()) : nullptr;
		// Builds the widget tree, as when the visor draws it.
		if (module)
			module->TakeWidget();
		return module;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectateVisorTest_When_SpectatingAnnounced_Then_DeathBandShowsTargetName,
	"BattleRoyale.SinglePlayer.Visor.Spectate.When_SpectatingAnnounced_Then_DeathBandShowsTargetName",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectateVisorTest_When_SpectatingAnnounced_Then_DeathBandShowsTargetName::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = SpectateVisorTestCreateDeathModule(character);
	if (!TestNotNull(TEXT("Death module created"), module))
		return false;

	IAnnouncementHUD::Execute_OnAnnounceLocalDeath(module, FString());
	TestFalse(TEXT("Full band right after dying"), module->IsCompact());

	IAnnouncementHUD::Execute_OnAnnounceSpectating(module, TEXT("Bravo"));
	TestTrue(TEXT("Compact while spectating"), module->IsCompact());
	TestTrue(TEXT("Names the spectated teammate"), module->GetSpectatingText().Contains(TEXT("Bravo")));
	TestTrue(TEXT("Still shown"), module->GetVisibility() != ESlateVisibility::Collapsed && module->GetVisibility() != ESlateVisibility::Hidden);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectateVisorTest_When_DispatcherBroadcastsSpectating_Then_VisorDeathWidgetUpdated,
	"BattleRoyale.SinglePlayer.Visor.Spectate.When_DispatcherBroadcastsSpectating_Then_VisorDeathWidgetUpdated",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpectateVisorTest_When_DispatcherBroadcastsSpectating_Then_VisorDeathWidgetUpdated::RunTest(const FString& Parameters)
{
	// Needs UVisorDeathWidget in the announcements widget classes of the HUD Blueprint.
	SUIT_TEST_GET_CHARACTER(character);
	auto* eventDispatcher = SquadTestGetEventDispatcher(character);
	if (!TestNotNull(TEXT("Event dispatcher"), eventDispatcher))
		return false;

	eventDispatcher->OnPlayerDead.Broadcast();
	eventDispatcher->OnSpectatingChanged.Broadcast(TEXT("Bravo"));

	TArray<UUserWidget*> widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(character->GetWorld(), widgets, UVisorDeathWidget::StaticClass(), false);
	if (!TestTrue(TEXT("The HUD has a visor death module"), widgets.Num() > 0))
		return true;
	for (const auto* widget : widgets)
	{
		const auto* module = Cast<UVisorDeathWidget>(widget);
		if (TestNotNull(TEXT("Death module"), module))
			TestTrue(*FString::Printf(TEXT("%s names the teammate"), *module->GetName()), module->GetSpectatingText().Contains(TEXT("Bravo")));
	}
	return true;
}

#endif
#endif
