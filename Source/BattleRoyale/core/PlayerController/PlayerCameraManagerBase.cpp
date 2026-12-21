#include "PlayerCameraManagerBase.h"

#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr float CHASE_CAMERA_ARM_LENGTH = 300.0f;
	constexpr float CHASE_CAMERA_HEIGHT = 40.0f;
	constexpr float CHASE_CAMERA_PROBE_RADIUS = 12.0f;
	// Looking far up or down from behind someone hides them: keep the chase pitch moderate.
	constexpr float CHASE_CAMERA_MIN_PITCH = -40.0f;
	constexpr float CHASE_CAMERA_MAX_PITCH = 30.0f;
}

void APlayerCameraManagerBase::UpdateViewTarget(FTViewTarget& outViewTarget, float deltaTime)
{
	Super::UpdateViewTarget(outViewTarget, deltaTime);

	// Only another player's character: before the match the view target is the spectator pawn, which keeps its own camera.
	const auto* targetCharacter = Cast<ACharacter>(outViewTarget.Target);
	const auto* ownPawn = PCOwner ? PCOwner->GetPawn() : nullptr;
	if (targetCharacter && targetCharacter != ownPawn)
		ApplyChaseView(outViewTarget, targetCharacter);
}

void APlayerCameraManagerBase::ApplyChaseView(FTViewTarget& outViewTarget, const APawn* targetPawn) const
{
	const auto pivot = targetPawn->GetActorLocation() + FVector(0.0, 0.0, targetPawn->BaseEyeHeight);
	// On clients the aim pitch of other players comes from their replicated view pitch.
	auto aimRotation = targetPawn->GetBaseAimRotation();
	aimRotation.Pitch = FMath::ClampAngle(aimRotation.Pitch, CHASE_CAMERA_MIN_PITCH, CHASE_CAMERA_MAX_PITCH);
	aimRotation.Roll = 0.0;

	FVector location;
	FRotator rotation;
	UGameplayBlueprintFunctionLibrary::ComputeChaseView(pivot, aimRotation, CHASE_CAMERA_ARM_LENGTH, CHASE_CAMERA_HEIGHT, location, rotation);

	if (const auto* world = GetWorld())
	{
		FCollisionQueryParams params(SCENE_QUERY_STAT(SpectateChaseCamera), false, targetPawn);
		if (PCOwner && PCOwner->GetPawn())
			params.AddIgnoredActor(PCOwner->GetPawn());
		FHitResult hit;
		if (world->SweepSingleByChannel(hit, pivot, location, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(CHASE_CAMERA_PROBE_RADIUS), params))
			location = hit.Location;
	}

	outViewTarget.POV.Location = location;
	outViewTarget.POV.Rotation = rotation;
}
