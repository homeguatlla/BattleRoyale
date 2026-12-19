#include "SquadTestMocks.h"

void USquadListenerMock::OnRefreshSquad(const TArray<FSquadMemberData>& members)
{
	++NumRefreshes;
	LastMembers = members;
}
