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
	void DrawFramedRect(float X, float Y, float W, float H, const FLinearColor& FillColor, const FLinearColor& BorderColor, float BorderThickness = 1.5f);
	void DrawCenteredText(const FString& Text, float CenterX, float CenterY, const FLinearColor& Color, UFont* Font, float Scale = 1.0f);
	void DrawLeftText(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale = 1.0f);

	void DrawCrosshairAndMarkers(AMercenaryCharacter* Merc);
	void DrawWeaponInteractPrompt(AMercenaryCharacter* Merc);
	void DrawWeaponAmmoPanel(AMercenaryCharacter* Merc);
	void DrawDroneStatusPanel(AMercenaryCharacter* Merc);
};
