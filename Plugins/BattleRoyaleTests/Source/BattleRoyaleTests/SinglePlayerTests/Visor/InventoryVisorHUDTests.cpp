#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/InventoryView.h"
#include "BattleRoyale/core/HUD/Visor/VisorInventoryWidget.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Layout/ArrangedChildren.h"
#include "Widgets/SWidget.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Suit/SuitTestUtils.h"

// Level 3: the inventory visor module shows the stowed items and turns the mouse into equip and drop requests.

namespace
{
	// Slots: weapons first, then items.
	constexpr int32 INVENTORY_HUD_TEST_LAUNCHER_SLOT = 0;
	constexpr int32 INVENTORY_HUD_TEST_EMPTY_WEAPON_SLOT = 1;
	constexpr int32 INVENTORY_HUD_TEST_AMMO_SLOT = 2;
	constexpr int32 INVENTORY_HUD_TEST_HEAL_SLOT = 3;
	constexpr int32 INVENTORY_HUD_TEST_EMPTY_ITEM_SLOT = 4;
	// 2 weapons + 7 items (bag capacity).
	constexpr int32 INVENTORY_HUD_TEST_NUM_SLOTS = 9;

	constexpr int32 INVENTORY_HUD_TEST_LAUNCHER_ID = 10;
	constexpr int32 INVENTORY_HUD_TEST_AMMO_ID = 20;
	constexpr int32 INVENTORY_HUD_TEST_HEAL_ID = 21;

	// The drop needs the right button held 1 s.
	constexpr float INVENTORY_HUD_TEST_EARLY_WAIT = 0.4f;
	constexpr float INVENTORY_HUD_TEST_LATE_WAIT = 0.9f;
	constexpr double INVENTORY_HUD_TEST_DROP_TIMEOUT = 5.0;
	// An almost square game window (editor viewport), where the slots are at their narrowest.
	const FVector2D INVENTORY_HUD_TEST_NARROW_WINDOW(1195.0, 1080.0);

	FInventorySlotView InventoryHUDTestSlot(int32 id, const FName& name, int32 value, bool isAuto, bool isEquippable)
	{
		FInventorySlotView slot;
		slot.Id = id;
		slot.Name = name;
		slot.Value = value;
		slot.IsAuto = isAuto;
		slot.IsEquippable = isEquippable;
		return slot;
	}

	// Grenade launcher stowed, light ammo and one heal cell.
	FInventoryView InventoryHUDTestMakeView()
	{
		FInventoryView view;
		view.WeaponSlots = { InventoryHUDTestSlot(INVENTORY_HUD_TEST_LAUNCHER_ID, TEXT("GrenadeLauncher"), 5, false, false), FInventorySlotView() };
		view.ItemSlots = {
			InventoryHUDTestSlot(INVENTORY_HUD_TEST_AMMO_ID, TEXT("LightAmmo"), 60, true, false),
			InventoryHUDTestSlot(INVENTORY_HUD_TEST_HEAL_ID, TEXT("EnergyCell"), 1, false, true),
			FInventorySlotView(), FInventorySlotView(), FInventorySlotView(),
		};
		return view;
	}

	UVisorInventoryWidget* InventoryHUDTestCreateModule(const ACharacterBase* character)
	{
		auto* playerController = Cast<APlayerController>(character->GetController());
		auto* module = playerController ? CreateWidget<UVisorInventoryWidget>(playerController, UVisorInventoryWidget::StaticClass()) : nullptr;
		// Builds the widget tree, as when the visor draws it.
		if (module)
			module->TakeWidget();
		return module;
	}

	// Lays out the children of the widget and finds where the target goes.
	bool InventoryHUDTestFindGeometry(const TSharedRef<SWidget>& widget, const FGeometry& geometry, const TSharedRef<SWidget>& target, FGeometry& outGeometry)
	{
		if (widget == target)
		{
			outGeometry = geometry;
			return true;
		}
		FArrangedChildren children(EVisibility::Visible);
		widget->ArrangeChildren(geometry, children);
		for (auto i = 0; i < children.Num(); ++i)
		{
			if (InventoryHUDTestFindGeometry(children[i].Widget, children[i].Geometry, target, outGeometry))
				return true;
		}
		return false;
	}

