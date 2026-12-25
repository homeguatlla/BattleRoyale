#include "VisorInventoryWidget.h"

#include "VisorDissolve.h"
#include "VisorLayer.h"
#include "VisorStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Engine/Texture2D.h"
#include "Components/TextBlock.h"
#include "Components/Spacer.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace
{
	// Layout in visor UV (0..1 of the flat visor). Two wings on the sides, where the visor curves like the
	// health and weapon modules, above them; the centre and the crosshair stay clear.
	const FBox2D INVENTORY_VISOR_LEFT_WING_RECT(FVector2D(0.04f, 0.16f), FVector2D(0.30f, 0.74f));
	const FBox2D INVENTORY_VISOR_RIGHT_WING_RECT(FVector2D(0.70f, 0.16f), FVector2D(0.96f, 0.74f));
	// Inner margin of the wings.
	constexpr float INVENTORY_VISOR_WING_PADDING = 0.02f;
	constexpr float INVENTORY_VISOR_LEFT = 0.04f + INVENTORY_VISOR_WING_PADDING;
	constexpr float INVENTORY_VISOR_RIGHT_WING_LEFT = 0.70f + INVENTORY_VISOR_WING_PADDING;
	constexpr float INVENTORY_VISOR_WING_CONTENT_WIDTH = 0.26f - 2.0f * INVENTORY_VISOR_WING_PADDING;
	constexpr float INVENTORY_VISOR_SLOTS_TOP = 0.29f;
	// Left wing: the stowed weapons, one above the other.
	constexpr float INVENTORY_VISOR_WEAPON_HEIGHT = 0.19f;
	constexpr float INVENTORY_VISOR_WEAPON_GAP = 0.02f;
	// Right wing: the items, three per row.
	constexpr int32 INVENTORY_VISOR_ITEMS_PER_ROW = 3;
	constexpr float INVENTORY_VISOR_ITEM_GAP = 0.01f;
	constexpr float INVENTORY_VISOR_ITEM_WIDTH =
		(INVENTORY_VISOR_WING_CONTENT_WIDTH - (INVENTORY_VISOR_ITEMS_PER_ROW - 1) * INVENTORY_VISOR_ITEM_GAP) / INVENTORY_VISOR_ITEMS_PER_ROW;
	// Taller than wide: room for the tag, the name, the icon and the amount.
	constexpr float INVENTORY_VISOR_ITEM_HEIGHT = 0.15f;
	// The items start higher than the weapons: the right wing has no title.
	constexpr float INVENTORY_VISOR_ITEMS_TOP = 0.215f;
	constexpr float INVENTORY_VISOR_ITEM_ROW_STEP = INVENTORY_VISOR_ITEM_HEIGHT + 0.015f;
	// Detail card: hangs from the hovered slot towards the centre, next to its wing.
	const FVector2D INVENTORY_VISOR_DETAIL_SIZE(0.15f, 0.18f);
	constexpr float INVENTORY_VISOR_DETAIL_GAP = 0.015f;
	const FVector2D INVENTORY_VISOR_TITLE_POSITION(INVENTORY_VISOR_LEFT, 0.185f);
	const FVector2D INVENTORY_VISOR_WEAPONS_LABEL_POSITION(INVENTORY_VISOR_LEFT, 0.245f);
	const FVector2D INVENTORY_VISOR_ITEMS_LABEL_POSITION(INVENTORY_VISOR_RIGHT_WING_LEFT, 0.185f);
	// Between "OBJETOS" and the count.
	constexpr float INVENTORY_VISOR_CAPACITY_GAP = 10.0f;
	// Leader line: drops from the slot into the gap under its row, then runs to the card.
	constexpr float INVENTORY_VISOR_LEADER_DROP = 0.0075f;
	constexpr float INVENTORY_VISOR_LEADER_WIDTH = 2.0f;
	// The card reaches at least this far below the leader line.
	constexpr float INVENTORY_VISOR_LEADER_CARD_MARGIN = 0.015f;
	constexpr float INVENTORY_VISOR_HINT_ALPHA = 0.45f;
	// Item slot taken by a stowed weapon.
	constexpr float INVENTORY_VISOR_LOCKED_ALPHA = 0.2f;
	// Released before the drop: the dissolve rewinds this many times faster than it advanced.
	constexpr float INVENTORY_VISOR_DISSOLVE_REWIND_SPEED = 4.0f;
	// Space kept under the label for the amount.
	constexpr float INVENTORY_VISOR_DROP_LABEL_BOTTOM = 34.0f;
	constexpr float INVENTORY_VISOR_DROP_LABEL_SIDE = 6.0f;

	constexpr float INVENTORY_VISOR_INPUT_INTERVAL = 1.0f / 60.0f;
	constexpr float INVENTORY_VISOR_DROP_HOLD_TIME = 1.0f;
	constexpr float INVENTORY_VISOR_SLOT_RADIUS = 6.0f;
	// Box the icon is fitted into (keeps its aspect).
	const FVector2D INVENTORY_VISOR_WEAPON_ICON_SIZE(300.0f, 100.0f);
	// Item icons are drawn at this size whatever their texture size (small textures were left tiny).
	const FVector2D INVENTORY_VISOR_ITEM_ICON_SIZE(44.0f, 44.0f);
	// Same panels as the other visor modules (PANEL_FILL of the mode, accent outline): the scene stays visible.
	constexpr float INVENTORY_VISOR_WING_RADIUS = 18.0f;
	constexpr float INVENTORY_VISOR_WING_OUTLINE = 2.0f;
	// Slots over the wing: a bit lighter so the wing fill does not add up to a dark block.
	constexpr float INVENTORY_VISOR_SLOT_FILL_SCALE = 0.8f;
	constexpr float INVENTORY_VISOR_EMPTY_FILL_SCALE = 0.35f;
	constexpr float INVENTORY_VISOR_EMPTY_OUTLINE_ALPHA = 0.35f;
	// Covers the item being dropped while it dissolves.
	// visor::INK at 0.9 (literal: another file's globals are not initialised yet at static init).
	const FLinearColor INVENTORY_VISOR_DISSOLVE_COVER = FLinearColor::FromSRGBColor(FColor(0x04, 0x18, 0x2C, 230));
	constexpr float INVENTORY_VISOR_GLOW_SPREAD = 6.0f;
	constexpr float INVENTORY_VISOR_GLOW_ALPHA = 0.18f;
	constexpr float INVENTORY_VISOR_HOVER_GLOW_ALPHA = 0.4f;
	constexpr float INVENTORY_VISOR_ICON_ALPHA = 0.9f;
	// Same text look as the other visor modules: bold faces with a soft shadow.
	const FVector2D INVENTORY_VISOR_TEXT_SHADOW_OFFSET(0.0f, 1.0f);
	const FLinearColor INVENTORY_VISOR_TEXT_SHADOW(0.0f, 0.0f, 0.0f, 0.6f);
}

