#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VisorModuleWidget.h"
#include "VisorProjection.h"
#include "VisorLayer.generated.h"

class UCanvasPanel;
class UMaterialInterface;
class URetainerBox;
class UVisorModuleWidget;

/**
 * The helmet visor: a single curved "glass" in front of the screen. Every module added to it is drawn
 * by Slate into a RetainerBox whose effect material (M_VisorCylinder, created by
 * Tools/Visor/create_visor_cylinder_material.py) re-projects it on a concave cylinder fitted to the
 * screen corners and adds the glow.
 *
 * It only knows how things look. The domain HUDs (ACharacterHUD, ...) create the modules, feed them
 * through the I*HUD interfaces and add them here.
 *
 * Crosshair, hit markers and damage indicators don't belong here: they need exact centre placement
 * and no render target latency.
 */
UCLASS()
class BATTLEROYALE_API UVisorLayer : public UUserWidget
{
	GENERATED_BODY()

public:
	// Arc of the cylinder in degrees; 0 is a flat visor.
	UPROPERTY(EditAnywhere, Category = "Visor", meta = (ClampMin = "0", ClampMax = "180"))
	float ArcAngle = 45.0f;

	// How much the far centre of the visor shrinks towards the eye line: 1 is a true cylinder (side
	// modules tilted, top/bottom centre modules pushed towards the middle), 0 keeps them at the screen
	// edges with no vertical perspective. The corners never move.
	UPROPERTY(EditAnywhere, Category = "Visor", meta = (ClampMin = "0", ClampMax = "1"))
	float VerticalCurve = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Visor", meta = (ClampMin = "0"))
	float GlowStrength = 0.9f;

	// Glow radius in screen pixels.
	UPROPERTY(EditAnywhere, Category = "Visor", meta = (ClampMin = "0"))
	float GlowRadius = 10.0f;

	UPROPERTY(EditAnywhere, Category = "Visor")
	TSoftObjectPtr<UMaterialInterface> VisorMaterial;

	UVisorLayer(const FObjectInitializer& objectInitializer);

	// Creates a widget of a domain HUD: a visor module goes to visorLayer, any other widget (or every
	// widget when there is no visor layer) to the viewport.
	static UUserWidget* CreateHUDWidget(
		int hudIndex,
		const FString& hudName,
		APlayerController* playerController,
		TSubclassOf<UUserWidget> widgetClass,
		UVisorLayer* visorLayer);

	// Places the module on the visor using the module's own anchors, alignment and position.
	void AddModule(UVisorModuleWidget* module);

	// Current projection (field of view, viewport aspect, arc and curve).
	FVisorProjection GetProjection() const;

	void SetArcAngle(float arcAngle);
	void SetVerticalCurve(float verticalCurve);
	void SetGlow(float strength, float radius);
	// Pushes the projection parameters to the visor material.
	void ApplyProjection();

protected:
	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& myGeometry, float deltaTime) override;

private:
	void BuildTree();
	// The visor is part of the helmet: it keeps the camera's base FOV even when a weapon zooms in.
	bool TryResolveFieldOfView();

	UPROPERTY()
	URetainerBox* mRetainer = nullptr;
	UPROPERTY()
	UCanvasPanel* mRoot = nullptr;

	float mFieldOfView = 90.0f;
	bool mIsFieldOfViewResolved = false;
	FVector2D mLastViewportSize = FVector2D::ZeroVector;
};
