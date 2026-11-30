// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NetworkUtils.generated.h"

/**
 * 
 */
UCLASS()
class BATTLEROYALE_API UNetworkUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	
	UFUNCTION(BlueprintCallable, Category = "Network Utils")
	static void PrintActorNetworkInformation(const AActor* actor);
};
