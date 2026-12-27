#include "MainMenuWidget.h"

#include "ArrowButtonWidget.h"
#include "BattleRoyale/core/HUD/Visor/VisorStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateTypes.h"

namespace
{
	// The mockup is 1600x900 and the UI is laid out at 1920x1080.
	constexpr double MAIN_MENU_LEFT = 96.0;
	constexpr double MAIN_MENU_TITLE_TOP = 96.0;
	constexpr double MAIN_MENU_ENTRIES_TOP = 360.0;
	constexpr double MAIN_MENU_VERSION_BOTTOM = 44.0;
	const FVector2D MAIN_MENU_PLAYER_MARGIN(58.0, 48.0);
	constexpr float MAIN_MENU_COLUMN_WIDTH = 450.0f;
	constexpr float MAIN_MENU_ENTRY_HEIGHT = 60.0f;
	constexpr float MAIN_MENU_ENTRY_RADIUS = 14.0f;
	constexpr float MAIN_MENU_AVATAR_SIZE = 55.0f;
	// Slate already fades what is disabled.
	constexpr float MAIN_MENU_DISABLED_OPACITY = 0.8f;
	// Dark behind the entries, so they can be read over a bright scene.
	const FLinearColor MAIN_MENU_ENTRY_FILL = FLinearColor::FromSRGBColor(FColor(4, 20, 36, 150));
	constexpr int32 MAIN_MENU_SHADE_TEXELS = 128;
	constexpr float MAIN_MENU_SHADE_ALPHA = 0.85f;
	// Fraction of the screen width where the shade ends.
	constexpr float MAIN_MENU_SHADE_WIDTH = 0.5f;

	const TCHAR* MAIN_MENU_FONT_BOLD = TEXT("ChakraPetch-Bold");
	const TCHAR* MAIN_MENU_FONT_SEMIBOLD = TEXT("ChakraPetch-SemiBold");
	const TCHAR* MAIN_MENU_FONT_TEXT = TEXT("BarlowSemiCondensed-SemiBold");

	// Black that fades out from left to right.
	UTexture2D* MakeMainMenuShadeTexture()
	{
		auto* texture = UTexture2D::CreateTransient(MAIN_MENU_SHADE_TEXELS, 1, PF_B8G8R8A8);
		if (!texture)
			return nullptr;
		texture->AddressX = TA_Clamp;
		texture->AddressY = TA_Clamp;

		auto& bulkData = texture->GetPlatformData()->Mips[0].BulkData;
		auto* texels = static_cast<FColor*>(bulkData.Lock(LOCK_READ_WRITE));
		for (auto i = 0; i < MAIN_MENU_SHADE_TEXELS; ++i)
		{
			const auto fraction = static_cast<float>(i) / (MAIN_MENU_SHADE_TEXELS - 1);
			const auto alpha = MAIN_MENU_SHADE_ALPHA * (1.0f - FMath::SmoothStep(0.0f, 1.0f, fraction));
			texels[i] = FColor(3, 8, 15, static_cast<uint8>(FMath::RoundToInt32(alpha * 255.0f)));
		}
		bulkData.Unlock();
		texture->UpdateResource();
		return texture;
	}

	FString GetMainMenuInitials(const FString& playerName)
	{
		return playerName.Left(2).ToUpper();
	}
}

UMainMenuWidget::UMainMenuWidget(const FObjectInitializer& objectInitializer) : Super(objectInitializer)
{
	SetIsFocusable(true);
}

