// ============================================================================
// MercenaryHUD.h — Procedural Canvas Tactical HUD Renderer (Demo 2)
// Project: Caza el Cielo ("Hunt the Sky")
//
// Renders a frosted-glass Futuristic UI (FUI) directly via Unreal's UCanvas:
//   - Dynamic expanding crosshair, hitmarkers, headshot & drone-down toasts
//   - 3D-to-2D projected floating [ E ] desk weapon pickup prompt
//   - Shooting Range [ F ] / [ G ] prompts, 30s countdown & 10s results summary
//   - Bottom-left Health & Safe-Zone panel & bottom-right Weapon/Ammo card
//   - Top-right Sky Drone counter & [ K ] toggleable controls guide
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MercenaryHUD.generated.h"

class AMercenaryCharacter;

UCLASS()
class MYPROJECT_API AMercenaryHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawModernPanel(float X, float Y, float W, float H, const FLinearColor& FillColor, const FLinearColor& AccentColor, float Alpha = 1.0f);
	void DrawKeycap(float X, float Y, float W, float H, const FString& KeyText, const FLinearColor& AccentColor, float Alpha = 1.0f);
	void DrawCenteredText(const FString& Text, float CenterX, float CenterY, const FLinearColor& Color, UFont* Font, float Scale = 1.0f);
	void DrawLeftText(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale = 1.0f);
	void DrawRightText(const FString& Text, float RightX, float Y, const FLinearColor& Color, UFont* Font, float Scale = 1.0f);

	void DrawDamageVignette(AMercenaryCharacter* Merc);
	void DrawCrosshairAndMarkers(AMercenaryCharacter* Merc);
	void DrawTopCenterAlertsAndTimer(AMercenaryCharacter* Merc);
	void DrawTopLeftFPSPill(AMercenaryCharacter* Merc);
	void DrawWeaponAndRangePrompts(AMercenaryCharacter* Merc);
	void DrawHealthAndZonePanel(AMercenaryCharacter* Merc);
	void DrawWeaponAmmoPanel(AMercenaryCharacter* Merc);
	void DrawTopRightDroneAndResultsPanels(AMercenaryCharacter* Merc);
	void DrawControlsSideOverlay(AMercenaryCharacter* Merc);
};
