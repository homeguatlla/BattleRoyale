#include "ServerEnterSpectate.h"

#include "BattleRoyale/core/GameMode/PlayerState/FSM/PlayerStateContext.h"

namespace BRPlayerStateFSM
{
	ServerEnterSpectate::ServerEnterSpectate(StatePtr origin, StatePtr destination) :
		core::utils::FSM::BaseTransition<PlayerStateState, PlayerStateContext>(origin, destination)
	{
	}

	void ServerEnterSpectate::OnInit()
	{
		mPlayerState = GetContext()->GetPlayerState();
	}

	bool ServerEnterSpectate::CanPerformTransition() const
	{
		return GetContext()->IsTimeOver() && mPlayerState->HasLivingTeammate();
	}
};
