#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactionTypes.h"
#include "LineFormationManager.generated.h"

class AUnitCharacter;
class AHoldTheLineGameState;

enum class EFormationShape : uint8
{
	Column,
	BattleLine
};

USTRUCT()
struct FLineFormation
{
	GENERATED_BODY()

	int32 Id = INDEX_NONE;
	EFaction Faction = EFaction::Continental;
	EFormationShape Shape = EFormationShape::Column;
	TArray<TWeakObjectPtr<AUnitCharacter>> Units;
	TArray<TWeakObjectPtr<AUnitCharacter>> SlotOwners;
	FVector Anchor = FVector::ZeroVector;
	FVector Destination = FVector::ZeroVector;
	FVector Facing = FVector::ForwardVector;
	FVector LineStart = FVector::ZeroVector;
	FVector LineEnd = FVector::ZeroVector;
	TWeakObjectPtr<AActor> AttackTarget;
	bool bAttackMove = false;
	bool bAdvance = false;
	bool bPlayerDrawn = false;
	bool bEngaged = false;
	bool bHolding = false;
	bool bAssignedDrawn = false;
	EFormationShape AssignedShape = EFormationShape::Column;
	int32 AssignedCount = 0;
	float VolleyWait = 0.f;
	float LineSpeed = 300.f;
	TArray<FVector> QueuedDestinations;
	TArray<bool> QueuedAttackMoves;
};

UCLASS()
class HOLDTHELINE_API ALineFormationManager : public AActor
{
	GENERATED_BODY()

public:
	ALineFormationManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static ALineFormationManager* Get(const UWorld* World);

	bool ShouldUseLineFormation(const AUnitCharacter* Unit) const;
	int32 FormColumn(EFaction Faction, const TArray<AUnitCharacter*>& Units, const FVector& Destination, bool bAttackMove);
	int32 FormDrawnLine(EFaction Faction, const TArray<AUnitCharacter*>& Units, const FVector& LineStart, const FVector& LineEnd);
	int32 FormLine(EFaction Faction, const TArray<AUnitCharacter*>& Units, const FVector& Destination, AActor* AttackTarget, bool bAttackMove);
	void ReleaseUnit(AUnitCharacter* Unit);
	void ReleaseFaction(EFaction Faction);
	void HandleIdleAggro(AUnitCharacter* Unit, AActor* Enemy);
	bool IsUnitInFormation(const AUnitCharacter* Unit) const;
	int32 BattleFilesFor(int32 Count) const;
	int32 DrawnFilesFor(float Length, int32 Count) const;
	float DrawnSpacing() const { return 124.f; }
	void FitDrawnLine(FVector& LineStart, FVector& LineEnd, int32 Count) const;
	bool QueueFormationWaypoint(const TArray<AUnitCharacter*>& Units, const FVector& Destination, bool bAttackMove);
	bool SelectionSharesFormation(const TArray<AUnitCharacter*>& Units) const;

protected:
	TArray<FLineFormation> Formations;
	int32 NextFormationId = 1;
	float IdleScanTimer = 0.f;

	FLineFormation* FindFormation(int32 Id);
	const FLineFormation* FindFormation(int32 Id) const;
	void PruneFormation(FLineFormation& Formation);
	void DissolveFormation(int32 Id, bool bStopUnits);
	void UpdateFormation(FLineFormation& Formation, float DeltaSeconds);
	int32 BeginFormation(EFaction Faction, const TArray<AUnitCharacter*>& Units, FLineFormation& Formation);
	void AssignSlots(FLineFormation& Formation);
	void AssignColumnSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living);
	void AssignBattleSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living);
	void AssignDrawnSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living);
	void AssignOwnedSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living, const TArray<FVector>& Slots, const FVector& Facing);
	bool NeedsSlotRematch(const FLineFormation& Formation, const TArray<AUnitCharacter*>& Living) const;
	void AssignNearestSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living, const TArray<FVector>& Slots);
	void FillSlotGaps(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living, const TArray<FVector>& Slots);
	AActor* ChooseShotTarget(AUnitCharacter* Unit, AActor* Preferred) const;
	bool AdvanceFormationQueue(FLineFormation& Formation);
	int32 ColumnFilesFor(int32 Count) const;
	float DressError(const FLineFormation& Formation) const;
	float CohesionError(const FLineFormation& Formation) const;
	TArray<AUnitCharacter*> LivingUnits(const FLineFormation& Formation) const;
	void IssueFormationOrders(FLineFormation& Formation);
	void TryVolley(FLineFormation& Formation, float DeltaSeconds);
	void ScanIdleLines();
	AActor* ResolveTarget(const FLineFormation& Formation) const;
	AActor* FindFormationEnemy(const FLineFormation& Formation) const;
	AUnitCharacter* FindCloseEnemy(const FLineFormation& Formation, float Range, bool bPreferFighting = false) const;
	FVector ComputeCentroid(const FLineFormation& Formation) const;
	FVector SnapSlot(const FVector& Location) const;
	float AverageAttackRange(const FLineFormation& Formation) const;
	void SortUnitsForLine(FLineFormation& Formation) const;
	void SortLivingForLine(TArray<AUnitCharacter*>& Living, const FVector& Facing) const;
};
