#include "CoreMinimal.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/Character/Components/InventoryComponent.h"
#include "BattleRoyale/core/Character/Components/PickupMarkersComponent.h"
#include "BattleRoyale/core/HUD/IPickupHUD.h"
#include "BattleRoyale/core/HUD/ISuitModeHUD.h"
#include "BattleRoyale/core/HUD/Visor/VisorPickupMarkersWidget.h"
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PickupTestUtils.h"

// The local player sees markers over the pickables around, further than they can be picked up.

namespace
{
	// Beyond the reach of the pickup, within the range of the markers.
	constexpr double PICKUP_MARKERS_TEST_DISTANCE = 800.0;
	constexpr double PICKUP_MARKERS_TEST_CLOSE = 150.0;
	constexpr double PICKUP_MARKERS_TEST_OUT_OF_RANGE = 1400.0;

	const TArray<FPickupMarkerData>& PickupMarkersTestGetMarkers(const FPickupTestScene& scene)
	{
		return scene.Character->GetPickupMarkersComponent()->GetMarkers();
	}

	bool PickupMarkersTestHasMarker(const FPickupTestScene& scene, int32 index)
	{
		const auto& pickable = scene.Pickables[index];
		return pickable.IsValid() && PickupMarkersTestGetMarkers(scene).ContainsByPredicate(
			[&pickable](const FPickupMarkerData& marker) { return marker.Pickable == pickable.Get(); });
	}