	// Puts the pointer on the centre of the slot, checking the slot has a size.
	bool InventoryHUDTestPointAtSlot(FAutomationTestBase& test, UVisorInventoryWidget* module, int32 slotIndex)
	{
		const auto rect = module->GetSlotVisorRect(slotIndex);
		if (!test.TestTrue(*FString::Printf(TEXT("Slot %d has a size"), slotIndex), rect.bIsValid && rect.GetArea() > 0.0))
			return false;
		module->SetPointerVisorPoint(rect.GetCenter());
		return true;
	}

	// Holds right click on the slot until the drop is confirmed, and calls onDropped with the button still down.
	bool InventoryHUDTestDropSlot(FAutomationTestBase& test, const ACharacterBase* character, const FInventoryView& view, int32 slotIndex,
		TFunction<void(UVisorInventoryWidget*)> onDropped)
	{
		auto* module = InventoryHUDTestCreateModule(character);
		if (!test.TestNotNull(TEXT("Module created"), module))
			return false;
		module->ShowInventory(view);
		if (!InventoryHUDTestPointAtSlot(test, module, slotIndex))
			return false;
		module->PressPointer(EKeys::RightMouseButton);

		auto isDropRequested = MakeShared<bool>(false);
		module->OnDropRequested.AddLambda([isDropRequested](int32) { *isDropRequested = true; });
		const auto timeout = FPlatformTime::Seconds() + INVENTORY_HUD_TEST_DROP_TIMEOUT;
		auto weakModule = MakeWeakObjectPtr(module);
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([&test, weakModule, isDropRequested, timeout, slotIndex, onDropped]()
		{
			if (!test.TestTrue(TEXT("Module still valid"), weakModule.IsValid()))
				return true;
			if (*isDropRequested)
			{
				onDropped(weakModule.Get());
				weakModule->ReleasePointer(EKeys::RightMouseButton);
				return true;
			}
			if (!test.TestTrue(TEXT("Drop requested in time"), FPlatformTime::Seconds() < timeout))
				return true;
			// The module also reads the real mouse: moving it during the test takes the pointer off the slot.
			if (weakModule->GetHoveredSlot() != slotIndex)
			{
				weakModule->SetPointerVisorPoint(weakModule->GetSlotVisorRect(slotIndex).GetCenter());
				weakModule->PressPointer(EKeys::RightMouseButton);
			}
			return false;
		}));
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_InventoryShown_Then_SlotsShowBagContents,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_InventoryShown_Then_SlotsShowBagContents",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_InventoryShown_Then_SlotsShowBagContents::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	module->ShowInventory(InventoryHUDTestMakeView());

