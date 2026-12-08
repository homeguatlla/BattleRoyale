#include "SuitTestMocks.h"

#include "BattleRoyale/core/Attributes/AttributeSetHealth.h"

namespace
{
	FGameplayModifierInfo SuitTestMakeHealthModifier(float amount)
	{
		FGameplayModifierInfo modifier;
		modifier.Attribute = UAttributeSetHealth::GetHealthAttribute();
		modifier.ModifierOp = EGameplayModOp::Additive;
		modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(amount));
		return modifier;
	}
}

UDamageEffectMock::UDamageEffectMock()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(SuitTestMakeHealthModifier(-10.0f));
}

UHealEffectMock::UHealEffectMock()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	Modifiers.Add(SuitTestMakeHealthModifier(10.0f));
}

void USuitModeListenerMock::OnSuitModeChanged(ESuitMode suitMode)
{
	++NumChanges;
	LastMode = suitMode;
}
