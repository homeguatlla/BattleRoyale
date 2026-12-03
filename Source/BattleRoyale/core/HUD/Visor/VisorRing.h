#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "VisorRing.generated.h"

class SVisorRing;

/**
 * Ring drawn by code (no material): a dim full track plus an arc that fills clockwise from the top
 * according to Percent. Optionally a filled sweep sector inside it, covering the last SweepPercent of the
 * turn (it retreats clockwise as SweepPercent drops), like a clock hand. Used for the skill cooldowns.
 */
UCLASS()
class BATTLEROYALE_API UVisorRing : public UWidget
{
	GENERATED_BODY()

public:
	void SetPercent(float percent);
	void SetArcColor(const FLinearColor& color);
	void SetTrackColor(const FLinearColor& color);
	void SetDiameter(float diameter);
	void SetThickness(float thickness);
	// 0 hides the sweep.
	void SetSweepPercent(float percent);
	void SetSweepColor(const FLinearColor& color);

	virtual void ReleaseSlateResources(bool releaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;

private:
	float mPercent = 1.0f;
	float mDiameter = 56.0f;
	float mThickness = 3.0f;
	FLinearColor mArcColor = FLinearColor::White;
	FLinearColor mTrackColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.2f);
	float mSweepPercent = 0.0f;
	FLinearColor mSweepColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.55f);

	TSharedPtr<SVisorRing> mSlateRing;
};
