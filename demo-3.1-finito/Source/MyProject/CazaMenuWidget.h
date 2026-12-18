// ============================================================================
// CazaMenuWidget.h — Native Slate Start Menu, Pause Menu & 5-Tier Graphics UI
// Project: Caza el Cielo — Demo 2.7 Finito | Unreal Engine 5.8
//
// Features:
//   - Dark frosted-glass tactical overlay over the live 3D game viewport
//   - Start Menu: Continue Saved Game (showing saved Difficulty & kills),
//     New Game, Graphics & Settings, Quit to Desktop
//   - Pause Menu (P / Esc): Resume, Save Progress, Load Saved State,
//     Graphics & Settings, Return to Start Menu, Quit
//   - Settings Menu: 5-Tier Graphics Quality (Very Low, Low, Medium, High,
//     Ultra) with Nanite status, live texture/shadow/Lumen/render-scale
//     specs, real-time FPS counter, V-Sync & HUD FPS toggles (SFX only)
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "CazaSaveGame.h"

class AMercenaryCharacter;

enum class ECazaMenuPage : uint8
{
	StartMenu = 0,
	PauseMenu = 1,
	SettingsMenu = 2
};

class SCazaMenuOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCazaMenuOverlay) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AMercenaryCharacter>, OwnerCharacter)
		SLATE_ARGUMENT(ECazaMenuPage, InitialPage)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetActivePage(ECazaMenuPage NewPage);
	void RefreshUI();

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	TSharedRef<SWidget> BuildStartPage();
	TSharedRef<SWidget> BuildPausePage();
	TSharedRef<SWidget> BuildSettingsPage();

	TSharedRef<SWidget> MakeActionButton(
		const FString& Label,
		const FString& SubLabel,
		const FLinearColor& AccentColor,
		FOnClicked OnClickHandler,
		bool bEnabled = true);

	TSharedRef<SWidget> MakeQualityTierButton(ECazaGraphicsQuality Tier, const FString& Label);
	TSharedRef<SWidget> MakeSpecRow(const FString& Key, const FString& Value, const FLinearColor& ValColor);

	FText GetLivePerformanceText() const;
	FText GetStatusBannerText() const;
	EVisibility GetStatusBannerVisibility() const;

	void PlayMenuSFX(bool bConfirm = false);

	TWeakObjectPtr<AMercenaryCharacter> OwnerCharacter;
	ECazaMenuPage CurrentPage = ECazaMenuPage::StartMenu;
	ECazaMenuPage ReturnPageFromSettings = ECazaMenuPage::StartMenu;

	TSharedPtr<SBox> PageHostBox;

	FString StatusBannerMsg;
	float StatusBannerTimer = 0.0f;
	float SmoothedFPS = 60.0f;
	float SmoothedMs = 16.6f;
};
