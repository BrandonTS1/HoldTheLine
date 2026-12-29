#include "SkirmishAI.h"
#include "HoldTheLineGameState.h"
#include "UnitCharacter.h"
#include "BuildingActor.h"
#include "ResourceNode.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "TerrainGround.h"
#include "LineFormationManager.h"

ASkirmishAI::ASkirmishAI()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ASkirmishAI::InitializeAI(EFaction InFaction)
{
	Faction = InFaction;
}

void ASkirmishAI::SetDifficulty(EAIDifficulty InDifficulty)
{
	Difficulty = InDifficulty;
}

void ASkirmishAI::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		if (GS->IsMatchPaused() || GS->IsMatchOver())
		{
			return;
		}
	}
	ThinkTimer += DeltaSeconds;
	AttackWaveTimer += DeltaSeconds;
	MatchTime += DeltaSeconds;
	float ThinkInterval = 1.25f;
	if (Difficulty == EAIDifficulty::Easy)
	{
		ThinkInterval = 1.85f;
	}
	else if (Difficulty == EAIDifficulty::Hard)
	{
		ThinkInterval = 0.85f;
	}
	if (ThinkTimer >= ThinkInterval)
	{
		ThinkTimer = 0.f;
		Think();
	}
}

void ASkirmishAI::Think()
{
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS || GS->IsMatchOver())
	{
		return;
	}

	AssignWorkers(GS);
	AssignBurial(GS);
	TryBuildEconomy(GS);
	TryTrain(GS);
	SetRallies(GS);
	TryAttack(GS);
}

bool ASkirmishAI::HasBuilding(AHoldTheLineGameState* GS, EBuildingType Type) const
{
	return FindBuilding(GS, Type) != nullptr;
}

int32 ASkirmishAI::CountBuildings(AHoldTheLineGameState* GS, EBuildingType Type) const
{
	int32 Count = 0;
	for (ABuildingActor* Building : GS->GetBuildings())
	{
		if (IsValid(Building) && Building->GetFaction() == Faction && Building->GetBuildingType() == Type && !Building->IsDestroyed())
		{
			++Count;
		}
	}
	return Count;
}

ABuildingActor* ASkirmishAI::FindBuilding(AHoldTheLineGameState* GS, EBuildingType Type) const
{
	for (ABuildingActor* Building : GS->GetBuildings())
	{
		if (IsValid(Building) && Building->GetFaction() == Faction && Building->GetBuildingType() == Type && !Building->IsDestroyed())
		{
			return Building;
		}
	}
	return nullptr;
}

int32 ASkirmishAI::CountUnits(AHoldTheLineGameState* GS, EUnitType Type) const
{
	int32 Count = 0;
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == Faction && Unit->GetUnitType() == Type)
		{
			++Count;
		}
	}
	return Count;
}

int32 ASkirmishAI::CountMilitary(AHoldTheLineGameState* GS) const
{
	int32 Count = 0;
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == Faction && !Unit->IsWorker() && !Unit->IsNonCombatSupport())
		{
			++Count;
		}
	}
	return Count;
}

int32 ASkirmishAI::CountEnemyMilitaryNear(AHoldTheLineGameState* GS, const FVector& From, float Radius) const
{
	int32 Count = 0;
	const EFaction Enemy = (Faction == EFaction::British) ? EFaction::Continental : EFaction::British;
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == Enemy && !Unit->IsWorker()
			&& FVector::Dist2D(Unit->GetActorLocation(), From) <= Radius)
		{
			++Count;
		}
	}
	return Count;
}

AUnitCharacter* ASkirmishAI::FindIdleWorker(AHoldTheLineGameState* GS) const
{
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == Faction && Unit->IsWorker() && Unit->GetOrder() == EUnitOrder::Idle)
		{
			return Unit;
		}
	}
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == Faction && Unit->IsWorker())
		{
			return Unit;
		}
	}
	return nullptr;
}

