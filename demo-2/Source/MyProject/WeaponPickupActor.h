// ============================================================================
// WeaponPickupActor.h — Interactive Shooting Range Desk Weapon Actor
// Project: Caza el Cielo ("Hunt the Sky")
//
// Represents a physical firearm resting flat on the Shooting Range desk.
// Features an overlap proximity sphere, dynamic warm highlight point light
// that pulses when focused by the player, and a 3D-to-2D screen projection
// anchor for the floating [ E ] equip prompt.
// ============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponTypes.h"
#include "WeaponPickupActor.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;
class USphereComponent;
class UPointLightComponent;

UCLASS(Blueprintable)
class MYPROJECT_API AWeaponPickupActor : public AActor
{
	GENERATED_BODY()

public:
	AWeaponPickupActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	EWeaponPreset WeaponPreset = EWeaponPreset::AR4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	float InteractRadius = 260.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* RootPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* WeaponStaticMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USkeletalMeshComponent* WeaponSkeletalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* InteractSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* HighlightLight;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void ApplyPresetVisuals();

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	FWeaponSpec GetWeaponSpec() const;

	void SetHighlighted(bool bHighlight);

	FVector GetPromptWorldLocation() const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	bool bIsHighlighted = false;
	float BaseLightIntensity = 120.0f;
};
