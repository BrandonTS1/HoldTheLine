#include "FactionTypes.h"

int32 FResourceWallet::Get(EResourceType Type) const
{
	switch (Type)
	{
	case EResourceType::Timber: return Timber;
	case EResourceType::Food: return Food;
	default: return Powder;
	}
}

void FResourceWallet::Add(EResourceType Type, int32 Amount)
{
	switch (Type)
	{
	case EResourceType::Timber: Timber += Amount; break;
	case EResourceType::Food: Food += Amount; break;
	default: Powder += Amount; break;
	}
}

bool FResourceWallet::CanAfford(const FResourceWallet& Cost) const
{
	return Timber >= Cost.Timber && Food >= Cost.Food && Powder >= Cost.Powder;
}

void FResourceWallet::Spend(const FResourceWallet& Cost)
{
	Timber -= Cost.Timber;
	Food -= Cost.Food;
	Powder -= Cost.Powder;
}

static FResourceWallet MakeCost(int32 Timber, int32 Food, int32 Powder)
{
	FResourceWallet Cost;
	Cost.Timber = Timber;
	Cost.Food = Food;
	Cost.Powder = Powder;
	return Cost;
}

FUnitStats FHoldTheLineData::GetUnitStats(EFaction Faction, EUnitType UnitType)
{
	FUnitStats Stats;
	const bool bContinental = Faction == EFaction::Continental;

	switch (UnitType)
	{
	case EUnitType::Worker:
		Stats.DisplayName = bContinental ? NSLOCTEXT("HoldTheLine", "Militiaman", "Militiaman") : NSLOCTEXT("HoldTheLine", "CampFollower", "Camp Follower");
		Stats.MaxHealth = bContinental ? 45.f : 35.f;
		Stats.MoveSpeed = 400.f;
		Stats.AttackDamage = bContinental ? 6.f : 3.f;
		Stats.AttackRange = 280.f;
		Stats.ReloadTime = 2.0f;
		Stats.AggroRange = 500.f;
		Stats.CarryCapacity = 10;
		Stats.GatherTime = 1.35f;
		Stats.GatherAmount = 8;
		Stats.TrainCost = MakeCost(0, 50, 0);
		Stats.TrainTime = 7.f;
		break;
	case EUnitType::Line:
		Stats.DisplayName = bContinental ? NSLOCTEXT("HoldTheLine", "ContinentalRegular", "Continental Regular") : NSLOCTEXT("HoldTheLine", "LineInfantry", "Line Infantry");
		Stats.MaxHealth = bContinental ? 80.f : 85.f;
		Stats.MoveSpeed = 350.f;
		Stats.AttackDamage = bContinental ? 12.f : 13.f;
		Stats.AttackRange = 950.f;
		Stats.ReloadTime = 2.15f;
		Stats.AggroRange = 1200.f;
		Stats.TrainCost = MakeCost(0, 60, 20);
		Stats.TrainTime = 10.f;
		break;
	case EUnitType::Specialist:
		if (bContinental)
		{
			Stats.DisplayName = NSLOCTEXT("HoldTheLine", "Rifleman", "Rifleman");
			Stats.MaxHealth = 62.f;
			Stats.MoveSpeed = 340.f;
			Stats.AttackDamage = 17.f;
			Stats.AttackRange = 1450.f;
			Stats.ReloadTime = 3.1f;
			Stats.AggroRange = 1600.f;
			Stats.TrainCost = MakeCost(0, 100, 45);
		}
		else
		{
			Stats.DisplayName = NSLOCTEXT("HoldTheLine", "Grenadier", "Grenadier");
			Stats.MaxHealth = 115.f;
			Stats.MoveSpeed = 320.f;
			Stats.AttackDamage = 18.f;
			Stats.AttackRange = 720.f;
			Stats.ReloadTime = 2.35f;
			Stats.AggroRange = 1000.f;
			Stats.TrainCost = MakeCost(0, 110, 50);
		}
		Stats.TrainTime = 12.f;
		break;
	case EUnitType::Cavalry:
		Stats.DisplayName = bContinental ? NSLOCTEXT("HoldTheLine", "LightDragoon", "Light Dragoon") : NSLOCTEXT("HoldTheLine", "Dragoon", "Dragoon");
		Stats.MaxHealth = 92.f;
		Stats.MoveSpeed = 560.f;
		Stats.AttackDamage = 14.f;
		Stats.AttackRange = 420.f;
		Stats.ReloadTime = 1.6f;
		Stats.AggroRange = 1100.f;
		Stats.TrainCost = MakeCost(20, 80, 15);
		Stats.TrainTime = 12.f;
		Stats.CapsuleRadius = 72.f;
		Stats.CapsuleHalfHeight = 118.f;
		break;
	case EUnitType::Medic:
		Stats.DisplayName = bContinental ? NSLOCTEXT("HoldTheLine", "ContinentalMedic", "Medic") : NSLOCTEXT("HoldTheLine", "BritishMedic", "Surgeon");
		Stats.MaxHealth = 48.f;
		Stats.MoveSpeed = 370.f;
		Stats.AttackDamage = 0.f;
		Stats.AttackRange = 0.f;
		Stats.ReloadTime = 2.0f;
		Stats.AggroRange = 0.f;
		Stats.TrainCost = MakeCost(0, 50, 0);
		Stats.TrainTime = 9.f;
		break;
	case EUnitType::Drummer:
		Stats.DisplayName = bContinental ? NSLOCTEXT("HoldTheLine", "ContinentalDrummer", "Drummer") : NSLOCTEXT("HoldTheLine", "BritishDrummer", "Drummer");
		Stats.MaxHealth = 42.f;
		Stats.MoveSpeed = 355.f;
		Stats.AttackDamage = 0.f;
		Stats.AttackRange = 0.f;
		Stats.ReloadTime = 2.0f;
		Stats.AggroRange = 0.f;
		Stats.TrainCost = MakeCost(10, 40, 5);
		Stats.TrainTime = 8.f;
		break;
	case EUnitType::Trumpeter:
		Stats.DisplayName = bContinental ? NSLOCTEXT("HoldTheLine", "ContinentalTrumpeter", "Trumpeter") : NSLOCTEXT("HoldTheLine", "BritishTrumpeter", "Trumpeter");
		Stats.MaxHealth = 44.f;
		Stats.MoveSpeed = 360.f;
		Stats.AttackDamage = 0.f;
		Stats.AttackRange = 0.f;
		Stats.ReloadTime = 2.0f;
		Stats.AggroRange = 0.f;
		Stats.TrainCost = MakeCost(10, 45, 8);
		Stats.TrainTime = 9.f;
		break;
	case EUnitType::Artillery:
	default:
		Stats.DisplayName = bContinental ? NSLOCTEXT("HoldTheLine", "FieldGun", "Field Gun") : NSLOCTEXT("HoldTheLine", "RoyalArtillery", "Royal Artillery");
		Stats.MaxHealth = 70.f;
		Stats.MoveSpeed = 210.f;
		Stats.AttackDamage = 42.f;
		Stats.AttackRange = 1850.f;
		Stats.ReloadTime = 4.8f;
		Stats.AggroRange = 2000.f;
		Stats.TrainCost = MakeCost(60, 40, 80);
		Stats.TrainTime = 16.f;
		Stats.CapsuleRadius = 70.f;
		Stats.CapsuleHalfHeight = 70.f;
		break;
	}

	return Stats;
}

