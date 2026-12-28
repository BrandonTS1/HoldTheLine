#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BloodPuddleActor.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class HOLDTHELINE_API ABloodPuddleActor : public AActor
{
	GENERATED_BODY()

public:
	ABloodPuddleActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitPuddle(float Radius);
	static bool CanSpawnPuddle();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Blood")
	TObjectPtr<UStaticMeshComponent> PuddleMesh;

	UPROPERTY(VisibleAnywhere, Category = "Blood")
	TObjectPtr<UStaticMeshComponent> SplashMesh;

	UPROPERTY(VisibleAnywhere, Category = "Blood")
	TObjectPtr<UStaticMeshComponent> StainMeshB;

	UPROPERTY(VisibleAnywhere, Category = "Blood")
	TObjectPtr<UStaticMeshComponent> StainMeshC;

	UPROPERTY(VisibleAnywhere, Category = "Blood")
	TObjectPtr<UStaticMeshComponent> CoreMesh;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> DropletMeshes;

	UPROPERTY(ReplicatedUsing = OnRep_Puddle)
	float PuddleRadius = 26.f;

	UFUNCTION()
	void OnRep_Puddle();

	void ApplyPuddleVisuals();
	void SpawnDroplets();
	void UpdateSpray(float DeltaSeconds);
	UMaterialInstanceDynamic* MakeBloodMID(UStaticMeshComponent* MeshComp, const FLinearColor& Color, float Opacity);
	UStaticMeshComponent* MakeBloodMesh(const FName& Name, UStaticMesh* MeshAsset);

	float SprayAge = 0.f;
	float SprayDuration = 0.48f;
	float StainGrow = 0.f;
	bool bSprayActive = false;
	bool bCountedLive = false;
	TArray<FVector> DropletVelocity;
	TArray<FVector> DropletOrigin;

	static int32 LivePuddleCount;
	static constexpr int32 MaxLivePuddles = 48;
};
