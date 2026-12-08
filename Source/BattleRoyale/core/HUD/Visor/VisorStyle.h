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

	BATTLEROYALE_API FSlateBrush MakeRoundedBrush(const FLinearColor& fill, const FLinearColor& outline, float outlineWidth, float radius);
	BATTLEROYALE_API FLinearColor WithAlpha(FLinearColor color, float alpha);

	// faceName is a Font Face asset in /Game/Fonts/Visor (imported by Tools/Visor/import_visor_fonts.py),
	// e.g. ChakraPetch-Bold. letterSpacing is in thousandths of an em.
	BATTLEROYALE_API FSlateFontInfo Font(const TCHAR* faceName, float size, int32 letterSpacing = 0);
}
