#include "VisorProjection.h"

FVector2D FVisorProjection::ScreenToVisor(const FVector2D& screenUV) const
{
	// Same as M_VisorCylinder (Tools/Visor/create_visor_cylinder_material.py): cast the camera ray of the
	// screen point and intersect it with the cylinder fitted to the screen corners.
	if (ArcAngle <= 0.001f)
		return screenUV;

	const auto dy = (screenUV.X * 2.0 - 1.0) * TanHalfFov;
	const auto halfArc = ArcAngle * 0.5;
	const auto radius = TanHalfFov / (FMath::Sin(halfArc) + TanHalfFov * (1.0 - FMath::Cos(halfArc)));
	const auto centreX = 1.0 - radius;
	const auto edgeDepth = centreX + radius * FMath::Cos(halfArc);

	const auto a = 1.0 + dy * dy;
	const auto discriminant = centreX * centreX - a * (centreX * centreX - radius * radius);
	if (discriminant < 0.0)
		return screenUV;
	const auto t = (centreX + FMath::Sqrt(discriminant)) / a;
	const auto phi = FMath::Atan2(t * dy, t - centreX);

	const auto verticalScale = FMath::Lerp(1.0, t / edgeDepth, static_cast<double>(VerticalCurve));
	return FVector2D(0.5 + phi / ArcAngle, 0.5 - 0.5 * verticalScale * (1.0 - screenUV.Y * 2.0));
}
