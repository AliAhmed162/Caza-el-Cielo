// ============================================================================
// SkyDroneActor.cpp — 3D Aerial Flight Physics, Kamikaze FSM & Explosions
// ============================================================================
#include "SkyDroneActor.h"
#include "SkyDroneSpawner.h"
#include "MercenaryCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

ASkyDroneActor::ASkyDroneActor()
{
	PrimaryActorTick.bCanEverTick = true;

	HitSphere = CreateDefaultSubobject<USphereComponent>(TEXT("HitSphere"));
	HitSphere->SetSphereRadius(90.0f);
	HitSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HitSphere->SetCollisionObjectType(ECC_WorldDynamic);
	HitSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitSphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	HitSphere->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	SetRootComponent(HitSphere);

	DroneMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DroneMesh"));
	DroneMesh->SetupAttachment(HitSphere);
	DroneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DroneMesh->SetCastShadow(true);

	BeaconOrb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconOrb"));
	BeaconOrb->SetupAttachment(HitSphere);
	BeaconOrb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconOrb->SetRelativeLocation(FVector(0.0f, 0.0f, -26.0f));
	BeaconOrb->SetRelativeScale3D(FVector(0.30f, 0.30f, 0.30f));
	BeaconOrb->SetCastShadow(false);

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(HitSphere);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, -35.0f));
	BeaconLight->SetIntensity(4500.0f);
	BeaconLight->SetAttenuationRadius(1100.0f);
	BeaconLight->SetCastShadows(false);

	EngineAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineAudio"));
	EngineAudio->SetupAttachment(HitSphere);
	EngineAudio->bAutoActivate = false;
	EngineAudio->VolumeMultiplier = 0.35f;
}

void ASkyDroneActor::BeginPlay()
{
	Super::BeginPlay();
	CurrentHealth = MaxHealth;
	BobPhase = FMath::FRandRange(0.0f, UE_TWO_PI);

	if (DroneMesh && !DroneMesh->GetSkeletalMeshAsset())
	{
		SetupVisuals(false);
	}
}

void ASkyDroneActor::InitializeDrone(ASkyDroneSpawner* InSpawner, EDroneDistanceBand InBand, bool bUseLegacyVariant)
{
	OwnerSpawner = InSpawner;
	DistanceBand = InBand;
	BehaviorState = EDroneBehaviorState::Patrol;
	CurrentHealth = MaxHealth;
	bDestroyed = false;

	float VisualScale = 1.25f;
	float HitRadius = 85.0f;
	switch (DistanceBand)
	{
	case EDroneDistanceBand::Close:
		VisualScale = 1.15f;
		HitRadius = 84.0f;
		MoveSpeed = FMath::FRandRange(340.0f, 470.0f);
		BaseBeaconColor = FLinearColor(0.15f, 0.90f, 1.0f);
		break;
	case EDroneDistanceBand::Middle:
		VisualScale = 1.40f;
		HitRadius = 96.0f;
		MoveSpeed = FMath::FRandRange(430.0f, 600.0f);
		BaseBeaconColor = FLinearColor(1.0f, 0.68f, 0.12f);
		break;
	case EDroneDistanceBand::Far:
		VisualScale = 1.85f;
		HitRadius = 122.0f;
		MoveSpeed = FMath::FRandRange(520.0f, 740.0f);
		BaseBeaconColor = FLinearColor(1.0f, 0.40f, 0.14f);
		break;
	}

	HitSphere->SetSphereRadius(HitRadius);
	DroneMesh->SetRelativeScale3D(FVector(VisualScale));
	SetupVisuals(bUseLegacyVariant);
	SetBeaconVisual(BaseBeaconColor, DistanceBand == EDroneDistanceBand::Far ? 9500.0f : 5000.0f, 0.30f);
	PickNewWaypoint();

	if (USoundBase* DeploySnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_DroneDeploying.SC_DroneDeploying")))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeploySnd, GetActorLocation(), 0.40f);
	}
}

