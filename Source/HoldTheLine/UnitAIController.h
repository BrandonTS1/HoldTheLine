#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "FactionTypes.h"
#include "UnitAIController.generated.h"

class AUnitCharacter;
class AActor;
class AResourceNode;

UCLASS()
class HOLDTHELINE_API AUnitAIController : public AAIController
{
	GENERATED_BODY()

public:
	AUnitAIController();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnPossess(APawn* InPawn) override;

	void MoveToWorld(const FVector& Destination);
	void SteerTo(const FVector& Destination, float AcceptRadius);

protected:
	UPROPERTY()
	TObjectPtr<AUnitCharacter> Unit;

	void UpdateIdle(float DeltaSeconds);
	void UpdateMove(float DeltaSeconds);
	void UpdateAttack(float DeltaSeconds);
	void UpdateGather(float DeltaSeconds);
	void UpdateBuild(float DeltaSeconds);
	void UpdateWork(float DeltaSeconds);
	void UpdateRecover(float DeltaSeconds);
	void UpdatePatrol(float DeltaSeconds);
	void UpdateHold(float DeltaSeconds);
	AActor* FindStanceEnemy() const;
	AResourceNode* FindNearestResource(EResourceType Type, const FVector& From) const;
	void TryFireAt(AActor* Target);
	bool IsInRange(const AActor* Target, float Range) const;
	AActor* ResolveAttackTarget() const;
};
