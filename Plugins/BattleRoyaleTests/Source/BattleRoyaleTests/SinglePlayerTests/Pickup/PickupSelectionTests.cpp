#include "CoreMinimal.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Character/Components/InventoryComponent.h"
#include "BattleRoyale/core/Character/Components/PickupSelectorComponent.h"
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PickupTestUtils.h"

// The server selects the pickable the player is looking at, within reach and in sight.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_PickableWithinReach_Then_ItCanBeSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_PickableWithinReach_Then_ItCanBeSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_PickableWithinReach_Then_ItCanBeSelected::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH); },
		[this](auto& scene) { TestTrue(TEXT("Pickable selected"), scene.IsSelected(0)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_PickableBeyondReach_Then_NotSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_PickableBeyondReach_Then_NotSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_PickableBeyondReach_Then_NotSelected::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH); },
		[this](auto& scene)
		{
			TestTrue(TEXT("Selected within reach"), scene.IsSelected(0));
			if (scene.Pickables[0].IsValid())
				scene.PlacePickable(scene.Pickables[0].Get(), scene.GetPointAt(0.0, 0.0, PICKUP_SELECTION_TEST_OUT_OF_REACH));
		},
		[this](auto& scene) { TestNull(TEXT("Selected beyond reach"), scene.GetSelected()); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_SeveralPickablesInReach_Then_TheOneLookedAtIsSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_SeveralPickablesInReach_Then_TheOneLookedAtIsSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_SeveralPickablesInReach_Then_TheOneLookedAtIsSelected::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			// The closest one is not the one looked at.
			scene.AddPickable(20.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(-20.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH * 0.5);
			scene.Look(20.0, 0.0);
		},
		[this](auto& scene)
		{
			TestTrue(TEXT("Right one selected"), scene.IsSelected(0));
			scene.Look(-20.0, 0.0);
		},
		[this](auto& scene) { TestTrue(TEXT("Left one selected"), scene.IsSelected(1)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_LookingDownAtPickable_Then_CameraPitchCounts,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_LookingDownAtPickable_Then_CameraPitchCounts",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_LookingDownAtPickable_Then_CameraPitchCounts::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(0.0, -50.0, PICKUP_SELECTION_TEST_IN_REACH);
		},
		[this](auto& scene)
		{
			TestTrue(TEXT("Front one selected"), scene.IsSelected(0));
			scene.Look(0.0, -50.0);
		},
		[this](auto& scene) { TestTrue(TEXT("Low one selected"), scene.IsSelected(1)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_TwoPickablesAlmostEquallyCentered_Then_SelectionDoesNotFlicker,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_TwoPickablesAlmostEquallyCentered_Then_SelectionDoesNotFlicker",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_TwoPickablesAlmostEquallyCentered_Then_SelectionDoesNotFlicker::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			scene.AddPickable(10.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(-10.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.Look(10.0, 0.0);
		},
		[this](auto& scene)
		{
			TestTrue(TEXT("Right one selected"), scene.IsSelected(0));
			// The left one is now barely closer to the center (9 degrees against 11).
			scene.Look(-1.0, 0.0);
		},
		[this](auto& scene)
		{
			TestTrue(TEXT("Right one still selected"), scene.IsSelected(0));
			scene.Look(-10.0, 0.0);
		},
		[this](auto& scene) { TestTrue(TEXT("Left one selected when clearly looked at"), scene.IsSelected(1)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_WallBetweenPlayerAndPickable_Then_NotSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_WallBetweenPlayerAndPickable_Then_NotSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_WallBetweenPlayerAndPickable_Then_NotSelected::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH); },
		[this](auto& scene)
		{
			TestTrue(TEXT("Selected without wall"), scene.IsSelected(0));
			scene.AddWall(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH * 0.5);
		},
		[this](auto& scene) { TestNull(TEXT("Selected behind the wall"), scene.GetSelected()); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_PickableInReachButNotLookedAt_Then_NotSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_PickableInReachButNotLookedAt_Then_NotSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_PickableInReachButNotLookedAt_Then_NotSelected::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH); },
		[this](auto& scene)
		{
			TestTrue(TEXT("Selected when looked at"), scene.IsSelected(0));
			scene.Look(180.0, 0.0);
		},
		[this](auto& scene) { TestNull(TEXT("Selected behind the player"), scene.GetSelected()); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupSelectionTest_When_SelectedPickableIsPickedUp_Then_NextOneIsSelected,
	"BattleRoyale.SinglePlayer.Pickup.Selection.When_SelectedPickableIsPickedUp_Then_NextOneIsSelected",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupSelectionTest_When_SelectedPickableIsPickedUp_Then_NextOneIsSelected::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(15.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
		},
		[this](auto& scene)
		{
			if (!TestTrue(TEXT("First one selected"), scene.IsSelected(0)))
				return;
			auto* inventory = scene.Character->template FindComponentByClass<UInventoryComponent>();
			TestTrue(TEXT("First one picked up"), inventory && inventory->PickupObjectServer(scene.Character->GetPickupSelectorComponent()->GetSelectedPickableObject()));
		},
		[this](auto& scene) { TestTrue(TEXT("Next one selected"), scene.IsSelected(1)); }
	});
}

#endif
#endif
