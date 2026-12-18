// ============================================================================
// MercenaryHUD.cpp — Frosted Glass FUI Primitives, 3D->2D Projection & Panels
// ============================================================================
#include "MercenaryHUD.h"
#include "MercenaryCharacter.h"
#include "WeaponPickupActor.h"
#include "ShootingRangeManager.h"
#include "SkyDroneActor.h"
#include "CazaSaveGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "GameFramework/PlayerController.h"

// Shared semantic RGBA design tokens for consistent high-contrast tactical HUD styling
namespace CazaPalette
{
	static const FLinearColor GlassBg(0.043f, 0.048f, 0.072f, 0.86f);
	static const FLinearColor CardElev(0.105f, 0.118f, 0.155f, 0.90f);
	static const FLinearColor Hairline(0.24f, 0.30f, 0.42f, 0.65f);
	static const FLinearColor TextPrimary(0.97f, 0.98f, 0.99f, 1.0f);
	static const FLinearColor TextMuted(0.60f, 0.66f, 0.75f, 1.0f);
	static const FLinearColor Cyan(0.22f, 0.74f, 0.97f, 1.0f);
	static const FLinearColor Amber(0.96f, 0.66f, 0.16f, 1.0f);
	static const FLinearColor Emerald(0.14f, 0.80f, 0.40f, 1.0f);
	static const FLinearColor Crimson(0.95f, 0.25f, 0.25f, 1.0f);
}

void AMercenaryHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	AMercenaryCharacter* Merc = Cast<AMercenaryCharacter>(GetOwningPawn());
	if (!Merc || Merc->IsMenuOpen()) return;

	DrawDamageVignette(Merc);
	DrawTopLeftFPSPill(Merc);
	DrawCrosshairAndMarkers(Merc);
	DrawTopCenterAlertsAndTimer(Merc);
	DrawWeaponAndRangePrompts(Merc);
	DrawHealthAndZonePanel(Merc);
	DrawWeaponAmmoPanel(Merc);
	DrawTopRightDroneAndResultsPanels(Merc);
	DrawControlsSideOverlay(Merc);
}

void AMercenaryHUD::DrawTopLeftFPSPill(AMercenaryCharacter* Merc)
{
	if (!Merc->IsFPSCounterEnabled()) return;

	const FCazaPresetInfo Preset = FCazaGraphicsManager::GetPresetInfo(Merc->GetCurrentGraphicsQuality());
	const float FPS = Merc->GetSmoothedFPS();
	const FLinearColor FpsCol = (FPS >= 55.0f) ? CazaPalette::Emerald : ((FPS >= 30.0f) ? CazaPalette::Amber : CazaPalette::Crimson);

	const float X = 28.0f;
	const float Y = 24.0f;
	const float W = 236.0f;
	const float H = 34.0f;
	DrawModernPanel(X, Y, W, H, CazaPalette::GlassBg, FpsCol, 0.92f);

	const FString Text = FString::Printf(TEXT("%.0f FPS  |  %s  |  [P] MENU"), FPS, *Preset.Label);
	DrawLeftText(Text, X + 14.0f, Y + 10.0f, FpsCol, GEngine->GetSmallFont(), 0.90f);
}

// Draws a frosted-glass tactical card with hairline border, left status bar, and FUI corner brackets
void AMercenaryHUD::DrawModernPanel(float X, float Y, float W, float H, const FLinearColor& FillColor, const FLinearColor& AccentColor, float Alpha)
{
	FLinearColor Bg = FillColor; Bg.A *= Alpha;
	FLinearColor Line = CazaPalette::Hairline; Line.A *= Alpha;
	FLinearColor Acc = AccentColor; Acc.A *= Alpha;

	// Frosted dark glass body
	DrawRect(Bg, X, Y, W, H);

	// Subtle top specular highlight + hairline frame
	DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.05f * Alpha), X, Y, W, 1.0f);
	DrawRect(Line, X, Y, W, 1.0f);
	DrawRect(Line, X, Y + H - 1.0f, W, 1.0f);
	DrawRect(Line, X, Y, 1.0f, H);
	DrawRect(Line, X + W - 1.0f, Y, 1.0f, H);

	// Left tactical accent bar
	DrawRect(Acc, X, Y, 3.0f, H);

	// Crisp modern FUI corner brackets
	const float B = 10.0f;
	const float T = 2.0f;
	DrawRect(Acc, X, Y, B, T);
	DrawRect(Acc, X + W - B, Y, B, T);
	DrawRect(Acc, X + W - T, Y, T, B);
	DrawRect(Acc, X, Y + H - T, B, T);
	DrawRect(Acc, X + W - B, Y + H - T, B, T);
	DrawRect(Acc, X + W - T, Y + H - B, T, B);
}

