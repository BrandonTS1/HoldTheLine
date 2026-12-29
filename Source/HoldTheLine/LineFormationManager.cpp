#include "LineFormationManager.h"
#include "HoldTheLineGameState.h"
#include "UnitCharacter.h"
#include "BuildingActor.h"
#include "TerrainGround.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	bool FormationPathBlocked(const UWorld* World, const FVector& From, const FVector& To)
	{
		if (!World)
		{
			return false;
		}

		const float BuildingClearance = HoldTheLineTerrain::BuildingMoveClearance(42.f);
		const float TownClearance = HoldTheLineTerrain::TownMoveClearance(42.f);
		const float Dist = FVector::Dist2D(From, To);
		const int32 Steps = FMath::Max(1, FMath::CeilToInt(Dist / 80.f));
		for (int32 Step = 1; Step < Steps; ++Step)
		{
			const float T = float(Step) / float(Steps);
			const FVector Sample = FMath::Lerp(From, To, T);
			if (HoldTheLineTerrain::OverlapsMovementObstacle(World, Sample, BuildingClearance, TownClearance))
			{
				return true;
			}
		}
		return HoldTheLineTerrain::OverlapsMovementObstacle(World, To, BuildingClearance, TownClearance);
	}

	FVector2D RotateFormation2D(const FVector2D& Value, float YawDegrees)
	{
		const float Rad = FMath::DegreesToRadians(YawDegrees);
		const float CosYaw = FMath::Cos(Rad);
		const float SinYaw = FMath::Sin(Rad);
		return FVector2D(Value.X * CosYaw - Value.Y * SinYaw, Value.X * SinYaw + Value.Y * CosYaw);
	}

	void AddFormationNode(const UWorld* World, const FVector& From, const FVector& Candidate, float BuildingClearance, float TownClearance, TArray<FVector>& Nodes)
	{
		FVector Point = HoldTheLineTerrain::PushOutOfMovementObstacles(World, Candidate, BuildingClearance, TownClearance);
		Point.Z = From.Z;
		if (HoldTheLineTerrain::OverlapsMovementObstacle(World, Point, BuildingClearance, TownClearance))
		{
			return;
		}
		for (const FVector& Existing : Nodes)
		{
			if (FVector::Dist2D(Existing, Point) < 40.f)
			{
				return;
			}
		}
		Nodes.Add(Point);
	}

	void AddOrientedFormationCorners(const FVector& Center, const FVector& Footprint, float YawDegrees, float CornerPad, float Z, TArray<FVector>& OutCorners)
	{
		const FVector Extent = Footprint + FVector(CornerPad, CornerPad, 0.f);
		const FVector2D LocalPoints[8] = {
			FVector2D(Extent.X, Extent.Y),
			FVector2D(Extent.X, -Extent.Y),
			FVector2D(-Extent.X, Extent.Y),
			FVector2D(-Extent.X, -Extent.Y),
			FVector2D(Extent.X, 0.f),
			FVector2D(-Extent.X, 0.f),
			FVector2D(0.f, Extent.Y),
			FVector2D(0.f, -Extent.Y)
		};
		for (const FVector2D& Local : LocalPoints)
		{
			const FVector2D World = RotateFormation2D(Local, YawDegrees);
			OutCorners.Add(FVector(Center.X + World.X, Center.Y + World.Y, Z));
		}
	}

	FVector ChooseFormationSteerPoint(const UWorld* World, const FVector& From, const FVector& Destination)
	{
		if (!FormationPathBlocked(World, From, Destination))
		{
			return Destination;
		}

		const float BuildingClearance = HoldTheLineTerrain::BuildingMoveClearance(42.f);
		const float TownClearance = HoldTheLineTerrain::TownMoveClearance(42.f);
		TArray<FVector> Candidates;
		Candidates.Reserve(64);

		if (const AHoldTheLineGameState* GS = World ? World->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			const float CornerPad = HoldTheLineTerrain::BuildingCornerPad(42.f);
			for (ABuildingActor* Building : GS->GetBuildings())
			{
				if (!IsValid(Building) || !Building->BlocksUnitMovement())
				{
					continue;
				}

				const FVector Center = Building->GetActorLocation();
				if (FVector::Dist2D(From, Center) > 1400.f && FVector::Dist2D(Destination, Center) > 1400.f)
				{
					continue;
				}
				AddOrientedFormationCorners(Center, Building->GetFootprintExtent(), Building->GetActorRotation().Yaw, CornerPad, From.Z, Candidates);
			}
		}

		TArray<FVector> TownCenters;
		TArray<FVector> TownExtents;
		TArray<float> TownYaws;
		HoldTheLineTerrain::GetTownObstacles(World, TownCenters, TownExtents, TownYaws);
		const float TownPad = HoldTheLineTerrain::TownCornerPad(42.f);
		for (int32 Index = 0; Index < TownCenters.Num(); ++Index)
		{
			if (FVector::Dist2D(From, TownCenters[Index]) > 1400.f && FVector::Dist2D(Destination, TownCenters[Index]) > 1400.f)
			{
				continue;
			}
			const float Yaw = TownYaws.IsValidIndex(Index) ? TownYaws[Index] : 0.f;
			AddOrientedFormationCorners(TownCenters[Index], TownExtents[Index], Yaw, TownPad, From.Z, Candidates);
		}

		TArray<FVector> TownSites;
		TArray<float> TownRadii;
		HoldTheLineTerrain::GetTownSites(TownSites, TownRadii);
		for (int32 Index = 0; Index < TownSites.Num(); ++Index)
		{
			if (FVector::Dist2D(From, TownSites[Index]) > 1800.f && FVector::Dist2D(Destination, TownSites[Index]) > 1800.f)
			{
				continue;
			}

			Candidates.Add(FVector(TownSites[Index].X, TownSites[Index].Y, From.Z));
			const float Ring = (TownRadii.IsValidIndex(Index) ? TownRadii[Index] : 900.f) + 120.f;
			Candidates.Add(TownSites[Index] + FVector(Ring, 0.f, 0.f));
			Candidates.Add(TownSites[Index] + FVector(-Ring, 0.f, 0.f));
			Candidates.Add(TownSites[Index] + FVector(0.f, Ring, 0.f));
			Candidates.Add(TownSites[Index] + FVector(0.f, -Ring, 0.f));
		}

		const FVector Dir = (Destination - From).GetSafeNormal2D();
		const FVector Side(-Dir.Y, Dir.X, 0.f);
		for (int32 SideSign = -1; SideSign <= 1; SideSign += 2)
		{
			for (const float Lateral : { 320.f, 520.f, 760.f, 1040.f })
			{
				Candidates.Add(From + Side * float(SideSign) * Lateral + Dir * 220.f);
			}
		}

		TArray<FVector> Nodes;
		Nodes.Add(From);
		for (const FVector& Candidate : Candidates)
		{
			AddFormationNode(World, From, Candidate, BuildingClearance, TownClearance, Nodes);
			if (Nodes.Num() >= 64)
			{
				break;
			}
		}
		Nodes.Add(Destination);

		const int32 NodeCount = Nodes.Num();
		TArray<int32> Previous;
		TArray<float> Cost;
		TArray<uint8> Visited;
		Previous.Init(INDEX_NONE, NodeCount);
		Cost.Init(TNumericLimits<float>::Max(), NodeCount);
		Visited.Init(0, NodeCount);
		Cost[0] = 0.f;

		for (int32 Iter = 0; Iter < NodeCount; ++Iter)
		{
			int32 BestIndex = INDEX_NONE;
			float BestCost = TNumericLimits<float>::Max();
			for (int32 i = 0; i < NodeCount; ++i)
			{
				if (!Visited[i] && Cost[i] < BestCost)
				{
					BestCost = Cost[i];
					BestIndex = i;
				}
			}
			if (BestIndex == INDEX_NONE)
			{
				break;
			}
			Visited[BestIndex] = 1;
			if (BestIndex == NodeCount - 1)
			{
				break;
			}

			for (int32 Next = 1; Next < NodeCount; ++Next)
			{
				if (Visited[Next] || Next == BestIndex)
				{
					continue;
				}
				if (FormationPathBlocked(World, Nodes[BestIndex], Nodes[Next]))
				{
					continue;
				}

				const float StepCost = Cost[BestIndex] + FVector::Dist2D(Nodes[BestIndex], Nodes[Next]);
				if (StepCost < Cost[Next])
				{
					Cost[Next] = StepCost;
					Previous[Next] = BestIndex;
				}
			}
		}

		if (Previous[NodeCount - 1] != INDEX_NONE)
		{
			int32 Hop = NodeCount - 1;
			while (Previous[Hop] > 0)
			{
				Hop = Previous[Hop];
			}
			if (Hop > 0)
			{
				return Nodes[Hop];
			}
		}

		FVector BestStep = Destination;
		float BestScore = TNumericLimits<float>::Max();
		bool bFoundStep = false;
		for (int32 i = 1; i < NodeCount - 1; ++i)
		{
			if (FVector::Dist2D(From, Nodes[i]) < 80.f || FormationPathBlocked(World, From, Nodes[i]))
			{
				continue;
			}
			const float Score = FVector::Dist2D(From, Nodes[i]) + FVector::Dist2D(Nodes[i], Destination);
			if (!bFoundStep || Score < BestScore)
			{
				BestStep = Nodes[i];
				BestScore = Score;
				bFoundStep = true;
			}
		}
		return bFoundStep ? BestStep : Destination;
	}
}

