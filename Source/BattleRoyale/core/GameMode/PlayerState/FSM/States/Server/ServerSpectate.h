#pragma once

#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/PlayerStateStates.h"
#include "BattleRoyale/core/Utils/FSM/fsm/BaseState.h"

namespace BRPlayerStateFSM
{
	class PlayerStateContext;

	// Dead with the squad still alive: the camera follows a living teammate, and moves to the next one when it dies.
	class ServerSpectate : public core::utils::FSM::BaseState<PlayerStateState, PlayerStateContext>
	{
	public:
		ServerSpectate() = default;
		virtual ~ServerSpectate() = default;

		PlayerStateState GetID() const override { return PlayerStateState::STATE_SPECTATE_SERVER; }

		virtual void OnInit() override;
		virtual void OnEnter(float deltaTime) override;
		virtual void OnUpdate(float deltaTime) override;

	private:
		IIPlayerState* mPlayerState = nullptr;
	};
};
