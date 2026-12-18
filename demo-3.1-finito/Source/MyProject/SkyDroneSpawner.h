// ============================================================================
// SkyDroneSpawner.h — Endless 15-Drone Swarm, Scaling Difficulty & Save Sync
// Project: Caza el Cielo — Demo 2.7 Finito
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SkyDroneActor.h"
#include "SkyDroneSpawner.generated.h"

UCLASS(Blueprintable)
class MYPROJECT_API ASkyDroneSpawner : public AActor
{
	GENERATED_BODY()

public:
	ASkyDroneSpawner();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm")
	int32 TargetActiveDrones = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm")
	float SkySectorCenterYaw = -105.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm")
	float SkySectorHalfAngleDeg = 78.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm")
	float RespawnDelaySeconds = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm|Bands")
	FVector2D CloseRadiusRange = FVector2D(1300.0f, 2600.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm|Bands")
	FVector2D MiddleRadiusRange = FVector2D(2900.0f, 5200.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm|Bands")
	FVector2D FarRadiusRange = FVector2D(5600.0f, 8800.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm|Bands")
	FVector2D CloseHeightRange = FVector2D(450.0f, 950.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm|Bands")
	FVector2D MiddleHeightRange = FVector2D(850.0f, 1750.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm|Bands")
	FVector2D FarHeightRange = FVector2D(1350.0f, 2650.0f);

	FVector GenerateRandomSkyPoint(EDroneDistanceBand Band) const;

	void NotifyDroneDestroyed(ASkyDroneActor* DestroyedDrone, EDroneDistanceBand Band, bool bKilledByPlayer = true);

	// Difficulty & Save/Load State API
	void ResetDifficulty(bool bResetTotalKills = false);
	void RestoreSavedProgress(int32 InDifficultyLevel, int32 InStreakDronesDowned, int32 InTotalDronesDowned);
	void AbortAllActiveAttacks();

	int32 GetDifficultyLevel() const { return DifficultyLevel; }
	int32 GetStreakDronesDowned() const { return StreakDronesDowned; }
	int32 GetStreakProgressInTier() const { return StreakDronesDowned % 10; }
	float GetDifficultyUpToastAlpha() const { return FMath::Clamp(DifficultyUpToastTimer / 2.4f, 0.0f, 1.0f); }
	float GetCurrentDiveSpeed() const;

	UFUNCTION(BlueprintCallable, Category = "Drone Swarm")
	int32 GetActiveDroneCount() const;

	UFUNCTION(BlueprintCallable, Category = "Drone Swarm")
	int32 GetTotalDronesDowned() const { return TotalDronesDowned; }

	ASkyDroneActor* GetActiveAttackingDrone() const;
	int32 GetActiveAttackingDroneCount() const;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void SpawnDroneInBand(EDroneDistanceBand Band);
	void TryLaunchRandomDroneAttack();
	float ComputeNextAttackInterval() const;

	UPROPERTY()
	TArray<TWeakObjectPtr<ASkyDroneActor>> ActiveDrones;

	int32 TotalDronesDowned = 0;
	int32 StreakDronesDowned = 0;
	int32 DifficultyLevel = 0;
	float DifficultyUpToastTimer = 0.0f;

	int32 PendingRespawns = 0;
	int32 SpawnCounter = 0;
	float SafetyCheckTimer = 0.0f;
	float AttackCooldownTimer = 8.0f;
};
