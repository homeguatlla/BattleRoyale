#include "ISuitModeHUD.h"

#include "Blueprint/UserWidget.h"

void ISuitModeHUD::NotifySuitModeChanged(const TArray<UUserWidget*>& widgets, ESuitMode suitMode)
{
	for (auto* widget : widgets)
	{
		if (widget && widget->GetClass()->ImplementsInterface(USuitModeHUD::StaticClass()))
			Execute_OnSuitModeChanged(widget, suitMode);
	}
}
