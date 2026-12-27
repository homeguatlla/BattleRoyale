#include "MenuWidgetBase.h"

#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"

TSharedRef<SWidget> UMenuWidgetBase::RebuildWidget()
{
	if (!WidgetTree)
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	if (!WidgetTree->RootWidget)
		BuildTree();
	return Super::RebuildWidget();
}

UTextBlock* UMenuWidgetBase::MakeText(const FString& text, const FSlateFontInfo& font, const FLinearColor& color)
{
	auto* textBlock = WidgetTree->ConstructWidget<UTextBlock>();
	textBlock->SetText(FText::FromString(text));
	textBlock->SetFont(font);
	textBlock->SetColorAndOpacity(FSlateColor(color));
	textBlock->SetShadowOffset(FVector2D(0.0, 1.0));
	return textBlock;
}
