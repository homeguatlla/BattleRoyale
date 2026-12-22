// Fill out your copyright notice in the Description page of Project Settings.


#include "PickableObjectBase.h"

#include "BattleRoyale/core/Character/CharacterBase.h"
#include "BattleRoyale/core/GameMode/PlayerState/PlayerStateBase.h"
#include "BattleRoyale/BattleRoyale.h"
#include "BattleRoyale/core/Utils/GameplayBlueprintFunctionLibrary.h"
#include "Components/SphereComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
	// "Projectile" object channel (DefaultEngine.ini).
	constexpr auto PICKABLE_PROJECTILE_CHANNEL = ECollisionChannel::ECC_GameTraceChannel1;
	// World radius, the same for every pickable. It only finds candidates, so it must be larger than UPickupSelectorComponent::PickupReach.
	constexpr float PICKABLE_DETECTION_RADIUS = 500.0f;
}

// Sets default values
APickableObjectBase::APickableObjectBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	//The server simulates the fall of a dropped object, so all the clients see it land in the same place
	SetReplicatingMovement(true);
	
	// Create a gun mesh component
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("PickableObject"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetOnlyOwnerSee(false);			// otherwise won't be visible in the multiplayer
	Mesh->bCastDynamicShadow = false;
	Mesh->CastShadow = false;

	SetRootComponent(Mesh);
	
	Mesh->SetCollisionResponseToChannels(ECollisionResponse::ECR_Block);
	//Ignoring the collision with pawn, so characters can walk over.
	Mesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	//Not collision from construction
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	//Area sphere is used to detect overlaps with characters to show something and be able to pick up
	//Disabled for now. We only want to be enabled on server
	AreaSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AreaSphere"));
	AreaSphere->SetupAttachment(RootComponent);

	DisableDetectionArea();

	//The pickupable object starts with the Value of its StaticData
	if(InventoryItemStaticData)
	{
		const auto inventoryItemStaticData = Cast<UInventoryItemStaticData>(InventoryItemStaticData->GetDefaultObject());
		Value = inventoryItemStaticData->GetValue();
	}
}

void APickableObjectBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, State);
	DOREPLIFETIME(ThisClass, Value);
}

// Called when the game starts or when spawned
void APickableObjectBase::BeginPlay()
{
	Super::BeginPlay();
	
	if(HasAuthority())
	{
		EnableDetectionArea();
	}
}


void APickableObjectBase::ChangeState(EPickupObjectState state)
{
	switch (state)
	{
	case EPickupObjectState::Equipped:
		if(HasAuthority())
		{
			DisableDetectionArea();
		}
		SetEnableMeshPhysicsAndCollision(false);
		break;
	case EPickupObjectState::Dropped:
		if(HasAuthority())
		{
			EnableDetectionArea();
		}
		SetEnableMeshPhysicsAndCollision(true);
		break;
	case EPickupObjectState::Initial:
		break;
	default:
		break;
	}
	State = state;
}

bool APickableObjectBase::CanBeEquipped() const
{
	const auto inventoryItemStaticData = UGameplayBlueprintFunctionLibrary::GetInventoryItemStaticData(GetInventoryItemStaticData());
	check(inventoryItemStaticData);
	
	return inventoryItemStaticData->CanBeEquipped();
}

bool APickableObjectBase::CanBeConsumed() const
{
	const auto inventoryItemStaticData = UGameplayBlueprintFunctionLibrary::GetInventoryItemStaticData(GetInventoryItemStaticData());
	check(inventoryItemStaticData);
	
	return inventoryItemStaticData->CanBeConsumed();
}

bool APickableObjectBase::AttachToComponent(USkeletalMeshComponent* meshComponent,
                                            const FAttachmentTransformRules& attachmentRules, const FName& socketName)
{
	if(GetMesh() == nullptr)
	{
		UE_LOG(LogCharacter, Error, TEXT("[%s][APickupObjectBase::AttachToComponent] pickup object has no mesh"), *GetName());
		return false;
	}
	
	return GetMesh()->AttachToComponent(meshComponent, attachmentRules, socketName);
}

void APickableObjectBase::DetachFromComponent(const FDetachmentTransformRules& rules)
{
	if(GetMesh() == nullptr)
	{
		UE_LOG(LogCharacter, Error, TEXT("[%s][APickupObjectBase::DeattachToComponent] pickup object has no mesh"), *GetName());
		return;
	}
	
	GetMesh()->DetachFromComponent(rules);
}

void APickableObjectBase::SetValue(int value)
{
	if(HasAuthority())
	{
		Value = value;
	}
}

void APickableObjectBase::SetCharacterOwner(ACharacterBase* character)
{
	SetOwner(character);
}

FName APickableObjectBase::GetPickableName() const
{
	return InventoryItemStaticData->GetDefaultObject<UInventoryItemStaticData>()->GetItemName();
}

void APickableObjectBase::OnEquipped()
{
	ChangeState(EPickupObjectState::Equipped);
	DoEquipped();
	BP_OnEquipped();
}

void APickableObjectBase::OnUnEquipped()
{
	ChangeState(EPickupObjectState::InInventory);
}

void APickableObjectBase::OnDropped()
{
	ChangeState(EPickupObjectState::Dropped);
}

void APickableObjectBase::EnableDetectionArea() const
{
	AreaSphere->SetSphereRadius(PICKABLE_DETECTION_RADIUS / AreaSphere->GetShapeScale());
	// Query only: with physics, such a large sphere would count for the mass of the dropped object.
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	AreaSphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
}

void APickableObjectBase::DisableDetectionArea() const
{
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AreaSphere->SetCollisionResponseToChannels(ECollisionResponse::ECR_Ignore);
}

void APickableObjectBase::SetEnableMeshPhysicsAndCollision(bool enable) const
{
	GetMesh()->SetSimulatePhysics(enable);
	GetMesh()->SetEnableGravity(enable);
	// A dropped object is loot, not an obstacle: shots don't push it and it doesn't cover from explosions.
	GetMesh()->SetCollisionResponseToChannel(PICKABLE_PROJECTILE_CHANNEL, ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionEnabled(enable ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void APickableObjectBase::OnRep_State()
{
	ChangeState(State);

	//This code is because we can not attach the pickup object if it has physics enabled.
	//So, in client side once the state has been changed we can do the attach.
	//I don't know a better way to do it.
	if(State == EPickupObjectState::Equipped)
	{
		const auto character = Cast<ACharacterBase>(GetOwner());
		const auto isAttached = AttachToComponent(
					character->GetMesh(),
					FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true),
					character->GetRightHandSocketName());

		if(!HasAuthority())
		{
			BP_OnEquipped();
		}
		
		if(!isAttached)
		{
			UE_LOG(LogCharacter, Error, TEXT("[%s][ACharacterBase::Equip] pickup object not attached to the character"), *GetName());
		}	
	}
}