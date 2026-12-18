// ============================================================================
// CazaSaveGame.h — Persistent Progress SaveGame & 5-Tier Graphics Manager
// Project: Caza el Cielo — Demo 2.7 Finito | Unreal Engine 5.8
//
// Provides:
//   1. UCazaSaveGame: Persists current Drone Difficulty Level, Streak, Total
//      Drones Downed, Player Health, Equipped Weapon/Ammo, and Timestamp.
//   2. UCazaSettingsSave: Persists selected 5-tier Graphics Quality preset
//      (Very Low / Low / Medium / High / Ultra), V-Sync, and FPS counter toggle.
//   3. FCazaGraphicsManager: Crash-safe runtime scaler combining UGameUserSettings
//      with null-checked, non-readonly UE5 console variables (Resolution Scale,
//      Texture Mip Bias & Streaming Pool, Nanite MaxPixelsPerEdge, Lumen GI &
//      Reflections, Virtual Shadow Maps, Volumetric Fog, AO, Bloom, View Dist).
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "WeaponTypes.h"
#include "CazaSaveGame.generated.h"

UENUM(BlueprintType)
enum class ECazaGraphicsQuality : uint8
{
	VeryLow = 0 UMETA(DisplayName = "Very Low"),
	Low     = 1 UMETA(DisplayName = "Low"),
	Medium  = 2 UMETA(DisplayName = "Medium"),
	High    = 3 UMETA(DisplayName = "High"),
	Ultra   = 4 UMETA(DisplayName = "Ultra")
};

UCLASS()
class MYPROJECT_API UCazaSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Category = "Progress")
	bool bHasSavedProgress = false;

	UPROPERTY(VisibleAnywhere, Category = "Progress")
	int32 DifficultyLevel = 0;

	UPROPERTY(VisibleAnywhere, Category = "Progress")
	int32 StreakDronesDowned = 0;

	UPROPERTY(VisibleAnywhere, Category = "Progress")
	int32 TotalDronesDowned = 0;

	UPROPERTY(VisibleAnywhere, Category = "Progress")
	float SavedHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, Category = "Progress")
	bool bHasEquippedWeapon = false;

	UPROPERTY(VisibleAnywhere, Category = "Progress")
	EWeaponPreset EquippedWeaponPreset = EWeaponPreset::AR4;

	UPROPERTY(VisibleAnywhere, Category = "Progress")
	int32 SavedAmmo = 30;

	UPROPERTY(VisibleAnywhere, Category = "Progress")
	FString SavedTimestamp;
};

UCLASS()
class MYPROJECT_API UCazaSettingsSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Category = "Graphics")
	ECazaGraphicsQuality GraphicsQuality = ECazaGraphicsQuality::High;

	UPROPERTY(VisibleAnywhere, Category = "Graphics")
	bool bVSyncEnabled = false;

	UPROPERTY(VisibleAnywhere, Category = "Graphics")
	bool bShowFPSCounter = true;
};

struct FCazaPresetInfo
{
	FString Label;
	FString Tagline;
	FString RenderScaleText;
	FString TextureText;
	FString NaniteText;
	FString LightingShadowText;
	FString PostAndViewText;
};

class MYPROJECT_API FCazaGraphicsManager
{
public:
	static const FString ProgressSlotName;
	static const FString SettingsSlotName;

	// Crash-safe 5-tier graphics applier (UGameUserSettings + guarded CVars)
	static void ApplyGraphicsPreset(ECazaGraphicsQuality Quality, bool bVSync);

	// Descriptive metadata for the Settings menu breakdown panel
	static FCazaPresetInfo GetPresetInfo(ECazaGraphicsQuality Quality);

	// Persistent Settings Save/Load
	static UCazaSettingsSave* LoadOrCreateSettings();
	static bool SaveSettings(ECazaGraphicsQuality Quality, bool bVSync, bool bShowFPS);

	// Persistent Gameplay Progress Save/Load
	static bool HasSavedProgress();
	static UCazaSaveGame* LoadProgress();
	static bool SaveProgress(
		int32 DifficultyLevel,
		int32 StreakDronesDowned,
		int32 TotalDronesDowned,
		float PlayerHealth,
		bool bHasWeapon,
		EWeaponPreset WeaponPreset,
		int32 CurrentAmmo);

private:
	static void SetSafeCVarInt(const TCHAR* Name, int32 Value);
	static void SetSafeCVarFloat(const TCHAR* Name, float Value);
};
