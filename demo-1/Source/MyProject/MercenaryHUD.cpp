#include "MercenaryHUD.h"
#include "MercenaryCharacter.h"
#include "WeaponPickupActor.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "GameFramework/PlayerController.h"

void AMercenaryHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	AMercenaryCharacter* Merc = Cast<AMercenaryCharacter>(GetOwningPawn());
	if (!Merc) return;

	DrawCrosshairAndMarkers(Merc);
	DrawWeaponInteractPrompt(Merc);
	DrawWeaponAmmoPanel(Merc);
	DrawDroneStatusPanel(Merc);
}

void AMercenaryHUD::DrawFramedRect(float X, float Y, float W, float H, const FLinearColor& FillColor, const FLinearColor& BorderColor, float BorderThickness)
{
	DrawRect(FillColor, X, Y, W, H);
	if (BorderThickness > 0.0f)
	{
		DrawRect(BorderColor, X, Y, W, BorderThickness); // Top
		DrawRect(BorderColor, X, Y + H - BorderThickness, W, BorderThickness); // Bottom
		DrawRect(BorderColor, X, Y, BorderThickness, H); // Left
		DrawRect(BorderColor, X + W - BorderThickness, Y, BorderThickness, H); // Right
	}
}

void AMercenaryHUD::DrawCenteredText(const FString& Text, float CenterX, float CenterY, const FLinearColor& Color, UFont* Font, float Scale)
{
	if (!Font) return;
	float TextW = 0.0f, TextH = 0.0f;
	GetTextSize(Text, TextW, TextH, Font, Scale);

	FCanvasTextItem ShadowItem(FVector2D(CenterX - TextW * 0.5f + 1.5f, CenterY - TextH * 0.5f + 1.5f), FText::FromString(Text), Font, FLinearColor(0.0f, 0.0f, 0.0f, Color.A * 0.85f));
	ShadowItem.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(ShadowItem);

	FCanvasTextItem Item(FVector2D(CenterX - TextW * 0.5f, CenterY - TextH * 0.5f), FText::FromString(Text), Font, Color);
	Item.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(Item);
}

void AMercenaryHUD::DrawLeftText(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale)
{
	if (!Font) return;

	FCanvasTextItem ShadowItem(FVector2D(X + 1.5f, Y + 1.5f), FText::FromString(Text), Font, FLinearColor(0.0f, 0.0f, 0.0f, Color.A * 0.85f));
	ShadowItem.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(ShadowItem);

	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), Font, Color);
	Item.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(Item);
}