void UMainMenuWidget::BuildTree()
{
	auto* root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = root;
	BuildShade(root);

	auto* title = MakeText(TEXT("BATTLE\nROYALE"), visor::Font(MAIN_MENU_FONT_BOLD, 60.0f, 20), visor::TEXT_MAIN);
	title->SetLineHeightPercentage(0.8f);
	auto* titleSlot = root->AddChildToCanvas(title);
	titleSlot->SetPosition(FVector2D(MAIN_MENU_LEFT, MAIN_MENU_TITLE_TOP));
	titleSlot->SetAutoSize(true);

	BuildEntries(root);
	BuildPlayer(root);

	mVersionText = MakeText(FString(), visor::Font(MAIN_MENU_FONT_TEXT, 13.0f), visor::TEXT_SUB);
	auto* versionSlot = root->AddChildToCanvas(mVersionText);
	versionSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	versionSlot->SetAlignment(FVector2D(0.0, 1.0));
	versionSlot->SetPosition(FVector2D(MAIN_MENU_LEFT, -MAIN_MENU_VERSION_BOTTOM));
	versionSlot->SetAutoSize(true);

	RefreshStatus();
}

void UMainMenuWidget::BuildShade(UCanvasPanel* root)
{
	mShadeTexture = MakeMainMenuShadeTexture();
	auto* shade = WidgetTree->ConstructWidget<UImage>();
	shade->SetBrushFromTexture(mShadeTexture);
	shade->SetVisibility(ESlateVisibility::HitTestInvisible);
	auto* shadeSlot = root->AddChildToCanvas(shade);
	shadeSlot->SetAnchors(FAnchors(0.0f, 0.0f, MAIN_MENU_SHADE_WIDTH, 1.0f));
	shadeSlot->SetOffsets(FMargin(0.0f));
}

void UMainMenuWidget::BuildEntries(UCanvasPanel* root)
{
	auto* column = WidgetTree->ConstructWidget<UVerticalBox>();
	auto* columnSlot = root->AddChildToCanvas(column);
	columnSlot->SetPosition(FVector2D(MAIN_MENU_LEFT, MAIN_MENU_ENTRIES_TOP));
	columnSlot->SetAutoSize(true);

	mPlayButton = WidgetTree->ConstructWidget<UArrowButtonWidget>();
	mPlayButton->Setup(TEXT("JUGAR"), 29.0f, 100);
	mPlayButton->OnPressed.AddWeakLambda(this, [this]() { PressEntry(EMainMenuEntry::Play); });
	column->AddChildToVerticalBox(mPlayButton)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 26.0f));

	AddEntry(column, EMainMenuEntry::CreateMatch, TEXT("CREAR PARTIDA"))->OnClicked.AddUniqueDynamic(this, &ThisClass::OnCreateMatchClicked);
	// Nothing behind these ones yet.
	AddEntry(column, EMainMenuEntry::FindMatches, TEXT("BUSCAR PARTIDAS"));
	AddEntry(column, EMainMenuEntry::Character, TEXT("PERSONAJE"));
	AddEntry(column, EMainMenuEntry::Statistics, TEXT("ESTADÍSTICAS"));
	AddEntry(column, EMainMenuEntry::Options, TEXT("OPCIONES"));
	AddEntry(column, EMainMenuEntry::Quit, TEXT("SALIR"))->OnClicked.AddUniqueDynamic(this, &ThisClass::OnQuitClicked);

	mStatusText = MakeText(FString(), visor::Font(MAIN_MENU_FONT_TEXT, 18.0f), visor::TEXT_MAIN);
	column->AddChildToVerticalBox(mStatusText)->SetPadding(FMargin(24.0f, 8.0f, 0.0f, 0.0f));
}

