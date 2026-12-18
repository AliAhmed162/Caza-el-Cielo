// ============================================================================
// CazaMenuWidget.cpp — Slate Start, Pause & 5-Tier Graphics Quality Settings UI
// ============================================================================
#include "CazaMenuWidget.h"
#include "MercenaryCharacter.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace CazaMenuTheme
{
	static const FLinearColor ScrimBg(0.025f, 0.035f, 0.060f, 0.78f);
	static const FLinearColor PanelBg(0.055f, 0.072f, 0.115f, 0.96f);
	static const FLinearColor CardBg(0.095f, 0.120f, 0.180f, 0.94f);
	static const FLinearColor BtnIdle(0.110f, 0.140f, 0.210f, 0.95f);
	static const FLinearColor BtnDisabled(0.070f, 0.082f, 0.115f, 0.65f);
	static const FLinearColor BorderDim(0.24f, 0.31f, 0.44f, 0.72f);
	static const FLinearColor TextPrimary(0.97f, 0.98f, 1.00f, 1.0f);
	static const FLinearColor TextMuted(0.62f, 0.69f, 0.80f, 1.0f);
	static const FLinearColor Amber(0.96f, 0.65f, 0.14f, 1.0f);
	static const FLinearColor Cyan(0.22f, 0.75f, 0.97f, 1.0f);
	static const FLinearColor Emerald(0.14f, 0.80f, 0.42f, 1.0f);
	static const FLinearColor Crimson(0.92f, 0.26f, 0.26f, 1.0f);
}

void SCazaMenuOverlay::Construct(const FArguments& InArgs)
{
	OwnerCharacter = InArgs._OwnerCharacter;
	CurrentPage = InArgs._InitialPage;
	ReturnPageFromSettings = (CurrentPage == ECazaMenuPage::PauseMenu) ? ECazaMenuPage::PauseMenu : ECazaMenuPage::StartMenu;

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(WhiteBrush)
		.BorderBackgroundColor(CazaMenuTheme::ScrimBg)
		.Padding(FMargin(48.0f, 36.0f))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SAssignNew(PageHostBox, SBox)
			]
		]
	];

	RefreshUI();
}

void SCazaMenuOverlay::SetActivePage(ECazaMenuPage NewPage)
{
	if (NewPage == ECazaMenuPage::SettingsMenu && CurrentPage != ECazaMenuPage::SettingsMenu)
	{
		ReturnPageFromSettings = CurrentPage;
	}
	CurrentPage = NewPage;
	RefreshUI();
}

void SCazaMenuOverlay::RefreshUI()
{
	if (!PageHostBox.IsValid()) return;

	switch (CurrentPage)
	{
	case ECazaMenuPage::StartMenu:
		PageHostBox->SetContent(BuildStartPage());
		break;
	case ECazaMenuPage::PauseMenu:
		PageHostBox->SetContent(BuildPausePage());
		break;
	case ECazaMenuPage::SettingsMenu:
		PageHostBox->SetContent(BuildSettingsPage());
		break;
	}
}

void SCazaMenuOverlay::PlayMenuSFX(bool bConfirm)
{
	AMercenaryCharacter* Merc = OwnerCharacter.Get();
	if (!Merc) return;

	const TCHAR* SoundPath = bConfirm
		? TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_CooldownEnd.SC_CooldownEnd")
		: TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_Beep.SC_Beep");

	if (USoundBase* Sfx = LoadObject<USoundBase>(nullptr, SoundPath))
	{
		UGameplayStatics::PlaySound2D(Merc, Sfx, 0.70f, bConfirm ? 1.05f : 1.30f);
	}
}

FReply SCazaMenuOverlay::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::Escape || Key == EKeys::P)
	{
		if (CurrentPage == ECazaMenuPage::SettingsMenu)
		{
			PlayMenuSFX(false);
			SetActivePage(ReturnPageFromSettings);
			return FReply::Handled();
		}
		else if (CurrentPage == ECazaMenuPage::PauseMenu)
		{
			if (AMercenaryCharacter* Merc = OwnerCharacter.Get())
			{
				PlayMenuSFX(false);
				Merc->CloseMenuAndResume();
				return FReply::Handled();
			}
		}
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

void SCazaMenuOverlay::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	if (InDeltaTime > 0.0001f)
	{
		const float InstFPS = FMath::Clamp(1.0f / InDeltaTime, 1.0f, 999.0f);
		SmoothedFPS = FMath::Lerp(SmoothedFPS, InstFPS, 0.12f);
		SmoothedMs = FMath::Lerp(SmoothedMs, InDeltaTime * 1000.0f, 0.12f);
	}

	if (StatusBannerTimer > 0.0f)
	{
		StatusBannerTimer = FMath::Max(0.0f, StatusBannerTimer - InDeltaTime);
	}
}