void AMercenaryHUD::DrawCrosshairAndMarkers(AMercenaryCharacter* Merc)
{
	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.5f;
	const float Gap = Merc->GetCrosshairSpreadPx();
	const float LineLen = Merc->IsAiming() ? 9.0f : 12.0f;
	const float Thick = 2.0f;

	const FLinearColor Shadow(0.0f, 0.0f, 0.0f, 0.72f);
	const FLinearColor CrossColor = Merc->IsAiming()
		? FLinearColor(1.0f, 0.82f, 0.30f, 0.95f)
		: FLinearColor(0.96f, 0.98f, 1.0f, 0.90f);

	// Center dot
	DrawRect(Shadow, CX - 2.0f, CY - 2.0f, 5.0f, 5.0f);
	DrawRect(CrossColor, CX - 1.5f, CY - 1.5f, 3.0f, 3.0f);

	if (Merc->HasWeaponEquipped())
	{
		// Top, Bottom, Left, Right crosshair bars with crisp outline
		DrawRect(Shadow, CX - Thick * 0.5f - 1.0f, CY - Gap - LineLen - 1.0f, Thick + 2.0f, LineLen + 2.0f);
		DrawRect(CrossColor, CX - Thick * 0.5f, CY - Gap - LineLen, Thick, LineLen);

		DrawRect(Shadow, CX - Thick * 0.5f - 1.0f, CY + Gap - 1.0f, Thick + 2.0f, LineLen + 2.0f);
		DrawRect(CrossColor, CX - Thick * 0.5f, CY + Gap, Thick, LineLen);

		DrawRect(Shadow, CX - Gap - LineLen - 1.0f, CY - Thick * 0.5f - 1.0f, LineLen + 2.0f, Thick + 2.0f);
		DrawRect(CrossColor, CX - Gap - LineLen, CY - Thick * 0.5f, LineLen, Thick);

		DrawRect(Shadow, CX + Gap - 1.0f, CY - Thick * 0.5f - 1.0f, LineLen + 2.0f, Thick + 2.0f);
		DrawRect(CrossColor, CX + Gap, CY - Thick * 0.5f, LineLen, Thick);
	}

	// Hitmarker / Killmarker
	const float KillAlpha = Merc->GetKillMarkerAlpha();
	const float HitAlpha = FMath::Max(Merc->GetHitMarkerAlpha(), KillAlpha);
	if (HitAlpha > 0.01f)
	{
		const FLinearColor MarkColor = (KillAlpha > 0.01f)
			? FLinearColor(1.0f, 0.22f, 0.16f, HitAlpha)
			: FLinearColor(1.0f, 0.95f, 0.85f, HitAlpha);
		const float Inner = 6.0f;
		const float Outer = (KillAlpha > 0.01f) ? 18.0f : 14.0f;
		const float MarkThick = (KillAlpha > 0.01f) ? 3.0f : 2.2f;

		DrawLine(CX - Outer, CY - Outer, CX - Inner, CY - Inner, MarkColor, MarkThick);
		DrawLine(CX + Outer, CY - Outer, CX + Inner, CY - Inner, MarkColor, MarkThick);
		DrawLine(CX - Outer, CY + Outer, CX - Inner, CY + Inner, MarkColor, MarkThick);
		DrawLine(CX + Outer, CY + Outer, CX + Inner, CY + Inner, MarkColor, MarkThick);
	}

	// Drone Down Toast notification above crosshair
	const float ToastAlpha = Merc->GetKillToastAlpha();
	if (ToastAlpha > 0.01f)
	{
		UFont* Font = GEngine->GetMediumFont();
		const float PillW = 290.0f;
		const float PillH = 32.0f;
		const float PillX = CX - PillW * 0.5f;
		const float PillY = CY - 92.0f;

		DrawFramedRect(
			PillX, PillY, PillW, PillH,
			FLinearColor(0.08f, 0.04f, 0.04f, 0.82f * ToastAlpha),
			FLinearColor(1.0f, 0.32f, 0.18f, 0.95f * ToastAlpha),
			1.5f);

		DrawCenteredText(
			TEXT("DRONE DOWN  |  RESPAWNING NEW DRONE"),
			CX, PillY + PillH * 0.5f,
			FLinearColor(1.0f, 0.86f, 0.72f, ToastAlpha),
			Font, 1.0f);
	}
}

