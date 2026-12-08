#include "VisorWeaponWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "BattleRoyale/core/Character/ICharacter.h"
#include "BattleRoyale/core/Character/Components/IGunComponent.h"
#include "BattleRoyale/core/Character/Components/IInventoryComponent.h"
#include "BattleRoyale/core/PickableObjects/IPickupObject.h"
#include "BattleRoyale/core/PickableObjects/Weapons/IWeapon.h"

namespace
{
	const FVector2D WEAPON_MODULE_SIZE(340.0f, 86.0f);
	// Accent line over the top edge of the panel, as in the mockups.
	constexpr float TOP_LINE_OFFSET = 64.0f;
	const FVector2D TOP_LINE_SIZE(212.0f, 3.0f);
	// Above this, one cell per bullet gets too thin: cells then stand for a share of the magazine.
	constexpr int32 MAX_MAGAZINE_CELLS = 60;
	const FLinearColor EMPTY_CELL(1.0f, 1.0f, 1.0f, 0.15f);
}

UVisorWeaponWidget::UVisorWeaponWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	// Bottom-right corner of the visor, mirroring the health module.
	Anchors = FAnchors(1.0f, 1.0f);
	Alignment = FVector2D(1.0f, 1.0f);
	Position = FVector2D(-32.0f, -32.0f);
	// Nothing to show until a weapon is equipped.
	SetVisibility(ESlateVisibility::Collapsed);
}

TSharedRef<SWidget> UVisorWeaponWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	}
	if (!WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return Super::RebuildWidget();
}

