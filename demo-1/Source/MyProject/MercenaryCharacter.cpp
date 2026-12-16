#include "MercenaryCharacter.h"
#include "WeaponPickupActor.h"
#include "SkyDroneActor.h"
#include "SkyDroneSpawner.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InputComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "DrawDebugHelpers.h"
#include "InputCoreTypes.h"

AMercenaryCharacter::AMercenaryCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// Tactical shooter orientation: character faces camera yaw so aiming & shooting feel crisp
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->JumpZVelocity = 560.0f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 480.0f;

	// Configure Military Mercenary Bandit mesh
	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -94.0f));
	GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

	// Over-the-shoulder tactical camera boom
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 230.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 58.0f, 72.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(86.0f);

	// Aim-stabilized weapon mount anchored at right shoulder height
	WeaponAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponAnchor"));
	WeaponAnchor->SetupAttachment(RootComponent);
	WeaponAnchor->SetRelativeLocation(FVector(26.0f, 22.0f, 44.0f));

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

	// Load Military Mercenary Bandit skeletal mesh & AnimBP
	if (USkeletalMesh* BanditMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/MilitaryMercenaryBandit/Meshes/SK_Bandit.SK_Bandit")))
	{
		GetMesh()->SetSkeletalMesh(BanditMesh);
	}

	if (UClass* AnimClass = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/MilitaryMercenaryBandit/Animations/Demo/ThirdPerson_AnimBP.ThirdPerson_AnimBP_C")))
	{
		GetMesh()->SetAnimInstanceClass(AnimClass);
	}

	// Ensure mouse is captured in game mode for immediate shooting controls
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = false;
	}

	// Cache sky drone spawner for live HUD counts
	if (AActor* FoundSpawner = UGameplayStatics::GetActorOfClass(GetWorld(), ASkyDroneSpawner::StaticClass()))
	{
		CachedDroneSpawner = Cast<ASkyDroneSpawner>(FoundSpawner);
	}
}

void AMercenaryCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!PlayerInputComponent) return;

	// Direct key bindings guarantee 100% reliable input without fragile project INI dependencies
	PlayerInputComponent->BindAxisKey(EKeys::MouseX, this, &AMercenaryCharacter::TurnMouse);
	PlayerInputComponent->BindAxisKey(EKeys::MouseY, this, &AMercenaryCharacter::LookUpMouse);

	// Continuous WASD/Arrow movement is handled via PlayerController key state in Tick
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ACharacter::Jump);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Released, this, &ACharacter::StopJumping);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &AMercenaryCharacter::OnSprintPressed);
	PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &AMercenaryCharacter::OnSprintReleased);

	PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &AMercenaryCharacter::OnInteractPressed);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AMercenaryCharacter::OnFirePressed);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &AMercenaryCharacter::OnFireReleased);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AMercenaryCharacter::OnAimPressed);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &AMercenaryCharacter::OnAimReleased);
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &AMercenaryCharacter::OnReloadPressed);
	PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &AMercenaryCharacter::OnToggleViewPressed);
}

void AMercenaryCharacter::TurnMouse(float Value)
{
	const float Sens = bIsAiming ? 0.55f : 1.0f;
	AddControllerYawInput(Value * Sens);
}

