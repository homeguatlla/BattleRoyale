#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "BattleRoyale/core/HUD/Visor/VisorModuleWidget.h"
#include "SuitTestMocks.generated.h"

// Instant effect that removes 10 health.
UCLASS()
class BATTLEROYALETESTS_API UDamageEffectMock : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UDamageEffectMock();
};

// Instant effect that adds 10 health.
UCLASS()
class BATTLEROYALETESTS_API UHealEffectMock : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UHealEffectMock();
};

// Counts the suit mode changes broadcast by the EventDispatcher (dynamic delegate, needs a UFUNCTION).
UCLASS()
class BATTLEROYALETESTS_API USuitModeListenerMock : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void OnSuitModeChanged(ESuitMode suitMode);

	int32 NumChanges = 0;
	ESuitMode LastMode = ESuitMode::Normal;
};

// Visor module that counts its repaints.
UCLASS()
class BATTLEROYALETESTS_API USuitModeModuleMock : public UVisorModuleWidget
{
	GENERATED_BODY()

public:
	int32 NumRepaints = 0;

protected:
	virtual void ApplyModeColours() override { ++NumRepaints; }
};
