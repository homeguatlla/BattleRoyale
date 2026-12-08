#pragma once

#include "CoreMinimal.h"

// Parameters of the visor projection (M_VisorCylinder, Tools/Visor/create_visor_cylinder_material.py)
// and the same mapping in C++, to place things on the visor over a point of the screen.
struct BATTLEROYALE_API FVisorProjection
{
	float TanHalfFov = 1.0f;
	float Aspect = 16.0f / 9.0f;
	// Radians; 0 is a flat visor.
	float ArcAngle = 0.0f;
	// 0 no vertical perspective, 1 true cylinder.
	float VerticalCurve = 0.0f;

	// Screen UV (0..1) -> UV of the flat visor widget the material samples for that pixel: whatever is
	// drawn at the returned UV on the visor is seen at screenUV.
	FVector2D ScreenToVisor(const FVector2D& screenUV) const;
};
