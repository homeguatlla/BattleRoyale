#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "VisorBoxMarks.generated.h"

class SVisorBoxMarks;

/**
 * Corner marks of a 3D box drawn by code: at each of the 8 projected box corners, a short stroke along
 * each of its 3 edges. Points are in the widget's UV (0..1), in UGameplayBlueprintFunctionLibrary::
 * GetPickupBoxCorners order (corners sharing an edge differ in one index bit). Stretch it over the visor.
 */
UCLASS()
class BATTLEROYALE_API UVisorBoxMarks : public UWidget
{
	GENERATED_BODY()

public:
	// 8 points, or none to draw nothing. visibleEdges: per corner, bit b set when the stroke towards
	// corner (index ^ (1 << b)) is drawn (UGameplayBlueprintFunctionLibrary::GetPickupBoxVisibleEdges);
	// empty draws them all.
	void SetPoints(const TArray<FVector2D>& points, const TArray<uint8>& visibleEdges);
	void SetColor(const FLinearColor& color);

	virtual void ReleaseSlateResources(bool releaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;

private:
	TArray<FVector2D> mPoints;
	TArray<uint8> mVisibleEdges;
	FLinearColor mColor = FLinearColor::White;

	TSharedPtr<SVisorBoxMarks> mSlateMarks;
};