ALineFormationManager::ALineFormationManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ALineFormationManager::BeginPlay()
{
	Super::BeginPlay();
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		GS->SetFormationManager(this);
	}
}

ALineFormationManager* ALineFormationManager::Get(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}
	if (const AHoldTheLineGameState* GS = World->GetGameState<AHoldTheLineGameState>())
	{
		if (ALineFormationManager* Manager = GS->GetFormationManager())
		{
			return Manager;
		}
	}
	for (TActorIterator<ALineFormationManager> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

bool ALineFormationManager::ShouldUseLineFormation(const AUnitCharacter* Unit) const
{
	if (!Unit || Unit->IsDead() || !Unit->CanFormLine())
	{
		return false;
	}
	const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	return !GS || GS->UsesLineDoctrine(Unit->GetFaction());
}

int32 ALineFormationManager::BeginFormation(EFaction Faction, const TArray<AUnitCharacter*>& Units, FLineFormation& Formation)
{
	TArray<AUnitCharacter*> LineUnits;
	for (AUnitCharacter* Unit : Units)
	{
		if (ShouldUseLineFormation(Unit) && Unit->GetFaction() == Faction)
		{
			LineUnits.AddUnique(Unit);
		}
	}
	if (LineUnits.Num() < 2)
	{
		return INDEX_NONE;
	}

	for (AUnitCharacter* Unit : LineUnits)
	{
		ReleaseUnit(Unit);
	}

	Formation.Id = NextFormationId++;
	Formation.Faction = Faction;
	for (AUnitCharacter* Unit : LineUnits)
	{
		Formation.Units.Add(Unit);
	}
	Formation.Anchor = ComputeCentroid(Formation);
	if (Formation.Facing.IsNearlyZero())
	{
		Formation.Facing = LineUnits[0]->GetActorForwardVector().GetSafeNormal2D();
	}
	if (Formation.Facing.IsNearlyZero())
	{
		Formation.Facing = FVector::ForwardVector;
	}
	SortUnitsForLine(Formation);
	return Formation.Id;
}

int32 ALineFormationManager::FormColumn(EFaction Faction, const TArray<AUnitCharacter*>& Units, const FVector& Destination, bool bAttackMove)
{
	FLineFormation Formation;
	Formation.Shape = EFormationShape::Column;
	Formation.bAttackMove = bAttackMove;
	Formation.bAdvance = false;
	Formation.bPlayerDrawn = false;
	Formation.Destination = Destination;
	if (BeginFormation(Faction, Units, Formation) == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	Formation.Destination = HoldTheLineTerrain::PushOutOfMovementObstacles(
		GetWorld(),
		Destination,
		HoldTheLineTerrain::BuildingMoveClearance(42.f),
		HoldTheLineTerrain::TownMoveClearance(42.f));
	Formation.Facing = (Formation.Destination - Formation.Anchor).GetSafeNormal2D();
	if (Formation.Facing.IsNearlyZero())
	{
		Formation.Facing = FVector::ForwardVector;
	}
	SortUnitsForLine(Formation);
	Formations.Add(Formation);
	FLineFormation& Added = Formations.Last();
	AssignSlots(Added);
	IssueFormationOrders(Added);
	return Added.Id;
}

int32 ALineFormationManager::FormDrawnLine(EFaction Faction, const TArray<AUnitCharacter*>& Units, const FVector& LineStart, const FVector& LineEnd)
{
	FLineFormation Formation;
	Formation.Shape = EFormationShape::BattleLine;
	Formation.bPlayerDrawn = true;
	Formation.bAdvance = false;
	Formation.bHolding = true;
	Formation.LineStart = SnapSlot(LineStart);
	Formation.LineEnd = SnapSlot(LineEnd);
	if (BeginFormation(Faction, Units, Formation) == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	FitDrawnLine(Formation.LineStart, Formation.LineEnd, Formation.Units.Num());
	const FVector Along = (Formation.LineEnd - Formation.LineStart).GetSafeNormal2D();
	FVector Facing(-Along.Y, Along.X, 0.f);
	const FVector Mid = (Formation.LineStart + Formation.LineEnd) * 0.5f;
	const FVector FromTroops = (Mid - Formation.Anchor).GetSafeNormal2D();
	if (!FromTroops.IsNearlyZero() && FVector::DotProduct(Facing, FromTroops) < 0.f)
	{
		Facing *= -1.f;
	}
	if (Facing.IsNearlyZero())
	{
		Facing = FVector::ForwardVector;
	}
	Formation.Facing = Facing;
	Formation.Anchor = Mid;
	Formation.Destination = Mid;
	SortUnitsForLine(Formation);
	Formations.Add(Formation);
	FLineFormation& Added = Formations.Last();
	AssignSlots(Added);
	IssueFormationOrders(Added);
	return Added.Id;
}

int32 ALineFormationManager::FormLine(EFaction Faction, const TArray<AUnitCharacter*>& Units, const FVector& Destination, AActor* AttackTarget, bool bAttackMove)
{
	FLineFormation Formation;
	Formation.Shape = EFormationShape::BattleLine;
	Formation.AttackTarget = AttackTarget;
	Formation.bAttackMove = bAttackMove || AttackTarget != nullptr;
	Formation.bAdvance = true;
	Formation.Destination = AttackTarget ? Destination : HoldTheLineTerrain::PushOutOfMovementObstacles(
		GetWorld(),
		Destination,
		HoldTheLineTerrain::BuildingMoveClearance(42.f),
		HoldTheLineTerrain::TownMoveClearance(42.f));
	if (BeginFormation(Faction, Units, Formation) == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	if (AttackTarget)
	{
		Formation.Facing = (AttackTarget->GetActorLocation() - Formation.Anchor).GetSafeNormal2D();
		const float StandOff = AverageAttackRange(Formation) * 0.62f;
		if (FVector::Dist2D(Formation.Anchor, AttackTarget->GetActorLocation()) > StandOff + 80.f)
		{
			Formation.Destination = AttackTarget->GetActorLocation() - Formation.Facing * StandOff;
		}
		else
		{
			Formation.Destination = Formation.Anchor;
			Formation.bHolding = true;
		}
	}
	else
	{
		Formation.Facing = (Formation.Destination - Formation.Anchor).GetSafeNormal2D();
	}
	if (Formation.Facing.IsNearlyZero())
	{
		Formation.Facing = FVector::ForwardVector;
	}

	Formations.Add(Formation);
	FLineFormation& Added = Formations.Last();
	SortUnitsForLine(Added);
	AssignSlots(Added);
	IssueFormationOrders(Added);
	return Added.Id;
}

void ALineFormationManager::ReleaseUnit(AUnitCharacter* Unit)
{
	if (!Unit)
	{
		return;
	}

	const int32 FormationId = Unit->GetFormationId();
	Unit->ClearFormation();
	if (FLineFormation* Formation = FindFormation(FormationId))
	{
		Formation->Units.RemoveAll([Unit](const TWeakObjectPtr<AUnitCharacter>& Entry)
		{
			return !Entry.IsValid() || Entry.Get() == Unit;
		});
		if (Formation->Units.Num() < 2)
		{
			DissolveFormation(FormationId, false);
		}
	}
}

void ALineFormationManager::ReleaseFaction(EFaction Faction)
{
	for (int32 i = Formations.Num() - 1; i >= 0; --i)
	{
		if (Formations[i].Faction == Faction)
		{
			DissolveFormation(Formations[i].Id, false);
		}
	}
}

void ALineFormationManager::HandleIdleAggro(AUnitCharacter* Unit, AActor* Enemy)
{
	if (!Unit || !Enemy || !ShouldUseLineFormation(Unit))
	{
		if (Unit)
		{
			if (AUnitCharacter* EnemyUnit = Cast<AUnitCharacter>(Enemy))
			{
				Unit->IssueAttackUnit(EnemyUnit);
			}
			else if (ABuildingActor* EnemyBuilding = Cast<ABuildingActor>(Enemy))
			{
				Unit->IssueAttackBuilding(EnemyBuilding);
			}
		}
		return;
	}

	if (Unit->IsInLineFormation())
	{
		return;
	}

	TArray<AUnitCharacter*> Nearby;
	Nearby.Add(Unit);
	if (AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>())
	{
		for (AUnitCharacter* Other : GS->GetUnits())
		{
			if (!ShouldUseLineFormation(Other) || Other == Unit || Other->GetFaction() != Unit->GetFaction())
			{
				continue;
			}
			if (Other->IsInLineFormation() || Other->GetOrder() != EUnitOrder::Idle)
			{
				continue;
			}
			if (FVector::Dist2D(Other->GetActorLocation(), Unit->GetActorLocation()) <= 700.f)
			{
				Nearby.AddUnique(Other);
			}
		}
	}

	if (Nearby.Num() >= 2)
	{
		FormLine(Unit->GetFaction(), Nearby, Unit->GetActorLocation(), Enemy, true);
		return;
	}

	if (AUnitCharacter* EnemyUnit = Cast<AUnitCharacter>(Enemy))
	{
		Unit->IssueAttackUnit(EnemyUnit);
	}
	else if (ABuildingActor* EnemyBuilding = Cast<ABuildingActor>(Enemy))
	{
		Unit->IssueAttackBuilding(EnemyBuilding);
	}
}

bool ALineFormationManager::IsUnitInFormation(const AUnitCharacter* Unit) const
{
	return Unit && Unit->IsInLineFormation() && FindFormation(Unit->GetFormationId()) != nullptr;
}

void ALineFormationManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}

	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		if (GS->HasGuerrillaWarfare(EFaction::Continental))
		{
			ReleaseFaction(EFaction::Continental);
		}
		if (GS->HasGuerrillaWarfare(EFaction::British))
		{
			ReleaseFaction(EFaction::British);
		}
	}

	for (int32 i = Formations.Num() - 1; i >= 0; --i)
	{
		PruneFormation(Formations[i]);
		if (Formations[i].Units.Num() < 2)
		{
			DissolveFormation(Formations[i].Id, false);
			continue;
		}
		UpdateFormation(Formations[i], DeltaSeconds);
	}

	IdleScanTimer += DeltaSeconds;
	if (IdleScanTimer >= 0.45f)
	{
		IdleScanTimer = 0.f;
		ScanIdleLines();
	}
}

FLineFormation* ALineFormationManager::FindFormation(int32 Id)
{
	for (FLineFormation& Formation : Formations)
	{
		if (Formation.Id == Id)
		{
			return &Formation;
		}
	}
	return nullptr;
}

const FLineFormation* ALineFormationManager::FindFormation(int32 Id) const
{
	for (const FLineFormation& Formation : Formations)
	{
		if (Formation.Id == Id)
		{
			return &Formation;
		}
	}
	return nullptr;
}

void ALineFormationManager::PruneFormation(FLineFormation& Formation)
{
	Formation.Units.RemoveAll([](const TWeakObjectPtr<AUnitCharacter>& Entry)
	{
		AUnitCharacter* Unit = Entry.Get();
		return !IsValid(Unit) || Unit->IsDead() || !Unit->IsInLineFormation();
	});
	Formation.SlotOwners.RemoveAll([](const TWeakObjectPtr<AUnitCharacter>& Entry)
	{
		AUnitCharacter* Unit = Entry.Get();
		return !IsValid(Unit) || Unit->IsDead() || !Unit->IsInLineFormation();
	});
}

void ALineFormationManager::DissolveFormation(int32 Id, bool bStopUnits)
{
	for (int32 i = 0; i < Formations.Num(); ++i)
	{
		if (Formations[i].Id != Id)
		{
			continue;
		}
		for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formations[i].Units)
		{
			if (AUnitCharacter* Unit = Entry.Get())
			{
				Unit->ClearFormation();
				if (bStopUnits)
				{
					Unit->StopOrder();
				}
			}
		}
		Formations.RemoveAt(i);
		return;
	}
}

