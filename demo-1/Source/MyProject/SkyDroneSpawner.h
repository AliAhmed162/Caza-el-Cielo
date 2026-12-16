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

	// Total active sky drones maintained endlessly
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm")
	int32 TargetActiveDrones = 15;

	// Sky arc center yaw in degrees (direction the open sky faces from the shooting range)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm")
	float SkySectorCenterYaw = -110.0f;

	// Half-angle of the sky arc in degrees (wide panoramic arc so all 15 drones are easily spotted)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm")
	float SkySectorHalfAngleDeg = 72.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone Swarm")
	float RespawnDelaySeconds = 0.85f;

	// Distance band ranges (cm)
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

	void NotifyDroneDestroyed(ASkyDroneActor* DestroyedDrone, EDroneDistanceBand Band);

	UFUNCTION(BlueprintCallable, Category = "Drone Swarm")
	int32 GetActiveDroneCount() const;

	UFUNCTION(BlueprintCallable, Category = "Drone Swarm")
	int32 GetTotalDronesDowned() const { return TotalDronesDowned; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void SpawnDroneInBand(EDroneDistanceBand Band);

	UPROPERTY()
	TArray<TWeakObjectPtr<ASkyDroneActor>> ActiveDrones;

	int32 TotalDronesDowned = 0;
	int32 PendingRespawns = 0;
	int32 SpawnCounter = 0;
	float SafetyCheckTimer = 0.0f;
};
