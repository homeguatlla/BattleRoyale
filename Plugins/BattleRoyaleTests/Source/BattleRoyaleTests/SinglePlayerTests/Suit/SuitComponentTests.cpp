#include "CoreMinimal.h"
#include "SuitTestMocks.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Character/Components/CombatComponent.h"
#include "BattleRoyale/core/Character/Components/HurtComponent.h"
#include "BattleRoyale/core/Character/Components/SuitComponent.h"
#include "BattleRoyale/core/GameplayAbilitySystem/IAbilitySystemInterfaceBase.h"
#include "BattleRoyale/core/Utils/EventDispatcher.h"
#include "BattleRoyaleTests/TestUtils.h"
#include "BattleRoyaleTests/SinglePlayerTests/Abilities/WeaponMock.h"
#include "Kismet/GameplayStatics.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

// Level 2: combat, hurt and suit components on the SampleTest map with the player character
// (standalone: the player is the server and the local player at once).

#include "SuitTestUtils.h"

// Combat component

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_TriggerPulledServer_Then_OnTriggerPulledBroadcast,
	"BattleRoyale.SinglePlayer.Suit.CombatComponent.When_TriggerPulledServer_Then_OnTriggerPulledBroadcast",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_TriggerPulledServer_Then_OnTriggerPulledBroadcast::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	auto numPulled = 0;
	combatComponent->OnTriggerPulled.AddLambda([&numPulled]() { ++numPulled; });
	combatComponent->NotifyTriggerPulledServer();

	TestEqual(TEXT("OnTriggerPulled broadcast once"), numPulled, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_TriggerReleasedServer_Then_OnTriggerReleasedBroadcast,
	"BattleRoyale.SinglePlayer.Suit.CombatComponent.When_TriggerReleasedServer_Then_OnTriggerReleasedBroadcast",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_TriggerReleasedServer_Then_OnTriggerReleasedBroadcast::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	auto numReleased = 0;
	combatComponent->OnTriggerReleased.AddLambda([&numReleased]() { ++numReleased; });
	combatComponent->NotifyTriggerReleasedServer();

	TestEqual(TEXT("OnTriggerReleased broadcast once"), numReleased, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_ShootAbilityActivated_Then_TriggerPulledNotified,
	"BattleRoyale.SinglePlayer.Suit.CombatComponent.When_ShootAbilityActivated_Then_TriggerPulledNotified",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_ShootAbilityActivated_Then_TriggerPulledNotified::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	auto* weapon = NewObject<AWeaponMock>();
	weapon->Initialize(EPickupObjectState::Dropped, 10);
	character->GetInventoryComponent()->PickupObjectServer(weapon);
	if (!TestTrue(TEXT("Can shoot"), character->CanShoot()))
		return false;

	auto numPulled = 0;
	combatComponent->OnTriggerPulled.AddLambda([&numPulled]() { ++numPulled; });
	character->GetAbilitySystemComponentBase()->SendGameplayEvent(
		FGameplayTag::RequestGameplayTag(TAG_EVENT_INPUT_START_FIRING), character, false);

	TestEqual(TEXT("The shoot ability notified the trigger on the server"), numPulled, 1);
	return true;
}

// Hurt component

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_DamageEffectApplied_Then_OnDamagedBroadcast,
	"BattleRoyale.SinglePlayer.Suit.HurtComponent.When_DamageEffectApplied_Then_OnDamagedBroadcast",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_DamageEffectApplied_Then_OnDamagedBroadcast::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	auto numDamaged = 0;
	auto damageAmount = 0.0f;
	hurtComponent->OnDamaged.AddLambda([&numDamaged, &damageAmount](float amount, AActor* instigator)
	{
		++numDamaged;
		damageAmount = amount;
	});
	SuitTestApplyEffect(character, UDamageEffectMock::StaticClass());

	TestEqual(TEXT("OnDamaged broadcast once"), numDamaged, 1);
	TestEqual(TEXT("With the health lost"), damageAmount, 10.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_HealEffectApplied_Then_OnDamagedNotBroadcast,
	"BattleRoyale.SinglePlayer.Suit.HurtComponent.When_HealEffectApplied_Then_OnDamagedNotBroadcast",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_HealEffectApplied_Then_OnDamagedNotBroadcast::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	auto numDamaged = 0;
	hurtComponent->OnDamaged.AddLambda([&numDamaged](float amount, AActor* instigator) { ++numDamaged; });
	// Hurt first so the heal really changes the health.
	SuitTestApplyEffect(character, UDamageEffectMock::StaticClass());
	SuitTestApplyEffect(character, UHealEffectMock::StaticClass());

	TestEqual(TEXT("Only the damage was broadcast"), numDamaged, 1);
	return true;
}

// Suit component

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_Spawned_Then_Normal,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_Spawned_Then_Normal",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_Spawned_Then_Normal::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	TestEqual(TEXT("Normal mode"), suitComponent->GetSuitMode(), ESuitMode::Normal);
	TestFalse(TEXT("No combat tag"), SuitTestHasCombatTag(character));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_TriggerPulled_Then_Combat,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_TriggerPulled_Then_Combat",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_TriggerPulled_Then_Combat::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	combatComponent->NotifyTriggerPulledServer();

	TestTrue(TEXT("Combat tag granted"), SuitTestHasCombatTag(character));
	TestEqual(TEXT("Combat mode"), suitComponent->GetSuitMode(), ESuitMode::Combat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_Damaged_Then_Combat,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_Damaged_Then_Combat",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_Damaged_Then_Combat::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	SuitTestApplyEffect(character, UDamageEffectMock::StaticClass());

	TestTrue(TEXT("Combat tag granted"), SuitTestHasCombatTag(character));
	TestEqual(TEXT("Combat mode"), suitComponent->GetSuitMode(), ESuitMode::Combat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_Healed_Then_StaysNormal,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_Healed_Then_StaysNormal",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_Healed_Then_StaysNormal::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	SuitTestApplyEffect(character, UHealEffectMock::StaticClass());

	TestEqual(TEXT("Healing doesn't start a combat"), suitComponent->GetSuitMode(), ESuitMode::Normal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_EntersCombat_Then_OnSuitModeChangedBroadcastOnce,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_EntersCombat_Then_OnSuitModeChangedBroadcastOnce",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_EntersCombat_Then_OnSuitModeChangedBroadcastOnce::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	auto numChanges = 0;
	auto lastMode = ESuitMode::Normal;
	suitComponent->OnSuitModeChanged.AddLambda([&numChanges, &lastMode](ESuitMode mode)
	{
		++numChanges;
		lastMode = mode;
	});
	combatComponent->NotifyTriggerPulledServer();

	TestEqual(TEXT("Broadcast once"), numChanges, 1);
	TestEqual(TEXT("With combat mode"), lastMode, ESuitMode::Combat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_CombatRefreshed_Then_NoExtraBroadcast,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_CombatRefreshed_Then_NoExtraBroadcast",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_CombatRefreshed_Then_NoExtraBroadcast::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	auto numChanges = 0;
	suitComponent->OnSuitModeChanged.AddLambda([&numChanges](ESuitMode mode) { ++numChanges; });
	combatComponent->NotifyTriggerPulledServer();
	combatComponent->NotifyTriggerReleasedServer();
	SuitTestApplyEffect(character, UDamageEffectMock::StaticClass());
	combatComponent->NotifyTriggerPulledServer();

	TestEqual(TEXT("Staying in combat doesn't broadcast again"), numChanges, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_LocalPlayerEntersCombat_Then_EventDispatcherNotified,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_LocalPlayerEntersCombat_Then_EventDispatcherNotified",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_LocalPlayerEntersCombat_Then_EventDispatcherNotified::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	auto* gameInstance = Cast<UBattleRoyaleGameInstance>(character->GetGameInstance());
	if (!TestNotNull(TEXT("Game instance"), gameInstance))
		return false;
	auto* listener = NewObject<USuitModeListenerMock>();
	gameInstance->GetEventDispatcher()->OnSuitModeChanged.AddDynamic(listener, &USuitModeListenerMock::OnSuitModeChanged);

	combatComponent->NotifyTriggerPulledServer();

	gameInstance->GetEventDispatcher()->OnSuitModeChanged.RemoveDynamic(listener, &USuitModeListenerMock::OnSuitModeChanged);
	TestEqual(TEXT("The HUD event was broadcast once"), listener->NumChanges, 1);
	TestEqual(TEXT("With combat mode"), listener->LastMode, ESuitMode::Combat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_Dead_Then_Normal,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_Dead_Then_Normal",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_Dead_Then_Normal::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	combatComponent->NotifyTriggerPulledServer();
	character->DieServer();

	TestFalse(TEXT("Combat tag removed (the ability system outlives the character)"), SuitTestHasCombatTag(character));
	TestEqual(TEXT("Normal mode"), suitComponent->GetSuitMode(), ESuitMode::Normal);
	return true;
}

// Suit component over time (latent: the world ticks between commands)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_HoldTimeExpires_Then_Normal,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_HoldTimeExpires_Then_Normal",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_HoldTimeExpires_Then_Normal::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	suitComponent->CombatHoldTime = 0.2f;
	combatComponent->NotifyTriggerPulledServer();
	TestEqual(TEXT("Combat right after pulling the trigger"), suitComponent->GetSuitMode(), ESuitMode::Combat);

	auto weakCharacter = MakeWeakObjectPtr(character);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakCharacter]()
	{
		if (TestTrue(TEXT("Character still valid"), weakCharacter.IsValid()))
		{
			TestFalse(TEXT("Combat tag expired"), SuitTestHasCombatTag(weakCharacter.Get()));
			TestEqual(TEXT("Back to normal"), weakCharacter->GetSuitComponent()->GetSuitMode(), ESuitMode::Normal);
		}
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSuitComponentTest_When_TriggerReleased_Then_HoldTimeRestarts,
	"BattleRoyale.SinglePlayer.Suit.SuitComponent.When_TriggerReleased_Then_HoldTimeRestarts",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSuitComponentTest_When_TriggerReleased_Then_HoldTimeRestarts::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);

	// A long burst: pulled at 0, released at 0.3, hold time 0.5. Still combat at 0.6 (0.3 after the release),
	// normal at 1.0 (0.7 after the release).
	suitComponent->CombatHoldTime = 0.5f;
	combatComponent->NotifyTriggerPulledServer();

	auto weakCharacter = MakeWeakObjectPtr(character);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([weakCharacter]()
	{
		if (weakCharacter.IsValid())
		{
			SuitTestGetCombatComponent(weakCharacter.Get())->NotifyTriggerReleasedServer();
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakCharacter]()
	{
		if (TestTrue(TEXT("Character still valid"), weakCharacter.IsValid()))
		{
			TestEqual(TEXT("Still combat: the countdown restarted on release"),
				weakCharacter->GetSuitComponent()->GetSuitMode(), ESuitMode::Combat);
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.4f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakCharacter]()
	{
		if (TestTrue(TEXT("Character still valid"), weakCharacter.IsValid()))
		{
			TestEqual(TEXT("Normal once the hold time after the release passed"),
				weakCharacter->GetSuitComponent()->GetSuitMode(), ESuitMode::Normal);
		}
		return true;
	}));
	return true;
}

#endif
#endif
