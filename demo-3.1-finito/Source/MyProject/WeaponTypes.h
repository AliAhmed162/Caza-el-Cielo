// ============================================================================
// WeaponTypes.h — Data-Driven Weapon Specification Catalog
// Project: Caza el Cielo ("Hunt the Sky")
//
// Central registry defining all 8 firearm presets (spanning Rifles, SMGs,
// Pistols, and Combat Shotgun). Each FWeaponSpec stores:
//   - Ballistics: magazine size, drone damage, pellets, fire rate, spread, recoil
//   - 3D Transforms: hand-socket equip offsets/rotations/scale & muzzle pivot
//   - Desk Display Transforms: per-mesh Pitch/Roll alignment so guns rest flat
//   - Asset Paths: Static/Skeletal meshes and Fire/Reload/Equip sound cues
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "WeaponTypes.generated.h"

/** High-level weapon class used to select reload animations and HUD labels. */
UENUM(BlueprintType)
enum class EWeaponCategory : uint8
{
	Rifle UMETA(DisplayName = "Rifle"),
	Pistol UMETA(DisplayName = "Pistol"),
	SMG UMETA(DisplayName = "SMG"),
	Shotgun UMETA(DisplayName = "Shotgun")
};

/** Enumerates every pickable firearm preset placed on the Shooting Range desk. */
UENUM(BlueprintType)
enum class EWeaponPreset : uint8
{
	AR4 UMETA(DisplayName = "AR4 Assault Rifle"),
	KA47 UMETA(DisplayName = "KA-47 Assault Rifle"),
	KA74U UMETA(DisplayName = "KA-74U Compact Carbine"),
	KAVal UMETA(DisplayName = "KA-Val Suppressed Rifle"),
	SMG11 UMETA(DisplayName = "SMG-11 Submachine Gun"),
	CompactPistol UMETA(DisplayName = "Compact .45 Pistol"),
	TacticalPistol UMETA(DisplayName = "Tactical Heavy Pistol"),
	CombatShotgun UMETA(DisplayName = "Combat Tactical Shotgun")
};

/** Complete configuration record describing one firearm's stats, transforms, and assets. */
USTRUCT(BlueprintType)
struct FWeaponSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWeaponPreset Preset = EWeaponPreset::AR4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName = TEXT("AR4 Assault Rifle");

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString CategoryLabel = TEXT("RIFLE · 3-SHOT DRONE");

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWeaponCategory Category = EWeaponCategory::Rifle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString StaticMeshPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SkeletalMeshPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxAmmo = 30;

	// Against 100 HP sky drones: Rifle=34 (3 shots), Pistol=100 (1 shot), SMG=25 (4 shots), Shotgun=6x22
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DroneDamage = 34.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PelletsPerShot = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FireInterval = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bAutomatic = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ReloadDuration = 1.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float HipSpreadDeg = 1.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ADSSpreadDeg = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RecoilPitch = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RecoilYaw = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ADSFOV = 52.0f;

	// Offset/rotation inside WeaponAnchor (anchored directly on Bandit's right palm hand_r, +X = aim forward!)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector EquipLocationOffset = FVector(6.0f, 0.0f, -2.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRotator EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector EquipScale = FVector(1.0f, 1.0f, 1.0f);

	// Muzzle distance forward along WeaponAnchor's +X axis
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector MuzzlePivotOffset = FVector(64.0f, 0.0f, 6.0f);

	// Resting flat on its side on top of a shooting range desk table!
	// For +Y long-axis meshes -> Roll around Y = Pitch 90 deg keeps barrel horizontal!
	// For +X long-axis meshes -> Roll around X = Roll 90 deg keeps barrel horizontal!
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRotator TableRotation = FRotator(90.0f, 0.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TableZLift = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString FireSoundPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ReloadSoundPath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString EquipSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_AR_Equip.SCue_AR_Equip");
};

