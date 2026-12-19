#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"

/**
 * Look shared by every visor module (colours of the normal mode, brushes and fonts), taken from the
 * approved mockups in Doc/UI/Mockups.
 */
namespace visor
{
	// Normal (exploration) mode.
	BATTLEROYALE_API extern const FLinearColor ACCENT;
	BATTLEROYALE_API extern const FLinearColor PANEL_FILL;
	// Combat mode.
	BATTLEROYALE_API extern const FLinearColor ACCENT_COMBAT;
	BATTLEROYALE_API extern const FLinearColor PANEL_FILL_COMBAT;
	// Opacity of the secondary modules in combat (match state, kill feed).
	constexpr float COMBAT_SECONDARY_OPACITY = 0.22f;
	BATTLEROYALE_API extern const FLinearColor TEXT_MAIN;
	BATTLEROYALE_API extern const FLinearColor TEXT_SUB;
	// Warnings that need an action, e.g. reload.
	BATTLEROYALE_API extern const FLinearColor HIGHLIGHT;
	// Death and critical states.
	BATTLEROYALE_API extern const FLinearColor DANGER;
	// Dark text drawn on top of a solid accent or highlight fill (badges, tags).
	BATTLEROYALE_API extern const FLinearColor INK;

	// Health states shared by the own health module and the squad rows: healthy blue, hurt amber, critical red.
	BATTLEROYALE_API extern const FLinearColor HEALTH_HEALTHY;
	BATTLEROYALE_API extern const FLinearColor HEALTH_HURT;
	BATTLEROYALE_API extern const FLinearColor HEALTH_HURT_TEXT;
	BATTLEROYALE_API extern const FLinearColor HEALTH_CRITICAL;
	BATTLEROYALE_API extern const FLinearColor HEALTH_CRITICAL_TEXT;
	// Health fractions: amber starts at HURT_START and is full at HURT_FULL; critical at or below CRITICAL_THRESHOLD.
	constexpr float HEALTH_HURT_START = 0.60f;
	constexpr float HEALTH_HURT_FULL = 0.35f;
	constexpr float HEALTH_CRITICAL_THRESHOLD = 0.25f;
	// 0 above HEALTH_HURT_START, 1 at HEALTH_HURT_FULL and below.
	BATTLEROYALE_API float GetHealthHurtAmount(float healthFraction);
	// 0 at HEALTH_HURT_FULL and above, 1 at HEALTH_CRITICAL_THRESHOLD and below.
	BATTLEROYALE_API float GetHealthCriticalAmount(float healthFraction);
	BATTLEROYALE_API bool IsHealthCritical(float healthFraction);

	BATTLEROYALE_API FSlateBrush MakeRoundedBrush(const FLinearColor& fill, const FLinearColor& outline, float outlineWidth, float radius);
	BATTLEROYALE_API FLinearColor WithAlpha(FLinearColor color, float alpha);

	// faceName is a Font Face asset in /Game/Fonts/Visor (imported by Tools/Visor/import_visor_fonts.py),
	// e.g. ChakraPetch-Bold. letterSpacing is in thousandths of an em.
	BATTLEROYALE_API FSlateFontInfo Font(const TCHAR* faceName, float size, int32 letterSpacing = 0);
}
