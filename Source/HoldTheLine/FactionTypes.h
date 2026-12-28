#pragma once

#include "CoreMinimal.h"
#include "FactionTypes.generated.h"

UENUM(BlueprintType)
enum class EFaction : uint8
{
	Neutral,
	Continental,
	British
};

UENUM(BlueprintType)
enum class EAIDifficulty : uint8
{
	Easy,
	Medium,
	Hard
};

UENUM(BlueprintType)
enum class EMatchMode : uint8
{
	Skirmish,
	Multiplayer
};

UENUM(BlueprintType)
enum class EBindAction : uint8
{
	CameraForward,
	CameraBack,
	CameraLeft,
	CameraRight,
	CameraForwardAlt,
	CameraBackAlt,
	CameraLeftAlt,
	CameraRightAlt,
	RotateLeft,
	RotateRight,
	BuildMode,
	RotateBuildingLeft,
	RotateBuildingRight,
	QueueModifier,
	QueueModifierAlt,
	AttackMoveModifier,
	AttackMoveModifierAlt,
	Cancel,
	Select,
	Command,
	Squad0,
	Squad1,
	Squad2,
	Squad3,
	Squad4,
	Squad5,
	Squad6,
	Squad7,
	Squad8,
	Squad9,
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EResourceType : uint8
{
	Timber,
	Food,
	Powder
};

UENUM(BlueprintType)
enum class EUnitType : uint8
{
	Worker,
	Line,
	Specialist,
	Cavalry,
	Artillery,
	Medic,
	Drummer,
	Trumpeter
};

UENUM(BlueprintType)
enum class EBuildingType : uint8
{
	Headquarters,
	Farm,
	LumberCamp,
	PowderMill,
	Barracks,
	ArtilleryPark,
	Trench,
	Fort,
	MedicalTent,
	Graveyard
};

UENUM(BlueprintType)
enum class EUnitOrder : uint8
{
	Idle,
	Move,
	AttackMove,
	Attack,
	Gather,
	Build,
	Work,
	ReturnResources,
	Recover,
	Patrol,
	Hold,
	Bury
};

UENUM(BlueprintType)
enum class EUnitStance : uint8
{
	Aggressive,
	Defensive,
	StandGround,
	NoAttack
};

UENUM(BlueprintType)
enum class EMatchResult : uint8
{
	InProgress,
	ContinentalVictory,
	BritishVictory
};

USTRUCT(BlueprintType)
struct FResourceWallet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resources")
	int32 Timber = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resources")
	int32 Food = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resources")
	int32 Powder = 0;

	int32 Get(EResourceType Type) const;
	void Add(EResourceType Type, int32 Amount);
	bool CanAfford(const FResourceWallet& Cost) const;
	void Spend(const FResourceWallet& Cost);
};

USTRUCT(BlueprintType)
struct FUnitStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealth = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MoveSpeed = 380.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackDamage = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackRange = 700.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ReloadTime = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AggroRange = 1100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 CarryCapacity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float GatherTime = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 GatherAmount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	FResourceWallet TrainCost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float TrainTime = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float CapsuleRadius = 42.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float CapsuleHalfHeight = 88.f;
};

USTRUCT(BlueprintType)
struct FBuildingStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealth = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	FResourceWallet Cost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float BuildTime = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	FVector Extent = FVector(180.f, 180.f, 140.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	bool bDropOffAll = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	bool bDropOffTimber = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	bool bDropOffFood = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	bool bDropOffPowder = false;
};

class HOLDTHELINE_API FHoldTheLineData
{
public:
	static FUnitStats GetUnitStats(EFaction Faction, EUnitType UnitType);
	static FBuildingStats GetBuildingStats(EBuildingType BuildingType);
	static FText GetFactionName(EFaction Faction);
	static FText GetResourceName(EResourceType ResourceType);
	static FLinearColor GetFactionColor(EFaction Faction);
	static bool CanTrain(EBuildingType BuildingType, EUnitType UnitType);
	static bool AcceptsResource(EBuildingType BuildingType, EResourceType ResourceType);
	static EResourceType ResourceForBuilding(EBuildingType BuildingType);
	static int32 GetSoldierCost(EUnitType UnitType);
	static int32 GetTrainSoldierCost(EUnitType UnitType);
	static int32 GetSoldierCap();
	static FText GetStanceName(EUnitStance Stance);
};
