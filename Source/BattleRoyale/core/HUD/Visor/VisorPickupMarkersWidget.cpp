#include "VisorPickupMarkersWidget.h"

#include "BattleRoyale/core/PickableObjects/IPickupObject.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr float PICKUP_MARKER_ICON_PADDING = 5.0f;
	constexpr float PICKUP_MARKER_OUTLINE = 2.5f;
	constexpr float PICKUP_MARKER_GLOW_SPREAD = 4.0f;
	constexpr float PICKUP_MARKER_GLOW_OPACITY = 0.35f;
	// Between the object and its marker, so it does not cover it.
	constexpr float PICKUP_MARKER_RISE = 8.0f;
	constexpr float PICKUP_MARKER_NAME_GAP = 4.0f;
}

UVisorPickupMarkersWidget::UVisorPickupMarkersWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// The whole visor: the objects can be anywhere on screen.
	Anchors = FAnchors(0.0f, 0.0f, 1.0f, 1.0f);
	CombatVisibility = EVisorCombatVisibility::Hidden;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

TSharedRef<SWidget> UVisorPickupMarkersWidget::RebuildWidget()
{
	if (!WidgetTree)
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	if (!WidgetTree->RootWidget)
	{
		mCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MarkersRoot"));
		WidgetTree->RootWidget = mCanvas;
		Refresh();
	}
	return Super::RebuildWidget();
}

void UVisorPickupMarkersWidget::NativeTick(const FGeometry& myGeometry, float deltaTime)
{
	Super::NativeTick(myGeometry, deltaTime);
	// The camera and the objects move between refreshes.
	PlaceMarkers();
}

void UVisorPickupMarkersWidget::OnShowPickupPrompt_Implementation(const FPickupPromptData& data)
{
	mPromptPickable = data.Pickable;
	PlaceMarkers();
}

void UVisorPickupMarkersWidget::OnHidePickupPrompt_Implementation()
{
	mPromptPickable.Reset();
	PlaceMarkers();
}

void UVisorPickupMarkersWidget::OnRefreshPickupMarkers_Implementation(const TArray<FPickupMarkerData>& markers)
{
	mMarkers = markers;
	Refresh();
}

void UVisorPickupMarkersWidget::OnSuitModeChanged_Implementation(ESuitMode suitMode)
{
	Super::OnSuitModeChanged_Implementation(suitMode);
	PlaceMarkers();
}

void UVisorPickupMarkersWidget::ApplyModeColours()
{
	Refresh();
}

int32 UVisorPickupMarkersWidget::GetNumVisibleMarkers() const
{
	return mMarkers.FilterByPredicate([this](const FPickupMarkerData& marker) { return ShouldShowMarker(marker); }).Num();
}

bool UVisorPickupMarkersWidget::IsMarkerVisible(const AActor* pickable) const
{
	return mMarkers.ContainsByPredicate([this, pickable](const FPickupMarkerData& marker)
	{
		return marker.Pickable == pickable && ShouldShowMarker(marker);
	});
}

FText UVisorPickupMarkersWidget::GetMarkerNameText(const AActor* pickable) const
{
	const auto* marker = mMarkers.FindByPredicate([pickable](const FPickupMarkerData& candidate) { return candidate.Pickable == pickable; });
	return marker && ShouldShowMarker(*marker) ? MakeNameText(*marker) : FText::GetEmpty();
}

FVector2D UVisorPickupMarkersWidget::GetMarkerPosition(const AActor* pickable) const
{
	const auto index = mMarkers.IndexOfByPredicate([pickable](const FPickupMarkerData& marker) { return marker.Pickable == pickable; });
	return mGlows.IsValidIndex(index) ? CastChecked<UCanvasPanelSlot>(mGlows[index]->Slot)->GetAnchors().Minimum : FVector2D::ZeroVector;
}

bool UVisorPickupMarkersWidget::FindMarkerPosition(AActor* pickable, FVector2D& outVisorUV) const
{
	const auto* playerController = GetOwningPlayer();
	const auto box = UGameplayBlueprintFunctionLibrary::MakePickupPromptData(TScriptInterface<IPickupObject>(pickable));
	if (!playerController || !ProjectToVisor(*playerController, box.Location, outVisorUV)
		|| outVisorUV.X < 0.0 || outVisorUV.X > 1.0 || outVisorUV.Y < 0.0 || outVisorUV.Y > 1.0)
		return false;

	for (const auto& corner : UGameplayBlueprintFunctionLibrary::GetPickupBoxCorners(box))
	{
		FVector2D cornerUV;
		if (ProjectToVisor(*playerController, corner, cornerUV))
			outVisorUV.Y = FMath::Min(outVisorUV.Y, cornerUV.Y);
	}
	return true;
}