	// The visor module of the player, showing the markers of the scene.
	UVisorPickupMarkersWidget* PickupMarkersTestCreateModule(const FPickupTestScene& scene)
	{
		auto* playerController = Cast<APlayerController>(scene.Character->GetController());
		auto* module = playerController ? CreateWidget<UVisorPickupMarkersWidget>(playerController, UVisorPickupMarkersWidget::StaticClass()) : nullptr;
		if (!module)
			return nullptr;
		// Builds the widget tree, as when the visor draws it.
		module->TakeWidget();
		IPickupHUD::Execute_OnRefreshPickupMarkers(module, PickupMarkersTestGetMarkers(scene));
		return module;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupMarkersTest_When_SeveralPickablesNearby_Then_EachShowsAMarker,
	"BattleRoyale.SinglePlayer.Pickup.Markers.When_SeveralPickablesNearby_Then_EachShowsAMarker",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupMarkersTest_When_SeveralPickablesNearby_Then_EachShowsAMarker::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			scene.AddPickable(0.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
			scene.AddPickable(20.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
			scene.AddPickable(-20.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
			scene.AddPickable(10.0, 0.0, PICKUP_MARKERS_TEST_OUT_OF_RANGE);
			scene.AddPickable(180.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
		},
		[](auto& scene) {},
		[this](auto& scene)
		{
			TestEqual(TEXT("Markers"), PickupMarkersTestGetMarkers(scene).Num(), 3);
			for (auto i = 0; i < 3; ++i)
				TestTrue(*FString::Printf(TEXT("Pickable %d has a marker"), i), PickupMarkersTestHasMarker(scene, i));
			auto* module = PickupMarkersTestCreateModule(scene);
			if (TestNotNull(TEXT("Module"), module))
				TestEqual(TEXT("Markers on the visor"), module->GetNumVisibleMarkers(), 3);
		}
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupMarkersTest_When_PickableSelected_Then_OnlyItShowsTheFullPrompt,
	"BattleRoyale.SinglePlayer.Pickup.Markers.When_PickableSelected_Then_OnlyItShowsTheFullPrompt",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupMarkersTest_When_PickableSelected_Then_OnlyItShowsTheFullPrompt::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			scene.AddPickable(0.0, 0.0, PICKUP_SELECTION_TEST_IN_REACH);
			scene.AddPickable(20.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
		},
		[](auto& scene) {},
		[this](auto& scene)
		{
			TestTrue(TEXT("The close one is selected"), scene.IsSelected(0));
			auto* module = PickupMarkersTestCreateModule(scene);
			if (!TestNotNull(TEXT("Module"), module))
				return;
			const auto* selected = scene.Pickables[0].Get();
			const auto* other = scene.Pickables[1].Get();
			IPickupHUD::Execute_OnShowPickupPrompt(module, UGameplayBlueprintFunctionLibrary::MakePickupPromptData(
				scene.Character->GetPickupSelectorComponent()->GetSelectedPickableObject()));
			TestFalse(TEXT("The selected one has the prompt, not a marker"), module->IsMarkerVisible(selected));
			TestTrue(TEXT("The other one has a marker"), module->IsMarkerVisible(other));

			IPickupHUD::Execute_OnHidePickupPrompt(module);
			TestTrue(TEXT("Marker back without the prompt"), module->IsMarkerVisible(selected));
		}
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupMarkersTest_When_LookingAtFarPickable_Then_MarkerShowsNameWithoutKey,
	"BattleRoyale.SinglePlayer.Pickup.Markers.When_LookingAtFarPickable_Then_MarkerShowsNameWithoutKey",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupMarkersTest_When_LookingAtFarPickable_Then_MarkerShowsNameWithoutKey::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			scene.AddPickable(0.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
			scene.AddPickable(20.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
		},
		[](auto& scene) {},
		[this](auto& scene)
		{
			auto* module = PickupMarkersTestCreateModule(scene);
			if (!TestNotNull(TEXT("Module"), module))
				return;
			TestFalse(TEXT("The one looked at shows its name"), module->GetMarkerNameText(scene.Pickables[0].Get()).IsEmpty());
			TestTrue(TEXT("The other one has a marker"), module->IsMarkerVisible(scene.Pickables[1].Get()));
			TestTrue(TEXT("The other one shows no name"), module->GetMarkerNameText(scene.Pickables[1].Get()).IsEmpty());
			// The key is in the prompt, which follows the selection.
			TestNull(TEXT("Nothing can be picked up"), scene.GetSelected());
		}
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupMarkersTest_When_MorePickablesThanLimit_Then_ClosestToCrosshairAreShown,
	"BattleRoyale.SinglePlayer.Pickup.Markers.When_MorePickablesThanLimit_Then_ClosestToCrosshairAreShown",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupMarkersTest_When_MorePickablesThanLimit_Then_ClosestToCrosshairAreShown::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			// The furthest from the crosshair first.
			const auto numPickables = scene.Character->GetPickupMarkersComponent()->MaxMarkers + 2;
			for (auto i = numPickables - 1; i >= 0; --i)
				scene.AddPickable(i * 7.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
		},
		[](auto& scene) {},
		[this](auto& scene)
		{
			TestEqual(TEXT("Markers"), PickupMarkersTestGetMarkers(scene).Num(), scene.Character->GetPickupMarkersComponent()->MaxMarkers);
			for (auto i = 0; i < scene.Pickables.Num(); ++i)
				TestEqual(*FString::Printf(TEXT("Pickable %d has a marker"), i), PickupMarkersTestHasMarker(scene, i), i >= 2);
		}
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupMarkersTest_When_PickableBehindWall_Then_NoMarker,
	"BattleRoyale.SinglePlayer.Pickup.Markers.When_PickableBehindWall_Then_NoMarker",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupMarkersTest_When_PickableBehindWall_Then_NoMarker::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE); },
		[](auto& scene) {},
		[this](auto& scene)
		{
			TestTrue(TEXT("Marker without wall"), PickupMarkersTestHasMarker(scene, 0));
			scene.AddWall(0.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE * 0.5);
		},
		[](auto& scene) {},
		[this](auto& scene) { TestFalse(TEXT("Marker behind the wall"), PickupMarkersTestHasMarker(scene, 0)); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupMarkersTest_When_CombatMode_Then_FarMarkersHidden,
	"BattleRoyale.SinglePlayer.Pickup.Markers.When_CombatMode_Then_FarMarkersHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupMarkersTest_When_CombatMode_Then_FarMarkersHidden::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene) { scene.AddPickable(0.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE); },
		[](auto& scene) {},
		[this](auto& scene)
		{
			auto* module = PickupMarkersTestCreateModule(scene);
			if (!TestNotNull(TEXT("Module"), module))
				return;
			TestEqual(TEXT("Markers in normal mode"), module->GetNumVisibleMarkers(), 1);
			ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);
			TestEqual(TEXT("Markers in combat"), module->GetNumVisibleMarkers(), 0);
			ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Normal);
			TestEqual(TEXT("Markers back in normal mode"), module->GetNumVisibleMarkers(), 1);
		}
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupMarkersTest_When_PickablePickedUp_Then_ItsMarkerDisappears,
	"BattleRoyale.SinglePlayer.Pickup.Markers.When_PickablePickedUp_Then_ItsMarkerDisappears",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupMarkersTest_When_PickablePickedUp_Then_ItsMarkerDisappears::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene)
		{
			scene.AddPickable(0.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
			scene.AddPickable(20.0, 0.0, PICKUP_MARKERS_TEST_DISTANCE);
		},
		[](auto& scene) {},
		[this](auto& scene)
		{
			if (!TestTrue(TEXT("Marker before"), PickupMarkersTestHasMarker(scene, 0)))
				return;
			auto* inventory = scene.Character->template FindComponentByClass<UInventoryComponent>();
			TestTrue(TEXT("Picked up"), inventory && inventory->PickupObjectServer(scene.Pickables[0].Get()));
		},
		[](auto& scene) {},
		[this](auto& scene)
		{
			TestEqual(TEXT("Markers after"), PickupMarkersTestGetMarkers(scene).Num(), 1);
			TestTrue(TEXT("The other marker stays"), PickupMarkersTestHasMarker(scene, 1));
		}
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupMarkersTest_When_PickableIsClose_Then_MarkerStaysAboveIt,
	"BattleRoyale.SinglePlayer.Pickup.Markers.When_PickableIsClose_Then_MarkerStaysAboveIt",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupMarkersTest_When_PickableIsClose_Then_MarkerStaysAboveIt::RunTest(const FString& Parameters)
{
	return PickupTestRunSteps(this, {
		[](auto& scene) { scene.AddPickable(10.0, -10.0, PICKUP_MARKERS_TEST_CLOSE); },
		[](auto& scene) {},
		[this](auto& scene)
		{
			auto* module = PickupMarkersTestCreateModule(scene);
			auto* pickable = scene.Pickables[0].Get();
			const auto* playerController = Cast<APlayerController>(scene.Character->GetController());
			if (!TestNotNull(TEXT("Module"), module) || !TestTrue(TEXT("Marker"), module->IsMarkerVisible(pickable)))
				return;

			int32 viewportWidth = 0;
			int32 viewportHeight = 0;
			playerController->GetViewportSize(viewportWidth, viewportHeight);
			auto top = 1.0;
			const auto box = UGameplayBlueprintFunctionLibrary::MakePickupPromptData(TScriptInterface<IPickupObject>(pickable));
			for (const auto& corner : UGameplayBlueprintFunctionLibrary::GetPickupBoxCorners(box))
			{
				FVector2D screenPosition;
				if (TestTrue(TEXT("Corner on screen"), playerController->ProjectWorldLocationToScreen(corner, screenPosition)))
					top = FMath::Min(top, screenPosition.Y / viewportHeight);
			}
			TestEqual(TEXT("At the top of the object"), module->GetMarkerPosition(pickable).Y, top, 0.005);
		}
	});
}

#endif
#endif