FBuildingStats FHoldTheLineData::GetBuildingStats(EBuildingType BuildingType)
{
	FBuildingStats Stats;
	switch (BuildingType)
	{
	case EBuildingType::Headquarters:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "Headquarters", "Headquarters");
		Stats.MaxHealth = 1600.f;
		Stats.Cost = MakeCost(0, 0, 0);
		Stats.BuildTime = 1.f;
		Stats.Extent = FVector(260.f, 260.f, 180.f);
		Stats.bDropOffAll = true;
		break;
	case EBuildingType::Farm:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "Farm", "Farm");
		Stats.MaxHealth = 420.f;
		Stats.Cost = MakeCost(80, 0, 0);
		Stats.BuildTime = 10.f;
		Stats.Extent = FVector(200.f, 200.f, 110.f);
		Stats.bDropOffFood = true;
		break;
	case EBuildingType::LumberCamp:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "LumberCamp", "Lumber Camp");
		Stats.MaxHealth = 420.f;
		Stats.Cost = MakeCost(70, 0, 0);
		Stats.BuildTime = 10.f;
		Stats.Extent = FVector(180.f, 180.f, 120.f);
		Stats.bDropOffTimber = true;
		break;
	case EBuildingType::PowderMill:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "PowderMill", "Powder Mill");
		Stats.MaxHealth = 460.f;
		Stats.Cost = MakeCost(90, 40, 0);
		Stats.BuildTime = 12.f;
		Stats.Extent = FVector(170.f, 170.f, 150.f);
		Stats.bDropOffPowder = true;
		break;
	case EBuildingType::Barracks:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "Barracks", "Barracks");
		Stats.MaxHealth = 700.f;
		Stats.Cost = MakeCost(120, 0, 40);
		Stats.BuildTime = 14.f;
		Stats.Extent = FVector(230.f, 200.f, 150.f);
		break;
	case EBuildingType::ArtilleryPark:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "ArtilleryPark", "Artillery Park");
		Stats.MaxHealth = 680.f;
		Stats.Cost = MakeCost(150, 0, 80);
		Stats.BuildTime = 16.f;
		Stats.Extent = FVector(240.f, 220.f, 130.f);
		break;
	case EBuildingType::Trench:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "Trench", "Trench");
		Stats.MaxHealth = 320.f;
		Stats.Cost = MakeCost(30, 0, 0);
		Stats.BuildTime = 5.f;
		Stats.Extent = FVector(250.f, 90.f, 52.f);
		break;
	case EBuildingType::Fort:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "Fort", "Fort");
		Stats.MaxHealth = 1500.f;
		Stats.Cost = MakeCost(160, 0, 40);
		Stats.BuildTime = 18.f;
		Stats.Extent = FVector(300.f, 300.f, 140.f);
		break;
	case EBuildingType::MedicalTent:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "MedicalTent", "Medical Tent");
		Stats.MaxHealth = 480.f;
		Stats.Cost = MakeCost(100, 40, 0);
		Stats.BuildTime = 12.f;
		Stats.Extent = FVector(190.f, 170.f, 120.f);
		break;
	case EBuildingType::Graveyard:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "Graveyard", "Graveyard");
		Stats.MaxHealth = 360.f;
		Stats.Cost = MakeCost(60, 0, 0);
		Stats.BuildTime = 8.f;
		Stats.Extent = FVector(180.f, 160.f, 70.f);
		break;
	default:
		Stats.DisplayName = NSLOCTEXT("HoldTheLine", "ArtilleryPark", "Artillery Park");
		Stats.MaxHealth = 680.f;
		Stats.Cost = MakeCost(150, 0, 80);
		Stats.BuildTime = 16.f;
		Stats.Extent = FVector(240.f, 220.f, 130.f);
		break;
	}
	return Stats;
}

