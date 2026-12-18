// ============================================================================
// ShootingRangeManager.h — Indoor Shooting Range Safe Zone & 30s Challenge
// Project: Caza el Cielo ("Hunt the Sky")
//
// Manages the Indoor Shooting Range embedded inside Scrapopolis:
//   - Axis-Aligned Bounding Box (AABB) Safe Zone detection (+10 HP/s healing,
//     safe zone damage protection)
//   - 30-second Moving-Target Challenge ([F] start, [G] static distance)
//   - Smooth constant-velocity 3D target translation along depth (+X) & lateral (Y)
//   - Geometric Headshot vs. Body hit detection via bounding-box projection
//   - Live & 10-second post-round Accuracy, Headshots, Ammo, and Score tracking
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShootingRangeManager.generated.h"

USTRUCT()
struct FManagedRangeTarget
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<AActor> TargetActor;

	FVector BaseLocation = FVector::ZeroVector;
	FVector CurrentGoalOffset = FVector::ZeroVector;
	float MoveSpeed = 240.0f;
	float RetargetTimer = 0.0f;
};

UCLASS(Blueprintable)
class MYPROJECT_API AShootingRangeManager : public AActor
{
	GENERATED_BODY()

public:
	AShootingRangeManager();

	// Exact Indoor Shooting Range room safe-zone bounds (world coordinates in Level_Scrapopolis_Demo)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting Range|Safe Zone")
	FVector RangeRoomMin = FVector(46060.0f, -3965.0f, -23560.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting Range|Safe Zone")
	FVector RangeRoomMax = FVector(48600.0f, -3030.0f, -22750.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting Range|Challenge")
	float ChallengeDuration = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting Range|Challenge")
	float ResultsDisplayDuration = 10.0f;

	// Lane movement bounds relative to each target's base position (+X = deeper downrange, Y = left/right in lane)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting Range|Challenge")
	FVector2D DepthOffsetRange = FVector2D(260.0f, 1520.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shooting Range|Challenge")
	float LateralHalfRange = 46.0f;

	// Safe zone queries
	bool IsLocationInsideRange(const FVector& WorldLoc) const;
	bool IsNearFiringLine(const FVector& WorldLoc) const;

	// Controls (bound to F and G so E never conflicts with desk weapon pickups!)
	void StartChallenge();
	void CycleStaticDistance();
	void NotifyPlayerExitedRange();

	// Shot & Hit Tracking
	void RecordShotFired();
	// Returns true if HitActor was a range target; sets bOutHeadshot accordingly
	bool HandleTargetHit(AActor* HitActor, UPrimitiveComponent* HitComp, const FVector& HitPoint, bool& bOutHeadshot);

	// HUD Getters
	bool IsChallengeActive() const { return bChallengeActive; }
	float GetTimeRemaining() const { return TimeRemaining; }
	bool IsShowingResults() const { return bShowingResults; }
	float GetResultsAlpha() const;
	int32 GetAmmoUsed() const { return AmmoUsed; }
	int32 GetTargetHits() const { return TargetHits; }
	int32 GetHeadshots() const { return HeadshotCount; }
	int32 GetScore() const { return TotalScore; }
	float GetAccuracyPercent() const;
	FString GetStaticDistanceLabel() const;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void DiscoverRangeActors();
	void PickNewTargetGoal(FManagedRangeTarget& T);
	void FinishChallenge();

	UPROPERTY()
	TArray<FManagedRangeTarget> Targets;

	bool bChallengeActive = false;
	float TimeRemaining = 0.0f;

	bool bShowingResults = false;
	float ResultsTimer = 0.0f;

	int32 AmmoUsed = 0;
	int32 TargetHits = 0;
	int32 HeadshotCount = 0;
	int32 TotalScore = 0;

	// Manual static distance preset when not in challenge (0=Close 5m, 1=Medium 10m, 2=Far 15m)
	int32 StaticDistancePreset = 0;
	float DesiredStaticDepth = 450.0f;
};
