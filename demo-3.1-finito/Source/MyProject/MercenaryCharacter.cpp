// ============================================================================
// MercenaryCharacter.cpp — Player Movement, Camera Transforms, Shooting & Anims
// ============================================================================
#include "MercenaryCharacter.h"
#include "CazaMenuWidget.h"
#include "WeaponPickupActor.h"
#include "SkyDroneActor.h"
#include "SkyDroneSpawner.h"
#include "ShootingRangeManager.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InputComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Framework/Application/SlateApplication.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "DrawDebugHelpers.h"
#include "InputCoreTypes.h"

AMercenaryCharacter::AMercenaryCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// Smooth natural rotation when unarmed; switches to tactical strafe when armed!
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 640.0f, 0.0f);
	GetCharacterMovement()->JumpZVelocity = 590.0f;
	GetCharacterMovement()->AirControl = 0.58f;
	GetCharacterMovement()->MaxWalkSpeed = 480.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1800.0f;

	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -94.0f));
	GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 250.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 54.0f, 70.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(86.0f);

	WeaponAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponAnchor"));
	WeaponAnchor->SetupAttachment(RootComponent);

	EquippedStaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EquippedStaticMesh"));
	EquippedStaticMesh->SetupAttachment(WeaponAnchor);
	EquippedStaticMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EquippedStaticMesh->SetVisibility(false);

	EquippedSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("EquippedSkeletalMesh"));
	EquippedSkeletalMesh->SetupAttachment(WeaponAnchor);
	EquippedSkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EquippedSkeletalMesh->SetVisibility(false);

	MuzzleFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlashLight"));
	MuzzleFlashLight->SetupAttachment(WeaponAnchor);
	MuzzleFlashLight->SetLightColor(FLinearColor(1.0f, 0.65f, 0.2f));
	MuzzleFlashLight->SetAttenuationRadius(450.0f);
	MuzzleFlashLight->SetIntensity(0.0f);
	MuzzleFlashLight->SetCastShadows(false);
}

void AMercenaryCharacter::BeginPlay()
{
	Super::BeginPlay();

	SafeRespawnLocation = GetActorLocation();
	CurrentHealth = MaxHealth;

	if (USkeletalMesh* BanditMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/MilitaryMercenaryBandit/Meshes/SK_Bandit.SK_Bandit")))
	{
		GetMesh()->SetSkeletalMesh(BanditMesh);
	}

	LoadAnimationLibrary();
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	if (AnimIdleUnarmed)
	{
		SetLocomotionAnim(AnimIdleUnarmed, true, 1.0f);
	}

	AttachWeaponAnchorForCurrentView();

	if (AActor* FoundSpawner = UGameplayStatics::GetActorOfClass(GetWorld(), ASkyDroneSpawner::StaticClass()))
	{
		CachedDroneSpawner = Cast<ASkyDroneSpawner>(FoundSpawner);
	}
	if (AActor* FoundRange = UGameplayStatics::GetActorOfClass(GetWorld(), AShootingRangeManager::StaticClass()))
	{
		CachedRangeManager = Cast<AShootingRangeManager>(FoundRange);
	}

	// Load and apply persistent 5-tier Graphics Settings immediately on boot
	if (UCazaSettingsSave* SavedSettings = FCazaGraphicsManager::LoadOrCreateSettings())
	{
		CurrentGraphicsQuality = SavedSettings->GraphicsQuality;
		bVSyncEnabled = SavedSettings->bVSyncEnabled;
		bShowFPSCounter = SavedSettings->bShowFPSCounter;
	}
	FCazaGraphicsManager::ApplyGraphicsPreset(CurrentGraphicsQuality, bVSyncEnabled);

	// Launch cleanly into the Start Menu (pauses gameplay & shows cursor)
	OpenStartMenu();
}

void AMercenaryCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveMenuOverlay();
	Super::EndPlay(EndPlayReason);
}

void AMercenaryCharacter::LoadAnimationLibrary()
{
	auto LoadAnim = [](const TCHAR* Path) -> UAnimSequence*
	{
		return LoadObject<UAnimSequence>(nullptr, Path);
	};

	// 1. Native SK_Bandit Unarmed Locomotion & Jump clips (100% fluid native movement!)
	AnimIdleUnarmed     = LoadAnim(TEXT("/Game/MilitaryMercenaryBandit/Animations/Demo/ThirdPersonIdle.ThirdPersonIdle"));
	AnimWalkNative      = LoadAnim(TEXT("/Game/MilitaryMercenaryBandit/Animations/Demo/ThirdPersonWalk.ThirdPersonWalk"));
	AnimRunNative       = LoadAnim(TEXT("/Game/MilitaryMercenaryBandit/Animations/Demo/ThirdPersonRun.ThirdPersonRun"));
	AnimJumpStartNative = LoadAnim(TEXT("/Game/MilitaryMercenaryBandit/Animations/Demo/ThirdPersonJump_Start.ThirdPersonJump_Start"));
	AnimJumpLoopNative  = LoadAnim(TEXT("/Game/MilitaryMercenaryBandit/Animations/Demo/ThirdPersonJump_Loop.ThirdPersonJump_Loop"));
	AnimJumpLandNative  = LoadAnim(TEXT("/Game/MilitaryMercenaryBandit/Animations/Demo/ThirdPersonJump_End.ThirdPersonJump_End"));

	// 2. IK-Retargeted FreeAnimationLibrary Action Clips
	AnimRunJump    = LoadAnim(TEXT("/Game/BanditRetargetedAnims/FAL/BD_anim_jog_jump_R.BD_anim_jog_jump_R"));
	AnimSlide      = LoadAnim(TEXT("/Game/BanditRetargetedAnims/FAL/BD_anim_Slide_L.BD_anim_Slide_L"));
	AnimRoll       = LoadAnim(TEXT("/Game/BanditRetargetedAnims/FAL/BD_anim_LandRoll_R.BD_anim_LandRoll_R"));
	AnimVault      = LoadAnim(TEXT("/Game/BanditRetargetedAnims/FAL/BD_anim_Vault.BD_anim_Vault"));
	AnimPushButton = LoadAnim(TEXT("/Game/BanditRetargetedAnims/FAL/BD_anim_PushButton_R.BD_anim_PushButton_R"));
	AnimMelee      = LoadAnim(TEXT("/Game/BanditRetargetedAnims/FAL/BD_anim_Counter_Attack_01.BD_anim_Counter_Attack_01"));

	// 3. IK-Retargeted Voyager Weapon Clips
	AnimRifleIdleHip  = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Idle_Rifle_Hip.BD_Anim_Idle_Rifle_Hip"));
	AnimRifleIdleADS  = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Idle_Rifle_Ironsights.BD_Anim_Idle_Rifle_Ironsights"));
	AnimPistolIdle    = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Idle_Pistol.BD_Anim_Idle_Pistol"));
	AnimRifleJogFwd   = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Jog_Fwd_Rifle.BD_Anim_Jog_Fwd_Rifle"));
	AnimRifleJogBwd   = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Jog_Bwd_Rifle.BD_Anim_Jog_Bwd_Rifle"));
	AnimRifleJogLeft  = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Jog_Lt_Rifle.BD_Anim_Jog_Lt_Rifle"));
	AnimRifleJogRight = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Jog_Rt_Rifle.BD_Anim_Jog_Rt_Rifle"));
	AnimReloadRifle   = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Reload_Rifle_Ironsights.BD_Anim_Reload_Rifle_Ironsights"));
	AnimReloadPistol  = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Reload_Pistol.BD_Anim_Reload_Pistol"));
	AnimReloadShotgun = LoadAnim(TEXT("/Game/BanditRetargetedAnims/Voyager/BD_Anim_Reload_Shotgun_Hip.BD_Anim_Reload_Shotgun_Hip"));
}

void AMercenaryCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!PlayerInputComponent) return;

	PlayerInputComponent->BindAxisKey(EKeys::MouseX, this, &AMercenaryCharacter::TurnMouse);
	PlayerInputComponent->BindAxisKey(EKeys::MouseY, this, &AMercenaryCharacter::LookUpMouse);

	// Enhanced Single Jump & Sprint controls (Demo 2)
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AMercenaryCharacter::OnJumpPressed);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Released, this, &AMercenaryCharacter::OnJumpReleased);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &AMercenaryCharacter::OnSprintPressed);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &AMercenaryCharacter::OnSprintReleased);

	// Combat & Range Controls
	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &AMercenaryCharacter::OnInteractPressed);
	PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &AMercenaryCharacter::OnRangeChallengePressed);
	PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &AMercenaryCharacter::OnRangeDistancePressed);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AMercenaryCharacter::OnFirePressed);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &AMercenaryCharacter::OnFireReleased);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AMercenaryCharacter::OnAimPressed);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &AMercenaryCharacter::OnAimReleased);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &AMercenaryCharacter::OnReloadPressed);

	// Mobility & Actions (Crouch & Prone removed; Left Ctrl and C both trigger Tactical Slide!)
	PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &AMercenaryCharacter::OnSlidePressed);
	PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &AMercenaryCharacter::OnSlidePressed);
	PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AMercenaryCharacter::OnRollPressed);
	PlayerInputComponent->BindKey(EKeys::X, IE_Pressed, this, &AMercenaryCharacter::OnMeleePressed);
	PlayerInputComponent->BindKey(EKeys::B, IE_Pressed, this, &AMercenaryCharacter::OnVaultPressed);

	// View, Controls Overlay & Pause Menu (P & Escape work even while paused!)
	PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &AMercenaryCharacter::OnToggleViewPressed);
	PlayerInputComponent->BindKey(EKeys::K, IE_Pressed, this, &AMercenaryCharacter::OnToggleControlsPressed);
	FInputKeyBinding& PauseP = PlayerInputComponent->BindKey(EKeys::P, IE_Pressed, this, &AMercenaryCharacter::OnPauseMenuPressed);
	PauseP.bExecuteWhenPaused = true;
	FInputKeyBinding& PauseEsc = PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AMercenaryCharacter::OnPauseMenuPressed);
	PauseEsc.bExecuteWhenPaused = true;
}

void AMercenaryCharacter::TurnMouse(float Value)
{
	const float Sens = bIsAiming ? 0.50f : 1.0f;
	AddControllerYawInput(Value * Sens);
}

void AMercenaryCharacter::LookUpMouse(float Value)
{
	const float Sens = bIsAiming ? 0.50f : 1.0f;
	AddControllerPitchInput(-Value * Sens);
}

void AMercenaryCharacter::OnJumpPressed()
{
	if (SlideTimer > 0.0f)
	{
		SlideTimer = 0.0f;
		ActionAnimTimer = 0.0f;
	}

	if (!GetCharacterMovement()->IsFalling())
	{
		Jump();

		const bool bFastRun = GetVelocity().Size2D() > 360.0f;
		UAnimSequence* JumpClip = (bFastRun && AnimRunJump) ? AnimRunJump : AnimJumpStartNative;
		if (JumpClip)
		{
			PlayActionAnim(JumpClip, 0.36f, 1.25f);
		}
	}
}

void AMercenaryCharacter::OnJumpReleased()
{
	StopJumping();
}

void AMercenaryCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	const float FallSpeed = FMath::Abs(GetCharacterMovement()->Velocity.Z);
	if (FallSpeed > 450.0f)
	{
		if (!bHasWeapon && AnimJumpLandNative && SlideTimer <= 0.0f && RollTimer <= 0.0f)
		{
			PlayActionAnim(AnimJumpLandNative, 0.22f, 1.35f);
		}
	}
}

void AMercenaryCharacter::OnSprintPressed()
{
	bIsSprinting = true;
}

void AMercenaryCharacter::OnSprintReleased()
{
	bIsSprinting = false;
}

void AMercenaryCharacter::OnInteractPressed()
{
	if (FocusedPickup.IsValid())
	{
		EquipWeaponFromSpec(FocusedPickup->GetWeaponSpec());
	}
}

void AMercenaryCharacter::OnRangeChallengePressed()
{
	if (bMenuOpen) return;
	if (CachedRangeManager.IsValid() && CachedRangeManager->IsNearFiringLine(GetActorLocation()))
	{
		if (AnimPushButton)
		{
			PlayActionAnim(AnimPushButton, 0.48f, 1.4f);
		}
		CachedRangeManager->StartChallenge();

		if (CachedDroneSpawner.IsValid())
		{
			CachedDroneSpawner->ResetDifficulty(false);
		}
	}
}

