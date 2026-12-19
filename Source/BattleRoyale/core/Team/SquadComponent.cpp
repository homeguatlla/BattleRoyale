#include "SquadComponent.h"

#include "AbilitySystemComponent.h"
#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/Attributes/AttributeSetHealth.h"
#include "BattleRoyale/core/GameMode/IPlayerState.h"
#include "BattleRoyale/core/Utils/EventDispatcher.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

USquadComponent::USquadComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USquadComponent::BeginPlay()
{
	Super::BeginPlay();

	// Only the local player has a squad HUD; the server's copies of remote controllers do nothing.
	const auto* playerController = GetPlayerController();
	if (!playerController || !playerController->IsLocalController())
		return;

	if (auto* eventDispatcher = GetEventDispatcher())
		eventDispatcher->OnPlayersChanged.AddUniqueDynamic(this, &ThisClass::OnPlayersChanged);
	RefreshSquad();
}

void USquadComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	if (auto* eventDispatcher = GetEventDispatcher())
		eventDispatcher->OnPlayersChanged.RemoveAll(this);
	StopListeningToHealth();
	Super::EndPlay(endPlayReason);
}

void USquadComponent::OnPlayersChanged()
{
	RefreshSquad();
}

void USquadComponent::RefreshSquad()
{
	const auto* playerController = GetPlayerController();
	const auto* world = GetWorld();
	const auto* gameState = world ? world->GetGameState() : nullptr;
	if (!playerController || !gameState)
		return;

	const auto* localPlayerState = playerController->PlayerState.Get();
	const auto* localGamePlayerState = Cast<IIPlayerState>(localPlayerState);
	// The local PlayerState arrives later on clients: its own BeginPlay refreshes again.
	const auto localTeamId = localGamePlayerState ? localGamePlayerState->GetTeamId() : INDEX_NONE;

	TArray<FSquadPlayerFacts> players;
	TArray<UAbilitySystemComponent*> teammateAbilitySystems;
	for (const auto& playerStatePtr : gameState->PlayerArray)
	{
		const auto* playerState = playerStatePtr.Get();
		// A player leaving is still listed while it is being destroyed.
		if (!IsValid(playerState) || playerState->IsActorBeingDestroyed())
			continue;
		const auto facts = UGameplayBlueprintFunctionLibrary::MakeSquadPlayerFacts(playerState, localPlayerState);
		players.Add(facts);

		const auto* gamePlayerState = Cast<IIPlayerState>(playerState);
		if (!facts.IsLocalPlayer && facts.TeamId == localTeamId && gamePlayerState)
		{
			if (auto* abilitySystem = gamePlayerState->GetAbilitySystemComponent())
				teammateAbilitySystems.Add(abilitySystem);
		}
	}

	mMembers = localGamePlayerState ? UGameplayBlueprintFunctionLibrary::MakeSquadMembers(localTeamId, players) : TArray<FSquadMemberData>();
	ListenToTeammatesHealth(teammateAbilitySystems);

	if (auto* eventDispatcher = GetEventDispatcher())
		eventDispatcher->OnRefreshSquad.Broadcast(mMembers);
}

void USquadComponent::ListenToTeammatesHealth(const TArray<UAbilitySystemComponent*>& teammateAbilitySystems)
{
	// Stop following players who are no longer teammates (left or changed team).
	for (auto it = mHealthHandles.CreateIterator(); it; ++it)
	{
		auto* abilitySystem = it.Key().Get();
		if (!abilitySystem || !teammateAbilitySystems.Contains(abilitySystem))
		{
			if (abilitySystem)
				abilitySystem->GetGameplayAttributeValueChangeDelegate(UAttributeSetHealth::GetHealthAttribute()).Remove(it.Value());
			it.RemoveCurrent();
		}
	}

	for (auto* abilitySystem : teammateAbilitySystems)
	{
		if (mHealthHandles.Contains(abilitySystem))
			continue;
		const auto handle = abilitySystem->GetGameplayAttributeValueChangeDelegate(UAttributeSetHealth::GetHealthAttribute())
			.AddWeakLambda(this, [this](const FOnAttributeChangeData&) { RefreshSquad(); });
		mHealthHandles.Add(abilitySystem, handle);
	}
}

void USquadComponent::StopListeningToHealth()
{
	for (const auto& [weakAbilitySystem, handle] : mHealthHandles)
	{
		if (auto* abilitySystem = weakAbilitySystem.Get())
			abilitySystem->GetGameplayAttributeValueChangeDelegate(UAttributeSetHealth::GetHealthAttribute()).Remove(handle);
	}
	mHealthHandles.Reset();
}

APlayerController* USquadComponent::GetPlayerController() const
{
	return Cast<APlayerController>(GetOwner());
}

UEventDispatcher* USquadComponent::GetEventDispatcher() const
{
	auto* gameInstance = GetWorld() ? Cast<UBattleRoyaleGameInstance>(GetWorld()->GetGameInstance()) : nullptr;
	return gameInstance ? gameInstance->GetEventDispatcher() : nullptr;
}
