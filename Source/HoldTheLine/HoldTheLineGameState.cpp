#include "HoldTheLineGameState.h"
#include "HoldTheLineGameMode.h"
#include "BuildingActor.h"
#include "UnitCharacter.h"
#include "LineFormationManager.h"
#include "TownFlagActor.h"
#include "CannonCraterActor.h"
#include "TerrainGround.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "HoldTheLineAudio.h"

AHoldTheLineGameState::AHoldTheLineGameState()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	ContinentalWallet.Timber = 220;
	ContinentalWallet.Food = 220;
	ContinentalWallet.Powder = 120;

	BritishWallet.Timber = 220;
	BritishWallet.Food = 220;
	BritishWallet.Powder = 120;
}

void AHoldTheLineGameState::BeginPlay()
{
	Super::BeginPlay();
	if (UWorld* World = GetWorld())
	{
		const FString MapName = World->GetMapName();
		if (MapName.Contains(TEXT("Skirmish")) || MapName.Contains(TEXT("Lexington")))
		{
			AHoldTheLineGameMode::EnsureWorldBasics(World);
			HoldTheLineTerrain::SpawnMassachusettsTerrain(World);
			HoldTheLineTerrain::SpawnColonyDressing(World);
			if (!ALineFormationManager::Get(World))
			{
				FActorSpawnParameters FormationParams;
				FormationParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				World->SpawnActor<ALineFormationManager>(ALineFormationManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, FormationParams);
			}
		}
	}
}

void AHoldTheLineGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHoldTheLineGameState, PlayerFaction);
	DOREPLIFETIME(AHoldTheLineGameState, MatchMode);
	DOREPLIFETIME(AHoldTheLineGameState, Difficulty);
	DOREPLIFETIME(AHoldTheLineGameState, ContinentalWallet);
	DOREPLIFETIME(AHoldTheLineGameState, BritishWallet);
	DOREPLIFETIME(AHoldTheLineGameState, MatchResult);
	DOREPLIFETIME(AHoldTheLineGameState, ReplicatedTownOwners);
	DOREPLIFETIME(AHoldTheLineGameState, ReplicatedTownChallengers);
	DOREPLIFETIME(AHoldTheLineGameState, ReplicatedTownProgress);
	DOREPLIFETIME(AHoldTheLineGameState, bMatchPaused);
	DOREPLIFETIME(AHoldTheLineGameState, TreatyRemaining);
	DOREPLIFETIME(AHoldTheLineGameState, bContinentalGuerrillaWarfare);
	DOREPLIFETIME(AHoldTheLineGameState, bBritishGuerrillaWarfare);
}

void AHoldTheLineGameState::SyncTownOwners()
{
	ReplicatedTownOwners.Reset();
	ReplicatedTownChallengers.Reset();
	ReplicatedTownProgress.Reset();
	for (const FTownCapture& Town : Towns)
	{
		ReplicatedTownOwners.Add(Town.Owner);
		ReplicatedTownChallengers.Add(Town.Challenger);
		ReplicatedTownProgress.Add(Town.Progress);
	}
}

void AHoldTheLineGameState::OnRep_TownOwners()
{
	Towns.Reset();
}

void AHoldTheLineGameState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && !bMatchPaused && MatchResult == EMatchResult::InProgress)
	{
		if (TreatyRemaining > 0.f)
		{
			TreatyRemaining = FMath::Max(0.f, TreatyRemaining - DeltaSeconds);
		}
		UpdateBattlefield(DeltaSeconds);
	}
}

void AHoldTheLineGameState::SetMatchPaused(bool bPaused)
{
	bMatchPaused = bPaused;
}

void AHoldTheLineGameState::StartTreaty(float Seconds)
{
	TreatyRemaining = FMath::Max(0.f, Seconds);
}

FResourceWallet& AHoldTheLineGameState::WalletFor(EFaction Faction)
{
	return Faction == EFaction::British ? BritishWallet : ContinentalWallet;
}