void ASkyDroneActor::SetupVisuals(bool bUseLegacyVariant)
{
	const TCHAR* MeshPath = bUseLegacyVariant
		? TEXT("/Game/AdvancedCompanionDroneSystem/Mesh/Drone/Legacy/SKM_LegacyDrone.SKM_LegacyDrone")
		: TEXT("/Game/AdvancedCompanionDroneSystem/Mesh/Drone/Aeris/SKM_AerisDrone.SKM_AerisDrone");

	const TCHAR* AnimPath = bUseLegacyVariant
		? TEXT("/Game/AdvancedCompanionDroneSystem/Mesh/Drone/Legacy/Animation/AnimationSequence/AS_DroneIdle.AS_DroneIdle")
		: TEXT("/Game/AdvancedCompanionDroneSystem/Mesh/Drone/Aeris/Animation/AnimationSequence/AS_Aeris_Idle.AS_Aeris_Idle");

	if (USkeletalMesh* SkMesh = LoadObject<USkeletalMesh>(nullptr, MeshPath))
	{
		DroneMesh->SetSkeletalMesh(SkMesh);
		DroneMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	}

	if (UAnimSequence* IdleAnim = LoadObject<UAnimSequence>(nullptr, AnimPath))
	{
		DroneMesh->PlayAnimation(IdleAnim, true);
	}

	if (UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		BeaconOrb->SetStaticMesh(SphereMesh);
		if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial")))
		{
			BeaconDynMat = BeaconOrb->CreateDynamicMaterialInstance(0, BaseMat);
		}
	}

	if (USoundBase* LoopSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_EngineLoop.SC_EngineLoop")))
	{
		EngineAudio->SetSound(LoopSnd);
		if (DistanceBand == EDroneDistanceBand::Close)
		{
			EngineAudio->Play();
		}
	}
}

void ASkyDroneActor::SetBeaconVisual(const FLinearColor& Color, float LightIntensity, float OrbScale)
{
	if (BeaconLight)
	{
		BeaconLight->SetLightColor(Color);
		BeaconLight->SetIntensity(LightIntensity);
	}
	if (BeaconOrb)
	{
		BeaconOrb->SetRelativeScale3D(FVector(OrbScale));
	}
	if (BeaconDynMat)
	{
		BeaconDynMat->SetVectorParameterValue(TEXT("Color"), Color * 18.0f);
	}
}

void ASkyDroneActor::BeginAttackTelegraph(AMercenaryCharacter* TargetPlayer)
{
	if (bDestroyed || !TargetPlayer || BehaviorState != EDroneBehaviorState::Patrol) return;

	AttackTarget = TargetPlayer;
	BehaviorState = EDroneBehaviorState::TelegraphAlert;
	TelegraphTimer = 2.0f;
	TelegraphBeepCooldown = 0.0f;
	CurrentVelocity = FVector::ZeroVector;

	if (USoundBase* LockSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_Target.SC_Target")))
	{
		UGameplayStatics::PlaySound2D(this, LockSnd, 0.95f, 1.15f);
	}
}

void ASkyDroneActor::AbortAttackToPatrol()
{
	if (BehaviorState == EDroneBehaviorState::Patrol) return;
	BehaviorState = EDroneBehaviorState::Patrol;
	AttackTarget = nullptr;
	TelegraphTimer = 0.0f;
	DiveElapsed = 0.0f;
	SetBeaconVisual(BaseBeaconColor, DistanceBand == EDroneDistanceBand::Far ? 9500.0f : 5000.0f, 0.30f);
	PickNewWaypoint();
}

void ASkyDroneActor::PickNewWaypoint()
{
	if (OwnerSpawner.IsValid())
	{
		CurrentWaypoint = OwnerSpawner->GenerateRandomSkyPoint(DistanceBand);
	}
	else
	{
		CurrentWaypoint = GetActorLocation() + FVector(
			FMath::FRandRange(-900.0f, 900.0f),
			FMath::FRandRange(-900.0f, 900.0f),
			FMath::FRandRange(-200.0f, 200.0f));
	}
}

void ASkyDroneActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDestroyed) return;

	// 1. TELEGRAPH ALERT STATE: Hover still for 2.0s with pulsing red beacon + siren
	if (BehaviorState == EDroneBehaviorState::TelegraphAlert)
	{
		AMercenaryCharacter* Player = AttackTarget.Get();
		if (!Player || Player->IsInsideShootingRange() || Player->IsMenuOpen())
		{
			AbortAttackToPatrol();
			return;
		}

		const FVector ToPlayer = (Player->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f)) - GetActorLocation();
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), ToPlayer.Rotation(), DeltaTime, 8.0f));

		const float Pulse = 0.55f + 0.45f * FMath::Sin(GetWorld()->GetTimeSeconds() * 22.0f);
		SetBeaconVisual(FLinearColor(1.0f, 0.03f, 0.02f), 22000.0f + 16000.0f * Pulse, 0.65f + 0.25f * Pulse);

		TelegraphBeepCooldown -= DeltaTime;
		if (TelegraphBeepCooldown <= 0.0f)
		{
			TelegraphBeepCooldown = 0.42f;
			if (USoundBase* BeepSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_Beep.SC_Beep")))
			{
				UGameplayStatics::PlaySound2D(this, BeepSnd, 0.72f, 1.45f);
			}
		}

		TelegraphTimer -= DeltaTime;
		if (TelegraphTimer <= 0.0f)
		{
			BehaviorState = EDroneBehaviorState::DiveAttack;
			DiveElapsed = 0.0f;
			DiveDirection = ToPlayer.GetSafeNormal();
			if (USoundBase* DiveSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_DroneWithdrawal.SC_DroneWithdrawal")))
			{
				UGameplayStatics::PlaySoundAtLocation(this, DiveSnd, GetActorLocation(), 1.1f, 1.35f);
			}
		}
		return;
	}

	// 2. DIVE ATTACK STATE: Homing kamikaze dive toward the player (-15 HP blast)
	if (BehaviorState == EDroneBehaviorState::DiveAttack)
	{
		AMercenaryCharacter* Player = AttackTarget.Get();
		if (!Player || Player->IsInsideShootingRange() || Player->IsMenuOpen())
		{
			AbortAttackToPatrol();
			return;
		}

		DiveElapsed += DeltaTime;
		const FVector TargetPos = Player->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f);
		const FVector ToTarget = TargetPos - GetActorLocation();
		const float DistToPlayer = ToTarget.Size();

		const FVector DesiredDir = ToTarget.GetSafeNormal();
		DiveDirection = FMath::VInterpNormalRotationTo(DiveDirection, DesiredDir, DeltaTime, 55.0f);

		const float DiveSpeed = OwnerSpawner.IsValid() ? OwnerSpawner->GetCurrentDiveSpeed() : 2250.0f;
		const FVector CurLoc = GetActorLocation();
		const FVector NextLoc = CurLoc + DiveDirection * DiveSpeed * DeltaTime;

		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
		const bool bHitWorld = GetWorld()->LineTraceSingleByChannel(Hit, CurLoc, NextLoc, ECC_Visibility, Params);

		SetActorLocation(bHitWorld ? Hit.ImpactPoint : NextLoc);
		SetActorRotation(DiveDirection.Rotation());
		SetBeaconVisual(FLinearColor(1.0f, 0.04f, 0.02f), 32000.0f, 0.80f);

		if (DistToPlayer <= 170.0f || bHitWorld || DiveElapsed >= 4.2f)
		{
			ExplodeAndRespawn(true);
		}
		return;
	}

	// 3. NORMAL SKY PATROL STATE
	if (HitFlashTimer > 0.0f)
	{
		HitFlashTimer -= DeltaTime;
		const bool bFlashing = HitFlashTimer > 0.0f;
		SetBeaconVisual(
			bFlashing ? FLinearColor(1.0f, 0.05f, 0.02f) : BaseBeaconColor,
			bFlashing ? 18000.0f : (DistanceBand == EDroneDistanceBand::Far ? 9500.0f : 5000.0f),
			bFlashing ? 0.52f : 0.30f);
	}

	const FVector Loc = GetActorLocation();
	const FVector ToTarget = CurrentWaypoint - Loc;
	const float Dist = ToTarget.Size();

	if (Dist < 220.0f)
	{
		WaypointWaitTimer += DeltaTime;
		if (WaypointWaitTimer > FMath::FRandRange(0.25f, 1.1f))
		{
			WaypointWaitTimer = 0.0f;
			PickNewWaypoint();
		}
	}

	const FVector DesiredDir = Dist > 1.0f ? (ToTarget / Dist) : GetActorForwardVector();
	const FVector DesiredVel = DesiredDir * MoveSpeed;
	CurrentVelocity = FMath::VInterpTo(CurrentVelocity, DesiredVel, DeltaTime, 1.8f);

	BobPhase += DeltaTime * 2.1f;
	FVector NextLoc = Loc + CurrentVelocity * DeltaTime;
	NextLoc.Z += FMath::Sin(BobPhase) * BobAmp * DeltaTime;
	SetActorLocation(NextLoc);

	if (CurrentVelocity.SizeSquared2D() > 100.0f)
	{
		FRotator TargetRot = CurrentVelocity.Rotation();
		TargetRot.Pitch = FMath::Clamp(CurrentVelocity.Z * 0.03f, -15.0f, 15.0f);
		const FVector RightVec = GetActorRightVector();
		const float LateralAccel = FVector::DotProduct((DesiredVel - CurrentVelocity), RightVec);
		TargetRot.Roll = FMath::Clamp(LateralAccel * 0.04f, -24.0f, 24.0f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaTime, 3.0f));
	}
}