AResourceNode* ASkirmishAI::FindNearestResource(EResourceType Type, const FVector& From) const
{
	AResourceNode* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (TActorIterator<AResourceNode> It(GetWorld()); It; ++It)
	{
		AResourceNode* Node = *It;
		if (!IsValid(Node) || Node->IsDepleted() || Node->GetResourceType() != Type)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(From, Node->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Node;
		}
	}
	return Best;
}

AResourceNode* ASkirmishAI::FindNearestAnyResource(const FVector& From) const
{
	AResourceNode* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (TActorIterator<AResourceNode> It(GetWorld()); It; ++It)
	{
		AResourceNode* Node = *It;
		if (!IsValid(Node) || Node->IsDepleted())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(From, Node->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Node;
		}
	}
	return Best;
}

void ASkirmishAI::AssignWorkers(AHoldTheLineGameState* GS)
{
	int32 WorkerIndex = 0;
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFaction() != Faction || !Unit->IsWorker())
		{
			continue;
		}
		if (Unit->GetOrder() == EUnitOrder::Build || Unit->GetOrder() == EUnitOrder::Gather || Unit->GetOrder() == EUnitOrder::Work
			|| Unit->GetOrder() == EUnitOrder::ReturnResources || Unit->GetOrder() == EUnitOrder::Bury)
		{
			++WorkerIndex;
			continue;
		}

		EResourceType Wanted = EResourceType::Timber;
		if (WorkerIndex % 3 == 1) Wanted = EResourceType::Food;
		if (WorkerIndex % 3 == 2) Wanted = EResourceType::Powder;

		const FVector From = Unit->GetActorLocation();
		if (AResourceNode* Node = FindNearestResource(Wanted, From))
		{
			Unit->IssueGather(Node);
		}
		else if (AResourceNode* Any = FindNearestAnyResource(From))
		{
			Unit->IssueGather(Any);
		}
		++WorkerIndex;
	}
}

