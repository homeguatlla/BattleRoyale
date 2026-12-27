#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "BattleRoyale/core/Utils/Stats/MatchStatsData.h"
#include "BattleRoyale/core/Utils/Stats/PlayerStatsData.h"
#include "Inventory/InventoryBag.h"
#include "BattleRoyale/core/PickableObjects/IPickupObject.h"
#include "Delegates/DelegateCombinations.h"
#include "BattleRoyale/core/Character/Components/SuitMode.h"
#include "BattleRoyale/core/HUD/PickupMarkerData.h"
#include "BattleRoyale/core/HUD/PickupPromptData.h"
#include "BattleRoyale/core/Team/SquadMemberData.h"
#include "EventDispatcher.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEquippedWeapon, TScriptInterface<IWeapon>, weapon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnUnEquippedWeapon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnRefreshCrosshair, float, spread, AActor*, targetActor, bool, isAiming, bool, isMagazineAlmostEmpty);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRefreshHealth, float, health);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRefreshNumKills, int, numKills);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRefreshAmmo, int32, ammo, int32, magazineCapacity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRefreshTotalAmmo, int32, totalAmmo);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameOver);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDead);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpectatingChanged, const FString&, targetName);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAnnounceNewDeath, const FString&, killerName, const FString&, victimName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAnnouncePlayerWon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAnnounceTeamsAndPlayersAlive, uint8, numTeams, uint8, numPlayers);


DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFinishCountDown);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRefreshCountDown, float, time);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSetVisibilityCountDown, bool, visible);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShowStatsScreen, const FPlayerStatsData&, statsData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHideStatsScreen);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShowMatchStats, const FMatchStatsData&, matchStats);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMatchEnded);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnShowInventoryScreen, const TScriptInterface<IIInventoryBag>, inventoryBag, const TScriptInterface<IPickupObject>, equippedObject);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHideInventoryScreen);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRefreshInventory, const TScriptInterface<IIInventoryBag>, inventoryBag);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShowConnectivity, int, ping);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStartSkillCooldown, const FGameplayTag&, skillTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStopSkillCooldown, const FGameplayTag&, skillTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInitializeSkills, const TArray<FSkillData>&, skills);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnToggleSkillsPanel);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShowPickupPrompt, const FPickupPromptData&, data);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHidePickupPrompt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRefreshPickupMarkers, const TArray<FPickupMarkerData>&, markers);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSuitModeChanged, ESuitMode, suitMode);

// A player joined or left the match, or changed team (on every machine).
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayersChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRefreshSquad, const TArray<FSquadMemberData>&, members);

UCLASS(Blueprintable)
class BATTLEROYALE_API UEventDispatcher : public UObject
{
	GENERATED_BODY()

	
public:
	UEventDispatcher() = default;

	UPROPERTY(BlueprintAssignable, Category="Character")
	FRefreshHealth OnRefreshHealth;

	UPROPERTY(BlueprintAssignable, Category="Character")
	FRefreshTotalAmmo OnRefreshTotalAmmo;
	
	UPROPERTY(BlueprintAssignable, Category="Character Weapon")
	FOnEquippedWeapon OnEquippedWeapon;

	UPROPERTY(BlueprintAssignable, Category="Character Weapon")
	FOnUnEquippedWeapon OnUnEquippedWeapon;

	UPROPERTY(BlueprintAssignable, Category="Character Weapon")
	FOnRefreshCrosshair OnRefreshCrosshair;

	UPROPERTY(BlueprintAssignable, Category="Character Weapon")
	FRefreshAmmo OnRefreshAmmo;
	
	UPROPERTY(BlueprintAssignable, Category="Player")
	FOnPlayerDead OnPlayerDead;

	// The dead local player now spectates the teammate targetName.
	UPROPERTY(BlueprintAssignable, Category = "Squad")
	FOnSpectatingChanged OnSpectatingChanged;