void AMercenaryCharacter::OnRangeDistancePressed()
{
	if (CachedRangeManager.IsValid() && CachedRangeManager->IsNearFiringLine(GetActorLocation()))
	{
		if (AnimPushButton)
		{
			PlayActionAnim(AnimPushButton, 0.42f, 1.5f);
		}
		CachedRangeManager->CycleStaticDistance();
	}
}

void AMercenaryCharacter::OnSlidePressed()
{
	if (SlideTimer > 0.0f || RollTimer > 0.0f || GetCharacterMovement()->IsFalling()) return;

	SlideTimer = SlideDuration;

	// Slide in current movement direction (or forward if standing still)
	const FRotator YawRot(0.0f, GetControlRotation().Yaw, 0.0f);
	const FVector Fwd = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector Rt = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
	FVector Dir = Fwd * LastMoveFwd + Rt * LastMoveRight;
	ActionMoveDir = (Dir.SizeSquared() > 0.05f) ? Dir.GetSafeNormal() : GetActorForwardVector();

	if (AnimSlide)
	{
		PlayActionAnim(AnimSlide, SlideDuration, 1.15f);
	}
	if (USoundBase* SlideSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/Voyager/Demo/Audio/Lyra/SFX/SCue_Lyra_Dash_01.SCue_Lyra_Dash_01")))
	{
		UGameplayStatics::PlaySound2D(this, SlideSnd, 0.6f, 0.85f);
	}
}

void AMercenaryCharacter::OnRollPressed()
{
	if (RollTimer > 0.0f || SlideTimer > 0.0f || GetCharacterMovement()->IsFalling()) return;

	RollTimer = 0.66f;
	const FRotator YawRot(0.0f, GetControlRotation().Yaw, 0.0f);
	const FVector Fwd = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector Rt = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
	FVector Dir = Fwd * LastMoveFwd + Rt * LastMoveRight;
	ActionMoveDir = Dir.SizeSquared() > 0.05f ? Dir.GetSafeNormal() : Fwd;

	if (AnimRoll)
	{
		PlayActionAnim(AnimRoll, 0.66f, 1.25f);
	}
}

void AMercenaryCharacter::OnMeleePressed()
{
	if (ActionAnimTimer > 0.1f) return;
	if (AnimMelee)
	{
		PlayActionAnim(AnimMelee, 0.72f, 1.25f);
	}
}

void AMercenaryCharacter::OnVaultPressed()
{
	if (ActionAnimTimer > 0.1f || GetCharacterMovement()->IsFalling()) return;
	LaunchCharacter(GetActorForwardVector() * 380.0f + FVector(0.0f, 0.0f, 360.0f), false, false);
	if (AnimVault)
	{
		PlayActionAnim(AnimVault, 0.72f, 1.2f);
	}
}

void AMercenaryCharacter::OnFirePressed()
{
	bIsFiring = true;
	// Player CAN fire seamlessly even while sliding!
	if (bHasWeapon && !bIsReloading)
	{
		if (CurrentAmmo <= 0)
		{
			StartReload();
		}
		else if (FireCooldown <= 0.0f)
		{
			TryFireShot();
		}
	}
}

void AMercenaryCharacter::OnFireReleased()
{
	bIsFiring = false;
}

void AMercenaryCharacter::OnAimPressed()
{
	if (bHasWeapon)
	{
		bIsAiming = true;
	}
}

void AMercenaryCharacter::OnAimReleased()
{
	bIsAiming = false;
}

void AMercenaryCharacter::OnReloadPressed()
{
	if (bHasWeapon && !bIsReloading && CurrentAmmo < EquippedSpec.MaxAmmo)
	{
		StartReload();
	}
}

void AMercenaryCharacter::OnToggleViewPressed()
{
	bFirstPersonMode = !bFirstPersonMode;
	GetMesh()->SetOwnerNoSee(bFirstPersonMode);
	AttachWeaponAnchorForCurrentView();
}

void AMercenaryCharacter::AttachWeaponAnchorForCurrentView()
{
	if (!WeaponAnchor) return;

	if (bFirstPersonMode)
	{
		WeaponAnchor->SetUsingAbsoluteRotation(false);
		WeaponAnchor->AttachToComponent(RootComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	else
	{
		WeaponAnchor->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
		WeaponAnchor->SetUsingAbsoluteRotation(true);
		WeaponAnchor->SetRelativeLocation(FVector::ZeroVector);
	}
}

void AMercenaryCharacter::OnToggleControlsPressed()
{
	if (bMenuOpen) return;
	bShowControlsOverlay = !bShowControlsOverlay;
}

void AMercenaryCharacter::OnPauseMenuPressed()
{
	if (bMenuOpen)
	{
		CloseMenuAndResume();
	}
	else
	{
		OpenPauseMenu();
	}
}

void AMercenaryCharacter::ShowMenuOverlay(uint8 InitialPageRaw)
{
	RemoveMenuOverlay();

	bMenuOpen = true;
	bIsFiring = false;
	bIsAiming = false;
	bShowControlsOverlay = false;

	if (CachedDroneSpawner.IsValid())
	{
		CachedDroneSpawner->AbortAllActiveAttacks();
	}

	if (GEngine && GEngine->GameViewport)
	{
		ActiveMenuWidget = SNew(SCazaMenuOverlay)
			.OwnerCharacter(this)
			.InitialPage(static_cast<ECazaMenuPage>(InitialPageRaw));

		GEngine->GameViewport->AddViewportWidgetContent(ActiveMenuWidget.ToSharedRef(), 100);
	}

	UGameplayStatics::SetGamePaused(GetWorld(), true);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FInputModeGameAndUI InputMode;
		if (ActiveMenuWidget.IsValid())
		{
			InputMode.SetWidgetToFocus(ActiveMenuWidget);
		}
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}
}

void AMercenaryCharacter::RemoveMenuOverlay()
{
	if (ActiveMenuWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(ActiveMenuWidget.ToSharedRef());
	}
	ActiveMenuWidget.Reset();
}

void AMercenaryCharacter::OpenStartMenu()
{
	ShowMenuOverlay(static_cast<uint8>(ECazaMenuPage::StartMenu));
}

void AMercenaryCharacter::OpenPauseMenu()
{
	ShowMenuOverlay(static_cast<uint8>(ECazaMenuPage::PauseMenu));
}

void AMercenaryCharacter::CloseMenuAndResume()
{
	RemoveMenuOverlay();
	bMenuOpen = false;

	UGameplayStatics::SetGamePaused(GetWorld(), false);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = false;
	}
}

void AMercenaryCharacter::UnequipWeapon()
{
	bHasWeapon = false;
	bIsAiming = false;
	bIsReloading = false;
	bIsFiring = false;
	CurrentAmmo = 0;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	EquippedStaticMesh->SetVisibility(false);
	EquippedSkeletalMesh->SetVisibility(false);
}

void AMercenaryCharacter::StartNewGame()
{
	UnequipWeapon();
	CurrentHealth = MaxHealth;
	SlideTimer = 0.0f;
	RollTimer = 0.0f;
	LocalDronesDowned = 0;
	SetActorLocation(SafeRespawnLocation, false, nullptr, ETeleportType::TeleportPhysics);

	if (CachedDroneSpawner.IsValid())
	{
		CachedDroneSpawner->ResetDifficulty(true);
	}

	CloseMenuAndResume();
}

void AMercenaryCharacter::LoadSavedGame()
{
	UCazaSaveGame* Save = FCazaGraphicsManager::LoadProgress();
	if (!Save || !Save->bHasSavedProgress)
	{
		StartNewGame();
		return;
	}

	// Restore reached Drone Difficulty Level, streak, and total kills
	if (CachedDroneSpawner.IsValid())
	{
		CachedDroneSpawner->RestoreSavedProgress(Save->DifficultyLevel, Save->StreakDronesDowned, Save->TotalDronesDowned);
	}
	LocalDronesDowned = Save->TotalDronesDowned;

	// Restore weapon & ammo if the player had one equipped when saved
	if (Save->bHasEquippedWeapon)
	{
		const FWeaponSpec SavedSpec = FWeaponCatalog::GetSpec(Save->EquippedWeaponPreset);
		EquipWeaponFromSpec(SavedSpec);
		CurrentAmmo = FMath::Clamp(Save->SavedAmmo, 0, SavedSpec.MaxAmmo);
	}
	else
	{
		UnequipWeapon();
	}

	// Respawn cleanly inside the Shooting Room at saved health to continue from reached difficulty
	CurrentHealth = FMath::Clamp(Save->SavedHealth, 25.0f, MaxHealth);
	SlideTimer = 0.0f;
	RollTimer = 0.0f;
	SetActorLocation(SafeRespawnLocation, false, nullptr, ETeleportType::TeleportPhysics);

	SaveToastMessage = FString::Printf(TEXT("SAVE LOADED  |  CONTINUING AT DIFFICULTY LVL %d (%d DOWNED)"),
		Save->DifficultyLevel, Save->TotalDronesDowned);
	SaveToastTimer = 3.2f;

	CloseMenuAndResume();
}

bool AMercenaryCharacter::SaveCurrentGame(bool bSilentAutoSave)
{
	const int32 Diff   = GetDifficultyLevel();
	const int32 Streak = CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetStreakDronesDowned() : 0;
	const int32 Total  = GetTotalDronesDowned();

	const bool bOK = FCazaGraphicsManager::SaveProgress(
		Diff,
		Streak,
		Total,
		CurrentHealth,
		bHasWeapon,
		EquippedSpec.Preset,
		CurrentAmmo);

	if (bOK && !bSilentAutoSave)
	{
		SaveToastMessage = FString::Printf(TEXT("GAME SAVED  |  DIFFICULTY LVL %d (%d DRONES DOWNED)"), Diff, Total);
		SaveToastTimer = 2.6f;
	}
	return bOK;
}

void AMercenaryCharacter::QuitGame()
{
	RemoveMenuOverlay();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
	}
}

