// ============================================================================
// SkyDroneSpawner.cpp — Polar Sky Sector Sampling & Endless Drone Respawn
// ============================================================================
#include "SkyDroneSpawner.h"
#include "TimerManager.h"
#include "Engine/World.h"

ASkyDroneSpawner::ASkyDroneSpawner()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void ASkyDroneSpawner::BeginPlay()
{
	Super::BeginPlay();

	for (int32 i = 0; i < TargetActiveDrones; ++i)
	{
		const EDroneDistanceBand Band = static_cast<EDroneDistanceBand>(i % 3);
		SpawnDroneInBand(Band);
	}
}

// Converts polar sky coordinates (Yaw angle, Radial distance, Altitude Z) into
// a 3D world-space point within the requested Close / Middle / Far visibility arc.
FVector ASkyDroneSpawner::GenerateRandomSkyPoint(EDroneDistanceBand Band) const
{
	FVector2D RadRange = MiddleRadiusRange;
	FVector2D HeightRange = MiddleHeightRange;

	switch (Band)
	{
	case EDroneDistanceBand::Close:
		RadRange = CloseRadiusRange;
		HeightRange = CloseHeightRange;
		break;
	case EDroneDistanceBand::Middle:
		RadRange = MiddleRadiusRange;
		HeightRange = MiddleHeightRange;
		break;
	case EDroneDistanceBand::Far:
		RadRange = FarRadiusRange;
		HeightRange = FarHeightRange;
		break;
	}

	const float YawDeg = SkySectorCenterYaw + FMath::FRandRange(-SkySectorHalfAngleDeg, SkySectorHalfAngleDeg);
	const float YawRad = FMath::DegreesToRadians(YawDeg);
	const float Radius = FMath::FRandRange(RadRange.X, RadRange.Y);
	const float Height = FMath::FRandRange(HeightRange.X, HeightRange.Y);

	return GetActorLocation() + FVector(FMath::Cos(YawRad) * Radius, FMath::Sin(YawRad) * Radius, Height);
}

void ASkyDroneSpawner::SpawnDroneInBand(EDroneDistanceBand Band)
{
	UWorld* World = GetWorld();
	if (!World) return;

	const FVector SpawnLoc = GenerateRandomSkyPoint(Band);
	const FRotator SpawnRot(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASkyDroneActor* NewDrone = World->SpawnActor<ASkyDroneActor>(ASkyDroneActor::StaticClass(), SpawnLoc, SpawnRot, Params);
	if (NewDrone)
	{
		const bool bUseLegacy = ((SpawnCounter++) % 3 == 2);
		NewDrone->InitializeDrone(this, Band, bUseLegacy);
		ActiveDrones.Add(NewDrone);
	}
}

void ASkyDroneSpawner::NotifyDroneDestroyed(ASkyDroneActor* DestroyedDrone, EDroneDistanceBand Band)
{
	++TotalDronesDowned;

	ActiveDrones.RemoveAll([DestroyedDrone](const TWeakObjectPtr<ASkyDroneActor>& Ptr)
	{
		return !Ptr.IsValid() || Ptr.Get() == DestroyedDrone;
	});

	++PendingRespawns;
	FTimerHandle TimerHandle;
	FTimerDelegate RespawnDel;
	RespawnDel.BindLambda([WeakThis = TWeakObjectPtr<ASkyDroneSpawner>(this), Band]()
	{
		if (WeakThis.IsValid())
		{
			WeakThis->PendingRespawns = FMath::Max(0, WeakThis->PendingRespawns - 1);
			if (WeakThis->GetActiveDroneCount() < WeakThis->TargetActiveDrones)
			{
				WeakThis->SpawnDroneInBand(Band);
			}
		}
	});

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(TimerHandle, RespawnDel, RespawnDelaySeconds, false);
	}
}

int32 ASkyDroneSpawner::GetActiveDroneCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ASkyDroneActor>& Ptr : ActiveDrones)
	{
		if (Ptr.IsValid()) ++Count;
	}
	return Count;
}

void ASkyDroneSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Periodically verify 15 drones remain active in the sky
	SafetyCheckTimer += DeltaTime;
	if (SafetyCheckTimer >= 2.0f)
	{
		SafetyCheckTimer = 0.0f;
		ActiveDrones.RemoveAll([](const TWeakObjectPtr<ASkyDroneActor>& Ptr) { return !Ptr.IsValid(); });

		const int32 Missing = TargetActiveDrones - (ActiveDrones.Num() + PendingRespawns);
		for (int32 i = 0; i < Missing; ++i)
		{
			const EDroneDistanceBand Band = static_cast<EDroneDistanceBand>((SpawnCounter + i) % 3);
			SpawnDroneInBand(Band);
		}
	}
}
