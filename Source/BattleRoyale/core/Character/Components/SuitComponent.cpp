#include "SuitComponent.h"

#include "AbilitySystemComponent.h"
#include "CombatComponent.h"
#include "HurtComponent.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/GameplayEffects/SuitCombatGameplayEffect.h"
#include "BattleRoyale/core/Utils/EventDispatcher.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "BattleRoyale/core/Utils/UtilsLibrary.h"

USuitComponent::USuitComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USuitComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	// The ability system outlives this character: stop listening to it.
	if (auto* abilitySystemComponent = mAbilitySystemComponent.Get())
	{
		abilitySystemComponent->RegisterGameplayTagEvent(FGameplayTag::RequestGameplayTag(TAG_STATE_SUIT_COMBAT), EGameplayTagEventType::NewOrRemoved)
			.Remove(mCombatTagHandle);
	}
	mAbilitySystemComponent.Reset();
	mCombatTagHandle.Reset();
	Super::EndPlay(endPlayReason);
}

void USuitComponent::InitializeGAS()
{
	auto* abilitySystemComponent = utils::UtilsLibrary::GetAbilitySystemComponent(GetOwner());
	// Same ability system: already listening (InitializeGAS may run more than once).
	if (!abilitySystemComponent || mAbilitySystemComponent.Get() == abilitySystemComponent)
		return;
	mAbilitySystemComponent = abilitySystemComponent;
	mCombatTagHandle = abilitySystemComponent->RegisterGameplayTagEvent(FGameplayTag::RequestGameplayTag(TAG_STATE_SUIT_COMBAT), EGameplayTagEventType::NewOrRemoved)
		.AddWeakLambda(this, [this](const FGameplayTag tag, int32 count) { RefreshSuitMode(); });
	if (GetOwner()->HasAuthority())
		ListenToCombatEventsServer();
	RefreshSuitMode();
}

void USuitComponent::ListenToCombatEventsServer()
{
	const auto* character = Cast<ACharacterBase>(GetOwner());
	if (!character)
		return;

	if (auto* combatComponent = Cast<UCombatComponent>(character->GetGunComponent().GetObject()))
	{
		combatComponent->OnTriggerPulled.AddWeakLambda(this, [this]() { EnterCombatServer(); });
		// Restarting the countdown on release keeps a long burst in combat.
		combatComponent->OnTriggerReleased.AddWeakLambda(this, [this]() { EnterCombatServer(); });
	}
	// Hurt doesn't report damage until the starting attributes are set: they don't start a combat.
	if (auto* hurtComponent = character->GetHurtComponent())
	{
		hurtComponent->OnDamaged.AddWeakLambda(this, [this](float amount, AActor* instigator) { EnterCombatServer(); });
	}
}

void USuitComponent::OnDeadServer()
{
	if (auto* abilitySystemComponent = mAbilitySystemComponent.Get())
	{
		abilitySystemComponent->RemoveActiveGameplayEffectBySourceEffect(USuitCombatGameplayEffect::StaticClass(), nullptr);
	}
}

void USuitComponent::EnterCombatServer() const
{
	auto* abilitySystemComponent = mAbilitySystemComponent.Get();
	if (!abilitySystemComponent || !GetOwner()->HasAuthority())
		return;

	const auto spec = abilitySystemComponent->MakeOutgoingSpec(
		USuitCombatGameplayEffect::StaticClass(), 1.0f, abilitySystemComponent->MakeEffectContext());
	if (!spec.IsValid())
		return;
	spec.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(TAG_DATA_SUIT_COMBAT_DURATION), CombatHoldTime);
	// Already in combat: the stacking policy only restarts the duration.
	abilitySystemComponent->ApplyGameplayEffectSpecToSelf(*spec.Data);
}

void USuitComponent::RefreshSuitMode()
{
	const auto* abilitySystemComponent = mAbilitySystemComponent.Get();
	if (!abilitySystemComponent)
		return;
	
	FGameplayTagContainer ownedTags;
	abilitySystemComponent->GetOwnedGameplayTags(ownedTags);
	const auto suitMode = UGameplayBlueprintFunctionLibrary::ResolveSuitMode(ownedTags);
	if (suitMode == mSuitMode)
		return;
	
	mSuitMode = suitMode;
	OnSuitModeChanged.Broadcast(suitMode);

	const auto* pawn = Cast<APawn>(GetOwner());
	if (pawn && pawn->IsLocallyControlled())
	{
		if (auto* gameInstance = Cast<UBattleRoyaleGameInstance>(pawn->GetGameInstance()))
		{
			gameInstance->GetEventDispatcher()->OnSuitModeChanged.Broadcast(suitMode);
		}
	}
}
