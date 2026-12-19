#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayEffectTypes.h"
#include "SquadMemberData.h"
#include "SquadComponent.generated.h"

class APlayerController;
class UAbilitySystemComponent;
class UEventDispatcher;

/**
 * Lives on the player controller and, for the local player only, follows its teammates: the players
 * with its team id, their health and whether they are dead. It reads replicated data only (team id and
 * the health attributes of each PlayerState's ASC), so it runs on the owning client. It survives the
 * local player's death, so the squad stays known while spectating.
 * Every change is broadcast as EventDispatcher OnRefreshSquad; the HUD only listens.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BATTLEROYALE_API USquadComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USquadComponent();

	// The local player's teammates, in a stable order.
	const TArray<FSquadMemberData>& GetSquadMembers() const { return mMembers; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;

private:
	// A player joined, left or changed team: find the teammates again.
	UFUNCTION()
	void OnPlayersChanged();

	// Rebuilds the teammates from the players of the match, follows the health of the new ones and
	// broadcasts the squad.
	void RefreshSquad();
	void ListenToTeammatesHealth(const TArray<UAbilitySystemComponent*>& teammateAbilitySystems);
	void StopListeningToHealth();

	APlayerController* GetPlayerController() const;
	UEventDispatcher* GetEventDispatcher() const;

	TArray<FSquadMemberData> mMembers;
	// Health subscriptions of the current teammates.
	TMap<TWeakObjectPtr<UAbilitySystemComponent>, FDelegateHandle> mHealthHandles;
};
