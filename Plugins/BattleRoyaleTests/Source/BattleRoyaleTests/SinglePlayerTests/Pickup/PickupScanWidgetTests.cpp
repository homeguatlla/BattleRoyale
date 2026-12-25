#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/BattleRoyaleHUD.h"
#include "BattleRoyale/core/HUD/IPickupHUD.h"
#include "BattleRoyale/core/HUD/ISuitModeHUD.h"
#include "BattleRoyale/core/HUD/PickupPromptData.h"
#include "BattleRoyale/core/HUD/Visor/VisorLayer.h"
#include "BattleRoyale/core/HUD/Visor/VisorPickupPromptWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorPickupScanWidget.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "BattleRoyaleTests/SinglePlayerTests/Abilities/PickableObjectMock.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BattleRoyaleTests/SinglePlayerTests/Suit/SuitTestUtils.h"

// Level 3: the pickup scan module on the SampleTest map (it needs the local player and its camera).

namespace
{
	const FName PICKUP_SCAN_TEST_NAME("AssaultRifle");
	constexpr int32 PICKUP_SCAN_TEST_VALUE = 30;
	// Seconds for the camera to compute its view after the map loads.
	constexpr float PICKUP_SCAN_TEST_CAMERA_WAIT = 0.3f;

	APlayerController* PickupScanTestGetPlayerController(const ACharacterBase* character)
	{
		return Cast<APlayerController>(character->GetController());
	}

	// An object in front of the camera, a bit to the right and up so it isn't at the screen centre.
	FPickupPromptData PickupScanTestMakeData(const APlayerController* playerController)
	{
		FPickupPromptData data;
		data.Name = PICKUP_SCAN_TEST_NAME;
		data.Value = PICKUP_SCAN_TEST_VALUE;
		const auto* cameraManager = playerController->PlayerCameraManager.Get();
		const auto cameraRotation = cameraManager->GetCameraRotation();
		data.Location = cameraManager->GetCameraLocation()
			+ cameraRotation.Vector() * 500.0f
			+ FRotationMatrix(cameraRotation).GetUnitAxis(EAxis::Y) * 150.0f
			+ FRotationMatrix(cameraRotation).GetUnitAxis(EAxis::Z) * 80.0f;
		return data;
	}

	// A pickable with a 1 m cube 50 cm above its pivot, plus a big pickup collision sphere that must not count.
	APickableObjectMock* PickupScanTestSpawnCube(UWorld& world, const FVector& pivot, const FRotator& rotation)
	{
		auto* cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		auto* pickable = cube ? world.SpawnActor<APickableObjectMock>(pivot, rotation) : nullptr;
		if (!pickable)
			return nullptr;
		pickable->Initialize(FName("Cube"), 1, nullptr);
		pickable->SetLocation(pivot);
		auto* root = NewObject<USceneComponent>(pickable, TEXT("Root"));
		pickable->SetRootComponent(root);
		root->RegisterComponent();
		pickable->SetActorLocationAndRotation(pivot, rotation);
		auto* mesh = NewObject<UStaticMeshComponent>(pickable, TEXT("Mesh"));
		mesh->SetStaticMesh(cube);
		mesh->SetupAttachment(root);
		mesh->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));
		mesh->RegisterComponent();
		auto* collision = NewObject<USphereComponent>(pickable, TEXT("PickupCollision"));
		collision->SetSphereRadius(300.0f);
		collision->SetupAttachment(root);
		collision->RegisterComponent();
		return pickable;
	}

	UVisorPickupScanWidget* PickupScanTestCreateModule(APlayerController* playerController)
	{
		return CreateWidget<UVisorPickupScanWidget>(playerController, UVisorPickupScanWidget::StaticClass());
	}
}

// Every test needs the player character, its controller and a scan module of the local player.
#define PICKUP_SCAN_TEST_SETUP() \
	SUIT_TEST_GET_CHARACTER(character); \
	auto* playerController = PickupScanTestGetPlayerController(character); \
	if (!TestNotNull(TEXT("Player controller"), playerController)) { return false; } \
	auto* module = PickupScanTestCreateModule(playerController); \
	if (!TestNotNull(TEXT("Scan module"), module)) { return false; } \
	const auto data = PickupScanTestMakeData(playerController);