void AMercenaryHUD::DrawKeycap(float X, float Y, float W, float H, const FString& KeyText, const FLinearColor& AccentColor, float Alpha)
{
	FLinearColor Fill(AccentColor.R, AccentColor.G, AccentColor.B, 0.18f * Alpha);
	FLinearColor Border(AccentColor.R, AccentColor.G, AccentColor.B, 0.95f * Alpha);
	FLinearColor Txt(0.98f, 0.98f, 1.0f, Alpha);

	DrawRect(Fill, X, Y, W, H);
	DrawRect(Border, X, Y, W, 1.5f);
	DrawRect(Border, X, Y + H - 1.5f, W, 1.5f);
	DrawRect(Border, X, Y, 1.5f, H);
	DrawRect(Border, X + W - 1.5f, Y, 1.5f, H);

	UFont* Font = (KeyText.Len() <= 2) ? GEngine->GetMediumFont() : GEngine->GetSmallFont();
	const float Scale = (KeyText.Len() <= 1) ? 1.18f : ((KeyText.Len() <= 3) ? 0.95f : 0.85f);
	DrawCenteredText(KeyText, X + W * 0.5f, Y + H * 0.5f, Txt, Font, Scale);
}

void AMercenaryHUD::DrawCenteredText(const FString& Text, float CenterX, float CenterY, const FLinearColor& Color, UFont* Font, float Scale)
{
	if (!Font) return;
	float TextW = 0.0f, TextH = 0.0f;
	GetTextSize(Text, TextW, TextH, Font, Scale);

	FCanvasTextItem ShadowItem(FVector2D(CenterX - TextW * 0.5f + 1.5f, CenterY - TextH * 0.5f + 1.5f), FText::FromString(Text), Font, FLinearColor(0.0f, 0.0f, 0.0f, Color.A * 0.8f));
	ShadowItem.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(ShadowItem);

	FCanvasTextItem Item(FVector2D(CenterX - TextW * 0.5f, CenterY - TextH * 0.5f), FText::FromString(Text), Font, Color);
	Item.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(Item);
}

void AMercenaryHUD::DrawLeftText(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale)
{
	if (!Font) return;

	FCanvasTextItem ShadowItem(FVector2D(X + 1.2f, Y + 1.2f), FText::FromString(Text), Font, FLinearColor(0.0f, 0.0f, 0.0f, Color.A * 0.8f));
	ShadowItem.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(ShadowItem);

	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Font, Color);
	Item.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(Item);
}

void AMercenaryHUD::DrawRightText(const FString& Text, float RightX, float Y, const FLinearColor& Color, UFont* Font, float Scale)
{
	if (!Font) return;
	float TextW = 0.0f, TextH = 0.0f;
	GetTextSize(Text, TextW, TextH, Font, Scale);
	DrawLeftText(Text, RightX - TextW, Y, Color, Font, Scale);
}

void AMercenaryHUD::DrawDamageVignette(AMercenaryCharacter* Merc)
{
	const float DmgAlpha = Merc->GetDamageFlashAlpha();
	if (DmgAlpha <= 0.01f) return;

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float Edge = 68.0f;
	const FLinearColor RedGlow(0.90f, 0.06f, 0.06f, 0.42f * DmgAlpha);

	DrawRect(RedGlow, 0.0f, 0.0f, W, Edge);
	DrawRect(RedGlow, 0.0f, H - Edge, W, Edge);
	DrawRect(RedGlow, 0.0f, Edge, Edge, H - Edge * 2.0f);
	DrawRect(RedGlow, W - Edge, Edge, Edge, H - Edge * 2.0f);
}