const FResourceWallet& AHoldTheLineGameState::WalletFor(EFaction Faction) const
{
	return Faction == EFaction::British ? BritishWallet : ContinentalWallet;
}

FResourceWallet AHoldTheLineGameState::GetWallet(EFaction Faction) const
{
	return WalletFor(Faction);
}

bool AHoldTheLineGameState::CanAfford(EFaction Faction, const FResourceWallet& Cost) const
{
	return WalletFor(Faction).CanAfford(Cost);
}

bool AHoldTheLineGameState::Spend(EFaction Faction, const FResourceWallet& Cost)
{
	if (!CanAfford(Faction, Cost))
	{
		return false;
	}
	WalletFor(Faction).Spend(Cost);
	return true;
}

void AHoldTheLineGameState::AddResource(EFaction Faction, EResourceType Type, int32 Amount)
{
	WalletFor(Faction).Add(Type, Amount);
}

void AHoldTheLineGameState::RegisterBuilding(ABuildingActor* Building)
{
	if (Building)
	{
		Buildings.AddUnique(Building);
	}
}

void AHoldTheLineGameState::UnregisterBuilding(ABuildingActor* Building)
{
	Buildings.Remove(Building);
}

void AHoldTheLineGameState::RegisterUnit(AUnitCharacter* Unit)
{
	if (Unit)
	{
		Units.AddUnique(Unit);
	}
}

void AHoldTheLineGameState::UnregisterUnit(AUnitCharacter* Unit)
{
	Units.Remove(Unit);
}

ABuildingActor* AHoldTheLineGameState::FindHeadquarters(EFaction Faction) const
{
	for (ABuildingActor* Building : Buildings)
	{
		if (IsValid(Building) && Building->GetFaction() == Faction && Building->GetBuildingType() == EBuildingType::Headquarters && !Building->IsDestroyed())
		{
			return Building;
		}
	}
	return nullptr;
}

ABuildingActor* AHoldTheLineGameState::FindNearestDropOff(EFaction Faction, EResourceType ResourceType, const FVector& From) const
{
	ABuildingActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (ABuildingActor* Building : Buildings)
	{
		if (!IsValid(Building) || Building->GetFaction() != Faction || !Building->IsComplete() || Building->IsDestroyed())
		{
			continue;
		}
		if (!FHoldTheLineData::AcceptsResource(Building->GetBuildingType(), ResourceType))
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(From, Building->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Building;
		}
	}
	return Best;
}

AUnitCharacter* AHoldTheLineGameState::FindNearestEnemyUnit(EFaction Faction, const FVector& From, float MaxRange) const
{
	AUnitCharacter* Best = nullptr;
	float BestDistSq = FMath::Square(MaxRange);
	for (AUnitCharacter* Unit : Units)
	{
		if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFaction() == Faction || Unit->GetFaction() == EFaction::Neutral)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(From, Unit->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Unit;
		}
	}
	return Best;
}

AUnitCharacter* AHoldTheLineGameState::FindNearestDownedUnit(const FVector& From, float MaxRange, const AUnitCharacter* IgnoreClaimedBy) const
{
	AUnitCharacter* Best = nullptr;
	float BestDistSq = FMath::Square(MaxRange);
	for (AUnitCharacter* Unit : Units)
	{
		if (!IsValid(Unit) || !Unit->IsDowned())
		{
			continue;
		}

		bool bClaimed = false;
		for (AUnitCharacter* Other : Units)
		{
			if (IsValid(Other) && Other != IgnoreClaimedBy && Other->IsMedic() && !Other->IsDead() && Other->RecoverTarget.Get() == Unit)
			{
				bClaimed = true;
				break;
			}
		}
		if (bClaimed)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(From, Unit->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Unit;
		}
	}
	return Best;
}

