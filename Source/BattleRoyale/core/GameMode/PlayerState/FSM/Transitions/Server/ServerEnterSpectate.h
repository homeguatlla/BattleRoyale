#pragma once

#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/PlayerStateStates.h"
#include "BattleRoyale/core/Utils/FSM/fsm/BaseTransition.h"

namespace BRPlayerStateFSM
{
	class PlayerStateContext;

	// After the death screen time, with a teammate still alive: spectate it.
	class ServerEnterSpectate : public core::utils::FSM::BaseTransition<PlayerStateState, PlayerStateContext>
	{
	public:
		ServerEnterSpectate(StatePtr origin, StatePtr destination);
		virtual ~ServerEnterSpectate() = default;

		void OnInit() override;
		bool CanPerformTransition() const override;

	private:
		IIPlayerState* mPlayerState = nullptr;
	};
};
