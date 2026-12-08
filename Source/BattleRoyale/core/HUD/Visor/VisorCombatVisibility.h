#pragma once

#include "CoreMinimal.h"
#include "VisorCombatVisibility.generated.h"

// How much a visor module shows in combat mode: in combat the visor keeps the screen clear.
UENUM(BlueprintType)
enum class EVisorCombatVisibility : uint8
{
	// Always fully visible (health, weapon, pickup prompt, skills).
	Essential,
	// Faded; back to full for a moment when it has news (match state, kill feed).
	Secondary,
	// Not drawn (ping, kill banner).
	Hidden
};
