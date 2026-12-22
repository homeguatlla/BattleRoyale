// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "BattleRoyale/core/Character/ICharacter.h"
#include "Components/ActorComponent.h"
#include "PickupSelectorComponent.generated.h"

class IPickupObject;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BATTLEROYALE_API UPickupSelectorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "PickupIndicator")
	TSubclassOf<UGameplayEffect> InitializePickupIndicatorEffect;

	// Furthest distance (cm) from the character to an object that can be picked up.
	UPROPERTY(EditAnywhere, Category = "PickupSelection", meta = (ClampMin = "0", ClampMax = "500"))
	float PickupReach = 300.0f;

	// Furthest angle (degrees) from the center of the view to an object that counts as looked at.
	UPROPERTY(EditAnywhere, Category = "PickupSelection", meta = (ClampMin = "0", ClampMax = "180"))
	float MaxLookAngle = 30.0f;

	// Another object must be this much closer (degrees) to the center of the view to replace the selected one.
	UPROPERTY(EditAnywhere, Category = "PickupSelection", meta = (ClampMin = "0"))
	float SelectionMarginAngle = 4.0f;

	// Sets default values for this component's properties
	UPickupSelectorComponent();

	virtual void BeginPlay() override;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void InitializeServer();
	
	TScriptInterface<IPickupObject> GetSelectedPickableObject() const { return mSelectedPickableObject; }
	
private:
	void RegisterOverlapEvents();
	void SelectPickupObject();
	void SetSelectedPickupObject(const TScriptInterface<IPickupObject>& pickableObject);
	TScriptInterface<IPickupObject> FindLookedAtPickupObject() const;
	bool IsInSight(const FVector& eyesLocation, const FVector& objectCenter, const AActor* objectActor) const;
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UFUNCTION()
	void OnCapsuleBeginOverlapServer(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                           UPrimitiveComponent* OtherComp,
	                           int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	UFUNCTION()
	void OnCapsuleEndOverlapServer(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                               UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
	void NotifyOrCancelSelectedPickupObject() const;

	UFUNCTION()
	void OnRep_SelectedPickableObject();
	void CancelPickupIndicator(TScriptInterface<IICharacter> character) const;

	TArray<TScriptInterface<IPickupObject>> mPickableObjectsCollisionList;

	UPROPERTY(ReplicatedUsing=OnRep_SelectedPickableObject)
	TScriptInterface<IPickupObject> mSelectedPickableObject { nullptr };
};