// Visibility by suit mode

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_TargetShownInNormal_Then_ScanVisible,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_TargetShownInNormal_Then_ScanVisible",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_TargetShownInNormal_Then_ScanVisible::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();

	IPickupHUD::Execute_OnShowPickupPrompt(module, data);

	TestTrue(TEXT("Scan visible"), module->IsScanVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_TargetShownInCombat_Then_ScanHidden,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_TargetShownInCombat_Then_ScanHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_TargetShownInCombat_Then_ScanHidden::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);

	IPickupHUD::Execute_OnShowPickupPrompt(module, data);

	TestFalse(TEXT("Scan hidden"), module->IsScanVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_EnterCombatWhileScanning_Then_ScanHides,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_EnterCombatWhileScanning_Then_ScanHides",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_EnterCombatWhileScanning_Then_ScanHides::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	IPickupHUD::Execute_OnShowPickupPrompt(module, data);

	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);

	TestFalse(TEXT("Scan hidden"), module->IsScanVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_BackToNormalWithTarget_Then_ScanReappears,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_BackToNormalWithTarget_Then_ScanReappears",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_BackToNormalWithTarget_Then_ScanReappears::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	IPickupHUD::Execute_OnShowPickupPrompt(module, data);
	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Combat);

	ISuitModeHUD::Execute_OnSuitModeChanged(module, ESuitMode::Normal);

	TestTrue(TEXT("Scan visible again"), module->IsScanVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_TargetHidden_Then_ScanHides,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_TargetHidden_Then_ScanHides",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_TargetHidden_Then_ScanHides::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	IPickupHUD::Execute_OnShowPickupPrompt(module, data);

	IPickupHUD::Execute_OnHidePickupPrompt(module);

	TestFalse(TEXT("Scan hidden"), module->IsScanVisible());
	return true;
}

// ID card

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_TargetShown_Then_CardTypesIdentifyingThenName,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_TargetShown_Then_CardTypesIdentifyingThenName",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_TargetShown_Then_CardTypesIdentifyingThenName::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();

	IPickupHUD::Execute_OnShowPickupPrompt(module, data);

	TestTrue(TEXT("Identifying first"), module->GetCardText().StartsWith(TEXT("IDENTIFICANDO")));
	TestFalse(TEXT("Not the name yet"), module->GetCardText().Contains(TEXT("Assault Rifle")));

	// Identify time plus enough to type the whole card.
	const auto waitTime = module->IdentifyTime + 1.5f;
	auto weakModule = MakeWeakObjectPtr(module);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(waitTime));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakModule]()
	{
		if (TestTrue(TEXT("Module still valid"), weakModule.IsValid()))
		{
			const auto cardText = weakModule->GetCardText();
			TestTrue(TEXT("Card shows the name"), cardText.Contains(TEXT("Assault Rifle")));
			TestTrue(TEXT("Card shows the amount"), cardText.Contains(FString::FromInt(PICKUP_SCAN_TEST_VALUE)));
		}
		return true;
	}));
	return true;
}