ABuildingActor* AHoldTheLineGameState::FindNearestEnemyBuilding(EFaction Faction, const FVector& From, float MaxRange) const
{
	ABuildingActor* Best = nullptr;
	float BestDistSq = FMath::Square(MaxRange);
	for (ABuildingActor* Building : Buildings)
	{
		if (!IsValid(Building) || Building->IsDestroyed() || Building->GetFaction() == Faction || Building->GetFaction() == EFaction::Neutral)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(From, Building->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Building;
		}
	}
	return Best;
}

void AHoldTheLineGameState::NotifyHeadquartersDestroyed(EFaction Faction)
{
	if (MatchResult != EMatchResult::InProgress)
	{
		return;
	}

	MatchResult = Faction == EFaction::Continental ? EMatchResult::BritishVictory : EMatchResult::ContinentalVictory;
}

bool AHoldTheLineGameState::HasGuerrillaWarfare(EFaction Faction) const
{
	return Faction == EFaction::British ? bBritishGuerrillaWarfare : bContinentalGuerrillaWarfare;
}

int32 AHoldTheLineGameState::GetSoldierCount(EFaction Faction) const
{
	int32 Count = 0;
	for (AUnitCharacter* Unit : Units)
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == Faction && !Unit->IsCapExempt())
		{
			Count += FHoldTheLineData::GetSoldierCost(Unit->GetUnitType());
		}
	}
	return Count;
}

int32 AHoldTheLineGameState::GetQueuedSoldierCount(EFaction Faction) const
{
	int32 Count = 0;
	for (ABuildingActor* Building : Buildings)
	{
		if (!IsValid(Building) || Building->IsDestroyed() || Building->GetFaction() != Faction)
		{
			continue;
		}
		for (const EUnitType QueuedType : Building->GetTrainQueue())
		{
			Count += FHoldTheLineData::GetTrainSoldierCost(QueuedType);
		}
	}
	return Count;
}

bool AHoldTheLineGameState::CanAddSoldiers(EFaction Faction, int32 Cost) const
{
	if (Cost <= 0)
	{
		return true;
	}
	return GetSoldierCount(Faction) + GetQueuedSoldierCount(Faction) + Cost <= GetSoldierCap();
}

void AHoldTheLineGameState::UnlockGuerrillaWarfare(EFaction Faction)
{
	if (Faction == EFaction::British)
	{
		bBritishGuerrillaWarfare = true;
	}
	else
	{
		bContinentalGuerrillaWarfare = true;
	}

	if (FormationManager)
	{
		FormationManager->ReleaseFaction(Faction);
	}
}

ABuildingActor* AHoldTheLineGameState::FindNearestGraveyard(EFaction Faction, const FVector& From) const
{
	ABuildingActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (ABuildingActor* Building : Buildings)
	{
		if (!IsValid(Building) || Building->GetFaction() != Faction || !Building->IsComplete() || Building->IsDestroyed())
		{
			continue;
		}
		if (Building->GetBuildingType() != EBuildingType::Graveyard)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(From, Building->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Building;
		}
	}
	return Best;
}

AActor* AHoldTheLineGameState::FindNearestUnburiedBody(const FVector& From, float MaxRange, const AActor* Ignore) const
{
	TArray<AActor*> Bodies;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("DeadBody"), Bodies);
	AActor* Best = nullptr;
	float BestDistSq = MaxRange * MaxRange;
	for (AActor* Body : Bodies)
	{
		if (!IsValid(Body) || Body == Ignore || Body->IsHidden() || Body->ActorHasTag(TEXT("Buried")) || Body->ActorHasTag(TEXT("ClaimedBody")))
		{
			continue;
		}
		const float DistSq = FVector::DistSquared2D(From, Body->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Body;
		}
	}
	return Best;
}

ABuildingActor* AHoldTheLineGameState::FindNearestMedicalTent(EFaction Faction, const FVector& From) const
{
	ABuildingActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (ABuildingActor* Building : Buildings)
	{
		if (!IsValid(Building) || Building->GetFaction() != Faction || !Building->IsComplete() || Building->IsDestroyed())
		{
			continue;
		}
		if (Building->GetBuildingType() != EBuildingType::MedicalTent)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(From, Building->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Building;
		}
	}
	return Best;
}

