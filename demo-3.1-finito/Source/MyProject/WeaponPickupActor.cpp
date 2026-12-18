// ============================================================================
// WeaponPickupActor.cpp — Desk Weapon Visuals, Transforms & Pulsing Highlight
// ============================================================================
#include "WeaponPickupActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"

AWeaponPickupActor::AWeaponPickupActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RootPivot"));
	SetRootComponent(RootPivot);

	WeaponStaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponStaticMesh"));
	WeaponStaticMesh->SetupAttachment(RootPivot);
	WeaponStaticMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponStaticMesh->SetCastShadow(true);

	WeaponSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponSkeletalMesh"));
	WeaponSkeletalMesh->SetupAttachment(RootPivot);
	WeaponSkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponSkeletalMesh->SetCastShadow(true);

	InteractSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractSphere"));
	InteractSphere->SetupAttachment(RootPivot);
	InteractSphere->SetSphereRadius(InteractRadius);
	InteractSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	HighlightLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("HighlightLight"));
	HighlightLight->SetupAttachment(RootPivot);
	HighlightLight->SetRelativeLocation(FVector(0.0f, 0.0f, 24.0f));
	HighlightLight->SetLightColor(FLinearColor(1.0f, 0.72f, 0.25f));
	HighlightLight->SetAttenuationRadius(110.0f);
	HighlightLight->SetIntensity(180.0f);
	HighlightLight->SetCastShadows(false);
}

void AWeaponPickupActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (InteractSphere)
	{
		InteractSphere->SetSphereRadius(InteractRadius);
	}
	ApplyPresetVisuals();
}

void AWeaponPickupActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyPresetVisuals();
}

// Loads the preset's Static or Skeletal mesh and applies its local 3D transform
// (translation Z-lift, Pitch/Roll flat table rotation, and scale) so every gun
// sits flush on the desk regardless of its authoring coordinate axis.
void AWeaponPickupActor::ApplyPresetVisuals()
{
	const FWeaponSpec Spec = FWeaponCatalog::GetSpec(WeaponPreset);

	WeaponStaticMesh->SetStaticMesh(nullptr);
	WeaponSkeletalMesh->SetSkeletalMesh(nullptr);

	if (!Spec.StaticMeshPath.IsEmpty())
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Spec.StaticMeshPath))
		{
			WeaponStaticMesh->SetStaticMesh(Mesh);
			WeaponStaticMesh->SetRelativeLocation(FVector(0.0f, 0.0f, Spec.TableZLift));
			WeaponStaticMesh->SetRelativeRotation(Spec.TableRotation);
			WeaponStaticMesh->SetRelativeScale3D(Spec.EquipScale);
			WeaponStaticMesh->SetVisibility(true);
		}
		WeaponSkeletalMesh->SetVisibility(false);
	}
	else if (!Spec.SkeletalMeshPath.IsEmpty())
	{
		if (USkeletalMesh* SkMesh = LoadObject<USkeletalMesh>(nullptr, *Spec.SkeletalMeshPath))
		{
			WeaponSkeletalMesh->SetSkeletalMesh(SkMesh);
			WeaponSkeletalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, Spec.TableZLift));
			WeaponSkeletalMesh->SetRelativeRotation(Spec.TableRotation);
			WeaponSkeletalMesh->SetRelativeScale3D(Spec.EquipScale);
			WeaponSkeletalMesh->SetVisibility(true);
		}
		WeaponStaticMesh->SetVisibility(false);
	}
}

FWeaponSpec AWeaponPickupActor::GetWeaponSpec() const
{
	return FWeaponCatalog::GetSpec(WeaponPreset);
}

void AWeaponPickupActor::SetHighlighted(bool bHighlight)
{
	bIsHighlighted = bHighlight;
}

FVector AWeaponPickupActor::GetPromptWorldLocation() const
{
	return GetActorLocation() + FVector(0.0f, 0.0f, 28.0f);
}

// Smoothly animates the warm point light intensity using a sinusoidal pulse
// when the player looks near this weapon, providing clear visual focus feedback.
void AWeaponPickupActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HighlightLight)
	{
		const float TargetIntensity = bIsHighlighted
			? (900.0f + 250.0f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.0f))
			: BaseLightIntensity;
		HighlightLight->SetIntensity(FMath::FInterpTo(HighlightLight->Intensity, TargetIntensity, DeltaTime, 10.0f));
	}
}