bool ASkirmishAI::TryPlaceBuilding(AHoldTheLineGameState* GS, EBuildingType Type, const FVector& Near)
{
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(Type);
	if (!GS->Spend(Faction, Stats.Cost))
	{
		return false;
	}

	FVector Location = HoldTheLineTerrain::SnapToGround(GetWorld(), Near + FVector(FMath::FRandRange(-700.f, 700.f), FMath::FRandRange(-700.f, 700.f), 0.f), Stats.Extent.Z);
	for (int32 Attempt = 0; Attempt < 8; ++Attempt)
	{
		bool bBlocked = false;
		for (ABuildingActor* Building : GS->GetBuildings())
		{
			if (IsValid(Building) && FVector::Dist2D(Building->GetActorLocation(), Location) < 420.f)
			{
				bBlocked = true;
				break;
			}
		}
		if (!bBlocked)
		{
			break;
		}
		Location = HoldTheLineTerrain::SnapToGround(GetWorld(), Near + FVector(FMath::FRandRange(-900.f, 900.f), FMath::FRandRange(-900.f, 900.f), 0.f), Stats.Extent.Z);
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABuildingActor* Site = GetWorld()->SpawnActor<ABuildingActor>(ABuildingActor::StaticClass(), Location, FRotator::ZeroRotator, Params);
	if (!Site)
	{
		return false;
	}
	Site->InitializeBuilding(Faction, Type, false);
	if (AUnitCharacter* Worker = FindIdleWorker(GS))
	{
		Worker->IssueBuild(Site);
	}
	return true;
}

void ASkirmishAI::TryBuildEconomy(AHoldTheLineGameState* GS)
{
	ABuildingActor* HQ = GS->FindHeadquarters(Faction);
	if (!HQ)
	{
		return;
	}
	const FVector Origin = HQ->GetActorLocation();

	if (!HasBuilding(GS, EBuildingType::LumberCamp))
	{
		TryPlaceBuilding(GS, EBuildingType::LumberCamp, Origin);
		return;
	}
	if (!HasBuilding(GS, EBuildingType::Farm))
	{
		TryPlaceBuilding(GS, EBuildingType::Farm, Origin);
		return;
	}
	if (ABuildingActor* Farm = FindBuilding(GS, EBuildingType::Farm))
	{
		if (Farm->IsComplete() && Farm->CountAssignedWorkers() == 0)
		{
			if (AUnitCharacter* Worker = FindIdleWorker(GS))
			{
				Worker->IssueAssign(Farm);
			}
		}
	}
	if (!HasBuilding(GS, EBuildingType::PowderMill))
	{
		TryPlaceBuilding(GS, EBuildingType::PowderMill, Origin);
		return;
	}
	if (!HasBuilding(GS, EBuildingType::Barracks))
	{
		TryPlaceBuilding(GS, EBuildingType::Barracks, Origin);
		return;
	}
	if (!HasBuilding(GS, EBuildingType::MedicalTent))
	{
		TryPlaceBuilding(GS, EBuildingType::MedicalTent, Origin);
		return;
	}
	if (!HasBuilding(GS, EBuildingType::Graveyard))
	{
		TryPlaceBuilding(GS, EBuildingType::Graveyard, Origin);
		return;
	}
	if (CountBuildings(GS, EBuildingType::LumberCamp) < 2 && CountUnits(GS, EUnitType::Worker) >= 7)
	{
		TryPlaceBuilding(GS, EBuildingType::LumberCamp, FVector(6600.f, -6400.f, 0.f));
		return;
	}
	if (CountBuildings(GS, EBuildingType::Farm) < 2 && CountUnits(GS, EUnitType::Worker) >= 8)
	{
		TryPlaceBuilding(GS, EBuildingType::Farm, FVector(8400.f, -2000.f, 0.f));
		return;
	}
	if (!HasBuilding(GS, EBuildingType::ArtilleryPark) && CountMilitary(GS) >= 4)
	{
		TryPlaceBuilding(GS, EBuildingType::ArtilleryPark, Origin);
	}
}

void ASkirmishAI::TryTrain(AHoldTheLineGameState* GS)
{
	if (ABuildingActor* HQ = FindBuilding(GS, EBuildingType::Headquarters))
	{
		if (HQ->IsComplete() && CountUnits(GS, EUnitType::Worker) < 10)
		{
			HQ->QueueTrain(EUnitType::Worker);
		}
	}
	if (ABuildingActor* Barracks = FindBuilding(GS, EBuildingType::Barracks))
	{
		if (Barracks->IsComplete())
		{
			if (CountUnits(GS, EUnitType::Line) < 6)
			{
				Barracks->QueueTrain(EUnitType::Line);
			}
			else if (CountUnits(GS, EUnitType::Drummer) < 1)
			{
				Barracks->QueueTrain(EUnitType::Drummer);
			}
			else if (CountUnits(GS, EUnitType::Line) < 16)
			{
				Barracks->QueueTrain(EUnitType::Line);
			}
			else if (CountUnits(GS, EUnitType::Trumpeter) < 1)
			{
				Barracks->QueueTrain(EUnitType::Trumpeter);
			}
			else if (CountUnits(GS, EUnitType::Specialist) < 3)
			{
				Barracks->QueueTrain(EUnitType::Specialist);
			}
			else if (CountUnits(GS, EUnitType::Cavalry) < 2)
			{
				Barracks->QueueTrain(EUnitType::Cavalry);
			}
		}
	}
	if (ABuildingActor* Park = FindBuilding(GS, EBuildingType::ArtilleryPark))
	{
		if (Park->IsComplete() && CountUnits(GS, EUnitType::Artillery) < 2)
		{
			Park->QueueTrain(EUnitType::Artillery);
		}
	}
	if (ABuildingActor* Tent = FindBuilding(GS, EBuildingType::MedicalTent))
	{
		if (Tent->IsComplete() && Tent->CountAssignedMedics() < 2)
		{
			Tent->QueueTrain(EUnitType::Medic);
		}
	}
}

void ASkirmishAI::SetRallies(AHoldTheLineGameState* GS)
{
	ABuildingActor* HQ = GS->FindHeadquarters(Faction);
	if (!HQ)
	{
		return;
	}

	MusterPoint = HoldTheLineTerrain::SnapToGround(GetWorld(), HQ->GetActorLocation() + FVector(-1800.f, -1800.f, 0.f), 0.f);
	ContestPoint = PickContestPoint(GS);

	if (ABuildingActor* Barracks = FindBuilding(GS, EBuildingType::Barracks))
	{
		if (Barracks->CanSetRallyPoint())
		{
			Barracks->SetRallyPoint(MusterPoint);
		}
	}
	if (ABuildingActor* Park = FindBuilding(GS, EBuildingType::ArtilleryPark))
	{
		if (Park->CanSetRallyPoint())
		{
			Park->SetRallyPoint(MusterPoint);
		}
	}
	if (ABuildingActor* Tent = FindBuilding(GS, EBuildingType::MedicalTent))
	{
		if (Tent->CanSetRallyPoint())
		{
			Tent->SetRallyPoint(MusterPoint);
		}
	}
}

FVector ASkirmishAI::PickContestPoint(AHoldTheLineGameState* GS) const
{
	if (ABuildingActor* EnemyHQ = GS ? GS->FindHeadquarters(Faction == EFaction::British ? EFaction::Continental : EFaction::British) : nullptr)
	{
		return EnemyHQ->GetActorLocation();
	}
	if (AUnitCharacter* Enemy = GS ? GS->FindNearestEnemyUnit(Faction, MusterPoint, 20000.f) : nullptr)
	{
		return Enemy->GetActorLocation();
	}
	return MusterPoint;
}

void ASkirmishAI::AssignBurial(AHoldTheLineGameState* GS)
{
	if (!FindBuilding(GS, EBuildingType::Graveyard))
	{
		return;
	}
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFaction() != Faction || !Unit->IsWorker())
		{
			continue;
		}
		if (Unit->GetOrder() != EUnitOrder::Idle && Unit->GetOrder() != EUnitOrder::Gather)
		{
			continue;
		}
		if (AActor* Body = GS->FindNearestUnburiedBody(Unit->GetActorLocation(), 3200.f))
		{
			Unit->IssueBury(Body);
			return;
		}
	}
}

