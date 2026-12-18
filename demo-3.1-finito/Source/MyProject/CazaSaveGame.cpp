// ============================================================================
// CazaSaveGame.cpp — Save/Load Slots & Safe 5-Tier UE5 Graphics Preset Applier
// ============================================================================
#include "CazaSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"

const FString FCazaGraphicsManager::ProgressSlotName = TEXT("CazaElCieloProgress");
const FString FCazaGraphicsManager::SettingsSlotName = TEXT("CazaElCieloSettings");

void FCazaGraphicsManager::SetSafeCVarInt(const TCHAR* Name, int32 Value)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		if (!CVar->TestFlags(ECVF_ReadOnly))
		{
			CVar->Set(Value, ECVF_SetByGameSetting);
		}
	}
}

void FCazaGraphicsManager::SetSafeCVarFloat(const TCHAR* Name, float Value)
{
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
	{
		if (!CVar->TestFlags(ECVF_ReadOnly))
		{
			CVar->Set(Value, ECVF_SetByGameSetting);
		}
	}
}

// Applies one of 5 carefully tuned presets (Very Low .. Ultra) safely at runtime.
// Targets the highest GPU framerate levers: internal screen percentage, texture
// mip-map LOD bias & streaming pool, Nanite cluster pixel edge error, Lumen GI &
// reflections, virtual shadow map resolution bias, volumetric fog, AO & view dist.
void FCazaGraphicsManager::ApplyGraphicsPreset(ECazaGraphicsQuality Quality, bool bVSync)
{
	UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings();

	// Defaults initialized to High
	float ScreenPct = 100.0f;
	int32 SgViewDist = 2;
	int32 SgAA = 2;
	int32 SgShadow = 2;
	int32 SgGI = 2;
	int32 SgRefl = 2;
	int32 SgPost = 2;
	int32 SgTexture = 3;
	int32 SgEffects = 2;
	int32 SgFoliage = 2;
	int32 SgShading = 2;

	int32 PoolSizeMB = 2048;
	float MipBias = 0.0f;
	int32 Aniso = 8;
	float NaniteMaxPx = 1.0f;
	int32 LumenGI = 1;
	int32 LumenRefl = 1;
	float VsmBias = 0.0f;
	int32 ShadowRes = 2048;
	int32 VolFog = 1;
	int32 AO = 2;
	int32 Bloom = 4;
	int32 MotionBlur = 1;
	int32 DetailMode = 2;
	float ViewDistScale = 1.0f;

	switch (Quality)
	{
	case ECazaGraphicsQuality::VeryLow:
		// Maximum FPS mode: 50% render scale, heavy texture mip reduction, Lumen off, coarse Nanite clusters
		ScreenPct     = 50.0f;
		SgViewDist    = 0; SgAA = 0; SgShadow = 0; SgGI = 0; SgRefl = 0;
		SgPost        = 0; SgTexture = 0; SgEffects = 0; SgFoliage = 0; SgShading = 0;
		PoolSizeMB    = 256;
		MipBias       = 3.0f;
		Aniso         = 1;
		NaniteMaxPx   = 4.0f;
		LumenGI       = 0;
		LumenRefl     = 0;
		VsmBias       = 3.0f;
		ShadowRes     = 512;
		VolFog        = 0;
		AO            = 0;
		Bloom         = 0;
		MotionBlur    = 0;
		DetailMode    = 0;
		ViewDistScale = 0.45f;
		break;

	case ECazaGraphicsQuality::Low:
		// High FPS budget mode: 68% render scale, reduced textures, Lumen off, fast shadows
		ScreenPct     = 68.0f;
		SgViewDist    = 1; SgAA = 1; SgShadow = 1; SgGI = 0; SgRefl = 0;
		SgPost        = 0; SgTexture = 1; SgEffects = 1; SgFoliage = 0; SgShading = 1;
		PoolSizeMB    = 512;
		MipBias       = 2.0f;
		Aniso         = 2;
		NaniteMaxPx   = 2.5f;
		LumenGI       = 0;
		LumenRefl     = 0;
		VsmBias       = 2.0f;
		ShadowRes     = 1024;
		VolFog        = 0;
		AO            = 1;
		Bloom         = 1;
		MotionBlur    = 0;
		DetailMode    = 0;
		ViewDistScale = 0.65f;
		break;

	case ECazaGraphicsQuality::Medium:
		// Balanced 60 FPS mode: 85% render scale, crisp medium textures, Lumen GI on, reflections lite
		ScreenPct     = 85.0f;
		SgViewDist    = 1; SgAA = 2; SgShadow = 1; SgGI = 1; SgRefl = 1;
		SgPost        = 1; SgTexture = 2; SgEffects = 1; SgFoliage = 1; SgShading = 1;
		PoolSizeMB    = 1024;
		MipBias       = 1.0f;
		Aniso         = 4;
		NaniteMaxPx   = 1.5f;
		LumenGI       = 1;
		LumenRefl     = 0;
		VsmBias       = 1.0f;
		ShadowRes     = 1536;
		VolFog        = 1;
		AO            = 2;
		Bloom         = 3;
		MotionBlur    = 0;
		DetailMode    = 1;
		ViewDistScale = 0.85f;
		break;

	case ECazaGraphicsQuality::High:
		// Full native 100% resolution, full-res textures, Lumen GI + Reflections, standard Nanite
		ScreenPct     = 100.0f;
		SgViewDist    = 2; SgAA = 3; SgShadow = 2; SgGI = 2; SgRefl = 2;
		SgPost        = 2; SgTexture = 3; SgEffects = 2; SgFoliage = 2; SgShading = 2;
		PoolSizeMB    = 2048;
		MipBias       = 0.0f;
		Aniso         = 8;
		NaniteMaxPx   = 1.0f;
		LumenGI       = 1;
		LumenRefl     = 1;
		VsmBias       = 0.0f;
		ShadowRes     = 2048;
		VolFog        = 1;
		AO            = 3;
		Bloom         = 4;
		MotionBlur    = 2;
		DetailMode    = 2;
		ViewDistScale = 1.0f;
		break;

	case ECazaGraphicsQuality::Ultra:
		// Cinematic max detail: 100% scale, -0.5 sharp texture bias, 4GB pool, 0.5px Nanite clusters, max shadows
		ScreenPct     = 100.0f;
		SgViewDist    = 3; SgAA = 4; SgShadow = 3; SgGI = 3; SgRefl = 3;
		SgPost        = 3; SgTexture = 4; SgEffects = 3; SgFoliage = 3; SgShading = 3;
		PoolSizeMB    = 4096;
		MipBias       = -0.5f;
		Aniso         = 16;
		NaniteMaxPx   = 0.5f;
		LumenGI       = 1;
		LumenRefl     = 1;
		VsmBias       = -0.5f;
		ShadowRes     = 4096;
		VolFog        = 1;
		AO            = 3;
		Bloom         = 5;
		MotionBlur    = 3;
		DetailMode    = 2;
		ViewDistScale = 1.25f;
		break;
	}

	// 1. Apply Unreal's official scalability groups safely via UGameUserSettings
	if (UserSettings)
	{
		UserSettings->SetViewDistanceQuality(SgViewDist);
		UserSettings->SetAntiAliasingQuality(SgAA);
		UserSettings->SetShadowQuality(SgShadow);
		UserSettings->SetGlobalIlluminationQuality(SgGI);
		UserSettings->SetReflectionQuality(SgRefl);
		UserSettings->SetPostProcessingQuality(SgPost);
		UserSettings->SetTextureQuality(SgTexture);
		UserSettings->SetVisualEffectQuality(SgEffects);
		UserSettings->SetFoliageQuality(SgFoliage);
		UserSettings->SetShadingQuality(SgShading);
		UserSettings->SetResolutionScaleValueEx(ScreenPct);
		UserSettings->SetVSyncEnabled(bVSync);

		// Apply non-resolution scalability settings safely without forcing desktop mode switches
		UserSettings->ApplyNonResolutionSettings();
		UserSettings->SaveSettings();
	}

	// 2. Apply runtime-safe console variables (every CVar is null-checked & read-only guarded)
	SetSafeCVarFloat(TEXT("r.ScreenPercentage"), ScreenPct);
	SetSafeCVarInt(TEXT("r.Streaming.PoolSize"), PoolSizeMB);
	SetSafeCVarFloat(TEXT("r.MipMapLODBias"), MipBias);
	SetSafeCVarInt(TEXT("r.MaxAnisotropy"), Aniso);
	SetSafeCVarFloat(TEXT("r.Nanite.MaxPixelsPerEdge"), NaniteMaxPx);
	SetSafeCVarInt(TEXT("r.Lumen.DiffuseIndirect.Allow"), LumenGI);
	SetSafeCVarInt(TEXT("r.Lumen.Reflections.Allow"), LumenRefl);
	SetSafeCVarFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), VsmBias);
	SetSafeCVarFloat(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"), VsmBias);
	SetSafeCVarInt(TEXT("r.Shadow.MaxResolution"), ShadowRes);
	SetSafeCVarInt(TEXT("r.VolumetricFog"), VolFog);
	SetSafeCVarInt(TEXT("r.AmbientOcclusionLevels"), AO);
	SetSafeCVarInt(TEXT("r.BloomQuality"), Bloom);
	SetSafeCVarInt(TEXT("r.MotionBlurQuality"), MotionBlur);
	SetSafeCVarInt(TEXT("r.DetailMode"), DetailMode);
	SetSafeCVarFloat(TEXT("r.ViewDistanceScale"), ViewDistScale);
}

