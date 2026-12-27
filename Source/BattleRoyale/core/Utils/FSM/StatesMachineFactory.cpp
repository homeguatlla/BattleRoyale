#include "StatesMachineFactory.h"

//FSM BattleRoyale States
#include <BattleRoyale/core/GameMode/BattleRoyale/FSM/States/Init.h>
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/States/Countdown.h"
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/States/GameLoop.h"
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/States/MatchEnd.h"
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/States/Reset.h"

//FSM BattleRoyale Transitions
#include <BattleRoyale/core/GameMode/BattleRoyale/FSM/Transitions/EnterCountdown.h>
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/States/Synchronize.h"
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/Transitions/EnterGameLoop.h"
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/Transitions/EnterMatchEnd.h"
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/Transitions/EnterReset.h"
#include "BattleRoyale/core/GameMode/BattleRoyale/FSM/Transitions/EnterSynchronize.h"

//FSM PlayerState States
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Init.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Client/ClientGameLoop.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Client/ClientRestart.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Client/ClientDead.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Client/ClientGameOver.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Client/ClientVictory.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Server/ServerGameLoop.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Server/ServerDead.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Server/ServerGameOver.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Server/ServerVictory.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/States/Server/ServerSpectate.h"

//FSM PlayerState Transitions
#include "BattleRoyale/core/GameMode/PlayerState/FSM/Transitions/EnterDead.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/Transitions/EnterGameLoop.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/Transitions/EnterRestart.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/Transitions/EnterVictory.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/Transitions/Server/ServerEnterGameOver.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/Transitions/Server/ServerEnterSpectate.h"
#include "BattleRoyale/core/GameMode/PlayerState/FSM/Transitions/Server/ServerEnterTeamEliminated.h"

#include "StatesMachineBuilder.h"
#include "BattleRoyale/core/GameMode/SinglePlayer/FSM/States/GameFinish.h"
#include "BattleRoyale/core/GameMode/SinglePlayer/FSM/States/GameLoopSP.h"
#include "BattleRoyale/core/GameMode/SinglePlayer/FSM/States/StartGame.h"
#include "BattleRoyale/core/GameMode/SinglePlayer/FSM/Transitions/EnterGameFinish.h"
#include "BattleRoyale/core/GameMode/SinglePlayer/FSM/Transitions/EnterGameLoopSP.h"


namespace BattleRoyale
{
	std::unique_ptr<StatesMachineFactory::GameModeFSMBattleRoyale> StatesMachineFactory::CreateModeFSMBattleRoyale(
		FSMType type, 
		std::shared_ptr<BRModeFSM::BattleRoyaleContext> context)
	{
		StatesMachineBuilder<BRModeFSM::BattleRoyaleState, BRModeFSM::BattleRoyaleContext> builder;

		switch(type)
		{
			case FSMType::BATTLEROYALE_GAMEMODE:
				{
					const auto init = std::make_shared<BRModeFSM::Init>();
					const auto countdown = std::make_shared<BRModeFSM::Countdown>();
					const auto synchronize = std::make_shared<BRModeFSM::Synchronize>();
					const auto gameLoop = std::make_shared<BRModeFSM::GameLoop>();
					const auto matchEnd = std::make_shared<BRModeFSM::MatchEnd>();
					const auto reset = std::make_shared<BRModeFSM::Reset>();
					
					return builder.WithState(init)
								  .WithState(countdown)
								  .WithState(synchronize)
								  .WithState(gameLoop)
								  .WithState(matchEnd)
								  .WithState(reset)					
	                              .WithTransition(std::make_unique<BRModeFSM::EnterCountdown>(init, countdown))
	                              .WithTransition(std::make_unique<BRModeFSM::EnterSynchronize>(countdown, synchronize))
	                              .WithTransition(std::make_unique<BRModeFSM::EnterGameLoop>(synchronize, gameLoop))
								  .WithTransition(std::make_unique<BRModeFSM::EnterMatchEnd>(gameLoop, matchEnd))
								  .WithTransition(std::make_unique<BRModeFSM::EnterReset>(matchEnd, reset))
	                              .WithInitialState(init->GetID())
	                              .Build(context);
				}
			
			default:
				checkf(false, TEXT("States Machine type %d not defined"), type);
				return {};
		}	
	}