UButton* UMainMenuWidget::AddEntry(UVerticalBox* column, EMainMenuEntry entry, const FString& label)
{
	auto* size = WidgetTree->ConstructWidget<USizeBox>();
	size->SetWidthOverride(MAIN_MENU_COLUMN_WIDTH);
	size->SetHeightOverride(MAIN_MENU_ENTRY_HEIGHT);
	column->AddChildToVerticalBox(size)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));

	// Quit has no frame.
	const auto isFramed = entry != EMainMenuEntry::Quit;
	const auto fill = isFramed ? MAIN_MENU_ENTRY_FILL : FLinearColor::Transparent;
	const auto outline = isFramed ? visor::WithAlpha(visor::ACCENT, 0.6f) : FLinearColor::Transparent;
	const auto normal = visor::MakeRoundedBrush(fill, outline, 1.5f, MAIN_MENU_ENTRY_RADIUS);
	const auto hovered = visor::MakeRoundedBrush(visor::WithAlpha(visor::ACCENT, 0.25f), visor::ACCENT, 1.5f, MAIN_MENU_ENTRY_RADIUS);
	FButtonStyle style;
	style.SetNormal(normal).SetHovered(hovered).SetPressed(hovered).SetDisabled(normal);
	style.SetNormalPadding(FMargin(0.0f)).SetPressedPadding(FMargin(0.0f));

	auto* button = WidgetTree->ConstructWidget<UButton>();
	button->SetStyle(style);
	size->AddChild(button);
	mEntryButtons.Add(entry, button);

	auto* text = MakeText(label, visor::Font(MAIN_MENU_FONT_SEMIBOLD, 16.0f, 60), visor::TEXT_MAIN);
	auto* textSlot = CastChecked<UButtonSlot>(button->AddChild(text));
	textSlot->SetHorizontalAlignment(HAlign_Left);
	textSlot->SetVerticalAlignment(VAlign_Center);
	textSlot->SetPadding(FMargin(24.0f, 0.0f));
	return button;
}

void UMainMenuWidget::BuildPlayer(UCanvasPanel* root)
{
	auto* chip = WidgetTree->ConstructWidget<UBorder>();
	chip->SetBrush(visor::MakeRoundedBrush(MAIN_MENU_ENTRY_FILL, visor::WithAlpha(visor::ACCENT, 0.6f), 1.5f, 37.0f));
	chip->SetPadding(FMargin(10.0f, 10.0f, 24.0f, 10.0f));
	auto* chipSlot = root->AddChildToCanvas(chip);
	chipSlot->SetAnchors(FAnchors(1.0f, 0.0f));
	chipSlot->SetAlignment(FVector2D(1.0, 0.0));
	chipSlot->SetPosition(FVector2D(-MAIN_MENU_PLAYER_MARGIN.X, MAIN_MENU_PLAYER_MARGIN.Y));
	chipSlot->SetAutoSize(true);

	auto* content = WidgetTree->ConstructWidget<UHorizontalBox>();
	chip->SetContent(content);

	auto* avatarSize = WidgetTree->ConstructWidget<USizeBox>();
	avatarSize->SetWidthOverride(MAIN_MENU_AVATAR_SIZE);
	avatarSize->SetHeightOverride(MAIN_MENU_AVATAR_SIZE);
	content->AddChildToHorizontalBox(avatarSize);
	auto* avatar = WidgetTree->ConstructWidget<UBorder>();
	avatar->SetBrush(visor::MakeRoundedBrush(visor::INK, visor::ACCENT, 2.0f, MAIN_MENU_AVATAR_SIZE * 0.5f));
	avatar->SetPadding(FMargin(0.0f));
	avatar->SetHorizontalAlignment(HAlign_Center);
	avatar->SetVerticalAlignment(VAlign_Center);
	avatarSize->AddChild(avatar);
	mPlayerInitialsText = MakeText(FString(), visor::Font(MAIN_MENU_FONT_BOLD, 15.0f), visor::TEXT_MAIN);
	avatar->SetContent(mPlayerInitialsText);

	mPlayerNameText = MakeText(FString(), visor::Font(MAIN_MENU_FONT_BOLD, 16.0f), visor::TEXT_MAIN);
	auto* nameSlot = content->AddChildToHorizontalBox(mPlayerNameText);
	nameSlot->SetVerticalAlignment(VAlign_Center);
	nameSlot->SetPadding(FMargin(16.0f, 0.0f, 0.0f, 0.0f));
}