// Brackets over the object

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_TargetShown_Then_BracketsAtProjectedPosition,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_TargetShown_Then_BracketsAtProjectedPosition",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_TargetShown_Then_BracketsAtProjectedPosition::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	auto* hud = Cast<ABattleRoyaleHUD>(playerController->GetHUD());
	auto* visorLayer = hud ? hud->GetVisorLayer() : nullptr;
	if (!TestNotNull(TEXT("Visor layer"), visorLayer))
		return false;
	visorLayer->AddModule(module);

	// The camera computes its view on the first frames after the map loads: project after that.
	auto weakController = MakeWeakObjectPtr(playerController);
	auto weakModule = MakeWeakObjectPtr(module);
	auto weakVisorLayer = MakeWeakObjectPtr(visorLayer);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKUP_SCAN_TEST_CAMERA_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakController, weakModule, weakVisorLayer]()
	{
		if (!TestTrue(TEXT("Still valid"), weakController.IsValid() && weakModule.IsValid() && weakVisorLayer.IsValid()))
			return true;
		const auto targetData = PickupScanTestMakeData(weakController.Get());
		IPickupHUD::Execute_OnShowPickupPrompt(weakModule.Get(), targetData);

		FVector2D screenPosition;
		int32 viewportWidth = 0;
		int32 viewportHeight = 0;
		weakController->GetViewportSize(viewportWidth, viewportHeight);
		if (!TestTrue(TEXT("Object on screen"), weakController->ProjectWorldLocationToScreen(targetData.Location, screenPosition))
			|| !TestTrue(TEXT("Viewport size"), viewportWidth > 0 && viewportHeight > 0))
			return true;
		const auto screenUV = FVector2D(screenPosition.X / viewportWidth, screenPosition.Y / viewportHeight);
		const auto expected = weakVisorLayer->GetProjection().ScreenToVisor(screenUV);

		const auto brackets = weakModule->GetBracketsPosition();
		TestEqual(TEXT("Brackets X"), brackets.X, expected.X, 0.01);
		TestEqual(TEXT("Brackets Y"), brackets.Y, expected.Y, 0.01);
		TestTrue(TEXT("Not at the centre"), !brackets.Equals(FVector2D(0.5f, 0.5f), 0.02f));
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_TargetHasExtent_Then_BracketsFrameIt,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_TargetHasExtent_Then_BracketsFrameIt",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_TargetHasExtent_Then_BracketsFrameIt::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();

	auto weakController = MakeWeakObjectPtr(playerController);
	auto weakModule = MakeWeakObjectPtr(module);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKUP_SCAN_TEST_CAMERA_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakController, weakModule]()
	{
		if (!TestTrue(TEXT("Still valid"), weakController.IsValid() && weakModule.IsValid()))
			return true;
		auto boxData = PickupScanTestMakeData(weakController.Get());
		boxData.Extent = FVector(60.0f, 60.0f, 20.0f);
		IPickupHUD::Execute_OnShowPickupPrompt(weakModule.Get(), boxData);

		const auto& box = weakModule->GetBracketsBox();
		const auto& centre = weakModule->GetBracketsPosition();
		TestTrue(TEXT("Box has width"), box.Max.X - box.Min.X > 0.01);
		TestTrue(TEXT("Box has height"), box.Max.Y - box.Min.Y > 0.005);
		TestTrue(TEXT("Centre inside the box"), box.IsInside(centre));
		return true;
	}));
	return true;
}