UVisorInventoryWidget::UVisorInventoryWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// The whole visor: the slots are placed in visor UV.
	Anchors = FAnchors(0.0f, 0.0f, 1.0f, 1.0f);
	Alignment = FVector2D::ZeroVector;
	Position = FVector2D::ZeroVector;
	SetVisibility(ESlateVisibility::Collapsed);

	mDropHold.Duration = INVENTORY_VISOR_DROP_HOLD_TIME;
	mSlots.SetNum(NUM_WEAPON_SLOTS + NUM_ITEM_SLOTS);
	for (int32 i = 0; i < NUM_WEAPON_SLOTS; ++i)
	{
		const FVector2D topLeft(INVENTORY_VISOR_LEFT, INVENTORY_VISOR_SLOTS_TOP + i * (INVENTORY_VISOR_WEAPON_HEIGHT + INVENTORY_VISOR_WEAPON_GAP));
		mSlotRects.Add(FBox2D(topLeft, topLeft + FVector2D(INVENTORY_VISOR_WING_CONTENT_WIDTH, INVENTORY_VISOR_WEAPON_HEIGHT)));
	}
	for (int32 i = 0; i < NUM_ITEM_SLOTS; ++i)
	{
		const FVector2D topLeft(INVENTORY_VISOR_RIGHT_WING_LEFT + (i % INVENTORY_VISOR_ITEMS_PER_ROW) * (INVENTORY_VISOR_ITEM_WIDTH + INVENTORY_VISOR_ITEM_GAP),
			INVENTORY_VISOR_ITEMS_TOP + (i / INVENTORY_VISOR_ITEMS_PER_ROW) * INVENTORY_VISOR_ITEM_ROW_STEP);
		mSlotRects.Add(FBox2D(topLeft, topLeft + FVector2D(INVENTORY_VISOR_ITEM_WIDTH, INVENTORY_VISOR_ITEM_HEIGHT)));
	}
}

void UVisorInventoryWidget::ShowInventory(const FInventoryView& view)
{
	const auto wasShown = mIsShown;
	for (int32 i = 0; i < mSlots.Num(); ++i)
	{
		const auto isWeapon = i < NUM_WEAPON_SLOTS;
		const auto& source = isWeapon ? view.WeaponSlots : view.ItemSlots;
		const auto sourceIndex = isWeapon ? i : i - NUM_WEAPON_SLOTS;
		mSlots[i] = source.IsValidIndex(sourceIndex) ? source[sourceIndex] : FInventorySlotView();
	}
	mCapacity = view.Capacity;
	mPendingDropIds.RemoveAll([this](int32 itemId)
	{
		return !mSlots.ContainsByPredicate([itemId](const FInventorySlotView& slotView) { return slotView.Id == itemId; });
	});
	for (const auto itemId : mPendingDropIds)
		RemoveItemFromSlots(itemId);
	// A refresh can take the item being dropped away.
	if (const auto* dropView = GetSlotView(mDropSlot); !dropView || dropView->IsEmpty())
		CancelDrop();
	// The dropped item left its slot: nothing left to dissolve.
	if (const auto* dissolveView = GetSlotView(mDissolveSlot); !dissolveView || dissolveView->IsEmpty())
		mDissolveProgress = 0.0f;

	mIsShown = true;
	SetVisibility(ESlateVisibility::HitTestInvisible);

	if (!wasShown)
	{
		// Only real mouse moves and clicks from now on change the pointer.
		mWasLeftDown = false;
		mWasRightDown = false;
		mLastMouseVisorUV = FVector2D(-1.0);
		if (auto* playerController = GetOwningPlayer())
		{
			mWasLeftDown = playerController->IsInputKeyDown(EKeys::LeftMouseButton);
			mWasRightDown = playerController->IsInputKeyDown(EKeys::RightMouseButton);
		}
		PollMouse();

		if (const auto* world = GetWorld())
		{
			mLastInputTime = world->GetTimeSeconds();
			world->GetTimerManager().SetTimer(mInputTimer, this, &ThisClass::OnInputTimer, INVENTORY_VISOR_INPUT_INTERVAL, true);
		}
	}
	Refresh();
}

