#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MusketSmokeActor.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class HOLDTHELINE_API AMusketSmokeActor : public AActor
{
	GENERATED_BODY()

public:
	AMusketSmokeActor();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	void InitPuff(const FVector& Velocity, float StartScale, float LifeSeconds, float InGrowScale = 2.6f);
	void SetFlash(bool bInFlash);

	static bool CanSpawnPuff();
	static int32 GetLivePuffCount() { return LivePuffCount; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Smoke")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Smoke")
	TObjectPtr<UStaticMeshComponent> HaloMesh;

	UPROPERTY(VisibleAnywhere, Category = "Smoke")
	TObjectPtr<UStaticMeshComponent> WispMesh;

	UPROPERTY(VisibleAnywhere, Category = "Smoke")
	TObjectPtr<UStaticMeshComponent> GroundMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CoreMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> HaloMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> WispMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> GroundMID;

	FVector DriftVelocity = FVector::ZeroVector;
	FVector Wind = FVector::ZeroVector;
	float Age = 0.f;
	float Lifetime = 1.15f;
	float BaseScale = 0.18f;
	float GrowScale = 2.6f;
	float SpinRate = 18.f;
	float Stretch = 1.f;
	bool bFlash = false;
	bool bCountedLive = false;

	void ApplySmokeMaterials();
	void UpdateSmokeVisuals(float Alpha);

	static int32 LivePuffCount;
	static constexpr int32 MaxLivePuffs = 110;
};