void ALineFormationManager::UpdateFormation(FLineFormation& Formation, float DeltaSeconds)
{
	const float FightRange = Formation.bPlayerDrawn || Formation.Shape == EFormationShape::BattleLine
		? AverageAttackRange(Formation)
		: 700.f;
	const float SeekRange = Formation.bEngaged ? FightRange + 180.f : FightRange;
	AUnitCharacter* CloseEnemy = FindCloseEnemy(Formation, SeekRange);

	if (Formation.bPlayerDrawn)
	{
		FVector Mid = (Formation.LineStart + Formation.LineEnd) * 0.5f;
		if (Formation.QueuedDestinations.Num() > 0 && FVector::Dist2D(Mid, Formation.Destination) <= 70.f)
		{
			AdvanceFormationQueue(Formation);
		}
		if (FVector::Dist2D(Mid, Formation.Destination) > 70.f)
		{
			const FVector Steer = ChooseFormationSteerPoint(GetWorld(), Mid, Formation.Destination);
			const FVector Dir = (Steer - Mid).GetSafeNormal2D();
			const FVector Delta = Dir * Formation.LineSpeed * DeltaSeconds;
			Formation.LineStart += Delta;
			Formation.LineEnd += Delta;
			Mid = (Formation.LineStart + Formation.LineEnd) * 0.5f;
			Formation.bHolding = false;
		}
		else
		{
			Formation.bHolding = true;
		}
		Formation.Anchor = Mid;
		if (CloseEnemy)
		{
			Formation.bEngaged = true;
			Formation.AttackTarget = CloseEnemy;
		}
		else
		{
			Formation.bEngaged = false;
			Formation.AttackTarget.Reset();
			if (AActor* Nearby = FindFormationEnemy(Formation))
			{
				if (FVector::Dist2D(Formation.Anchor, Nearby->GetActorLocation()) <= FightRange)
				{
					Formation.bEngaged = true;
					Formation.AttackTarget = Nearby;
				}
			}
		}
		SortUnitsForLine(Formation);
		AssignSlots(Formation);
		IssueFormationOrders(Formation);
		TryVolley(Formation, DeltaSeconds);
		return;
	}

	if (Formation.Shape == EFormationShape::Column && !Formation.bAdvance)
	{
		if (CloseEnemy)
		{
			const FVector DesiredFacing = (CloseEnemy->GetActorLocation() - Formation.Anchor).GetSafeNormal2D();
			if (!Formation.bEngaged || Formation.Facing.IsNearlyZero() || FVector::DotProduct(Formation.Facing, DesiredFacing) < 0.92f)
			{
				Formation.Facing = DesiredFacing;
			}
			Formation.bEngaged = true;
			Formation.bHolding = true;
			Formation.AttackTarget = CloseEnemy;
			Formation.Shape = EFormationShape::BattleLine;
			SortUnitsForLine(Formation);
			AssignSlots(Formation);
		}
		else
		{
			Formation.bEngaged = false;
			Formation.AttackTarget.Reset();
			const float DistToDest = FVector::Dist2D(Formation.Anchor, Formation.Destination);
			if (DistToDest > 70.f)
			{
				Formation.bHolding = false;
				const FVector Steer = ChooseFormationSteerPoint(GetWorld(), Formation.Anchor, Formation.Destination);
				const FVector Dir = (Steer - Formation.Anchor).GetSafeNormal2D();
				const float Error = CohesionError(Formation);
				const float Speed = Error > 140.f ? 90.f : Formation.LineSpeed;
				Formation.Anchor += Dir * Speed * DeltaSeconds;
				Formation.Facing = Dir;
				SortUnitsForLine(Formation);
				AssignSlots(Formation);
			}
			else if (Formation.QueuedDestinations.Num() > 0)
			{
				Formation.Anchor = Formation.Destination;
				AdvanceFormationQueue(Formation);
				SortUnitsForLine(Formation);
				AssignSlots(Formation);
			}
			else
			{
				Formation.Anchor = Formation.Destination;
				Formation.bHolding = true;
				Formation.Shape = EFormationShape::BattleLine;
				Formation.bAdvance = true;
				SortUnitsForLine(Formation);
				AssignSlots(Formation);
			}
		}

		IssueFormationOrders(Formation);
		TryVolley(Formation, DeltaSeconds);
		return;
	}

	AActor* Target = ResolveTarget(Formation);
	if (AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(Target))
	{
		if (TargetUnit->IsRouting())
		{
			if (AUnitCharacter* FightingEnemy = FindCloseEnemy(Formation, FightRange + 220.f, true))
			{
				Target = FightingEnemy;
			}
		}
	}

	if (Target)
	{
		Formation.AttackTarget = Target;
		const FVector DesiredFacing = (Target->GetActorLocation() - Formation.Anchor).GetSafeNormal2D();
		const float AttackRange = AverageAttackRange(Formation);
		const AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(Target);
		const bool bTargetFleeing = TargetUnit && (TargetUnit->IsRouting()
			|| (TargetUnit->GetOrder() == EUnitOrder::Move
				&& FVector::DotProduct((TargetUnit->GetActorLocation() - Formation.Anchor).GetSafeNormal2D(),
					(TargetUnit->MoveDestination - TargetUnit->GetActorLocation()).GetSafeNormal2D()) > 0.25f
				&& FVector::Dist2D(TargetUnit->GetActorLocation(), Formation.Anchor) > AttackRange * 0.55f));
		const float StandOff = bTargetFleeing ? FMath::Max(180.f, AttackRange * 0.42f) : AttackRange * 0.78f;
		const float HoldRange = AttackRange * 0.90f;
		const float ChaseRange = AttackRange * 0.98f;
		const float DistToTarget = FVector::Dist2D(Formation.Anchor, Target->GetActorLocation());
		const bool bShouldChase = bTargetFleeing
			|| DistToTarget > (Formation.bHolding ? ChaseRange : HoldRange);

		if (!DesiredFacing.IsNearlyZero())
		{
			if (Formation.Facing.IsNearlyZero() || !bShouldChase)
			{
				if (!Formation.bHolding || Formation.Facing.IsNearlyZero() || FVector::DotProduct(Formation.Facing, DesiredFacing) < 0.92f)
				{
					Formation.Facing = DesiredFacing;
				}
			}
			else
			{
				Formation.Facing = FMath::VInterpNormalRotationTo(Formation.Facing, DesiredFacing, DeltaSeconds, 200.f).GetSafeNormal2D();
			}
		}

		if (bShouldChase)
		{
			Formation.Destination = Target->GetActorLocation() - Formation.Facing * StandOff;
			Formation.Destination = HoldTheLineTerrain::PushOutOfMovementObstacles(
				GetWorld(),
				Formation.Destination,
				HoldTheLineTerrain::BuildingMoveClearance(42.f),
				HoldTheLineTerrain::TownMoveClearance(42.f));
			Formation.bHolding = false;
			Formation.bEngaged = true;
		}
		else
		{
			Formation.Destination = Formation.Anchor;
			Formation.bHolding = true;
			Formation.bEngaged = true;
		}
	}
	else if (CloseEnemy)
	{
		const FVector DesiredFacing = (CloseEnemy->GetActorLocation() - Formation.Anchor).GetSafeNormal2D();
		if (!Formation.bEngaged || Formation.Facing.IsNearlyZero() || FVector::DotProduct(Formation.Facing, DesiredFacing) < 0.92f)
		{
			Formation.Facing = DesiredFacing;
		}
		Formation.bEngaged = true;
		Formation.AttackTarget = CloseEnemy;
		if (CloseEnemy->IsRouting() && FVector::Dist2D(Formation.Anchor, CloseEnemy->GetActorLocation()) > AverageAttackRange(Formation) * 0.72f)
		{
			Formation.Destination = CloseEnemy->GetActorLocation() - Formation.Facing * (AverageAttackRange(Formation) * 0.78f);
			Formation.bHolding = false;
		}
		else
		{
			Formation.Destination = Formation.Anchor;
			Formation.bHolding = true;
		}
	}
	else if (AActor* Nearby = FindFormationEnemy(Formation))
	{
		if (FVector::Dist2D(Formation.Anchor, Nearby->GetActorLocation()) <= FightRange)
		{
			Formation.bEngaged = true;
			Formation.bHolding = true;
			Formation.AttackTarget = Nearby;
			Formation.Destination = Formation.Anchor;
		}
		else
		{
			Formation.bEngaged = false;
			Formation.AttackTarget.Reset();
		}
	}
	else
	{
		Formation.bEngaged = false;
		Formation.AttackTarget.Reset();
	}

	if (Formation.Facing.IsNearlyZero())
	{
		Formation.Facing = (Formation.Destination - Formation.Anchor).GetSafeNormal2D();
	}

	const float Error = CohesionError(Formation);
	float DistToDest = FVector::Dist2D(Formation.Anchor, Formation.Destination);
	if (Formation.bHolding && DistToDest <= 70.f && Formation.QueuedDestinations.Num() > 0)
	{
		AdvanceFormationQueue(Formation);
		DistToDest = FVector::Dist2D(Formation.Anchor, Formation.Destination);
	}
	if (!Formation.bHolding && DistToDest > 18.f)
	{
		// Keep the line marching if a couple of trailers snag on HQ or a house.
		// Those units still path to their slots; freezing the anchor made the whole group stall.
		const float Speed = Error > 220.f ? 140.f : (Error > 120.f ? 200.f : Formation.LineSpeed);
		const FVector Steer = ChooseFormationSteerPoint(GetWorld(), Formation.Anchor, Formation.Destination);
		const FVector Dir = (Steer - Formation.Anchor).GetSafeNormal2D();
		Formation.Anchor += Dir * Speed * DeltaSeconds;
		if (!Formation.AttackTarget.IsValid())
		{
			Formation.Facing = Dir;
		}
	}
	else if (Formation.bHolding && DistToDest <= 70.f)
	{
		Formation.Anchor = Formation.Destination;
		Formation.bHolding = true;
	}

	SortUnitsForLine(Formation);
	AssignSlots(Formation);
	IssueFormationOrders(Formation);

	TryVolley(Formation, DeltaSeconds);
}

