// Fill out your copyright notice in the Description page of Project Settings.


#include "NetworkUtils.h"

void UNetworkUtils::PrintActorNetworkInformation(const AActor* actor)
{
	if (actor == nullptr)
		return;
	
	UE_LOG(LogTemp, Warning, TEXT("Actor [%s] %s Authority"), 
		*actor->GetName(), 
		actor->HasAuthority() ? TEXT("Has") : TEXT("Does Not Have"));
	
	UE_LOG(LogTemp, Warning, TEXT("Actor [%s] Local Role: %s, Remote Role: %s"),
		*actor->GetName(),
		*UEnum::GetValueAsString(actor->GetLocalRole()),
		*UEnum::GetValueAsString(actor->GetRemoteRole()));
	
	//TODO add screen messages too based on a parameter value.
}