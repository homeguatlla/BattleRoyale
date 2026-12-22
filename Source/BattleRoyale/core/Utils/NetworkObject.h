// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NetworkObject.generated.h"

/**
 * 
 */
UCLASS()
class BATTLEROYALE_API UNetworkObject : public UObject
{
	GENERATED_BODY()

public:
	virtual bool IsSupportedForNetworking() const override;
	virtual bool ReplicateSubobjects(UActorChannel* Channel, FOutBunch* Bunch, FReplicationFlags* RepFlags);

	// Client only: this object, or one it holds, has received new data from the server.
	FSimpleMulticastDelegate OnReplicatedDelegate;

protected:
	void NotifyReplicated() const { OnReplicatedDelegate.Broadcast(); }
	// Notifies also when the held object receives data. It can be called again with the same object, or with null.
	void ForwardReplicated(UNetworkObject* heldObject);
};