int32 ALineFormationManager::ColumnFilesFor(int32 Count) const
{
	if (Count <= 6)
	{
		return 2;
	}
	if (Count <= 12)
	{
		return 3;
	}
	if (Count <= 20)
	{
		return 4;
	}
	return 5;
}

int32 ALineFormationManager::BattleFilesFor(int32 Count) const
{
	int32 Files = Count;
	if (Count > 25)
	{
		Files = FMath::DivideAndRoundUp(Count, 3);
	}
	else if (Count > 12)
	{
		Files = FMath::DivideAndRoundUp(Count, 2);
	}
	return FMath::Clamp(Files, 1, FMath::Max(1, Count));
}

int32 ALineFormationManager::DrawnFilesFor(float Length, int32 Count) const
{
	const float Spacing = DrawnSpacing();
	int32 Files = Length < Spacing * 0.65f ? 1 : FMath::FloorToInt(Length / Spacing) + 1;
	return FMath::Clamp(Files, 1, FMath::Max(1, Count));
}

void ALineFormationManager::FitDrawnLine(FVector& LineStart, FVector& LineEnd, int32 Count) const
{
	if (Count < 2)
	{
		return;
	}

	const int32 Files = BattleFilesFor(Count);
	const float Needed = FMath::Max(0, Files - 1) * DrawnSpacing();
	const float Length = FVector::Dist2D(LineStart, LineEnd);
	if (Length >= Needed)
	{
		return;
	}

	FVector Along = (LineEnd - LineStart).GetSafeNormal2D();
	if (Along.IsNearlyZero())
	{
		Along = FVector::RightVector;
	}
	const FVector Mid = (LineStart + LineEnd) * 0.5f;
	LineStart = SnapSlot(Mid - Along * (Needed * 0.5f));
	LineEnd = SnapSlot(Mid + Along * (Needed * 0.5f));
}