	UPROPERTY(BlueprintAssignable, Category="Player")
	FRefreshNumKills OnRefreshNumKills;
	
	UPROPERTY(BlueprintAssignable, Category="Game")
	FOnGameStarted OnGameStarted;
	
	UPROPERTY(BlueprintAssignable, Category="Game")
	FOnGameOver OnGameOver;
	
	UPROPERTY(BlueprintAssignable, Category="Announcement")
	FOnAnnounceNewDeath OnAnnounceNewDeath;

	UPROPERTY(BlueprintAssignable, Category="Announcement")
	FOnAnnouncePlayerWon OnAnnouncePlayerWon;

	UPROPERTY(BlueprintAssignable, Category="Announcement")
	FOnAnnounceTeamsAndPlayersAlive OnAnnounceTeamsAndPlayersAlive;
	
	UPROPERTY(BlueprintAssignable, Category="Menu")
	FOnFinishCountDown OnFinishCountDown;

	UPROPERTY(BlueprintAssignable, Category="Menu")
	FOnRefreshCountDown OnRefreshCountDown;

	UPROPERTY(BlueprintAssignable, Category="Menu")
	FOnSetVisibilityCountDown OnSetVisibilityCountDown;
	
	UPROPERTY(BlueprintAssignable, Category="Menu")
	FOnShowStatsScreen OnShowStatsScreen;

	UPROPERTY(BlueprintAssignable, Category="Menu")
	FOnHideStatsScreen OnHideStatsScreen;

	// The match is over for the local player: result and stats of its team.
	UPROPERTY(BlueprintAssignable, Category="Menu")
	FOnShowMatchStats OnShowMatchStats;

	// The match is over for everyone (OnGameOver is also sent when only the local player dies).
	UPROPERTY(BlueprintAssignable, Category="Menu")
	FOnMatchEnded OnMatchEnded;

	UPROPERTY(BlueprintAssignable, Category="Inventory")
	FOnShowInventoryScreen OnShowInventoryScreen;
	
	UPROPERTY(BlueprintAssignable, Category="Inventory")
	FOnHideInventoryScreen OnHideInventoryScreen;

	UPROPERTY(BlueprintAssignable, Category="Inventory")
	FOnRefreshInventory OnRefreshInventory;

	UPROPERTY(BlueprintAssignable, Category="Network")
	FOnShowConnectivity OnShowConnectivity;

	UPROPERTY(BlueprintAssignable, Category="Skills")
	FOnStartSkillCooldown OnStartSkillCooldown;

	UPROPERTY(BlueprintAssignable, Category="Skills")
	FOnStopSkillCooldown OnStopSkillCooldown;

	UPROPERTY(BlueprintAssignable, Category="Skills")
	FOnInitializeSkills OnInitializeSkills;

	// The local player asked to show/hide the full skills panel (only skills on cooldown are shown otherwise).
	UPROPERTY(BlueprintAssignable, Category="Skills")
	FOnToggleSkillsPanel OnToggleSkillsPanel;

	// The local player can pick up an object (pickup indicator shown).
	UPROPERTY(BlueprintAssignable, Category="Pickup")
	FOnShowPickupPrompt OnShowPickupPrompt;

	UPROPERTY(BlueprintAssignable, Category="Pickup")
	FOnHidePickupPrompt OnHidePickupPrompt;

	// The objects the local player sees around (UPickupMarkersComponent).
	UPROPERTY(BlueprintAssignable, Category="Pickup")
	FOnRefreshPickupMarkers OnRefreshPickupMarkers;

	// The suit of the local player changed its mode (USuitComponent).
	UPROPERTY(BlueprintAssignable, Category="Suit")
	FOnSuitModeChanged OnSuitModeChanged;

	UPROPERTY(BlueprintAssignable, Category="Squad")
	FOnPlayersChanged OnPlayersChanged;

	// The local player's teammates (USquadComponent).
	UPROPERTY(BlueprintAssignable, Category="Squad")
	FOnRefreshSquad OnRefreshSquad;
};
