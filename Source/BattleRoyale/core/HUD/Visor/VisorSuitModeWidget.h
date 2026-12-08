#pragma once

#include "CoreMinimal.h"
#include "VisorModuleWidget.h"
#include "VisorSuitModeWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UTextBlock;
class UWidget;

/**
 * Suit mode marks of the helmet visor: a small "COMBATE" tag in the top-left corner and four brackets
 * in the visor corners. Only in combat mode; in normal mode it draws nothing.
 */
UCLASS()
class BATTLEROYALE_API UVisorSuitModeWidget : public UVisorModuleWidget
{
	GENERATED_BODY()

public:
	UVisorSuitModeWidget(const FObjectInitializer& objectInitializer);

	bool IsModeTagVisible() const;
	FText GetModeTagText() const;
	int32 GetNumVisibleCorners() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ApplyModeColours() override;

private:
	void BuildTree();
	void AddCorner(UCanvasPanel* canvas, const FVector2D& corner);
	UBorder* AddLine(UCanvasPanel* canvas, const FVector2D& position, const FVector2D& size);
	void RefreshMarks();

	UPROPERTY()
	UBorder* mTag = nullptr;
	UPROPERTY()
	UTextBlock* mTagText = nullptr;
	UPROPERTY()
	TArray<TObjectPtr<UWidget>> mCorners;
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> mCornerLines;
};
