#include "VisorPickupScanWidget.h"

#include "VisorBoxMarks.h"
#include "VisorLayer.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "BattleRoyale/core/PickableObjects/IPickupObject.h"
#include "TimerManager.h"

namespace
{
	// Ellipsis escaped: the source stays ASCII.
	const FString SCAN_IDENTIFYING_TEXT(TEXT("IDENTIFICANDO…"));
	constexpr float SCAN_TICK_RATE = 1.0f / 30.0f;

	// The box the card and the distance hang from; never smaller than this (far objects), in visor units.
	constexpr float SCAN_BRACKETS_MIN_SIZE = 48.0f;
	// Box drawn for an object without meshes, half size in cm.
	const FVector SCAN_DEFAULT_EXTENT(15.0f);
	constexpr float SCAN_LINE_WIDTH = 2.0f;

	// Leader line hanging from the top right bracket: diagonal, then horizontal to the card.
	constexpr float SCAN_LEADER_DIAGONAL = 40.0f;
	constexpr float SCAN_LEADER_HORIZONTAL = 14.0f;
	// Room for the line and the card; its bottom left corner sits on the top right bracket.
	const FVector2D SCAN_LEADER_GROUP_SIZE(340.0f, 90.0f);
	constexpr float SCAN_CARD_RADIUS = 6.0f;
	constexpr float SCAN_KEY_SIZE = 26.0f;
	constexpr float SCAN_KEY_GAP = 10.0f;
	// Extra room the right side needs for the card to come back to it, so it doesn't flicker at the limit.
	constexpr double SCAN_CARD_SIDE_MARGIN = 40.0;
	// Visor width before it has been laid out.
	constexpr double SCAN_DEFAULT_VISOR_WIDTH = 1920.0;

	// Marks snap in: they start bigger and close on the object.
	constexpr float SCAN_SNAP_SCALE = 1.6f;
	constexpr float SCAN_SNAP_TIME = 0.18f;
}

UVisorPickupScanWidget::UVisorPickupScanWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// The whole visor: the object can be anywhere on screen.
	Anchors = FAnchors(0.0f, 0.0f, 1.0f, 1.0f);
	Alignment = FVector2D::ZeroVector;
	Position = FVector2D::ZeroVector;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

TSharedRef<SWidget> UVisorPickupScanWidget::RebuildWidget()
{
	if (!WidgetTree)
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	if (!WidgetTree->RootWidget)
		BuildTree();
	return Super::RebuildWidget();
}

void UVisorPickupScanWidget::NativeTick(const FGeometry& myGeometry, float deltaTime)
{
	Super::NativeTick(myGeometry, deltaTime);
	if (!mHasTarget)
		return;
	// Picked up (maybe by us) before the prompt was hidden: nothing to scan anymore.
	if (IsPickableGone())
	{
		OnHidePickupPrompt_Implementation();
		return;
	}
	// The object can move (a dropped weapon rolls): measure it again.
	if (mIsTrackingPickable)
	{
		const auto fresh = UGameplayBlueprintFunctionLibrary::MakePickupPromptData(TScriptInterface<IPickupObject>(mData.Pickable.Get()));
		mData.Location = fresh.Location;
		mData.Extent = fresh.Extent;
		mData.Rotation = fresh.Rotation;
	}

	// The camera moves: keep the marks on the object.
	UpdateTarget();
	RefreshVisibility();
	if (mBoxMarks)
	{
		const auto snap = FMath::Clamp(mScanTime / SCAN_SNAP_TIME, 0.0f, 1.0f);
		const auto scale = FMath::Lerp(SCAN_SNAP_SCALE, 1.0f, FMath::InterpEaseOut(0.0f, 1.0f, snap, 2.0f));
		// The marks cover the visor: scale around the object.
		mBoxMarks->SetRenderTransformPivot(mBracketsBox.GetCenter());
		mBoxMarks->SetRenderScale(FVector2D(scale, scale));
	}
}

void UVisorPickupScanWidget::NativeDestruct()
{
	StopTyping();
	Super::NativeDestruct();
}