void AMercenaryCharacter::SetGraphicsQuality(ECazaGraphicsQuality NewQuality)
{
	CurrentGraphicsQuality = NewQuality;
	FCazaGraphicsManager::ApplyGraphicsPreset(CurrentGraphicsQuality, bVSyncEnabled);
	FCazaGraphicsManager::SaveSettings(CurrentGraphicsQuality, bVSyncEnabled, bShowFPSCounter);
}

void AMercenaryCharacter::ToggleVSync()
{
	bVSyncEnabled = !bVSyncEnabled;
	FCazaGraphicsManager::ApplyGraphicsPreset(CurrentGraphicsQuality, bVSyncEnabled);
	FCazaGraphicsManager::SaveSettings(CurrentGraphicsQuality, bVSyncEnabled, bShowFPSCounter);
}

void AMercenaryCharacter::ToggleFPSCounter()
{
	bShowFPSCounter = !bShowFPSCounter;
	FCazaGraphicsManager::SaveSettings(CurrentGraphicsQuality, bVSyncEnabled, bShowFPSCounter);
}

void AMercenaryCharacter::PlayActionAnim(UAnimSequence* Seq, float DurationOverride, float PlayRate)
{
	if (!Seq) return;
	CurrentPlayingAnim = Seq;
	GetMesh()->PlayAnimation(Seq, false);
	GetMesh()->SetPlayRate(PlayRate);
	const float NaturalLen = Seq->GetPlayLength() / FMath::Max(0.1f, PlayRate);
	ActionAnimTimer = (DurationOverride > 0.0f) ? DurationOverride : NaturalLen;
}

void AMercenaryCharacter::SetLocomotionAnim(UAnimSequence* Seq, bool bLoop, float PlayRate)
{
	if (!Seq) return;
	if (CurrentPlayingAnim != Seq)
	{
		CurrentPlayingAnim = Seq;
		GetMesh()->PlayAnimation(Seq, bLoop);
	}
	GetMesh()->SetPlayRate(PlayRate);
}

