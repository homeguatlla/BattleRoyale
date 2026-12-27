// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once 

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MenuHUD.h"
#include "CharacterHUD.h"
#include "AnnouncementsHUD.h"
#include "InventoryHUD.h"
#include "NetworkHUD.h"
#include "MatchStateHUD.h"
#include "BattleRoyaleHUD.generated.h"

class UVisorLayer;


UCLASS()
class BATTLEROYALE_API ABattleRoyaleHUD : public AHUD
{
	GENERATED_BODY()

public:
	
	/** Blueprint class which displays the ability */
	UPROPERTY(EditAnywhere, Category = "Character HUDs")
	TArray<TSubclassOf<UUserWidget>> CharacterHUDWidgetClasses;

	UPROPERTY(EditAnywhere, Category = "Announcements HUDs")
	TArray<TSubclassOf<UUserWidget>> AnnouncementsHUDWidgetClasses;

	UPROPERTY(EditAnywhere, Category = "Menu HUDs")
	TArray<TSubclassOf<UUserWidget>> MenuHUDWidgetClasses;

	UPROPERTY(EditAnywhere, Category = "Inventory HUDs")
	TArray<TSubclassOf<UUserWidget>> InventoryHUDWidgetClasses;

	UPROPERTY(EditAnywhere, Category = "Skills HUDs")
	TArray<TSubclassOf<UUserWidget>> SkillsHUDWidgetClasses;
	
	UPROPERTY(EditAnywhere, Category = "Network HUDs")
	TArray<TSubclassOf<UUserWidget>> NetworkHUDWidgetClasses;

	UPROPERTY(EditAnywhere, Category = "Match State HUDs")
	TArray<TSubclassOf<UUserWidget>> MatchStateHUDWidgetClasses;

	UPROPERTY(EditAnywhere, Category= "Inventory HUD")
	int MaxInventoryItems = 7;
	
	UPROPERTY()
	UUserWidget* mCharacterHUDWidget;
	
	UPROPERTY()
	UUserWidget* mAnnouncementsHUDWidget;
	
	UPROPERTY()
	UUserWidget* mMenuHUDWidget;

	UPROPERTY()
	UUserWidget* mNetworkWidget;

	// Helmet visor every visor module (UVisorModuleWidget) of the HUD widget lists is drawn on.
	UPROPERTY(EditAnywhere, Category = "Visor HUD")
	TSubclassOf<UVisorLayer> VisorLayerClass;

	// Widgets inside the legacy character HUD already replaced by a visor module (e.g. its health panel);
	// they are collapsed while the visor is shown.
	UPROPERTY(EditAnywhere, Category = "Visor HUD")
	TArray<FName> LegacyWidgetsReplacedByVisor;

	ABattleRoyaleHUD();

	// Null when the HUD doesn't use the visor.
	UVisorLayer* GetVisorLayer() const { return mVisorLayer; }

	// Visor HUD console commands
	// Shows/hides the visor, restoring the legacy widgets it replaces, to compare both HUDs.
	UFUNCTION(Exec)
	void ToggleVisorHUD();
	UFUNCTION(Exec)
	void VisorArc(float arcAngle);
	UFUNCTION(Exec)
	void VisorCurve(float verticalCurve);
	UFUNCTION(Exec)
	void VisorGlow(float strength, float radius);
	UFUNCTION(Exec)
	void VisorHealth(float health);
	// 0 normal, 1 combat. UI only: repaints the HUD, the suit keeps its real mode.
	UFUNCTION(Exec)
	void VisorMode(int32 mode);

protected:
	virtual void BeginPlay() override;

private:
	// The visor boots when the match starts: before that (lobby, countdown) there is no HUD on it.
	UFUNCTION()
	void OnGameStarted();
	// The stats screen is a menu, outside the helmet: the visor (and its death or victory band) goes away.
	UFUNCTION()
	void OnShowMatchStats(const FMatchStatsData& matchStats);

	template<class THUDClass, typename... TArgs>
	THUDClass* CreateHUD(TArray<TSubclassOf<UUserWidget>> widgetClasses, TArgs&&... extraArgs);
	template<class THUDClass>
	THUDClass* CreateHUD(int param, TArray<TSubclassOf<UUserWidget>> widgetClasses, UVisorLayer* visorLayer = nullptr);
	
	UPROPERTY()
	ACharacterHUD* mCharacterHUD = nullptr;
	UPROPERTY()
	AAnnouncementsHUD* mAnnouncementsHUD = nullptr;
	UPROPERTY()
	AMenuHUD* mMenuHUD = nullptr;

	UPROPERTY()
	AInventoryHUD* mInventoryHUD = nullptr;

	UPROPERTY()
	ANetworkHUD* mNetworkHUD = nullptr;

	UPROPERTY()
	AMatchStateHUD* mMatchStateHUD = nullptr;

	UPROPERTY()
	UVisorLayer* mVisorLayer = nullptr;
};

template<class THUDClass, typename... TArgs>
THUDClass* ABattleRoyaleHUD::CreateHUD(TArray<TSubclassOf<UUserWidget>> widgetClasses, TArgs&&... extraArgs)
{
	FActorSpawnParameters spawnInfo;
	spawnInfo.Owner = this;
	//spawnInfo.Instigator = this;
	spawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const auto instance = GetWorld()->SpawnActor<THUDClass>(
		THUDClass::StaticClass(),
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		spawnInfo);
	instance->Initialize(0, GetOwningPlayerController(), widgetClasses, Forward<TArgs>(extraArgs)...);
	return instance;
}

template<class THUDClass>
THUDClass* ABattleRoyaleHUD::CreateHUD(int param, TArray<TSubclassOf<UUserWidget>> widgetClasses, UVisorLayer* visorLayer)
{
	FActorSpawnParameters spawnInfo;
	spawnInfo.Owner = this;
	//spawnInfo.Instigator = this;
	spawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const auto instance = GetWorld()->SpawnActor<THUDClass>(
		THUDClass::StaticClass(),
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		spawnInfo);
	instance->Initialize(param, 0, GetOwningPlayerController(), widgetClasses, visorLayer);
	return instance;
}
