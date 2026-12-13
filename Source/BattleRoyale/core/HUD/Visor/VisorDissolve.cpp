#include "VisorDissolve.h"

#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	// Scanlines over the dissolved part (visor units).
	constexpr float DISSOLVE_SCANLINE_SPACING = 4.0f;
	constexpr float DISSOLVE_SCANLINE_ALPHA = 0.35f;
	constexpr float DISSOLVE_LINE_THICKNESS = 2.0f;
	// Soft band around the scan line.
	constexpr float DISSOLVE_GLOW_THICKNESS = 8.0f;
	constexpr float DISSOLVE_GLOW_ALPHA = 0.3f;
	// Corner inset so the lines stay inside the rounded panel.
	constexpr float DISSOLVE_INSET = 3.0f;
}

class SVisorDissolve : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SVisorDissolve) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& args) {}

	void SetDissolve(float progress, const FLinearColor& lineColour, const FLinearColor& coverColour)
	{
		mProgress = progress;
		mLineColour = lineColour;
		mCoverColour = coverColour;
		Invalidate(EInvalidateWidgetReason::Paint);
	}

	virtual int32 OnPaint(const FPaintArgs& args, const FGeometry& allottedGeometry, const FSlateRect& cullingRect,
		FSlateWindowElementList& outDrawElements, int32 layerId, const FWidgetStyle& widgetStyle, bool parentEnabled) const override
	{
		if (mProgress <= 0.0f)
			return layerId;

		const auto size = FVector2f(allottedGeometry.GetLocalSize());
		const auto tint = widgetStyle.GetColorAndOpacityTint();
		const auto cut = FMath::Clamp(mProgress, 0.0f, 1.0f) * size.Y;
		const auto* whiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));

		// What the scan line has passed is no longer drawn: covered by the panel fill.
		FSlateDrawElement::MakeBox(outDrawElements, layerId,
			allottedGeometry.ToPaintGeometry(FVector2f(size.X - 2.0f * DISSOLVE_INSET, FMath::Max(cut - DISSOLVE_INSET, 0.0f)),
				FSlateLayoutTransform(FVector2f(DISSOLVE_INSET, DISSOLVE_INSET))),
			whiteBrush, ESlateDrawEffect::None, mCoverColour * tint);

		const auto left = DISSOLVE_INSET;
		const auto right = size.X - DISSOLVE_INSET;
		const auto scanlineColour = FLinearColor(mLineColour.R, mLineColour.G, mLineColour.B, mLineColour.A * DISSOLVE_SCANLINE_ALPHA) * tint;
		for (auto y = DISSOLVE_INSET + DISSOLVE_SCANLINE_SPACING; y < cut; y += DISSOLVE_SCANLINE_SPACING)
		{
			const TArray<FVector2f> scanline = { FVector2f(left, y), FVector2f(right, y) };
			FSlateDrawElement::MakeLines(outDrawElements, layerId + 1, allottedGeometry.ToPaintGeometry(), scanline,
				ESlateDrawEffect::None, scanlineColour, true, 1.0f);
		}

		// The scan line itself, with a soft band.
		const TArray<FVector2f> line = { FVector2f(left, cut), FVector2f(right, cut) };
		const auto glowColour = FLinearColor(mLineColour.R, mLineColour.G, mLineColour.B, mLineColour.A * DISSOLVE_GLOW_ALPHA) * tint;
		FSlateDrawElement::MakeLines(outDrawElements, layerId + 1, allottedGeometry.ToPaintGeometry(), line,
			ESlateDrawEffect::None, glowColour, true, DISSOLVE_GLOW_THICKNESS);
		FSlateDrawElement::MakeLines(outDrawElements, layerId + 2, allottedGeometry.ToPaintGeometry(), line,
			ESlateDrawEffect::None, mLineColour * tint, true, DISSOLVE_LINE_THICKNESS);
		return layerId + 2;
	}

protected:
	virtual FVector2D ComputeDesiredSize(float) const override
	{
		return FVector2D::ZeroVector;
	}

private:
	float mProgress = 0.0f;
	FLinearColor mLineColour = FLinearColor::Red;
	FLinearColor mCoverColour = FLinearColor::Black;
};

void UVisorDissolve::SetProgress(float progress)
{
	mProgress = progress;
	SynchronizeProperties();
}

void UVisorDissolve::SetColours(const FLinearColor& lineColour, const FLinearColor& coverColour)
{
	mLineColour = lineColour;
	mCoverColour = coverColour;
	SynchronizeProperties();
}

void UVisorDissolve::ReleaseSlateResources(bool releaseChildren)
{
	Super::ReleaseSlateResources(releaseChildren);
	mSlateDissolve.Reset();
}

TSharedRef<SWidget> UVisorDissolve::RebuildWidget()
{
	mSlateDissolve = SNew(SVisorDissolve);
	return mSlateDissolve.ToSharedRef();
}

void UVisorDissolve::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (mSlateDissolve.IsValid())
		mSlateDissolve->SetDissolve(mProgress, mLineColour, mCoverColour);
}