void UVisorInventoryWidget::HideInventory()
{
	mIsShown = false;
	SetVisibility(ESlateVisibility::Collapsed);
	CancelDrop();
	// Opening it again shows what the bag really has, in case a drop was refused.
	mPendingDropIds.Reset();
	mDissolveProgress = 0.0f;
	mDissolveSlot = INDEX_NONE;
	mLeftPressedSlot = INDEX_NONE;
	mHoveredSlot = INDEX_NONE;
	if (const auto* world = GetWorld())
		world->GetTimerManager().ClearTimer(mInputTimer);
	Refresh();
}

FText UVisorInventoryWidget::GetSlotNameText(int32 slotIndex) const
{
	const auto* slotView = GetSlotView(slotIndex);
	return slotView && !slotView->IsEmpty() ? FText::FromName(slotView->Name) : FText::GetEmpty();
}

FText UVisorInventoryWidget::GetSlotValueText(int32 slotIndex) const
{
	const auto* slotView = GetSlotView(slotIndex);
	return slotView && !slotView->IsEmpty() ? FText::AsNumber(slotView->Value) : FText::GetEmpty();
}

bool UVisorInventoryWidget::IsSlotLocked(int32 slotIndex) const
{
	const auto* slotView = GetSlotView(slotIndex);
	return slotView && slotView->IsLocked;
}

FText UVisorInventoryWidget::GetCapacityText() const
{
	if (mCapacity <= 0)
		return FText::GetEmpty();
	// Stowed weapons share the bag with the items.
	const auto numUsed = mSlots.FilterByPredicate([](const FInventorySlotView& slotView) { return !slotView.IsEmpty(); }).Num();
	return FText::FromString(FString::Printf(TEXT("%d/%d"), numUsed, mCapacity));
}

UTexture2D* UVisorInventoryWidget::GetSlotIcon(int32 slotIndex) const
{
	if (!mSlotIcons.IsValidIndex(slotIndex) || mSlotIcons[slotIndex]->GetVisibility() == ESlateVisibility::Collapsed)
		return nullptr;
	return Cast<UTexture2D>(mSlotIcons[slotIndex]->GetBrush().GetResourceObject());
}

FBox2D UVisorInventoryWidget::GetSlotVisorRect(int32 slotIndex) const
{
	return mSlotRects.IsValidIndex(slotIndex) ? mSlotRects[slotIndex] : FBox2D(ForceInit);
}

FBox2D UVisorInventoryWidget::GetWingVisorRect(int32 slotIndex) const
{
	return slotIndex < NUM_WEAPON_SLOTS ? INVENTORY_VISOR_LEFT_WING_RECT : INVENTORY_VISOR_RIGHT_WING_RECT;
}

TArray<FVector2D> UVisorInventoryWidget::GetLeaderVisorPoints() const
{
	if (!IsDetailVisible())
		return {};

	const auto slotRect = GetSlotVisorRect(mHoveredSlot);
	const auto cardRect = GetDetailVisorRect(mHoveredSlot);
	const FVector2D start(slotRect.GetCenter().X, slotRect.Max.Y);
	const FVector2D elbow(start.X, start.Y + INVENTORY_VISOR_LEADER_DROP);
	const auto cardEdge = mHoveredSlot < NUM_WEAPON_SLOTS ? cardRect.Min.X : cardRect.Max.X;
	return { start, elbow, FVector2D(cardEdge, elbow.Y) };
}

FText UVisorInventoryWidget::GetSlotDrawnNameText(int32 slotIndex) const
{
	return mSlotNames.IsValidIndex(slotIndex) ? mSlotNames[slotIndex]->GetText() : FText::GetEmpty();
}

FText UVisorInventoryWidget::GetSlotHintText(int32 slotIndex) const
{
	const auto* slotView = slotIndex < NUM_WEAPON_SLOTS ? GetSlotView(slotIndex) : nullptr;
	return slotView && slotView->IsEmpty() ? FText::FromString(TEXT("VACÍO")) : FText::GetEmpty();
}

void UVisorInventoryWidget::SetPointerVisorPoint(const FVector2D& visorUV)
{
	SetHoveredSlot(mSlotRects.IndexOfByPredicate([&visorUV](const FBox2D& rect) { return rect.IsInside(visorUV); }));
}

void UVisorInventoryWidget::PressPointer(const FKey& button)
{
	if (button == EKeys::LeftMouseButton)
	{
		mLeftPressedSlot = mHoveredSlot;
	}
	else if (button == EKeys::RightMouseButton)
	{
		const auto* slotView = GetSlotView(mHoveredSlot);
		if (!slotView || slotView->IsEmpty())
			return;
		mDropSlot = mHoveredSlot;
		mDropHold.Press();
		mDissolveSlot = mDropSlot;
		mDissolveProgress = 0.0f;
		RefreshDissolve();
	}
}

void UVisorInventoryWidget::ReleasePointer(const FKey& button)
{
	if (button == EKeys::LeftMouseButton)
	{
		const auto* slotView = mLeftPressedSlot == mHoveredSlot ? GetSlotView(mHoveredSlot) : nullptr;
		mLeftPressedSlot = INDEX_NONE;
		if (slotView && !slotView->IsEmpty() && slotView->IsEquippable)
			OnEquipRequested.Broadcast(slotView->Id);
	}
	else if (button == EKeys::RightMouseButton)
	{
		CancelDrop();
	}
}

bool UVisorInventoryWidget::IsDetailVisible() const
{
	const auto* slotView = GetSlotView(mHoveredSlot);
	return mIsShown && slotView && !slotView->IsEmpty();
}