FText FHoldTheLineData::GetFactionName(EFaction Faction)
{
	switch (Faction)
	{
	case EFaction::Continental: return NSLOCTEXT("HoldTheLine", "ContinentalArmy", "Continental Army");
	case EFaction::British: return NSLOCTEXT("HoldTheLine", "BritishArmy", "British Army");
	default: return NSLOCTEXT("HoldTheLine", "Neutral", "Neutral");
	}
}

FText FHoldTheLineData::GetResourceName(EResourceType ResourceType)
{
	switch (ResourceType)
	{
	case EResourceType::Timber: return NSLOCTEXT("HoldTheLine", "Timber", "Timber");
	case EResourceType::Food: return NSLOCTEXT("HoldTheLine", "Food", "Food");
	default: return NSLOCTEXT("HoldTheLine", "Powder", "Powder");
	}
}

FLinearColor FHoldTheLineData::GetFactionColor(EFaction Faction)
{
	switch (Faction)
	{
	case EFaction::Continental: return FLinearColor(0.12f, 0.28f, 0.72f);
	case EFaction::British: return FLinearColor(0.72f, 0.12f, 0.12f);
	default: return FLinearColor(0.35f, 0.32f, 0.22f);
	}
}

bool FHoldTheLineData::CanTrain(EBuildingType BuildingType, EUnitType UnitType)
{
	if (BuildingType == EBuildingType::Headquarters)
	{
		return UnitType == EUnitType::Worker;
	}
	if (BuildingType == EBuildingType::Barracks)
	{
		return UnitType == EUnitType::Line
			|| UnitType == EUnitType::Specialist
			|| UnitType == EUnitType::Cavalry
			|| UnitType == EUnitType::Drummer
			|| UnitType == EUnitType::Trumpeter;
	}
	if (BuildingType == EBuildingType::ArtilleryPark)
	{
		return UnitType == EUnitType::Artillery;
	}
	if (BuildingType == EBuildingType::MedicalTent)
	{
		return UnitType == EUnitType::Medic;
	}
	return false;
}