void AMercenaryHUD::DrawWeaponInteractPrompt(AMercenaryCharacter* Merc)
{
	AWeaponPickupActor* Pickup = Merc->GetFocusedPickup();
	if (!Pickup) return;

	const FWeaponSpec Spec = Pickup->GetWeaponSpec();
	UFont* TitleFont = GEngine->GetLargeFont();
	UFont* SubFont = GEngine->GetSmallFont();

	// Project gun world position to screen, cleanly clamped so it always looks sharp and readable
	FVector2D ScreenPos(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.62f);
	if (APlayerController* PC = GetOwningPlayerController())
	{
		FVector2D Projected;
		if (PC->ProjectWorldLocationToScreen(Pickup->GetPromptWorldLocation(), Projected, true))
		{
			ScreenPos.X = FMath::Clamp(Projected.X, 180.0f, Canvas->ClipX - 180.0f);
			ScreenPos.Y = FMath::Clamp(Projected.Y - 40.0f, 110.0f, Canvas->ClipY - 170.0f);
		}
	}

	const float CardW = 310.0f;
	const float CardH = 68.0f;
	const float CardX = ScreenPos.X - CardW * 0.5f;
	const float CardY = ScreenPos.Y - CardH * 0.5f;

	// Sleek frosted dark tactical card with warm steampunk-amber accent border
	DrawFramedRect(
		CardX, CardY, CardW, CardH,
		FLinearColor(0.05f, 0.07f, 0.10f, 0.88f),
		FLinearColor(0.96f, 0.66f, 0.18f, 0.92f),
		1.5f);

	// Left side: crisp [ E ] keycap box
	const float KeySize = 44.0f;
	const float KeyX = CardX + 12.0f;
	const float KeyY = CardY + (CardH - KeySize) * 0.5f;

	DrawFramedRect(
		KeyX, KeyY, KeySize, KeySize,
		FLinearColor(0.96f, 0.66f, 0.18f, 0.22f),
		FLinearColor(1.0f, 0.78f, 0.30f, 1.0f),
		2.0f);

	DrawCenteredText(TEXT("E"), KeyX + KeySize * 0.5f, KeyY + KeySize * 0.5f, FLinearColor(1.0f, 0.95f, 0.80f, 1.0f), TitleFont, 1.45f);

	// Right side: weapon title + category/ammo info
	const float TextX = KeyX + KeySize + 14.0f;
	DrawLeftText(Spec.DisplayName, TextX, CardY + 12.0f, FLinearColor(0.98f, 0.98f, 1.0f, 1.0f), TitleFont, 1.02f);

	const FString MetaLine = FString::Printf(TEXT("%s  |  %d RDS"), *Spec.CategoryLabel, Spec.MaxAmmo);
	DrawLeftText(MetaLine, TextX, CardY + 38.0f, FLinearColor(0.96f, 0.74f, 0.32f, 0.95f), SubFont, 1.0f);
}