FText UVisorInventoryWidget::GetDetailNameText() const
{
	return IsDetailVisible() ? GetSlotNameText(mHoveredSlot) : FText::GetEmpty();
}

FText UVisorInventoryWidget::GetDetailActionsText() const
{
	const auto* slotView = IsDetailVisible() ? GetSlotView(mHoveredSlot) : nullptr;
	if (!slotView)
		return FText::GetEmpty();

	const auto drop = FString(TEXT("Mantener clic der. · Soltar"));
	return FText::FromString(slotView->IsEquippable ? FString(TEXT("Clic izq. · Equipar\n")) + drop : drop);
}

TSharedRef<SWidget> UVisorInventoryWidget::RebuildWidget()
{
	if (!WidgetTree)
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	if (!WidgetTree->RootWidget)
		BuildTree();
	return Super::RebuildWidget();
}

void UVisorInventoryWidget::NativeDestruct()
{
	if (const auto* world = GetWorld())
		world->GetTimerManager().ClearTimer(mInputTimer);
	Super::NativeDestruct();
}

void UVisorInventoryWidget::ApplyModeColours()
{
	Refresh();
}

void UVisorInventoryWidget::BuildTree()
{
	mCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = mCanvas;

	for (const auto& wingRect : { INVENTORY_VISOR_LEFT_WING_RECT, INVENTORY_VISOR_RIGHT_WING_RECT })
	{
		UBorder* wing = nullptr;
		UBorder* wingGlow = nullptr;
		AddPanel(mCanvas, wingRect, wing, wingGlow);
		mWingPanels.Add(wing);
		mWingGlows.Add(wingGlow);
	}

	auto addLabel = [this](const TCHAR* text, float size, const FVector2D& position) -> UTextBlock*
	{
		auto* label = AddText(TEXT("ChakraPetch-Bold"), size, visor::TEXT_SUB);
		label->SetText(FText::FromString(text));
		auto* labelSlot = mCanvas->AddChildToCanvas(label);
		labelSlot->SetAnchors(FAnchors(position.X, position.Y));
		labelSlot->SetAutoSize(true);
		labelSlot->SetPosition(FVector2D::ZeroVector);
		return label;
	};
	mTitle = addLabel(TEXT("INVENTARIO"), 22, INVENTORY_VISOR_TITLE_POSITION);
	addLabel(TEXT("ARMAS GUARDADAS"), 14, INVENTORY_VISOR_WEAPONS_LABEL_POSITION);

	// One row, so the count follows the title whatever the window size.
	auto* itemsHeader = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ItemsHeader"));
	auto* headerSlot = mCanvas->AddChildToCanvas(itemsHeader);
	headerSlot->SetAnchors(FAnchors(INVENTORY_VISOR_ITEMS_LABEL_POSITION.X, INVENTORY_VISOR_ITEMS_LABEL_POSITION.Y));
	headerSlot->SetAutoSize(true);
	headerSlot->SetPosition(FVector2D::ZeroVector);
	auto* itemsLabel = AddText(TEXT("ChakraPetch-Bold"), 14, visor::TEXT_SUB);
	itemsLabel->SetText(FText::FromString(TEXT("OBJETOS")));
	itemsHeader->AddChildToHorizontalBox(itemsLabel);
	mCapacityLabel = AddText(TEXT("ChakraPetch-Bold"), 14, visor::TEXT_SUB);
	itemsHeader->AddChildToHorizontalBox(mCapacityLabel)->SetPadding(FMargin(INVENTORY_VISOR_CAPACITY_GAP, 0.0f, 0.0f, 0.0f));

	for (int32 i = 0; i < mSlotRects.Num(); ++i)
		AddSlot(mCanvas, mSlotRects[i], i < NUM_WEAPON_SLOTS);

	// Over the slots: the slot being dropped dissolves under a scan line.
	mDissolveHolder = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Dissolve"));
	mCanvas->AddChildToCanvas(mDissolveHolder);
	mDissolve = WidgetTree->ConstructWidget<UVisorDissolve>(UVisorDissolve::StaticClass());
	auto* dissolveSlot = mDissolveHolder->AddChildToOverlay(mDissolve);
	dissolveSlot->SetHorizontalAlignment(HAlign_Fill);
	dissolveSlot->SetVerticalAlignment(VAlign_Fill);
	mDropLabel = AddText(TEXT("ChakraPetch-Bold"), 12, visor::DANGER, TEXT("DropLabel"));
	mDropLabel->SetText(FText::FromString(TEXT("SOLTANDO")));
	auto* labelSlot = mDissolveHolder->AddChildToOverlay(WrapInShrinkBox(mDropLabel));
	labelSlot->SetHorizontalAlignment(HAlign_Center);
	labelSlot->SetVerticalAlignment(VAlign_Bottom);
	labelSlot->SetPadding(FMargin(INVENTORY_VISOR_DROP_LABEL_SIDE, 0.0f, INVENTORY_VISOR_DROP_LABEL_SIDE, INVENTORY_VISOR_DROP_LABEL_BOTTOM));
	mDissolveHolder->SetVisibility(ESlateVisibility::Collapsed);

	for (auto** line : { &mLeaderVertical, &mLeaderHorizontal })
	{
		*line = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		(*line)->SetColorAndOpacity(visor::HIGHLIGHT);
		(*line)->SetVisibility(ESlateVisibility::Collapsed);
		mCanvas->AddChildToCanvas(*line);
	}

	mDetailPanel = AddPanel(mCanvas, GetDetailVisorRect(0), mDetail, mDetailGlow);
	mDetail->SetPadding(FMargin(16.0f, 14.0f));
	auto* detailBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	mDetail->SetContent(detailBox);
	mDetailName = AddText(TEXT("ChakraPetch-Bold"), 20, visor::TEXT_MAIN);
	mDetailSub = AddText(TEXT("ChakraPetch-Bold"), 13, visor::TEXT_SUB);
	mDetailActions = AddText(TEXT("ChakraPetch-Bold"), 14, visor::TEXT_MAIN);
	for (auto* text : { mDetailName, mDetailSub, mDetailActions })
		text->SetAutoWrapText(true);
	detailBox->AddChildToVerticalBox(mDetailName);
	detailBox->AddChildToVerticalBox(mDetailSub)->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f));
	auto* spacerSlot = detailBox->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass()));
	spacerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	detailBox->AddChildToVerticalBox(mDetailActions);

	Refresh();
}