void ASkirmishAI::CollectMilitary(AHoldTheLineGameState* GS, TArray<AUnitCharacter*>& OutUnits) const
{
	OutUnits.Reset();
	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == Faction && !Unit->IsWorker() && !Unit->IsNonCombatSupport())
		{
			OutUnits.Add(Unit);
		}
	}
}

void ASkirmishAI::OrderForce(AHoldTheLineGameState* GS, const TArray<AUnitCharacter*>& Units, const FVector& Destination, AActor* AttackTarget, bool bAttackMove)
{
	if (Units.Num() == 0)
	{
		return;
	}

	ALineFormationManager* Formations = ALineFormationManager::Get(GetWorld());
	TArray<AUnitCharacter*> LineUnits;
	for (AUnitCharacter* Unit : Units)
	{
		if (Formations && Formations->ShouldUseLineFormation(Unit))
		{
			LineUnits.Add(Unit);
			continue;
		}

		if (AUnitCharacter* EnemyUnit = Cast<AUnitCharacter>(AttackTarget))
		{
			if (Unit->GetOrder() != EUnitOrder::Attack || Unit->AttackTarget.Get() != EnemyUnit)
			{
				Unit->IssueAttackUnit(EnemyUnit);
			}
		}
		else if (ABuildingActor* EnemyBuilding = Cast<ABuildingActor>(AttackTarget))
		{
			if (Unit->GetOrder() != EUnitOrder::Attack || Unit->AttackTarget.Get() != EnemyBuilding)
			{
				Unit->IssueAttackBuilding(EnemyBuilding);
			}
		}
		else if (Unit->GetOrder() == EUnitOrder::Idle || FVector::Dist2D(Unit->MoveDestination, Destination) > 280.f)
		{
			Unit->IssueMove(Destination, bAttackMove);
		}
	}

	if (LineUnits.Num() >= 2 && Formations)
	{
		bool bNeedsOrder = false;
		for (AUnitCharacter* Unit : LineUnits)
		{
			if (!Unit->IsInLineFormation() || FVector::Dist2D(Unit->GetFormationSlot(), Destination) > 520.f
				|| (AttackTarget && Unit->AttackTarget.Get() != AttackTarget))
			{
				bNeedsOrder = true;
				break;
			}
		}
		if (bNeedsOrder)
		{
			Formations->FormLine(Faction, LineUnits, Destination, AttackTarget, bAttackMove);
		}
	}
	else if (LineUnits.Num() == 1)
	{
		AUnitCharacter* Unit = LineUnits[0];
		if (AUnitCharacter* EnemyUnit = Cast<AUnitCharacter>(AttackTarget))
		{
			Unit->IssueAttackUnit(EnemyUnit);
		}
		else if (ABuildingActor* EnemyBuilding = Cast<ABuildingActor>(AttackTarget))
		{
			Unit->IssueAttackBuilding(EnemyBuilding);
		}
		else if (Unit->GetOrder() == EUnitOrder::Idle || FVector::Dist2D(Unit->MoveDestination, Destination) > 280.f)
		{
			Unit->IssueMove(Destination, bAttackMove);
		}
	}

	(void)GS;
}