void AMercenaryHUD::DrawWeaponAmmoPanel(AMercenaryCharacter* Merc)
{
	UFont* LargeFont = GEngine->GetLargeFont();
	UFont* MedFont = GEngine->GetMediumFont();
	UFont* SmallFont = GEngine->GetSmallFont();

	const float Margin = 28.0f;
	const float PanelW = 320.0f;
	const float PanelH = Merc->HasWeaponEquipped() ? 116.0f : 72.0f;
	const float X = Canvas->ClipX - PanelW - Margin;
	const float Y = Canvas->ClipY - PanelH - Margin;

	DrawFramedRect(
		X, Y, PanelW, PanelH,
		FLinearColor(0.05f, 0.07f, 0.10f, 0.84f),
		FLinearColor(0.85f, 0.62f, 0.24f, 0.70f),
		1.5f);

	if (!Merc->HasWeaponEquipped())
	{
		DrawLeftText(TEXT("UNARMED"), X + 16.0f, Y + 12.0f, FLinearColor(0.96f, 0.74f, 0.32f, 1.0f), MedFont, 1.05f);
		DrawLeftText(TEXT("Walk near a weapon on the desk & press [ E ]"), X + 16.0f, Y + 40.0f, FLinearColor(0.82f, 0.86f, 0.92f, 0.95f), SmallFont, 1.0f);
		return;
	}

	const FWeaponSpec& Spec = Merc->GetEquippedSpec();
	const int32 CurAmmo = Merc->GetCurrentAmmo();

	// Weapon name & category
	DrawLeftText(Spec.DisplayName, X + 16.0f, Y + 12.0f, FLinearColor(0.98f, 0.98f, 1.0f, 1.0f), MedFont, 1.1f);
	DrawLeftText(Spec.CategoryLabel, X + 16.0f, Y + 34.0f, FLinearColor(0.94f, 0.70f, 0.28f, 0.92f), SmallFont, 0.95f);

	// Ammo readout or Reload bar
	if (Merc->IsReloading())
	{
		const float BarX = X + 16.0f;
		const float BarY = Y + 58.0f;
		const float BarW = PanelW - 32.0f;
		const float BarH = 20.0f;
		const float Prog = Merc->GetReloadProgress();

		DrawFramedRect(BarX, BarY, BarW, BarH, FLinearColor(0.12f, 0.14f, 0.18f, 0.95f), FLinearColor(0.96f, 0.68f, 0.20f, 0.9f), 1.0f);
		DrawRect(FLinearColor(0.96f, 0.68f, 0.20f, 0.92f), BarX + 2.0f, BarY + 2.0f, (BarW - 4.0f) * Prog, BarH - 4.0f);
		DrawCenteredText(TEXT("RELOADING..."), BarX + BarW * 0.5f, BarY + BarH * 0.5f, FLinearColor(1.0f, 1.0f, 1.0f, 1.0f), SmallFont, 1.0f);
	}
	else
	{
		const float AmmoRatio = Spec.MaxAmmo > 0 ? (float)CurAmmo / (float)Spec.MaxAmmo : 0.0f;
		const FLinearColor AmmoColor = (CurAmmo == 0)
			? FLinearColor(1.0f, 0.26f, 0.22f, 1.0f)
			: (AmmoRatio <= 0.25f ? FLinearColor(1.0f, 0.68f, 0.18f, 1.0f) : FLinearColor(0.98f, 0.99f, 1.0f, 1.0f));

		const FString AmmoStr = FString::Printf(TEXT("%02d"), CurAmmo);
		const FString MaxStr = FString::Printf(TEXT("/ %02d"), Spec.MaxAmmo);

		DrawLeftText(AmmoStr, X + 16.0f, Y + 52.0f, AmmoColor, LargeFont, 1.65f);
		DrawLeftText(MaxStr, X + 74.0f, Y + 60.0f, FLinearColor(0.65f, 0.70f, 0.78f, 0.95f), MedFont, 1.15f);

		const FString ModeStr = Spec.bAutomatic ? TEXT("AUTO") : TEXT("SEMI");
		DrawLeftText(ModeStr, X + PanelW - 64.0f, Y + 62.0f, FLinearColor(0.55f, 0.85f, 0.98f, 0.9f), SmallFont, 1.05f);
	}

	// Compact controls strip
	DrawLeftText(TEXT("[LMB] Fire   [RMB] Aim   [R] Reload   [E] Swap   [V] View"), X + 14.0f, Y + PanelH - 22.0f, FLinearColor(0.72f, 0.76f, 0.82f, 0.85f), SmallFont, 0.88f);
}

void AMercenaryHUD::DrawDroneStatusPanel(AMercenaryCharacter* Merc)
{
	UFont* MedFont = GEngine->GetMediumFont();
	UFont* SmallFont = GEngine->GetSmallFont();

	const float Margin = 28.0f;
	const float PanelW = 250.0f;
	const float PanelH = 74.0f;
	const float X = Canvas->ClipX - PanelW - Margin;
	const float Y = Margin;

	DrawFramedRect(
		X, Y, PanelW, PanelH,
		FLinearColor(0.05f, 0.07f, 0.10f, 0.82f),
		FLinearColor(0.20f, 0.78f, 0.95f, 0.75f),
		1.5f);

	// Live status indicator dot
	DrawRect(FLinearColor(0.18f, 0.90f, 1.0f, 1.0f), X + 14.0f, Y + 17.0f, 8.0f, 8.0f);

	const int32 ActiveCount = Merc->GetActiveSkyDroneCount();
	const int32 DownedCount = Merc->GetTotalDronesDowned();

	const FString ActiveLine = FString::Printf(TEXT("SKY DRONES:  %d / 15"), ActiveCount);
	const FString DownedLine = FString::Printf(TEXT("DRONES DOWNED:  %d  (ENDLESS)"), DownedCount);

	DrawLeftText(ActiveLine, X + 30.0f, Y + 12.0f, FLinearColor(0.95f, 0.98f, 1.0f, 1.0f), MedFont, 1.05f);
	DrawLeftText(DownedLine, X + 16.0f, Y + 42.0f, FLinearColor(0.96f, 0.72f, 0.28f, 0.95f), SmallFont, 0.98f);
}
