#include "VisorLayer.h"

#include "VisorModuleWidget.h"
#include "BattleRoyale/core/Utils/UtilsLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/CameraComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/RetainerBox.h"
#include "Engine/GameViewportClient.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const TCHAR* VISOR_CYLINDER_MATERIAL = TEXT("/Game/Core/UI/Visor/M_VisorCylinder.M_VisorCylinder");

	FVector2D GetViewportSize()
	{
		FVector2D size(1920.0f, 1080.0f);
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->GetViewportSize(size);
		}
		return size;
	}
}

UVisorLayer::UVisorLayer(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	VisorMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(VISOR_CYLINDER_MATERIAL));
	// A HUD: never takes mouse input.
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UVisorLayer::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// Built here so modules can be added before the layer is shown.
	BuildTree();
}

TSharedRef<SWidget> UVisorLayer::RebuildWidget()
{
	BuildTree();
	return Super::RebuildWidget();
}

void UVisorLayer::BuildTree()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	}
	if (WidgetTree->RootWidget)
	{
		return;
	}

	mRetainer = WidgetTree->ConstructWidget<URetainerBox>(URetainerBox::StaticClass(), TEXT("VisorRetainer"));
	WidgetTree->RootWidget = mRetainer;

	if (UMaterialInterface* material = VisorMaterial.LoadSynchronous())
	{
		mRetainer->SetEffectMaterial(material);
		mRetainer->SetTextureParameter(TEXT("Texture"));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("UVisorLayer: visor material not found, run Tools/Visor/create_visor_cylinder_material.py in the editor"));
	}

	mRoot = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("VisorRoot"));
	mRetainer->AddChild(mRoot);
}

UUserWidget* UVisorLayer::CreateHUDWidget(
	int hudIndex,
	const FString& hudName,
	APlayerController* playerController,
	TSubclassOf<UUserWidget> widgetClass,
	UVisorLayer* visorLayer)
{
	if (!widgetClass)
	{
		return nullptr;
	}

	const bool isVisorModule = visorLayer && widgetClass->IsChildOf(UVisorModuleWidget::StaticClass());
	UUserWidget* widget = utils::UtilsLibrary::CreateHUDFromClass<UUserWidget>(
		hudIndex,
		hudName,
		playerController,
		widgetClass,
		!isVisorModule);

	if (isVisorModule)
	{
		visorLayer->AddModule(Cast<UVisorModuleWidget>(widget));
	}
	return widget;
}

void UVisorLayer::AddModule(UVisorModuleWidget* module)
{
	if (!module || !mRoot)
	{
		return;
	}

	module->SetVisorLayer(this);
	UCanvasPanelSlot* moduleSlot = mRoot->AddChildToCanvas(module);
	moduleSlot->SetAnchors(module->Anchors);
	moduleSlot->SetAlignment(module->Alignment);
	moduleSlot->SetAutoSize(true);
	if (module->Anchors.IsStretchedHorizontal() && module->Anchors.IsStretchedVertical())
	{
		// Covers the whole visor (e.g. the pickup scan, which draws over objects anywhere): Position is the margin.
		moduleSlot->SetAutoSize(false);
		moduleSlot->SetOffsets(FMargin(module->Position.X, module->Position.Y, module->Position.X, module->Position.Y));
	}
	else if (module->Anchors.IsStretchedHorizontal())
	{
		// Auto size only applies to the vertical axis then: Position.X is the margin on both sides.
		moduleSlot->SetOffsets(FMargin(module->Position.X, module->Position.Y, module->Position.X, 0.0f));
	}
	else
	{
		moduleSlot->SetPosition(module->Position);
	}
}

void UVisorLayer::NativeConstruct()
{
	Super::NativeConstruct();

	mIsFieldOfViewResolved = false;
	TryResolveFieldOfView();
	ApplyProjection();
}

void UVisorLayer::NativeTick(const FGeometry& myGeometry, float deltaTime)
{
	Super::NativeTick(myGeometry, deltaTime);

	// The pawn may not be possessed yet when the HUD is created, and the viewport can be resized.
	const bool isFieldOfViewNew = !mIsFieldOfViewResolved && TryResolveFieldOfView();
	if (isFieldOfViewNew || GetViewportSize() != mLastViewportSize)
	{
		ApplyProjection();
	}
}

bool UVisorLayer::TryResolveFieldOfView()
{
	const APlayerController* playerController = GetOwningPlayer();
	const APawn* pawn = playerController ? playerController->GetPawn() : nullptr;
	const UCameraComponent* camera = pawn ? pawn->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!camera)
	{
		return false;
	}
	mFieldOfView = camera->FieldOfView;
	mIsFieldOfViewResolved = true;
	return true;
}

void UVisorLayer::ApplyProjection()
{
	mLastViewportSize = GetViewportSize();

	UMaterialInstanceDynamic* material = mRetainer ? mRetainer->GetEffectMaterial() : nullptr;
	if (!material)
	{
		return;
	}

	const auto projection = GetProjection();
	material->SetScalarParameterValue(TEXT("TanHalfFov"), projection.TanHalfFov);
	material->SetScalarParameterValue(TEXT("Aspect"), projection.Aspect);
	material->SetScalarParameterValue(TEXT("ArcAngle"), projection.ArcAngle);
	material->SetScalarParameterValue(TEXT("VerticalCurve"), projection.VerticalCurve);
	material->SetScalarParameterValue(TEXT("GlowStrength"), GlowStrength);
	material->SetScalarParameterValue(TEXT("GlowRadius"), GlowRadius);
}

void UVisorLayer::SetArcAngle(float arcAngle)
{
	ArcAngle = FMath::Clamp(arcAngle, 0.0f, 180.0f);
}

void UVisorLayer::SetVerticalCurve(float verticalCurve)
{
	VerticalCurve = FMath::Clamp(verticalCurve, 0.0f, 1.0f);
}

void UVisorLayer::SetGlow(float strength, float radius)
{
	GlowStrength = FMath::Max(strength, 0.0f);
	GlowRadius = FMath::Max(radius, 0.0f);
}

FVisorProjection UVisorLayer::GetProjection() const
{
	const auto viewportSize = GetViewportSize();
	FVisorProjection projection;
	projection.TanHalfFov = FMath::Tan(FMath::DegreesToRadians(mFieldOfView * 0.5f));
	projection.Aspect = viewportSize.Y > 0.0f ? viewportSize.X / viewportSize.Y : 16.0f / 9.0f;
	projection.ArcAngle = FMath::DegreesToRadians(ArcAngle);
	projection.VerticalCurve = VerticalCurve;
	return projection;
}