void UVisorWeaponWidget::BuildTree()
{
	USizeBox* moduleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ModuleSize"));
	moduleSize->SetWidthOverride(WEAPON_MODULE_SIZE.X);
	moduleSize->SetMinDesiredHeight(WEAPON_MODULE_SIZE.Y);
	WidgetTree->RootWidget = moduleSize;

	UOverlay* overlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("ModuleOverlay"));
	moduleSize->AddChild(overlay);

	UBorder* glowBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Glow"));
	mGlowBorder = glowBorder;
	UOverlaySlot* glowSlot = overlay->AddChildToOverlay(glowBorder);
	glowSlot->SetHorizontalAlignment(HAlign_Fill);
	glowSlot->SetVerticalAlignment(VAlign_Fill);
	glowSlot->SetPadding(FMargin(-6.0f));

	UBorder* panelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	mPanelBorder = panelBorder;
	panelBorder->SetPadding(FMargin(20.0f, 8.0f, 20.0f, 10.0f));
	UOverlaySlot* panelSlot = overlay->AddChildToOverlay(panelBorder);
	panelSlot->SetHorizontalAlignment(HAlign_Fill);
	panelSlot->SetVerticalAlignment(VAlign_Fill);

	USizeBox* topLineSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("TopLineSize"));
	topLineSize->SetWidthOverride(TOP_LINE_SIZE.X);
	topLineSize->SetHeightOverride(TOP_LINE_SIZE.Y);
	UOverlaySlot* topLineSlot = overlay->AddChildToOverlay(topLineSize);
	topLineSlot->SetHorizontalAlignment(HAlign_Left);
	topLineSlot->SetVerticalAlignment(VAlign_Top);
	topLineSlot->SetPadding(FMargin(TOP_LINE_OFFSET, 0.0f, 0.0f, 0.0f));

	UBorder* topLine = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TopLine"));
	mTopLine = topLine;
	topLineSize->AddChild(topLine);

	UVerticalBox* column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	panelBorder->SetContent(column);

	// Weapon name
	mWeaponNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("WeaponName"));
	mWeaponNameText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 14, 60));
	mWeaponNameText->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
	mWeaponNameText->SetShadowOffset(FVector2D(0.0f, 1.0f));
	mWeaponNameText->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	mWeaponNameText->SetClipping(EWidgetClipping::ClipToBounds);
	UVerticalBoxSlot* nameSlot = column->AddChildToVerticalBox(mWeaponNameText);
	nameSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));

	// Ammo row: magazine / capacity, reload tag and carried ammo on the right.
	UHorizontalBox* ammoRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("AmmoRow"));
	UVerticalBoxSlot* ammoRowSlot = column->AddChildToVerticalBox(ammoRow);
	ammoRowSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));

	mAmmoText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Ammo"));
	mAmmoText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 36));
	mAmmoText->SetShadowOffset(FVector2D(0.0f, 1.0f));
	UHorizontalBoxSlot* ammoSlot = ammoRow->AddChildToHorizontalBox(mAmmoText);
	ammoSlot->SetVerticalAlignment(VAlign_Bottom);

	mCapacityText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Capacity"));
	mCapacityText->SetFont(visor::Font(TEXT("ChakraPetch-SemiBold"), 17));
	mCapacityText->SetColorAndOpacity(FSlateColor(visor::TEXT_SUB));
	UHorizontalBoxSlot* capacitySlot = ammoRow->AddChildToHorizontalBox(mCapacityText);
	capacitySlot->SetVerticalAlignment(VAlign_Bottom);
	capacitySlot->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 4.0f));

	mReloadTag = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ReloadTag"));
	mReloadTag->SetBrush(visor::MakeRoundedBrush(visor::HIGHLIGHT, FLinearColor::Transparent, 0.0f, 2.0f));
	mReloadTag->SetPadding(FMargin(6.0f, 0.0f));
	mReloadTag->SetVisibility(ESlateVisibility::Collapsed);
	UHorizontalBoxSlot* reloadSlot = ammoRow->AddChildToHorizontalBox(mReloadTag);
	reloadSlot->SetVerticalAlignment(VAlign_Bottom);
	reloadSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 6.0f));

	UTextBlock* reloadText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ReloadText"));
	reloadText->SetText(FText::FromString(TEXT("RECARGA [R]")));
	reloadText->SetFont(visor::Font(TEXT("ChakraPetch-Bold"), 12));
	reloadText->SetColorAndOpacity(FSlateColor(visor::INK));
	mReloadTag->SetContent(reloadText);

	USpacer* spacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(), TEXT("AmmoSpacer"));
	UHorizontalBoxSlot* spacerSlot = ammoRow->AddChildToHorizontalBox(spacer);
	spacerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	mTotalAmmoText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TotalAmmo"));
	mTotalAmmoText->SetFont(visor::Font(TEXT("ChakraPetch-SemiBold"), 17));
	mTotalAmmoText->SetColorAndOpacity(FSlateColor(visor::TEXT_MAIN));
	mTotalAmmoText->SetText(FText::AsNumber(0));
	UHorizontalBoxSlot* totalSlot = ammoRow->AddChildToHorizontalBox(mTotalAmmoText);
	totalSlot->SetVerticalAlignment(VAlign_Bottom);
	totalSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));

	// Magazine bar, one cell per bullet.
	USizeBox* magazineSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("MagazineSize"));
	magazineSize->SetHeightOverride(6.0f);
	column->AddChildToVerticalBox(magazineSize);

	mMagazineBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Magazine"));
	magazineSize->AddChild(mMagazineBox);

	RebuildMagazineCells();
	RefreshAmmo(mAmmo, mMagazineCapacity);
	ApplyModeColours();
}

void UVisorWeaponWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// The weapon events are only broadcast on change, so start from what the pawn already carries.
	const APlayerController* playerController = GetOwningPlayer();
	const IICharacter* character = Cast<IICharacter>(playerController ? playerController->GetPawn() : nullptr);
	if (!character)
	{
		return;
	}
	const TScriptInterface<IGunComponent> gunComponent = character->GetGunComponent();
	if (!gunComponent.GetInterface())
	{
		return;
	}
	const TScriptInterface<IWeapon> weapon = gunComponent->GetEquippedWeapon();
	if (!weapon.GetInterface())
	{
		return;
	}

	const IPickupObject* pickupObject = Cast<IPickupObject>(weapon.GetInterface());
	ShowWeapon(pickupObject ? pickupObject->GetPickableName() : NAME_None);
	RefreshAmmo(weapon->GetAmmo(), weapon->GetMagazineCapacity());
	const TScriptInterface<IIInventoryComponent> inventory = character->GetInventoryComponent();
	if (inventory.GetInterface())
	{
		OnRefreshTotalAmmo_Implementation(inventory->GetTotalAmmoOfType(weapon->GetAmmoType()));
	}
}