FCazaPresetInfo FCazaGraphicsManager::GetPresetInfo(ECazaGraphicsQuality Quality)
{
	FCazaPresetInfo Info;
	switch (Quality)
	{
	case ECazaGraphicsQuality::VeryLow:
		Info.Label              = TEXT("VERY LOW");
		Info.Tagline            = TEXT("Maximum FPS Mode — Aggressive texture & render scaling for low-end GPUs");
		Info.RenderScaleText    = TEXT("50% Internal Scale");
		Info.TextureText        = TEXT("Mip Bias +3  |  256 MB Pool  |  1x Aniso");
		Info.NaniteText         = TEXT("Enabled  |  4.0 px Cluster LOD (Fastest)");
		Info.LightingShadowText = TEXT("Lumen OFF  |  512p Lite Shadows");
		Info.PostAndViewText    = TEXT("View 0.45x  |  No Fog / AO / Bloom");
		break;

	case ECazaGraphicsQuality::Low:
		Info.Label              = TEXT("LOW");
		Info.Tagline            = TEXT("High Framerate Mode — Lightweight lighting with clean readability");
		Info.RenderScaleText    = TEXT("68% Internal Scale");
		Info.TextureText        = TEXT("Mip Bias +2  |  512 MB Pool  |  2x Aniso");
		Info.NaniteText         = TEXT("Enabled  |  2.5 px Cluster LOD (Fast)");
		Info.LightingShadowText = TEXT("Lumen OFF  |  1024p Shadows");
		Info.PostAndViewText    = TEXT("View 0.65x  |  Basic AO & Bloom");
		break;

	case ECazaGraphicsQuality::Medium:
		Info.Label              = TEXT("MEDIUM");
		Info.Tagline            = TEXT("Balanced Mode — Smooth 60 FPS with Lumen GI & crisp textures");
		Info.RenderScaleText    = TEXT("85% Internal Scale");
		Info.TextureText        = TEXT("Mip Bias +1  |  1024 MB Pool  |  4x Aniso");
		Info.NaniteText         = TEXT("Enabled  |  1.5 px Cluster LOD (Balanced)");
		Info.LightingShadowText = TEXT("Lumen GI ON  |  1536p VSM Shadows");
		Info.PostAndViewText    = TEXT("View 0.85x  |  Volumetric Fog & Med AO");
		break;

	case ECazaGraphicsQuality::High:
		Info.Label              = TEXT("HIGH");
		Info.Tagline            = TEXT("Native Sharp Mode — Full 100% resolution, Lumen GI & Reflections");
		Info.RenderScaleText    = TEXT("100% Native Scale");
		Info.TextureText        = TEXT("Mip Bias 0  |  2048 MB Pool  |  8x Aniso");
		Info.NaniteText         = TEXT("Enabled  |  1.0 px Cluster LOD (Sharp)");
		Info.LightingShadowText = TEXT("Lumen GI + Refl  |  2048p VSM Shadows");
		Info.PostAndViewText    = TEXT("View 1.00x  |  Full Fog, AO & Bloom");
		break;

	case ECazaGraphicsQuality::Ultra:
		Info.Label              = TEXT("ULTRA");
		Info.Tagline            = TEXT("Cinematic Max Mode — Ultra-dense Nanite, crisp -0.5 mips & 4K shadows");
		Info.RenderScaleText    = TEXT("100% Native Max");
		Info.TextureText        = TEXT("Mip Bias -0.5  |  4096 MB Pool  |  16x Aniso");
		Info.NaniteText         = TEXT("Enabled  |  0.5 px Cluster LOD (Ultra)");
		Info.LightingShadowText = TEXT("Full Lumen Epic  |  4096p VSM Shadows");
		Info.PostAndViewText    = TEXT("View 1.25x  |  Cinematic Fog, AO & Bloom");
		break;
	}
	return Info;
}