FText SCazaMenuOverlay::GetLivePerformanceText() const
{
	return FText::FromString(FString::Printf(TEXT("LIVE:  %.0f FPS  (%.1f ms)"), SmoothedFPS, SmoothedMs));
}

FText SCazaMenuOverlay::GetStatusBannerText() const
{
	return FText::FromString(StatusBannerMsg);
}

EVisibility SCazaMenuOverlay::GetStatusBannerVisibility() const
{
	return (StatusBannerTimer > 0.0f && !StatusBannerMsg.IsEmpty()) ? EVisibility::Visible : EVisibility::Collapsed;
}

TSharedRef<SWidget> SCazaMenuOverlay::MakeActionButton(
	const FString& Label,
	const FString& SubLabel,
	const FLinearColor& AccentColor,
	FOnClicked OnClickHandler,
	bool bEnabled)
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));

	return SNew(SButton)
		.IsEnabled(bEnabled)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
		.ContentPadding(FMargin(0.0f))
		.OnClicked(OnClickHandler)
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(bEnabled ? AccentColor : CazaMenuTheme::BorderDim)
			.Padding(FMargin(3.0f, 1.0f, 1.0f, 1.0f))
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(bEnabled ? CazaMenuTheme::BtnIdle : CazaMenuTheme::BtnDisabled)
				.Padding(FMargin(18.0f, 12.0f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(Label))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity(bEnabled ? CazaMenuTheme::TextPrimary : CazaMenuTheme::TextMuted)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 0.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(SubLabel))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
						.ColorAndOpacity(bEnabled ? AccentColor : CazaMenuTheme::TextMuted)
						.Visibility(SubLabel.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)
					]
				]
			]
		];
}

TSharedRef<SWidget> SCazaMenuOverlay::MakeQualityTierButton(ECazaGraphicsQuality Tier, const FString& Label)
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	AMercenaryCharacter* Merc = OwnerCharacter.Get();
	const bool bSelected = Merc && (Merc->GetCurrentGraphicsQuality() == Tier);

	const FLinearColor BorderCol = bSelected ? CazaMenuTheme::Amber : CazaMenuTheme::BorderDim;
	const FLinearColor FillCol   = bSelected ? FLinearColor(0.22f, 0.15f, 0.04f, 0.98f) : CazaMenuTheme::CardBg;
	const FLinearColor TxtCol    = bSelected ? CazaMenuTheme::Amber : CazaMenuTheme::TextPrimary;

	return SNew(SButton)
		.ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>(TEXT("NoBorder")))
		.ContentPadding(FMargin(0.0f))
		.OnClicked(FOnClicked::CreateLambda([this, Tier]()
		{
			if (AMercenaryCharacter* M = OwnerCharacter.Get())
			{
				M->SetGraphicsQuality(Tier);
				PlayMenuSFX(false);
				const FCazaPresetInfo Info = FCazaGraphicsManager::GetPresetInfo(Tier);
				StatusBannerMsg = FString::Printf(TEXT("GRAPHICS SET TO %s  —  APPLIED & SAVED"), *Info.Label);
				StatusBannerTimer = 2.6f;
				RefreshUI();
			}
			return FReply::Handled();
		}))
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(BorderCol)
			.Padding(FMargin(bSelected ? 2.5f : 1.0f))
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(FillCol)
				.Padding(FMargin(10.0f, 11.0f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
					.ColorAndOpacity(TxtCol)
				]
			]
		];
}

TSharedRef<SWidget> SCazaMenuOverlay::MakeSpecRow(const FString& Key, const FString& Value, const FLinearColor& ValColor)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.36f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Key))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
			.ColorAndOpacity(CazaMenuTheme::TextMuted)
		]
		+ SHorizontalBox::Slot().FillWidth(0.64f).VAlign(VAlign_Center).HAlign(HAlign_Right)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Value))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
			.ColorAndOpacity(ValColor)
		];
}

