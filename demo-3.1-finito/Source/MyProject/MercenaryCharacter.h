// ============================================================================
// MercenaryCharacter.h — Playable Tactical Character (Demo 2)
// Project: Caza el Cielo ("Hunt the Sky")
//
// Core player class integrating Demo 1 foundations with Demo 2 features:
//   - Dynamic SpringArm + Camera system (3rd-person, pulled-back top-right
//     shoulder ADS zoom, and 1st-person toggle [V])
//   - Additional Character Animations & Mobility: native SK_Bandit unarmed
//     locomotion + IK-retargeted combat clips, single jump, Tactical Slide
//     with slide-and-shoot, Dodge Roll, Vault, Melee, and reload-while-running
//   - Weapon System: 8 pickable desk firearms locked to SK_Bandit's hand_r
//     socket with cone-spread hitscan raycasting, tracers, and recoil
//   - Health & Safe Zone System: 100 HP, Shooting Range AABB safe-zone
//     +10 HP/s healing, and auto-respawn inside the Shooting Room
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "WeaponTypes.h"
#include "CazaSaveGame.h"
#include "MercenaryCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UPointLightComponent;
class UAnimSequence;
class AWeaponPickupActor;
class ASkyDroneSpawner;
class ASkyDroneActor;
class AShootingRangeManager;
class SCazaMenuOverlay;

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

	// Combat & Health / Safe Zone API
	void ApplyDroneExplosionDamage(float DamageAmount, const FVector& ExplosionLoc);
	void ApplyHealthDamage(float DamageAmount);
	void EquipWeaponFromSpec(const FWeaponSpec& Spec);
	void UnequipWeapon();
	bool IsInsideShootingRange() const;

	// Start/Pause/Settings Menu, Save/Load & 5-Tier Graphics API
	void OpenStartMenu();
	void OpenPauseMenu();
	void CloseMenuAndResume();
	void StartNewGame();
	void LoadSavedGame();
	bool SaveCurrentGame(bool bSilentAutoSave = false);
	void QuitGame();
	void SetGraphicsQuality(ECazaGraphicsQuality NewQuality);
	void ToggleVSync();
	void ToggleFPSCounter();

	bool IsMenuOpen() const { return bMenuOpen; }
	ECazaGraphicsQuality GetCurrentGraphicsQuality() const { return CurrentGraphicsQuality; }
	bool IsVSyncEnabled() const { return bVSyncEnabled; }
	bool IsFPSCounterEnabled() const { return bShowFPSCounter; }
	float GetSmoothedFPS() const { return SmoothedFPS; }
	float GetSaveToastAlpha() const { return FMath::Clamp(SaveToastTimer / 2.6f, 0.0f, 1.0f); }
	const FString& GetSaveToastMessage() const { return SaveToastMessage; }

	// State getters for HUD
	bool HasWeaponEquipped() const { return bHasWeapon; }
	const FWeaponSpec& GetEquippedSpec() const { return EquippedSpec; }
	int32 GetCurrentAmmo() const { return CurrentAmmo; }
	bool IsAiming() const { return bIsAiming; }
	bool IsReloading() const { return bIsReloading; }
	float GetReloadProgress() const;
	FString GetStanceLabel() const;

	float GetCurrentHealth() const { return CurrentHealth; }
	float GetMaxHealth() const { return MaxHealth; }
	bool IsHealingInSafeZone() const { return bIsInsideRangeCached && CurrentHealth < MaxHealth; }
	float GetDamageFlashAlpha() const { return FMath::Clamp(DamageFlashTimer / 0.65f, 0.0f, 1.0f); }
	float GetRespawnToastAlpha() const { return FMath::Clamp(RespawnToastTimer / 2.2f, 0.0f, 1.0f); }

	bool IsControlsGuideOpen() const { return bShowControlsOverlay; }
	AWeaponPickupActor* GetFocusedPickup() const { return FocusedPickup.Get(); }
	AShootingRangeManager* GetRangeManager() const { return CachedRangeManager.Get(); }
	ASkyDroneActor* GetActiveAttackingDrone() const;
	float GetCrosshairSpreadPx() const { return CurrentCrosshairSpreadPx; }
	float GetHitMarkerAlpha() const { return FMath::Clamp(HitMarkerTimer / 0.24f, 0.0f, 1.0f); }
	float GetKillMarkerAlpha() const { return FMath::Clamp(KillMarkerTimer / 0.48f, 0.0f, 1.0f); }
	float GetHeadshotToastAlpha() const { return FMath::Clamp(HeadshotToastTimer / 0.85f, 0.0f, 1.0f); }
	float GetKillToastAlpha() const { return FMath::Clamp(KillToastTimer / 1.8f, 0.0f, 1.0f); }
	int32 GetActiveSkyDroneCount() const;
	int32 GetTotalDronesDowned() const;
	int32 GetDifficultyLevel() const;
	int32 GetDifficultyProgressInTier() const;
	float GetDifficultyUpToastAlpha() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void Landed(const FHitResult& Hit) override;