UCazaSettingsSave* FCazaGraphicsManager::LoadOrCreateSettings()
{
	if (UGameplayStatics::DoesSaveGameExist(SettingsSlotName, 0))
	{
		if (UCazaSettingsSave* Loaded = Cast<UCazaSettingsSave>(UGameplayStatics::LoadGameFromSlot(SettingsSlotName, 0)))
		{
			return Loaded;
		}
	}
	return Cast<UCazaSettingsSave>(UGameplayStatics::CreateSaveGameObject(UCazaSettingsSave::StaticClass()));
}

bool FCazaGraphicsManager::SaveSettings(ECazaGraphicsQuality Quality, bool bVSync, bool bShowFPS)
{
	UCazaSettingsSave* Obj = Cast<UCazaSettingsSave>(UGameplayStatics::CreateSaveGameObject(UCazaSettingsSave::StaticClass()));
	if (!Obj) return false;

	Obj->GraphicsQuality = Quality;
	Obj->bVSyncEnabled = bVSync;
	Obj->bShowFPSCounter = bShowFPS;
	return UGameplayStatics::SaveGameToSlot(Obj, SettingsSlotName, 0);
}

bool FCazaGraphicsManager::HasSavedProgress()
{
	if (!UGameplayStatics::DoesSaveGameExist(ProgressSlotName, 0))
	{
		return false;
	}
	UCazaSaveGame* Save = LoadProgress();
	return Save && Save->bHasSavedProgress;
}

