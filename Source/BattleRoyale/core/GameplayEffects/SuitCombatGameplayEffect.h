#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "SuitCombatGameplayEffect.generated.h"

/**
 * Keeps the suit in combat mode: grants State.Suit.Combat for a duration given by SetByCaller
 * (Data.Suit.CombatDuration). Applying it again refreshes the duration instead of stacking.
 * Applied by USuitComponent.
 */
UCLASS()
class BATTLEROYALE_API USuitCombatGameplayEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	USuitCombatGameplayEffect();
};