	TestTrue(TEXT("Shown"), module->IsInventoryShown());
	TestEqual(TEXT("Slots"), module->GetNumSlots(), INVENTORY_HUD_TEST_NUM_SLOTS);
	TestEqual(TEXT("Launcher name"), module->GetSlotNameText(INVENTORY_HUD_TEST_LAUNCHER_SLOT).ToString(), FString(TEXT("GrenadeLauncher")));
	TestEqual(TEXT("Launcher value"), module->GetSlotValueText(INVENTORY_HUD_TEST_LAUNCHER_SLOT).ToString(), FString(TEXT("5")));
	TestEqual(TEXT("Ammo value"), module->GetSlotValueText(INVENTORY_HUD_TEST_AMMO_SLOT).ToString(), FString(TEXT("60")));
	TestEqual(TEXT("Heal cell name"), module->GetSlotNameText(INVENTORY_HUD_TEST_HEAL_SLOT).ToString(), FString(TEXT("EnergyCell")));
	TestTrue(TEXT("Empty weapon slot shows nothing"), module->GetSlotNameText(INVENTORY_HUD_TEST_EMPTY_WEAPON_SLOT).IsEmpty());
	TestTrue(TEXT("Empty item slot shows nothing"), module->GetSlotValueText(INVENTORY_HUD_TEST_EMPTY_ITEM_SLOT).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_SlotHasIcon_Then_IconShown,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_SlotHasIcon_Then_IconShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_SlotHasIcon_Then_IconShown::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	auto* icon = NewObject<UTexture2D>();
	auto view = InventoryHUDTestMakeView();
	view.ItemSlots[1].Icon = icon;
	module->ShowInventory(view);

	TestTrue(TEXT("Heal cell draws its icon"), module->GetSlotIcon(INVENTORY_HUD_TEST_HEAL_SLOT) == icon);
	TestNull(TEXT("Ammo without icon draws none"), module->GetSlotIcon(INVENTORY_HUD_TEST_AMMO_SLOT));
	TestNull(TEXT("Empty slot draws none"), module->GetSlotIcon(INVENTORY_HUD_TEST_EMPTY_ITEM_SLOT));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_HoverSlot_Then_DetailCardShowsItemAndActions,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_HoverSlot_Then_DetailCardShowsItemAndActions",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_HoverSlot_Then_DetailCardShowsItemAndActions::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;
	module->ShowInventory(InventoryHUDTestMakeView());

	// Heal cell: equip and drop.
	if (!InventoryHUDTestPointAtSlot(*this, module, INVENTORY_HUD_TEST_HEAL_SLOT))
		return false;
	TestEqual(TEXT("Hovered heal cell"), module->GetHoveredSlot(), INVENTORY_HUD_TEST_HEAL_SLOT);
	TestTrue(TEXT("Detail shown"), module->IsDetailVisible());
	TestEqual(TEXT("Detail name"), module->GetDetailNameText().ToString(), FString(TEXT("EnergyCell")));
	TestTrue(TEXT("Heal cell can be equipped"), module->GetDetailActionsText().ToString().Contains(TEXT("Equipar")));
	TestTrue(TEXT("Heal cell can be dropped"), module->GetDetailActionsText().ToString().Contains(TEXT("Soltar")));

	// Ammo: only drop.
	if (!InventoryHUDTestPointAtSlot(*this, module, INVENTORY_HUD_TEST_AMMO_SLOT))
		return false;
	TestEqual(TEXT("Hovered ammo"), module->GetHoveredSlot(), INVENTORY_HUD_TEST_AMMO_SLOT);
	TestFalse(TEXT("Ammo is not equipped"), module->GetDetailActionsText().ToString().Contains(TEXT("Equipar")));
	TestTrue(TEXT("Ammo can be dropped"), module->GetDetailActionsText().ToString().Contains(TEXT("Soltar")));

	// Empty slot: no card.
	if (!InventoryHUDTestPointAtSlot(*this, module, INVENTORY_HUD_TEST_EMPTY_ITEM_SLOT))
		return false;
	TestFalse(TEXT("No detail on an empty slot"), module->IsDetailVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_LeftClickHealCell_Then_EquipRequested,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_LeftClickHealCell_Then_EquipRequested",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_LeftClickHealCell_Then_EquipRequested::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;
	module->ShowInventory(InventoryHUDTestMakeView());

	TArray<int32> equipped;
	TArray<int32> dropped;
	module->OnEquipRequested.AddLambda([&equipped](int32 itemId) { equipped.Add(itemId); });
	module->OnDropRequested.AddLambda([&dropped](int32 itemId) { dropped.Add(itemId); });

	if (!InventoryHUDTestPointAtSlot(*this, module, INVENTORY_HUD_TEST_HEAL_SLOT))
		return false;
	module->PressPointer(EKeys::LeftMouseButton);
	module->ReleasePointer(EKeys::LeftMouseButton);

	if (TestEqual(TEXT("One equip request"), equipped.Num(), 1))
		TestEqual(TEXT("Heal cell requested"), equipped[0], INVENTORY_HUD_TEST_HEAL_ID);

	// Ammo cannot be equipped.
	if (!InventoryHUDTestPointAtSlot(*this, module, INVENTORY_HUD_TEST_AMMO_SLOT))
		return false;
	module->PressPointer(EKeys::LeftMouseButton);
	module->ReleasePointer(EKeys::LeftMouseButton);

	TestEqual(TEXT("Still one equip request"), equipped.Num(), 1);
	TestEqual(TEXT("Left click never drops"), dropped.Num(), 0);

	module->OnEquipRequested.Clear();
	module->OnDropRequested.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_HoldRightClickOneSecond_Then_DropRequestedForThatItem,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_HoldRightClickOneSecond_Then_DropRequestedForThatItem",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_HoldRightClickOneSecond_Then_DropRequestedForThatItem::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;
	module->ShowInventory(InventoryHUDTestMakeView());

	auto dropped = MakeShared<TArray<int32>>();
	module->OnDropRequested.AddLambda([dropped](int32 itemId) { dropped->Add(itemId); });

	if (!InventoryHUDTestPointAtSlot(*this, module, INVENTORY_HUD_TEST_AMMO_SLOT))
		return false;
	module->PressPointer(EKeys::RightMouseButton);
	TestEqual(TEXT("No drop on press"), dropped->Num(), 0);

	auto weakModule = MakeWeakObjectPtr(module);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(INVENTORY_HUD_TEST_EARLY_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakModule, dropped]()
	{
		if (!TestTrue(TEXT("Module still valid"), weakModule.IsValid()))
			return true;
		TestEqual(TEXT("No drop before 1 s"), dropped->Num(), 0);
		TestTrue(TEXT("Drop ring filling"), weakModule->GetDropProgress() > 0.0f);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(INVENTORY_HUD_TEST_LATE_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakModule, dropped]()
	{
		if (TestEqual(TEXT("One drop after 1 s"), dropped->Num(), 1))
			TestEqual(TEXT("The hovered item is dropped"), (*dropped)[0], INVENTORY_HUD_TEST_AMMO_ID);
		if (weakModule.IsValid())
		{
			weakModule->ReleasePointer(EKeys::RightMouseButton);
			weakModule->OnDropRequested.Clear();
		}
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_DropSweepEnds_Then_ItemDisappearsWithoutWaitingForTheBag,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_DropSweepEnds_Then_ItemDisappearsWithoutWaitingForTheBag",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_DropSweepEnds_Then_ItemDisappearsWithoutWaitingForTheBag::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	// Nobody answers the drop request, as on a client before the server does.
	return InventoryHUDTestDropSlot(*this, character, InventoryHUDTestMakeView(), INVENTORY_HUD_TEST_AMMO_SLOT, [this](UVisorInventoryWidget* module)
	{
		TestEqual(TEXT("The next item takes the slot"), module->GetSlotNameText(INVENTORY_HUD_TEST_AMMO_SLOT).ToString(), FString(TEXT("EnergyCell")));
		TestTrue(TEXT("The last slot is empty"), module->GetSlotNameText(INVENTORY_HUD_TEST_HEAL_SLOT).IsEmpty());
		const auto* dissolve = module->WidgetTree->FindWidget(TEXT("Dissolve"));
		if (TestNotNull(TEXT("Dissolve"), dissolve))
			TestEqual(TEXT("The sweep is not over the next item"), dissolve->GetVisibility(), ESlateVisibility::Collapsed);
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_BagRefreshesBeforeTheDropArrives_Then_DroppedItemStaysHidden,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_BagRefreshesBeforeTheDropArrives_Then_DroppedItemStaysHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_BagRefreshesBeforeTheDropArrives_Then_DroppedItemStaysHidden::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	return InventoryHUDTestDropSlot(*this, character, InventoryHUDTestMakeView(), INVENTORY_HUD_TEST_AMMO_SLOT, [this](UVisorInventoryWidget* module)
	{
		// The bag still has the item.
		module->ShowInventory(InventoryHUDTestMakeView());
		TestEqual(TEXT("Dropped item still hidden"), module->GetSlotNameText(INVENTORY_HUD_TEST_AMMO_SLOT).ToString(), FString(TEXT("EnergyCell")));

		module->HideInventory();
		module->ShowInventory(InventoryHUDTestMakeView());
		TestEqual(TEXT("Opened again it shows the bag"), module->GetSlotNameText(INVENTORY_HUD_TEST_AMMO_SLOT).ToString(), FString(TEXT("LightAmmo")));
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_WeaponDropSweepEnds_Then_ItsItemSlotIsUnlocked,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_WeaponDropSweepEnds_Then_ItsItemSlotIsUnlocked",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_WeaponDropSweepEnds_Then_ItsItemSlotIsUnlocked::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto view = InventoryHUDTestMakeView();
	view.ItemSlots.Last().IsLocked = true;
	const auto lockedSlot = UVisorInventoryWidget::NUM_WEAPON_SLOTS + view.ItemSlots.Num() - 1;
	return InventoryHUDTestDropSlot(*this, character, view, INVENTORY_HUD_TEST_LAUNCHER_SLOT, [this, lockedSlot](UVisorInventoryWidget* module)
	{
		TestTrue(TEXT("Launcher gone"), module->GetSlotNameText(INVENTORY_HUD_TEST_LAUNCHER_SLOT).IsEmpty());
		TestFalse(TEXT("Item slot unlocked"), module->IsSlotLocked(lockedSlot));
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_DroppingInNarrowWindow_Then_DropLabelFitsInSlot,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_DroppingInNarrowWindow_Then_DropLabelFitsInSlot",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_DroppingInNarrowWindow_Then_DropLabelFitsInSlot::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;
	module->ShowInventory(InventoryHUDTestMakeView());
	if (!InventoryHUDTestPointAtSlot(*this, module, INVENTORY_HUD_TEST_AMMO_SLOT))
		return false;
	module->PressPointer(EKeys::RightMouseButton);

	auto weakModule = MakeWeakObjectPtr(module);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(INVENTORY_HUD_TEST_EARLY_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakModule]()
	{
		if (!TestTrue(TEXT("Module still valid"), weakModule.IsValid()))
			return true;
		const auto* label = weakModule->WidgetTree->FindWidget(TEXT("DropLabel"));
		if (!TestNotNull(TEXT("Drop label"), label))
			return true;

		const auto root = weakModule->TakeWidget();
		const auto slateLabel = label->GetCachedWidget().ToSharedRef();
		root->SlatePrepass(1.0f);
		FGeometry labelGeometry;
		if (TestTrue(TEXT("Drop label shown"), InventoryHUDTestFindGeometry(root,
			FGeometry::MakeRoot(INVENTORY_HUD_TEST_NARROW_WINDOW, FSlateLayoutTransform()), slateLabel, labelGeometry)))
		{
			const auto textWidth = static_cast<double>(slateLabel->GetDesiredSize().X * labelGeometry.Scale);
			const auto slotWidth = weakModule->GetSlotVisorRect(INVENTORY_HUD_TEST_AMMO_SLOT).GetSize().X * INVENTORY_HUD_TEST_NARROW_WINDOW.X;
			TestTrue(TEXT("Label has a width"), textWidth > 0.0);
			TestTrue(*FString::Printf(TEXT("Label (%.1f) fits in the slot (%.1f)"), textWidth, slotWidth), textWidth <= slotWidth);
		}
		weakModule->ReleasePointer(EKeys::RightMouseButton);
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_CountShown_Then_UsedOverCapacity,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_CountShown_Then_UsedOverCapacity",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_CountShown_Then_UsedOverCapacity::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	// One stowed weapon and five items in a bag of 7.
	TArray<FInventoryItemFacts> items;
	auto addItem = [&items](int32 id, bool isWeapon)
	{
		FInventoryItemFacts item;
		item.Id = id;
		item.Name = TEXT("Item");
		item.Value = 1;
		item.IsWeapon = isWeapon;
		items.Add(item);
	};
	addItem(1, true);
	for (int32 id = 10; id < 15; ++id)
		addItem(id, false);
	module->ShowInventory(UGameplayBlueprintFunctionLibrary::MakeInventoryView(items, UVisorInventoryWidget::NUM_WEAPON_SLOTS, 7));

	TestEqual(TEXT("Bag use over capacity"), module->GetCapacityText().ToString(), FString(TEXT("6/7")));
	TestTrue(TEXT("Last item slot locked"), module->IsSlotLocked(INVENTORY_HUD_TEST_NUM_SLOTS - 1));
	TestFalse(TEXT("Sixth item slot free"), module->IsSlotLocked(INVENTORY_HUD_TEST_NUM_SLOTS - 2));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_InventoryShown_Then_CapacityFollowsItemsHeader,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_InventoryShown_Then_CapacityFollowsItemsHeader",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_InventoryShown_Then_CapacityFollowsItemsHeader::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	auto view = InventoryHUDTestMakeView();
	view.Capacity = 7;
	module->ShowInventory(view);

	// One row: the count is laid out after the title, whatever the text and window size.
	const auto* header = Cast<UHorizontalBox>(module->WidgetTree->FindWidget(TEXT("ItemsHeader")));
	if (!TestNotNull(TEXT("Items header row"), header) || !TestEqual(TEXT("Title and count"), header->GetChildrenCount(), 2))
		return false;
	const auto* title = Cast<UTextBlock>(header->GetChildAt(0));
	const auto* count = Cast<UTextBlock>(header->GetChildAt(1));
	if (!TestNotNull(TEXT("Title"), title) || !TestNotNull(TEXT("Count"), count))
		return false;
	TestEqual(TEXT("Title first"), title->GetText().ToString(), FString(TEXT("OBJETOS")));
	TestEqual(TEXT("Count after it"), count->GetText().ToString(), FString(TEXT("3/7")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_ItemNameHasTwoWords_Then_NameWrapsWithoutEllipsis,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_ItemNameHasTwoWords_Then_NameWrapsWithoutEllipsis",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_ItemNameHasTwoWords_Then_NameWrapsWithoutEllipsis::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	auto view = InventoryHUDTestMakeView();
	view.WeaponSlots[0].Name = TEXT("Assault Rifle");
	view.ItemSlots[1].Name = TEXT("Energy Cell");
	module->ShowInventory(view);

	TestEqual(TEXT("Item name in two lines"), module->GetSlotDrawnNameText(INVENTORY_HUD_TEST_HEAL_SLOT).ToString(), FString(TEXT("Energy\nCell")));
	TestEqual(TEXT("One word stays in one line"), module->GetSlotDrawnNameText(INVENTORY_HUD_TEST_AMMO_SLOT).ToString(), FString(TEXT("LightAmmo")));
	TestEqual(TEXT("Weapon name in one line"), module->GetSlotDrawnNameText(INVENTORY_HUD_TEST_LAUNCHER_SLOT).ToString(), FString(TEXT("Assault Rifle")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_WingsLaidOut_Then_SlotsInsideTheirWingWithoutOverlap,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_WingsLaidOut_Then_SlotsInsideTheirWingWithoutOverlap",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_WingsLaidOut_Then_SlotsInsideTheirWingWithoutOverlap::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	for (int32 i = 0; i < module->GetNumSlots(); ++i)
	{
		const auto rect = module->GetSlotVisorRect(i);
		const auto wing = module->GetWingVisorRect(i);
		TestTrue(*FString::Printf(TEXT("Slot %d inside its wing"), i), wing.IsInside(rect));
		for (int32 j = i + 1; j < module->GetNumSlots(); ++j)
			TestFalse(*FString::Printf(TEXT("Slots %d and %d overlap"), i, j), rect.Intersect(module->GetSlotVisorRect(j)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_WeaponSlotEmpty_Then_EmptyHintShown,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_WeaponSlotEmpty_Then_EmptyHintShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_WeaponSlotEmpty_Then_EmptyHintShown::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	module->ShowInventory(InventoryHUDTestMakeView());

	TestEqual(TEXT("Empty weapon slot says so"), module->GetSlotHintText(INVENTORY_HUD_TEST_EMPTY_WEAPON_SLOT).ToString(), FString(TEXT("VAC\u00CDO")));
	TestTrue(TEXT("No hint on a stowed weapon"), module->GetSlotHintText(INVENTORY_HUD_TEST_LAUNCHER_SLOT).IsEmpty());
	TestTrue(TEXT("No hint on an empty item slot"), module->GetSlotHintText(INVENTORY_HUD_TEST_EMPTY_ITEM_SLOT).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_HoverSlot_Then_LeaderLinksSlotAndDetailCard,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_HoverSlot_Then_LeaderLinksSlotAndDetailCard",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_HoverSlot_Then_LeaderLinksSlotAndDetailCard::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	// Every slot full, so each one shows its card.
	auto view = InventoryHUDTestMakeView();
	view.WeaponSlots.Init(InventoryHUDTestSlot(INVENTORY_HUD_TEST_LAUNCHER_ID, TEXT("GrenadeLauncher"), 5, false, false), UVisorInventoryWidget::NUM_WEAPON_SLOTS);
	view.ItemSlots.Init(InventoryHUDTestSlot(INVENTORY_HUD_TEST_AMMO_ID, TEXT("LightAmmo"), 60, true, false), UVisorInventoryWidget::NUM_ITEM_SLOTS);
	module->ShowInventory(view);
	TestEqual(TEXT("No leader without hover"), module->GetLeaderVisorPoints().Num(), 0);

	for (int32 i = 0; i < module->GetNumSlots(); ++i)
	{
		if (!InventoryHUDTestPointAtSlot(*this, module, i))
			return false;
		const auto points = module->GetLeaderVisorPoints();
		if (!TestEqual(*FString::Printf(TEXT("Slot %d leader points"), i), points.Num(), 3))
			return false;
		const auto slotRect = module->GetSlotVisorRect(i);
		const auto cardRect = module->GetDetailVisorRect(i);
		TestEqual(TEXT("Leaves the slot by its bottom"), points[0].Y, slotRect.Max.Y, 0.0001);
		TestTrue(TEXT("Within the slot width"), points[0].X > slotRect.Min.X && points[0].X < slotRect.Max.X);
		const auto cardEdge = i < UVisorInventoryWidget::NUM_WEAPON_SLOTS ? cardRect.Min.X : cardRect.Max.X;
		TestEqual(TEXT("Reaches the card edge"), points[2].X, cardEdge, 0.0001);
		TestTrue(TEXT("At the card height"), points[2].Y > cardRect.Min.Y && points[2].Y < cardRect.Max.Y);

		// The horizontal stretch runs between the rows, not over other slots.
		FBox2D stretch(ForceInit);
		stretch += points[1];
		stretch += points[2];
		for (int32 j = 0; j < module->GetNumSlots(); ++j)
			TestFalse(*FString::Printf(TEXT("Leader of slot %d crosses slot %d"), i, j), stretch.Intersect(module->GetSlotVisorRect(j)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorHUDTest_When_InventoryHidden_Then_ModuleCollapsed,
	"BattleRoyale.SinglePlayer.Visor.Inventory.HUD.When_InventoryHidden_Then_ModuleCollapsed",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorHUDTest_When_InventoryHidden_Then_ModuleCollapsed::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	auto* module = InventoryHUDTestCreateModule(character);
	if (!TestNotNull(TEXT("Module created"), module))
		return false;

	TestTrue(TEXT("Collapsed until opened"), module->GetVisibility() == ESlateVisibility::Collapsed);

	module->ShowInventory(InventoryHUDTestMakeView());
	TestTrue(TEXT("Visible when opened"), module->GetVisibility() != ESlateVisibility::Collapsed);

	module->HideInventory();
	TestFalse(TEXT("Not shown"), module->IsInventoryShown());
	TestTrue(TEXT("Collapsed when closed"), module->GetVisibility() == ESlateVisibility::Collapsed);
	return true;
}

#endif
#endif