// Prompt data from a real object in the world

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_PickableHasMesh_Then_PromptUsesMeshBounds,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_PickableHasMesh_Then_PromptUsesMeshBounds",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_PickableHasMesh_Then_PromptUsesMeshBounds::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	const auto pivot = FVector(1000.0f, 0.0f, 100.0f);
	auto* pickable = PickupScanTestSpawnCube(*character->GetWorld(), pivot, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Pickable with a cube spawned"), pickable))
		return false;

	const auto promptData = UGameplayBlueprintFunctionLibrary::MakePickupPromptData(TScriptInterface<IPickupObject>(pickable));
	pickable->Destroy();

	TestEqual(TEXT("Centre of the mesh"), promptData.Location, pivot + FVector(0.0f, 0.0f, 50.0f), 1.0f);
	TestEqual(TEXT("Mesh half size, not the sphere"), promptData.Extent, FVector(50.0f, 50.0f, 50.0f), 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_PickableRotated_Then_PromptBoxFollowsObject,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_PickableRotated_Then_PromptBoxFollowsObject",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_PickableRotated_Then_PromptBoxFollowsObject::RunTest(const FString& Parameters)
{
	SUIT_TEST_GET_CHARACTER(character);
	const auto pivot = FVector(1000.0f, 0.0f, 100.0f);
	const auto rotation = FRotator(0.0f, 45.0f, 0.0f);
	auto* pickable = PickupScanTestSpawnCube(*character->GetWorld(), pivot, rotation);
	if (!TestNotNull(TEXT("Pickable with a cube spawned"), pickable))
		return false;

	const auto promptData = UGameplayBlueprintFunctionLibrary::MakePickupPromptData(TScriptInterface<IPickupObject>(pickable));
	pickable->Destroy();

	// A world box would grow to ~70 cm on X and Y; the object's own box keeps the cube size.
	TestEqual(TEXT("Centre of the mesh"), promptData.Location, pivot + FVector(0.0f, 0.0f, 50.0f), 1.0f);
	TestEqual(TEXT("Half size of the cube itself"), promptData.Extent, FVector(50.0f, 50.0f, 50.0f), 1.0f);
	TestTrue(TEXT("Rotation of the object"), promptData.Rotation.Equals(rotation.Quaternion(), 1.0e-3f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_TargetRotated_Then_BracketsFrameRotatedBox,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_TargetRotated_Then_BracketsFrameRotatedBox",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_TargetRotated_Then_BracketsFrameRotatedBox::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	auto* hud = Cast<ABattleRoyaleHUD>(playerController->GetHUD());
	auto* visorLayer = hud ? hud->GetVisorLayer() : nullptr;
	if (!TestNotNull(TEXT("Visor layer"), visorLayer))
		return false;
	visorLayer->AddModule(module);

	auto weakController = MakeWeakObjectPtr(playerController);
	auto weakModule = MakeWeakObjectPtr(module);
	auto weakVisorLayer = MakeWeakObjectPtr(visorLayer);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKUP_SCAN_TEST_CAMERA_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakController, weakModule, weakVisorLayer]()
	{
		if (!TestTrue(TEXT("Still valid"), weakController.IsValid() && weakModule.IsValid() && weakVisorLayer.IsValid()))
			return true;
		// A long bar turned 45 degrees: framing it unrotated gives a clearly different box.
		auto barData = PickupScanTestMakeData(weakController.Get());
		barData.Extent = FVector(100.0f, 10.0f, 10.0f);
		barData.Rotation = FRotator(0.0f, 45.0f, 0.0f).Quaternion();
		IPickupHUD::Execute_OnShowPickupPrompt(weakModule.Get(), barData);

		int32 viewportWidth = 0;
		int32 viewportHeight = 0;
		weakController->GetViewportSize(viewportWidth, viewportHeight);
		if (!TestTrue(TEXT("Viewport size"), viewportWidth > 0 && viewportHeight > 0))
			return true;
		const auto projection = weakVisorLayer->GetProjection();
		auto expectedBox = FBox2D(ForceInit);
		for (const auto signX : { -1.0, 1.0 })
		{
			for (const auto signY : { -1.0, 1.0 })
			{
				for (const auto signZ : { -1.0, 1.0 })
				{
					const auto corner = barData.Location + barData.Rotation.RotateVector(barData.Extent * FVector(signX, signY, signZ));
					FVector2D screenPosition;
					if (!TestTrue(TEXT("Corner on screen"), weakController->ProjectWorldLocationToScreen(corner, screenPosition)))
						return true;
					expectedBox += projection.ScreenToVisor(FVector2D(screenPosition.X / viewportWidth, screenPosition.Y / viewportHeight));
				}
			}
		}

		const auto& box = weakModule->GetBracketsBox();
		TestEqual(TEXT("Box min X"), box.Min.X, expectedBox.Min.X, 0.01);
		TestEqual(TEXT("Box min Y"), box.Min.Y, expectedBox.Min.Y, 0.01);
		TestEqual(TEXT("Box max X"), box.Max.X, expectedBox.Max.X, 0.01);
		TestEqual(TEXT("Box max Y"), box.Max.Y, expectedBox.Max.Y, 0.01);
		return true;
	}));
	return true;
}

// 3D corner marks

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_TargetShown_Then_MarksAtProjectedBoxCorners,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_TargetShown_Then_MarksAtProjectedBoxCorners",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_TargetShown_Then_MarksAtProjectedBoxCorners::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	auto* hud = Cast<ABattleRoyaleHUD>(playerController->GetHUD());
	auto* visorLayer = hud ? hud->GetVisorLayer() : nullptr;
	if (!TestNotNull(TEXT("Visor layer"), visorLayer))
		return false;
	visorLayer->AddModule(module);

	auto weakController = MakeWeakObjectPtr(playerController);
	auto weakModule = MakeWeakObjectPtr(module);
	auto weakVisorLayer = MakeWeakObjectPtr(visorLayer);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKUP_SCAN_TEST_CAMERA_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakController, weakModule, weakVisorLayer]()
	{
		if (!TestTrue(TEXT("Still valid"), weakController.IsValid() && weakModule.IsValid() && weakVisorLayer.IsValid()))
			return true;
		auto boxData = PickupScanTestMakeData(weakController.Get());
		boxData.Extent = FVector(60.0f, 20.0f, 15.0f);
		boxData.Rotation = FRotator(10.0f, 30.0f, 0.0f).Quaternion();
		IPickupHUD::Execute_OnShowPickupPrompt(weakModule.Get(), boxData);

		int32 viewportWidth = 0;
		int32 viewportHeight = 0;
		weakController->GetViewportSize(viewportWidth, viewportHeight);
		if (!TestTrue(TEXT("Viewport size"), viewportWidth > 0 && viewportHeight > 0))
			return true;
		TestTrue(TEXT("Marks visible"), weakModule->AreBoxMarksVisible());
		const auto& points = weakModule->GetBoxMarkPoints();
		if (!TestEqual(TEXT("Eight points"), points.Num(), 8))
			return true;

		const auto projection = weakVisorLayer->GetProjection();
		for (auto index = 0; index < 8; ++index)
		{
			const auto signs = FVector(index & 1 ? 1.0 : -1.0, index & 2 ? 1.0 : -1.0, index & 4 ? 1.0 : -1.0);
			const auto corner = boxData.Location + boxData.Rotation.RotateVector(boxData.Extent * signs);
			FVector2D screenPosition;
			if (!TestTrue(TEXT("Corner on screen"), weakController->ProjectWorldLocationToScreen(corner, screenPosition)))
				return true;
			const auto expected = projection.ScreenToVisor(FVector2D(screenPosition.X / viewportWidth, screenPosition.Y / viewportHeight));
			TestEqual(*FString::Printf(TEXT("Point %d X"), index), points[index].X, expected.X, 0.01);
			TestEqual(*FString::Printf(TEXT("Point %d Y"), index), points[index].Y, expected.Y, 0.01);
		}
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_CornerBehindCamera_Then_MarksHidden,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_CornerBehindCamera_Then_MarksHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_CornerBehindCamera_Then_MarksHidden::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();

	auto weakController = MakeWeakObjectPtr(playerController);
	auto weakModule = MakeWeakObjectPtr(module);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKUP_SCAN_TEST_CAMERA_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakController, weakModule]()
	{
		if (!TestTrue(TEXT("Still valid"), weakController.IsValid() && weakModule.IsValid()))
			return true;
		// A 2 m box whose centre is 30 cm in front of the camera: its back corners are behind it.
		const auto* cameraManager = weakController->PlayerCameraManager.Get();
		auto closeData = PickupScanTestMakeData(weakController.Get());
		closeData.Location = cameraManager->GetCameraLocation() + cameraManager->GetCameraRotation().Vector() * 30.0f;
		closeData.Extent = FVector(100.0f, 100.0f, 100.0f);
		IPickupHUD::Execute_OnShowPickupPrompt(weakModule.Get(), closeData);

		TestFalse(TEXT("Marks hidden"), weakModule->AreBoxMarksVisible());
		TestTrue(TEXT("The scan (card) stays"), weakModule->IsScanVisible());
		return true;
	}));
	return true;
}