void UVisorInventoryWidget::AddSlot(UCanvasPanel* canvas, const FBox2D& visorRect, bool isWeapon)
{
	UBorder* border = nullptr;
	UBorder* glow = nullptr;
	AddPanel(canvas, visorRect, border, glow);
	border->SetPadding(isWeapon ? FMargin(10.0f, 8.0f) : FMargin(6.0f));
	// Nothing is drawn over the border.
	border->SetClipping(EWidgetClipping::ClipToBounds);
	mSlotGlows.Add(glow);

	auto* icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	icon->SetVisibility(ESlateVisibility::Collapsed);
	auto* iconScale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	iconScale->SetStretch(EStretch::ScaleToFit);
	iconScale->SetContent(icon);
	auto* iconSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	const auto& iconBox = isWeapon ? INVENTORY_VISOR_WEAPON_ICON_SIZE : INVENTORY_VISOR_ITEM_ICON_SIZE;
	if (isWeapon)
	{
		iconSize->SetMaxDesiredWidth(iconBox.X);
		iconSize->SetMaxDesiredHeight(iconBox.Y);
	}
	else
	{
		iconSize->SetWidthOverride(iconBox.X);
		iconSize->SetHeightOverride(iconBox.Y);
	}
	iconSize->SetContent(iconScale);

	auto* tag = AddText(TEXT("ChakraPetch-Bold"), 11, visor::TEXT_SUB);
	tag->SetText(FText::FromString(TEXT("AUTO")));
	auto* name = AddText(TEXT("ChakraPetch-Bold"), isWeapon ? 18 : 13, visor::TEXT_MAIN);
	auto* value = AddText(TEXT("ChakraPetch-Bold"), isWeapon ? 32 : 24, visor::TEXT_MAIN);

	auto* box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	box->AddChildToVerticalBox(WrapInShrinkBox(tag));
	box->AddChildToVerticalBox(WrapInShrinkBox(name));
	if (isWeapon)
	{
		// Texts on the left, icon on the right under the name.
		auto* overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		border->SetContent(overlay);
		auto* textsSlot = overlay->AddChildToOverlay(box);
		textsSlot->SetHorizontalAlignment(HAlign_Fill);
		textsSlot->SetVerticalAlignment(VAlign_Fill);
		auto* fillSlot = box->AddChildToVerticalBox(WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass()));
		fillSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		box->AddChildToVerticalBox(value);

		auto* iconSlot = overlay->AddChildToOverlay(iconSize);
		iconSlot->SetHorizontalAlignment(HAlign_Right);
		iconSlot->SetVerticalAlignment(VAlign_Center);
		iconSlot->SetPadding(FMargin(0.0f, 24.0f, 4.0f, 0.0f));

		auto* hint = AddText(TEXT("ChakraPetch-Bold"), 14, visor::WithAlpha(visor::TEXT_SUB, INVENTORY_VISOR_HINT_ALPHA));
		auto* hintSlot = overlay->AddChildToOverlay(hint);
		hintSlot->SetHorizontalAlignment(HAlign_Center);
		hintSlot->SetVerticalAlignment(VAlign_Center);
		mWeaponHints.Add(hint);
	}
	else
	{
		// Name on top; icon and amount share the bottom row. The icon shrinks if the row is too narrow.
		border->SetContent(box);
		auto* bottomRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		auto* rowSlot = box->AddChildToVerticalBox(bottomRow);
		rowSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		rowSlot->SetVerticalAlignment(VAlign_Bottom);
		auto* iconSlot = bottomRow->AddChildToHorizontalBox(iconSize);
		iconSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		iconSlot->SetHorizontalAlignment(HAlign_Left);
		iconSlot->SetVerticalAlignment(VAlign_Center);
		bottomRow->AddChildToHorizontalBox(value)->SetVerticalAlignment(VAlign_Bottom);
	}

	mSlotBorders.Add(border);
	mSlotNames.Add(name);
	mSlotValues.Add(value);
	mSlotTags.Add(tag);
	mSlotIcons.Add(icon);
}

UWidget* UVisorInventoryWidget::AddPanel(UCanvasPanel* canvas, const FBox2D& visorRect, UBorder*& outPanel, UBorder*& outGlow)
{
	// Same build as the other visor panels: a soft glow just outside a bordered panel.
	auto* overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	PlaceInVisorRect(overlay, canvas, visorRect);

	outGlow = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	auto* glowSlot = overlay->AddChildToOverlay(outGlow);
	glowSlot->SetHorizontalAlignment(HAlign_Fill);
	glowSlot->SetVerticalAlignment(VAlign_Fill);
	glowSlot->SetPadding(FMargin(-INVENTORY_VISOR_GLOW_SPREAD));

	outPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	auto* panelSlot = overlay->AddChildToOverlay(outPanel);
	panelSlot->SetHorizontalAlignment(HAlign_Fill);
	panelSlot->SetVerticalAlignment(VAlign_Fill);
	return overlay;
}