void AMercenaryHUD::DrawCrosshairAndMarkers(AMercenaryCharacter* Merc)
{
	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.5f;
	const float Gap = Merc->GetCrosshairSpreadPx();
	const float LineLen = Merc->IsAiming() ? 8.0f : 11.0f;
	const float Thick = 2.0f;

	const FLinearColor Shadow(0.0f, 0.0f, 0.0f, 0.72f);
	const FLinearColor CrossColor = Merc->IsAiming()
		? FLinearColor(0.26f, 0.86f, 1.0f, 0.96f)
		: FLinearColor(0.96f, 0.98f, 1.0f, 0.90f);

	DrawRect(Shadow, CX - 2.0f, CY - 2.0f, 5.0f, 5.0f);
	DrawRect(CrossColor, CX - 1.5f, CY - 1.5f, 3.0f, 3.0f);

	if (Merc->HasWeaponEquipped())
	{
		DrawRect(Shadow, CX - Thick * 0.5f - 1.0f, CY - Gap - LineLen - 1.0f, Thick + 2.0f, LineLen + 2.0f);
		DrawRect(CrossColor, CX - Thick * 0.5f, CY - Gap - LineLen, Thick, LineLen);

		DrawRect(Shadow, CX - Thick * 0.5f - 1.0f, CY + Gap - 1.0f, Thick + 2.0f, LineLen + 2.0f);
		DrawRect(CrossColor, CX - Thick * 0.5f, CY + Gap, Thick, LineLen);

		DrawRect(Shadow, CX - Gap - LineLen - 1.0f, CY - Thick * 0.5f - 1.0f, LineLen + 2.0f, Thick + 2.0f);
		DrawRect(CrossColor, CX - Gap - LineLen, CY - Thick * 0.5f, LineLen, Thick);

		DrawRect(Shadow, CX + Gap - 1.0f, CY - Thick * 0.5f - 1.0f, LineLen + 2.0f, Thick + 2.0f);
		DrawRect(CrossColor, CX + Gap, CY - Thick * 0.5f, LineLen, Thick);
	}

	const float KillAlpha = Merc->GetKillMarkerAlpha();
	const float HeadAlpha = Merc->GetHeadshotToastAlpha();
	const float HitAlpha = FMath::Max(Merc->GetHitMarkerAlpha(), KillAlpha);

	if (HitAlpha > 0.01f)
	{
		FLinearColor MarkColor = FLinearColor(0.98f, 0.98f, 1.0f, HitAlpha);
		if (KillAlpha > 0.01f) MarkColor = FLinearColor(1.0f, 0.24f, 0.18f, HitAlpha);
		else if (HeadAlpha > 0.2f) MarkColor = FLinearColor(1.0f, 0.78f, 0.18f, HitAlpha);

		// Crisp snapping hitmarker expansion that contracts sharply into the target!
		const float Pop = HitAlpha * 7.0f;
		const float Inner = 5.0f + Pop * 0.35f;
		const float Outer = ((KillAlpha > 0.01f || HeadAlpha > 0.2f) ? 16.0f : 12.0f) + Pop;
		const float MarkThick = (KillAlpha > 0.01f) ? 3.2f : 2.5f;

		DrawLine(CX - Outer, CY - Outer, CX - Inner, CY - Inner, MarkColor, MarkThick);
		DrawLine(CX + Outer, CY - Outer, CX + Inner, CY - Inner, MarkColor, MarkThick);
		DrawLine(CX - Outer, CY + Outer, CX - Inner, CY + Inner, MarkColor, MarkThick);
		DrawLine(CX + Outer, CY + Outer, CX + Inner, CY + Inner, MarkColor, MarkThick);
	}

	// Gold HEADSHOT callout
	if (HeadAlpha > 0.01f)
	{
		DrawCenteredText(TEXT("HEADSHOT  +250"), CX, CY - 44.0f, FLinearColor(1.0f, 0.80f, 0.20f, HeadAlpha), GEngine->GetMediumFont(), 1.05f);
	}

	// Drone Down Toast
	const float ToastAlpha = Merc->GetKillToastAlpha();
	if (ToastAlpha > 0.01f)
	{
		const float PillW = 300.0f;
		const float PillH = 34.0f;
		DrawModernPanel(CX - PillW * 0.5f, CY - 96.0f, PillW, PillH, CazaPalette::GlassBg, CazaPalette::Crimson, ToastAlpha);
		DrawCenteredText(TEXT("DRONE DOWN  |  NEW DRONE DEPLOYING"), CX, CY - 79.0f, FLinearColor(1.0f, 0.88f, 0.80f, ToastAlpha), GEngine->GetSmallFont(), 1.0f);
	}

	// Safe Zone Respawn Toast
	const float RespawnAlpha = Merc->GetRespawnToastAlpha();
	if (RespawnAlpha > 0.01f)
	{
		const float PillW = 360.0f;
		const float PillH = 36.0f;
		DrawModernPanel(CX - PillW * 0.5f, CY - 140.0f, PillW, PillH, CazaPalette::GlassBg, CazaPalette::Emerald, RespawnAlpha);
		DrawCenteredText(TEXT("RESPAWNED IN SHOOTING ROOM  |  DIFFICULTY RESET"), CX, CY - 122.0f, FLinearColor(0.85f, 1.0f, 0.90f, RespawnAlpha), GEngine->GetSmallFont(), 0.96f);
	}

	// Difficulty Increased Toast (every 10 drones downed!)
	const float DiffAlpha = Merc->GetDifficultyUpToastAlpha();
	if (DiffAlpha > 0.01f)
	{
		const float PillW = 380.0f;
		const float PillH = 38.0f;
		DrawModernPanel(CX - PillW * 0.5f, CY - 186.0f, PillW, PillH, FLinearColor(0.16f, 0.04f, 0.03f, 0.90f), CazaPalette::Amber, DiffAlpha);
		const FString DiffMsg = FString::Printf(TEXT("DIFFICULTY LVL %d  |  DRONE ATTACK RATE INCREASED!"), Merc->GetDifficultyLevel());
		DrawCenteredText(DiffMsg, CX, CY - 167.0f, FLinearColor(1.0f, 0.84f, 0.40f, DiffAlpha), GEngine->GetSmallFont(), 1.0f);
	}

	// Save / Load Confirmation Toast
	const float SaveAlpha = Merc->GetSaveToastAlpha();
	if (SaveAlpha > 0.01f)
	{
		const float PillW = 430.0f;
		const float PillH = 36.0f;
		DrawModernPanel(CX - PillW * 0.5f, CY + 62.0f, PillW, PillH, CazaPalette::GlassBg, CazaPalette::Emerald, SaveAlpha);
		DrawCenteredText(Merc->GetSaveToastMessage(), CX, CY + 80.0f, FLinearColor(0.86f, 1.0f, 0.90f, SaveAlpha), GEngine->GetSmallFont(), 0.95f);
	}
}

