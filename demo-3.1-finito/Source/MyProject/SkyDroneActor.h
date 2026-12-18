// ============================================================================
// SkyDroneActor.h — Autonomous Sky Drone & Kamikaze Attack AI (Demo 2.7)
// Project: Caza el Cielo ("Hunt the Sky")
//
// Implements a 3-state finite state machine (FSM) for aerial targets:
//   1. Patrol         — Smooth 3D waypoint navigation with sinusoidal bobbing
//                       and banking roll/pitch orientation.
//   2. TelegraphAlert — Stops hovering for 2.0s, faces the player, pulses a
//                       high-intensity crimson beacon light, and plays sirens.
//   3. DiveAttack     — Homing kamikaze dive toward the player; explodes on
//                       proximity/obstacle hit dealing -15 HP outside safe zone.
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
class AMercenaryCharacter;

UENUM(BlueprintType)
enum class EDroneDistanceBand : uint8
{
	Close = 0,
	Middle = 1,
	Far = 2
};

UENUM(BlueprintType)
enum class EDroneBehaviorState : uint8
{
	Patrol = 0,
	TelegraphAlert = 1,
	DiveAttack = 2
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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drone")
	EDroneBehaviorState BehaviorState = EDroneBehaviorState::Patrol;

	void InitializeDrone(ASkyDroneSpawner* InSpawner, EDroneDistanceBand InBand, bool bUseLegacyVariant);

	void BeginAttackTelegraph(AMercenaryCharacter* TargetPlayer);
	void AbortAttackToPatrol();

	bool IsAttacking() const { return BehaviorState != EDroneBehaviorState::Patrol; }
	float GetTelegraphTimeRemaining() const { return TelegraphTimer; }

	// Returns true if this hit destroyed the drone
	bool ApplyBulletDamage(float DamageAmount, const FVector& HitLocation, const FVector& ShotDirection, AController* InstigatorController);

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	void PickNewWaypoint();
	void ExplodeAndRespawn(bool bKamikazeImpact);
	void SetupVisuals(bool bUseLegacyVariant);
	void SetBeaconVisual(const FLinearColor& Color, float LightIntensity, float OrbScale);

	UPROPERTY()
	TWeakObjectPtr<ASkyDroneSpawner> OwnerSpawner;

	UPROPERTY()
	TWeakObjectPtr<AMercenaryCharacter> AttackTarget;

	UPROPERTY()
	UMaterialInstanceDynamic* BeaconDynMat = nullptr;

	FVector CurrentWaypoint = FVector::ZeroVector;
	FVector CurrentVelocity = FVector::ZeroVector;
	FVector DiveDirection = FVector::ZeroVector;
	float MoveSpeed = 420.0f;
	float BobPhase = 0.0f;
	float BobAmp = 35.0f;
	float HitFlashTimer = 0.0f;
	float WaypointWaitTimer = 0.0f;
	float TelegraphTimer = 0.0f;
	float TelegraphBeepCooldown = 0.0f;
	float DiveElapsed = 0.0f;
	bool bDestroyed = false;
	FLinearColor BaseBeaconColor = FLinearColor(0.15f, 0.85f, 1.0f);
};
