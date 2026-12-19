#pragma once

#include "CoreMinimal.h"
#include "BattleRoyale/core/Team/SquadMemberData.h"
#include "SquadTestMocks.generated.h"

// Records the squad refreshes broadcast by the EventDispatcher (dynamic delegate, needs a UFUNCTION).
UCLASS()
class BATTLEROYALETESTS_API USquadListenerMock : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void OnRefreshSquad(const TArray<FSquadMemberData>& members);

	int32 NumRefreshes = 0;
	TArray<FSquadMemberData> LastMembers;
};