void AMercenaryCharacter::EquipWeaponFromSpec(const FWeaponSpec& Spec)
{
	EquippedSpec = Spec;
	bHasWeapon = true;
	bIsReloading = false;
	ReloadTimer = 0.0f;
	FireCooldown = 0.25f;
	CurrentAmmo = Spec.MaxAmmo;

	// Armed mode uses tactical camera-facing strafe locomotion
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->bOrientRotationToMovement = false;

	EquippedStaticMesh->SetStaticMesh(nullptr);
	EquippedSkeletalMesh->SetSkeletalMesh(nullptr);

	if (!Spec.StaticMeshPath.IsEmpty())
	{
		if (UStaticMesh* LoadedStaticMesh = LoadObject<UStaticMesh>(nullptr, *Spec.StaticMeshPath))
		{
			EquippedStaticMesh->SetStaticMesh(LoadedStaticMesh);
			EquippedStaticMesh->SetRelativeLocation(Spec.EquipLocationOffset);
			EquippedStaticMesh->SetRelativeRotation(Spec.EquipRotationOffset);
			EquippedStaticMesh->SetRelativeScale3D(Spec.EquipScale);
			EquippedStaticMesh->SetVisibility(true);
		}
		EquippedSkeletalMesh->SetVisibility(false);
	}
	else if (!Spec.SkeletalMeshPath.IsEmpty())
	{
		if (USkeletalMesh* SkMesh = LoadObject<USkeletalMesh>(nullptr, *Spec.SkeletalMeshPath))
		{
			EquippedSkeletalMesh->SetSkeletalMesh(SkMesh);
			EquippedSkeletalMesh->SetRelativeLocation(Spec.EquipLocationOffset);
			EquippedSkeletalMesh->SetRelativeRotation(Spec.EquipRotationOffset);
			EquippedSkeletalMesh->SetRelativeScale3D(Spec.EquipScale);
			EquippedSkeletalMesh->SetVisibility(true);
		}
		EquippedStaticMesh->SetVisibility(false);
	}

	MuzzleFlashLight->SetRelativeLocation(Spec.MuzzlePivotOffset);
	ActionAnimTimer = 0.0f;

	if (USoundBase* EquipSnd = LoadObject<USoundBase>(nullptr, *Spec.EquipSoundPath))
	{
		UGameplayStatics::PlaySound2D(this, EquipSnd, 0.85f);
	}
}

void AMercenaryCharacter::StartReload()
{
	if (!bHasWeapon || bIsReloading) return;

	bIsReloading = true;
	ReloadTimer = EquippedSpec.ReloadDuration;

	// NOTE: We do NOT lock ActionAnimTimer during reload!
	// UpdateCharacterAnimation smoothly switches between standing ReloadAnim and armed Running legs if the player runs while reloading!
	if (!EquippedSpec.ReloadSoundPath.IsEmpty())
	{
		if (USoundBase* ReloadSnd = LoadObject<USoundBase>(nullptr, *EquippedSpec.ReloadSoundPath))
		{
			UGameplayStatics::PlaySound2D(this, ReloadSnd, 0.9f);
		}
	}
}

void AMercenaryCharacter::FinishReload()
{
	bIsReloading = false;
	ReloadTimer = 0.0f;
	CurrentAmmo = EquippedSpec.MaxAmmo;
}

float AMercenaryCharacter::GetReloadProgress() const
{
	if (!bIsReloading || EquippedSpec.ReloadDuration <= 0.01f) return 0.0f;
	return FMath::Clamp(1.0f - (ReloadTimer / EquippedSpec.ReloadDuration), 0.0f, 1.0f);
}

FString AMercenaryCharacter::GetStanceLabel() const
{
	if (SlideTimer > 0.0f) return TEXT("SLIDING");
	if (RollTimer > 0.0f) return TEXT("ROLL");
	if (GetCharacterMovement()->IsFalling()) return TEXT("AIRBORNE");
	if (bIsAiming) return TEXT("ADS ZOOM");
	return bIsSprinting ? TEXT("SPRINT") : TEXT("READY");
}

bool AMercenaryCharacter::IsInsideShootingRange() const
{
	if (CachedRangeManager.IsValid())
	{
		return CachedRangeManager->IsLocationInsideRange(GetActorLocation());
	}
	const FVector L = GetActorLocation();
	return L.X >= 46060.0f && L.X <= 48600.0f && L.Y >= -3965.0f && L.Y <= -3030.0f;
}

void AMercenaryCharacter::ApplyDroneExplosionDamage(float DamageAmount, const FVector& ExplosionLoc)
{
	if (IsInsideShootingRange() || bMenuOpen || DamageAmount <= 0.0f) return;

	CurrentHealth = FMath::Max(0.0f, CurrentHealth - DamageAmount);
	DamageFlashTimer = 0.65f;

	AddControllerPitchInput(-2.0f);
	AddControllerYawInput(FMath::FRandRange(-1.6f, 1.6f));

	if (CurrentHealth <= 0.0f)
	{
		RespawnInSafeZone(true);
	}
}

void AMercenaryCharacter::ApplyHealthDamage(float DamageAmount)
{
	if (IsInsideShootingRange() || bMenuOpen || DamageAmount <= 0.0f) return;

	CurrentHealth = FMath::Max(0.0f, CurrentHealth - DamageAmount);
	DamageFlashTimer = 0.65f;

	if (CurrentHealth <= 0.0f)
	{
		RespawnInSafeZone(true);
	}
}

void AMercenaryCharacter::RespawnInSafeZone(bool bResetDifficultyOnDeath)
{
	CurrentHealth = MaxHealth;
	bIsAiming = false;
	SlideTimer = 0.0f;
	RollTimer = 0.0f;
	SetActorLocation(SafeRespawnLocation, false, nullptr, ETeleportType::TeleportPhysics);
	RespawnToastTimer = 2.2f;

	if (bResetDifficultyOnDeath && CachedDroneSpawner.IsValid())
	{
		CachedDroneSpawner->ResetDifficulty(false);
	}
}

