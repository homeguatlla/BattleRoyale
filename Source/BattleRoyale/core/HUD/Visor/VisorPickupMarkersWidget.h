#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/IPickupHUD.h"
#include "VisorPickupMarkersWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UTextBlock;

/**
 * Markers over the objects the local player sees around, fed by ACharacterHUD through IPickupHUD: a
 * small icon, fainter with the distance, and the name on the one looked at. The object of the pickup
 * prompt has no marker: the scan and the prompt already show it. Not drawn in combat.
 */
UCLASS()
class BATTLEROYALE_API UVisorPickupMarkersWidget : public UVisorModuleWidget, public IPickupHUD
{
	GENERATED_BODY()

public:
	UVisorPickupMarkersWidget(const FObjectInitializer& objectInitializer);

	virtual void OnShowPickupPrompt_Implementation(const FPickupPromptData& data) override;
	virtual void OnHidePickupPrompt_Implementation() override;
	virtual void OnRefreshPickupMarkers_Implementation(const TArray<FPickupMarkerData>& markers) override;
	virtual void OnSuitModeChanged_Implementation(ESuitMode suitMode) override;

	// Diameter of a marker.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup", meta = (ClampMin = "1"))
	float MarkerSize = 34.0f;

	// Diameter of the marker of the object looked at.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup", meta = (ClampMin = "1"))
	float LookedAtMarkerSize = 42.0f;

	// Opacity at the furthest distance with markers; it grows up to 1 next to the player.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup", meta = (ClampMin = "0", ClampMax = "1"))
	float FarOpacity = 0.7f;

	// Opacity of the dark background, so the icon stands out over anything behind it.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Pickup", meta = (ClampMin = "0", ClampMax = "1"))
	float BackgroundOpacity = 0.85f;

	int32 GetNumVisibleMarkers() const;
	// The object has a marker now (it can still be off screen).
	bool IsMarkerVisible(const AActor* pickable) const;
	// The name its marker shows; empty when it only shows the icon.
	FText GetMarkerNameText(const AActor* pickable) const;
	// Point of the visor (UV) its marker floats over.
	FVector2D GetMarkerPosition(const AActor* pickable) const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& myGeometry, float deltaTime) override;
	virtual void ApplyModeColours() override;

private:
	bool ShouldShowMarker(const FPickupMarkerData& marker) const;
	static FText MakeNameText(const FPickupMarkerData& marker);
	void AddMarkerWidgets();
	// Contents and look of the markers.
	void Refresh();
	// Puts the markers over their objects.
	void PlaceMarkers();
	// Over the middle of the object, at its highest point on the visor. False when it is off screen.
	bool FindMarkerPosition(AActor* pickable, FVector2D& outVisorUV) const;

	UPROPERTY(Transient)
	TArray<FPickupMarkerData> mMarkers;
	TWeakObjectPtr<AActor> mPromptPickable;

	UPROPERTY()
	UCanvasPanel* mCanvas = nullptr;
	// One of each per marker, reused. The glow holds the disc, and the disc the icon.
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mGlows;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mDiscs;
	UPROPERTY()
	TArray<TObjectPtr<UImage>> mIcons;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mNames;
};
