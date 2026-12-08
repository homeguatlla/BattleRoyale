#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/PickupPromptData.h"
#include "BattleRoyale/core/HUD/Visor/VisorProjection.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "BattleRoyaleTests/SinglePlayerTests/Abilities/PickableObjectMock.h"

#if WITH_EDITOR
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// Level 1: pure rules of the pickup scan (visor projection, prompt data, when to scan).

namespace
{
	constexpr double PICKUP_SCAN_TEST_TOLERANCE = 1.0e-3;

	// The visor as it ships: 90 degrees of field of view, 16:9, 45 degrees of arc, half vertical curve.
	FVisorProjection PickupScanTestMakeProjection(float arcAngleDegrees = 45.0f, float verticalCurve = 0.5f)
	{
		FVisorProjection projection;
		projection.TanHalfFov = 1.0f;
		projection.Aspect = 16.0f / 9.0f;
		projection.ArcAngle = FMath::DegreesToRadians(arcAngleDegrees);
		projection.VerticalCurve = verticalCurve;
		return projection;
	}

	void PickupScanTestCheckPoint(FAutomationTestBase& test, const FVisorProjection& projection, const FVector2D& screenUV, const FVector2D& expectedVisorUV)
	{
		const auto visorUV = projection.ScreenToVisor(screenUV);
		const auto what = FString::Printf(TEXT("Screen (%.2f, %.2f) arc %.0f curve %.1f"),
			screenUV.X, screenUV.Y, FMath::RadiansToDegrees(projection.ArcAngle), projection.VerticalCurve);
		test.TestEqual(*(what + TEXT(" X")), visorUV.X, expectedVisorUV.X, PICKUP_SCAN_TEST_TOLERANCE);
		test.TestEqual(*(what + TEXT(" Y")), visorUV.Y, expectedVisorUV.Y, PICKUP_SCAN_TEST_TOLERANCE);
	}
}