void AMercenaryHUD::DrawTopCenterAlertsAndTimer(AMercenaryCharacter* Merc)
{
	const float CX = Canvas->ClipX * 0.5f;
	float CursorY = 24.0f;

	// 1. Incoming Kamikaze Drone Attack Alert Banner!
	if (ASkyDroneActor* Attacker = Merc->GetActiveAttackingDrone())
	{
		const float Pulse = 0.65f + 0.35f * FMath::Sin(GetWorld()->GetTimeSeconds() * 14.0f);
		const float W = 430.0f;
		const float H = 52.0f;
		DrawModernPanel(CX - W * 0.5f, CursorY, W, H, FLinearColor(0.18f, 0.03f, 0.03f, 0.90f), CazaPalette::Crimson, 1.0f);

		const FString Title = (Attacker->BehaviorState == EDroneBehaviorState::TelegraphAlert)
			? FString::Printf(TEXT("! DRONE LOCK-ON  (%.1fs) — SHOOT THE RED DRONE !"), FMath::Max(0.0f, Attacker->GetTelegraphTimeRemaining()))
			: TEXT("! INCOMING DIVE DRONE — SHOOT OR DODGE [Q] !");

		DrawCenteredText(Title, CX, CursorY + 18.0f, FLinearColor(1.0f, 0.35f + 0.45f * Pulse, 0.30f, 1.0f), GEngine->GetMediumFont(), 1.02f);
		DrawCenteredText(TEXT("Retreat inside Shooting Range for Safe Zone (+10 HP/s)"), CX, CursorY + 38.0f, FLinearColor(0.95f, 0.82f, 0.82f, 0.92f), GEngine->GetSmallFont(), 0.90f);
		CursorY += H + 12.0f;
	}

	// 2. Active 30-Second Shooting Range Challenge Countdown
	if (AShootingRangeManager* RM = Merc->GetRangeManager())
	{
		if (RM->IsChallengeActive())
		{
			const float W = 380.0f;
			const float H = 64.0f;
			const float TimeLeft = RM->GetTimeRemaining();
			const FLinearColor Accent = (TimeLeft <= 5.0f) ? CazaPalette::Crimson : CazaPalette::Amber;

			DrawModernPanel(CX - W * 0.5f, CursorY, W, H, CazaPalette::GlassBg, Accent, 1.0f);

			const FString TimerStr = FString::Printf(TEXT("TARGET CHALLENGE   %.1fs"), TimeLeft);
			DrawCenteredText(TimerStr, CX, CursorY + 20.0f, (TimeLeft <= 5.0f ? CazaPalette::Crimson : CazaPalette::TextPrimary), GEngine->GetLargeFont(), 1.15f);

			const FString LiveStats = FString::Printf(
				TEXT("ACC: %.0f%%   |   HEADSHOTS: %d   |   SCORE: %d"),
				RM->GetAccuracyPercent(), RM->GetHeadshots(), RM->GetScore());
			DrawCenteredText(LiveStats, CX, CursorY + 46.0f, CazaPalette::Amber, GEngine->GetSmallFont(), 0.96f);
		}
	}
}