void AMercenaryCharacter::LookUpMouse(float Value)
{
	const float Sens = bIsAiming ? 0.55f : 1.0f;
	AddControllerPitchInput(-Value * Sens);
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

void AMercenaryCharacter::OnFirePressed()
{
	bIsFiring = true;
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
}

void AMercenaryCharacter::EquipWeaponFromSpec(const FWeaponSpec& Spec)
{
	EquippedSpec = Spec;
	bHasWeapon = true;
	bIsReloading = false;
	ReloadTimer = 0.0f;
	FireCooldown = 0.12f;
	CurrentAmmo = Spec.MaxAmmo;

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

	if (USoundBase* EquipSnd = LoadObject<USoundBase>(nullptr, *Spec.EquipSoundPath))
	{
		UGameplayStatics::PlaySound2D(this, EquipSnd, 0.8f);
	}
}

void AMercenaryCharacter::StartReload()
{
	if (!bHasWeapon || bIsReloading) return;

	bIsReloading = true;
	ReloadTimer = EquippedSpec.ReloadDuration;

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
	RecoilKickOffset = -7.5f;
	RecoilKickPitch = FMath::Min(RecoilKickPitch + EquippedSpec.RecoilPitch * 2.4f, 9.0f);
	MuzzleFlashTimer = 0.045f;
	CurrentCrosshairSpreadPx = FMath::Min(CurrentCrosshairSpreadPx + 7.5f, 34.0f);

	// Subtle camera recoil impulse
	AddControllerPitchInput(-EquippedSpec.RecoilPitch * (bIsAiming ? 0.55f : 0.85f));
	AddControllerYawInput(FMath::FRandRange(-EquippedSpec.RecoilYaw, EquippedSpec.RecoilYaw) * (bIsAiming ? 0.5f : 1.0f));

	// Sound
	if (!EquippedSpec.FireSoundPath.IsEmpty())
	{
		if (USoundBase* FireSnd = LoadObject<USoundBase>(nullptr, *EquippedSpec.FireSoundPath))
		{
			UGameplayStatics::PlaySoundAtLocation(this, FireSnd, GetActorLocation(), 0.95f);
		}
	}

	// Muzzle flash particle & light
	const FVector MuzzleWorldLoc = WeaponAnchor->GetComponentTransform().TransformPosition(EquippedSpec.MuzzlePivotOffset);
	const FRotator AimRot = GetControlRotation();
	if (UParticleSystem* MuzzleFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_AssaultRifleMuzzle.P_AssaultRifleMuzzle")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), MuzzleFX, MuzzleWorldLoc, AimRot, FVector(0.55f));
	}

	// Perform accurate camera-raycast per pellet
	const FVector CamLoc = FollowCamera->GetComponentLocation();
	const FVector CamForward = FollowCamera->GetForwardVector();
	const float SpreadDeg = bIsAiming ? EquippedSpec.ADSSpreadDeg : EquippedSpec.HipSpreadDeg;
	const float SpreadRad = FMath::DegreesToRadians(SpreadDeg);
	const float TraceRange = 22000.0f; // 220 meters so even far sky drones are cleanly in range!

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.bTraceComplex = false;

	bool bAnyHitDrone = false;
	bool bAnyKilledDrone = false;

	for (int32 Pellet = 0; Pellet < FMath::Max(1, EquippedSpec.PelletsPerShot); ++Pellet)
	{
		const FVector ShotDir = (SpreadRad > 0.0001f)
			? FMath::VRandCone(CamForward, SpreadRad)
			: CamForward;

		const FVector TraceEnd = CamLoc + ShotDir * TraceRange;
		FHitResult Hit;
		const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, CamLoc, TraceEnd, ECC_Visibility, QueryParams);

		const FVector ImpactPoint = bHit ? Hit.ImpactPoint : TraceEnd;
		SpawnTracerVisual(MuzzleWorldLoc, ImpactPoint);

		if (bHit && Hit.GetActor())
		{
			if (ASkyDroneActor* Drone = Cast<ASkyDroneActor>(Hit.GetActor()))
			{
				bAnyHitDrone = true;
				if (Drone->ApplyBulletDamage(EquippedSpec.DroneDamage, Hit.ImpactPoint, ShotDir, GetController()))
				{
					bAnyKilledDrone = true;
				}
			}
			else
			{
				// Also apply standard Unreal point damage so Shooting Range Target_BP and other actors react!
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
					UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactFX, Hit.ImpactPoint, Hit.ImpactNormal.Rotation(), FVector(0.85f));
				}
			}
		}
	}

	if (bAnyHitDrone)
	{
		HitMarkerTimer = 0.22f;
	}
	if (bAnyKilledDrone)
	{
		KillMarkerTimer = 0.45f;
		KillToastTimer = 1.8f;
		++LocalDronesDowned;
	}

	// Auto-reload seamlessly when magazine hits 0
	if (CurrentAmmo <= 0)
	{
		StartReload();
	}
}

void AMercenaryCharacter::SpawnTracerVisual(const FVector& Start, const FVector& End)
{
	if (UWorld* World = GetWorld())
	{
		// Crisp golden tracer streak visible from barrel to sky drone
		DrawDebugLine(World, Start, End, FColor(255, 215, 110), false, 0.07f, 0, 1.8f);
	}
}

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

		// Favor the weapon closest to center of the player's view & feet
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
	if (Best)
	{
		Best->SetHighlighted(true);
	}
}

int32 AMercenaryCharacter::GetActiveSkyDroneCount() const
{
	return CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetActiveDroneCount() : 0;
}

