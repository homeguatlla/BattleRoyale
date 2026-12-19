#include "VisorStyle.h"

#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "Styling/CoreStyle.h"

namespace visor
{
	const FLinearColor ACCENT = FLinearColor::FromSRGBColor(FColor(0x38, 0xE1, 0xFF));
	const FLinearColor PANEL_FILL = FLinearColor::FromSRGBColor(FColor(30, 150, 255, 41));
	const FLinearColor ACCENT_COMBAT = FLinearColor::FromSRGBColor(FColor(0xFF, 0x2A, 0x2A));
	// Fairly transparent: in combat the panels must not hide the scene.
	// Very faint in combat: the outline carries the colour, the panel must not hide the scene.
	const FLinearColor PANEL_FILL_COMBAT = FLinearColor::FromSRGBColor(FColor(255, 50, 40, 16));
	const FLinearColor TEXT_MAIN = FLinearColor::FromSRGBColor(FColor(0xE6, 0xFB, 0xFF));
	const FLinearColor TEXT_SUB = FLinearColor::FromSRGBColor(FColor(0xCF, 0xEF, 0xFF));
	const FLinearColor HIGHLIGHT = FLinearColor::FromSRGBColor(FColor(0xFF, 0xC9, 0x4A));
	const FLinearColor DANGER = FLinearColor::FromSRGBColor(FColor(255, 42, 58));
	const FLinearColor INK =FLinearColor::FromSRGBColor(FColor(0x04, 0x18, 0x2C));
	const FLinearColor HEALTH_HEALTHY = FLinearColor::FromSRGBColor(FColor(30, 150, 255));
	const FLinearColor HEALTH_HURT = FLinearColor::FromSRGBColor(FColor(255, 176, 32));
	const FLinearColor HEALTH_HURT_TEXT = FLinearColor::FromSRGBColor(FColor(0xFF, 0xD2, 0x7A));
	const FLinearColor HEALTH_CRITICAL = FLinearColor::FromSRGBColor(FColor(255, 42, 58));
	const FLinearColor HEALTH_CRITICAL_TEXT = FLinearColor::FromSRGBColor(FColor(0xFF, 0x6B, 0x78));

	float GetHealthHurtAmount(float healthFraction)
	{
		return FMath::Clamp((HEALTH_HURT_START - healthFraction) / (HEALTH_HURT_START - HEALTH_HURT_FULL), 0.0f, 1.0f);
	}

	float GetHealthCriticalAmount(float healthFraction)
	{
		return FMath::Clamp((HEALTH_HURT_FULL - healthFraction) / (HEALTH_HURT_FULL - HEALTH_CRITICAL_THRESHOLD), 0.0f, 1.0f);
	}

	bool IsHealthCritical(float healthFraction)
	{
		return healthFraction <= HEALTH_CRITICAL_THRESHOLD;
	}

	FSlateBrush MakeRoundedBrush(const FLinearColor& fill, const FLinearColor& outline, float outlineWidth, float radius)
	{
		FSlateBrush brush;
		brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		brush.TintColor = FSlateColor(fill);
		brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(radius, radius, radius, radius), FSlateColor(outline), outlineWidth);
		brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		return brush;
	}

	FLinearColor WithAlpha(FLinearColor color, float alpha)
	{
		color.A = alpha;
		return color;
	}

	// The composite font is built here so no Font asset has to be authored. Falls back to the engine font.
	FSlateFontInfo Font(const TCHAR* faceName, float size, int32 letterSpacing)
	{
		static TMap<FString, TSharedPtr<const FCompositeFont>> fonts;

		TSharedPtr<const FCompositeFont> composite;
		if (const TSharedPtr<const FCompositeFont>* cached = fonts.Find(faceName))
		{
			composite = *cached;
		}
		else
		{
			const FString path = FString::Printf(TEXT("/Game/Fonts/Visor/%s.%s"), faceName, faceName);
			if (const UFontFace* face = LoadObject<UFontFace>(nullptr, *path))
			{
				const TSharedRef<FStandaloneCompositeFont> newComposite = MakeShared<FStandaloneCompositeFont>();
				FTypefaceEntry entry(TEXT("Regular"));
				entry.Font = FFontData(face);
				newComposite->DefaultTypeface.Fonts.Add(entry);
				fonts.Add(faceName, newComposite);
				composite = newComposite;
			}
		}

		FSlateFontInfo fontInfo;
		if (composite)
		{
			fontInfo = FSlateFontInfo(composite, size, TEXT("Regular"));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("visor::Font: %s not found, run Tools/Visor/import_visor_fonts.py in the editor"), faceName);
			fontInfo = FCoreStyle::GetDefaultFontStyle("Bold", size);
		}
		fontInfo.LetterSpacing = letterSpacing;
		return fontInfo;
	}
}
