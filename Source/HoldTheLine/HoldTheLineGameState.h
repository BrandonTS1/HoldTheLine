#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "FactionTypes.h"
#include "HoldTheLineGameState.generated.h"

class ABuildingActor;
class AUnitCharacter;
class ALineFormationManager;
class ATownFlagActor;
class AActor;

UCLASS()
class HOLDTHELINE_API AHoldTheLineGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AHoldTheLineGameState();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "Match")
	FResourceWallet GetWallet(EFaction Faction) const;

	bool CanAfford(EFaction Faction, const FResourceWallet& Cost) const;
	bool Spend(EFaction Faction, const FResourceWallet& Cost);
	void AddResource(EFaction Faction, EResourceType Type, int32 Amount);

	void RegisterBuilding(ABuildingActor* Building);
	void UnregisterBuilding(ABuildingActor* Building);
	void RegisterUnit(AUnitCharacter* Unit);
	void UnregisterUnit(AUnitCharacter* Unit);

	ABuildingActor* FindHeadquarters(EFaction Faction) const;
	ABuildingActor* FindNearestDropOff(EFaction Faction, EResourceType ResourceType, const FVector& From) const;
	AUnitCharacter* FindNearestEnemyUnit(EFaction Faction, const FVector& From, float MaxRange) const;
	AUnitCharacter* FindNearestDownedUnit(const FVector& From, float MaxRange, const AUnitCharacter* IgnoreClaimedBy = nullptr) const;
	ABuildingActor* FindNearestEnemyBuilding(EFaction Faction, const FVector& From, float MaxRange) const;
	ABuildingActor* FindNearestMedicalTent(EFaction Faction, const FVector& From) const;
	ABuildingActor* FindNearestGraveyard(EFaction Faction, const FVector& From) const;
	AActor* FindNearestUnburiedBody(const FVector& From, float MaxRange, const AActor* Ignore = nullptr) const;
	void InitializeTowns();
	EFaction GetTownOwner(int32 TownIndex) const;
	int32 GetTownCount() const { return 0; }
	FVector GetTownCenter(int32 TownIndex) const;
	int32 GetOwnedTownCount(EFaction Faction) const;
	float GetTownRadius(int32 TownIndex) const;
	EFaction GetTownChallenger(int32 TownIndex) const;
	float GetTownCaptureProgress(int32 TownIndex) const;
	void GetTownIncomePerTick(EFaction Faction, int32& OutFood, int32& OutPowder) const;
	void SetMatchPaused(bool bPaused);
	bool IsMatchPaused() const { return bMatchPaused; }
	void StartTreaty(float Seconds);
	bool IsTreatyActive() const { return TreatyRemaining > 0.f; }
	float GetTreatyRemaining() const { return TreatyRemaining; }

	const TArray<TObjectPtr<ABuildingActor>>& GetBuildings() const { return Buildings; }
	const TArray<TObjectPtr<AUnitCharacter>>& GetUnits() const { return Units; }

	void NotifyHeadquartersDestroyed(EFaction Faction);
	EMatchResult GetMatchResult() const { return MatchResult; }
	bool IsMatchOver() const { return MatchResult != EMatchResult::InProgress; }

	void SetFormationManager(ALineFormationManager* Manager) { FormationManager = Manager; }
	ALineFormationManager* GetFormationManager() const { return FormationManager; }

	bool HasGuerrillaWarfare(EFaction Faction) const;
	bool UsesLineDoctrine(EFaction Faction) const { return !HasGuerrillaWarfare(Faction); }
	void UnlockGuerrillaWarfare(EFaction Faction);
	void NotifyDeadBody(const FVector& Location, const FRotator& Rotation, EFaction Faction, int32 Seed);
	void NotifyCannonCrater(const FVector& Location, float Radius);

	int32 GetSoldierCap() const { return FHoldTheLineData::GetSoldierCap(); }
	int32 GetSoldierCount(EFaction Faction) const;
	int32 GetQueuedSoldierCount(EFaction Faction) const;
	bool CanAddSoldiers(EFaction Faction, int32 Cost) const;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	EFaction PlayerFaction = EFaction::Continental;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	EMatchMode MatchMode = EMatchMode::Skirmish;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Match")
	EAIDifficulty Difficulty = EAIDifficulty::Medium;

protected:
	UPROPERTY(Replicated)
	FResourceWallet ContinentalWallet;

	UPROPERTY(Replicated)
	FResourceWallet BritishWallet;

	UPROPERTY()
	TArray<TObjectPtr<ABuildingActor>> Buildings;

	UPROPERTY()
	TArray<TObjectPtr<AUnitCharacter>> Units;

	UPROPERTY(Replicated)
	EMatchResult MatchResult = EMatchResult::InProgress;

	UPROPERTY(ReplicatedUsing = OnRep_TownOwners)
	TArray<EFaction> ReplicatedTownOwners;

	UPROPERTY(Replicated)
	TArray<EFaction> ReplicatedTownChallengers;

	UPROPERTY(Replicated)
	TArray<float> ReplicatedTownProgress;

	UPROPERTY(Replicated)
	bool bMatchPaused = false;

	UPROPERTY(Replicated)
	float TreatyRemaining = 0.f;

	UPROPERTY(Replicated)
	bool bContinentalGuerrillaWarfare = false;

	UPROPERTY(Replicated)
	bool bBritishGuerrillaWarfare = false;

	ALineFormationManager* FormationManager = nullptr;

	FResourceWallet& WalletFor(EFaction Faction);
	const FResourceWallet& WalletFor(EFaction Faction) const;
	void UpdateTownCapture(float DeltaSeconds);
	void UpdateTownIncome(float DeltaSeconds);
	void UpdateBattlefield(float DeltaSeconds);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSpawnDeadBody(FVector_NetQuantize Location, FRotator Rotation, EFaction Faction, int32 Seed);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSpawnCannonCrater(FVector_NetQuantize Location, float Radius);
	void SyncTownOwners();
	UFUNCTION()
	void OnRep_TownOwners();

	struct FTownCapture
	{
		FVector Center = FVector::ZeroVector;
		float Radius = 900.f;
		EFaction Owner = EFaction::Neutral;
		EFaction Challenger = EFaction::Neutral;
		float Progress = 0.f;
		TWeakObjectPtr<ATownFlagActor> Flag;
	};

	TArray<FTownCapture> Towns;
	float TownIncomeTimer = 0.f;
};
