#include "VisorBoxMarks.h"

#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	constexpr int32 BOX_MARKS_NUM_CORNERS = 8;
	// Each stroke covers this share of its edge, within the length limits (visor units).
	constexpr float BOX_MARKS_EDGE_SHARE = 0.2f;
	constexpr float BOX_MARKS_MIN_LENGTH = 6.0f;
	constexpr float BOX_MARKS_MAX_LENGTH = 26.0f;
	constexpr float BOX_MARKS_THICKNESS = 2.0f;
}

class SVisorBoxMarks : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SVisorBoxMarks) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& args) {}

	void SetMarks(const TArray<FVector2D>& points, const TArray<uint8>& visibleEdges, const FLinearColor& color)
	{
		mPoints = points;
		mVisibleEdges = visibleEdges;
		mColor = color;
		Invalidate(EInvalidateWidgetReason::Paint);
	}

	virtual int32 OnPaint(const FPaintArgs& args, const FGeometry& allottedGeometry, const FSlateRect& cullingRect,
		FSlateWindowElementList& outDrawElements, int32 layerId, const FWidgetStyle& widgetStyle, bool parentEnabled) const override
	{
		if (mPoints.Num() != BOX_MARKS_NUM_CORNERS)
			return layerId;

		const auto areAllEdgesVisible = mVisibleEdges.Num() != BOX_MARKS_NUM_CORNERS;
		const auto size = FVector2f(allottedGeometry.GetLocalSize());
		const auto color = mColor * widgetStyle.GetColorAndOpacityTint();
		for (auto corner = 0; corner < BOX_MARKS_NUM_CORNERS; ++corner)
		{
			const auto start = FVector2f(mPoints[corner]) * size;
			for (auto axisBit = 1; axisBit < BOX_MARKS_NUM_CORNERS; axisBit <<= 1)
			{
				if (!areAllEdgesVisible && !(mVisibleEdges[corner] & axisBit))
					continue;
				// Towards the corner at the other end of this edge.
				const auto edge = FVector2f(mPoints[corner ^ axisBit]) * size - start;
				const auto edgeLength = edge.Size();
				if (edgeLength <= KINDA_SMALL_NUMBER)
					continue;
				const auto length = FMath::Min(FMath::Clamp(edgeLength * BOX_MARKS_EDGE_SHARE, BOX_MARKS_MIN_LENGTH, BOX_MARKS_MAX_LENGTH), edgeLength * 0.5f);
				const TArray<FVector2f> stroke = { start, start + edge / edgeLength * length };
				FSlateDrawElement::MakeLines(outDrawElements, layerId, allottedGeometry.ToPaintGeometry(), stroke,
					ESlateDrawEffect::None, color, true, BOX_MARKS_THICKNESS);
			}
		}
		return layerId;
	}

protected:
	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D::ZeroVector;
	}

private:
	TArray<FVector2D> mPoints;
	TArray<uint8> mVisibleEdges;
	FLinearColor mColor = FLinearColor::White;
};

void UVisorBoxMarks::SetPoints(const TArray<FVector2D>& points, const TArray<uint8>& visibleEdges)
{
	mPoints = points;
	mVisibleEdges = visibleEdges;
	SynchronizeProperties();
}

void UVisorBoxMarks::SetColor(const FLinearColor& color)
{
	mColor = color;
	SynchronizeProperties();
}

void UVisorBoxMarks::ReleaseSlateResources(bool releaseChildren)
{
	Super::ReleaseSlateResources(releaseChildren);
	mSlateMarks.Reset();
}

TSharedRef<SWidget> UVisorBoxMarks::RebuildWidget()
{
	mSlateMarks = SNew(SVisorBoxMarks);
	return mSlateMarks.ToSharedRef();
}

void UVisorBoxMarks::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (mSlateMarks.IsValid())
		mSlateMarks->SetMarks(mPoints, mVisibleEdges, mColor);
}
