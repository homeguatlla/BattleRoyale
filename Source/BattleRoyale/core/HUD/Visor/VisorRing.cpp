#include "VisorRing.h"

#include "Rendering/DrawElements.h"
#include "Rendering/RenderingCommon.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	// Segments of a full circle; an arc uses its share of them (at least 2).
	constexpr int32 VISOR_RING_SEGMENTS = 64;
}

class SVisorRing : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SVisorRing) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& args) {}

	struct FStyle
	{
		float percent = 1.0f;
		float diameter = 56.0f;
		float thickness = 3.0f;
		FLinearColor arcColor = FLinearColor::White;
		FLinearColor trackColor = FLinearColor::Transparent;
		float sweepPercent = 0.0f;
		FLinearColor sweepColor = FLinearColor::Transparent;
	};

	void SetStyle(const FStyle& style)
	{
		const bool isSizeChanged = style.diameter != mStyle.diameter;
		mStyle = style;
		mStyle.percent = FMath::Clamp(mStyle.percent, 0.0f, 1.0f);
		mStyle.sweepPercent = FMath::Clamp(mStyle.sweepPercent, 0.0f, 1.0f);
		Invalidate(isSizeChanged ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);
	}

	virtual int32 OnPaint(const FPaintArgs& args, const FGeometry& allottedGeometry, const FSlateRect& cullingRect,
		FSlateWindowElementList& outDrawElements, int32 layerId, const FWidgetStyle& widgetStyle, bool parentEnabled) const override
	{
		const FVector2f size(allottedGeometry.GetLocalSize());
		const FVector2f center = size * 0.5f;
		const float outerRadius = FMath::Min(size.X, size.Y) * 0.5f;
		const float radius = FMath::Max(0.0f, outerRadius - mStyle.thickness * 0.5f);
		const FLinearColor tint = widgetStyle.GetColorAndOpacityTint();

		if (mStyle.sweepPercent > 0.0f)
		{
			// Under the ring, reaching its middle so no gap shows between both.
			DrawSweep(allottedGeometry, outDrawElements, layerId, center, radius, mStyle.sweepPercent, mStyle.sweepColor * tint);
		}
		DrawArc(allottedGeometry, outDrawElements, layerId + 1, center, radius, 0.0f, 1.0f, mStyle.trackColor * tint);
		if (mStyle.percent > 0.0f)
		{
			DrawArc(allottedGeometry, outDrawElements, layerId + 2, center, radius, 0.0f, mStyle.percent, mStyle.arcColor * tint);
		}
		return layerId + 2;
	}

protected:
	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D(mStyle.diameter);
	}

private:
	static FVector2f PointOnCircle(const FVector2f& center, float radius, float turn)
	{
		// Clockwise from the top.
		const float angle = 2.0f * PI * turn - HALF_PI;
		return center + FVector2f(FMath::Cos(angle), FMath::Sin(angle)) * radius;
	}

	void DrawArc(const FGeometry& geometry, FSlateWindowElementList& outDrawElements, int32 layerId,
		const FVector2f& center, float radius, float startTurn, float turns, const FLinearColor& color) const
	{
		const int32 numSegments = FMath::Max(2, FMath::CeilToInt(VISOR_RING_SEGMENTS * turns));
		TArray<FVector2f> points;
		points.Reserve(numSegments + 1);
		for (int32 i = 0; i <= numSegments; ++i)
		{
			points.Add(PointOnCircle(center, radius, startTurn + turns * i / numSegments));
		}
		FSlateDrawElement::MakeLines(outDrawElements, layerId, geometry.ToPaintGeometry(), points,
			ESlateDrawEffect::None, color, true, mStyle.thickness);
	}

	// Filled sector covering the last `turns` of the circle (from 1 - turns to the top), as a triangle fan.
	void DrawSweep(const FGeometry& geometry, FSlateWindowElementList& outDrawElements, int32 layerId,
		const FVector2f& center, float radius, float turns, const FLinearColor& color) const
	{
		const FSlateBrush* whiteBrush = FCoreStyle::Get().GetBrush(TEXT("GenericWhiteBox"));
		if (!whiteBrush)
		{
			return;
		}
		const FSlateResourceHandle handle = whiteBrush->GetRenderingResource();
		const FSlateShaderResourceProxy* proxy = handle.GetResourceProxy();
		const FVector2f uv = proxy ? proxy->StartUV + proxy->SizeUV * 0.5f : FVector2f(0.5f, 0.5f);

		const FSlateRenderTransform& transform = geometry.GetAccumulatedRenderTransform();
		const FColor vertexColor = color.ToFColor(true);
		const int32 numSegments = FMath::Max(1, FMath::CeilToInt(VISOR_RING_SEGMENTS * turns));

		TArray<FSlateVertex> vertices;
		vertices.Reserve(numSegments + 2);
		vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(transform, center, uv, vertexColor));
		for (int32 i = 0; i <= numSegments; ++i)
		{
			const FVector2f point = PointOnCircle(center, radius, 1.0f - turns + turns * i / numSegments);
			vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(transform, point, uv, vertexColor));
		}

		TArray<SlateIndex> indices;
		indices.Reserve(numSegments * 3);
		for (int32 i = 1; i <= numSegments; ++i)
		{
			indices.Add(0);
			indices.Add(i);
			indices.Add(i + 1);
		}

		FSlateDrawElement::MakeCustomVerts(outDrawElements, layerId, handle, vertices, indices, nullptr, 0, 0);
	}

	FStyle mStyle;
};

TSharedRef<SWidget> UVisorRing::RebuildWidget()
{
	mSlateRing = SNew(SVisorRing);
	return mSlateRing.ToSharedRef();
}

void UVisorRing::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (mSlateRing.IsValid())
	{
		SVisorRing::FStyle style;
		style.percent = mPercent;
		style.diameter = mDiameter;
		style.thickness = mThickness;
		style.arcColor = mArcColor;
		style.trackColor = mTrackColor;
		style.sweepPercent = mSweepPercent;
		style.sweepColor = mSweepColor;
		mSlateRing->SetStyle(style);
	}
}

void UVisorRing::ReleaseSlateResources(bool releaseChildren)
{
	Super::ReleaseSlateResources(releaseChildren);
	mSlateRing.Reset();
}

void UVisorRing::SetPercent(float percent)
{
	mPercent = percent;
	SynchronizeProperties();
}

void UVisorRing::SetArcColor(const FLinearColor& color)
{
	mArcColor = color;
	SynchronizeProperties();
}

void UVisorRing::SetTrackColor(const FLinearColor& color)
{
	mTrackColor = color;
	SynchronizeProperties();
}

void UVisorRing::SetDiameter(float diameter)
{
	mDiameter = diameter;
	SynchronizeProperties();
}

void UVisorRing::SetThickness(float thickness)
{
	mThickness = thickness;
	SynchronizeProperties();
}

void UVisorRing::SetSweepPercent(float percent)
{
	mSweepPercent = percent;
	SynchronizeProperties();
}

void UVisorRing::SetSweepColor(const FLinearColor& color)
{
	mSweepColor = color;
	SynchronizeProperties();
}
