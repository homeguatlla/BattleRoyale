#pragma once

#include "CoreMinimal.h"
#include "SuitMode.generated.h"

// Mode of the suit the character wears, decided by USuitComponent. Normal is exploration.
UENUM(BlueprintType)
enum class ESuitMode : uint8
{
	Normal,
	Combat
};