UWidget* UVisorInventoryWidget::WrapInShrinkBox(UWidget* content)
{
	auto* scaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	scaleBox->SetStretch(EStretch::ScaleToFit);
	scaleBox->SetStretchDirection(EStretchDirection::DownOnly);
	auto* contentSlot = CastChecked<UScaleBoxSlot>(scaleBox->AddChild(content));
	contentSlot->SetHorizontalAlignment(HAlign_Left);
	contentSlot->SetVerticalAlignment(VAlign_Top);
	return scaleBox;
}

UTextBlock* UVisorInventoryWidget::AddText(const TCHAR* fontFace, float size, const FLinearColor& colour, const FName& name)
{
	auto* text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), name);
	text->SetFont(visor::Font(fontFace, size));
	text->SetColorAndOpacity(FSlateColor(colour));
	// Dark drop shadow: the panels are translucent and the text must read over a bright scene.
	text->SetShadowOffset(INVENTORY_VISOR_TEXT_SHADOW_OFFSET);
	text->SetShadowColorAndOpacity(INVENTORY_VISOR_TEXT_SHADOW);
	return text;
}

void UVisorInventoryWidget::PlaceInVisorRect(UWidget* widget, UCanvasPanel* canvas, const FBox2D& visorRect)
{
	auto* canvasSlot = Cast<UCanvasPanelSlot>(widget->Slot);
	if (!canvasSlot)
		canvasSlot = canvas->AddChildToCanvas(widget);
	canvasSlot->SetAnchors(FAnchors(visorRect.Min.X, visorRect.Min.Y, visorRect.Max.X, visorRect.Max.Y));
	canvasSlot->SetOffsets(FMargin(0.0f));
	canvasSlot->SetAlignment(FVector2D::ZeroVector);
}

FBox2D UVisorInventoryWidget::GetDetailVisorRect(int32 slotIndex) const
{
	const auto slotRect = GetSlotVisorRect(slotIndex);
	const auto isLeftWing = slotIndex < NUM_WEAPON_SLOTS;
	const auto wingRect = GetWingVisorRect(slotIndex);
	const auto left = isLeftWing ? wingRect.Max.X + INVENTORY_VISOR_DETAIL_GAP
		: wingRect.Min.X - INVENTORY_VISOR_DETAIL_GAP - INVENTORY_VISOR_DETAIL_SIZE.X;
	// Level with the slot, lower on the tall weapon slots so the leader line still reaches it; kept within the wing height.
	const auto minBottom = slotRect.Max.Y + INVENTORY_VISOR_LEADER_DROP + INVENTORY_VISOR_LEADER_CARD_MARGIN;
	const auto top = FMath::Clamp(FMath::Max(slotRect.Min.Y, minBottom - INVENTORY_VISOR_DETAIL_SIZE.Y), wingRect.Min.Y, wingRect.Max.Y - INVENTORY_VISOR_DETAIL_SIZE.Y);
	const FVector2D topLeft(left, top);
	return FBox2D(topLeft, topLeft + INVENTORY_VISOR_DETAIL_SIZE);
}

const FInventorySlotView* UVisorInventoryWidget::GetSlotView(int32 slotIndex) const
{
	return mSlots.IsValidIndex(slotIndex) ? &mSlots[slotIndex] : nullptr;
}

void UVisorInventoryWidget::SetHoveredSlot(int32 slotIndex)
{
	if (slotIndex == mHoveredSlot)
		return;
	// Moving off the slot stops its drop.
	if (mDropSlot != INDEX_NONE && slotIndex != mDropSlot)
		CancelDrop();
	mHoveredSlot = slotIndex;
	Refresh();
}

void UVisorInventoryWidget::CancelDrop()
{
	// The dissolve stays on its slot and rewinds (OnInputTimer).
	mDropHold.Release();
	mDropSlot = INDEX_NONE;
}

void UVisorInventoryWidget::ConfirmDrop()
{
	const auto* slotView = GetSlotView(mDropSlot);
	if (!slotView || slotView->IsEmpty())
		return;

	const auto itemId = slotView->Id;
	CancelDrop();
	mDissolveProgress = 0.0f;
	mDissolveSlot = INDEX_NONE;
	mPendingDropIds.Add(itemId);
	RemoveItemFromSlots(itemId);
	Refresh();
	// Last: on the server the bag changes, and ShowInventory is called, inside this call.
	OnDropRequested.Broadcast(itemId);
}

void UVisorInventoryWidget::RemoveItemFromSlots(int32 itemId)
{
	auto slotIndex = mSlots.IndexOfByPredicate([itemId](const FInventorySlotView& slotView) { return slotView.Id == itemId; });
	if (slotIndex == INDEX_NONE)
		return;

	const auto isWeapon = slotIndex < NUM_WEAPON_SLOTS;
	const auto endIndex = isWeapon ? NUM_WEAPON_SLOTS : mSlots.Num();
	for (; slotIndex + 1 < endIndex && !mSlots[slotIndex + 1].IsEmpty(); ++slotIndex)
		mSlots[slotIndex] = mSlots[slotIndex + 1];
	mSlots[slotIndex] = FInventorySlotView();

	// The weapon was taking the capacity of an item slot.
	auto* lockedSlot = isWeapon ? mSlots.FindByPredicate([](const FInventorySlotView& slotView) { return slotView.IsLocked; }) : nullptr;
	if (lockedSlot)
		lockedSlot->IsLocked = false;
}

