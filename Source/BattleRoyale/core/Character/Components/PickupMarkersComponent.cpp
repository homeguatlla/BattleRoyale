#include "PickupMarkersComponent.h"

#include "BattleRoyale/BattleRoyaleGameInstance.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/PickableObjects/PickableObjectBase.h"
#include "BattleRoyale/core/Utils/EventDispatcher.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "BattleRoyale/core/Utils/Inventory/InventoryItemStaticData.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace
{
	// Degrees from the centre of the view: what is further is surely off screen.
	constexpr double PICKUP_MARKERS_VIEW_ANGLE = 60.0;

	struct FPickupMarkerCandidate
	{
		APickableObjectBase* Pickable = nullptr;
		FVector Center = FVector::ZeroVector;
		double Distance = 0.0;
		double ViewAngle = 0.0;
	};
}

UPickupMarkersComponent::UPickupMarkersComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPickupMarkersComponent::BeginPlay()
{
	Super::BeginPlay();

	// A client can receive its character before its controller, so who is local is checked on every refresh.
	if (GetNetMode() != NM_DedicatedServer)
		GetWorld()->GetTimerManager().SetTimer(mRefreshTimer, this, &ThisClass::RefreshMarkers, RefreshInterval, true);
}

void UPickupMarkersComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(mRefreshTimer);
	SetMarkers({});
	Super::EndPlay(endPlayReason);
}

void UPickupMarkersComponent::RefreshMarkers()
{
	const auto* character = Cast<ACharacterBase>(GetOwner());
	// On a client the health attributes arrive after the character: it isn't known yet if it is alive.
	const auto isPlaying = character && character->IsLocallyControlled() && character->IsCharacterValid() && character->IsAlive();
	SetMarkers(isPlaying ? FindMarkers(*character) : TArray<FPickupMarkerData>());
}

void UPickupMarkersComponent::SetMarkers(const TArray<FPickupMarkerData>& markers)
{
	if (mMarkers.IsEmpty() && markers.IsEmpty())
		return;

	mMarkers = markers;
	if (auto* gameInstance = Cast<UBattleRoyaleGameInstance>(GetWorld()->GetGameInstance()))
		gameInstance->GetEventDispatcher()->OnRefreshPickupMarkers.Broadcast(mMarkers);
}

TArray<FPickupMarkerData> UPickupMarkersComponent::FindMarkers(const ACharacterBase& character) const
{
	TArray<FPickupMarkerData> markers;
	const auto* playerController = Cast<APlayerController>(character.GetController());
	if (!playerController)
		return markers;

	FVector eyesLocation;
	FRotator viewRotation;
	playerController->GetPlayerViewPoint(eyesLocation, viewRotation);
	const auto viewDirection = viewRotation.Vector();

	TArray<FPickupMarkerCandidate> candidates;
	for (TActorIterator<APickableObjectBase> it(GetWorld()); it; ++it)
	{
		// Attached: someone carries it.
		if (it->GetAttachParentActor() || it->IsHidden())
			continue;

		FPickupMarkerCandidate candidate;
		candidate.Pickable = *it;
		candidate.Center = it->GetCenter();
		candidate.Distance = FVector::Distance(character.GetActorLocation(), candidate.Center);
		candidate.ViewAngle = UGameplayBlueprintFunctionLibrary::GetViewAngle(eyesLocation, viewDirection, candidate.Center);
		if (candidate.Distance <= MarkerRange && candidate.ViewAngle <= PICKUP_MARKERS_VIEW_ANGLE)
			candidates.Add(candidate);
	}
	candidates.Sort([](const FPickupMarkerCandidate& candidate1, const FPickupMarkerCandidate& candidate2)
	{
		return candidate1.ViewAngle < candidate2.ViewAngle;
	});

	for (const auto& candidate : candidates)
	{
		if (markers.Num() >= MaxMarkers)
			break;
		if (!UGameplayBlueprintFunctionLibrary::IsPickableInSight(character, eyesLocation, *candidate.Pickable, candidate.Center))
			continue;

		const auto* staticData = UGameplayBlueprintFunctionLibrary::GetInventoryItemStaticData(candidate.Pickable->GetInventoryItemStaticData());
		FPickupMarkerData marker;
		marker.Name = staticData ? staticData->GetItemName() : NAME_None;
		marker.Icon = staticData ? staticData->GetIcon() : nullptr;
		marker.Pickable = candidate.Pickable;
		marker.Proximity = static_cast<float>(1.0 - candidate.Distance / MarkerRange);
		marker.IsLookedAt = markers.IsEmpty() && candidate.ViewAngle <= MaxLookedAtAngle;
		markers.Add(marker);
	}
	return markers;
}