class FWeaponCatalog
{
public:
	static FWeaponSpec GetSpec(EWeaponPreset Preset)
	{
		FWeaponSpec Spec;
		Spec.Preset = Preset;

		switch (Preset)
		{
		case EWeaponPreset::AR4:
			Spec.DisplayName = TEXT("AR4 Assault Rifle");
			Spec.CategoryLabel = TEXT("RIFLE · 3-SHOT DRONE");
			Spec.Category = EWeaponCategory::Rifle;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/AR4/SM_AR4.SM_AR4");
			Spec.MaxAmmo = 30;
			Spec.DroneDamage = 34.0f;
			Spec.FireInterval = 0.095f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 1.9f;
			Spec.HipSpreadDeg = 1.1f;
			Spec.ADSSpreadDeg = 0.16f;
			Spec.RecoilPitch = 0.48f;
			Spec.RecoilYaw = 0.16f;
			Spec.ADSFOV = 62.0f;
			// SM_AR4 long axis is +Y, thin axis is X (3.2cm) -> Pitch=0, Roll=0? Wait: around +Y is Pitch!
			// Pitch rotates X->Z, keeping Y horizontal! So Pitch=90 turns thin X vertical & Z flat on table!
			Spec.EquipLocationOffset = FVector(4.0f, 0.0f, -3.5f);
			Spec.EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(66.0f, 0.0f, 5.0f);
			Spec.TableRotation = FRotator(90.0f, 0.0f, 0.0f);
			Spec.TableZLift = 3.8f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle/SCue_Rifle.SCue_Rifle");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_AR_Reload.SCue_AR_Reload");
			break;

		case EWeaponPreset::KA47:
			Spec.DisplayName = TEXT("KA-47 Assault Rifle");
			Spec.CategoryLabel = TEXT("RIFLE · 3-SHOT DRONE");
			Spec.Category = EWeaponCategory::Rifle;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/Ka47/SM_KA47.SM_KA47");
			Spec.MaxAmmo = 30;
			Spec.DroneDamage = 34.0f;
			Spec.FireInterval = 0.105f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 2.0f;
			Spec.HipSpreadDeg = 1.3f;
			Spec.ADSSpreadDeg = 0.20f;
			Spec.RecoilPitch = 0.58f;
			Spec.RecoilYaw = 0.22f;
			Spec.ADSFOV = 63.0f;
			// SM_KA47 long axis is +Y, thin axis is X (3.3cm) -> Pitch=90 lays flat on table!
			Spec.EquipLocationOffset = FVector(3.0f, 0.0f, -2.5f);
			Spec.EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(66.0f, 0.0f, 4.0f);
			Spec.TableRotation = FRotator(90.0f, 0.0f, 0.0f);
			Spec.TableZLift = 4.0f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle2/SCue_Weapons_Rifle2_Noise-Interior-Close.SCue_Weapons_Rifle2_Noise-Interior-Close");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_AR_Reload.SCue_AR_Reload");
			break;

		case EWeaponPreset::KA74U:
			Spec.DisplayName = TEXT("KA-74U Compact Carbine");
			Spec.CategoryLabel = TEXT("RIFLE · 3-SHOT DRONE");
			Spec.Category = EWeaponCategory::Rifle;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/KA74U/SM_KA74U_X.SM_KA74U_X");
			Spec.MaxAmmo = 30;
			Spec.DroneDamage = 34.0f;
			Spec.FireInterval = 0.088f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 1.75f;
			Spec.HipSpreadDeg = 1.2f;
			Spec.ADSSpreadDeg = 0.20f;
			Spec.RecoilPitch = 0.46f;
			Spec.RecoilYaw = 0.18f;
			Spec.ADSFOV = 64.0f;
			// SM_KA74U_X long axis is +X, thin axis is Y (3.8cm) -> Roll=90 lays flat on table!
			Spec.EquipLocationOffset = FVector(4.0f, 0.0f, -2.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, 0.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(56.0f, 0.0f, 4.0f);
			Spec.TableRotation = FRotator(0.0f, 0.0f, 90.0f);
			Spec.TableZLift = 4.2f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_Weapons_Rifle_Noise-Exterior-Close_01.SCue_Weapons_Rifle_Noise-Exterior-Close_01");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle/SCue_Weapons_Rifle_ClipIn_01.SCue_Weapons_Rifle_ClipIn_01");
			break;