// ============================================================================
// 1. START MENU PAGE
// ============================================================================
TSharedRef<SWidget> SCazaMenuOverlay::BuildStartPage()
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	UCazaSaveGame* Saved = FCazaGraphicsManager::LoadProgress();
	const bool bHasSave = (Saved && Saved->bHasSavedProgress);

	const FString ContinueSub = bHasSave
		? FString::Printf(TEXT("DIFFICULTY LVL %d  |  %d DRONES DOWNED  |  SAVED %s"),
			Saved->DifficultyLevel, Saved->TotalDronesDowned, *Saved->SavedTimestamp)
		: TEXT("NO SAVED STATE YET — PROGRESS AUTO-SAVES EVERY 5 KILLS OR FROM PAUSE MENU");

	AMercenaryCharacter* Merc = OwnerCharacter.Get();
	const ECazaGraphicsQuality CurQual = Merc ? Merc->GetCurrentGraphicsQuality() : ECazaGraphicsQuality::High;
	const FCazaPresetInfo QualInfo = FCazaGraphicsManager::GetPresetInfo(CurQual);

	return SNew(SBox)
		.WidthOverride(560.0f)
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(CazaMenuTheme::Amber)
			.Padding(FMargin(0.0f, 3.0f, 0.0f, 0.0f))
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(CazaMenuTheme::PanelBg)
				.Padding(FMargin(32.0f, 28.0f))
				[
					SNew(SVerticalBox)

					// Eyebrow badge
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("UNREAL ENGINE 5.8  //  NANITE ENABLED  //  DEMO 2.7 FINITO")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
						.ColorAndOpacity(CazaMenuTheme::Cyan)
					]

					// Game Title
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 2.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("CAZA EL CIELO")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 34))
						.ColorAndOpacity(CazaMenuTheme::TextPrimary)
					]

					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 20.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("\"HUNT THE SKY\"  —  TACTICAL ARENA & SHOOTING RANGE")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
						.ColorAndOpacity(CazaMenuTheme::Amber)
					]

					// CONTINUE SAVED GAME
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						MakeActionButton(
							TEXT("LOAD & CONTINUE SAVED GAME"),
							ContinueSub,
							CazaMenuTheme::Emerald,
							FOnClicked::CreateLambda([this]()
							{
								if (AMercenaryCharacter* M = OwnerCharacter.Get())
								{
									PlayMenuSFX(true);
									M->LoadSavedGame();
								}
								return FReply::Handled();
							}),
							bHasSave)
					]

					// NEW GAME
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						MakeActionButton(
							TEXT("START NEW GAME"),
							TEXT("DEPLOY FRESH IN SHOOTING ROOM  |  DIFFICULTY LVL 0"),
							CazaMenuTheme::Amber,
							FOnClicked::CreateLambda([this]()
							{
								if (AMercenaryCharacter* M = OwnerCharacter.Get())
								{
									PlayMenuSFX(true);
									M->StartNewGame();
								}
								return FReply::Handled();
							}),
							true)
					]

					// GRAPHICS & SETTINGS
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						MakeActionButton(
							TEXT("GRAPHICS & SETTINGS"),
							FString::Printf(TEXT("CURRENT QUALITY: %s  |  5 QUALITY PRESETS & NANITE CONTROLS"), *QualInfo.Label),
							CazaMenuTheme::Cyan,
							FOnClicked::CreateLambda([this]()
							{
								PlayMenuSFX(false);
								SetActivePage(ECazaMenuPage::SettingsMenu);
								return FReply::Handled();
							}),
							true)
					]

					// QUIT
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 14.0f))
					[
						MakeActionButton(
							TEXT("QUIT GAME"),
							TEXT("EXIT TO DESKTOP"),
							CazaMenuTheme::Crimson,
							FOnClicked::CreateLambda([this]()
							{
								if (AMercenaryCharacter* M = OwnerCharacter.Get())
								{
									PlayMenuSFX(false);
									M->QuitGame();
								}
								return FReply::Handled();
							}),
							true)
					]

					// Footer hint
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("IN-GAME:  [P / ESC] PAUSE & SAVE   |   [K] CONTROLS")))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
							.ColorAndOpacity(CazaMenuTheme::TextMuted)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(STextBlock)
							.Text(this, &SCazaMenuOverlay::GetLivePerformanceText)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(CazaMenuTheme::Emerald)
						]
					]
				]
			]
		];
}