float ALineFormationManager::DressError(const FLineFormation& Formation) const
{
	float Error = 0.f;
	int32 Living = 0;
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
	{
		if (AUnitCharacter* Unit = Entry.Get())
		{
			Error += FVector::Dist2D(Unit->GetActorLocation(), Unit->GetFormationSlot());
			++Living;
		}
	}
	return Living > 0 ? Error / Living : 0.f;
}

float ALineFormationManager::CohesionError(const FLineFormation& Formation) const
{
	TArray<float> Distances;
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
	{
		if (AUnitCharacter* Unit = Entry.Get())
		{
			Distances.Add(FVector::Dist2D(Unit->GetActorLocation(), Unit->GetFormationSlot()));
		}
	}
	if (Distances.Num() == 0)
	{
		return 0.f;
	}

	Distances.Sort();
	const int32 IgnoreWorst = Distances.Num() >= 4 ? FMath::Min(3, FMath::Max(2, Distances.Num() / 3)) : 0;
	const int32 UseCount = FMath::Max(1, Distances.Num() - IgnoreWorst);
	float Error = 0.f;
	for (int32 Index = 0; Index < UseCount; ++Index)
	{
		Error += Distances[Index];
	}
	return Error / static_cast<float>(UseCount);
}

TArray<AUnitCharacter*> ALineFormationManager::LivingUnits(const FLineFormation& Formation) const
{
	TArray<AUnitCharacter*> Living;
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
	{
		if (AUnitCharacter* Unit = Entry.Get())
		{
			Living.Add(Unit);
		}
	}
	return Living;
}

bool ALineFormationManager::NeedsSlotRematch(const FLineFormation& Formation, const TArray<AUnitCharacter*>& Living) const
{
	if (Formation.SlotOwners.Num() == 0 || Formation.AssignedCount == 0)
	{
		return true;
	}
	if (Formation.AssignedShape != Formation.Shape || Formation.bAssignedDrawn != Formation.bPlayerDrawn)
	{
		return true;
	}
	return false;
}