void ASkirmishAI::TryAttack(AHoldTheLineGameState* GS)
{
	ABuildingActor* HQ = GS->FindHeadquarters(Faction);
	ABuildingActor* EnemyHQ = GS->FindHeadquarters(EFaction::Continental);
	if (!HQ || !EnemyHQ)
	{
		return;
	}

	TArray<AUnitCharacter*> Military;
	CollectMilitary(GS, Military);
	Military.Sort([](const AUnitCharacter& A, const AUnitCharacter& B)
	{
		return A.GetUniqueID() < B.GetUniqueID();
	});
	if (Military.Num() == 0)
	{
		bAttacking = false;
		AttackWaveTimer = 0.f;
		return;
	}

	const FVector HQLoc = HQ->GetActorLocation();
	const int32 ThreatAtHQ = CountEnemyMilitaryNear(GS, HQLoc, 3400.f);
	if (ThreatAtHQ >= 3)
	{
		bAttacking = false;
		AUnitCharacter* Threat = GS->FindNearestEnemyUnit(Faction, HQLoc, 3400.f);
		OrderForce(GS, Military, HQLoc + FVector(-700.f, -700.f, 0.f), Threat, true);
		return;
	}

	const int32 MilitaryCount = Military.Num();
	float AttackTime = 70.f;
	int32 AttackCount = 12;
	int32 ForceCount = 16;
	if (Difficulty == EAIDifficulty::Easy)
	{
		AttackTime = 110.f;
		AttackCount = 16;
		ForceCount = 22;
	}
	else if (Difficulty == EAIDifficulty::Hard)
	{
		AttackTime = 45.f;
		AttackCount = 10;
		ForceCount = 12;
	}
	if (!bAttacking && ((MatchTime > AttackTime && MilitaryCount >= AttackCount) || MilitaryCount >= ForceCount))
	{
		bAttacking = true;
	}

	if (bAttacking)
	{
		AActor* AttackTarget = EnemyHQ;
		FVector PushGoal = EnemyHQ->GetActorLocation();
		if (AUnitCharacter* NearbyEnemy = GS->FindNearestEnemyUnit(Faction, Military[0]->GetActorLocation(), 2400.f))
		{
			AttackTarget = NearbyEnemy;
			PushGoal = NearbyEnemy->GetActorLocation();
		}
		OrderForce(GS, Military, PushGoal, AttackTarget, true);
		return;
	}

	AActor* ArmyTarget = EnemyHQ;
	FVector ArmyGoal = EnemyHQ->GetActorLocation();
	if (AUnitCharacter* EnemyArmy = GS->FindNearestEnemyUnit(Faction, Military[0]->GetActorLocation(), 8000.f))
	{
		ArmyTarget = EnemyArmy;
		ArmyGoal = EnemyArmy->GetActorLocation();
	}
	OrderForce(GS, Military, ArmyGoal, ArmyTarget, true);
}