void UMainMenuWidget::SetPlayer(const FString& playerName, const FString& version)
{
	// The texts must exist.
	TakeWidget();
	mPlayerNameText->SetText(FText::FromString(playerName));
	mPlayerInitialsText->SetText(FText::FromString(GetMainMenuInitials(playerName)));
	mVersionText->SetText(FText::FromString(TEXT("v") + version));
}

void UMainMenuWidget::SetStatus(EMainMenuStatus status)
{
	mStatus = status;
	RefreshStatus();
}

void UMainMenuWidget::RefreshStatus()
{
	if (!mStatusText)
		return;

	FString text;
	switch (mStatus)
	{
	case EMainMenuStatus::Idle: break;
	case EMainMenuStatus::Searching: text = TEXT("Buscando partida…"); break;
	case EMainMenuStatus::Creating: text = TEXT("Creando partida…"); break;
	case EMainMenuStatus::NoMatchFound: text = TEXT("No hay partidas abiertas"); break;
	case EMainMenuStatus::SearchFailed: text = TEXT("No se ha podido buscar partida"); break;
	case EMainMenuStatus::JoinFailed: text = TEXT("No se ha podido entrar en la partida"); break;
	case EMainMenuStatus::CreationFailed: text = TEXT("No se ha podido crear la partida"); break;
	}
	mStatusText->SetText(FText::FromString(text));
	mStatusText->SetColorAndOpacity(FSlateColor(IsBusy() ? visor::TEXT_MAIN : visor::HEALTH_CRITICAL_TEXT));

	mPlayButton->SetLocked(!IsEntryEnabled(EMainMenuEntry::Play));
	for (const auto& [entry, button] : mEntryButtons)
	{
		const auto isEnabled = IsEntryEnabled(entry);
		button->SetIsEnabled(isEnabled);
		button->SetRenderOpacity(isEnabled ? 1.0f : MAIN_MENU_DISABLED_OPACITY);
	}
}

void UMainMenuWidget::PressEntry(EMainMenuEntry entry)
{
	if (!IsEntryEnabled(entry))
		return;

	// Before asking: the answer can come at once.
	if (entry == EMainMenuEntry::Play)
		SetStatus(EMainMenuStatus::Searching);
	else if (entry == EMainMenuEntry::CreateMatch)
		SetStatus(EMainMenuStatus::Creating);
	OnEntryRequested.Broadcast(entry);
}

bool UMainMenuWidget::IsBusy() const
{
	return mStatus == EMainMenuStatus::Searching || mStatus == EMainMenuStatus::Creating;
}

FString UMainMenuWidget::GetPlayerName() const
{
	return mPlayerNameText ? mPlayerNameText->GetText().ToString() : FString();
}

FString UMainMenuWidget::GetVersion() const
{
	return mVersionText ? mVersionText->GetText().ToString() : FString();
}

FString UMainMenuWidget::GetStatusText() const
{
	return mStatusText ? mStatusText->GetText().ToString() : FString();
}

bool UMainMenuWidget::IsEntryShown(EMainMenuEntry entry) const
{
	if (entry == EMainMenuEntry::Play)
		return mPlayButton && mPlayButton->GetVisibility() != ESlateVisibility::Collapsed;

	const auto* button = mEntryButtons.Find(entry);
	return button && (*button)->GetVisibility() == ESlateVisibility::Visible;
}

bool UMainMenuWidget::IsEntryEnabled(EMainMenuEntry entry) const
{
	switch (entry)
	{
	case EMainMenuEntry::Play:
	case EMainMenuEntry::CreateMatch:
		return !IsBusy();
	case EMainMenuEntry::Quit:
		return true;
	default:
		return false;
	}
}

void UMainMenuWidget::OnCreateMatchClicked()
{
	PressEntry(EMainMenuEntry::CreateMatch);
}

void UMainMenuWidget::OnQuitClicked()
{
	PressEntry(EMainMenuEntry::Quit);
}