void ALineFormationManager::AssignOwnedSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living, const TArray<FVector>& Slots, const FVector& Facing)
{
	const int32 Count = FMath::Min(Living.Num(), Slots.Num());
	if (Count <= 0)
	{
		return;
	}

	if (NeedsSlotRematch(Formation, Living))
	{
		AssignNearestSlots(Formation, Living, Slots);
		Formation.AssignedCount = Count;
		Formation.AssignedShape = Formation.Shape;
		Formation.bAssignedDrawn = Formation.bPlayerDrawn;
	}
	else
	{
		FillSlotGaps(Formation, Living, Slots);
		Formation.AssignedCount = Count;
	}

	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (AUnitCharacter* Unit = Formation.SlotOwners.IsValidIndex(Index) ? Formation.SlotOwners[Index].Get() : nullptr)
		{
			Unit->SetFormationSlot(Slots[Index], Facing);
		}
	}
}

void ALineFormationManager::AssignNearestSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living, const TArray<FVector>& Slots)
{
	const int32 Count = FMath::Min(Living.Num(), Slots.Num());
	Formation.SlotOwners.Reset();
	Formation.SlotOwners.SetNum(Count);
	TArray<uint8> UsedUnits;
	TArray<uint8> UsedSlots;
	UsedUnits.Init(0, Living.Num());
	UsedSlots.Init(0, Count);

	for (int32 Assigned = 0; Assigned < Count; ++Assigned)
	{
		int32 BestUnit = INDEX_NONE;
		int32 BestSlot = INDEX_NONE;
		float BestDist = TNumericLimits<float>::Max();
		for (int32 UnitIndex = 0; UnitIndex < Living.Num(); ++UnitIndex)
		{
			if (UsedUnits[UnitIndex] || !Living[UnitIndex])
			{
				continue;
			}
			for (int32 SlotIndex = 0; SlotIndex < Count; ++SlotIndex)
			{
				if (UsedSlots[SlotIndex])
				{
					continue;
				}
				const float Dist = FVector::DistSquared2D(Living[UnitIndex]->GetActorLocation(), Slots[SlotIndex]);
				if (Dist < BestDist)
				{
					BestDist = Dist;
					BestUnit = UnitIndex;
					BestSlot = SlotIndex;
				}
			}
		}
		if (BestUnit == INDEX_NONE || BestSlot == INDEX_NONE)
		{
			break;
		}
		UsedUnits[BestUnit] = 1;
		UsedSlots[BestSlot] = 1;
		Formation.SlotOwners[BestSlot] = Living[BestUnit];
	}
}

void ALineFormationManager::FillSlotGaps(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living, const TArray<FVector>& Slots)
{
	const int32 Count = FMath::Min(Living.Num(), Slots.Num());
	TArray<TWeakObjectPtr<AUnitCharacter>> NextOwners;
	NextOwners.SetNum(Count);

	TSet<AUnitCharacter*> LivingSet;
	for (AUnitCharacter* Unit : Living)
	{
		LivingSet.Add(Unit);
	}

	TSet<AUnitCharacter*> Kept;
	const int32 KeepCount = FMath::Min(Formation.SlotOwners.Num(), Count);
	for (int32 Index = 0; Index < KeepCount; ++Index)
	{
		AUnitCharacter* Unit = Formation.SlotOwners[Index].Get();
		if (Unit && LivingSet.Contains(Unit))
		{
			NextOwners[Index] = Unit;
			Kept.Add(Unit);
		}
	}

	TArray<AUnitCharacter*> Unassigned;
	for (AUnitCharacter* Unit : Living)
	{
		if (Unit && !Kept.Contains(Unit))
		{
			Unassigned.Add(Unit);
		}
	}

	for (int32 SlotIndex = 0; SlotIndex < Count; ++SlotIndex)
	{
		if (NextOwners[SlotIndex].IsValid())
		{
			continue;
		}
		int32 BestUnit = INDEX_NONE;
		float BestDist = TNumericLimits<float>::Max();
		for (int32 UnitIndex = 0; UnitIndex < Unassigned.Num(); ++UnitIndex)
		{
			if (!Unassigned[UnitIndex])
			{
				continue;
			}
			const float Dist = FVector::DistSquared2D(Unassigned[UnitIndex]->GetActorLocation(), Slots[SlotIndex]);
			if (Dist < BestDist)
			{
				BestDist = Dist;
				BestUnit = UnitIndex;
			}
		}
		if (BestUnit != INDEX_NONE)
		{
			NextOwners[SlotIndex] = Unassigned[BestUnit];
			Unassigned[BestUnit] = nullptr;
		}
	}

	Formation.SlotOwners = NextOwners;
}

void ALineFormationManager::AssignColumnSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living)
{
	const int32 Files = FMath::Min(ColumnFilesFor(Living.Num()), Living.Num());
	const float Spacing = 112.f;
	const float RankDepth = 108.f;
	const FVector Right(-Formation.Facing.Y, Formation.Facing.X, 0.f);
	TArray<FVector> Slots;
	Slots.Reserve(Living.Num());

	for (int32 Index = 0; Index < Living.Num(); ++Index)
	{
		const int32 Rank = Index / Files;
		const int32 File = Index % Files;
		const int32 Remaining = Living.Num() - Rank * Files;
		const int32 FilesInRank = FMath::Min(Files, Remaining);
		const float FileOffset = (static_cast<float>(File) - (static_cast<float>(FilesInRank) - 1.f) * 0.5f) * Spacing;
		Slots.Add(SnapSlot(Formation.Anchor + Right * FileOffset - Formation.Facing * (Rank * RankDepth)));
	}
	AssignOwnedSlots(Formation, Living, Slots, Formation.Facing);
}

void ALineFormationManager::AssignBattleSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living)
{
	const int32 Files = BattleFilesFor(Living.Num());
	const float Spacing = 128.f;
	const float RankDepth = 112.f;
	FVector Facing = Formation.Facing.GetSafeNormal2D();
	if (Facing.IsNearlyZero())
	{
		Facing = FVector::ForwardVector;
	}
	const FVector Right(-Facing.Y, Facing.X, 0.f);
	TArray<FVector> Slots;
	Slots.Reserve(Living.Num());

	for (int32 Index = 0; Index < Living.Num(); ++Index)
	{
		const int32 Rank = Index / Files;
		const int32 File = Index % Files;
		const int32 Remaining = Living.Num() - Rank * Files;
		const int32 FilesInRank = FMath::Min(Files, Remaining);
		const float FileOffset = (static_cast<float>(File) - (static_cast<float>(FilesInRank) - 1.f) * 0.5f) * Spacing;
		Slots.Add(SnapSlot(Formation.Anchor + Right * FileOffset - Facing * (Rank * RankDepth)));
	}
	AssignOwnedSlots(Formation, Living, Slots, Facing);
}