// ============================================================================
// 2. PAUSE MENU PAGE (P / ESC DURING GAMEPLAY)
// ============================================================================
TSharedRef<SWidget> SCazaMenuOverlay::BuildPausePage()
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	AMercenaryCharacter* Merc = OwnerCharacter.Get();
	const int32 CurDiff   = Merc ? Merc->GetDifficultyLevel() : 0;
	const int32 CurDowned = Merc ? Merc->GetTotalDronesDowned() : 0;
	const int32 CurHP     = Merc ? FMath::CeilToInt(Merc->GetCurrentHealth()) : 100;

	UCazaSaveGame* Saved = FCazaGraphicsManager::LoadProgress();
	const bool bHasSave = (Saved && Saved->bHasSavedProgress);
	const FString LoadSub = bHasSave
		? FString::Printf(TEXT("RESPAWN AT SAVED DIFFICULTY LVL %d (%d DRONES DOWNED)"), Saved->DifficultyLevel, Saved->TotalDronesDowned)
		: TEXT("NO SAVE FOUND YET");

	return SNew(SBox)
		.WidthOverride(540.0f)
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(CazaMenuTheme::Cyan)
			.Padding(FMargin(0.0f, 3.0f, 0.0f, 0.0f))
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(CazaMenuTheme::PanelBg)
				.Padding(FMargin(30.0f, 24.0f))
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("GAME PAUSED  //  CAZA EL CIELO")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
						.ColorAndOpacity(CazaMenuTheme::Cyan)
					]

					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 12.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("DIFFICULTY LVL %d   |   DRONES DOWNED: %d   |   HP: %d / 100"), CurDiff, CurDowned, CurHP)))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
						.ColorAndOpacity(CazaMenuTheme::Amber)
					]

					// Feedback Banner (e.g. "PROGRESS SAVED!")
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						SNew(SBorder)
						.Visibility(this, &SCazaMenuOverlay::GetStatusBannerVisibility)
						.BorderImage(WhiteBrush)
						.BorderBackgroundColor(FLinearColor(0.06f, 0.24f, 0.14f, 0.95f))
						.Padding(FMargin(12.0f, 8.0f))
						[
							SNew(STextBlock)
							.Text(this, &SCazaMenuOverlay::GetStatusBannerText)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
							.ColorAndOpacity(CazaMenuTheme::Emerald)
						]
					]

					// RESUME
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						MakeActionButton(
							TEXT("RESUME GAME"),
							TEXT("RETURN IMMEDIATELY TO COMBAT"),
							CazaMenuTheme::Emerald,
							FOnClicked::CreateLambda([this]()
							{
								if (AMercenaryCharacter* M = OwnerCharacter.Get())
								{
									PlayMenuSFX(false);
									M->CloseMenuAndResume();
								}
								return FReply::Handled();
							}),
							true)
					]

					// SAVE GAME PROGRESS
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						MakeActionButton(
							TEXT("SAVE GAME PROGRESS"),
							FString::Printf(TEXT("SAVE DIFFICULTY LVL %d, DRONE STREAK & EQUIPPED WEAPON"), CurDiff),
							CazaMenuTheme::Amber,
							FOnClicked::CreateLambda([this]()
							{
								if (AMercenaryCharacter* M = OwnerCharacter.Get())
								{
									if (M->SaveCurrentGame(false))
									{
										PlayMenuSFX(true);
										StatusBannerMsg = FString::Printf(TEXT("GAME SAVED  |  DIFFICULTY LVL %d (%d DRONES DOWNED)"),
											M->GetDifficultyLevel(), M->GetTotalDronesDowned());
										StatusBannerTimer = 3.0f;
										RefreshUI();
									}
								}
								return FReply::Handled();
							}),
							true)
					]

					// LOAD SAVED STATE
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						MakeActionButton(
							TEXT("LOAD LAST SAVED STATE"),
							LoadSub,
							CazaMenuTheme::Cyan,
							FOnClicked::CreateLambda([this]()
							{
								if (AMercenaryCharacter* M = OwnerCharacter.Get())
								{
									PlayMenuSFX(true);
									M->LoadSavedGame();
								}
								return FReply::Handled();
							}),
							bHasSave)
					]

					// SETTINGS
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						MakeActionButton(
							TEXT("GRAPHICS & SETTINGS"),
							TEXT("CHANGE 5-TIER GRAPHICS QUALITY, TEXTURES, NANITE & V-SYNC"),
							CazaMenuTheme::Cyan,
							FOnClicked::CreateLambda([this]()
							{
								PlayMenuSFX(false);
								SetActivePage(ECazaMenuPage::SettingsMenu);
								return FReply::Handled();
							}),
							true)
					]

					// RETURN TO START MENU
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						MakeActionButton(
							TEXT("SAVE & RETURN TO START MENU"),
							TEXT("SAVES CURRENT DIFFICULTY LEVEL THEN OPENS TITLE SCREEN"),
							CazaMenuTheme::BorderDim,
							FOnClicked::CreateLambda([this]()
							{
								if (AMercenaryCharacter* M = OwnerCharacter.Get())
								{
									M->SaveCurrentGame(true);
									PlayMenuSFX(false);
									SetActivePage(ECazaMenuPage::StartMenu);
								}
								return FReply::Handled();
							}),
							true)
					]

					// QUIT
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeActionButton(
							TEXT("QUIT TO DESKTOP"),
							TEXT(""),
							CazaMenuTheme::Crimson,
							FOnClicked::CreateLambda([this]()
							{
								if (AMercenaryCharacter* M = OwnerCharacter.Get())
								{
									M->SaveCurrentGame(true);
									M->QuitGame();
								}
								return FReply::Handled();
							}),
							true)
					]
				]
			]
		];
}