void UVisorPickupScanWidget::BuildTree()
{
	auto* root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ScanRoot"));
	WidgetTree->RootWidget = root;

	// Everything is placed with anchors in visor UV, so this group covers the whole visor.
	mGroupCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ScanGroup"));
	mGroup = mGroupCanvas;
	auto* groupSlot = root->AddChildToCanvas(mGroupCanvas);
	groupSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	groupSlot->SetOffsets(FMargin(0.0f));

	BuildBoxMarks();

	// Distance under the brackets.
	mDistanceText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Distance"));
	mDistanceText->SetFont(visor::Font(TEXT("ChakraPetch-SemiBold"), 12, 40));
	mDistanceText->SetColorAndOpacity(FSlateColor(visor::TEXT_SUB));
	mDistanceSlot = mGroupCanvas->AddChildToCanvas(mDistanceText);
	mDistanceSlot->SetAutoSize(true);
	mDistanceSlot->SetAlignment(FVector2D(0.5f, 0.0f));

	// Leader line and card, hanging from the top right bracket.
	auto* leaderSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Leader"));
	leaderSize->SetWidthOverride(SCAN_LEADER_GROUP_SIZE.X);
	leaderSize->SetHeightOverride(SCAN_LEADER_GROUP_SIZE.Y);
	mLeaderSlot = mGroupCanvas->AddChildToCanvas(leaderSize);
	mLeaderSlot->SetAutoSize(true);
	mLeaderCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("LeaderCanvas"));
	leaderSize->AddChild(mLeaderCanvas);

	mLeaderDiagonal = AddLine(mLeaderCanvas, TEXT("LeaderDiagonal"), FVector2D::ZeroVector, FVector2D(SCAN_LEADER_DIAGONAL * UE_SQRT_2, SCAN_LINE_WIDTH));
	mLeaderHorizontal = AddLine(mLeaderCanvas, TEXT("LeaderHorizontal"), FVector2D::ZeroVector, FVector2D(SCAN_LEADER_HORIZONTAL, SCAN_LINE_WIDTH));

	// ID card: pickup key, title (identifying, then the name) and detail (amount).
	mCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Card"));
	mCard->SetPadding(FMargin(8.0f, 6.0f, 14.0f, 8.0f));
	auto* cardSlot = mLeaderCanvas->AddChildToCanvas(mCard);
	cardSlot->SetAutoSize(true);

	auto* cardRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CardRow"));
	mCard->SetContent(cardRow);
	cardRow->AddChildToHorizontalBox(MakeKeyDisc(SCAN_KEY_SIZE, mKeyText))->SetVerticalAlignment(VAlign_Center);
	RefreshKeyText();
	auto* cardColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CardColumn"));
	auto* columnSlot = cardRow->AddChildToHorizontalBox(cardColumn);
	columnSlot->SetPadding(FMargin(SCAN_KEY_GAP, 0.0f, 0.0f, 0.0f));
	columnSlot->SetVerticalAlignment(VAlign_Center);
	mCardTitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CardTitle"));
	mCardTitleText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 16));
	mCardTitleText->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
	cardColumn->AddChildToVerticalBox(mCardTitleText);
	mCardDetailText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CardDetail"));
	mCardDetailText->SetFont(visor::Font(TEXT("ChakraPetch-SemiBold"), 12, 40));
	mCardDetailText->SetColorAndOpacity(FSlateColor(visor::TEXT_SUB));
	cardColumn->AddChildToVerticalBox(mCardDetailText);

	ApplyModeColours();
	RefreshCardText();
	PlaceLeader();
	PlaceOnVisor();
	RefreshVisibility();
}

void UVisorPickupScanWidget::BuildBoxMarks()
{
	// Covers the visor: the marks are drawn at the projected corners, in visor UV.
	mBoxMarks = WidgetTree->ConstructWidget<UVisorBoxMarks>(UVisorBoxMarks::StaticClass(), TEXT("BoxMarks"));
	auto* marksSlot = mGroupCanvas->AddChildToCanvas(mBoxMarks);
	marksSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	marksSlot->SetOffsets(FMargin(0.0f));
}

UBorder* UVisorPickupScanWidget::AddLine(UCanvasPanel* canvas, const FName& name, const FVector2D& position, const FVector2D& size)
{
	auto* line = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), name);
	mAccentLines.Add(line);
	auto* lineSlot = canvas->AddChildToCanvas(line);
	lineSlot->SetAutoSize(false);
	lineSlot->SetPosition(position);
	lineSlot->SetSize(size);
	return line;
}

void UVisorPickupScanWidget::OnShowPickupPrompt_Implementation(const FPickupPromptData& data)
{
	mData = data;
	mHasTarget = true;
	mIsTrackingPickable = data.Pickable.IsValid();
	mScanTime = 0.0f;
	RefreshKeyText();
	RefreshCardText();
	UpdateTarget();
	RefreshVisibility();

	if (const auto* world = GetWorld())
		world->GetTimerManager().SetTimer(mTypingTimer, this, &ThisClass::OnTypingTimer, SCAN_TICK_RATE, true);
}

void UVisorPickupScanWidget::OnHidePickupPrompt_Implementation()
{
	mHasTarget = false;
	StopTyping();
	RefreshVisibility();
}

void UVisorPickupScanWidget::OnSuitModeChanged_Implementation(ESuitMode suitMode)
{
	Super::OnSuitModeChanged_Implementation(suitMode);
	RefreshVisibility();
}

