// ============================================================================
// SkyDroneActor.h — Passive Autonomous Patrolling Sky Drone (Demo 2)
// Project: Caza el Cielo ("Hunt the Sky")
//
// Implements flying aerial targets distributed across Close, Middle, and Far
// sky bands above Scrapopolis:
//   - Smooth 3D waypoint patrol with sinusoidal hover bobbing & banking tilt
//   - Band-coded emissive beacon orb + point light for clear visibility
//   - Bullet hitscan damage, hit-flash, sparks, Niagara dissolve explosion,
//     and endless auto-respawn notification to ASkyDroneSpawner
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SkyDroneActor.generated.h"

class USphereComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UAudioComponent;
class UMaterialInstanceDynamic;
class ASkyDroneSpawner;

UENUM(BlueprintType)
enum class EDroneDistanceBand : uint8
{
	Close = 0,
	Middle = 1,
	Far = 2
};

UCLASS(Blueprintable)
class MYPROJECT_API ASkyDroneActor : public AActor
{
	GENERATED_BODY()

public:
	ASkyDroneActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* HitSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USkeletalMeshComponent* DroneMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* BeaconOrb;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* BeaconLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UAudioComponent* EngineAudio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Drone")
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone")
	float CurrentHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone")
	EDroneDistanceBand DistanceBand = EDroneDistanceBand::Middle;

	void InitializeDrone(ASkyDroneSpawner* InSpawner, EDroneDistanceBand InBand, bool bUseLegacyVariant);

	// Returns true if this hit destroyed the drone
	bool ApplyBulletDamage(float DamageAmount, const FVector& HitLocation, const FVector& ShotDirection, AController* InstigatorController);

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void PickNewWaypoint();
	void ExplodeAndRespawn();
	void SetupVisuals(bool bUseLegacyVariant);
	void SetBeaconVisual(const FLinearColor& Color, float LightIntensity, float OrbScale);

	UPROPERTY()
	TWeakObjectPtr<ASkyDroneSpawner> OwnerSpawner;

	UPROPERTY()
	UMaterialInstanceDynamic* BeaconDynMat = nullptr;

	FVector CurrentWaypoint = FVector::ZeroVector;
	FVector CurrentVelocity = FVector::ZeroVector;
	float MoveSpeed = 420.0f;
	float BobPhase = 0.0f;
	float BobAmp = 35.0f;
	float HitFlashTimer = 0.0f;
	float WaypointWaitTimer = 0.0f;
	bool bDestroyed = false;
	FLinearColor BaseBeaconColor = FLinearColor(0.15f, 0.85f, 1.0f);
};