void ALineFormationManager::AssignDrawnSlots(FLineFormation& Formation, const TArray<AUnitCharacter*>& Living)
{
	FitDrawnLine(Formation.LineStart, Formation.LineEnd, Living.Num());
	const float RankDepth = 112.f;
	const float Length = FVector::Dist2D(Formation.LineStart, Formation.LineEnd);
	FVector Along = (Formation.LineEnd - Formation.LineStart).GetSafeNormal2D();
	if (Along.IsNearlyZero())
	{
		Along = FVector(Formation.Facing.Y, -Formation.Facing.X, 0.f);
	}

	const int32 Files = DrawnFilesFor(Length, Living.Num());
	TArray<FVector> Slots;
	Slots.Reserve(Living.Num());

	for (int32 Index = 0; Index < Living.Num(); ++Index)
	{
		const int32 Rank = Index / Files;
		const int32 File = Index % Files;
		const int32 Remaining = Living.Num() - Rank * Files;
		const int32 FilesInRank = FMath::Min(Files, Remaining);
		float AlongDistance = Length * 0.5f;
		if (FilesInRank > 1)
		{
			AlongDistance = Length * (static_cast<float>(File) / static_cast<float>(FilesInRank - 1));
		}
		Slots.Add(SnapSlot(Formation.LineStart + Along * AlongDistance - Formation.Facing * (Rank * RankDepth)));
	}
	AssignOwnedSlots(Formation, Living, Slots, Formation.Facing);
}

void ALineFormationManager::AssignSlots(FLineFormation& Formation)
{
	TArray<AUnitCharacter*> Living = LivingUnits(Formation);
	if (Living.Num() == 0)
	{
		return;
	}

	SortLivingForLine(Living, Formation.Facing);

	if (Formation.bPlayerDrawn)
	{
		AssignDrawnSlots(Formation, Living);
		return;
	}
	if (Formation.Shape == EFormationShape::Column && !Formation.bEngaged)
	{
		AssignColumnSlots(Formation, Living);
		return;
	}
	AssignBattleSlots(Formation, Living);
}

void ALineFormationManager::IssueFormationOrders(FLineFormation& Formation)
{
	AActor* Target = ResolveTarget(Formation);
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
	{
		AUnitCharacter* Unit = Entry.Get();
		if (!Unit)
		{
			continue;
		}

		Unit->JoinFormation(Formation.Id, Unit->GetFormationSlot(), Formation.Facing);
		if (Target)
		{
			Unit->IssueFormationAttack(Target, Unit->GetFormationSlot());
		}
		else if (!Formation.bHolding)
		{
			Unit->IssueFormationMove(Unit->GetFormationSlot(), Formation.bAttackMove);
		}
		else
		{
			Unit->IssueFormationHold(Unit->GetFormationSlot(), Formation.Facing);
		}
	}
}

void ALineFormationManager::TryVolley(FLineFormation& Formation, float DeltaSeconds)
{
	(void)DeltaSeconds;
	if (const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		if (GS->IsTreatyActive())
		{
			return;
		}
	}

	AActor* Preferred = ResolveTarget(Formation);
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
	{
		AUnitCharacter* Unit = Entry.Get();
		if (!Unit)
		{
			continue;
		}
		if (Unit->ReloadRemaining > 0.f || Unit->IsFiringMusket())
		{
			continue;
		}

		AActor* ShotTarget = ChooseShotTarget(Unit, Preferred);
		if (!ShotTarget)
		{
			continue;
		}
		Unit->FaceActor(ShotTarget);
		Unit->TryBeginMusketShot(ShotTarget);
	}
	Formation.VolleyWait = 0.f;
}

AActor* ALineFormationManager::ChooseShotTarget(AUnitCharacter* Unit, AActor* Preferred) const
{
	if (!Unit)
	{
		return nullptr;
	}

	auto InRange = [Unit](AActor* Target) -> bool
	{
		if (!Target)
		{
			return false;
		}
		if (const AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(Target))
		{
			if (TargetUnit->IsDead())
			{
				return false;
			}
		}
		else if (const ABuildingActor* TargetBuilding = Cast<ABuildingActor>(Target))
		{
			if (TargetBuilding->IsDestroyed())
			{
				return false;
			}
		}
		return FVector::Dist2D(Unit->GetActorLocation(), Target->GetActorLocation()) <= Unit->GetStats().AttackRange;
	};

	if (InRange(Preferred))
	{
		return Preferred;
	}

	const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return nullptr;
	}
	if (AUnitCharacter* Enemy = GS->FindNearestEnemyUnit(Unit->GetFaction(), Unit->GetActorLocation(), Unit->GetStats().AttackRange))
	{
		return Enemy;
	}
	return GS->FindNearestEnemyBuilding(Unit->GetFaction(), Unit->GetActorLocation(), Unit->GetStats().AttackRange);
}

bool ALineFormationManager::AdvanceFormationQueue(FLineFormation& Formation)
{
	if (Formation.QueuedDestinations.Num() == 0)
	{
		return false;
	}

	const FVector Next = Formation.QueuedDestinations[0];
	const bool bAttackMove = Formation.QueuedAttackMoves.IsValidIndex(0) ? Formation.QueuedAttackMoves[0] : false;
	Formation.QueuedDestinations.RemoveAt(0);
	if (Formation.QueuedAttackMoves.Num() > 0)
	{
		Formation.QueuedAttackMoves.RemoveAt(0);
	}

	Formation.Destination = HoldTheLineTerrain::PushOutOfMovementObstacles(
		GetWorld(),
		Next,
		HoldTheLineTerrain::BuildingMoveClearance(42.f),
		HoldTheLineTerrain::TownMoveClearance(42.f));
	Formation.bAttackMove = bAttackMove;
	Formation.bHolding = false;
	Formation.bAdvance = true;
	Formation.AttackTarget.Reset();
	if (Formation.bPlayerDrawn)
	{
		const FVector Mid = (Formation.LineStart + Formation.LineEnd) * 0.5f;
		const FVector Delta = Formation.Destination - Mid;
		Formation.LineStart += Delta;
		Formation.LineEnd += Delta;
	}
	else
	{
		Formation.Facing = (Formation.Destination - Formation.Anchor).GetSafeNormal2D();
		if (Formation.Facing.IsNearlyZero())
		{
			Formation.Facing = FVector::ForwardVector;
		}
		Formation.Shape = EFormationShape::Column;
		Formation.bAdvance = false;
	}
	return true;
}

bool ALineFormationManager::SelectionSharesFormation(const TArray<AUnitCharacter*>& Units) const
{
	int32 SharedId = INDEX_NONE;
	int32 Count = 0;
	for (AUnitCharacter* Unit : Units)
	{
		if (!IsValid(Unit) || Unit->IsDead() || !ShouldUseLineFormation(Unit))
		{
			continue;
		}
		if (!Unit->IsInLineFormation())
		{
			return false;
		}
		if (SharedId == INDEX_NONE)
		{
			SharedId = Unit->GetFormationId();
		}
		else if (Unit->GetFormationId() != SharedId)
		{
			return false;
		}
		++Count;
	}
	return Count >= 2 && FindFormation(SharedId) != nullptr;
}

