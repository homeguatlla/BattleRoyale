#pragma once

#include "CoreMinimal.h"
#include "MatchStatsData.generated.h"

// What the stats need to know about one player of the match (taken from its PlayerState on the server).
USTRUCT(BlueprintType)
struct BATTLEROYALE_API FMatchPlayerFacts
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	int32 PlayerId = -1;
	UPROPERTY(BlueprintReadWrite)
	int32 TeamId = -1;
	UPROPERTY(BlueprintReadWrite)
	FString Name;
	UPROPERTY(BlueprintReadWrite)
	int32 NumKills = 0;
	UPROPERTY(BlueprintReadWrite)
	float DamageDealt = 0.0f;
	// Seconds.
	UPROPERTY(BlueprintReadWrite)
	float TimeAlive = 0.0f;
};

// One row of the stats screen.
USTRUCT(BlueprintType)
struct BATTLEROYALE_API FPlayerMatchStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	FString Name;
	UPROPERTY(BlueprintReadWrite)
	int32 NumKills = 0;
	UPROPERTY(BlueprintReadWrite)
	float DamageDealt = 0.0f;
	// Seconds.
	UPROPERTY(BlueprintReadWrite)
	float TimeAlive = 0.0f;
	UPROPERTY(BlueprintReadWrite)
	bool IsLocalPlayer = false;
};

// Result of the match for the local player's team, sent by the server once when the stats screen opens.
USTRUCT(BlueprintType)
struct BATTLEROYALE_API FMatchStatsData
{
	GENERATED_BODY()

	int32 GetTotalKills() const;
	float GetTotalDamage() const;

	// The local player first.
	UPROPERTY(BlueprintReadWrite)
	TArray<FPlayerMatchStats> Players;
	// 1 is the winner.
	UPROPERTY(BlueprintReadWrite)
	int32 Placement = 0;
	UPROPERTY(BlueprintReadWrite)
	int32 NumTeams = 0;
	UPROPERTY(BlueprintReadWrite)
	bool DidWin = false;
	// Who killed the local player, empty when unknown or still alive.
	UPROPERTY(BlueprintReadWrite)
	FString KillerName;
	// False for the host while others are still playing: leaving would end the match for everyone.
	UPROPERTY(BlueprintReadWrite)
	bool CanLeave = true;
	// False when the team is out while others are still playing.
	UPROPERTY(BlueprintReadWrite)
	bool HasMatchEnded = false;
};