void AHoldTheLineGameState::NotifyDeadBody(const FVector& Location, const FRotator& Rotation, EFaction Faction, int32 Seed)
{
	if (HasAuthority())
	{
		MulticastSpawnDeadBody(Location, Rotation, Faction, Seed);
	}
}

void AHoldTheLineGameState::NotifyCannonCrater(const FVector& Location, float Radius)
{
	(void)Location;
	(void)Radius;
}

void AHoldTheLineGameState::MulticastSpawnDeadBody_Implementation(FVector_NetQuantize Location, FRotator Rotation, EFaction Faction, int32 Seed)
{
	if (HasAuthority())
	{
		return;
	}
	HoldTheLineTerrain::SpawnDeadBody(GetWorld(), Location, Rotation, Faction, Seed);
}

void AHoldTheLineGameState::MulticastSpawnCannonCrater_Implementation(FVector_NetQuantize Location, float Radius)
{
	(void)Location;
	(void)Radius;
}

void AHoldTheLineGameState::InitializeTowns()
{
	Towns.Reset();
}

EFaction AHoldTheLineGameState::GetTownOwner(int32 TownIndex) const
{
	if (!HasAuthority() && ReplicatedTownOwners.IsValidIndex(TownIndex))
	{
		return ReplicatedTownOwners[TownIndex];
	}
	return Towns.IsValidIndex(TownIndex) ? Towns[TownIndex].Owner : EFaction::Neutral;
}

FVector AHoldTheLineGameState::GetTownCenter(int32 TownIndex) const
{
	return Towns.IsValidIndex(TownIndex) ? Towns[TownIndex].Center : FVector::ZeroVector;
}

int32 AHoldTheLineGameState::GetOwnedTownCount(EFaction Faction) const
{
	(void)Faction;
	return 0;
}

float AHoldTheLineGameState::GetTownRadius(int32 TownIndex) const
{
	return Towns.IsValidIndex(TownIndex) ? Towns[TownIndex].Radius : 0.f;
}

EFaction AHoldTheLineGameState::GetTownChallenger(int32 TownIndex) const
{
	if (!HasAuthority() && ReplicatedTownChallengers.IsValidIndex(TownIndex))
	{
		return ReplicatedTownChallengers[TownIndex];
	}
	return Towns.IsValidIndex(TownIndex) ? Towns[TownIndex].Challenger : EFaction::Neutral;
}

float AHoldTheLineGameState::GetTownCaptureProgress(int32 TownIndex) const
{
	if (!HasAuthority() && ReplicatedTownProgress.IsValidIndex(TownIndex))
	{
		return ReplicatedTownProgress[TownIndex];
	}
	return Towns.IsValidIndex(TownIndex) ? Towns[TownIndex].Progress : 0.f;
}

void AHoldTheLineGameState::GetTownIncomePerTick(EFaction Faction, int32& OutFood, int32& OutPowder) const
{
	(void)Faction;
	OutFood = 0;
	OutPowder = 0;
}

void AHoldTheLineGameState::UpdateTownIncome(float DeltaSeconds)
{
	(void)DeltaSeconds;
}

void AHoldTheLineGameState::UpdateBattlefield(float DeltaSeconds)
{
	for (ABuildingActor* Building : Buildings)
	{
		if (!IsValid(Building) || !Building->IsComplete() || Building->IsDestroyed() || Building->GetBuildingType() != EBuildingType::MedicalTent)
		{
			continue;
		}
		for (AUnitCharacter* Unit : Units)
		{
			if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFaction() != Building->GetFaction())
			{
				continue;
			}
			if (FVector::Dist2D(Unit->GetActorLocation(), Building->GetActorLocation()) <= 420.f)
			{
				Unit->TreatAtMedicalTent(DeltaSeconds);
			}
		}
	}
}

void AHoldTheLineGameState::UpdateTownCapture(float DeltaSeconds)
{
	(void)DeltaSeconds;
}