// ============================================================================
// 3. GRAPHICS & SETTINGS MENU (5 QUALITY TIERS + NANITE + LIVE FPS)
// ============================================================================
TSharedRef<SWidget> SCazaMenuOverlay::BuildSettingsPage()
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
	AMercenaryCharacter* Merc = OwnerCharacter.Get();

	const ECazaGraphicsQuality CurQual = Merc ? Merc->GetCurrentGraphicsQuality() : ECazaGraphicsQuality::High;
	const bool bVSync   = Merc ? Merc->IsVSyncEnabled() : false;
	const bool bShowFPS = Merc ? Merc->IsFPSCounterEnabled() : true;
	const FCazaPresetInfo Info = FCazaGraphicsManager::GetPresetInfo(CurQual);

	return SNew(SBox)
		.WidthOverride(680.0f)
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(CazaMenuTheme::Cyan)
			.Padding(FMargin(0.0f, 3.0f, 0.0f, 0.0f))
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(CazaMenuTheme::PanelBg)
				.Padding(FMargin(30.0f, 24.0f))
				[
					SNew(SVerticalBox)

					// Top Header + Live FPS Readout
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("GRAPHICS & PERFORMANCE SETTINGS")))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
								.ColorAndOpacity(CazaMenuTheme::TextPrimary)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 0.0f))
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("DX12 SM6  |  NANITE VIRTUALIZED GEOMETRY: ACTIVE")))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
								.ColorAndOpacity(CazaMenuTheme::Emerald)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SBorder)
							.BorderImage(WhiteBrush)
							.BorderBackgroundColor(CazaMenuTheme::CardBg)
							.Padding(FMargin(12.0f, 7.0f))
							[
								SNew(STextBlock)
								.Text(this, &SCazaMenuOverlay::GetLivePerformanceText)
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
								.ColorAndOpacity(CazaMenuTheme::Cyan)
							]
						]
					]

					// Status banner
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
					[
						SNew(SBorder)
						.Visibility(this, &SCazaMenuOverlay::GetStatusBannerVisibility)
						.BorderImage(WhiteBrush)
						.BorderBackgroundColor(FLinearColor(0.06f, 0.24f, 0.14f, 0.95f))
						.Padding(FMargin(12.0f, 6.0f))
						[
							SNew(STextBlock)
							.Text(this, &SCazaMenuOverlay::GetStatusBannerText)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
							.ColorAndOpacity(CazaMenuTheme::Emerald)
						]
					]

					// Section Label: 5 Quality Presets
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 16.0f, 0.0f, 8.0f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("OVERALL GRAPHICS QUALITY  (INSTANT LIVE APPLY)")))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
						.ColorAndOpacity(CazaMenuTheme::Amber)
					]

					// 5-TIER SELECTOR ROW: VERY LOW | LOW | MEDIUM | HIGH | ULTRA
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 14.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
						[ MakeQualityTierButton(ECazaGraphicsQuality::VeryLow, TEXT("VERY LOW")) ]
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
						[ MakeQualityTierButton(ECazaGraphicsQuality::Low, TEXT("LOW")) ]
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
						[ MakeQualityTierButton(ECazaGraphicsQuality::Medium, TEXT("MEDIUM")) ]
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 6.0f, 0.0f))
						[ MakeQualityTierButton(ECazaGraphicsQuality::High, TEXT("HIGH")) ]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ MakeQualityTierButton(ECazaGraphicsQuality::Ultra, TEXT("ULTRA")) ]
					]

					// LIVE TECHNICAL BREAKDOWN CARD
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 14.0f))
					[
						SNew(SBorder)
						.BorderImage(WhiteBrush)
						.BorderBackgroundColor(CazaMenuTheme::BorderDim)
						.Padding(FMargin(1.0f))
						[
							SNew(SBorder)
							.BorderImage(WhiteBrush)
							.BorderBackgroundColor(CazaMenuTheme::CardBg)
							.Padding(FMargin(16.0f, 13.0f))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
								[
									SNew(STextBlock)
									.Text(FText::FromString(FString::Printf(TEXT("ACTIVE PRESET:  %s  —  %s"), *Info.Label, *Info.Tagline)))
									.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
									.ColorAndOpacity(CazaMenuTheme::Amber)
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
								[ MakeSpecRow(TEXT("RENDER RESOLUTION SCALE"), Info.RenderScaleText, CazaMenuTheme::TextPrimary) ]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
								[ MakeSpecRow(TEXT("TEXTURES & STREAMING POOL"), Info.TextureText, CazaMenuTheme::Cyan) ]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
								[ MakeSpecRow(TEXT("NANITE GEOMETRY LOD"), Info.NaniteText, CazaMenuTheme::Emerald) ]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
								[ MakeSpecRow(TEXT("LUMEN GI & SHADOW MAPS"), Info.LightingShadowText, CazaMenuTheme::TextPrimary) ]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
								[ MakeSpecRow(TEXT("POST-PROCESS & VIEW DIST"), Info.PostAndViewText, CazaMenuTheme::TextMuted) ]
							]
						]
					]

					// V-SYNC & ON-SCREEN FPS TOGGLES
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 16.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							MakeActionButton(
								FString::Printf(TEXT("V-SYNC:  %s"), bVSync ? TEXT("ENABLED") : TEXT("DISABLED")),
								bVSync ? TEXT("CAPS FRAME RATE TO MONITOR REFRESH") : TEXT("UNLIMITED FPS / LOWEST INPUT LATENCY"),
								bVSync ? CazaMenuTheme::Emerald : CazaMenuTheme::BorderDim,
								FOnClicked::CreateLambda([this]()
								{
									if (AMercenaryCharacter* M = OwnerCharacter.Get())
									{
										M->ToggleVSync();
										PlayMenuSFX(false);
										RefreshUI();
									}
									return FReply::Handled();
								}),
								true)
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							MakeActionButton(
								FString::Printf(TEXT("HUD FPS COUNTER:  %s"), bShowFPS ? TEXT("ON") : TEXT("OFF")),
								TEXT("DISPLAYS REAL-TIME FPS TOP-LEFT IN GAMEPLAY"),
								bShowFPS ? CazaMenuTheme::Cyan : CazaMenuTheme::BorderDim,
								FOnClicked::CreateLambda([this]()
								{
									if (AMercenaryCharacter* M = OwnerCharacter.Get())
									{
										M->ToggleFPSCounter();
										PlayMenuSFX(false);
										RefreshUI();
									}
									return FReply::Handled();
								}),
								true)
						]
					]

					// BACK BUTTON
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeActionButton(
							TEXT("BACK"),
							TEXT("SETTINGS ARE SAVED AUTOMATICALLY"),
							CazaMenuTheme::Amber,
							FOnClicked::CreateLambda([this]()
							{
								PlayMenuSFX(false);
								SetActivePage(ReturnPageFromSettings);
								return FReply::Handled();
							}),
							true)
					]
				]
			]
		];
}
