#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "VisorDissolve.generated.h"

class SVisorDissolve;

/**
 * Hologram dissolve drawn by code over a panel: a scan line goes down from the top and what is above it
 * is covered by the panel fill with scanlines, as if the visor stopped drawing it. Progress 0..1 is how
 * far down the scan line is. Used to drop an inventory item.
 */
UCLASS()
class BATTLEROYALE_API UVisorDissolve : public UWidget
{
	GENERATED_BODY()

public:
	void SetProgress(float progress);
	// lineColour: scan line and scanlines. coverColour: what hides the dissolved part (the panel fill).
	void SetColours(const FLinearColor& lineColour, const FLinearColor& coverColour);
	float GetProgress() const { return mProgress; }

	virtual void ReleaseSlateResources(bool releaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;

private:
	float mProgress = 0.0f;
	FLinearColor mLineColour = FLinearColor::Red;
	FLinearColor mCoverColour = FLinearColor::Black;

	TSharedPtr<SVisorDissolve> mSlateDissolve;
};
