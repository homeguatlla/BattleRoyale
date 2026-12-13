#include "VisorInventoryWidget.h"

#include "VisorDissolve.h"
#include "VisorLayer.h"
#include "VisorStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"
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
	// Layout in visor UV (0..1 of the flat visor), kept away from the edges where the curve bends most.
	constexpr float INVENTORY_VISOR_LEFT = 0.13f;
	constexpr float INVENTORY_VISOR_WEAPON_TOP = 0.18f;
	constexpr float INVENTORY_VISOR_WEAPON_WIDTH = 0.27f;
	constexpr float INVENTORY_VISOR_WEAPON_HEIGHT = 0.20f;
	constexpr float INVENTORY_VISOR_WEAPON_GAP = 0.015f;
	constexpr float INVENTORY_VISOR_ITEM_TOP = 0.46f;
	constexpr float INVENTORY_VISOR_ITEM_HEIGHT = 0.13f;
	// Square on a 16:9 visor.
	constexpr float INVENTORY_VISOR_ITEM_WIDTH = INVENTORY_VISOR_ITEM_HEIGHT * 9.0f / 16.0f;
	constexpr float INVENTORY_VISOR_ITEM_STEP = INVENTORY_VISOR_ITEM_WIDTH + 0.012f;
	constexpr float INVENTORY_VISOR_ITEM_ROW_STEP = INVENTORY_VISOR_ITEM_HEIGHT + 0.02f;
	constexpr int32 INVENTORY_VISOR_ITEMS_PER_ROW = 4;
	const FBox2D INVENTORY_VISOR_DETAIL_RECT(FVector2D(0.70f, 0.18f), FVector2D(0.87f, 0.74f));
	const FVector2D INVENTORY_VISOR_TITLE_POSITION(INVENTORY_VISOR_LEFT, 0.09f);
	const FVector2D INVENTORY_VISOR_WEAPONS_LABEL_POSITION(INVENTORY_VISOR_LEFT, 0.145f);
	const FVector2D INVENTORY_VISOR_ITEMS_LABEL_POSITION(INVENTORY_VISOR_LEFT, 0.425f);
	const FVector2D INVENTORY_VISOR_CAPACITY_LABEL_POSITION(INVENTORY_VISOR_LEFT + 0.06f, 0.425f);
	// Item slot taken by a stowed weapon.
	constexpr float INVENTORY_VISOR_LOCKED_ALPHA = 0.2f;
	// Released before the drop: the dissolve rewinds this many times faster than it advanced.
	constexpr float INVENTORY_VISOR_DISSOLVE_REWIND_SPEED = 4.0f;
	constexpr float INVENTORY_VISOR_DISSOLVE_COVER_ALPHA = 0.94f;
	// Space kept under the label for the amount.
	constexpr float INVENTORY_VISOR_DROP_LABEL_BOTTOM = 34.0f;

	constexpr float INVENTORY_VISOR_INPUT_INTERVAL = 1.0f / 60.0f;
	constexpr float INVENTORY_VISOR_DROP_HOLD_TIME = 1.0f;
	constexpr float INVENTORY_VISOR_SLOT_RADIUS = 6.0f;
	// Box the icon is fitted into (keeps its aspect).
	const FVector2D INVENTORY_VISOR_WEAPON_ICON_SIZE(380.0f, 120.0f);
	const FVector2D INVENTORY_VISOR_ITEM_ICON_SIZE(90.0f, 90.0f);
	// Frame around the whole inventory: darkens the scene only behind it.
	const FBox2D INVENTORY_VISOR_BACKDROP_RECT(FVector2D(0.11f, 0.065f), FVector2D(0.89f, 0.78f));
	const FLinearColor INVENTORY_VISOR_BACKDROP_FILL(0.0f, 0.01f, 0.02f, 0.62f);
	constexpr float INVENTORY_VISOR_BACKDROP_RADIUS = 18.0f;
	// Darker than the HUD panels: the inventory sits over the whole scene.
	const FLinearColor INVENTORY_VISOR_SLOT_FILL = FLinearColor::FromSRGBColor(FColor(6, 26, 38, 190));
	constexpr float INVENTORY_VISOR_GLOW_SPREAD = 6.0f;
	constexpr float INVENTORY_VISOR_GLOW_ALPHA = 0.18f;
	constexpr float INVENTORY_VISOR_HOVER_GLOW_ALPHA = 0.4f;
	constexpr float INVENTORY_VISOR_ICON_ALPHA = 0.9f;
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
		const FVector2D topLeft(INVENTORY_VISOR_LEFT + i * (INVENTORY_VISOR_WEAPON_WIDTH + INVENTORY_VISOR_WEAPON_GAP), INVENTORY_VISOR_WEAPON_TOP);
		mSlotRects.Add(FBox2D(topLeft, topLeft + FVector2D(INVENTORY_VISOR_WEAPON_WIDTH, INVENTORY_VISOR_WEAPON_HEIGHT)));
	}
	for (int32 i = 0; i < NUM_ITEM_SLOTS; ++i)
	{
		const FVector2D topLeft(INVENTORY_VISOR_LEFT + (i % INVENTORY_VISOR_ITEMS_PER_ROW) * INVENTORY_VISOR_ITEM_STEP,
			INVENTORY_VISOR_ITEM_TOP + (i / INVENTORY_VISOR_ITEMS_PER_ROW) * INVENTORY_VISOR_ITEM_ROW_STEP);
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

	const auto drop = FString(TEXT("Clic derecho (mantener) · Soltar"));
	return FText::FromString(slotView->IsEquippable ? FString(TEXT("Clic izquierdo · Equipar\n")) + drop : drop);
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

	AddPanel(mCanvas, INVENTORY_VISOR_BACKDROP_RECT, mBackdrop, mBackdropGlow);

	auto addLabel = [this](const TCHAR* text, float size, const FVector2D& position) -> UTextBlock*
	{
		auto* label = AddText(TEXT("ChakraPetch-SemiBold"), size, visor::TEXT_SUB);
		label->SetText(FText::FromString(text));
		auto* labelSlot = mCanvas->AddChildToCanvas(label);
		labelSlot->SetAnchors(FAnchors(position.X, position.Y));
		labelSlot->SetAutoSize(true);
		labelSlot->SetPosition(FVector2D::ZeroVector);
		return label;
	};
	mTitle = addLabel(TEXT("INVENTARIO"), 20, INVENTORY_VISOR_TITLE_POSITION);
	addLabel(TEXT("ARMAS GUARDADAS"), 13, INVENTORY_VISOR_WEAPONS_LABEL_POSITION);
	addLabel(TEXT("OBJETOS"), 13, INVENTORY_VISOR_ITEMS_LABEL_POSITION);
	mCapacityLabel = addLabel(TEXT(""), 13, INVENTORY_VISOR_CAPACITY_LABEL_POSITION);

	for (int32 i = 0; i < mSlotRects.Num(); ++i)
		AddSlot(mCanvas, mSlotRects[i], i < NUM_WEAPON_SLOTS);

	// Over the slots: the slot being dropped dissolves under a scan line.
	mDissolveHolder = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Dissolve"));
	mCanvas->AddChildToCanvas(mDissolveHolder);
	mDissolve = WidgetTree->ConstructWidget<UVisorDissolve>(UVisorDissolve::StaticClass());
	auto* dissolveSlot = mDissolveHolder->AddChildToOverlay(mDissolve);
	dissolveSlot->SetHorizontalAlignment(HAlign_Fill);
	dissolveSlot->SetVerticalAlignment(VAlign_Fill);
	mDropLabel = AddText(TEXT("ChakraPetch-SemiBold"), 11, visor::DANGER);
	mDropLabel->SetText(FText::FromString(TEXT("SOLTANDO")));
	auto* labelSlot = mDissolveHolder->AddChildToOverlay(mDropLabel);
	labelSlot->SetHorizontalAlignment(HAlign_Center);
	labelSlot->SetVerticalAlignment(VAlign_Bottom);
	labelSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, INVENTORY_VISOR_DROP_LABEL_BOTTOM));
	mDissolveHolder->SetVisibility(ESlateVisibility::Collapsed);

	mDetailPanel = AddPanel(mCanvas, INVENTORY_VISOR_DETAIL_RECT, mDetail, mDetailGlow);
	mDetail->SetPadding(FMargin(16.0f, 14.0f));
	auto* detailBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	mDetail->SetContent(detailBox);
	mDetailName = AddText(TEXT("ChakraPetch-SemiBold"), 20, visor::TEXT_MAIN);
	mDetailSub = AddText(TEXT("ChakraPetch-SemiBold"), 13, visor::TEXT_SUB);
	mDetailActions = AddText(TEXT("ChakraPetch-SemiBold"), 14, visor::TEXT_MAIN);
	mDetailActions->SetAutoWrapText(true);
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
	border->SetPadding(FMargin(10.0f, 8.0f));
	mSlotGlows.Add(glow);

	auto* icon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	icon->SetVisibility(ESlateVisibility::Collapsed);
	auto* iconScale = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass());
	iconScale->SetStretch(EStretch::ScaleToFit);
	iconScale->SetContent(icon);
	auto* iconSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	const auto& iconBox = isWeapon ? INVENTORY_VISOR_WEAPON_ICON_SIZE : INVENTORY_VISOR_ITEM_ICON_SIZE;
	iconSize->SetMaxDesiredWidth(iconBox.X);
	iconSize->SetMaxDesiredHeight(iconBox.Y);
	iconSize->SetContent(iconScale);

	auto* tag = AddText(TEXT("ChakraPetch-SemiBold"), 10, visor::TEXT_SUB);
	tag->SetText(FText::FromString(TEXT("AUTO")));
	auto* name = AddText(TEXT("ChakraPetch-SemiBold"), isWeapon ? 16 : 12, visor::TEXT_MAIN);
	name->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	auto* value = AddText(TEXT("ChakraPetch-SemiBold"), isWeapon ? 30 : 22, visor::TEXT_MAIN);

	auto* box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	box->AddChildToVerticalBox(tag);
	box->AddChildToVerticalBox(name);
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
	}
	else
	{
		// Name on top, icon in the middle, amount at the bottom: nothing overlaps.
		border->SetContent(box);
		auto* iconSlot = box->AddChildToVerticalBox(iconSize);
		iconSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		iconSlot->SetHorizontalAlignment(HAlign_Center);
		iconSlot->SetVerticalAlignment(VAlign_Center);
		iconSlot->SetPadding(FMargin(0.0f, 4.0f));
		box->AddChildToVerticalBox(value)->SetHorizontalAlignment(HAlign_Right);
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

UTextBlock* UVisorInventoryWidget::AddText(const TCHAR* fontFace, float size, const FLinearColor& colour)
{
	auto* text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	text->SetFont(visor::Font(fontFace, size));
	text->SetColorAndOpacity(FSlateColor(colour));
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

void UVisorInventoryWidget::Refresh()
{
	if (!mCanvas)
		return;

	const auto& accent = GetAccent();
	for (int32 i = 0; i < mSlotBorders.Num(); ++i)
	{
		const auto& slotView = mSlots[i];
		const auto isEmpty = slotView.IsEmpty();
		const auto isLocked = slotView.IsLocked;
		const auto isHovered = i == mHoveredSlot && !isEmpty;
		const auto isDissolving = i == mDissolveSlot && mDissolveProgress > 0.0f && !isEmpty;
		const auto glowColour = isDissolving ? visor::DANGER : isHovered ? visor::HIGHLIGHT : accent;
		const auto outline = isDissolving ? visor::DANGER : isHovered ? visor::HIGHLIGHT
			: isLocked ? visor::WithAlpha(accent, INVENTORY_VISOR_LOCKED_ALPHA) : isEmpty ? visor::WithAlpha(accent, 0.3f) : accent;
		const auto fill = isLocked ? visor::WithAlpha(INVENTORY_VISOR_SLOT_FILL, INVENTORY_VISOR_LOCKED_ALPHA)
			: isEmpty ? visor::WithAlpha(INVENTORY_VISOR_SLOT_FILL, 0.4f) : INVENTORY_VISOR_SLOT_FILL;
		mSlotBorders[i]->SetBrush(visor::MakeRoundedBrush(fill, outline, isEmpty ? 1.0f : 2.0f, INVENTORY_VISOR_SLOT_RADIUS));
		mSlotGlows[i]->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent,
			visor::WithAlpha(glowColour, isEmpty ? 0.0f : isHovered || isDissolving ? INVENTORY_VISOR_HOVER_GLOW_ALPHA : INVENTORY_VISOR_GLOW_ALPHA),
			INVENTORY_VISOR_GLOW_SPREAD, INVENTORY_VISOR_SLOT_RADIUS + INVENTORY_VISOR_GLOW_SPREAD));
		mSlotNames[i]->SetText(GetSlotNameText(i));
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
	if (mBackdrop)
	{
		mBackdrop->SetBrush(visor::MakeRoundedBrush(INVENTORY_VISOR_BACKDROP_FILL, visor::WithAlpha(accent, 0.6f), 1.5f, INVENTORY_VISOR_BACKDROP_RADIUS));
		mBackdropGlow->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(accent, INVENTORY_VISOR_GLOW_ALPHA),
			INVENTORY_VISOR_GLOW_SPREAD, INVENTORY_VISOR_BACKDROP_RADIUS + INVENTORY_VISOR_GLOW_SPREAD));
	}

	const auto isDetailVisible = IsDetailVisible();
	mDetailPanel->SetVisibility(isDetailVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (isDetailVisible)
	{
		const auto& slotView = mSlots[mHoveredSlot];
		mDetail->SetBrush(visor::MakeRoundedBrush(INVENTORY_VISOR_SLOT_FILL, visor::HIGHLIGHT, 2.0f, INVENTORY_VISOR_SLOT_RADIUS));
		mDetailGlow->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(visor::HIGHLIGHT, INVENTORY_VISOR_GLOW_ALPHA),
			INVENTORY_VISOR_GLOW_SPREAD, INVENTORY_VISOR_SLOT_RADIUS + INVENTORY_VISOR_GLOW_SPREAD));
		mDetailName->SetText(GetDetailNameText());
		const auto kind = mHoveredSlot < NUM_WEAPON_SLOTS ? TEXT("ARMA") : slotView.IsAuto ? TEXT("MUNICIÓN · AUTO") : TEXT("OBJETO");
		mDetailSub->SetText(FText::FromString(FString::Printf(TEXT("%s · x%d"), kind, slotView.Value)));
		mDetailActions->SetText(GetDetailActionsText());
	}
	RefreshDissolve();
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
		mDissolve->SetColours(visor::DANGER, visor::WithAlpha(INVENTORY_VISOR_SLOT_FILL, INVENTORY_VISOR_DISSOLVE_COVER_ALPHA));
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

	if (mDropHold.IsHolding())
	{
		const auto* slotView = GetSlotView(mDropSlot);
		if (mDropHold.Update(deltaTime) && slotView && !slotView->IsEmpty())
			OnDropRequested.Broadcast(slotView->Id);
	}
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