// Executes a hitscan weapon shot: deducts ammo, applies upward/lateral recoil,
// spawns muzzle light & particles, and casts cone-randomized raycasts from the
// camera along the aim vector to hit Sky Drones, Shooting Range targets, or world geometry.
void AMercenaryCharacter::TryFireShot()
{
	if (!bHasWeapon || bIsReloading) return;
	if (CurrentAmmo <= 0)
	{
		StartReload();
		return;
	}

	--CurrentAmmo;
	FireCooldown = EquippedSpec.FireInterval;
	RecoilKickOffset = -6.0f;
	RecoilKickPitch = FMath::Min(RecoilKickPitch + EquippedSpec.RecoilPitch * 2.2f, 8.0f);
	MuzzleFlashTimer = 0.045f;
	CurrentCrosshairSpreadPx = FMath::Min(CurrentCrosshairSpreadPx + 7.0f, 32.0f);

	if (CachedRangeManager.IsValid() && bIsInsideRangeCached)
	{
		CachedRangeManager->RecordShotFired();
	}

	AddControllerPitchInput(-EquippedSpec.RecoilPitch * (bIsAiming ? 0.50f : 0.80f));
	AddControllerYawInput(FMath::FRandRange(-EquippedSpec.RecoilYaw, EquippedSpec.RecoilYaw) * (bIsAiming ? 0.45f : 1.0f));

	if (!EquippedSpec.FireSoundPath.IsEmpty())
	{
		if (USoundBase* FireSnd = LoadObject<USoundBase>(nullptr, *EquippedSpec.FireSoundPath))
		{
			UGameplayStatics::PlaySoundAtLocation(this, FireSnd, GetActorLocation(), 0.95f);
		}
	}

	const FVector MuzzleWorldLoc = WeaponAnchor->GetComponentTransform().TransformPosition(EquippedSpec.MuzzlePivotOffset);
	const FRotator AimRot = GetControlRotation();
	if (UParticleSystem* MuzzleFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_AssaultRifleMuzzle.P_AssaultRifleMuzzle")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), MuzzleFX, MuzzleWorldLoc, AimRot, FVector(0.55f));
	}

	const FVector CamLoc = FollowCamera->GetComponentLocation();
	const FVector CamForward = FollowCamera->GetForwardVector();
	const float SpreadDeg = bIsAiming ? EquippedSpec.ADSSpreadDeg : EquippedSpec.HipSpreadDeg;
	const float SpreadRad = FMath::DegreesToRadians(SpreadDeg);
	const float TraceRange = 22000.0f;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.bTraceComplex = false;

	bool bAnyHit = false;
	bool bAnyKilledDrone = false;
	bool bAnyHeadshot = false;

	for (int32 Pellet = 0; Pellet < FMath::Max(1, EquippedSpec.PelletsPerShot); ++Pellet)
	{
		const FVector ShotDir = (SpreadRad > 0.0001f) ? FMath::VRandCone(CamForward, SpreadRad) : CamForward;
		const FVector TraceEnd = CamLoc + ShotDir * TraceRange;
		FHitResult Hit;
		const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, CamLoc, TraceEnd, ECC_Visibility, QueryParams);

		const FVector ImpactPoint = bHit ? Hit.ImpactPoint : TraceEnd;
		SpawnTracerVisual(MuzzleWorldLoc, ImpactPoint);

		if (bHit && Hit.GetActor())
		{
			if (ASkyDroneActor* Drone = Cast<ASkyDroneActor>(Hit.GetActor()))
			{
				bAnyHit = true;
				if (Drone->ApplyBulletDamage(EquippedSpec.DroneDamage, Hit.ImpactPoint, ShotDir, GetController()))
				{
					bAnyKilledDrone = true;
				}
			}
			else
			{
				bool bHeadshot = false;
				if (CachedRangeManager.IsValid() && CachedRangeManager->HandleTargetHit(Hit.GetActor(), Hit.GetComponent(), Hit.ImpactPoint, bHeadshot))
				{
					bAnyHit = true;
					if (bHeadshot) bAnyHeadshot = true;
				}

				UGameplayStatics::ApplyPointDamage(
					Hit.GetActor(),
					EquippedSpec.DroneDamage,
					ShotDir,
					Hit,
					GetController(),
					this,
					UDamageType::StaticClass());

				if (UParticleSystem* ImpactFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_Impact.P_Impact")))
				{
					UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactFX, Hit.ImpactPoint, Hit.ImpactNormal.Rotation(), FVector(0.95f));
				}
				if (UParticleSystem* SparkFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_Sparks.P_Sparks")))
				{
					UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SparkFX, Hit.ImpactPoint, Hit.ImpactNormal.Rotation(), FVector(1.1f));
				}
			}
		}
	}

	// Hit, Headshot & Kill HUD feedback timers
	if (bAnyKilledDrone)
	{
		HitMarkerTimer = 0.24f;
		KillMarkerTimer = 0.48f;
		KillToastTimer = 1.8f;
		++LocalDronesDowned;
	}
	else if (bAnyHeadshot)
	{
		HitMarkerTimer = 0.24f;
		HeadshotToastTimer = 0.85f;
	}
	else if (bAnyHit)
	{
		HitMarkerTimer = 0.24f;
	}

	if (CurrentAmmo <= 0)
	{
		StartReload();
	}
}

void AMercenaryCharacter::SpawnTracerVisual(const FVector& Start, const FVector& End)
{
	if (UWorld* World = GetWorld())
	{
		DrawDebugLine(World, Start, End, FColor(255, 222, 118), false, 0.07f, 0, 1.9f);
	}
}

// Evaluates every weapon pickup within InteractRadius using a combined distance
// and camera look-direction dot-product score so the weapon the player looks at wins focus.
void AMercenaryCharacter::UpdateFocusedPickup()
{
	UWorld* World = GetWorld();
	if (!World) return;

	TArray<AActor*> Pickups;
	UGameplayStatics::GetAllActorsOfClass(World, AWeaponPickupActor::StaticClass(), Pickups);

	AWeaponPickupActor* Best = nullptr;
	float BestScore = FLT_MAX;

	const FVector PlayerLoc = GetActorLocation();
	const FVector CamLoc = FollowCamera->GetComponentLocation();
	const FVector CamFwd = FollowCamera->GetForwardVector();

	for (AActor* A : Pickups)
	{
		AWeaponPickupActor* Pickup = Cast<AWeaponPickupActor>(A);
		if (!Pickup) continue;

		const float Dist = FVector::Dist(PlayerLoc, Pickup->GetActorLocation());
		if (Dist > Pickup->InteractRadius)
		{
			Pickup->SetHighlighted(false);
			continue;
		}

		const FVector ToGun = (Pickup->GetActorLocation() - CamLoc).GetSafeNormal();
		const float AimDot = FVector::DotProduct(CamFwd, ToGun);
		const float Score = Dist - (AimDot * 160.0f);

		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Pickup;
		}
		Pickup->SetHighlighted(false);
	}

	FocusedPickup = Best;
	if (Best) Best->SetHighlighted(true);
}

