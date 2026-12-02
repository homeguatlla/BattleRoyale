#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VisorStyle.h"
#include "Widgets/Layout/Anchors.h"
#include "VisorModuleWidget.generated.h"

/**
 * Base of every module drawn on the helmet visor (UVisorLayer). A domain HUD that finds a module
 * among its widget classes adds it to the visor instead of the viewport; the module says where it goes.
 */
UCLASS(Abstract)
class BATTLEROYALE_API UVisorModuleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Placement")
	FAnchors Anchors;

	UPROPERTY(EditDefaultsOnly, Category = "Visor|Placement")
	FVector2D Alignment = FVector2D::ZeroVector;

	// Offset from the anchor, in screen units. With horizontally stretched anchors X is the margin on both sides.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Placement")
	FVector2D Position = FVector2D::ZeroVector;

protected:
	// Colour of the current visor mode; every module tints its outline and glow with it.
	FLinearColor mAccent = visor::ACCENT;
};
