// ============================================================================
// ShootingRangeManager.cpp — Target Discovery, AABB Safe Zone, Scoring & Motion
// ============================================================================
#include "ShootingRangeManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Sound/SoundBase.h"

AShootingRangeManager::AShootingRangeManager()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void AShootingRangeManager::BeginPlay()
{
	Super::BeginPlay();
	DiscoverRangeActors();
}

void AShootingRangeManager::DiscoverRangeActors()
{
	Targets.Empty();
	UWorld* World = GetWorld();
	if (!World) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor) continue;

		const FString ClassName = Actor->GetClass()->GetName();
		if (ClassName.Contains(TEXT("Target_BP")))
		{
			FManagedRangeTarget Managed;
			Managed.TargetActor = Actor;
			Managed.BaseLocation = Actor->GetActorLocation();
			Managed.CurrentGoalOffset = FVector(DesiredStaticDepth, 0.0f, 0.0f);
			Managed.MoveSpeed = FMath::FRandRange(220.0f, 360.0f);

			// Ensure all mesh components on Target_BP block visibility traces so bullets always register cleanly!
			TArray<UPrimitiveComponent*> Prims;
			Actor->GetComponents<UPrimitiveComponent>(Prims);
			for (UPrimitiveComponent* Prim : Prims)
			{
				if (Prim && Prim->GetName().Contains(TEXT("StaticMesh")))
				{
					Prim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					Prim->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
				}
			}

			Targets.Add(Managed);
		}
		else if (ClassName.Contains(TEXT("Control_BP")))
		{
			// Disable old Control_BP E-key input so it NEVER conflicts with desk weapon [E] pickups!
			Actor->bBlockInput = false;
			if (PC)
			{
				Actor->DisableInput(PC);
			}
			// Disable its trigger overlap collisions too so it doesn't show stale Blueprint prompts
			TArray<UPrimitiveComponent*> Prims;
			Actor->GetComponents<UPrimitiveComponent>(Prims);
			for (UPrimitiveComponent* Prim : Prims)
			{
				if (Prim && Prim->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Overlap)
				{
					Prim->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
				}
			}
		}
	}
}

// Axis-Aligned Bounding Box (AABB) containment test for the Indoor Shooting Range.
bool AShootingRangeManager::IsLocationInsideRange(const FVector& WorldLoc) const
{
	return WorldLoc.X >= RangeRoomMin.X && WorldLoc.X <= RangeRoomMax.X
		&& WorldLoc.Y >= RangeRoomMin.Y && WorldLoc.Y <= RangeRoomMax.Y
		&& WorldLoc.Z >= RangeRoomMin.Z && WorldLoc.Z <= RangeRoomMax.Z;
}

bool AShootingRangeManager::IsNearFiringLine(const FVector& WorldLoc) const
{
	// Inside the Shooting Range lobby/booth area
	return IsLocationInsideRange(WorldLoc) && WorldLoc.X <= 46750.0f;
}