// Projects the focused desk weapon's 3D world anchor into 2D screen coordinates
// via PlayerController::ProjectWorldLocationToScreen() to anchor the [ E ] box.
void AMercenaryHUD::DrawWeaponAndRangePrompts(AMercenaryCharacter* Merc)
{
	UFont* TitleFont = GEngine->GetLargeFont();
	UFont* SmallFont = GEngine->GetSmallFont();

	// 1. Floating [ E ] Weapon Pickup Box (strictly for desk guns — zero conflict!)
	if (AWeaponPickupActor* Pickup = Merc->GetFocusedPickup())
	{
		const FWeaponSpec Spec = Pickup->GetWeaponSpec();
		FVector2D ScreenPos(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.62f);
		if (APlayerController* PC = GetOwningPlayerController())
		{
			FVector2D Projected;
			if (PC->ProjectWorldLocationToScreen(Pickup->GetPromptWorldLocation(), Projected, true))
			{
				ScreenPos.X = FMath::Clamp(Projected.X, 190.0f, Canvas->ClipX - 190.0f);
				ScreenPos.Y = FMath::Clamp(Projected.Y - 42.0f, 110.0f, Canvas->ClipY - 180.0f);
			}
		}

		const float CardW = 326.0f;
		const float CardH = 70.0f;
		const float CardX = ScreenPos.X - CardW * 0.5f;
		const float CardY = ScreenPos.Y - CardH * 0.5f;

		DrawModernPanel(CardX, CardY, CardW, CardH, CazaPalette::GlassBg, CazaPalette::Amber, 1.0f);
		DrawKeycap(CardX + 14.0f, CardY + 13.0f, 44.0f, 44.0f, TEXT("E"), CazaPalette::Amber, 1.0f);

		const float TextX = CardX + 72.0f;
		DrawLeftText(Spec.DisplayName, TextX, CardY + 13.0f, CazaPalette::TextPrimary, TitleFont, 1.0f);
		const FString Meta = FString::Printf(TEXT("%s  |  %d RDS"), *Spec.CategoryLabel, Spec.MaxAmmo);
		DrawLeftText(Meta, TextX, CardY + 40.0f, CazaPalette::Amber, SmallFont, 0.96f);
		return;
	}

	// 2. Shooting Range [ F ] Challenge & [ G ] Distance Prompt (when inside firing room & not picking up a gun)
	if (AShootingRangeManager* RM = Merc->GetRangeManager())
	{
		if (RM->IsNearFiringLine(Merc->GetActorLocation()) && !RM->IsChallengeActive())
		{
			const float W = 450.0f;
			const float H = 48.0f;
			const float X = (Canvas->ClipX - W) * 0.5f;
			const float Y = Canvas->ClipY - 92.0f;

			DrawModernPanel(X, Y, W, H, CazaPalette::GlassBg, CazaPalette::Cyan, 0.95f);
			DrawKeycap(X + 12.0f, Y + 10.0f, 28.0f, 28.0f, TEXT("F"), CazaPalette::Cyan, 1.0f);
			DrawLeftText(TEXT("START 30s CHALLENGE"), X + 48.0f, Y + 16.0f, CazaPalette::TextPrimary, SmallFont, 1.0f);

			DrawKeycap(X + 228.0f, Y + 10.0f, 28.0f, 28.0f, TEXT("G"), CazaPalette::Amber, 1.0f);
			const FString DistStr = FString::Printf(TEXT("DIST: %s"), *RM->GetStaticDistanceLabel());
			DrawLeftText(DistStr, X + 264.0f, Y + 16.0f, CazaPalette::Amber, SmallFont, 0.96f);
		}
	}
}