void UVisorInventoryWidget::Refresh()
{
	if (!mCanvas)
		return;

	const auto& accent = GetAccent();
	const auto& panelFill = GetPanelFill();
	const auto slotFill = visor::WithAlpha(panelFill, panelFill.A * INVENTORY_VISOR_SLOT_FILL_SCALE);
	for (int32 i = 0; i < mSlotBorders.Num(); ++i)
	{
		const auto& slotView = mSlots[i];
		const auto isEmpty = slotView.IsEmpty();
		const auto isLocked = slotView.IsLocked;
		const auto isHovered = i == mHoveredSlot && !isEmpty;
		const auto isDissolving = i == mDissolveSlot && mDissolveProgress > 0.0f && !isEmpty;
		const auto glowColour = isDissolving ? visor::DANGER : isHovered ? visor::HIGHLIGHT : accent;
		const auto outline = isDissolving ? visor::DANGER : isHovered ? visor::HIGHLIGHT
			: isLocked ? visor::WithAlpha(accent, INVENTORY_VISOR_LOCKED_ALPHA) : isEmpty ? visor::WithAlpha(accent, INVENTORY_VISOR_EMPTY_OUTLINE_ALPHA) : accent;
		const auto fill = isLocked ? visor::WithAlpha(slotFill, slotFill.A * INVENTORY_VISOR_LOCKED_ALPHA)
			: isEmpty ? visor::WithAlpha(slotFill, slotFill.A * INVENTORY_VISOR_EMPTY_FILL_SCALE) : slotFill;
		mSlotBorders[i]->SetBrush(visor::MakeRoundedBrush(fill, outline, isEmpty ? 1.0f : 2.0f, INVENTORY_VISOR_SLOT_RADIUS));
		mSlotGlows[i]->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent,
			visor::WithAlpha(glowColour, isEmpty ? 0.0f : isHovered || isDissolving ? INVENTORY_VISOR_HOVER_GLOW_ALPHA : INVENTORY_VISOR_GLOW_ALPHA),
			INVENTORY_VISOR_GLOW_SPREAD, INVENTORY_VISOR_SLOT_RADIUS + INVENTORY_VISOR_GLOW_SPREAD));
		auto drawnName = GetSlotNameText(i).ToString();
		int32 spaceIndex = INDEX_NONE;
		// The item slots are narrow: the second word goes below.
		if (i >= NUM_WEAPON_SLOTS && drawnName.FindChar(TEXT(' '), spaceIndex))
			drawnName[spaceIndex] = TEXT('\n');
		mSlotNames[i]->SetText(FText::FromString(drawnName));
		if (mWeaponHints.IsValidIndex(i))
			mWeaponHints[i]->SetText(GetSlotHintText(i));
		mSlotValues[i]->SetText(GetSlotValueText(i));
		// The tag says AUTO on ammo, and that a stowed weapon takes the slot.
		mSlotTags[i]->SetText(FText::FromString(isLocked ? TEXT("OCUPADO") : TEXT("AUTO")));
		mSlotTags[i]->SetVisibility((!isEmpty && slotView.IsAuto) || isLocked ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);

		auto* icon = mSlotIcons[i].Get();
		if (!isEmpty && slotView.Icon)
		{
			// Brush sized as the texture: the scale box fits it keeping its aspect.
			icon->SetBrushFromTexture(slotView.Icon, true);
			icon->SetColorAndOpacity(visor::WithAlpha(visor::TEXT_MAIN, INVENTORY_VISOR_ICON_ALPHA));
			icon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			icon->SetBrushResourceObject(nullptr);
			icon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (mTitle)
		mTitle->SetColorAndOpacity(FSlateColor(accent));
	if (mCapacityLabel)
		mCapacityLabel->SetText(GetCapacityText());
	for (int32 i = 0; i < mWingPanels.Num(); ++i)
	{
		mWingPanels[i]->SetBrush(visor::MakeRoundedBrush(panelFill, accent, INVENTORY_VISOR_WING_OUTLINE, INVENTORY_VISOR_WING_RADIUS));
		mWingGlows[i]->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(accent, INVENTORY_VISOR_GLOW_ALPHA),
			INVENTORY_VISOR_GLOW_SPREAD, INVENTORY_VISOR_WING_RADIUS + INVENTORY_VISOR_GLOW_SPREAD));
	}

	const auto isDetailVisible = IsDetailVisible();
	mDetailPanel->SetVisibility(isDetailVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (isDetailVisible)
	{
		const auto& slotView = mSlots[mHoveredSlot];
		PlaceInVisorRect(mDetailPanel, mCanvas, GetDetailVisorRect(mHoveredSlot));
		mDetail->SetBrush(visor::MakeRoundedBrush(panelFill, visor::HIGHLIGHT, 2.0f, INVENTORY_VISOR_SLOT_RADIUS));
		mDetailGlow->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(visor::HIGHLIGHT, INVENTORY_VISOR_GLOW_ALPHA),
			INVENTORY_VISOR_GLOW_SPREAD, INVENTORY_VISOR_SLOT_RADIUS + INVENTORY_VISOR_GLOW_SPREAD));
		mDetailName->SetText(GetDetailNameText());
		const auto kind = mHoveredSlot < NUM_WEAPON_SLOTS ? TEXT("ARMA") : slotView.IsAuto ? TEXT("MUNICIÓN · AUTO") : TEXT("OBJETO");
		mDetailSub->SetText(FText::FromString(FString::Printf(TEXT("%s\nx%d"), kind, slotView.Value)));
		mDetailActions->SetText(GetDetailActionsText());
	}
	RefreshLeader();
	RefreshDissolve();
}

