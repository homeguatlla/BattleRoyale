#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/HoldToConfirm.h"
#include "BattleRoyale/core/HUD/InventoryView.h"
#include "BattleRoyale/core/HUD/Visor/VisorProjection.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "Engine/Texture2D.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Level 1: how the stowed inventory is laid out on the visor, the hold to drop and the mouse hit test.

namespace
{
	constexpr int32 INVENTORY_RULES_TEST_WEAPON_SLOTS = 2;
	constexpr int32 INVENTORY_RULES_TEST_ITEM_SLOTS = 5;
	constexpr float INVENTORY_RULES_TEST_TOLERANCE = 1.0e-3f;
	// As the inventory component: stowed weapons and items share it.
	constexpr int32 INVENTORY_RULES_TEST_CAPACITY = 7;

	FInventoryItemFacts InventoryRulesTestItem(int32 id, const FName& name, int32 value, bool isWeapon, bool isAmmo, bool canBeEquipped)
	{
		FInventoryItemFacts item;
		item.Id = id;
		item.Name = name;
		item.Value = value;
		item.IsWeapon = isWeapon;
		item.IsAmmo = isAmmo;
		item.CanBeEquipped = canBeEquipped;
		return item;
	}

	FInventoryView InventoryRulesTestMakeView(const TArray<FInventoryItemFacts>& items)
	{
		return UGameplayBlueprintFunctionLibrary::MakeInventoryView(items, INVENTORY_RULES_TEST_WEAPON_SLOTS, INVENTORY_RULES_TEST_ITEM_SLOTS);
	}
}

