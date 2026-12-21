#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "PlayerCameraManagerBase.generated.h"

/**
 * Camera manager of the players. While the view target is another player's pawn (a dead player spectating a
 * teammate), the camera chases that pawn from behind in third person instead of using its first-person camera,
 * whose arms and weapon only its owner sees.
 */
UCLASS()
class BATTLEROYALE_API APlayerCameraManagerBase : public APlayerCameraManager
{
	GENERATED_BODY()

protected:
	virtual void UpdateViewTarget(FTViewTarget& outViewTarget, float deltaTime) override;

private:
	// Third-person view of the spectated pawn, pulled in when a wall is in between.
	void ApplyChaseView(FTViewTarget& outViewTarget, const APawn* targetPawn) const;

	TWeakObjectPtr<const AActor> mLastViewTargetDbg; // TEMP
};
