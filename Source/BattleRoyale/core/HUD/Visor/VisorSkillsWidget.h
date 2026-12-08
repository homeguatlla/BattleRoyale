#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "VisorModuleWidget.h"
#include "BattleRoyale/core/HUD/ISkillsHUD.h"
#include "VisorSkillsWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UImage;
class UTextBlock;
class UVisorRing;

/**
 * Skills module of the helmet visor, at the bottom centre, fed by ACharacterHUD through ISkillsHUD.
 * Collapsed (default) it only shows the skills on cooldown, clock-like: a dark sweep over the icon retreats
 * clockwise, the ring lights up as time passes and the seconds left show in the middle; a skill flashes when
 * ready again and then hides. Expanded (OnToggleSkillsPanel) it shows every skill. The toggle hint shows
 * for a moment after each change.
 */
UCLASS()
class BATTLEROYALE_API UVisorSkillsWidget : public UVisorModuleWidget, public ISkillsHUD
{
	GENERATED_BODY()

public:
	UVisorSkillsWidget(const FObjectInitializer& objectInitializer);

	virtual void OnInitializeSkills_Implementation(const TArray<FSkillData>& skills) override;
	virtual void OnStartSkillCooldown_Implementation(const FGameplayTag& skillTag) override;
	virtual void OnStopSkillCooldown_Implementation(const FGameplayTag& skillTag) override {}
	virtual void OnToggleSkillsPanel_Implementation() override;

	// The "[TAB] ..." hint under the skills is drawn right now. Never in combat.
	bool IsToggleHintVisible() const;

	// Key shown in the hint when the toggle key can't be read from the character's input mapping.
	UPROPERTY(EditDefaultsOnly, Category = "Visor|Skills")
	FText ToggleKeyLabel = FText::FromString(TEXT("TAB"));

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;
	virtual void ApplyModeColours() override;

private:
	struct FSkillSlot
	{
		FGameplayTag tag;
		float cooldown = 0.0f;
		float remaining = 0.0f;
		// 1 when the skill gets ready, fades to 0.
		float readyFlash = 0.0f;

		TWeakObjectPtr<UWidget> root;
		TWeakObjectPtr<UBorder> disc;
		TWeakObjectPtr<UVisorRing> ring;
		TWeakObjectPtr<UWidget> icon;
		TWeakObjectPtr<UTextBlock> countdown;
		// Only when the skill has a key label.
		TWeakObjectPtr<UBorder> keyBadge;
	};

	void BuildTree();
	void AddSlot(const FSkillData& skill);
	void RefreshSlot(const FSkillSlot& skillSlot) const;
	// Shows the toggle hint for a moment; it fades out on its own.
	void ShowHint();
	void RefreshHint() const;
	void TickCooldowns();
	void StartTicking();
	void StopTicking();

	UPROPERTY()
	UHorizontalBox* mSlotsRow = nullptr;
	UPROPERTY()
	UWidget* mHint = nullptr;
	UPROPERTY()
	UTextBlock* mHintText = nullptr;

	TArray<FSkillSlot> mSlots;
	bool mIsExpanded = false;
	// Seconds left showing the hint, fade-out included.
	float mHintTime = 0.0f;
	FTimerHandle mTickTimer;
};
