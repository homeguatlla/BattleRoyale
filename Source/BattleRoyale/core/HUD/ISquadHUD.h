#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/Team/SquadMemberData.h"
#include "UObject/Interface.h"
#include "ISquadHUD.generated.h"

UINTERFACE()
class USquadHUD : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALE_API ISquadHUD
{
	GENERATED_BODY()

public:
	// The local player's teammates changed (someone joined or left, was hurt or died). Empty when solo.
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Squad HUD")
	void OnRefreshSquad(const TArray<FSquadMemberData>& members);
};
