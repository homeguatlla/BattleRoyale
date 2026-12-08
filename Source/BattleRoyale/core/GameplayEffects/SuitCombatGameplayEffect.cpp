#include "SuitCombatGameplayEffect.h"

#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

USuitCombatGameplayEffect::USuitCombatGameplayEffect()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;
	FSetByCallerFloat durationByCaller;
	durationByCaller.DataTag = FGameplayTag::RequestGameplayTag(TAG_DATA_SUIT_COMBAT_DURATION);
	DurationMagnitude = FGameplayEffectModifierMagnitude(durationByCaller);

	// A single instance per character: applying it again only restarts its duration.
	StackingType = EGameplayEffectStackingType::AggregateByTarget;
	StackLimitCount = 1;
	StackDurationRefreshPolicy = EGameplayEffectStackingDurationPolicy::RefreshOnSuccessfulApplication;
	StackExpirationPolicy = EGameplayEffectStackingExpirationPolicy::ClearEntireStack;

	auto* targetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TargetTags"));
	GEComponents.Add(targetTags);
	FInheritedTagContainer grantedTags;
	grantedTags.Added.AddTag(FGameplayTag::RequestGameplayTag(TAG_STATE_SUIT_COMBAT));
	targetTags->SetAndApplyTargetTagChanges(grantedTags);
}
