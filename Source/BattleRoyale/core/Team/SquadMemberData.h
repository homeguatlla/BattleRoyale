#pragma once

#include "CoreMinimal.h"
#include "SquadMemberData.generated.h"

// What the squad needs to know about one player of the match (taken from its PlayerState).
USTRUCT(BlueprintType)
struct BATTLEROYALE_API FSquadPlayerFacts
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 PlayerId = -1;
	UPROPERTY(BlueprintReadWrite)
	int32 TeamId = -1;
	UPROPERTY(BlueprintReadWrite)
	FString Name;
	UPROPERTY(BlueprintReadWrite)
	float Health = 0.0f;
	UPROPERTY(BlueprintReadWrite)
	float MaxHealth = 0.0f;
	// The local player is never listed as a teammate.
	UPROPERTY(BlueprintReadWrite)
	bool IsLocalPlayer = false;
};

// One teammate of the local player, as the squad module shows it.
USTRUCT(BlueprintType)
struct BATTLEROYALE_API FSquadMemberData
{
	GENERATED_BODY()

	// Health over max health, within 0..1 (0 when the max is unknown).
	float GetHealthFraction() const;

	UPROPERTY(BlueprintReadWrite)
	int32 PlayerId = -1;
	UPROPERTY(BlueprintReadWrite)
	FString Name;
	UPROPERTY(BlueprintReadWrite)
	float Health = 0.0f;
	UPROPERTY(BlueprintReadWrite)
	float MaxHealth = 0.0f;
	UPROPERTY(BlueprintReadWrite)
	bool IsDead = false;
};
