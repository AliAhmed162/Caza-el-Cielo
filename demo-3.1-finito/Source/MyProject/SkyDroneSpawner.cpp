// ============================================================================
// SkyDroneSpawner.cpp — Polar Sky Sector Sampling, Kamikaze Scaling & Save Sync
// ============================================================================
#include "SkyDroneSpawner.h"
#include "MercenaryCharacter.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ASkyDroneSpawner::ASkyDroneSpawner()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void ASkyDroneSpawner::BeginPlay()
{
	Super::BeginPlay();

	DifficultyLevel = 0;
	StreakDronesDowned = 0;
	AttackCooldownTimer = ComputeNextAttackInterval();

	for (int32 i = 0; i < TargetActiveDrones; ++i)
	{
		const EDroneDistanceBand Band = static_cast<EDroneDistanceBand>(i % 3);
		SpawnDroneInBand(Band);
	}
}

void ASkyDroneSpawner::AbortAllActiveAttacks()
{
	for (const TWeakObjectPtr<ASkyDroneActor>& Ptr : ActiveDrones)
	{
		if (Ptr.IsValid() && Ptr->IsAttacking())
		{
			Ptr->AbortAttackToPatrol();
		}
	}
}

void ASkyDroneSpawner::ResetDifficulty(bool bResetTotalKills)
{
	DifficultyLevel = 0;
	StreakDronesDowned = 0;
	if (bResetTotalKills)
	{
		TotalDronesDowned = 0;
	}
	DifficultyUpToastTimer = 0.0f;
	AttackCooldownTimer = ComputeNextAttackInterval();
	AbortAllActiveAttacks();
}

void ASkyDroneSpawner::RestoreSavedProgress(int32 InDifficultyLevel, int32 InStreakDronesDowned, int32 InTotalDronesDowned)
{
	DifficultyLevel = FMath::Max(0, InDifficultyLevel);
	StreakDronesDowned = FMath::Max(DifficultyLevel * 10, InStreakDronesDowned);
	TotalDronesDowned = FMath::Max(StreakDronesDowned, InTotalDronesDowned);
	DifficultyUpToastTimer = 0.0f;
	AttackCooldownTimer = ComputeNextAttackInterval();
	AbortAllActiveAttacks();
}

float ASkyDroneSpawner::ComputeNextAttackInterval() const
{
	const float MinDelay = FMath::Max(2.0f, 9.0f - DifficultyLevel * 1.4f);
	const float MaxDelay = FMath::Max(3.6f, 13.0f - DifficultyLevel * 1.6f);
	return FMath::FRandRange(MinDelay, MaxDelay);
}

float ASkyDroneSpawner::GetCurrentDiveSpeed() const
{
	return FMath::Clamp(2150.0f + DifficultyLevel * 180.0f, 2150.0f, 3250.0f);
}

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

void ASkyDroneSpawner::NotifyDroneDestroyed(ASkyDroneActor* DestroyedDrone, EDroneDistanceBand Band, bool bKilledByPlayer)
{
	if (bKilledByPlayer)
	{
		++TotalDronesDowned;
		++StreakDronesDowned;

		bool bShouldAutoSave = (StreakDronesDowned % 5 == 0);
		const int32 NewDiff = StreakDronesDowned / 10;
		if (NewDiff > DifficultyLevel)
		{
			DifficultyLevel = NewDiff;
			DifficultyUpToastTimer = 2.4f;
			bShouldAutoSave = true;

			if (USoundBase* AlertSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_Target.SC_Target")))
			{
				UGameplayStatics::PlaySound2D(this, AlertSnd, 0.85f, 1.25f);
			}
		}

		// Automatically save milestone progress so player can always resume at their reached difficulty level
		if (bShouldAutoSave)
		{
			if (AMercenaryCharacter* Player = Cast<AMercenaryCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
			{
				Player->SaveCurrentGame(true);
			}
		}
	}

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

ASkyDroneActor* ASkyDroneSpawner::GetActiveAttackingDrone() const
{
	for (const TWeakObjectPtr<ASkyDroneActor>& Ptr : ActiveDrones)
	{
		if (Ptr.IsValid() && Ptr->IsAttacking())
		{
			return Ptr.Get();
		}
	}
	return nullptr;
}

int32 ASkyDroneSpawner::GetActiveAttackingDroneCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ASkyDroneActor>& Ptr : ActiveDrones)
	{
		if (Ptr.IsValid() && Ptr->IsAttacking()) ++Count;
	}
	return Count;
}

void ASkyDroneSpawner::TryLaunchRandomDroneAttack()
{
	UWorld* World = GetWorld();
	if (!World) return;

	AMercenaryCharacter* Player = Cast<AMercenaryCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!Player || Player->IsInsideShootingRange() || Player->IsMenuOpen())
	{
		return;
	}

	const float AttackChance = FMath::Clamp(0.50f + DifficultyLevel * 0.14f, 0.50f, 1.0f);
	if (FMath::FRand() > AttackChance)
	{
		return;
	}

	const int32 MaxSimultaneousAttackers = (DifficultyLevel >= 4) ? 3 : ((DifficultyLevel >= 2) ? 2 : 1);
	if (GetActiveAttackingDroneCount() >= MaxSimultaneousAttackers)
	{
		return;
	}

	TArray<ASkyDroneActor*> Candidates;
	for (const TWeakObjectPtr<ASkyDroneActor>& Ptr : ActiveDrones)
	{
		if (Ptr.IsValid() && !Ptr->IsAttacking() && Ptr->DistanceBand != EDroneDistanceBand::Far)
		{
			Candidates.Add(Ptr.Get());
		}
	}
	if (Candidates.Num() == 0)
	{
		for (const TWeakObjectPtr<ASkyDroneActor>& Ptr : ActiveDrones)
		{
			if (Ptr.IsValid() && !Ptr->IsAttacking()) Candidates.Add(Ptr.Get());
		}
	}

	if (Candidates.Num() > 0)
	{
		ASkyDroneActor* Chosen = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
		Chosen->BeginAttackTelegraph(Player);
	}
}

void ASkyDroneSpawner::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DifficultyUpToastTimer > 0.0f)
	{
		DifficultyUpToastTimer -= DeltaTime;
	}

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

	AttackCooldownTimer -= DeltaTime;
	if (AttackCooldownTimer <= 0.0f)
	{
		TryLaunchRandomDroneAttack();
		AttackCooldownTimer = ComputeNextAttackInterval();
	}
}
