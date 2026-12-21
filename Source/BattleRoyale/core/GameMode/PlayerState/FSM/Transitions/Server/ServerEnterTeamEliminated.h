#pragma once

#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/PlayerStateStates.h"
#include "BattleRoyale/core/Utils/FSM/fsm/BaseTransition.h"

namespace BRPlayerStateFSM
{
	class PlayerStateContext;

	// Dead (after the death screen time) or spectating, and nobody of the squad is alive: the team is out.
	class ServerEnterTeamEliminated : public core::utils::FSM::BaseTransition<PlayerStateState, PlayerStateContext>
	{
	public:
		ServerEnterTeamEliminated(StatePtr origin, StatePtr destination);
		virtual ~ServerEnterTeamEliminated() = default;

		void OnInit() override;
		bool CanPerformTransition() const override;

	private:
		IIPlayerState* mPlayerState = nullptr;
	};
};
