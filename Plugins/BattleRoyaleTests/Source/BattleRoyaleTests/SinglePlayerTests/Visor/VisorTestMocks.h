#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/Visor/VisorModuleWidget.h"
#include "VisorTestMocks.generated.h"

// Visor module that is secondary in combat, with a short flash so the tests run fast.
UCLASS()
class BATTLEROYALETESTS_API UVisorSecondaryModuleMock : public UVisorModuleWidget
{
	GENERATED_BODY()

public:
	UVisorSecondaryModuleMock(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
	{
		CombatVisibility = EVisorCombatVisibility::Secondary;
		FlashDuration = 0.5f;
	}
};