// Visor projection

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_ScreenCentre_Then_VisorCentre,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_ScreenCentre_Then_VisorCentre",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_ScreenCentre_Then_VisorCentre::RunTest(const FString& Parameters)
{
	PickupScanTestCheckPoint(*this, PickupScanTestMakeProjection(), FVector2D(0.5f, 0.5f), FVector2D(0.5f, 0.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_ScreenCorners_Then_VisorCorners,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_ScreenCorners_Then_VisorCorners",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_ScreenCorners_Then_VisorCorners::RunTest(const FString& Parameters)
{
	// The cylinder is fitted so the corners never move, whatever the arc and the curve.
	const TArray<FVisorProjection> projections = {
		PickupScanTestMakeProjection(45.0f, 0.5f),
		PickupScanTestMakeProjection(90.0f, 1.0f),
		PickupScanTestMakeProjection(20.0f, 0.0f)
	};
	const TArray<FVector2D> corners = { FVector2D(0.0f, 0.0f), FVector2D(1.0f, 0.0f), FVector2D(0.0f, 1.0f), FVector2D(1.0f, 1.0f) };
	for (const auto& projection : projections)
	{
		for (const auto& corner : corners)
			PickupScanTestCheckPoint(*this, projection, corner, corner);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_NoArc_Then_ScreenEqualsVisor,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_NoArc_Then_ScreenEqualsVisor",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_NoArc_Then_ScreenEqualsVisor::RunTest(const FString& Parameters)
{
	const auto projection = PickupScanTestMakeProjection(0.0f, 1.0f);
	for (const auto& point : { FVector2D(0.2f, 0.3f), FVector2D(0.75f, 0.5f), FVector2D(0.9f, 0.1f) })
		PickupScanTestCheckPoint(*this, projection, point, point);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_PointBetweenCentreAndEdge_Then_SamplesFurtherFromCentre,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_PointBetweenCentreAndEdge_Then_SamplesFurtherFromCentre",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_PointBetweenCentreAndEdge_Then_SamplesFurtherFromCentre::RunTest(const FString& Parameters)
{
	// The centre of the cylinder is further away, so it looks smaller: a screen point between the centre
	// and an edge shows visor content further from the centre. Values from the material formula.
	const auto projection = PickupScanTestMakeProjection();
	PickupScanTestCheckPoint(*this, projection, FVector2D(0.75f, 0.5f), FVector2D(0.77908f, 0.5f));
	PickupScanTestCheckPoint(*this, projection, FVector2D(0.5f, 0.25f), FVector2D(0.5f, 0.22514f));
	PickupScanTestCheckPoint(*this, projection, FVector2D(0.75f, 0.25f), FVector2D(0.77908f, 0.23295f));
	return true;
}

// Prompt data

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_MakePickupPromptData_Then_CopiesNameLocationAndValue,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_MakePickupPromptData_Then_CopiesNameLocationAndValue",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_MakePickupPromptData_Then_CopiesNameLocationAndValue::RunTest(const FString& Parameters)
{
	auto* pickable = NewObject<APickableObjectMock>();
	pickable->Initialize(FName("AssaultRifle"), 30, nullptr);
	pickable->SetLocation(FVector(100.0f, 200.0f, 50.0f));

	const auto data = UGameplayBlueprintFunctionLibrary::MakePickupPromptData(TScriptInterface<IPickupObject>(pickable));

	TestEqual(TEXT("Name"), data.Name, FName("AssaultRifle"));
	TestEqual(TEXT("Location"), data.Location, FVector(100.0f, 200.0f, 50.0f));
	TestEqual(TEXT("Value"), data.Value, 30);
	TestEqual(TEXT("No meshes: no extent"), data.Extent, FVector::ZeroVector);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_NoPickable_Then_EmptyPromptData,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_NoPickable_Then_EmptyPromptData",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_NoPickable_Then_EmptyPromptData::RunTest(const FString& Parameters)
{
	const auto data = UGameplayBlueprintFunctionLibrary::MakePickupPromptData(TScriptInterface<IPickupObject>());

	TestTrue(TEXT("No name"), data.Name.IsNone());
	TestEqual(TEXT("No value"), data.Value, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_BoxRotated_Then_CornersFollowRotation,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_BoxRotated_Then_CornersFollowRotation",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_BoxRotated_Then_CornersFollowRotation::RunTest(const FString& Parameters)
{
	FPickupPromptData data;
	data.Location = FVector(100.0f, 0.0f, 0.0f);
	data.Extent = FVector(10.0f, 20.0f, 30.0f);
	// Turned 90 degrees: the box X axis points to world +Y.
	data.Rotation = FRotator(0.0f, 90.0f, 0.0f).Quaternion();

	const auto corners = UGameplayBlueprintFunctionLibrary::GetPickupBoxCorners(data);

	if (!TestEqual(TEXT("Eight corners"), corners.Num(), 8))
		return true;
	TestEqual(TEXT("Corner -X -Y -Z"), corners[0], FVector(120.0f, -10.0f, -30.0f), 1.0e-3f);
	TestEqual(TEXT("Corner +X +Y +Z"), corners[7], FVector(80.0f, 10.0f, 30.0f), 1.0e-3f);
	TestEqual(TEXT("Bit 0 walks the box X edge"), corners[1] - corners[0], FVector(0.0f, 20.0f, 0.0f), 1.0e-3f);
	TestEqual(TEXT("Bit 1 walks the box Y edge"), corners[2] - corners[0], FVector(-40.0f, 0.0f, 0.0f), 1.0e-3f);
	TestEqual(TEXT("Bit 2 walks the box Z edge"), corners[4] - corners[0], FVector(0.0f, 0.0f, 60.0f), 1.0e-3f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_CameraInFrontOfFace_Then_BackEdgesHidden,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_CameraInFrontOfFace_Then_BackEdgesHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_CameraInFrontOfFace_Then_BackEdgesHidden::RunTest(const FString& Parameters)
{
	FPickupPromptData data;
	data.Extent = FVector(10.0f, 10.0f, 10.0f);

	// Only the +X face is seen: only its 4 edges (along Y and Z, on the +X corners).
	const auto visibleEdges = UGameplayBlueprintFunctionLibrary::GetPickupBoxVisibleEdges(data, FVector(100.0f, 0.0f, 0.0f));

	if (!TestEqual(TEXT("Eight corners"), visibleEdges.Num(), 8))
		return true;
	for (auto corner = 0; corner < 8; ++corner)
	{
		const uint8 expected = corner & 1 ? 0b110 : 0;
		TestEqual(*FString::Printf(TEXT("Corner %d edges"), corner), visibleEdges[corner], expected);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_CameraOnDiagonal_Then_FarCornerHidden,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_CameraOnDiagonal_Then_FarCornerHidden",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_CameraOnDiagonal_Then_FarCornerHidden::RunTest(const FString& Parameters)
{
	FPickupPromptData data;
	data.Location = FVector(500.0f, 0.0f, 0.0f);
	data.Extent = FVector(10.0f, 20.0f, 30.0f);
	// Turned 90 degrees: the box +X face looks to world +Y.
	data.Rotation = FRotator(0.0f, 90.0f, 0.0f).Quaternion();

	// Camera on the side of the box +X, +Y and +Z faces: corner 0 (-X -Y -Z) is the hidden one.
	const auto cameraLocation = data.Location + data.Rotation.RotateVector(FVector(100.0f, 100.0f, 100.0f));
	const auto visibleEdges = UGameplayBlueprintFunctionLibrary::GetPickupBoxVisibleEdges(data, cameraLocation);

	if (!TestEqual(TEXT("Eight corners"), visibleEdges.Num(), 8))
		return true;
	TestEqual(TEXT("Far corner: no edges"), visibleEdges[0], static_cast<uint8>(0));
	TestEqual(TEXT("Near corner: all edges"), visibleEdges[7], static_cast<uint8>(0b111));
	for (auto corner = 1; corner < 7; ++corner)
		TestTrue(*FString::Printf(TEXT("Corner %d has edges"), corner), visibleEdges[corner] != 0);
	return true;
}

// When to scan

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_NormalAndTarget_Then_ShowScan,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_NormalAndTarget_Then_ShowScan",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_NormalAndTarget_Then_ShowScan::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Normal with a target"), UGameplayBlueprintFunctionLibrary::ShouldShowPickupScan(ESuitMode::Normal, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_Combat_Then_HideScan,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_Combat_Then_HideScan",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_Combat_Then_HideScan::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Combat with a target"), UGameplayBlueprintFunctionLibrary::ShouldShowPickupScan(ESuitMode::Combat, true));
	TestFalse(TEXT("Combat without a target"), UGameplayBlueprintFunctionLibrary::ShouldShowPickupScan(ESuitMode::Combat, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupScanRulesTest_When_NoTarget_Then_HideScan,
	"BattleRoyale.SinglePlayer.Pickup.Rules.When_NoTarget_Then_HideScan",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPickupScanRulesTest_When_NoTarget_Then_HideScan::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Normal without a target"), UGameplayBlueprintFunctionLibrary::ShouldShowPickupScan(ESuitMode::Normal, false));
	return true;
}

#endif
#endif