int32 AMercenaryCharacter::GetTotalDronesDowned() const
{
	return CachedDroneSpawner.IsValid() ? CachedDroneSpawner->GetTotalDronesDowned() : LocalDronesDowned;
}

void AMercenaryCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. Direct polled WASD / Arrow movement (immune to missing axis mappings)
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		float Fwd = 0.0f;
		float Rt = 0.0f;
		if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) Fwd += 1.0f;
		if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) Fwd -= 1.0f;
		if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) Rt += 1.0f;
		if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) Rt -= 1.0f;

		const FRotator YawRot(0.0f, GetControlRotation().Yaw, 0.0f);
		const FVector FwdDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector RtDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

		if (!FMath::IsNearlyZero(Fwd)) AddMovementInput(FwdDir, Fwd);
		if (!FMath::IsNearlyZero(Rt)) AddMovementInput(RtDir, Rt);
	}

	// Walk/Sprint/ADS movement speed
	const float TargetSpeed = bIsAiming ? 270.0f : (bIsSprinting ? 720.0f : 480.0f);
	GetCharacterMovement()->MaxWalkSpeed = TargetSpeed;

	// 2. Smooth Camera Boom & ADS FOV interpolation
	const float TargetArmLen = bFirstPersonMode ? 0.0f : (bIsAiming ? 120.0f : 230.0f);
	const FVector TargetOffset = bFirstPersonMode
		? FVector(12.0f, 0.0f, 66.0f)
		: (bIsAiming ? FVector(0.0f, 44.0f, 68.0f) : FVector(0.0f, 58.0f, 72.0f));
	const float TargetFOV = bIsAiming ? EquippedSpec.ADSFOV : 86.0f;

	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArmLen, DeltaTime, 12.0f);
	CameraBoom->SocketOffset = FMath::VInterpTo(CameraBoom->SocketOffset, TargetOffset, DeltaTime, 12.0f);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaTime, 12.0f));

	// 3. Weapon Anchor tracks aim pitch smoothly (so aiming up at sky drones aims the gun up!)
	RecoilKickOffset = FMath::FInterpTo(RecoilKickOffset, 0.0f, DeltaTime, 18.0f);
	RecoilKickPitch = FMath::FInterpTo(RecoilKickPitch, 0.0f, DeltaTime, 14.0f);

	const float ReloadTilt = bIsReloading ? (-38.0f * FMath::Sin(GetReloadProgress() * UE_PI)) : 0.0f;
	const FRotator ControlRot = GetControlRotation();
	const float LocalPitch = FMath::Clamp(FRotator::NormalizeAxis(ControlRot.Pitch), -80.0f, 80.0f);

	const FVector BaseAnchorLoc = bFirstPersonMode
		? (bIsAiming ? FVector(34.0f, 6.0f, 52.0f) : FVector(32.0f, 16.0f, 48.0f))
		: (bIsAiming ? FVector(32.0f, 20.0f, 50.0f) : FVector(26.0f, 24.0f, 42.0f));

	WeaponAnchor->SetRelativeLocation(BaseAnchorLoc + FVector(RecoilKickOffset, 0.0f, 0.0f));
	WeaponAnchor->SetRelativeRotation(FRotator(LocalPitch + RecoilKickPitch + ReloadTilt, 0.0f, bIsReloading ? -18.0f : 0.0f));

	// 4. Timers & firing
	if (FireCooldown > 0.0f) FireCooldown -= DeltaTime;

	if (bIsReloading)
	{
		ReloadTimer -= DeltaTime;
		if (ReloadTimer <= 0.0f)
		{
			FinishReload();
		}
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

	if (HitMarkerTimer > 0.0f) HitMarkerTimer -= DeltaTime;
	if (KillMarkerTimer > 0.0f) KillMarkerTimer -= DeltaTime;
	if (KillToastTimer > 0.0f) KillToastTimer -= DeltaTime;

	// Dynamic crosshair bloom
	const float TargetSpread = !bHasWeapon ? 10.0f : (bIsAiming ? 6.0f : (GetVelocity().Size2D() > 50.0f ? 20.0f : 13.0f));
	CurrentCrosshairSpreadPx = FMath::FInterpTo(CurrentCrosshairSpreadPx, TargetSpread, DeltaTime, 12.0f);

	// 5. Find nearby table gun for [E] prompt
	UpdateFocusedPickup();
}