void UVisorInventoryWidget::RefreshLeader()
{
	const auto points = GetLeaderVisorPoints();
	const auto lineVisibility = points.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;
	mLeaderVertical->SetVisibility(lineVisibility);
	mLeaderHorizontal->SetVisibility(lineVisibility);
	if (points.IsEmpty())
		return;

	// Stretched along the visor by the anchors, with a fixed width across.
	const auto& start = points[0];
	const auto& elbow = points[1];
	const auto& end = points[2];
	auto* verticalSlot = CastChecked<UCanvasPanelSlot>(mLeaderVertical->Slot);
	verticalSlot->SetAnchors(FAnchors(start.X, start.Y, start.X, elbow.Y));
	verticalSlot->SetOffsets(FMargin(-0.5f * INVENTORY_VISOR_LEADER_WIDTH, 0.0f, INVENTORY_VISOR_LEADER_WIDTH, 0.0f));
	auto* horizontalSlot = CastChecked<UCanvasPanelSlot>(mLeaderHorizontal->Slot);
	horizontalSlot->SetAnchors(FAnchors(FMath::Min(elbow.X, end.X), elbow.Y, FMath::Max(elbow.X, end.X), elbow.Y));
	horizontalSlot->SetOffsets(FMargin(0.0f, -0.5f * INVENTORY_VISOR_LEADER_WIDTH, 0.0f, INVENTORY_VISOR_LEADER_WIDTH));
}

void UVisorInventoryWidget::RefreshDissolve()
{
	if (!mDissolveHolder || !mCanvas)
		return;

	const auto isDissolving = mSlotRects.IsValidIndex(mDissolveSlot) && mDissolveProgress > 0.0f;
	mDissolveHolder->SetVisibility(isDissolving ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (isDissolving)
	{
		PlaceInVisorRect(mDissolveHolder, mCanvas, mSlotRects[mDissolveSlot]);
		mDissolve->SetColours(visor::DANGER, INVENTORY_VISOR_DISSOLVE_COVER);
		mDissolve->SetProgress(mDissolveProgress);
	}
}

void UVisorInventoryWidget::UpdateDissolve(float deltaTime)
{
	const auto wasDissolving = mDissolveProgress > 0.0f;
	if (mDropHold.IsHolding())
		mDissolveProgress = mDropHold.GetProgress();
	else if (mDissolveProgress > 0.0f)
		mDissolveProgress = FMath::Max(mDissolveProgress - deltaTime * INVENTORY_VISOR_DISSOLVE_REWIND_SPEED / INVENTORY_VISOR_DROP_HOLD_TIME, 0.0f);

	const auto isDissolving = mDissolveProgress > 0.0f;
	if (isDissolving != wasDissolving)
		Refresh();  // red outline on or off
	else if (isDissolving)
		RefreshDissolve();
}

void UVisorInventoryWidget::OnInputTimer()
{
	const auto* world = GetWorld();
	if (!world || !mIsShown)
		return;

	const auto now = world->GetTimeSeconds();
	const auto deltaTime = static_cast<float>(now - mLastInputTime);
	mLastInputTime = now;

	PollMouse();

	if (mDropHold.IsHolding() && mDropHold.Update(deltaTime))
		ConfirmDrop();
	UpdateDissolve(deltaTime);
}

void UVisorInventoryWidget::PollMouse()
{
	auto* playerController = GetOwningPlayer();
	if (!playerController)
		return;

	float mouseX = 0.0f;
	float mouseY = 0.0f;
	int32 viewportWidth = 0;
	int32 viewportHeight = 0;
	playerController->GetViewportSize(viewportWidth, viewportHeight);
	if (playerController->GetMousePosition(mouseX, mouseY) && viewportWidth > 0 && viewportHeight > 0)
	{
		// Inverse projection: the point of the flat visor that the curve shows under the cursor.
		const FVector2D screenUV(mouseX / viewportWidth, mouseY / viewportHeight);
		const auto* visorLayer = GetVisorLayer();
		const auto visorUV = visorLayer ? visorLayer->GetProjection().ScreenToVisor(screenUV) : screenUV;
		if (!visorUV.Equals(mLastMouseVisorUV, 1.0e-4))
		{
			const auto isFirstRead = mLastMouseVisorUV.X < 0.0;
			mLastMouseVisorUV = visorUV;
			if (!isFirstRead)
				SetPointerVisorPoint(visorUV);
		}
	}

	const auto isLeftDown = playerController->IsInputKeyDown(EKeys::LeftMouseButton);
	if (isLeftDown != mWasLeftDown)
	{
		mWasLeftDown = isLeftDown;
		isLeftDown ? PressPointer(EKeys::LeftMouseButton) : ReleasePointer(EKeys::LeftMouseButton);
	}
	const auto isRightDown = playerController->IsInputKeyDown(EKeys::RightMouseButton);
	if (isRightDown != mWasRightDown)
	{
		mWasRightDown = isRightDown;
		isRightDown ? PressPointer(EKeys::RightMouseButton) : ReleasePointer(EKeys::RightMouseButton);
	}
}