bool UVisorPickupScanWidget::IsScanVisible() const
{
	return mIsScanVisible && !IsPickableGone();
}

bool UVisorPickupScanWidget::IsPickableGone() const
{
	if (!mIsTrackingPickable)
		return false;
	const auto* pickable = mData.Pickable.Get();
	return !pickable || pickable->GetAttachParentActor() != nullptr;
}

bool UVisorPickupScanWidget::AreBoxMarksVisible() const
{
	return mAreBoxMarksVisible && mBoxMarkPoints.Num() == 8;
}

void UVisorPickupScanWidget::UpdateTarget()
{
	const auto* playerController = GetOwningPlayer();
	mIsTargetOnScreen = playerController && ProjectToVisor(*playerController, mData.Location, mBracketsPosition);
	if (!mIsTargetOnScreen)
		return;
	mIsTargetOnScreen = mBracketsPosition.X >= 0.0f && mBracketsPosition.X <= 1.0f && mBracketsPosition.Y >= 0.0f && mBracketsPosition.Y <= 1.0f;

	const auto* cameraManager = playerController->PlayerCameraManager.Get();
	if (mDistanceText && cameraManager)
	{
		const auto meters = FMath::RoundToInt(FVector::Distance(cameraManager->GetCameraLocation(), mData.Location) / 100.0f);
		mDistanceText->SetText(FText::FromString(FString::Printf(TEXT("%d m"), meters)));
	}

	// The object's box seen from the camera: its corners on the visor, and the visor box around them.
	// A corner behind the camera means the object is right in front of the visor: no marks then.
	auto boxData = mData;
	if (boxData.Extent.IsNearlyZero())
		boxData.Extent = SCAN_DEFAULT_EXTENT;
	mBracketsBox = FBox2D(mBracketsPosition, mBracketsPosition);
	mBoxMarkPoints.Reset();
	mAreBoxMarksVisible = true;
	for (const auto& corner : UGameplayBlueprintFunctionLibrary::GetPickupBoxCorners(boxData))
	{
		FVector2D cornerUV;
		if (!ProjectToVisor(*playerController, corner, cornerUV))
		{
			mAreBoxMarksVisible = false;
			mBoxMarkPoints.Reset();
			mBracketsBox = FBox2D(mBracketsPosition, mBracketsPosition);
			break;
		}
		mBoxMarkPoints.Add(cornerUV);
		mBracketsBox += cornerUV;
	}
	if (mBoxMarks)
	{
		// Strokes of the edges at the back of the box stay hidden, as in an opaque box.
		const auto visibleEdges = cameraManager
			? UGameplayBlueprintFunctionLibrary::GetPickupBoxVisibleEdges(boxData, cameraManager->GetCameraLocation())
			: TArray<uint8>();
		mBoxMarks->SetPoints(mBoxMarkPoints, visibleEdges);
		mBoxMarks->SetVisibility(mAreBoxMarksVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	PlaceOnVisor();
}

void UVisorPickupScanWidget::PlaceOnVisor()
{
	// Far objects project tiny: keep the card off the object.
	const auto visorSize = GetCachedGeometry().GetLocalSize();
	const auto minSizeUV = visorSize.X > 0.0f && visorSize.Y > 0.0f
		? FVector2D(SCAN_BRACKETS_MIN_SIZE / visorSize.X, SCAN_BRACKETS_MIN_SIZE / visorSize.Y)
		: FVector2D::ZeroVector;
	const auto centre = mBracketsBox.GetCenter();
	const auto halfSize = FVector2D::Max(mBracketsBox.GetExtent(), minSizeUV * 0.5f);
	const auto boxMin = FVector2D::Clamp(centre - halfSize, FVector2D::ZeroVector, FVector2D::UnitVector);
	const auto boxMax = FVector2D::Clamp(centre + halfSize, FVector2D::ZeroVector, FVector2D::UnitVector);

	// The room of the whole group, not of the text typed so far: the card must not jump while it types.
	const auto visorWidth = visorSize.X > 0.0 ? visorSize.X : SCAN_DEFAULT_VISOR_WIDTH;
	const auto roomNeeded = SCAN_LEADER_GROUP_SIZE.X + (mIsCardOnLeft ? SCAN_CARD_SIDE_MARGIN : 0.0);
	const auto isCardOnLeft = (1.0 - boxMax.X) * visorWidth < roomNeeded && boxMin.X > 1.0 - boxMax.X;
	if (isCardOnLeft != mIsCardOnLeft)
	{
		mIsCardOnLeft = isCardOnLeft;
		PlaceLeader();
	}

	if (mDistanceSlot)
	{
		mDistanceSlot->SetAnchors(FAnchors(centre.X, boxMax.Y));
		mDistanceSlot->SetPosition(FVector2D(0.0f, 6.0f));
	}
	if (mLeaderSlot)
	{
		mLeaderSlot->SetAnchors(FAnchors(mIsCardOnLeft ? boxMin.X : boxMax.X, boxMin.Y));
		mLeaderSlot->SetPosition(FVector2D::ZeroVector);
	}
}

void UVisorPickupScanWidget::PlaceLeader()
{
	if (!mLeaderSlot)
		return;

	// From the corner of the box: the diagonal, the horizontal and the card, away from the object.
	const auto side = mIsCardOnLeft ? -1.0 : 1.0;
	const auto nearSide = mIsCardOnLeft ? 1.0 : 0.0;
	const auto start = FVector2D(SCAN_LEADER_GROUP_SIZE.X * nearSide, SCAN_LEADER_GROUP_SIZE.Y);
	const auto elbow = start + FVector2D(SCAN_LEADER_DIAGONAL * side, -SCAN_LEADER_DIAGONAL);
	const auto nearCentre = FVector2D(nearSide, 0.5);

	mLeaderSlot->SetAlignment(FVector2D(nearSide, 1.0));
	auto* diagonalSlot = CastChecked<UCanvasPanelSlot>(mLeaderDiagonal->Slot);
	diagonalSlot->SetAlignment(nearCentre);
	diagonalSlot->SetPosition(start);
	mLeaderDiagonal->SetRenderTransformPivot(nearCentre);
	mLeaderDiagonal->SetRenderTransformAngle(-45.0 * side);
	auto* horizontalSlot = CastChecked<UCanvasPanelSlot>(mLeaderHorizontal->Slot);
	horizontalSlot->SetAlignment(nearCentre);
	horizontalSlot->SetPosition(elbow);
	auto* cardSlot = CastChecked<UCanvasPanelSlot>(mCard->Slot);
	cardSlot->SetAlignment(nearCentre);
	cardSlot->SetPosition(elbow + FVector2D(SCAN_LEADER_HORIZONTAL * side, 0.0));
}

void UVisorPickupScanWidget::RefreshKeyText()
{
	if (mKeyText)
		mKeyText->SetText(UGameplayBlueprintFunctionLibrary::GetInputKeyLabel(GetOwningPlayerPawn(),
			GET_FUNCTION_NAME_CHECKED(ACharacterBase, OnInputActionPickUp), KeyLabel));
}

FText UVisorPickupScanWidget::GetKeyText() const
{
	return mKeyText ? mKeyText->GetText() : FText::GetEmpty();
}

void UVisorPickupScanWidget::RefreshVisibility()
{
	mIsScanVisible = UGameplayBlueprintFunctionLibrary::ShouldShowPickupScan(GetSuitMode(), mHasTarget && !IsPickableGone());
	// Behind the camera or off screen: still scanning, just nothing to draw.
	const auto isDrawn = mIsScanVisible && mIsTargetOnScreen;
	if (mGroup)
		mGroup->SetVisibility(isDrawn ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UVisorPickupScanWidget::RefreshCardText()
{
	if (mScanTime < IdentifyTime)
	{
		mCardText = SCAN_IDENTIFYING_TEXT;
	}
	else
	{
		// Pickable names are asset-like ("AssaultRifle"): show them as "Assault Rifle".
		const auto objectName = mData.Name.IsNone() ? FString() : FName::NameToDisplayString(mData.Name.ToString(), false);
		const auto fullText = FString::Printf(TEXT("%s\nx%d"), *objectName, mData.Value);
		const auto numTypedChars = FMath::FloorToInt((mScanTime - IdentifyTime) * TypingSpeed);
		mCardText = fullText.Left(numTypedChars);
		if (numTypedChars >= fullText.Len())
			StopTyping();
	}

	FString title;
	FString detail;
	if (!mCardText.Split(TEXT("\n"), &title, &detail))
		title = mCardText;
	if (mCardTitleText)
		mCardTitleText->SetText(FText::FromString(title));
	if (mCardDetailText)
		mCardDetailText->SetText(FText::FromString(detail));
}

void UVisorPickupScanWidget::OnTypingTimer()
{
	mScanTime += SCAN_TICK_RATE;
	RefreshCardText();
}

void UVisorPickupScanWidget::StopTyping()
{
	if (const auto* world = GetWorld())
		world->GetTimerManager().ClearTimer(mTypingTimer);
}

void UVisorPickupScanWidget::ApplyModeColours()
{
	for (const auto& line : mAccentLines)
	{
		if (line)
			line->SetBrushColor(mAccent);
	}
	if (mBoxMarks)
		mBoxMarks->SetColor(mAccent);
	if (mCard)
		mCard->SetBrush(visor::MakeRoundedBrush(mPanelFill, visor::WithAlpha(mAccent, 0.8f), 1.5f, SCAN_CARD_RADIUS));
}
