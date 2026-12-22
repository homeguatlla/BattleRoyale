// Fill out your copyright notice in the Description page of Project Settings.


#include "PickupSelectorComponent.h"

#include "BlueprintGameplayTagLibrary.h"
#include "BattleRoyale/BattleRoyale.h"
#include "BattleRoyale/core/Abilities/GameplayTagsList.h"
#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/GameplayAbilitySystem/IAbilitySystemInterfaceBase.h"
#include "BattleRoyale/core/PickableObjects/IPickupObject.h"
#include "BattleRoyale/core/Utils/TargetDatas/TargetDataPickupObject.h"
#include "BattleRoyale/core/Utils/UtilsLibrary.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

// Sets default values for this component's properties
UPickupSelectorComponent::UPickupSelectorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UPickupSelectorComponent::BeginPlay()
{
	Super::BeginPlay();

	SetComponentTickEnabled(false);
}

void UPickupSelectorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	SelectPickupObject();
}

void UPickupSelectorComponent::InitializeServer()
{
	if(!GetOwner()->HasAuthority())
	{
		return;
	}

	RegisterOverlapEvents();
	
	const auto character = Cast<IICharacter>(GetOwner());
	if(!character)
	{
		return;
	}
	
	const auto abilitySystemComponentInterface = character->GetAbilitySystemComponentBase();
	if(!abilitySystemComponentInterface)
	{
		return;
	}
	
	if(InitializePickupIndicatorEffect)
	{
		if(!abilitySystemComponentInterface->ApplyGameplayEffectToSelf(InitializePickupIndicatorEffect).WasSuccessfullyApplied())
		{
			UE_LOG(LogCharacter, Warning, TEXT("[%s][UPickupSelectorComponent::InitializeComponent] pickup indicator initializing effect was not successfully applied"), *GetName());
		}
	}
}

void UPickupSelectorComponent::RegisterOverlapEvents()
{
	const auto character = Cast<ACharacterBase>(GetOwner());
	check(character);

	character->GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnCapsuleBeginOverlapServer);
	character->GetCapsuleComponent()->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnCapsuleEndOverlapServer);
}

void UPickupSelectorComponent::SelectPickupObject()
{
	SetSelectedPickupObject(FindLookedAtPickupObject());
}

void UPickupSelectorComponent::SetSelectedPickupObject(const TScriptInterface<IPickupObject>& pickableObject)
{
	if (mSelectedPickableObject == pickableObject)
		return;

	mSelectedPickableObject = pickableObject;
	NotifyOrCancelSelectedPickupObject();
}

TScriptInterface<IPickupObject> UPickupSelectorComponent::FindLookedAtPickupObject() const
{
	const auto* pawn = Cast<APawn>(GetOwner());
	if (!pawn)
		return nullptr;

	const auto pawnLocation = pawn->GetActorLocation();
	const auto eyesLocation = pawn->GetPawnViewLocation();
	// The control rotation has the camera pitch, also on the server for remote players.
	const auto viewDirection = pawn->GetViewRotation().Vector();

	TScriptInterface<IPickupObject> bestObject;
	auto bestScore = TNumericLimits<double>::Max();
	for (const auto& pickableObject : mPickableObjectsCollisionList)
	{
		const auto* objectActor = Cast<AActor>(pickableObject.GetObject());
		if (!IsValid(objectActor))
			continue;

		const auto objectCenter = pickableObject->GetCenter();
		if (FVector::Distance(pawnLocation, objectCenter) > PickupReach)
			continue;

		const auto objectDirection = (objectCenter - eyesLocation).GetSafeNormal();
		const auto angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(viewDirection.Dot(objectDirection), -1.0, 1.0)));
		if (angle > MaxLookAngle)
			continue;

		// The selected object has an advantage, so the selection doesn't flicker between two close ones.
		const auto score = pickableObject == mSelectedPickableObject ? angle - SelectionMarginAngle : angle;
		if (score < bestScore && IsInSight(eyesLocation, objectCenter, objectActor))
		{
			bestScore = score;
			bestObject = pickableObject;
		}
	}
	return bestObject;
}

bool UPickupSelectorComponent::IsInSight(const FVector& eyesLocation, const FVector& objectCenter, const AActor* objectActor) const
{
	FCollisionQueryParams params(SCENE_QUERY_STAT(PickupInSight), false, GetOwner());
	params.AddIgnoredActor(objectActor);
	return !GetWorld()->LineTraceTestByChannel(eyesLocation, objectCenter, ECC_Visibility, params);
}

void UPickupSelectorComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ThisClass, mSelectedPickableObject, COND_OwnerOnly);
}

void UPickupSelectorComponent::OnCapsuleBeginOverlapServer(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                           UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if(OtherActor->Implements<UPickupObject>())
	{
		mPickableObjectsCollisionList.Add(OtherActor);
		SetComponentTickEnabled(true);
	}
}

void UPickupSelectorComponent::OnCapsuleEndOverlapServer(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
												 UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if(OtherActor->Implements<UPickupObject>())
	{
		mPickableObjectsCollisionList.Remove(OtherActor);
		//The next object, if any, is selected on the next tick: the pickup ability hides the prompt right after this
		if(mSelectedPickableObject.GetObject() == OtherActor)
		{
			SetSelectedPickupObject(nullptr);
		}
		if(mPickableObjectsCollisionList.IsEmpty())
		{
			SetComponentTickEnabled(false);
		}
	}
}

void UPickupSelectorComponent::OnRep_SelectedPickableObject()
{
	NotifyOrCancelSelectedPickupObject();
}

void UPickupSelectorComponent::NotifyOrCancelSelectedPickupObject() const
{
	CancelPickupIndicator(GetOwner());
	
	if(const auto character = Cast<IICharacter>(GetOwner()))
	{
		const auto abilitySystemComponent = character->GetAbilitySystemComponentBase();
		if(!abilitySystemComponent)
		{
			return;
		}
		if(mSelectedPickableObject)
		{
			utils::UtilsLibrary::SendGameplayEventWithTargetData<FTargetDataPickupObject>(
				character,
				FGameplayTag::RequestGameplayTag(TAG_EVENT_SET_OBJECT_TO_PICKUP_INDICATOR),
				GetOwner(),
				new FTargetDataPickupObject(mSelectedPickableObject->GetLocation(), Cast<APickableObjectBase>(mSelectedPickableObject.GetObject())));
		}
	}
}

void UPickupSelectorComponent::CancelPickupIndicator(const TScriptInterface<IICharacter> character) const
{
	check(character);
	
	const auto abilitySystemComponent = character->GetAbilitySystemComponentBase();
	if (!abilitySystemComponent)
		return;
	
	//Remove the ability with tag pickup indicator
	FGameplayTagContainer cancelTags;
	UBlueprintGameplayTagLibrary::AddGameplayTag(cancelTags, FGameplayTag::RequestGameplayTag(TAG_ABILITY_PICKUP_INDICATOR));
	abilitySystemComponent->CancelAbilitiesWithTags(cancelTags);

	//En caso que enviemos effecto hay que quitarlo
	//playerState->GetAbilitySystemComponentInterface()->RemoveGameplayEffect(mPickupIndicatorEffectHandle);
}
