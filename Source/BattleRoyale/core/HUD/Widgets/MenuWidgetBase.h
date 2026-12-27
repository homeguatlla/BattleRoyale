#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MenuWidgetBase.generated.h"

class UTextBlock;

/**
 * Base of the menus drawn in C++, outside the helmet visor.
 */
UCLASS(Abstract)
class BATTLEROYALE_API UMenuWidgetBase : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	// Fills WidgetTree. Called once.
	virtual void BuildTree() {}

	UTextBlock* MakeText(const FString& text, const FSlateFontInfo& font, const FLinearColor& color);
};