bool FHoldTheLineData::AcceptsResource(EBuildingType BuildingType, EResourceType ResourceType)
{
	const FBuildingStats Stats = GetBuildingStats(BuildingType);
	if (Stats.bDropOffAll)
	{
		return true;
	}
	if (ResourceType == EResourceType::Timber) return Stats.bDropOffTimber;
	if (ResourceType == EResourceType::Food) return Stats.bDropOffFood;
	return Stats.bDropOffPowder;
}

EResourceType FHoldTheLineData::ResourceForBuilding(EBuildingType BuildingType)
{
	if (BuildingType == EBuildingType::LumberCamp) return EResourceType::Timber;
	if (BuildingType == EBuildingType::Farm) return EResourceType::Food;
	return EResourceType::Powder;
}

int32 FHoldTheLineData::GetSoldierCost(EUnitType UnitType)
{
	if (UnitType == EUnitType::Worker)
	{
		return 0;
	}
	if (UnitType == EUnitType::Medic || UnitType == EUnitType::Drummer || UnitType == EUnitType::Trumpeter)
	{
		return 1;
	}
	if (UnitType == EUnitType::Artillery)
	{
		return 20;
	}
	return 1;
}

int32 FHoldTheLineData::GetTrainSoldierCost(EUnitType UnitType)
{
	const int32 SpawnCount = UnitType == EUnitType::Specialist ? 2 : 1;
	return GetSoldierCost(UnitType) * SpawnCount;
}

int32 FHoldTheLineData::GetSoldierCap()
{
	return 75;
}

FText FHoldTheLineData::GetStanceName(EUnitStance Stance)
{
	switch (Stance)
	{
	case EUnitStance::Defensive:
		return NSLOCTEXT("HoldTheLine", "StanceDefensive", "Defensive");
	case EUnitStance::StandGround:
		return NSLOCTEXT("HoldTheLine", "StanceStandGround", "Stand Ground");
	case EUnitStance::NoAttack:
		return NSLOCTEXT("HoldTheLine", "StanceNoAttack", "No Attack");
	default:
		return NSLOCTEXT("HoldTheLine", "StanceAggressive", "Aggressive");
	}
}
