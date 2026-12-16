#pragma once

#include "CoreMinimal.h"
#include "WeaponTypes.generated.h"

UENUM(BlueprintType)
enum class EWeaponCategory : uint8
{
	Rifle UMETA(DisplayName = "Rifle"),
	Pistol UMETA(DisplayName = "Pistol"),
	SMG UMETA(DisplayName = "SMG"),
	Shotgun UMETA(DisplayName = "Shotgun")
};

UENUM(BlueprintType)
enum class EWeaponPreset : uint8
{
	AR4 UMETA(DisplayName = "AR4 Assault Rifle"),
	KA47 UMETA(DisplayName = "KA-47 Assault Rifle"),
	KA74U UMETA(DisplayName = "KA-74U Compact Carbine"),
	KAVal UMETA(DisplayName = "KA-Val Suppressed Rifle"),
	SMG11 UMETA(DisplayName = "SMG-11 Submachine Gun"),
	CompactPistol UMETA(DisplayName = "Compact .45 Pistol (SMG11-P)"),
	TacticalPistol UMETA(DisplayName = "Tactical Heavy Pistol"),
	CombatShotgun UMETA(DisplayName = "Combat Tactical Shotgun")
};

USTRUCT(BlueprintType)
struct FWeaponSpec
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWeaponPreset Preset = EWeaponPreset::AR4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName = TEXT("AR4 Assault Rifle");

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString CategoryLabel = TEXT("RIFLE");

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
	float HipSpreadDeg = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ADSSpreadDeg = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RecoilPitch = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RecoilYaw = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ADSFOV = 54.0f;

	// Offset/rotation inside the character's weapon pivot (so barrel always points along +X forward!)
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector EquipLocationOffset = FVector(12.0f, 0.0f, -4.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRotator EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector EquipScale = FVector(1.0f, 1.0f, 1.0f);

	// Muzzle distance forward along the weapon pivot's +X axis
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector MuzzlePivotOffset = FVector(65.0f, 0.0f, 8.0f);

	// Lying flat on a shooting range table
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FRotator TableRotation = FRotator(0.0f, 0.0f, 90.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TableZLift = 4.5f;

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
			Spec.DroneDamage = 34.0f; // 3 shots -> 102 >= 100 HP
			Spec.FireInterval = 0.095f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 1.9f;
			Spec.HipSpreadDeg = 1.1f;
			Spec.ADSSpreadDeg = 0.18f;
			Spec.RecoilPitch = 0.50f;
			Spec.RecoilYaw = 0.18f;
			Spec.ADSFOV = 52.0f;
			// SM_AR4 long axis is +Y -> rotate Yaw -90 to point along +X
			Spec.EquipLocationOffset = FVector(8.0f, 0.0f, -6.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(68.0f, 0.0f, 5.0f);
			Spec.TableRotation = FRotator(0.0f, 0.0f, 90.0f);
			Spec.TableZLift = 4.0f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle/SCue_Rifle.SCue_Rifle");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_AR_Reload.SCue_AR_Reload");
			break;

		case EWeaponPreset::KA47:
			Spec.DisplayName = TEXT("KA-47 Assault Rifle");
			Spec.CategoryLabel = TEXT("RIFLE · 3-SHOT DRONE");
			Spec.Category = EWeaponCategory::Rifle;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/Ka47/SM_KA47.SM_KA47");
			Spec.MaxAmmo = 30;
			Spec.DroneDamage = 34.0f; // 3 shots
			Spec.FireInterval = 0.105f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 2.0f;
			Spec.HipSpreadDeg = 1.35f;
			Spec.ADSSpreadDeg = 0.22f;
			Spec.RecoilPitch = 0.62f;
			Spec.RecoilYaw = 0.24f;
			Spec.ADSFOV = 54.0f;
			// SM_KA47 long axis is +Y -> rotate Yaw -90 to point along +X
			Spec.EquipLocationOffset = FVector(6.0f, 0.0f, -4.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(68.0f, 0.0f, 3.0f);
			Spec.TableRotation = FRotator(0.0f, 0.0f, 90.0f);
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
			Spec.DroneDamage = 34.0f; // 3 shots
			Spec.FireInterval = 0.088f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 1.75f;
			Spec.HipSpreadDeg = 1.25f;
			Spec.ADSSpreadDeg = 0.22f;
			Spec.RecoilPitch = 0.48f;
			Spec.RecoilYaw = 0.20f;
			Spec.ADSFOV = 55.0f;
			// SM_KA74U_X long axis is +X
			Spec.EquipLocationOffset = FVector(12.0f, 0.0f, -3.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, 0.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(58.0f, 0.0f, 4.0f);
			Spec.TableRotation = FRotator(90.0f, 0.0f, 0.0f);
			Spec.TableZLift = 4.5f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_Weapons_Rifle_Noise-Exterior-Close_01.SCue_Weapons_Rifle_Noise-Exterior-Close_01");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle/SCue_Weapons_Rifle_ClipIn_01.SCue_Weapons_Rifle_ClipIn_01");
			break;

		case EWeaponPreset::KAVal:
			Spec.DisplayName = TEXT("KA-Val Suppressed Rifle");
			Spec.CategoryLabel = TEXT("RIFLE · 20 RDS · 3-SHOT DRONE");
			Spec.Category = EWeaponCategory::Rifle;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/KA_Val/SM_KA_Val_X.SM_KA_Val_X");
			Spec.MaxAmmo = 20; // Realistic AS-Val 20-round magazine
			Spec.DroneDamage = 34.0f; // 3 shots
			Spec.FireInterval = 0.082f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 1.7f;
			Spec.HipSpreadDeg = 0.9f;
			Spec.ADSSpreadDeg = 0.14f;
			Spec.RecoilPitch = 0.40f;
			Spec.RecoilYaw = 0.14f;
			Spec.ADSFOV = 50.0f;
			// SM_KA_Val_X long axis is +X
			Spec.EquipLocationOffset = FVector(10.0f, 0.0f, -4.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, 0.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(74.0f, 0.0f, 5.0f);
			Spec.TableRotation = FRotator(90.0f, 0.0f, 0.0f);
			Spec.TableZLift = 4.2f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle/SCue_Rifle.SCue_Rifle");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle/SCue_Weapons_Rifle_ClipIn_01.SCue_Weapons_Rifle_ClipIn_01");
			break;

		case EWeaponPreset::SMG11:
			Spec.DisplayName = TEXT("SMG-11 Submachine Gun");
			Spec.CategoryLabel = TEXT("SMG · 25 RDS · 4-SHOT DRONE");
			Spec.Category = EWeaponCategory::SMG;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/SMG11/SM_SMG11_X.SM_SMG11_X");
			Spec.MaxAmmo = 25; // Realistic compact SMG mag
			Spec.DroneDamage = 25.0f; // 4 shots -> 100 HP (relative to rifle's 3)
			Spec.FireInterval = 0.068f;
			Spec.bAutomatic = true;
			Spec.ReloadDuration = 1.55f;
			Spec.HipSpreadDeg = 1.8f;
			Spec.ADSSpreadDeg = 0.45f;
			Spec.RecoilPitch = 0.35f;
			Spec.RecoilYaw = 0.25f;
			Spec.ADSFOV = 60.0f;
			// SM_SMG11_X long axis is +X
			Spec.EquipLocationOffset = FVector(16.0f, 0.0f, 1.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, 0.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(38.0f, 0.0f, 6.0f);
			Spec.TableRotation = FRotator(90.0f, 0.0f, 0.0f);
			Spec.TableZLift = 3.5f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Rifle2/SCue_Weapons_Rifle2_Noise-Interior-Close.SCue_Weapons_Rifle2_Noise-Interior-Close");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Pistol/SCue_Weapons_Pistol_ClipIn_01.SCue_Weapons_Pistol_ClipIn_01");
			break;

		case EWeaponPreset::CompactPistol:
			Spec.DisplayName = TEXT("Compact .45 Pistol");
			Spec.CategoryLabel = TEXT("PISTOL · 7 RDS · 1-SHOT DRONE");
			Spec.Category = EWeaponCategory::Pistol;
			Spec.StaticMeshPath = TEXT("/Game/FPS_Weapon_Bundle/Weapons/Meshes/SMG11/SM_SMG11_Nostock_X.SM_SMG11_Nostock_X");
			Spec.MaxAmmo = 7;
			Spec.DroneDamage = 100.0f; // 1 bullet brings drone down!
			Spec.FireInterval = 0.22f;
			Spec.bAutomatic = false;
			Spec.ReloadDuration = 1.35f;
			Spec.HipSpreadDeg = 0.7f;
			Spec.ADSSpreadDeg = 0.08f;
			Spec.RecoilPitch = 0.95f;
			Spec.RecoilYaw = 0.15f;
			Spec.ADSFOV = 62.0f;
			Spec.EquipLocationOffset = FVector(18.0f, 0.0f, 1.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, 0.0f, 0.0f);
			Spec.MuzzlePivotOffset = FVector(36.0f, 0.0f, 6.0f);
			Spec.TableRotation = FRotator(90.0f, 0.0f, 0.0f);
			Spec.TableZLift = 3.5f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_Weapons_Rifle_Noise-Exterior-Close_01.SCue_Weapons_Rifle_Noise-Exterior-Close_01");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Pistol/SCue_Weapons_Pistol_ClipIn_01.SCue_Weapons_Pistol_ClipIn_01");
			break;

		case EWeaponPreset::TacticalPistol:
			Spec.DisplayName = TEXT("Tactical Heavy Pistol");
			Spec.CategoryLabel = TEXT("PISTOL · 7 RDS · 1-SHOT DRONE");
			Spec.Category = EWeaponCategory::Pistol;
			Spec.SkeletalMeshPath = TEXT("/Game/Voyager/Demo/Meshes/Pistol/SK_TwinblastPistol.SK_TwinblastPistol");
			Spec.MaxAmmo = 7;
			Spec.DroneDamage = 100.0f; // 1 bullet brings drone down!
			Spec.FireInterval = 0.24f;
			Spec.bAutomatic = false;
			Spec.ReloadDuration = 1.35f;
			Spec.HipSpreadDeg = 0.65f;
			Spec.ADSSpreadDeg = 0.06f;
			Spec.RecoilPitch = 1.05f;
			Spec.RecoilYaw = 0.14f;
			Spec.ADSFOV = 60.0f;
			// SK_TwinblastPistol long axis is +Y -> Yaw -90
			Spec.EquipLocationOffset = FVector(18.0f, 0.0f, -4.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);
			Spec.EquipScale = FVector(0.85f, 0.85f, 0.85f);
			Spec.MuzzlePivotOffset = FVector(42.0f, 0.0f, 7.0f);
			Spec.TableRotation = FRotator(0.0f, 0.0f, 90.0f);
			Spec.TableZLift = 5.0f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Weapons/AssaultRifle/SCue_Weapons_Rifle_Noise-Exterior-Close_01.SCue_Weapons_Rifle_Noise-Exterior-Close_01");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Pistol/SCue_Weapons_Pistol_ClipIn_01.SCue_Weapons_Pistol_ClipIn_01");
			break;

		case EWeaponPreset::CombatShotgun:
			Spec.DisplayName = TEXT("Combat Tactical Shotgun");
			Spec.CategoryLabel = TEXT("SHOTGUN · 6 RDS · 1-SHOT CLOSE");
			Spec.Category = EWeaponCategory::Shotgun;
			Spec.SkeletalMeshPath = TEXT("/Game/Voyager/Demo/Meshes/MurdockShotgun/SK_MurdockShotgun.SK_MurdockShotgun");
			Spec.MaxAmmo = 6; // Realistic tactical shotgun tube
			Spec.DroneDamage = 22.0f; // 6 pellets x 22 = 132 dmg (1 shot close/mid, 2 shots far)
			Spec.PelletsPerShot = 6;
			Spec.FireInterval = 0.65f;
			Spec.bAutomatic = false;
			Spec.ReloadDuration = 2.25f;
			Spec.HipSpreadDeg = 3.8f;
			Spec.ADSSpreadDeg = 2.0f;
			Spec.RecoilPitch = 1.85f;
			Spec.RecoilYaw = 0.35f;
			Spec.ADSFOV = 62.0f;
			// SK_MurdockShotgun long axis is +Y -> Yaw -90
			Spec.EquipLocationOffset = FVector(6.0f, 0.0f, -6.0f);
			Spec.EquipRotationOffset = FRotator(0.0f, -90.0f, 0.0f);
			Spec.EquipScale = FVector(0.88f, 0.88f, 0.88f);
			Spec.MuzzlePivotOffset = FVector(68.0f, 0.0f, 6.0f);
			Spec.TableRotation = FRotator(0.0f, 0.0f, 90.0f);
			Spec.TableZLift = 7.5f;
			Spec.FireSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Shotgun/SCue_Shotgun.SCue_Shotgun");
			Spec.ReloadSoundPath = TEXT("/Game/Voyager/Demo/Audio/Lyra/Shotgun/SCue_Weapons_Shotgun_ClipOut_01.SCue_Weapons_Shotgun_ClipOut_01");
			break;
		}

		return Spec;
	}
};
