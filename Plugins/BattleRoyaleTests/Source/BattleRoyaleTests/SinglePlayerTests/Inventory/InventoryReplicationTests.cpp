#include "CoreMinimal.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryArray.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryArrayItem.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryBag.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryItemInstance.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryItemStaticData.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// On a client the bag only changes by replication: it must tell when any of its parts arrives.
// The arrival is simulated by calling the OnRep functions, as the engine does.

namespace
{
	void InventoryReplicationTestCallOnRep(UObject* object, const FName& functionName)
	{
		auto* function = object->FindFunction(functionName);
		check(function);
		object->ProcessEvent(function, nullptr);
	}

	UInventoryArray* InventoryReplicationTestGetArray(const UInventoryBag* bag)
	{
		const auto* property = FindFProperty<FObjectProperty>(UInventoryBag::StaticClass(), TEXT("mInventoryArray"));
		check(property);
		return static_cast<UInventoryArray*>(property->GetObjectPropertyValue_InContainer(bag));
	}

	// A bag with one item whose parts have all been received.
	UInventoryBag* InventoryReplicationTestCreateBag()
	{
		auto* bag = NewObject<UInventoryBag>();
		bag->AddItem(UInventoryItemStaticData::StaticClass(), 1, 0);
		auto* items = InventoryReplicationTestGetArray(bag);
		InventoryReplicationTestCallOnRep(items->mItems[0], TEXT("OnRep_InventoryItem"));
		InventoryReplicationTestCallOnRep(items, TEXT("OnRep_Items"));
		InventoryReplicationTestCallOnRep(bag, TEXT("OnRep_InventoryArray"));
		return bag;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryReplicationTest_When_ItemRemovedOnServer_Then_ClientBagNotifies,
	"BattleRoyale.SinglePlayer.Inventory.Replication.When_ItemRemovedOnServer_Then_ClientBagNotifies",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryReplicationTest_When_ItemRemovedOnServer_Then_ClientBagNotifies::RunTest(const FString& Parameters)
{
	auto* bag = InventoryReplicationTestCreateBag();
	auto notifications = 0;
	bag->OnReplicatedDelegate.AddLambda([&notifications]() { ++notifications; });

	auto* items = InventoryReplicationTestGetArray(bag);
	items->mItems.Empty();
	InventoryReplicationTestCallOnRep(items, TEXT("OnRep_Items"));

	TestEqual(TEXT("Notifications"), notifications, 1);
	TestTrue(TEXT("Empty bag is ready"), bag->AreItemsReady());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryReplicationTest_When_ItemValueChangesOnServer_Then_ClientBagNotifiesOnce,
	"BattleRoyale.SinglePlayer.Inventory.Replication.When_ItemValueChangesOnServer_Then_ClientBagNotifiesOnce",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryReplicationTest_When_ItemValueChangesOnServer_Then_ClientBagNotifiesOnce::RunTest(const FString& Parameters)
{
	auto* bag = InventoryReplicationTestCreateBag();
	auto* items = InventoryReplicationTestGetArray(bag);
	// The array arrives again: it must not listen twice to the same item.
	InventoryReplicationTestCallOnRep(items, TEXT("OnRep_Items"));

	auto notifications = 0;
	bag->OnReplicatedDelegate.AddLambda([&notifications]() { ++notifications; });
	InventoryReplicationTestCallOnRep(items->mItems[0]->mInventoryItem, TEXT("OnRep_ItemData"));

	TestEqual(TEXT("Notifications"), notifications, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryReplicationTest_When_ItemArrivesAfterTheArray_Then_BagIsNotReadyUntilThen,
	"BattleRoyale.SinglePlayer.Inventory.Replication.When_ItemArrivesAfterTheArray_Then_BagIsNotReadyUntilThen",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FInventoryReplicationTest_When_ItemArrivesAfterTheArray_Then_BagIsNotReadyUntilThen::RunTest(const FString& Parameters)
{
	auto* bag = InventoryReplicationTestCreateBag();
	TestTrue(TEXT("Complete bag is ready"), bag->AreItemsReady());

	auto* items = InventoryReplicationTestGetArray(bag);
	items->mItems.Add(nullptr);
	InventoryReplicationTestCallOnRep(items, TEXT("OnRep_Items"));
	TestFalse(TEXT("Bag with a missing item is not ready"), bag->AreItemsReady());
	return true;
}

#endif
#endif
