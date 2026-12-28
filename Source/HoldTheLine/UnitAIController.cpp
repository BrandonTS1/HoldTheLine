#include "UnitAIController.h"
#include "UnitCharacter.h"
#include "BuildingActor.h"
#include "ResourceNode.h"
#include "HoldTheLineGameState.h"
#include "LineFormationManager.h"
#include "Navigation/PathFollowingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "HoldTheLine.h"
#include "HoldTheLineAudio.h"


AUnitAIController::AUnitAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	bSetControlRotationFromPawnOrientation = false;
}

void AUnitAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Unit = Cast<AUnitCharacter>(InPawn);
}

void AUnitAIController::MoveToWorld(const FVector& Destination)
{
	SteerTo(Destination, 60.f);
}

void AUnitAIController::SteerTo(const FVector& Destination, float AcceptRadius)
{
	if (!Unit)
	{
		return;
	}

	const float Dist = FVector::Dist2D(Unit->GetActorLocation(), Destination);
	if (Dist <= AcceptRadius)
	{
		StopMovement();
		return;
	}

	StopMovement();
}

void AUnitAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority() || !Unit || Unit->IsDead())
	{
		return;
	}

	switch (Unit->GetOrder())
	{
	case EUnitOrder::Move:
	case EUnitOrder::AttackMove:
		UpdateMove(DeltaSeconds);
		break;
	case EUnitOrder::Attack:
		UpdateAttack(DeltaSeconds);
		break;
	case EUnitOrder::Gather:
	case EUnitOrder::ReturnResources:
		UpdateGather(DeltaSeconds);
		break;
	case EUnitOrder::Build:
		UpdateBuild(DeltaSeconds);
		break;
	case EUnitOrder::Work:
		UpdateWork(DeltaSeconds);
		break;
	case EUnitOrder::Recover:
		UpdateRecover(DeltaSeconds);
		break;
	case EUnitOrder::Patrol:
		UpdatePatrol(DeltaSeconds);
		break;
	case EUnitOrder::Hold:
		UpdateHold(DeltaSeconds);
		break;
	default:
		UpdateIdle(DeltaSeconds);
		break;
	}
}