UCazaSaveGame* FCazaGraphicsManager::LoadProgress()
{
	if (!UGameplayStatics::DoesSaveGameExist(ProgressSlotName, 0))
	{
		return nullptr;
	}
	return Cast<UCazaSaveGame>(UGameplayStatics::LoadGameFromSlot(ProgressSlotName, 0));
}

bool FCazaGraphicsManager::SaveProgress(
	int32 DifficultyLevel,
	int32 StreakDronesDowned,
	int32 TotalDronesDowned,
	float PlayerHealth,
	bool bHasWeapon,
	EWeaponPreset WeaponPreset,
	int32 CurrentAmmo)
{
	UCazaSaveGame* Obj = Cast<UCazaSaveGame>(UGameplayStatics::CreateSaveGameObject(UCazaSaveGame::StaticClass()));
	if (!Obj) return false;

	Obj->bHasSavedProgress    = true;
	Obj->DifficultyLevel      = FMath::Max(0, DifficultyLevel);
	Obj->StreakDronesDowned   = FMath::Max(0, StreakDronesDowned);
	Obj->TotalDronesDowned    = FMath::Max(0, TotalDronesDowned);
	Obj->SavedHealth          = FMath::Clamp(PlayerHealth, 10.0f, 100.0f);
	Obj->bHasEquippedWeapon   = bHasWeapon;
	Obj->EquippedWeaponPreset = WeaponPreset;
	Obj->SavedAmmo            = FMath::Max(0, CurrentAmmo);
	Obj->SavedTimestamp       = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M"));

	return UGameplayStatics::SaveGameToSlot(Obj, ProgressSlotName, 0);
}