bool ASkyDroneActor::ApplyBulletDamage(float DamageAmount, const FVector& HitLocation, const FVector& ShotDirection, AController* InstigatorController)
{
	if (bDestroyed || DamageAmount <= 0.0f) return false;

	CurrentHealth -= DamageAmount;
	HitFlashTimer = 0.25f;
	CurrentVelocity += ShotDirection.GetSafeNormal() * 260.0f;

	if (UParticleSystem* SparkFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_Sparks.P_Sparks")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SparkFX, HitLocation, (-ShotDirection).Rotation(), FVector(2.1f));
	}
	if (UParticleSystem* ImpactFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_Impact.P_Impact")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactFX, HitLocation, (-ShotDirection).Rotation(), FVector(1.35f));
	}

	if (CurrentHealth > 0.0f)
	{
		if (USoundBase* HitSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_SCircuit1.SC_SCircuit1")))
		{
			UGameplayStatics::PlaySoundAtLocation(this, HitSnd, HitLocation, 0.85f);
		}
		return false;
	}

	ExplodeAndRespawn(false);
	return true;
}

float ASkyDroneActor::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	ApplyBulletDamage(DamageAmount, GetActorLocation(), FVector::UpVector, EventInstigator);
	return Actual;
}

void ASkyDroneActor::ExplodeAndRespawn(bool bKamikazeImpact)
{
	if (bDestroyed) return;
	bDestroyed = true;

	const FVector Loc = GetActorLocation();

	if (USoundBase* ExplodeSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_SmallExplosion.SC_SmallExplosion")))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplodeSnd, Loc, bKamikazeImpact ? 1.35f : 1.15f);
	}

	if (UNiagaraSystem* DissolveFX = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Particles/NS_DissolveDrone.NS_DissolveDrone")))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), DissolveFX, Loc, GetActorRotation(), FVector(1.6f));
	}

	if (UParticleSystem* BoomFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_Explosion.P_Explosion")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), BoomFX, Loc, FRotator::ZeroRotator, FVector(bKamikazeImpact ? 1.8f : 1.25f));
	}

	if (bKamikazeImpact)
	{
		if (AMercenaryCharacter* Player = Cast<AMercenaryCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
		{
			if (!Player->IsInsideShootingRange() && !Player->IsMenuOpen() && FVector::Dist(Loc, Player->GetActorLocation()) <= 360.0f)
			{
				Player->ApplyDroneExplosionDamage(15.0f, Loc);
			}
		}
	}

	if (OwnerSpawner.IsValid())
	{
		OwnerSpawner->NotifyDroneDestroyed(this, DistanceBand, !bKamikazeImpact);
	}

	Destroy();
}
