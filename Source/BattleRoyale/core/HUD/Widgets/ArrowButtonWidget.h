#pragma once

#include "CoreMinimal.h"
#include "MenuWidgetBase.h"
#include "ArrowButtonWidget.generated.h"

class UBorder;
class UButton;

/**
 * Main button of the menus: a solid bar that ends in an arrow tip.
 */
UCLASS()
class BATTLEROYALE_API UArrowButtonWidget : public UMenuWidgetBase
{
	GENERATED_BODY()

public:
	// Before the button is drawn.
	void Setup(const FString& label, float fontSize, int32 letterSpacing);
	void SetLocked(bool isLocked);

	FSimpleMulticastDelegate OnPressed;

protected:
	virtual void BuildTree() override;

private:
	void SetColour(const FLinearColor& color);
	void RefreshLocked();

	UFUNCTION()
	void OnButtonClicked();
	UFUNCTION()
	void OnButtonHovered();
	UFUNCTION()
	void OnButtonUnhovered();

	UPROPERTY()
	TObjectPtr<UBorder> mBody;
	UPROPERTY()
	TObjectPtr<UBorder> mTip;
	UPROPERTY()
	TObjectPtr<UButton> mButton;

	FString mLabel;
	float mFontSize = 24.0f;
	int32 mLetterSpacing = 0;
	bool mIsLocked = false;
};
