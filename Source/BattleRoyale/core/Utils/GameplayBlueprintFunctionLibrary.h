// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "BattleRoyale/core/HUD/InventoryView.h"
#include "BattleRoyale/core/HUD/PickupPromptData.h"
#include "BattleRoyale/core/HUD/Visor/VisorCombatVisibility.h"
#include "BattleRoyale/core/Team/SquadMemberData.h"
#include "BattleRoyale/core/Utils/Stats/MatchStatsData.h"
#include "GameplayBlueprintFunctionLibrary.generated.h"

struct FVisorProjection;
class APlayerState;
class IIInventoryBag;

class UInventoryItemStaticData;
class IICharacter;
class IPickupObject;
/**
 * 
 */
UCLASS()
class BATTLEROYALE_API UGameplayBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="GameplayBlueprintFunctionLibrary")
	static UMaterialInstanceDynamic* CreateAndAssignMaterialInstanceDynamicToMeshFromActor(AActor* actor);

	UFUNCTION(BlueprintCallable, Category="GameplayBlueprintFunctionLibrary")
	static UMaterialInstanceDynamic* CreateAndAssignMaterialInstanceDynamicToMesh(USkeletalMeshComponent* meshComponent);
	
	UFUNCTION(BlueprintCallable, Category="GameplayBlueprintFunctionLibrary")
	static void SetMaterialColor(UMaterialInstanceDynamic* dynamicMaterial, const FName& parameterName, const FColor& color);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	static const UInventoryItemStaticData* GetInventoryItemStaticData(TSubclassOf<UInventoryItemStaticData> inventoryItemStaticDataClass);

	UFUNCTION(BlueprintCallable, BlueprintPure)
	static FVector GenerateRandomPointAtDistanceOf(const FVector& origin, float distance, bool upSemiSector);
	
	UFUNCTION(BlueprintCallable, BlueprintPure)
	static bool CanCharacterHealWith(const TScriptInterface<IICharacter>& character, TSubclassOf<UInventoryItemStaticData> InventoryItemHealStaticData);

	// Suit mode given the suit tags of the character, by priority (combat wins).
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Suit")
	static ESuitMode ResolveSuitMode(const FGameplayTagContainer& tags);

	// A health change counts as damage when it comes from a gameplay effect and lowers the health.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Hurt")
	static bool IsHealthChangeDamage(float oldHealth, float newHealth, bool isFromGameplayEffect);

	// What the HUD shows about an object the local player can pick up.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Pickup")
	static FPickupPromptData MakePickupPromptData(const TScriptInterface<IPickupObject>& pickable);

	// Degrees between the view direction and the direction from the eyes to the target.
	static double GetViewAngle(const FVector& eyesLocation, const FVector& viewDirection, const FVector& target);

	// Nothing solid between the eyes of the viewer and the middle of the pickable.
	static bool IsPickableInSight(const AActor& viewer, const FVector& eyesLocation, const AActor& pickableActor, const FVector& pickableCenter);

	// The visor scans pickable objects only in normal mode: in combat it would get in the way.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Pickup")
	static bool ShouldShowPickupScan(ESuitMode suitMode, bool hasTarget);

	// The 8 world corners of the object's box. Corner i has +X when bit 0 is set, +Y bit 1, +Z bit 2,
	// so two corners share an edge when their indices differ in one bit.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Pickup")
	static TArray<FVector> GetPickupBoxCorners(const FPickupPromptData& data);

	// For each box corner (GetPickupBoxCorners order), which of its 3 edges the camera sees: bit b set
	// when the edge towards corner (index ^ (1 << b)) is visible. An edge is hidden when both box faces
	// around it face away from the camera, as in an opaque box.
	static TArray<uint8> GetPickupBoxVisibleEdges(const FPickupPromptData& data, const FVector& cameraLocation);

	// Name of the key the player presses for the input bound to that character function
	// (e.g. OnInputActionPickUp), read from the character's input mapping. The fallback when not found.
	static FText GetInputKeyLabel(const APawn* pawn, const FName& functionName, const FText& fallback);

	// Opacity of a visor module: full in normal mode; in combat it depends on how important the module is.
	// A flashing secondary module (it has news) is fully visible for a moment.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Visor")
	static float GetVisorModuleOpacity(ESuitMode suitMode, EVisorCombatVisibility combatVisibility, bool isFlashing);

	// Splits the stowed items into the visor inventory slots: weapons in the weapon slots, the rest in
	// the item slots, in order, empty slots at the end. The bag capacity is shared: there are capacity
	// item slots and the last ones, one per stowed weapon, are locked. Ammo is used on its own; items
	// that can be equipped (heal cells) are equippable from the inventory, weapons are not (mouse wheel).
	static FInventoryView MakeInventoryView(const TArray<FInventoryItemFacts>& items, int32 numWeaponSlots, int32 capacity);

	// What the HUD needs from every item in the bag (name, amount, weapon, ammo, equippable), in bag order.
	// Items not replicated yet are skipped.
	static TArray<FInventoryItemFacts> MakeInventoryItemFacts(const TScriptInterface<IIInventoryBag>& bag);

	// Inverse projection hit test: the slot whose visor rect (visor UV) is drawn under that screen
	// point once the visor is curved. INDEX_NONE when none.
	static int32 FindInventorySlotAtScreen(const FVisorProjection& projection, const TArray<FBox2D>& slotVisorRects, const FVector2D& screenUV);

	// The local player's teammates among the players of the match: same team, not the local player,
	// ordered by player id (then name) so the rows do not move. Dead when the health is 0.
	static TArray<FSquadMemberData> MakeSquadMembers(int32 localTeamId, const TArray<FSquadPlayerFacts>& players);

	// What the squad needs from a PlayerState (team, name, health of its ASC).
	static FSquadPlayerFacts MakeSquadPlayerFacts(const APlayerState* playerState, const APlayerState* localPlayerState);

	// The teammates of localPlayerState among the players of its match (MakeSquadMembers over the GameState
	// player array, skipping players being destroyed).
	static TArray<FSquadMemberData> GetSquadMembers(const APlayerState* localPlayerState);

	// Teammate a dead player spectates: keeps currentTargetId while that teammate is alive, otherwise the next
	// alive teammate after it in list order (wrapping), or the first alive one. INDEX_NONE when none is alive.
	static int32 PickSpectateTarget(const TArray<FSquadMemberData>& teammates, int32 currentTargetId);

	// Chase camera of the spectator: armLength behind pivot along aimRotation, lifted by height, looking along aimRotation.
	static void ComputeChaseView(const FVector& pivot, const FRotator& aimRotation, float armLength, float height, FVector& outLocation, FRotator& outRotation);

	// Final place of a team: first when it won, otherwise right behind the teams still alive when it fell.
	static int32 GetTeamPlacement(bool didWin, int32 numOtherTeamsAlive);

	// Teams with someone alive in the match of playerState, without its own.
	static int32 GetNumOtherTeamsAlive(const APlayerState* playerState);

	// Seconds a player has been alive in the match: until its death, or until now when it is still alive (no deathTime).
	static float GetTimeAlive(float matchStartTime, const TOptional<float>& deathTime, float now);

	// Stats of the local player's team: the local player first, then its teammates ordered by player id.
	static FMatchStatsData MakeMatchStats(int32 localPlayerId, const TArray<FMatchPlayerFacts>& players);
};
