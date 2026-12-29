#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactionTypes.h"
#include "BuildingActor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class AUnitCharacter;

UCLASS()
class HOLDTHELINE_API ABuildingActor : public AActor
{
	GENERATED_BODY()

public:
	ABuildingActor();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitializeBuilding(EFaction InFaction, EBuildingType InType, bool bStartComplete);
	void SetGhostPreview(bool bGhost, bool bValidPlacement);

	EFaction GetFaction() const { return Faction; }
	EBuildingType GetBuildingType() const { return BuildingType; }
	bool IsComplete() const { return bComplete; }
	bool IsDestroyed() const { return bDestroyed; }
	bool IsGhost() const { return bGhostPreview; }
	bool BlocksUnitMovement() const;
	float GetHealth() const { return Health; }
	float GetMaxHealth() const { return MaxHealth; }
	bool HasBeenDamaged() const { return bHasBeenDamaged; }
	float GetConstructionProgress() const { return ConstructionProgress; }
	FVector GetDropOffLocation() const;
	FVector GetSpawnLocation() const;
	FVector GetFootprintExtent() const;

	void AddConstructionWork(float Amount);
	void ApplyDamageAmount(float Amount);
	bool Demolish();
	bool QueueTrain(EUnitType UnitType);
	bool CanSetRallyPoint() const;
	void SetRallyPoint(const FVector& Location);
	void ClearGrassPad();
	bool HasRallyPoint() const { return bHasRallyPoint; }
	FVector GetRallyPoint() const { return RallyPoint; }
	void SetSelected(bool bSelected);
	bool IsSelected() const { return bSelected; }
	int32 CountAssignedWorkers() const;
	int32 CountPresentWorkers() const;
	bool CanAssignWorkers() const;
	int32 CountAssignedMedics() const;

	const TArray<EUnitType>& GetTrainQueue() const { return TrainQueue; }
	float GetTrainProgress() const { return TrainProgress; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "Building")
	TObjectPtr<UBoxComponent> CollisionBox;

	UPROPERTY(VisibleAnywhere, Category = "Building")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category = "Building")
	TObjectPtr<UStaticMeshComponent> SelectionRing;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> DetailMeshes;

	UPROPERTY(ReplicatedUsing = OnRep_BuildingState)
	EFaction Faction = EFaction::Continental;

	UPROPERTY(ReplicatedUsing = OnRep_BuildingState)
	EBuildingType BuildingType = EBuildingType::Headquarters;

	UPROPERTY(Replicated)
	float Health = 500.f;

	UPROPERTY(Replicated)
	float MaxHealth = 500.f;

	UPROPERTY(Replicated)
	bool bHasBeenDamaged = false;

	UPROPERTY(ReplicatedUsing = OnRep_BuildingState)
	float ConstructionProgress = 0.f;

	UPROPERTY()
	float BuildTime = 12.f;

	UPROPERTY(ReplicatedUsing = OnRep_BuildingState)
	bool bComplete = false;

	UPROPERTY(ReplicatedUsing = OnRep_BuildingState)
	bool bDestroyed = false;

	UPROPERTY()
	bool bGhostPreview = false;

	UPROPERTY()
	bool bSelected = false;

	UPROPERTY(Replicated)
	TArray<EUnitType> TrainQueue;

	UPROPERTY(Replicated)
	float TrainProgress = 0.f;

	UPROPERTY(Replicated)
	bool bHasRallyPoint = false;

	UPROPERTY(Replicated)
	FVector RallyPoint = FVector::ZeroVector;

	UPROPERTY()
	float FarmTimer = 0.f;

	UPROPERTY()
	float PowderTimer = 0.f;

	UPROPERTY()
	bool bFoundationSpawned = false;

	UPROPERTY()
	bool bGrassCleared = false;

	UFUNCTION()
	void OnRep_BuildingState();
	void ApplyVisuals();
	void ApplyBuildingMesh();
	void ClearDetailMeshes();
	UStaticMeshComponent* AddDetailMesh(const FVector& RelativeLocation, const FVector& Scale, const FLinearColor& Color, const FRotator& Rotation = FRotator::ZeroRotator);
	void ApplyFortificationVisuals();
	void ApplyConstructionStages();
	void ApplyDamageLook();
	void ApplyFarmFields();
	void SpawnFoundationGravel();
	void ApplyTrenchCollision();
	void ApplyHeadquartersCollision();
	void FinishConstruction();
	void SpawnTrainedUnit(EUnitType UnitType);
	AUnitCharacter* SpawnOneTrainedUnit(EUnitType UnitType, const FVector& Location);
	void HandleDestroyed();

	bool bUsingImportedMesh = false;
};
