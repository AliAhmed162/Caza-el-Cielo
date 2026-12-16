#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "WeaponTypes.h"
#include "MercenaryCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UPointLightComponent;
class AWeaponPickupActor;
class ASkyDroneSpawner;

UCLASS(Blueprintable)
class MYPROJECT_API AMercenaryCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMercenaryCharacter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	USceneComponent* WeaponAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	UStaticMeshComponent* EquippedStaticMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	USkeletalMeshComponent* EquippedSkeletalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	UPointLightComponent* MuzzleFlashLight;

	// State getters for HUD
	bool HasWeaponEquipped() const { return bHasWeapon; }
	const FWeaponSpec& GetEquippedSpec() const { return EquippedSpec; }
	int32 GetCurrentAmmo() const { return CurrentAmmo; }
	bool IsAiming() const { return bIsAiming; }
	bool IsReloading() const { return bIsReloading; }
	float GetReloadProgress() const;
	AWeaponPickupActor* GetFocusedPickup() const { return FocusedPickup.Get(); }
	float GetCrosshairSpreadPx() const { return CurrentCrosshairSpreadPx; }
	float GetHitMarkerAlpha() const { return FMath::Clamp(HitMarkerTimer / 0.22f, 0.0f, 1.0f); }
	float GetKillMarkerAlpha() const { return FMath::Clamp(KillMarkerTimer / 0.45f, 0.0f, 1.0f); }
	float GetKillToastAlpha() const { return FMath::Clamp(KillToastTimer / 1.8f, 0.0f, 1.0f); }
	int32 GetActiveSkyDroneCount() const;
	int32 GetTotalDronesDowned() const;

	void EquipWeaponFromSpec(const FWeaponSpec& Spec);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
	// Input handlers
	void TurnMouse(float Value);
	void LookUpMouse(float Value);
	void OnSprintPressed();
	void OnSprintReleased();
	void OnInteractPressed();
	void OnFirePressed();
	void OnFireReleased();
	void OnAimPressed();
	void OnAimReleased();
	void OnReloadPressed();
	void OnToggleViewPressed();

	// Combat helpers
	void UpdateFocusedPickup();
	void TryFireShot();
	void StartReload();
	void FinishReload();
	void SpawnTracerVisual(const FVector& Start, const FVector& End);

	// Movement state
	float ForwardInput = 0.0f;
	float RightInput = 0.0f;
	bool bIsSprinting = false;
	bool bFirstPersonMode = false;

	// Weapon state
	bool bHasWeapon = false;
	FWeaponSpec EquippedSpec;
	int32 CurrentAmmo = 0;
	bool bIsFiring = false;
	bool bIsAiming = false;
	bool bIsReloading = false;
	float FireCooldown = 0.0f;
	float ReloadTimer = 0.0f;
	float RecoilKickOffset = 0.0f;
	float RecoilKickPitch = 0.0f;
	float MuzzleFlashTimer = 0.0f;
	float CurrentCrosshairSpreadPx = 14.0f;

	// Hit/Kill HUD feedback
	float HitMarkerTimer = 0.0f;
	float KillMarkerTimer = 0.0f;
	float KillToastTimer = 0.0f;
	int32 LocalDronesDowned = 0;

	UPROPERTY()
	TWeakObjectPtr<AWeaponPickupActor> FocusedPickup;

	UPROPERTY()
	TWeakObjectPtr<ASkyDroneSpawner> CachedDroneSpawner;
};