void UVisorWeaponWidget::OnEquippedWeapon_Implementation(const TScriptInterface<ICrosshair>& crosshair, FName weaponName)
{
	ShowWeapon(weaponName);
}

void UVisorWeaponWidget::OnUnEquippedWeapon_Implementation()
{
	SetVisibility(ESlateVisibility::Collapsed);
}

void UVisorWeaponWidget::OnRefreshAmmo_Implementation(int32 ammo, int32 magazineCapacity)
{
	RefreshAmmo(ammo, magazineCapacity);
}

void UVisorWeaponWidget::OnRefreshTotalAmmo_Implementation(int32 totalAmmo)
{
	if (mTotalAmmoText)
	{
		mTotalAmmoText->SetText(FText::AsNumber(totalAmmo));
	}
}

void UVisorWeaponWidget::ShowWeapon(FName weaponName)
{
	if (mWeaponNameText)
	{
		mWeaponNameText->SetText(FText::FromString(weaponName.IsNone() ? FString() : weaponName.ToString().ToUpper()));
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UVisorWeaponWidget::RefreshAmmo(int32 ammo, int32 magazineCapacity)
{
	const bool isCapacityNew = magazineCapacity != mMagazineCapacity;
	mAmmo = FMath::Max(ammo, 0);
	mMagazineCapacity = FMath::Max(magazineCapacity, 0);
	if (!mAmmoText)
	{
		return;
	}
	if (isCapacityNew)
	{
		RebuildMagazineCells();
	}

	const bool isAmmoLow = mMagazineCapacity > 0 && mAmmo <= mMagazineCapacity * LowAmmoPercentage;
	const FLinearColor ammoColor = isAmmoLow ? visor::HIGHLIGHT : visor::TEXT_MAIN;

	mAmmoText->SetText(FText::AsNumber(mAmmo));
	mAmmoText->SetColorAndOpacity(FSlateColor(ammoColor));
	mCapacityText->SetText(FText::FromString(FString::Printf(TEXT("/ %d"), mMagazineCapacity)));
	mReloadTag->SetVisibility(isAmmoLow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	const int32 numCells = mMagazineCells.Num();
	const int32 numFullCells = mMagazineCapacity > 0
		? FMath::CeilToInt(static_cast<float>(mAmmo) / mMagazineCapacity * numCells)
		: 0;
	for (int32 i = 0; i < numCells; ++i)
	{
		mMagazineCells[i]->SetBrushColor(i < numFullCells ? ammoColor : EMPTY_CELL);
	}
}

void UVisorWeaponWidget::RebuildMagazineCells()
{
	if (!mMagazineBox)
	{
		return;
	}

	mMagazineBox->ClearChildren();
	mMagazineCells.Reset();

	const int32 numCells = FMath::Min(mMagazineCapacity, MAX_MAGAZINE_CELLS);
	for (int32 i = 0; i < numCells; ++i)
	{
		UBorder* cell = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		UHorizontalBoxSlot* cellSlot = mMagazineBox->AddChildToHorizontalBox(cell);
		cellSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		cellSlot->SetPadding(FMargin(1.0f, 0.0f));
		mMagazineCells.Add(cell);
	}
}

void UVisorWeaponWidget::ApplyModeColours()
{
	if (mGlowBorder)
		mGlowBorder->SetBrush(visor::MakeRoundedBrush(FLinearColor::Transparent, visor::WithAlpha(mAccent, 0.18f), 6.0f, 24.0f));
	if (mPanelBorder)
		mPanelBorder->SetBrush(visor::MakeRoundedBrush(mPanelFill, mAccent, 2.0f, 18.0f));
	if (mTopLine)
		mTopLine->SetBrushColor(mAccent);
}