void AMercenaryHUD::DrawHealthAndZonePanel(AMercenaryCharacter* Merc)
{
	UFont* LargeFont = GEngine->GetLargeFont();
	UFont* SmallFont = GEngine->GetSmallFont();

	const float Margin = 28.0f;
	const float W = 286.0f;
	const float H = 96.0f;
	const float X = Margin;
	const float Y = Canvas->ClipY - H - Margin;

	const float HP = Merc->GetCurrentHealth();
	const float MaxHP = FMath::Max(1.0f, Merc->GetMaxHealth());
	const float Ratio = FMath::Clamp(HP / MaxHP, 0.0f, 1.0f);
	const bool bSafe = Merc->IsInsideShootingRange();
	const bool bHealing = Merc->IsHealingInSafeZone();

	const FLinearColor BarColor = (Ratio <= 0.30f) ? CazaPalette::Crimson : ((Ratio <= 0.60f) ? CazaPalette::Amber : CazaPalette::Emerald);
	const FLinearColor PanelAccent = bSafe ? CazaPalette::Emerald : (Ratio <= 0.35f ? CazaPalette::Crimson : CazaPalette::Cyan);

	DrawModernPanel(X, Y, W, H, CazaPalette::GlassBg, PanelAccent, 1.0f);

	// Header + HP number
	DrawLeftText(TEXT("HEALTH"), X + 16.0f, Y + 10.0f, CazaPalette::TextMuted, SmallFont, 0.92f);
	DrawRightText(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(HP), FMath::RoundToInt(MaxHP)), X + W - 14.0f, Y + 8.0f, CazaPalette::TextPrimary, LargeFont, 1.05f);

	// Health Bar
	const float BarX = X + 16.0f;
	const float BarY = Y + 36.0f;
	const float BarW = W - 32.0f;
	const float BarH = 12.0f;
	DrawRect(CazaPalette::CardElev, BarX, BarY, BarW, BarH);
	DrawRect(BarColor, BarX + 1.0f, BarY + 1.0f, (BarW - 2.0f) * Ratio, BarH - 2.0f);

	// Safe Zone / Healing Badge
	const FString ZoneText = bHealing
		? TEXT("SAFE ZONE  |  HEALING +10 HP/s")
		: (bSafe ? TEXT("SHOOTING RANGE  |  SAFE ZONE") : TEXT("SCRAPOPOLIS  |  DRONE COMBAT ZONE"));
	DrawLeftText(ZoneText, X + 16.0f, Y + 56.0f, bSafe ? CazaPalette::Emerald : CazaPalette::Amber, SmallFont, 0.90f);

	// Controls & Pause key hint right at the bottom
	DrawLeftText(TEXT("[K] Controls   |   [P / ESC] Pause & Save"), X + 16.0f, Y + 74.0f, CazaPalette::TextMuted, SmallFont, 0.86f);
}

void AMercenaryHUD::DrawWeaponAmmoPanel(AMercenaryCharacter* Merc)
{
	UFont* LargeFont = GEngine->GetLargeFont();
	UFont* MedFont = GEngine->GetMediumFont();
	UFont* SmallFont = GEngine->GetSmallFont();

	const float Margin = 28.0f;
	const float W = 320.0f;
	const float H = Merc->HasWeaponEquipped() ? 114.0f : 78.0f;
	const float X = Canvas->ClipX - W - Margin;
	const float Y = Canvas->ClipY - H - Margin;

	DrawModernPanel(X, Y, W, H, CazaPalette::GlassBg, CazaPalette::Amber, 1.0f);

	// Stance chip top-right inside weapon card
	const FString Stance = Merc->GetStanceLabel();
	DrawRightText(Stance, X + W - 14.0f, Y + 12.0f, CazaPalette::Cyan, SmallFont, 0.90f);

	if (!Merc->HasWeaponEquipped())
	{
		DrawLeftText(TEXT("UNARMED"), X + 16.0f, Y + 12.0f, CazaPalette::Amber, MedFont, 1.05f);
		DrawLeftText(TEXT("Walk near any desk gun & press [ E ]"), X + 16.0f, Y + 42.0f, CazaPalette::TextMuted, SmallFont, 0.95f);
		return;
	}

	const FWeaponSpec& Spec = Merc->GetEquippedSpec();
	const int32 CurAmmo = Merc->GetCurrentAmmo();

	DrawLeftText(Spec.DisplayName, X + 16.0f, Y + 11.0f, CazaPalette::TextPrimary, MedFont, 1.05f);
	DrawLeftText(Spec.CategoryLabel, X + 16.0f, Y + 32.0f, CazaPalette::Amber, SmallFont, 0.90f);

	if (Merc->IsReloading())
	{
		const float BarX = X + 16.0f;
		const float BarY = Y + 58.0f;
		const float BarW = W - 32.0f;
		const float BarH = 22.0f;
		DrawRect(CazaPalette::CardElev, BarX, BarY, BarW, BarH);
		DrawRect(CazaPalette::Amber, BarX + 2.0f, BarY + 2.0f, (BarW - 4.0f) * Merc->GetReloadProgress(), BarH - 4.0f);
		DrawCenteredText(TEXT("RELOADING..."), BarX + BarW * 0.5f, BarY + BarH * 0.5f, CazaPalette::TextPrimary, SmallFont, 0.98f);
	}
	else
	{
		const float AmmoRatio = Spec.MaxAmmo > 0 ? (float)CurAmmo / (float)Spec.MaxAmmo : 0.0f;
		const FLinearColor AmmoColor = (CurAmmo == 0)
			? CazaPalette::Crimson
			: (AmmoRatio <= 0.25f ? CazaPalette::Amber : CazaPalette::TextPrimary);

		DrawLeftText(FString::Printf(TEXT("%02d"), CurAmmo), X + 16.0f, Y + 50.0f, AmmoColor, LargeFont, 1.60f);
		DrawLeftText(FString::Printf(TEXT("/ %02d"), Spec.MaxAmmo), X + 74.0f, Y + 58.0f, CazaPalette::TextMuted, MedFont, 1.12f);
		DrawRightText(Spec.bAutomatic ? TEXT("FULL-AUTO") : TEXT("SEMI-AUTO"), X + W - 14.0f, Y + 60.0f, CazaPalette::Cyan, SmallFont, 0.95f);
	}

	DrawLeftText(TEXT("[LMB] Fire  [RMB] Aim  [R] Reload  [K] Keys"), X + 16.0f, Y + H - 22.0f, CazaPalette::TextMuted, SmallFont, 0.88f);
}