void AUnitAIController::UpdateIdle(float DeltaSeconds)
{
	AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>();
	if (!GS)
	{
		return;
	}

	if (Unit->IsInLineFormation())
	{
		SteerTo(Unit->GetFormationSlot(), 22.f);
		return;
	}

	if (Unit->IsMedic())
	{
		if (AUnitCharacter* Downed = GS->FindNearestDownedUnit(Unit->GetActorLocation(), 2400.f, Unit))
		{
			Unit->IssueRecover(Downed);
		}
		return;
	}

	if (Unit->IsMoraleSupport())
	{
		return;
	}

	AActor* Enemy = FindStanceEnemy();
	if (!Enemy)
	{
		return;
	}

	if (!Unit->CanChase())
	{
		if (IsInRange(Enemy, Unit->GetStats().AttackRange))
		{
			StopMovement();
			Unit->FaceActor(Enemy);
			TryFireAt(Enemy);
		}
		return;
	}

	if (ALineFormationManager* Manager = ALineFormationManager::Get(GetWorld()))
	{
		if (Manager->ShouldUseLineFormation(Unit) && Unit->CanChase())
		{
			Manager->HandleIdleAggro(Unit, Enemy);
			return;
		}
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

AActor* AUnitAIController::FindStanceEnemy() const
{
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS || !Unit || !Unit->CanAutoEngage())
	{
		return nullptr;
	}

	const float AggroRange = Unit->GetEffectiveAggroRange();
	AActor* Enemy = GS->FindNearestEnemyUnit(Unit->GetFaction(), Unit->GetActorLocation(), AggroRange);
	if (!Enemy && !Unit->IsWorker())
	{
		Enemy = GS->FindNearestEnemyBuilding(Unit->GetFaction(), Unit->GetActorLocation(), AggroRange * 0.75f);
	}
	return Enemy;
}

void AUnitAIController::UpdateMove(float DeltaSeconds)
{
	if (Unit->IsInLineFormation())
	{
		SteerTo(Unit->GetFormationSlot(), 22.f);
		return;
	}

	if (Unit->GetOrder() == EUnitOrder::AttackMove && Unit->CanAutoEngage())
	{
		if (AActor* Enemy = FindStanceEnemy())
		{
			Unit->AttackTarget = Enemy;
			UpdateAttack(DeltaSeconds);
			return;
		}
	}

	SteerTo(Unit->MoveDestination, 90.f);
	if (FVector::Dist2D(Unit->GetActorLocation(), Unit->MoveDestination) <= 90.f)
	{
		if (!Unit->AdvanceQueuedOrder())
		{
			Unit->StopOrder();
		}
	}
}

void AUnitAIController::UpdateAttack(float DeltaSeconds)
{
	AActor* Target = ResolveAttackTarget();
	if (!Target)
	{
		if (Unit->GetOrder() == EUnitOrder::Hold || Unit->IsHoldingPosition())
		{
			Unit->IssueHold();
			return;
		}
		if (Unit->GetOrder() == EUnitOrder::Patrol)
		{
			return;
		}
		if (Unit->bHasAttackMoveDestination)
		{
			Unit->IssueMove(Unit->MoveDestination, true);
			return;
		}
		if (!Unit->AdvanceQueuedOrder())
		{
			Unit->StopOrder();
		}
		return;
	}

	if (Unit->IsInLineFormation())
	{
		if (FVector::Dist2D(Unit->GetActorLocation(), Unit->GetFormationSlot()) > 22.f)
		{
			SteerTo(Unit->GetFormationSlot(), 22.f);
			return;
		}
		StopMovement();
		Unit->FaceActor(Target);
		return;
	}

	const float Range = Unit->GetStats().AttackRange;
	if (!IsInRange(Target, Range))
	{
		if (!Unit->CanChase())
		{
			if (Unit->IsHoldingPosition())
			{
				Unit->IssueHold();
			}
			else
			{
				Unit->StopOrder();
			}
			return;
		}
		SteerTo(Target->GetActorLocation(), FMath::Max(80.f, Range * 0.86f));
		return;
	}

	StopMovement();
	Unit->FaceActor(Target);
	TryFireAt(Target);
}

AActor* AUnitAIController::ResolveAttackTarget() const
{
	AActor* Target = Unit->AttackTarget.Get();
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

bool AUnitAIController::IsInRange(const AActor* Target, float Range) const
{
	return Target && FVector::Dist2D(Unit->GetActorLocation(), Target->GetActorLocation()) <= Range;
}

void AUnitAIController::TryFireAt(AActor* Target)
{
	if (!Target || Unit->ReloadRemaining > 0.f || !Unit->CanFireIndependently())
	{
		return;
	}

	Unit->TryBeginMusketShot(Target);
}

void AUnitAIController::UpdateGather(float DeltaSeconds)
{
	AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>();
	AResourceNode* Node = Unit->GatherTarget.Get();
	if (!GS)
	{
		return;
	}

	if (Unit->CarriedAmount >= Unit->GetStats().CarryCapacity || !Node || Node->IsDepleted())
	{
		if (Unit->CarriedAmount <= 0)
		{
			if (ABuildingActor* AssignedBuilding = Unit->WorkTarget.Get())
			{
				if (AssignedBuilding->CanAssignWorkers())
				{
					Unit->IssueAssign(AssignedBuilding);
					return;
				}
			}
			if (Node && Node->IsDepleted())
			{
				Unit->StopOrder();
			}
			return;
		}

		ABuildingActor* DropOff = Unit->DropOffTarget.Get();
		if (!DropOff || DropOff->IsDestroyed() || !DropOff->IsComplete())
		{
			DropOff = GS->FindNearestDropOff(Unit->GetFaction(), Unit->CarriedType, Unit->GetActorLocation());
			Unit->DropOffTarget = DropOff;
		}
		if (!DropOff)
		{
			return;
		}

		const float DistToDrop = FMath::Min(
			FVector::Dist2D(Unit->GetActorLocation(), DropOff->GetActorLocation()),
			FVector::Dist2D(Unit->GetActorLocation(), DropOff->GetDropOffLocation()));
		if (DistToDrop > 420.f)
		{
			SteerTo(DropOff->GetActorLocation(), 200.f);
			return;
		}

		GS->AddResource(Unit->GetFaction(), Unit->CarriedType, Unit->CarriedAmount);
		Unit->CarriedAmount = 0;
		ABuildingActor* AssignedBuilding = Unit->WorkTarget.Get();
		Unit->DropOffTarget.Reset();
		if (AssignedBuilding && AssignedBuilding->CanAssignWorkers())
		{
			Unit->IssueAssign(AssignedBuilding);
		}
		else if (Node && !Node->IsDepleted())
		{
			Unit->IssueGather(Node);
		}
		else
		{
			Unit->StopOrder();
		}
		return;
	}

	if (FVector::Dist2D(Unit->GetActorLocation(), Node->GetWorkLocation()) > 150.f)
	{
		SteerTo(Node->GetWorkLocation(), 140.f);
		return;
	}

	StopMovement();
	Unit->ActionTimer += DeltaSeconds;
	if (Unit->ActionTimer >= Unit->GetStats().GatherTime)
	{
		Unit->ActionTimer = 0.f;
		const int32 Space = Unit->GetStats().CarryCapacity - Unit->CarriedAmount;
		const int32 Taken = Node->Harvest(FMath::Min(Unit->GetStats().GatherAmount, Space));
		Unit->CarriedAmount += Taken;
		Unit->CarriedType = Node->GetResourceType();
		if (Taken > 0)
		{
			UHoldTheLineAudio::PlayCue(Unit, EHoldTheLineSound::Gather, Unit->GetActorLocation(), FMath::FRandRange(0.92f, 1.08f));
		}
	}
}

void AUnitAIController::UpdatePatrol(float DeltaSeconds)
{
	if (Unit->CanAutoEngage())
	{
		if (AActor* Enemy = FindStanceEnemy())
		{
			Unit->AttackTarget = Enemy;
			UpdateAttack(DeltaSeconds);
			return;
		}
	}

	const FVector Destination = Unit->IsPatrollingTowardTarget() ? Unit->GetPatrolTarget() : Unit->GetPatrolHome();
	SteerTo(Destination, 90.f);
	if (FVector::Dist2D(Unit->GetActorLocation(), Destination) <= 90.f)
	{
		Unit->FlipPatrolDirection();
	}
}

void AUnitAIController::UpdateHold(float DeltaSeconds)
{
	StopMovement();
	AActor* Enemy = FindStanceEnemy();
	if (!Enemy)
	{
		return;
	}

	if (IsInRange(Enemy, Unit->GetStats().AttackRange))
	{
		Unit->FaceActor(Enemy);
		TryFireAt(Enemy);
	}
}

void AUnitAIController::UpdateRecover(float DeltaSeconds)
{
	AUnitCharacter* Target = Unit->RecoverTarget.Get();
	if (!Target || !Target->IsDowned())
	{
		Unit->StopOrder();
		return;
	}

	if (Unit->IsCarryingCasualty())
	{
		if (ABuildingActor* Tent = Unit->FindRecoveryTent())
		{
			if (FVector::Dist2D(Unit->GetActorLocation(), Tent->GetActorLocation()) > 280.f)
			{
				SteerTo(Tent->GetActorLocation(), 240.f);
			}
			else
			{
				StopMovement();
			}
		}
		return;
	}

	if (FVector::Dist2D(Unit->GetActorLocation(), Target->GetActorLocation()) > 180.f)
	{
		SteerTo(Target->GetActorLocation(), 150.f);
	}
	else
	{
		StopMovement();
	}
}

void AUnitAIController::UpdateBuild(float DeltaSeconds)
{
	ABuildingActor* Site = Unit->BuildTarget.Get();
	if (!Site || Site->IsDestroyed())
	{
		Unit->StopOrder();
		return;
	}
	if (Site->IsComplete())
	{
		Unit->StopOrder();
		return;
	}

	if (FVector::Dist2D(Unit->GetActorLocation(), Site->GetActorLocation()) > 380.f)
	{
		SteerTo(Site->GetActorLocation(), 340.f);
		return;
	}

	StopMovement();
	Site->AddConstructionWork(DeltaSeconds);
}

AResourceNode* AUnitAIController::FindNearestResource(EResourceType Type, const FVector& From) const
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

void AUnitAIController::UpdateWork(float DeltaSeconds)
{
	ABuildingActor* Site = Unit->WorkTarget.Get();
	if (!Site || Site->IsDestroyed() || !Site->CanAssignWorkers())
	{
		Unit->StopOrder();
		return;
	}

	if (Site->GetBuildingType() == EBuildingType::Farm)
	{
		if (FVector::Dist2D(Unit->GetActorLocation(), Site->GetActorLocation()) > 380.f)
		{
			SteerTo(Site->GetActorLocation(), 340.f);
			return;
		}
		StopMovement();
		return;
	}

	EResourceType Wanted = EResourceType::Timber;
	bool bAnyResource = false;
	if (Site->GetBuildingType() == EBuildingType::PowderMill)
	{
		Wanted = EResourceType::Powder;
	}
	else if (Site->GetBuildingType() == EBuildingType::Headquarters)
	{
		bAnyResource = true;
	}
	else if (Site->GetBuildingType() != EBuildingType::LumberCamp)
	{
		if (FVector::Dist2D(Unit->GetActorLocation(), Site->GetActorLocation()) > 380.f)
		{
			SteerTo(Site->GetActorLocation(), 340.f);
			return;
		}
		StopMovement();
		return;
	}

	AResourceNode* Node = nullptr;
	if (bAnyResource)
	{
		AResourceNode* Timber = FindNearestResource(EResourceType::Timber, Site->GetActorLocation());
		AResourceNode* Food = FindNearestResource(EResourceType::Food, Site->GetActorLocation());
		AResourceNode* Powder = FindNearestResource(EResourceType::Powder, Site->GetActorLocation());
		Node = Timber;
		auto Closer = [&](AResourceNode* Candidate)
		{
			if (!Candidate)
			{
				return;
			}
			if (!Node || FVector::DistSquared(Site->GetActorLocation(), Candidate->GetActorLocation()) < FVector::DistSquared(Site->GetActorLocation(), Node->GetActorLocation()))
			{
				Node = Candidate;
			}
		};
		Closer(Food);
		Closer(Powder);
	}
	else
	{
		Node = FindNearestResource(Wanted, Site->GetActorLocation());
	}

	if (!Node)
	{
		if (FVector::Dist2D(Unit->GetActorLocation(), Site->GetActorLocation()) > 380.f)
		{
			SteerTo(Site->GetActorLocation(), 340.f);
			return;
		}
		StopMovement();
		return;
	}

	Unit->IssueGather(Node);
	Unit->WorkTarget = Site;
	Unit->DropOffTarget = Site;
}