bool UVisorPickupMarkersWidget::ShouldShowMarker(const FPickupMarkerData& marker) const
{
	// Attached: someone has just picked it up.
	const auto* pickable = marker.Pickable.Get();
	return GetSuitMode() == ESuitMode::Normal && pickable && !pickable->GetAttachParentActor() && marker.Pickable != mPromptPickable;
}

FText UVisorPickupMarkersWidget::MakeNameText(const FPickupMarkerData& marker)
{
	// Pickable names are asset-like ("AssaultRifle"): show them as "Assault Rifle".
	return marker.IsLookedAt && !marker.Name.IsNone() ? FText::FromString(FName::NameToDisplayString(marker.Name.ToString(), false)) : FText::GetEmpty();
}

void UVisorPickupMarkersWidget::AddMarkerWidgets()
{
	auto* glow = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	glow->SetPadding(FMargin(PICKUP_MARKER_GLOW_SPREAD));
	auto* glowSlot = mCanvas->AddChildToCanvas(glow);
	glowSlot->SetAutoSize(false);
	glowSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	mGlows.Add(glow);

	auto* disc = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	disc->SetPadding(FMargin(PICKUP_MARKER_ICON_PADDING));
	glow->SetContent(disc);
	mDiscs.Add(disc);

	// Keeps the aspect of the icon.
	auto* iconBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	disc->SetContent(iconBox);
	auto* icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	iconBox->AddChild(icon);
	mIcons.Add(icon);

	auto* name = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	name->SetFont(visor::Font(TEXT("ChakraPetch-SemiBold"), 14));
	name->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
	name->SetShadowOffset(FVector2D(0.0f, 1.0f));
	auto* nameSlot = mCanvas->AddChildToCanvas(name);
	nameSlot->SetAutoSize(true);
	nameSlot->SetAlignment(FVector2D(0.5f, 1.0f));
	mNames.Add(name);
}

void UVisorPickupMarkersWidget::Refresh()
{
	if (!mCanvas)
		return;

	while (mDiscs.Num() < mMarkers.Num())
		AddMarkerWidgets();

	for (auto i = 0; i < mMarkers.Num(); ++i)
	{
		const auto& marker = mMarkers[i];
		const auto size = marker.IsLookedAt ? LookedAtMarkerSize : MarkerSize;
		const auto glowSize = size + 2.0f * PICKUP_MARKER_GLOW_SPREAD;
		const auto& outline = marker.IsLookedAt ? visor::HIGHLIGHT : GetAccent();
		mDiscs[i]->SetBrush(visor::MakeRoundedBrush(visor::WithAlpha(visor::INK, BackgroundOpacity), outline, PICKUP_MARKER_OUTLINE, size * 0.5f));
		mGlows[i]->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(outline, PICKUP_MARKER_GLOW_OPACITY),
			PICKUP_MARKER_GLOW_SPREAD, glowSize * 0.5f));
		mGlows[i]->SetRenderOpacity(marker.IsLookedAt ? 1.0f : FMath::Lerp(FarOpacity, 1.0f, marker.Proximity));
		auto* glowSlot = CastChecked<UCanvasPanelSlot>(mGlows[i]->Slot);
		glowSlot->SetSize(FVector2D(glowSize, glowSize));
		glowSlot->SetPosition(FVector2D(0.0f, -PICKUP_MARKER_RISE - size * 0.5f));

		mIcons[i]->SetVisibility(marker.Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (marker.Icon)
			mIcons[i]->SetBrushFromTexture(marker.Icon, true);

		mNames[i]->SetText(MakeNameText(marker));
		CastChecked<UCanvasPanelSlot>(mNames[i]->Slot)->SetPosition(FVector2D(0.0f, -PICKUP_MARKER_RISE - size - PICKUP_MARKER_NAME_GAP));
	}
	PlaceMarkers();
}

void UVisorPickupMarkersWidget::PlaceMarkers()
{
	for (auto i = 0; i < mGlows.Num(); ++i)
	{
		FVector2D visorUV;
		const auto* marker = mMarkers.IsValidIndex(i) && ShouldShowMarker(mMarkers[i]) ? &mMarkers[i] : nullptr;
		const auto isDrawn = marker && FindMarkerPosition(marker->Pickable.Get(), visorUV);

		const auto markerVisibility = isDrawn ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
		mGlows[i]->SetVisibility(markerVisibility);
		mNames[i]->SetVisibility(markerVisibility);
		if (isDrawn)
		{
			const FAnchors anchors(visorUV.X, visorUV.Y);
			CastChecked<UCanvasPanelSlot>(mGlows[i]->Slot)->SetAnchors(anchors);
			CastChecked<UCanvasPanelSlot>(mNames[i]->Slot)->SetAnchors(anchors);
		}
	}
}