		case EWeaponPreset::KAVal:
			Spec.DisplayName = TEXT("KA-Val Suppressed Rifle");
			Spec.CategoryLabel = TEXT("RIFLE · 20 RDS · 3-SHOT DRONE");
			Spec.Category = EWeaponCategory::Rifle;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/KA_Val/SM_KA_Val_X.SM_KA_Val_X");
			Spec.MaxAmmo = 20;
			Spec.DroneDamage = 34.0f;
			Spec.FireInterval = 0.082f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 1.7f;
			Spec.HipSpreadDeg = 0.85f;
			Spec.ADSSpreadDeg = 0.12f;
			Spec.RecoilPitch = 0.38f;
			Spec.RecoilYaw = 0.14f;
			Spec.ADSFOV = 60.0f;
			// SM_KA_Val_X long axis is +X -> Roll=90 lays flat on table!
			Spec.EquipLocationOffset = FVector(4.0f, 0.0f, -2.5f);
			Spec.EquipRotationOffset = FRotator(0.0f, 0.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(72.0f, 0.0f, 5.0f);
			Spec.TableRotation = FRotator(0.0f, 0.0f, 90.0f);
			Spec.TableZLift = 4.0f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle/SCue_Rifle.SCue_Rifle");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle/SCue_Weapons_Rifle_ClipIn_01.SCue_Weapons_Rifle_ClipIn_01");
			break;

		case EWeaponPreset::SMG11:
			Spec.DisplayName = TEXT("SMG-11 Submachine Gun");
			Spec.CategoryLabel = TEXT("SMG · 25 RDS · 4-SHOT DRONE");
			Spec.Category = EWeaponCategory::SMG;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/SMG11/SM_SMG11_X.SM_SMG11_X");
			Spec.MaxAmmo = 25;
			Spec.DroneDamage = 25.0f;
			Spec.FireInterval = 0.068f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 1.55f;
			Spec.HipSpreadDeg = 1.7f;
			Spec.ADSSpreadDeg = 0.40f;
			Spec.RecoilPitch = 0.34f;
			Spec.RecoilYaw = 0.22f;
			Spec.ADSFOV = 66.0f;
			// SM_SMG11_X long axis is +X -> Roll=90 lays flat on table!
			Spec.EquipLocationOffset = FVector(6.0f, 0.0f, 2.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, 0.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(34.0f, 0.0f, 6.0f);
			Spec.TableRotation = FRotator(0.0f, 0.0f, 90.0f);
			Spec.TableZLift = 3.2f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle2/SCue_Weapons_Rifle2_Noise-Interior-Close.SCue_Weapons_Rifle2_Noise-Interior-Close");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Pistol/SCue_Weapons_Pistol_ClipIn_01.SCue_Weapons_Pistol_ClipIn_01");
			break;

		case EWeaponPreset::CompactPistol:
			Spec.DisplayName = TEXT("Compact .45 Pistol");
			Spec.CategoryLabel = TEXT("PISTOL · 7 RDS · 1-SHOT DRONE");
			Spec.Category = EWeaponCategory::Pistol;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/SMG11/SM_SMG11_Nostock_X.SM_SMG11_Nostock_X");
			Spec.MaxAmmo = 7;
			Spec.DroneDamage = 100.0f;
			Spec.FireInterval = 0.22f;
			Spec.bAutomatic = false;
			Spec.ReloadDuration = 1.35f;
			Spec.HipSpreadDeg = 0.65f;
			Spec.ADSSpreadDeg = 0.06f;
			Spec.RecoilPitch = 0.90f;
			Spec.RecoilYaw = 0.14f;
			Spec.ADSFOV = 66.0f;
			// SM_SMG11_Nostock_X long axis is +X -> Roll=90 lays flat on table!
			Spec.EquipLocationOffset = FVector(6.0f, 0.0f, 2.5f);
			Spec.EquipRotationOffset = FRotator(0.0f, 0.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(32.0f, 0.0f, 6.0f);
			Spec.TableRotation = FRotator(0.0f, 0.0f, 90.0f);
			Spec.TableZLift = 3.2f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_Weapons_Rifle_Noise-Exterior-Close_01.SCue_Weapons_Rifle_Noise-Exterior-Close_01");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Pistol/SCue_Weapons_Pistol_ClipIn_01.SCue_Weapons_Pistol_ClipIn_01");
			break;

