#include "HoldToConfirm.h"

void FHoldToConfirm::Press()
{
	mIsHolding = true;
	mIsConfirmed = false;
	mHeldTime = 0.0f;
}

void FHoldToConfirm::Release()
{
	mIsHolding = false;
	mIsConfirmed = false;
	mHeldTime = 0.0f;
}

bool FHoldToConfirm::Update(float deltaTime)
{
	if (!mIsHolding || mIsConfirmed)
		return false;

	mHeldTime = FMath::Min(mHeldTime + deltaTime, Duration);
	// Tiny margin so a hold split in float steps (0.5 + 0.5) still reaches the duration.
	if (mHeldTime < Duration - KINDA_SMALL_NUMBER)
		return false;

	mIsConfirmed = true;
	return true;
}

float FHoldToConfirm::GetProgress() const
{
	return Duration > 0.0f ? FMath::Clamp(mHeldTime / Duration, 0.0f, 1.0f) : 0.0f;
}
