#include "ServerSpectate.h"

#include "BattleRoyale/core/GameMode/PlayerState/FSM/PlayerStateContext.h"

namespace BRPlayerStateFSM
{
	void ServerSpectate::OnInit()
	{
		mPlayerState = GetContext()->GetPlayerState();
	}

	void ServerSpectate::OnEnter(float deltaTime)
	{
		UE_LOG(LogTemp, Warning, TEXT("[SpectateDbg] %s enters ServerSpectate"), *mPlayerState->GetPlayerNickName()); // TEMP
		mPlayerState->SpectateTeammateServer();
	}

	void ServerSpectate::OnUpdate(float deltaTime)
	{
		// Keeps the current teammate while alive; switches when it dies or leaves.
		mPlayerState->SpectateTeammateServer();
	}
};