		case EWeaponPreset::TacticalPistol:
			Spec.DisplayName = TEXT("Tactical Heavy Pistol");
			Spec.CategoryLabel = TEXT("PISTOL · 7 RDS · 1-SHOT DRONE");
			Spec.Category = EWeaponCategory::Pistol;
			Spec.SkeletalMeshPath = TEXT("/Game/Voyager/Demo/Meshes/Pistol/SK_TwinblastPistol.SK_TwinblastPistol");
			Spec.MaxAmmo = 7;
			Spec.DroneDamage = 100.0f;
			Spec.FireInterval = 0.24f;
			Spec.bAutomatic = false;
			Spec.ReloadDuration = 1.35f;
			Spec.HipSpreadDeg = 0.60f;
			Spec.ADSSpreadDeg = 0.05f;
			Spec.RecoilPitch = 0.95f;
			Spec.RecoilYaw = 0.12f;
			Spec.ADSFOV = 65.0f;
			// SK_TwinblastPistol long axis is +Y -> Pitch=90 lays flat on table!
			Spec.EquipLocationOffset = FVector(4.0f, 0.0f, -2.5f);
			Spec.EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);
			Spec.EquipScale = FVector(0.85f, 0.85f, 0.85f);
			Spec.MuzzlePivotOffset = FVector(34.0f, 0.0f, 6.0f);
			Spec.TableRotation = FRotator(90.0f, 0.0f, 0.0f);
			Spec.TableZLift = 4.6f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_Weapons_Rifle_Noise-Exterior-Close_01.SCue_Weapons_Rifle_Noise-Exterior-Close_01");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Pistol/SCue_Weapons_Pistol_ClipIn_01.SCue_Weapons_Pistol_ClipIn_01");
			break;

		case EWeaponPreset::CombatShotgun:
			Spec.DisplayName = TEXT("Combat Tactical Shotgun");
			Spec.CategoryLabel = TEXT("SHOTGUN · 6 RDS · 1-SHOT CLOSE");
			Spec.Category = EWeaponCategory::Shotgun;
			Spec.SkeletalMeshPath = TEXT("/Game/Voyager/Demo/Meshes/MurdockShotgun/SK_MurdockShotgun.SK_MurdockShotgun");
			Spec.MaxAmmo = 6;
			Spec.DroneDamage = 22.0f;
			Spec.PelletsPerShot = 6;
			Spec.FireInterval = 0.65f;
			Spec.bAutomatic = false;
			Spec.ReloadDuration = 2.25f;
			Spec.HipSpreadDeg = 3.6f;
			Spec.ADSSpreadDeg = 1.9f;
			Spec.RecoilPitch = 1.75f;
			Spec.RecoilYaw = 0.32f;
			Spec.ADSFOV = 66.0f;
			// SK_MurdockShotgun long axis is +Y -> Pitch=90 lays flat on table!
			Spec.EquipLocationOffset = FVector(2.0f, 0.0f, -3.5f);
			Spec.EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);
			Spec.EquipScale = FVector(0.88f, 0.88f, 0.88f);
			Spec.MuzzlePivotOffset = FVector(64.0f, 0.0f, 6.0f);
			Spec.TableRotation = FRotator(90.0f, 0.0f, 0.0f);
			Spec.TableZLift = 8.5f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Shotgun/SCue_Shotgun.SCue_Shotgun");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Shotgun/SCue_Weapons_Shotgun_ClipOut_01.SCue_Weapons_Shotgun_ClipOut_01");
			break;
		}

		return Spec;
	}
};