// Code-driven skeletal animation state machine:
// Selects between action overrides (slide/roll/vault/melee), airborne jump pose,
// armed 4-way directional strafe (via velocity dot products with Forward/Right),
// standing reload vs. running reload legs, and native unarmed Idle/Walk/Run.
void AMercenaryCharacter::UpdateCharacterAnimation(float DeltaTime)
{
	if (ActionAnimTimer > 0.0f)
	{
		ActionAnimTimer -= DeltaTime;
		return;
	}

	const bool bInAir = GetCharacterMovement()->IsFalling();
	const FVector Vel = GetVelocity();
	const float Speed2D = Vel.Size2D();
	const bool bMoving = Speed2D > 25.0f;

	// Airborne poses (native Bandit jump loop)
	if (bInAir)
	{
		SetLocomotionAnim(AnimJumpLoopNative ? AnimJumpLoopNative : AnimJumpStartNative, true, 1.0f);
		return;
	}

	// ARMED LOCOMOTION & RELOAD-WHILE-RUNNING
	if (bHasWeapon)
	{
		// Reloading while STANDING STILL plays full reload clip;
		// Reloading while RUNNING plays smooth armed running legs (zero ice-skating!) while the weapon tilts/bobs in hand!
		if (bIsReloading && !bMoving)
		{
			UAnimSequence* ReloadAnim = AnimReloadRifle;
			if (EquippedSpec.Category == EWeaponCategory::Pistol) ReloadAnim = AnimReloadPistol;
			else if (EquippedSpec.Category == EWeaponCategory::Shotgun) ReloadAnim = AnimReloadShotgun;

			if (ReloadAnim)
			{
				const float Rate = ReloadAnim->GetPlayLength() / FMath::Max(0.4f, EquippedSpec.ReloadDuration);
				SetLocomotionAnim(ReloadAnim, false, FMath::Clamp(Rate, 0.75f, 1.75f));
				return;
			}
		}

		if (!bMoving)
		{
			if (EquippedSpec.Category == EWeaponCategory::Pistol && AnimPistolIdle)
			{
				SetLocomotionAnim(AnimPistolIdle, true, 1.0f);
			}
			else if (bIsAiming && AnimRifleIdleADS)
			{
				SetLocomotionAnim(AnimRifleIdleADS, true, 1.0f);
			}
			else
			{
				SetLocomotionAnim(AnimRifleIdleHip ? AnimRifleIdleHip : AnimRifleIdleADS, true, 1.0f);
			}
		}
		else
		{
			const float FwdDot = FVector::DotProduct(Vel.GetSafeNormal2D(), GetActorForwardVector());
			const float RightDot = FVector::DotProduct(Vel.GetSafeNormal2D(), GetActorRightVector());
			const float Rate = FMath::Clamp(Speed2D / 460.0f, 0.65f, 1.35f);

			if (FMath::Abs(FwdDot) >= FMath::Abs(RightDot))
			{
				SetLocomotionAnim(FwdDot >= 0.0f ? AnimRifleJogFwd : AnimRifleJogBwd, true, Rate);
			}
			else
			{
				SetLocomotionAnim(RightDot >= 0.0f ? AnimRifleJogRight : AnimRifleJogLeft, true, Rate);
			}
		}
		return;
	}

	// UNARMED LOCOMOTION: Native SK_Bandit Idle / Walk / Run with smooth character movement orientation!
	if (!bMoving)
	{
		SetLocomotionAnim(AnimIdleUnarmed, true, 1.0f);
	}
	else if (bIsSprinting || Speed2D > 370.0f)
	{
		const float RunRate = FMath::Clamp(Speed2D / 560.0f, 0.85f, 1.35f);
		SetLocomotionAnim(AnimRunNative ? AnimRunNative : AnimWalkNative, true, RunRate);
	}
	else
	{
		const float WalkRate = FMath::Clamp(Speed2D / 280.0f, 0.75f, 1.35f);
		SetLocomotionAnim(AnimWalkNative ? AnimWalkNative : AnimRunNative, true, WalkRate);
	}
}

// Keeps the held firearm locked to SK_Bandit's right palm (hand_r) in 3rd-person
// while rotating its world aim to match controller pitch/yaw + recoil kick + reload tilt.
void AMercenaryCharacter::UpdateWeaponHandAttachment(float DeltaTime)
{
	if (!bHasWeapon) return;

	RecoilKickOffset = FMath::FInterpTo(RecoilKickOffset, 0.0f, DeltaTime, 18.0f);
	RecoilKickPitch = FMath::FInterpTo(RecoilKickPitch, 0.0f, DeltaTime, 14.0f);

	// Rhythmic reload dip & roll so reload is super clear even when running at full speed!
	const float ReloadProg = GetReloadProgress();
	const float ReloadTilt = bIsReloading ? (-34.0f * FMath::Sin(ReloadProg * UE_PI)) : 0.0f;
	const float ReloadRoll = bIsReloading ? (-26.0f * FMath::Sin(ReloadProg * UE_PI)) : 0.0f;

	const FRotator ControlRot = GetControlRotation();
	const float LocalPitch = FMath::Clamp(FRotator::NormalizeAxis(ControlRot.Pitch), -78.0f, 78.0f);

	// Keep weapon VISIBLE & FIREABLE while sliding! Only hide during Roll!
	const bool bHideForRoll = !bFirstPersonMode && (RollTimer > 0.0f);
	if (!EquippedSpec.StaticMeshPath.IsEmpty())
	{
		EquippedStaticMesh->SetVisibility(!bHideForRoll);
	}
	else if (!EquippedSpec.SkeletalMeshPath.IsEmpty())
	{
		EquippedSkeletalMesh->SetVisibility(!bHideForRoll);
	}

	if (bFirstPersonMode)
	{
		const FVector BaseLoc = bIsAiming ? FVector(34.0f, 6.0f, 52.0f) : FVector(32.0f, 16.0f, 48.0f);
		WeaponAnchor->SetRelativeLocation(BaseLoc + FVector(RecoilKickOffset, 0.0f, 0.0f));
		WeaponAnchor->SetRelativeRotation(FRotator(LocalPitch + RecoilKickPitch + ReloadTilt, 0.0f, ReloadRoll));
	}
	else
	{
		const FRotator AimWorldRot(LocalPitch + RecoilKickPitch + ReloadTilt, ControlRot.Yaw, ReloadRoll);
		WeaponAnchor->SetWorldRotation(AimWorldRot);
	}
}

ASkyDroneActor* AMercenaryCharacter::GetActiveAttackingDrone() const
{
	return CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetActiveAttackingDrone() : nullptr;
}