void AMercenaryHUD::DrawTopRightDroneAndResultsPanels(AMercenaryCharacter* Merc)
{
	UFont* LargeFont = GEngine->GetLargeFont();
	UFont* MedFont = GEngine->GetMediumFont();
	UFont* SmallFont = GEngine->GetSmallFont();

	const float Margin = 28.0f;
	const float W = 274.0f;
	float Y = Margin;
	const float X = Canvas->ClipX - W - Margin;

	// 1. Sky Drone Swarm Status + Difficulty Card
	const int32 DiffLvl = Merc->GetDifficultyLevel();
	const int32 TierProg = Merc->GetDifficultyProgressInTier();
	const FLinearColor DiffColor = (DiffLvl >= 3) ? CazaPalette::Crimson : ((DiffLvl >= 1) ? CazaPalette::Amber : CazaPalette::Cyan);

	const float DroneH = 96.0f;
	DrawModernPanel(X, Y, W, DroneH, CazaPalette::GlassBg, DiffColor, 1.0f);

	DrawRect(CazaPalette::Cyan, X + 16.0f, Y + 17.0f, 8.0f, 8.0f);
	DrawLeftText(FString::Printf(TEXT("SKY DRONES:  %d / 15"), Merc->GetActiveSkyDroneCount()), X + 32.0f, Y + 12.0f, CazaPalette::TextPrimary, MedFont, 1.02f);
	DrawLeftText(FString::Printf(TEXT("DRONES DOWNED:  %d  (ENDLESS)"), Merc->GetTotalDronesDowned()), X + 16.0f, Y + 38.0f, CazaPalette::Amber, SmallFont, 0.94f);
	DrawLeftText(FString::Printf(TEXT("DIFFICULTY:  LVL %d   (%d / 10 NEXT)"), DiffLvl, TierProg), X + 16.0f, Y + 64.0f, DiffColor, SmallFont, 0.94f);

	Y += DroneH + 14.0f;

	// 2. Post-Challenge Shooting Range Results Card (Top-Right, active 10s then fades OR disappears on room exit!)
	if (AShootingRangeManager* RM = Merc->GetRangeManager())
	{
		if (RM->IsShowingResults())
		{
			const float Alpha = RM->GetResultsAlpha();
			if (Alpha > 0.01f)
			{
				const float ResH = 176.0f;
				DrawModernPanel(X, Y, W, ResH, CazaPalette::GlassBg, CazaPalette::Amber, Alpha);

				FLinearColor TitleCol = CazaPalette::Amber; TitleCol.A *= Alpha;
				FLinearColor WhiteCol = CazaPalette::TextPrimary; WhiteCol.A *= Alpha;
				FLinearColor MutedCol = CazaPalette::TextMuted; MutedCol.A *= Alpha;
				FLinearColor CyanCol = CazaPalette::Cyan; CyanCol.A *= Alpha;

				DrawLeftText(TEXT("RANGE CHALLENGE RESULTS"), X + 16.0f, Y + 12.0f, TitleCol, MedFont, 0.98f);
				DrawRect(FLinearColor(0.96f, 0.66f, 0.16f, 0.35f * Alpha), X + 16.0f, Y + 36.0f, W - 32.0f, 1.0f);

				auto DrawStatRow = [&](float RowY, const FString& Label, const FString& Value, const FLinearColor& ValColor)
				{
					DrawLeftText(Label, X + 18.0f, RowY, MutedCol, SmallFont, 0.96f);
					DrawRightText(Value, X + W - 16.0f, RowY - 2.0f, ValColor, MedFont, 1.02f);
				};

				DrawStatRow(Y + 46.0f, TEXT("ACCURACY"), FString::Printf(TEXT("%.1f%%"), RM->GetAccuracyPercent()), CyanCol);
				DrawStatRow(Y + 74.0f, TEXT("HEADSHOTS"), FString::Printf(TEXT("%d"), RM->GetHeadshots()), TitleCol);
				DrawStatRow(Y + 102.0f, TEXT("AMMO USED"), FString::Printf(TEXT("%d"), RM->GetAmmoUsed()), WhiteCol);
				DrawStatRow(Y + 132.0f, TEXT("FINAL SCORE"), FString::Printf(TEXT("%d"), RM->GetScore()), WhiteCol);
			}
		}
	}
}