bool ALineFormationManager::QueueFormationWaypoint(const TArray<AUnitCharacter*>& Units, const FVector& Destination, bool bAttackMove)
{
	if (!SelectionSharesFormation(Units))
	{
		return false;
	}

	int32 FormationId = INDEX_NONE;
	for (AUnitCharacter* Unit : Units)
	{
		if (IsValid(Unit) && Unit->IsInLineFormation())
		{
			FormationId = Unit->GetFormationId();
			break;
		}
	}
	FLineFormation* Formation = FindFormation(FormationId);
	if (!Formation)
	{
		return false;
	}

	FVector Queued = HoldTheLineTerrain::PushOutOfMovementObstacles(
		GetWorld(),
		Destination,
		HoldTheLineTerrain::BuildingMoveClearance(42.f),
		HoldTheLineTerrain::TownMoveClearance(42.f));
	Queued.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Queued.X, Queued.Y);
	Formation->QueuedDestinations.Add(Queued);
	Formation->QueuedAttackMoves.Add(bAttackMove);
	return true;
}

void ALineFormationManager::ScanIdleLines()
{
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	TArray<AUnitCharacter*> IdleLine;
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (ShouldUseLineFormation(Unit) && !Unit->IsInLineFormation() && Unit->GetOrder() == EUnitOrder::Idle && Unit->CanChase())
		{
			IdleLine.Add(Unit);
		}
	}

	TSet<AUnitCharacter*> Used;
	for (AUnitCharacter* Unit : IdleLine)
	{
		if (Used.Contains(Unit))
		{
			continue;
		}

		AActor* Enemy = GS->FindNearestEnemyUnit(Unit->GetFaction(), Unit->GetActorLocation(), Unit->GetEffectiveAggroRange());
		if (!Enemy)
		{
			Enemy = GS->FindNearestEnemyBuilding(Unit->GetFaction(), Unit->GetActorLocation(), Unit->GetEffectiveAggroRange() * 0.75f);
		}
		if (!Enemy)
		{
			continue;
		}

		TArray<AUnitCharacter*> Group;
		Group.Add(Unit);
		Used.Add(Unit);
		for (AUnitCharacter* Other : IdleLine)
		{
			if (Used.Contains(Other) || Other->GetFaction() != Unit->GetFaction())
			{
				continue;
			}
			if (FVector::Dist2D(Other->GetActorLocation(), Unit->GetActorLocation()) <= 720.f)
			{
				Group.Add(Other);
				Used.Add(Other);
			}
		}

		if (Group.Num() >= 2)
		{
			FormLine(Unit->GetFaction(), Group, Unit->GetActorLocation(), Enemy, true);
		}
	}
}

AActor* ALineFormationManager::ResolveTarget(const FLineFormation& Formation) const
{
	AActor* Target = Formation.AttackTarget.Get();
	if (AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(Target))
	{
		return TargetUnit->IsDead() ? nullptr : TargetUnit;
	}
	if (ABuildingActor* TargetBuilding = Cast<ABuildingActor>(Target))
	{
		return TargetBuilding->IsDestroyed() ? nullptr : TargetBuilding;
	}
	return nullptr;
}

AUnitCharacter* ALineFormationManager::FindCloseEnemy(const FLineFormation& Formation, float Range, bool bPreferFighting) const
{
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return nullptr;
	}

	const float RangeSq = FMath::Square(Range);
	AUnitCharacter* Best = nullptr;
	AUnitCharacter* BestFighting = nullptr;
	float BestDistSq = RangeSq;
	float BestFightingDistSq = RangeSq;
	for (AUnitCharacter* Enemy : GS->GetUnits())
	{
		if (!IsValid(Enemy) || Enemy->IsDead() || Enemy->GetFaction() == Formation.Faction || Enemy->GetFaction() == EFaction::Neutral)
		{
			continue;
		}
		for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
		{
			const AUnitCharacter* Unit = Entry.Get();
			if (!Unit)
			{
				continue;
			}
			const float DistSq = FVector::DistSquared2D(Unit->GetActorLocation(), Enemy->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Best = Enemy;
			}
			if (!Enemy->IsRouting() && DistSq < BestFightingDistSq)
			{
				BestFightingDistSq = DistSq;
				BestFighting = Enemy;
			}
		}
	}
	if (bPreferFighting && BestFighting)
	{
		return BestFighting;
	}
	return Best;
}

AActor* ALineFormationManager::FindFormationEnemy(const FLineFormation& Formation) const
{
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return nullptr;
	}

	float Aggro = 1200.f;
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
	{
		if (AUnitCharacter* Unit = Entry.Get())
		{
			Aggro = Unit->GetStats().AggroRange;
			break;
		}
	}

	if (AUnitCharacter* Enemy = GS->FindNearestEnemyUnit(Formation.Faction, Formation.Anchor, Aggro))
	{
		return Enemy;
	}
	return GS->FindNearestEnemyBuilding(Formation.Faction, Formation.Anchor, Aggro * 0.75f);
}

FVector ALineFormationManager::ComputeCentroid(const FLineFormation& Formation) const
{
	FVector Sum = FVector::ZeroVector;
	int32 Count = 0;
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
	{
		if (AUnitCharacter* Unit = Entry.Get())
		{
			Sum += Unit->GetActorLocation();
			++Count;
		}
	}
	return Count > 0 ? Sum / Count : Formation.Anchor;
}

FVector ALineFormationManager::SnapSlot(const FVector& Location) const
{
	FVector Slot = HoldTheLineTerrain::SnapToGround(GetWorld(), Location, 88.f);
	Slot = HoldTheLineTerrain::PushOutOfMovementObstacles(
		GetWorld(),
		Slot,
		HoldTheLineTerrain::BuildingMoveClearance(42.f),
		HoldTheLineTerrain::TownMoveClearance(42.f));
	return HoldTheLineTerrain::SnapToGround(GetWorld(), Slot, 88.f);
}

float ALineFormationManager::AverageAttackRange(const FLineFormation& Formation) const
{
	float Sum = 0.f;
	int32 Count = 0;
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Formation.Units)
	{
		if (AUnitCharacter* Unit = Entry.Get())
		{
			Sum += Unit->GetStats().AttackRange;
			++Count;
		}
	}
	return Count > 0 ? Sum / Count : 950.f;
}

void ALineFormationManager::SortUnitsForLine(FLineFormation& Formation) const
{
	const FVector Right(-Formation.Facing.Y, Formation.Facing.X, 0.f);
	Formation.Units.Sort([&Right](const TWeakObjectPtr<AUnitCharacter>& A, const TWeakObjectPtr<AUnitCharacter>& B)
	{
		const AUnitCharacter* UnitA = A.Get();
		const AUnitCharacter* UnitB = B.Get();
		if (!UnitA) return false;
		if (!UnitB) return true;
		return FVector::DotProduct(UnitA->GetActorLocation(), Right) < FVector::DotProduct(UnitB->GetActorLocation(), Right);
	});
}

void ALineFormationManager::SortLivingForLine(TArray<AUnitCharacter*>& Living, const FVector& Facing) const
{
	const FVector Right(-Facing.Y, Facing.X, 0.f);
	Living.Sort([&Right](const AUnitCharacter& A, const AUnitCharacter& B)
	{
		return FVector::DotProduct(A.GetActorLocation(), Right) < FVector::DotProduct(B.GetActorLocation(), Right);
	});
}
