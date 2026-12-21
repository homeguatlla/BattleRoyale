#include "ServerEnterTeamEliminated.h"

#include "BattleRoyale/core/GameMode/PlayerState/FSM/PlayerStateContext.h"

namespace BRPlayerStateFSM
{
	ServerEnterTeamEliminated::ServerEnterTeamEliminated(StatePtr origin, StatePtr destination) :
		core::utils::FSM::BaseTransition<PlayerStateState, PlayerStateContext>(origin, destination)
	{
	}

	void ServerEnterTeamEliminated::OnInit()
	{
		mPlayerState = GetContext()->GetPlayerState();
	}

	bool ServerEnterTeamEliminated::CanPerformTransition() const
	{
		return GetContext()->IsTimeOver() && !mPlayerState->HasLivingTeammate();
	}
};
