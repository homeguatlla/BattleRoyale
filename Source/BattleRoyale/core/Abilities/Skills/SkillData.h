#pragma once
#include "CoreMinimal.h"
#include "BattleRoyale/core/HUD/Widgets/Skills/SkillWidget.h"
#include "GameplayTags/Classes/GameplayTagContainer.h"
#include "SkillData.generated.h"

class UTexture2D;

USTRUCT(BlueprintType)
struct BATTLEROYALE_API FSkillData
{
	GENERATED_USTRUCT_BODY()

	FSkillData() {}
	FSkillData(const TSubclassOf<USkillWidget>& userWidget, const FGameplayTag& tag, float cooldown, UTexture2D* icon, const FText& keyLabel)
		: WidgetHUD(userWidget), Tag(tag), Cooldown(cooldown), Icon(icon), KeyLabel(keyLabel) {}

	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	TSubclassOf<USkillWidget> WidgetHUD;
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	FGameplayTag Tag;
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	float Cooldown {0.0f};
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	TObjectPtr<UTexture2D> Icon = nullptr;
	// Key shown under the skill on the HUD, e.g. "Q".
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	FText KeyLabel;
};
