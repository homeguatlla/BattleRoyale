#pragma once

#include "CoreMinimal.h"

// Confirms an action only after its button is held for Duration seconds (dropping an inventory item).
struct BATTLEROYALE_API FHoldToConfirm
{
	float Duration = 1.0f;

	void Press();
	void Release();
	// Advances the hold. True only on the update that reaches Duration.
	bool Update(float deltaTime);

	bool IsHolding() const { return mIsHolding; }
	// 0..1 of Duration.
	float GetProgress() const;

private:
	bool mIsHolding = false;
	bool mIsConfirmed = false;
	float mHeldTime = 0.0f;
};