// Inventory view

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_BagHasWeaponsAndItems_Then_SplitIntoWeaponAndItemSlots,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_BagHasWeaponsAndItems_Then_SplitIntoWeaponAndItemSlots",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_BagHasWeaponsAndItems_Then_SplitIntoWeaponAndItemSlots::RunTest(const FString& Parameters)
{
	const auto view = InventoryRulesTestMakeView({
		InventoryRulesTestItem(1, TEXT("Rifle"), 30, true, false, true),
		InventoryRulesTestItem(2, TEXT("LightAmmo"), 60, false, true, false),
		InventoryRulesTestItem(3, TEXT("EnergyCell"), 1, false, false, true),
		InventoryRulesTestItem(4, TEXT("GrenadeLauncher"), 5, true, false, true),
		InventoryRulesTestItem(5, TEXT("Grenades"), 10, false, true, false),
	});

	if (!TestEqual(TEXT("Weapon slots"), view.WeaponSlots.Num(), INVENTORY_RULES_TEST_WEAPON_SLOTS)
		|| !TestEqual(TEXT("Item slots"), view.ItemSlots.Num(), INVENTORY_RULES_TEST_ITEM_SLOTS))
		return false;

	TestEqual(TEXT("Weapon 0"), view.WeaponSlots[0].Id, 1);
	TestEqual(TEXT("Weapon 1"), view.WeaponSlots[1].Id, 4);
	TestEqual(TEXT("Weapon 1 name"), view.WeaponSlots[1].Name.ToString(), FString(TEXT("GrenadeLauncher")));
	TestEqual(TEXT("Weapon 1 value"), view.WeaponSlots[1].Value, 5);

	TestEqual(TEXT("Item 0"), view.ItemSlots[0].Id, 2);
	TestEqual(TEXT("Item 0 value"), view.ItemSlots[0].Value, 60);
	TestEqual(TEXT("Item 1"), view.ItemSlots[1].Id, 3);
	TestEqual(TEXT("Item 2"), view.ItemSlots[2].Id, 5);
	TestTrue(TEXT("Item 3 empty"), view.ItemSlots[3].IsEmpty());
	TestTrue(TEXT("Item 4 empty"), view.ItemSlots[4].IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_ItemIsAmmo_Then_SlotIsAutoAndNotEquippable,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_ItemIsAmmo_Then_SlotIsAutoAndNotEquippable",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_ItemIsAmmo_Then_SlotIsAutoAndNotEquippable::RunTest(const FString& Parameters)
{
	const auto view = InventoryRulesTestMakeView({ InventoryRulesTestItem(2, TEXT("LightAmmo"), 60, false, true, false) });
	if (!TestEqual(TEXT("Item slots"), view.ItemSlots.Num(), INVENTORY_RULES_TEST_ITEM_SLOTS))
		return false;

	TestEqual(TEXT("Ammo in the first item slot"), view.ItemSlots[0].Id, 2);
	TestTrue(TEXT("Ammo is used on its own"), view.ItemSlots[0].IsAuto);
	TestFalse(TEXT("Ammo is not equipped from the inventory"), view.ItemSlots[0].IsEquippable);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_ItemIsHealCell_Then_SlotIsEquippable,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_ItemIsHealCell_Then_SlotIsEquippable",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_ItemIsHealCell_Then_SlotIsEquippable::RunTest(const FString& Parameters)
{
	const auto view = InventoryRulesTestMakeView({
		InventoryRulesTestItem(3, TEXT("EnergyCell"), 1, false, false, true),
		InventoryRulesTestItem(4, TEXT("GrenadeLauncher"), 5, true, false, true),
	});
	if (!TestEqual(TEXT("Item slots"), view.ItemSlots.Num(), INVENTORY_RULES_TEST_ITEM_SLOTS)
		|| !TestEqual(TEXT("Weapon slots"), view.WeaponSlots.Num(), INVENTORY_RULES_TEST_WEAPON_SLOTS))
		return false;

	TestEqual(TEXT("Heal cell in the first item slot"), view.ItemSlots[0].Id, 3);
	TestTrue(TEXT("Heal cell is equippable"), view.ItemSlots[0].IsEquippable);
	TestFalse(TEXT("Heal cell is not auto"), view.ItemSlots[0].IsAuto);
	// Weapons are swapped with the mouse wheel, never from the inventory.
	TestFalse(TEXT("Weapon is not equippable from the inventory"), view.WeaponSlots[0].IsEquippable);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_WeaponStowed_Then_OneItemSlotLocked,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_WeaponStowed_Then_OneItemSlotLocked",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_WeaponStowed_Then_OneItemSlotLocked::RunTest(const FString& Parameters)
{
	const auto view = UGameplayBlueprintFunctionLibrary::MakeInventoryView({
		InventoryRulesTestItem(1, TEXT("Rifle"), 30, true, false, true),
		InventoryRulesTestItem(2, TEXT("LightAmmo"), 60, false, true, false),
	}, INVENTORY_RULES_TEST_WEAPON_SLOTS, INVENTORY_RULES_TEST_CAPACITY);

	if (!TestEqual(TEXT("One item slot per unit of capacity"), view.ItemSlots.Num(), INVENTORY_RULES_TEST_CAPACITY))
		return false;
	TestEqual(TEXT("Capacity"), view.Capacity, INVENTORY_RULES_TEST_CAPACITY);
	TestEqual(TEXT("Ammo in the first slot"), view.ItemSlots[0].Id, 2);
	for (int32 i = 0; i < INVENTORY_RULES_TEST_CAPACITY - 1; ++i)
		TestFalse(*FString::Printf(TEXT("Item slot %d free to use"), i), view.ItemSlots[i].IsLocked);
	TestTrue(TEXT("Last item slot taken by the stowed weapon"), view.ItemSlots.Last().IsLocked);
	TestTrue(TEXT("The locked slot holds no item"), view.ItemSlots.Last().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_SixItems_Then_AllShown,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_SixItems_Then_AllShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_SixItems_Then_AllShown::RunTest(const FString& Parameters)
{
	TArray<FInventoryItemFacts> items = { InventoryRulesTestItem(1, TEXT("Rifle"), 30, true, false, true) };
	for (int32 id = 10; id < 16; ++id)
		items.Add(InventoryRulesTestItem(id, TEXT("LightAmmo"), 60, false, true, false));

	const auto view = UGameplayBlueprintFunctionLibrary::MakeInventoryView(items, INVENTORY_RULES_TEST_WEAPON_SLOTS, INVENTORY_RULES_TEST_CAPACITY);
	if (!TestEqual(TEXT("Item slots"), view.ItemSlots.Num(), INVENTORY_RULES_TEST_CAPACITY))
		return false;

	for (int32 i = 0; i < 6; ++i)
		TestEqual(*FString::Printf(TEXT("Item %d shown"), i), view.ItemSlots[i].Id, 10 + i);
	TestTrue(TEXT("Seventh slot locked by the weapon"), view.ItemSlots[6].IsLocked);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_ItemHasIcon_Then_SlotKeepsIt,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_ItemHasIcon_Then_SlotKeepsIt",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_ItemHasIcon_Then_SlotKeepsIt::RunTest(const FString& Parameters)
{
	auto* icon = NewObject<UTexture2D>();
	auto heal = InventoryRulesTestItem(3, TEXT("EnergyCell"), 1, false, false, true);
	heal.Icon = icon;
	auto weapon = InventoryRulesTestItem(4, TEXT("GrenadeLauncher"), 5, true, false, true);
	weapon.Icon = icon;

	const auto view = InventoryRulesTestMakeView({ heal, weapon });
	if (!TestEqual(TEXT("Item slots"), view.ItemSlots.Num(), INVENTORY_RULES_TEST_ITEM_SLOTS)
		|| !TestEqual(TEXT("Weapon slots"), view.WeaponSlots.Num(), INVENTORY_RULES_TEST_WEAPON_SLOTS))
		return false;

	TestTrue(TEXT("Item icon"), view.ItemSlots[0].Icon == icon);
	TestTrue(TEXT("Weapon icon"), view.WeaponSlots[0].Icon == icon);
	TestTrue(TEXT("Empty slot without icon"), view.ItemSlots[1].Icon == nullptr);
	return true;
}

// Hold to drop

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_HoldLessThanDuration_Then_NotConfirmed,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_HoldLessThanDuration_Then_NotConfirmed",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_HoldLessThanDuration_Then_NotConfirmed::RunTest(const FString& Parameters)
{
	FHoldToConfirm hold;
	hold.Duration = 1.0f;
	hold.Press();

	TestTrue(TEXT("Holding"), hold.IsHolding());
	TestFalse(TEXT("Not confirmed at 0.6 s"), hold.Update(0.6f));
	TestEqual(TEXT("Progress at 0.6 s"), hold.GetProgress(), 0.6f, INVENTORY_RULES_TEST_TOLERANCE);
	TestFalse(TEXT("Not confirmed at 0.9 s"), hold.Update(0.3f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_HoldReachesDuration_Then_ConfirmedOnce,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_HoldReachesDuration_Then_ConfirmedOnce",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_HoldReachesDuration_Then_ConfirmedOnce::RunTest(const FString& Parameters)
{
	FHoldToConfirm hold;
	hold.Duration = 1.0f;
	hold.Press();

	TestFalse(TEXT("Not yet at 0.5 s"), hold.Update(0.5f));
	TestTrue(TEXT("Confirmed at 1.1 s"), hold.Update(0.6f));
	TestEqual(TEXT("Progress full"), hold.GetProgress(), 1.0f, INVENTORY_RULES_TEST_TOLERANCE);
	TestFalse(TEXT("Only once while still held"), hold.Update(0.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_ReleasedBeforeDuration_Then_ProgressResets,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_ReleasedBeforeDuration_Then_ProgressResets",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_ReleasedBeforeDuration_Then_ProgressResets::RunTest(const FString& Parameters)
{
	FHoldToConfirm hold;
	hold.Duration = 1.0f;
	hold.Press();
	hold.Update(0.7f);
	TestEqual(TEXT("Progress before release"), hold.GetProgress(), 0.7f, INVENTORY_RULES_TEST_TOLERANCE);

	hold.Release();
	TestFalse(TEXT("Not holding"), hold.IsHolding());
	TestEqual(TEXT("Progress reset"), hold.GetProgress(), 0.0f, INVENTORY_RULES_TEST_TOLERANCE);
	TestFalse(TEXT("Released: updates do nothing"), hold.Update(1.0f));

	// A new hold starts from zero.
	hold.Press();
	TestFalse(TEXT("New hold not confirmed at 0.5 s"), hold.Update(0.5f));
	TestTrue(TEXT("New hold confirmed at 1 s"), hold.Update(0.5f));
	return true;
}

// Mouse on the curved visor

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryVisorRulesTest_When_ScreenPointOverSlot_Then_SlotFoundThroughProjection,
	"BattleRoyale.SinglePlayer.Visor.Inventory.Rules.When_ScreenPointOverSlot_Then_SlotFoundThroughProjection",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryVisorRulesTest_When_ScreenPointOverSlot_Then_SlotFoundThroughProjection::RunTest(const FString& Parameters)
{
	// The visor as it ships: 90 degrees of field of view, 16:9, 45 degrees of arc, half vertical curve.
	FVisorProjection projection;
	projection.TanHalfFov = 1.0f;
	projection.Aspect = 16.0f / 9.0f;
	projection.ArcAngle = FMath::DegreesToRadians(45.0f);
	projection.VerticalCurve = 0.5f;

	// Near the edge, where the curve moves things the most.
	const FVector2D screenUV(0.9f, 0.3f);
	const auto visorUV = projection.ScreenToVisor(screenUV);
	constexpr double halfSize = 0.004;
	TestTrue(TEXT("The curve moves the point more than a slot"), FVector2D::Distance(screenUV, visorUV) > 2.0 * halfSize);

	const TArray<FBox2D> slotRects = {
		// Where the slot would be with a flat visor: the cursor is not over it.
		FBox2D(screenUV - FVector2D(halfSize), screenUV + FVector2D(halfSize)),
		// Where the slot is drawn on the flat visor texture that the curve shows under the cursor.
		FBox2D(visorUV - FVector2D(halfSize), visorUV + FVector2D(halfSize)),
	};

	TestEqual(TEXT("Slot under the cursor once curved"),
		UGameplayBlueprintFunctionLibrary::FindInventorySlotAtScreen(projection, slotRects, screenUV), 1);
	TestEqual(TEXT("Nothing far from every slot"),
		UGameplayBlueprintFunctionLibrary::FindInventorySlotAtScreen(projection, slotRects, FVector2D(0.5f, 0.5f)), INDEX_NONE);
	return true;
}

#endif
#endif
