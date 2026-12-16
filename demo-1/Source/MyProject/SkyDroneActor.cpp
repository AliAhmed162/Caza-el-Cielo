#include "SkyDroneActor.h"
#include "SkyDroneSpawner.h"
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
	BeaconOrb->SetRelativeScale3D(FVector(0.28f, 0.28f, 0.28f));
	BeaconOrb->SetCastShadow(false);

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(HitSphere);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, -35.0f));
	BeaconLight->SetIntensity(4500.0f);
	BeaconLight->SetAttenuationRadius(900.0f);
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
	CurrentHealth = MaxHealth;
	bDestroyed = false;

	// Scale & speed tuned per distance band so Close, Middle, AND Far drones are all clearly spottable & fun to hit
	float VisualScale = 1.25f;
	float HitRadius = 85.0f;
	switch (DistanceBand)
	{
	case EDroneDistanceBand::Close:
		VisualScale = 1.15f;
		HitRadius = 82.0f;
		MoveSpeed = FMath::FRandRange(340.0f, 470.0f);
		BaseBeaconColor = FLinearColor(0.15f, 0.90f, 1.0f); // Cyan
		break;
	case EDroneDistanceBand::Middle:
		VisualScale = 1.40f;
		HitRadius = 96.0f;
		MoveSpeed = FMath::FRandRange(430.0f, 600.0f);
		BaseBeaconColor = FLinearColor(1.0f, 0.68f, 0.12f); // Steampunk Amber
		break;
	case EDroneDistanceBand::Far:
		VisualScale = 1.85f;
		HitRadius = 122.0f;
		MoveSpeed = FMath::FRandRange(520.0f, 740.0f);
		BaseBeaconColor = FLinearColor(1.0f, 0.32f, 0.10f); // High-vis Solar Orange
		break;
	}

	HitSphere->SetSphereRadius(HitRadius);
	DroneMesh->SetRelativeScale3D(FVector(VisualScale));
	BeaconLight->SetLightColor(BaseBeaconColor);
	BeaconLight->SetIntensity(DistanceBand == EDroneDistanceBand::Far ? 9500.0f : 5000.0f);

	SetupVisuals(bUseLegacyVariant);
	PickNewWaypoint();

	// Spawn deploy sound subtly
	if (USoundBase* DeploySnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_DroneDeploying.SC_DroneDeploying")))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeploySnd, GetActorLocation(), 0.45f);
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

	// Emissive visibility beacon orb underneath the drone so sky silhouettes stand out cleanly
	if (UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		BeaconOrb->SetStaticMesh(SphereMesh);
		if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial")))
		{
			UMaterialInstanceDynamic* DynMat = BeaconOrb->CreateDynamicMaterialInstance(0, BaseMat);
			if (DynMat)
			{
				DynMat->SetVectorParameterValue(TEXT("Color"), BaseBeaconColor * 14.0f);
			}
		}
	}

	// Hover engine loop
	if (USoundBase* LoopSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_EngineLoop.SC_EngineLoop")))
	{
		EngineAudio->SetSound(LoopSnd);
		if (DistanceBand == EDroneDistanceBand::Close)
		{
			EngineAudio->Play();
		}
	}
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

	// Hit flash decay
	if (HitFlashTimer > 0.0f)
	{
		HitFlashTimer -= DeltaTime;
		const bool bFlashing = HitFlashTimer > 0.0f;
		BeaconLight->SetLightColor(bFlashing ? FLinearColor(1.0f, 0.05f, 0.02f) : BaseBeaconColor);
		BeaconLight->SetIntensity(bFlashing ? 18000.0f : (DistanceBand == EDroneDistanceBand::Far ? 9500.0f : 5000.0f));
	}

	// Smooth sky patrol movement
	FVector Loc = GetActorLocation();
	FVector ToTarget = CurrentWaypoint - Loc;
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

	// Smooth banking rotation toward velocity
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

	// Visual & physical hit stagger feedback
	CurrentVelocity += ShotDirection.GetSafeNormal() * 260.0f;

	if (UParticleSystem* SparkFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_Sparks.P_Sparks")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SparkFX, HitLocation, (-ShotDirection).Rotation(), FVector(1.5f));
	}

	if (CurrentHealth > 0.0f)
	{
		if (USoundBase* HitSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_SCircuit1.SC_SCircuit1")))
		{
			UGameplayStatics::PlaySoundAtLocation(this, HitSnd, HitLocation, 0.85f);
		}
		return false;
	}

	ExplodeAndRespawn();
	return true;
}

float ASkyDroneActor::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	ApplyBulletDamage(DamageAmount, GetActorLocation(), FVector::UpVector, EventInstigator);
	return Actual;
}

void ASkyDroneActor::ExplodeAndRespawn()
{
	if (bDestroyed) return;
	bDestroyed = true;

	const FVector Loc = GetActorLocation();

	if (USoundBase* ExplodeSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_SmallExplosion.SC_SmallExplosion")))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplodeSnd, Loc, 1.15f);
	}

	if (UNiagaraSystem* DissolveFX = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Particles/NS_DissolveDrone.NS_DissolveDrone")))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), DissolveFX, Loc, GetActorRotation(), FVector(1.5f));
	}

	if (UParticleSystem* BoomFX = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/Voyager/Demo/Particles/P_Explosion.P_Explosion")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), BoomFX, Loc, FRotator::ZeroRotator, FVector(1.25f));
	}

	// Notify spawner so an endless replacement spawns automatically!
	if (OwnerSpawner.IsValid())
	{
		OwnerSpawner->NotifyDroneDestroyed(this, DistanceBand);
	}

	Destroy();
}