	std::unique_ptr<StatesMachineFactory::GameModeFSMSinglePlayer> StatesMachineFactory::CreateModeFSMSinglePlayer(
		FSMType type, 
		std::shared_ptr<BRModeFSM::SinglePlayerContext> context)
	{
		StatesMachineBuilder<BRModeFSM::SinglePlayerState, BRModeFSM::SinglePlayerContext> builder;

		switch(type)
		{
		case FSMType::SINGLEPLAYER_GAMEMODE:
			{
				const auto startGame = std::make_shared<BRModeFSM::StartGame>();
				const auto gameLoop = std::make_shared<BRModeFSM::GameLoopSP>();
				const auto gameFinish = std::make_shared<BRModeFSM::GameFinish>();

				return builder.WithState(startGame)
							  .WithState(gameLoop)
							  .WithState(gameFinish)
							  .WithTransition(std::make_unique<BRModeFSM::EnterGameLoopSP>(startGame, gameLoop))
							  .WithTransition(std::make_unique<BRModeFSM::EnterGameFinish>(gameLoop, gameFinish))
							  .WithInitialState(startGame->GetID())
							  .Build(context);
			}
			
		default:
			checkf(false, TEXT("States Machine type %d not defined"), type);
			return {};
		}	
	}
	
	std::unique_ptr<StatesMachineFactory::PlayerStateFSM> StatesMachineFactory::CreatePlayerStateFSM(
			FSMType type, 
			std::shared_ptr<BRPlayerStateFSM::PlayerStateContext> context)
	{
		StatesMachineBuilder<BRPlayerStateFSM::PlayerStateState, BRPlayerStateFSM::PlayerStateContext> builder;

		switch(type)
		{
		case FSMType::PLAYER_STATE_SERVER:
			{
				const auto init = std::make_shared<BRPlayerStateFSM::Init>();
				const auto gameLoop = std::make_shared<BRPlayerStateFSM::ServerGameLoop>();
				const auto dead = std::make_shared<BRPlayerStateFSM::ServerDead>();
				const auto victory = std::make_shared<BRPlayerStateFSM::ServerVictory>();
				const auto gameOver = std::make_shared<BRPlayerStateFSM::ServerGameOver>();
				const auto spectate = std::make_shared<BRPlayerStateFSM::ServerSpectate>();
				// The host leaves like a client does: only its own player state gets the interaction.
				const auto restart = std::make_shared<BRPlayerStateFSM::ClientRestart>();
					
				// Dead: after the death screen time, spectate a living teammate, or the team is out (stats screen).
				// A dead player whose team wins still gets the victory.
				return builder.WithState(init)
							  .WithState(gameLoop)
							  .WithState(dead)
							  .WithState(victory)
							  .WithState(gameOver)
							  .WithState(spectate)
							  .WithState(restart)
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterGameLoop>(init, gameLoop))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterDead>(gameLoop, dead))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterVictory>(gameLoop, victory))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterVictory>(dead, victory))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterVictory>(spectate, victory))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::ServerEnterSpectate>(dead, spectate))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::ServerEnterTeamEliminated>(dead, gameOver))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::ServerEnterTeamEliminated>(spectate, gameOver))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::ServerEnterGameOver>(victory, gameOver))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterRestart>(gameOver, restart))
							  .WithInitialState(init->GetID())
							  .Build(context);
			}
		case FSMType::PLAYER_STATE_CLIENT:
			{
				const auto init = std::make_shared<BRPlayerStateFSM::Init>();
				const auto gameLoop = std::make_shared<BRPlayerStateFSM::ClientGameLoop>();
				const auto dead = std::make_shared<BRPlayerStateFSM::ClientDead>();
				const auto victory = std::make_shared<BRPlayerStateFSM::ClientVictory>();
				const auto gameOver = std::make_shared<BRPlayerStateFSM::ClientGameOver>();
				const auto restart = std::make_shared<BRPlayerStateFSM::ClientRestart>();
				
				return builder.WithState(init)
							  .WithState(gameLoop)
							  .WithState(dead)
							  .WithState(victory)
							  .WithState(gameOver)
							  .WithState(restart)
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterGameLoop>(init, gameLoop))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterDead>(gameLoop, dead))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterVictory>(gameLoop, victory))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterVictory>(dead, victory))
							  .WithTransition(std::make_unique<BRPlayerStateFSM::EnterRestart>(gameOver, restart))
							  .WithInitialState(init->GetID())
							  .Build(context);
			}
		default:
			checkf(false, TEXT("States Machine type %d not defined"), type);
			return {};
		}	
	}
}