int32 AMercenaryCharacter::GetActiveSkyDroneCount() const
{
	return CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetActiveDroneCount() : 0;
}

int32 AMercenaryCharacter::GetTotalDronesDowned() const
{
	return CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetTotalDronesDowned() : LocalDronesDowned;
}

int32 AMercenaryCharacter::GetDifficultyLevel() const
{
	return CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetDifficultyLevel() : 0;
}

int32 AMercenaryCharacter::GetDifficultyProgressInTier() const
{
	return CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetStreakProgressInTier() : 0;
}

float AMercenaryCharacter::GetDifficultyUpToastAlpha() const
{
	return CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetDifficultyUpToastAlpha() : 0.0f;
}

void AMercenaryCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DeltaTime > 0.0001f)
	{
		SmoothedFPS = FMath::Lerp(SmoothedFPS, FMath::Clamp(1.0f / DeltaTime, 1.0f, 999.0f), 0.10f);
	}
	if (SaveToastTimer > 0.0f) SaveToastTimer -= DeltaTime;
	if (bMenuOpen) return;

	// 1. Safe-zone check, +10 HP/s healing inside Shooting Range, and exit notification
	bIsInsideRangeCached = IsInsideShootingRange();
	if (bIsInsideRangeCached)
	{
		if (CurrentHealth < MaxHealth)
		{
			CurrentHealth = FMath::Min(MaxHealth, CurrentHealth + 10.0f * DeltaTime);
		}
	}
	else if (bWasInsideRange && CachedRangeManager.IsValid())
	{
		CachedRangeManager->NotifyPlayerExitedRange();
	}
	bWasInsideRange = bIsInsideRangeCached;

	// 2. Movement input (WASD + Smooth Ease-Out Tactical Slide + Roll)
	if (SlideTimer > 0.0f)
	{
		SlideTimer -= DeltaTime;
		AddMovementInput(ActionMoveDir, 1.0f);
	}
	else if (RollTimer > 0.0f)
	{
		RollTimer -= DeltaTime;
		AddMovementInput(ActionMoveDir, 1.0f);
	}
	else if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		float Fwd = 0.0f;
		float Rt = 0.0f;
		if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) Fwd += 1.0f;
		if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) Fwd -= 1.0f;
		if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) Rt += 1.0f;
		if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) Rt -= 1.0f;

		LastMoveFwd = Fwd;
		LastMoveRight = Rt;

		const FRotator YawRot(0.0f, GetControlRotation().Yaw, 0.0f);
		const FVector FwdDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector RtDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

		if (!FMath::IsNearlyZero(Fwd)) AddMovementInput(FwdDir, Fwd);
		if (!FMath::IsNearlyZero(Rt)) AddMovementInput(RtDir, Rt);
	}

	// Speed tuned per state (smooth ease-out slide speed!)
	float TargetSpeed = 480.0f;
	if (SlideTimer > 0.0f)
	{
		const float SlideAlpha = FMath::Clamp(SlideTimer / SlideDuration, 0.0f, 1.0f);
		TargetSpeed = FMath::Lerp(480.0f, 880.0f, SlideAlpha);
	}
	else if (RollTimer > 0.0f) TargetSpeed = 620.0f;
	else if (bIsAiming) TargetSpeed = 290.0f;
	else if (bIsSprinting) TargetSpeed = 720.0f;
	GetCharacterMovement()->MaxWalkSpeed = TargetSpeed;

	// 4. Enhanced Top-Right Over-The-Shoulder Camera (upper half of Bandit cleanly framed on left!)
	const float SlideCamZ = (SlideTimer > 0.0f) ? (-30.0f * FMath::Clamp(SlideTimer / 0.25f, 0.0f, 1.0f)) : 0.0f;
	const float SlideFOV = (SlideTimer > 0.0f) ? 7.0f : 0.0f;

	const float TargetArmLen = bFirstPersonMode ? 0.0f : (bIsAiming ? 176.0f : 250.0f);
	const FVector TargetOffset = bFirstPersonMode
		? FVector(12.0f, 0.0f, 64.0f + SlideCamZ)
		: (bIsAiming
			? FVector(0.0f, 52.0f, 72.0f + SlideCamZ) // Clean top-right shoulder framing showing upper half!
			: FVector(0.0f, 54.0f, 70.0f + SlideCamZ));
	const float TargetFOV = (bIsAiming ? EquippedSpec.ADSFOV : 86.0f) + SlideFOV;

	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArmLen, DeltaTime, 12.0f);
	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, TargetOffset, DeltaTime, 12.0f);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 12.0f));

	// 5. Animations & Hand-Locked Gun
	UpdateCharacterAnimation(DeltaTime);
	UpdateWeaponHandAttachment(DeltaTime);

	// 7. Timers & Automatic Fire (works during Slide too!)
	if (FireCooldown > 0.0f) FireCooldown -= DeltaTime;
	if (DamageFlashTimer > 0.0f) DamageFlashTimer -= DeltaTime;
	if (RespawnToastTimer > 0.0f) RespawnToastTimer -= DeltaTime;
	if (HitMarkerTimer > 0.0f) HitMarkerTimer -= DeltaTime;
	if (KillMarkerTimer > 0.0f) KillMarkerTimer -= DeltaTime;
	if (HeadshotToastTimer > 0.0f) HeadshotToastTimer -= DeltaTime;
	if (KillToastTimer > 0.0f) KillToastTimer -= DeltaTime;

	if (bIsReloading)
	{
		ReloadTimer -= DeltaTime;
		if (ReloadTimer <= 0.0f) FinishReload();
	}
	else if (bIsFiring && bHasWeapon && EquippedSpec.bAutomatic && FireCooldown <= 0.0f)
	{
		TryFireShot();
	}

	if (MuzzleFlashTimer > 0.0f)
	{
		MuzzleFlashTimer -= DeltaTime;
		MuzzleFlashLight->SetIntensity(MuzzleFlashTimer > 0.0f ? 28000.0f : 0.0f);
	}

	const float TargetSpread = !bHasWeapon ? 10.0f : (bIsAiming ? 5.5f : (GetVelocity().Size2D() > 50.0f ? 19.0f : 13.0f));
	CurrentCrosshairSpreadPx = FMath::FInterpTo(CurrentCrosshairSpreadPx, TargetSpread, DeltaTime, 12.0f);

	UpdateFocusedPickup();
}