void AMercenaryHUD::DrawControlsSideOverlay(AMercenaryCharacter* Merc)
{
	if (!Merc->IsControlsGuideOpen()) return;

	UFont* LargeFont = GEngine->GetLargeFont();
	UFont* SmallFont = GEngine->GetSmallFont();

	const float W = 368.0f;
	const float H = 562.0f;
	const float X = 28.0f;
	const float Y = FMath::Max(20.0f, (Canvas->ClipY - H) * 0.44f);

	DrawModernPanel(X, Y, W, H, FLinearColor(0.035f, 0.042f, 0.065f, 0.93f), CazaPalette::Cyan, 1.0f);

	// Header
	DrawLeftText(TEXT("CAZA EL CIELO"), X + 18.0f, Y + 12.0f, CazaPalette::Cyan, SmallFont, 0.92f);
	DrawLeftText(TEXT("CONTROLS & ANIMATIONS"), X + 18.0f, Y + 28.0f, CazaPalette::TextPrimary, LargeFont, 1.02f);
	DrawRightText(TEXT("[K] CLOSE"), X + W - 14.0f, Y + 16.0f, CazaPalette::Amber, SmallFont, 0.88f);
	DrawRect(FLinearColor(0.22f, 0.74f, 0.97f, 0.35f), X + 18.0f, Y + 56.0f, W - 36.0f, 1.0f);

	float RowY = Y + 68.0f;
	auto DrawSection = [&](const FString& Title, const FLinearColor& Accent)
	{
		DrawLeftText(Title, X + 18.0f, RowY, Accent, SmallFont, 0.90f);
		RowY += 20.0f;
	};

	auto DrawKeyRow = [&](const FString& Key, const FString& Desc, const FLinearColor& Accent)
	{
		DrawKeycap(X + 18.0f, RowY, 64.0f, 21.0f, Key, Accent, 1.0f);
		DrawLeftText(Desc, X + 92.0f, RowY + 3.0f, CazaPalette::TextPrimary, SmallFont, 0.92f);
		RowY += 25.0f;
	};

	DrawSection(TEXT("MOVEMENT & MOBILITY"), CazaPalette::Cyan);
	DrawKeyRow(TEXT("WASD"),   TEXT("Move / Strafe"), CazaPalette::Cyan);
	DrawKeyRow(TEXT("SHIFT"),  TEXT("Sprint"), CazaPalette::Cyan);
	DrawKeyRow(TEXT("SPACE"),  TEXT("Jump"), CazaPalette::Cyan);
	DrawKeyRow(TEXT("CTRL/C"), TEXT("Tactical Slide (Can Shoot While Sliding!)"), CazaPalette::Cyan);
	DrawKeyRow(TEXT("Q"),      TEXT("Combat Dodge Roll"), CazaPalette::Cyan);
	DrawKeyRow(TEXT("B"),      TEXT("Vault / Mantle Hop"), CazaPalette::Cyan);
	DrawKeyRow(TEXT("X"),      TEXT("Melee Counter Strike"), CazaPalette::Cyan);

	RowY += 6.0f;
	DrawSection(TEXT("COMBAT & WEAPONS"), CazaPalette::Amber);
	DrawKeyRow(TEXT("E"),      TEXT("Equip Desk Weapon"), CazaPalette::Amber);
	DrawKeyRow(TEXT("LMB"),    TEXT("Fire Weapon"), CazaPalette::Amber);
	DrawKeyRow(TEXT("RMB"),    TEXT("Over-Shoulder Tactical Zoom Aim"), CazaPalette::Amber);
	DrawKeyRow(TEXT("R"),      TEXT("Reload Magazine (Works While Running!)"), CazaPalette::Amber);

	RowY += 6.0f;
	DrawSection(TEXT("SHOOTING RANGE & VIEW"), CazaPalette::Emerald);
	DrawKeyRow(TEXT("F"),      TEXT("Start 30s Moving Target Challenge"), CazaPalette::Emerald);
	DrawKeyRow(TEXT("G"),      TEXT("Cycle Target Distance (Close/Med/Far)"), CazaPalette::Emerald);
	DrawKeyRow(TEXT("V"),      TEXT("Toggle 3rd / 1st Person Camera"), CazaPalette::Emerald);
	DrawKeyRow(TEXT("K"),      TEXT("Toggle Controls Side Panel"), CazaPalette::Emerald);
	DrawKeyRow(TEXT("P / ESC"),TEXT("Pause, Save Game & Graphics Settings"), CazaPalette::Emerald);
}
