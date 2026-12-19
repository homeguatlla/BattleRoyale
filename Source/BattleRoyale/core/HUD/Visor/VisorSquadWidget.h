#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/ISquadHUD.h"
#include "VisorSquadWidget.generated.h"

class UBorder;
class UProgressBar;
class UTextBlock;
class UVerticalBox;

/**
 * Squad module of the helmet visor, fed by ACharacterHUD through ISquadHUD: a narrow card docked above
 * the health module, one row per teammate with the teammate's health or MUERTO. Collapsed when there
 * are no teammates. Secondary in combat; flashes when a teammate is hurt or dies.
 */
UCLASS()
class BATTLEROYALE_API UVisorSquadWidget : public UVisorModuleWidget, public ISquadHUD
{
	GENERATED_BODY()

public:
	UVisorSquadWidget(const FObjectInitializer& objectInitializer);

	// Most teammates shown (squads of up to 4).
	static constexpr int32 NUM_ROWS = 3;

	virtual void OnRefreshSquad_Implementation(const TArray<FSquadMemberData>& members) override;

	int32 GetNumShownMembers() const;
	FText GetMemberNameText(int32 rowIndex) const;
	// The teammate's health as a whole number, or MUERTO.
	FText GetMemberValueText(int32 rowIndex) const;
	bool IsMemberDead(int32 rowIndex) const;

	// Seconds the lost health stays lit until it has drained to the new value.
	static constexpr float DAMAGE_TRAIL_DURATION = 0.6f;
	// Seconds the health number flashes after a hit.
	static constexpr float HIT_FLASH_DURATION = 0.35f;

	// Health of the row's teammate, 0..1 (the row's health bar).
	float GetMemberHealthFraction(int32 rowIndex) const;
	// Where the lit chunk of lost health ends, 0..1; equals the health fraction when there is no trail.
	float GetMemberTrailFraction(int32 rowIndex) const;
	// The row's health number is flashing after a hit.
	bool IsMemberHit(int32 rowIndex) const;
	// Alive and at or below the shared critical threshold: the row's box turns red.
	bool IsMemberCritical(int32 rowIndex) const;
	// Drains the damage trails and fades the hit flashes; a timer calls it while the module is on screen.
	void AdvanceVisuals(float deltaSeconds);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void ApplyModeColours() override;

private:
	// Per shown row, carried over by PlayerId when the squad is refreshed.
	struct FRowVisuals
	{
		float TrailFraction = 0.0f;
		// Trail drain speed (fraction per second), set on each hit so it always takes DAMAGE_TRAIL_DURATION.
		float TrailDrainRate = 0.0f;
		float HitTimeLeft = 0.0f;
	};

	void BuildTree();
	void Refresh();
	void RefreshRows();
	void TickVisuals();
	TArray<FRowVisuals> MakeRowVisuals(const TArray<FSquadMemberData>& newMembers) const;
	// A teammate already shown lost health or died.
	bool HasBadNews(const TArray<FSquadMemberData>& newMembers) const;

	// Shown members only (at most NUM_ROWS).
	TArray<FSquadMemberData> mMembers;
	// Parallel to mMembers.
	TArray<FRowVisuals> mRowVisuals;
	FTimerHandle mVisualsTimer;
	float mVisualsTime = 0.0f;

	UPROPERTY()
	UBorder* mPanel = nullptr;
	UPROPERTY()
	UBorder* mGlow = nullptr;
	UPROPERTY()
	UTextBlock* mTitle = nullptr;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mRows;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mRowNames;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> mRowValues;
	UPROPERTY()
	TArray<TObjectPtr<UWidget>> mRowBars;
	UPROPERTY()
	TArray<TObjectPtr<UProgressBar>> mRowHealthBars;
	UPROPERTY()
	TArray<TObjectPtr<UProgressBar>> mRowTrailBars;
};
