#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactionTypes.h"
#include "SkirmishAI.generated.h"

class AHoldTheLineGameState;
class AUnitCharacter;
class ABuildingActor;
class AResourceNode;

UCLASS()
class HOLDTHELINE_API ASkirmishAI : public AActor
{
	GENERATED_BODY()

public:
	ASkirmishAI();

	virtual void Tick(float DeltaSeconds) override;

	void InitializeAI(EFaction InFaction);
	void SetDifficulty(EAIDifficulty InDifficulty);

protected:
	UPROPERTY()
	EFaction Faction = EFaction::British;
	EAIDifficulty Difficulty = EAIDifficulty::Medium;

	UPROPERTY()
	float ThinkTimer = 0.f;

	UPROPERTY()
	float MatchTime = 0.f;

	UPROPERTY()
	float AttackWaveTimer = 0.f;

	UPROPERTY()
	bool bAttacking = false;

	UPROPERTY()
	FVector MusterPoint = FVector::ZeroVector;

	UPROPERTY()
	FVector ContestPoint = FVector::ZeroVector;

	void Think();
	void AssignWorkers(AHoldTheLineGameState* GS);
	void AssignBurial(AHoldTheLineGameState* GS);
	void TryBuildEconomy(AHoldTheLineGameState* GS);
	void TryTrain(AHoldTheLineGameState* GS);
	void TryAttack(AHoldTheLineGameState* GS);
	void SetRallies(AHoldTheLineGameState* GS);
	bool HasBuilding(AHoldTheLineGameState* GS, EBuildingType Type) const;
	int32 CountBuildings(AHoldTheLineGameState* GS, EBuildingType Type) const;
	int32 CountUnits(AHoldTheLineGameState* GS, EUnitType Type) const;
	int32 CountMilitary(AHoldTheLineGameState* GS) const;
	int32 CountEnemyMilitaryNear(AHoldTheLineGameState* GS, const FVector& From, float Radius) const;
	ABuildingActor* FindBuilding(AHoldTheLineGameState* GS, EBuildingType Type) const;
	AResourceNode* FindNearestResource(EResourceType Type, const FVector& From) const;
	AResourceNode* FindNearestAnyResource(const FVector& From) const;
	bool TryPlaceBuilding(AHoldTheLineGameState* GS, EBuildingType Type, const FVector& Near);
	AUnitCharacter* FindIdleWorker(AHoldTheLineGameState* GS) const;
	void CollectMilitary(AHoldTheLineGameState* GS, TArray<AUnitCharacter*>& OutUnits) const;
	void OrderForce(AHoldTheLineGameState* GS, const TArray<AUnitCharacter*>& Units, const FVector& Destination, AActor* AttackTarget, bool bAttackMove);
	FVector PickContestPoint(AHoldTheLineGameState* GS) const;
};