// Picked up

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_PickableAttached_Then_ScanHides,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_PickableAttached_Then_ScanHides",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_PickableAttached_Then_ScanHides::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	auto* pickable = PickupScanTestSpawnCube(*character->GetWorld(), data.Location, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Pickable with a cube spawned"), pickable))
		return false;
	const auto pickableData = UGameplayBlueprintFunctionLibrary::MakePickupPromptData(TScriptInterface<IPickupObject>(pickable));
	IPickupHUD::Execute_OnShowPickupPrompt(module, pickableData);
	const auto isVisibleOnTheFloor = module->IsScanVisible();

	// Picked up: the weapon goes to the character's hand before the prompt is hidden.
	pickable->AttachToActor(character, FAttachmentTransformRules::KeepWorldTransform);
	const auto isVisibleInTheHand = module->IsScanVisible();
	pickable->Destroy();

	TestTrue(TEXT("Scanned on the floor"), isVisibleOnTheFloor);
	TestFalse(TEXT("Not scanned once picked up"), isVisibleInTheHand);
	return true;
}

// Pickup key and place of the card

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_PickableSelected_Then_ItsCardShowsTheKey,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_PickableSelected_Then_ItsCardShowsTheKey",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_PickableSelected_Then_ItsCardShowsTheKey::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	module->TakeWidget();

	IPickupHUD::Execute_OnShowPickupPrompt(module, data);

	const auto expectedKey = UGameplayBlueprintFunctionLibrary::GetInputKeyLabel(character,
		GET_FUNCTION_NAME_CHECKED(ACharacterBase, OnInputActionPickUp), module->KeyLabel);
	TestFalse(TEXT("There is a key"), expectedKey.IsEmpty());
	TestEqual(TEXT("Key on the card"), module->GetKeyText().ToString(), expectedKey.ToString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_PickableNearRightEdge_Then_CardOpensToTheLeft,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_PickableNearRightEdge_Then_CardOpensToTheLeft",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_PickableNearRightEdge_Then_CardOpensToTheLeft::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	module->TakeWidget();

	auto weakController = MakeWeakObjectPtr(playerController);
	auto weakModule = MakeWeakObjectPtr(module);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(PICKUP_SCAN_TEST_CAMERA_WAIT));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, weakController, weakModule]()
	{
		if (!TestTrue(TEXT("Still valid"), weakController.IsValid() && weakModule.IsValid()))
			return true;
		int32 viewportWidth = 0;
		int32 viewportHeight = 0;
		weakController->GetViewportSize(viewportWidth, viewportHeight);
		// An object 5 m away at that fraction of the screen width.
		const auto showAt = [&](double screenU)
		{
			FVector location;
			FVector direction;
			weakController->DeprojectScreenPositionToWorld(viewportWidth * screenU, viewportHeight * 0.5, location, direction);
			auto targetData = PickupScanTestMakeData(weakController.Get());
			targetData.Location = location + direction * 500.0;
			IPickupHUD::Execute_OnShowPickupPrompt(weakModule.Get(), targetData);
		};

		showAt(0.4);
		TestFalse(TEXT("On the right at the centre"), weakModule->IsCardOnLeft());
		showAt(0.92);
		TestTrue(TEXT("On the left near the right edge"), weakModule->IsCardOnLeft());
		showAt(0.4);
		TestFalse(TEXT("Back to the right"), weakModule->IsCardOnLeft());
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanWidgetTest_When_CombatMode_Then_ThePillShowsThePromptInstead,
	"BattleRoyale.SinglePlayer.Pickup.Scan.When_CombatMode_Then_ThePillShowsThePromptInstead",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanWidgetTest_When_CombatMode_Then_ThePillShowsThePromptInstead::RunTest(const FString& Parameters)
{
	PICKUP_SCAN_TEST_SETUP();
	auto* pill = CreateWidget<UVisorPickupPromptWidget>(playerController, UVisorPickupPromptWidget::StaticClass());
	if (!TestNotNull(TEXT("Pill"), pill))
		return false;
	pill->TakeWidget();

	IPickupHUD::Execute_OnShowPickupPrompt(pill, data);
	TestFalse(TEXT("No pill in normal mode: the card has the key"), pill->IsPromptVisible());
	ISuitModeHUD::Execute_OnSuitModeChanged(pill, ESuitMode::Combat);
	TestTrue(TEXT("Pill in combat"), pill->IsPromptVisible());
	IPickupHUD::Execute_OnHidePickupPrompt(pill);
	TestFalse(TEXT("No pill without object"), pill->IsPromptVisible());
	return true;
}

#undef PICKUP_SCAN_TEST_SETUP

#endif
#endif