private:
	// Input handlers
	void TurnMouse(float Value);
	void LookUpMouse(float Value);
	void OnJumpPressed();
	void OnJumpReleased();
	void OnSprintPressed();
	void OnSprintReleased();
	void OnInteractPressed();
	void OnRangeChallengePressed();
	void OnRangeDistancePressed();
	void OnFirePressed();
	void OnFireReleased();
	void OnAimPressed();
	void OnAimReleased();
	void OnReloadPressed();
	void OnToggleViewPressed();
	void OnToggleControlsPressed();
	void OnPauseMenuPressed();
	void OnSlidePressed();
	void OnRollPressed();
	void OnMeleePressed();
	void OnVaultPressed();

	// Animation helpers
	void LoadAnimationLibrary();
	void PlayActionAnim(UAnimSequence* Seq, float DurationOverride = 0.0f, float PlayRate = 1.0f);
	void SetLocomotionAnim(UAnimSequence* Seq, bool bLoop = true, float PlayRate = 1.0f);
	void UpdateCharacterAnimation(float DeltaTime);
	void UpdateWeaponHandAttachment(float DeltaTime);
	void AttachWeaponAnchorForCurrentView();

	// Combat helpers
	void UpdateFocusedPickup();
	void TryFireShot();
	void StartReload();
	void FinishReload();
	void SpawnTracerVisual(const FVector& Start, const FVector& End);
	void RespawnInSafeZone(bool bResetDifficultyOnDeath = true);
	void ShowMenuOverlay(uint8 InitialPageRaw);
	void RemoveMenuOverlay();

	// Menu, Save/Load & Graphics Settings state
	bool bMenuOpen = false;
	ECazaGraphicsQuality CurrentGraphicsQuality = ECazaGraphicsQuality::High;
	bool bVSyncEnabled = false;
	bool bShowFPSCounter = true;
	float SmoothedFPS = 60.0f;
	float SaveToastTimer = 0.0f;
	FString SaveToastMessage;
	TSharedPtr<SCazaMenuOverlay> ActiveMenuWidget;

	// Health & Safe Zone
	float MaxHealth = 100.0f;
	float CurrentHealth = 100.0f;
	bool bIsInsideRangeCached = true;
	bool bWasInsideRange = true;
	float DamageFlashTimer = 0.0f;
	float RespawnToastTimer = 0.0f;
	FVector SafeRespawnLocation = FVector(46350.0f, -3560.0f, -23375.0f);

	// Movement, Slide & Roll (Single Jump only in Demo 2)
	bool bIsSprinting = false;
	bool bFirstPersonMode = false;
	bool bShowControlsOverlay = false;
	float LastMoveFwd = 0.0f;
	float LastMoveRight = 0.0f;
	float SlideTimer = 0.0f;
	float SlideDuration = 0.78f;
	float RollTimer = 0.0f;
	FVector ActionMoveDir = FVector::ZeroVector;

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

	// Hit/Kill/Headshot HUD feedback
	float HitMarkerTimer = 0.0f;
	float KillMarkerTimer = 0.0f;
	float HeadshotToastTimer = 0.0f;
	float KillToastTimer = 0.0f;
	int32 LocalDronesDowned = 0;

	// Animation playback state
	UPROPERTY()
	UAnimSequence* CurrentPlayingAnim = nullptr;
	float ActionAnimTimer = 0.0f;

	// Native SK_Bandit Unarmed Locomotion & Jumps (100% native skeleton match!)
	UPROPERTY() UAnimSequence* AnimIdleUnarmed = nullptr;
	UPROPERTY() UAnimSequence* AnimWalkNative = nullptr;
	UPROPERTY() UAnimSequence* AnimRunNative = nullptr;
	UPROPERTY() UAnimSequence* AnimJumpStartNative = nullptr;
	UPROPERTY() UAnimSequence* AnimJumpLoopNative = nullptr;
	UPROPERTY() UAnimSequence* AnimJumpLandNative = nullptr;

	// IK-Retargeted FreeAnimationLibrary Action & Jump Clips
	UPROPERTY() UAnimSequence* AnimRunJump = nullptr;
	UPROPERTY() UAnimSequence* AnimSlide = nullptr;
	UPROPERTY() UAnimSequence* AnimRoll = nullptr;
	UPROPERTY() UAnimSequence* AnimVault = nullptr;
	UPROPERTY() UAnimSequence* AnimPushButton = nullptr;
	UPROPERTY() UAnimSequence* AnimMelee = nullptr;

	// IK-Retargeted Voyager Weapon Clips
	UPROPERTY() UAnimSequence* AnimRifleIdleHip = nullptr;
	UPROPERTY() UAnimSequence* AnimRifleIdleADS = nullptr;
	UPROPERTY() UAnimSequence* AnimPistolIdle = nullptr;
	UPROPERTY() UAnimSequence* AnimRifleJogFwd = nullptr;
	UPROPERTY() UAnimSequence* AnimRifleJogBwd = nullptr;
	UPROPERTY() UAnimSequence* AnimRifleJogLeft = nullptr;
	UPROPERTY() UAnimSequence* AnimRifleJogRight = nullptr;
	UPROPERTY() UAnimSequence* AnimReloadRifle = nullptr;
	UPROPERTY() UAnimSequence* AnimReloadPistol = nullptr;
	UPROPERTY() UAnimSequence* AnimReloadShotgun = nullptr;

	UPROPERTY()
	TWeakObjectPtr<AWeaponPickupActor> FocusedPickup;

	UPROPERTY()
	TWeakObjectPtr<ASkyDroneSpawner> CachedDroneSpawner;

	UPROPERTY()
	TWeakObjectPtr<AShootingRangeManager> CachedRangeManager;
};
