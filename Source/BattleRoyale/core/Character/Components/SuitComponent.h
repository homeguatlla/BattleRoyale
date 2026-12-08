#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SuitMode.h"
#include "Components/ActorComponent.h"
#include "SuitComponent.generated.h"

class UAbilitySystemComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSuitModeChangedNative, ESuitMode /*suitMode*/);

/**
 * The suit the character wears. It decides the suit mode: the server applies USuitCombatGameplayEffect
 * (State.Suit.Combat) when the character pulls the trigger, releases it or gets hurt; every machine
 * listens to the tag and raises OnSuitModeChanged. For the local player the change also goes to the
 * EventDispatcher (HUD).
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class BATTLEROYALE_API USuitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USuitComponent();

	// Seconds the suit stays in combat after the last trigger release or damage.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Suit", meta = (ClampMin = "0.01"))
	float CombatHoldTime = 6.0f;

	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;

	// Server and clients: listens to the suit tags; the server also listens to the combat and hurt
	// components. Called once the ability system actor info is set.
	void InitializeGAS();
	// Server: a dead character's suit goes back to normal (the ability system outlives the character).
	void OnDeadServer();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Suit")
	ESuitMode GetSuitMode() const { return mSuitMode; }

	FOnSuitModeChangedNative OnSuitModeChanged;

private:
	void ListenToCombatEventsServer();
	void EnterCombatServer() const;
	void RefreshSuitMode();

	ESuitMode mSuitMode = ESuitMode::Normal;
	// Cached in InitializeGAS. It lives in the player state, so it outlives this character.
	TWeakObjectPtr<UAbilitySystemComponent> mAbilitySystemComponent;
	FDelegateHandle mCombatTagHandle;
};