void AShootingRangeManager::StartChallenge()
{
	if (Targets.Num() == 0)
	{
		DiscoverRangeActors();
	}

	bChallengeActive = true;
	bShowingResults = false;
	ResultsTimer = 0.0f;
	TimeRemaining = ChallengeDuration;

	AmmoUsed = 0;
	TargetHits = 0;
	HeadshotCount = 0;
	TotalScore = 0;

	for (FManagedRangeTarget& T : Targets)
	{
		PickNewTargetGoal(T);
	}

	if (USoundBase* StartSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_Beep.SC_Beep")))
	{
		UGameplayStatics::PlaySound2D(this, StartSnd, 0.9f, 1.15f);
	}
}

void AShootingRangeManager::CycleStaticDistance()
{
	if (bChallengeActive) return;

	if (Targets.Num() == 0)
	{
		DiscoverRangeActors();
	}

	StaticDistancePreset = (StaticDistancePreset + 1) % 3;
	switch (StaticDistancePreset)
	{
	case 0: DesiredStaticDepth = 450.0f; break;  // Close (~5m)
	case 1: DesiredStaticDepth = 950.0f; break;  // Medium (~10m)
	case 2: DesiredStaticDepth = 1480.0f; break; // Far (~15m)
	}

	for (FManagedRangeTarget& T : Targets)
	{
		T.CurrentGoalOffset = FVector(DesiredStaticDepth, 0.0f, 0.0f);
		T.MoveSpeed = 420.0f;
	}

	if (USoundBase* ServoSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_Servo.SC_Servo")))
	{
		UGameplayStatics::PlaySound2D(this, ServoSnd, 0.75f);
	}
}

void AShootingRangeManager::NotifyPlayerExitedRange()
{
	// Immediately clear post-challenge results GUI (and stop active challenge) if player leaves the room
	if (bShowingResults)
	{
		bShowingResults = false;
		ResultsTimer = 0.0f;
	}
	if (bChallengeActive)
	{
		bChallengeActive = false;
		TimeRemaining = 0.0f;
	}
}

void AShootingRangeManager::RecordShotFired()
{
	if (bChallengeActive)
	{
		++AmmoUsed;
	}
}

// Evaluates bullet impact coordinates against the target paper's world-space AABB
// to classify Headshots (top 32% & centered, +250 pts) vs. Body hits (+100 pts).
bool AShootingRangeManager::HandleTargetHit(AActor* HitActor, UPrimitiveComponent* HitComp, const FVector& HitPoint, bool& bOutHeadshot)
{
	bOutHeadshot = false;
	if (!HitActor) return false;

	const FString ClassName = HitActor->GetClass()->GetName();
	if (!ClassName.Contains(TEXT("Target_BP"))) return false;

	// Determine Headshot vs Body using exact world bounds of the target plane
	FVector BoundsOrigin = HitActor->GetActorLocation() + FVector(0.0f, 0.0f, -94.3f);
	FVector BoundsExtent(40.0f, 40.0f, 65.0f);
	if (HitComp)
	{
		BoundsOrigin = HitComp->Bounds.Origin;
		BoundsExtent = HitComp->Bounds.BoxExtent;
	}

	// Head region is the top ~32% of the paper silhouette, near the horizontal center
	const float HeadThresholdZ = BoundsOrigin.Z + BoundsExtent.Z * 0.34f;
	const float LateralDist = FMath::Abs(HitPoint.Y - BoundsOrigin.Y);
	const float HeadHalfWidth = FMath::Max(14.0f, BoundsExtent.Y * 0.42f);
	const bool bHeadshot = (HitPoint.Z >= HeadThresholdZ) && (LateralDist <= HeadHalfWidth);
	bOutHeadshot = bHeadshot;

	if (bChallengeActive)
	{
		++TargetHits;
		if (bHeadshot)
		{
			++HeadshotCount;
			TotalScore += 250;
		}
		else
		{
			TotalScore += 100;
		}
	}

	// Crisp feedback ping (higher pitch for headshots!)
	if (USoundBase* PingSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_Beep.SC_Beep")))
	{
		UGameplayStatics::PlaySoundAtLocation(this, PingSnd, HitPoint, 0.85f, bHeadshot ? 1.65f : 1.05f);
	}

	return true;
}

void AShootingRangeManager::PickNewTargetGoal(FManagedRangeTarget& T)
{
	const float NewDepth = FMath::FRandRange(DepthOffsetRange.X, DepthOffsetRange.Y);
	const float NewLateral = FMath::FRandRange(-LateralHalfRange, LateralHalfRange);
	T.CurrentGoalOffset = FVector(NewDepth, NewLateral, 0.0f);
	T.MoveSpeed = FMath::FRandRange(240.0f, 460.0f);
	T.RetargetTimer = FMath::FRandRange(0.9f, 2.1f);
}

void AShootingRangeManager::FinishChallenge()
{
	bChallengeActive = false;
	TimeRemaining = 0.0f;
	bShowingResults = true;
	ResultsTimer = ResultsDisplayDuration;

	// Return all targets neatly to center-lane ready position
	for (FManagedRangeTarget& T : Targets)
	{
		T.CurrentGoalOffset = FVector(DesiredStaticDepth, 0.0f, 0.0f);
		T.MoveSpeed = 380.0f;
	}

	if (USoundBase* DoneSnd = LoadObject<USoundBase>(nullptr, TEXT("/Game/AdvancedCompanionDroneSystem/Sounds/Cues/SC_CooldownEnd.SC_CooldownEnd")))
	{
		UGameplayStatics::PlaySound2D(this, DoneSnd, 0.95f);
	}
}

float AShootingRangeManager::GetResultsAlpha() const
{
	if (!bShowingResults || ResultsTimer <= 0.0f) return 0.0f;
	// Full opacity for 8.5s, then smooth 1.5s fade-out!
	return FMath::Clamp(ResultsTimer / 1.5f, 0.0f, 1.0f);
}

float AShootingRangeManager::GetAccuracyPercent() const
{
	if (AmmoUsed <= 0) return 0.0f;
	return FMath::Clamp((100.0f * (float)TargetHits) / (float)AmmoUsed, 0.0f, 100.0f);
}

FString AShootingRangeManager::GetStaticDistanceLabel() const
{
	switch (StaticDistancePreset)
	{
	case 0: return TEXT("CLOSE (5m)");
	case 1: return TEXT("MEDIUM (10m)");
	default: return TEXT("FAR (15m)");
	}
}

void AShootingRangeManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bChallengeActive)
	{
		TimeRemaining -= DeltaTime;
		if (TimeRemaining <= 0.0f)
		{
			FinishChallenge();
		}
	}
	else if (bShowingResults)
	{
		ResultsTimer -= DeltaTime;
		if (ResultsTimer <= 0.0f)
		{
			bShowingResults = false;
			ResultsTimer = 0.0f;
		}
	}

	// Smoothly move all 6 paper targets!
	for (FManagedRangeTarget& T : Targets)
	{
		AActor* Actor = T.TargetActor.Get();
		if (!Actor) continue;

		const FVector GoalWorld = T.BaseLocation + T.CurrentGoalOffset;
		const FVector CurLoc = Actor->GetActorLocation();
		const FVector NextLoc = FMath::VInterpConstantTo(CurLoc, GoalWorld, DeltaTime, T.MoveSpeed);
		Actor->SetActorLocation(NextLoc);

		if (bChallengeActive)
		{
			T.RetargetTimer -= DeltaTime;
			if (T.RetargetTimer <= 0.0f || FVector::DistSquared(NextLoc, GoalWorld) < 120.0f)
			{
				PickNewTargetGoal(T);
			}
		}
	}
}
