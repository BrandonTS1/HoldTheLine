#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FactionTypes.h"
#include "UnitCharacter.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class AResourceNode;
class ABuildingActor;
class AUnitAIController;

UCLASS()
class HOLDTHELINE_API AUnitCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AUnitCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitializeUnit(EFaction InFaction, EUnitType InType);

	EFaction GetFaction() const { return Faction; }
	EUnitType GetUnitType() const { return UnitType; }
	EUnitOrder GetOrder() const { return CurrentOrder; }
	EUnitStance GetStance() const { return Stance; }
	bool IsHoldingPosition() const { return bHoldPosition || CurrentOrder == EUnitOrder::Hold; }
	bool CanAutoEngage() const;
	bool CanChase() const;
	float GetEffectiveAggroRange() const;
	FVector GetPatrolHome() const { return PatrolHome; }
	FVector GetPatrolTarget() const { return PatrolTarget; }
	bool IsPatrollingTowardTarget() const { return bPatrolTowardTarget; }
	void FlipPatrolDirection();
	bool IsDead() const { return bDead; }
	bool IsDowned() const { return bDowned; }
	bool IsBeingCarried() const { return bBeingCarried; }
	bool IsCarryingCasualty() const { return bCarryingCasualty; }
	void SetCarriedBy(AUnitCharacter* Medic);
	bool IsCapExempt() const { return bCapExempt; }
	bool IsWorker() const { return UnitType == EUnitType::Worker; }
	bool IsMedic() const { return UnitType == EUnitType::Medic; }
	bool IsDrummer() const { return UnitType == EUnitType::Drummer; }
	bool IsTrumpeter() const { return UnitType == EUnitType::Trumpeter; }
	bool IsMoraleSupport() const { return IsDrummer() || IsTrumpeter(); }
	bool IsNonCombatSupport() const { return IsMedic() || IsMoraleSupport(); }
	bool IsLineInfantry() const { return UnitType == EUnitType::Line; }
	bool CanFormLine() const
	{
		return UnitType == EUnitType::Line
			|| UnitType == EUnitType::Specialist
			|| UnitType == EUnitType::Cavalry
			|| UnitType == EUnitType::Artillery;
	}
	bool IsSelected() const { return bSelected; }
	bool IsInLineFormation() const { return bInLineFormation; }
	int32 GetFormationId() const { return FormationId; }
	FVector GetFormationSlot() const { return FormationSlot; }
	FVector GetFormationFacing() const { return FormationFacing; }
	bool CanFireIndependently() const;
	float GetHealth() const { return Health; }
	float GetMaxHealth() const { return MaxHealth; }
	float GetMorale() const { return Morale; }
	float GetSickness() const { return Sickness; }
	bool IsRouting() const { return bRouting; }
	bool IsSick() const { return Sickness >= 35.f; }
	bool IsFullySick() const { return Sickness >= 100.f; }
	const FUnitStats& GetStats() const { return Stats; }
	void AdjustMorale(float Delta);
	void AdjustSickness(float Delta);
	void TreatAtMedicalTent(float DeltaSeconds);
	bool IsTreatyBlockingCombat() const;

	void SetSelected(bool bSelectedIn);
	void IssueMove(const FVector& Destination, bool bAttackMove, bool bQueue = false);
	void IssueAttackUnit(AUnitCharacter* Target);
	void IssueAttackBuilding(ABuildingActor* Target);
	void IssueGather(AResourceNode* Node);
	void IssueBuild(ABuildingActor* Site);
	void IssueAssign(ABuildingActor* Building);
	void IssueRecover(AUnitCharacter* Target);
	void IssueBury(AActor* Body);
	ABuildingActor* FindRecoveryTent() const;
	void DropCarriedCasualty();
	void IssuePatrol(const FVector& Destination);
	void IssueHold();
	void SetStance(EUnitStance NewStance);
	void CycleStance();
	bool AdvanceQueuedOrder();
	void ClearQueuedOrders();
	void SetHomeTent(ABuildingActor* Tent);
	ABuildingActor* GetHomeTent() const { return HomeTent.Get(); }
	void ReviveFromDowned(EFaction NewFaction);
	void IssueFormationMove(const FVector& Slot, bool bAttackMove);
	void IssueFormationAttack(AActor* Target, const FVector& Slot);
	void IssueFormationHold(const FVector& Slot, const FVector& Facing);
	void JoinFormation(int32 InFormationId, const FVector& Slot, const FVector& Facing);
	void SetFormationSlot(const FVector& Slot, const FVector& Facing);
	void ClearFormation();
	void LeaveFormation();
	void StopOrder();
	ABuildingActor* GetWorkTarget() const { return WorkTarget.Get(); }

	void ApplyDamageAmount(float Amount);
	AUnitAIController* GetUnitAI() const;
	void FaceActor(const AActor* Target);
	bool TryBeginMusketShot(AActor* Target);
	bool IsFiringMusket() const { return CombatAnim != ECombatAnim::None && CombatAnim != ECombatAnim::Aim; }
	void RestoreHoldStanceIfNeeded();

	UPROPERTY()
	TWeakObjectPtr<AActor> AttackTarget;

	UPROPERTY()
	TWeakObjectPtr<AResourceNode> GatherTarget;

	UPROPERTY()
	TWeakObjectPtr<ABuildingActor> BuildTarget;

	UPROPERTY()
	TWeakObjectPtr<ABuildingActor> WorkTarget;

	UPROPERTY()
	TWeakObjectPtr<ABuildingActor> DropOffTarget;

	UPROPERTY()
	TWeakObjectPtr<AUnitCharacter> RecoverTarget;

	UPROPERTY()
	TWeakObjectPtr<AActor> BuryTarget;

	UPROPERTY()
	TWeakObjectPtr<AUnitCharacter> CarrierMedic;

	UPROPERTY()
	TWeakObjectPtr<ABuildingActor> HomeTent;

	FVector MoveDestination = FVector::ZeroVector;
	FVector PatrolHome = FVector::ZeroVector;
	FVector PatrolTarget = FVector::ZeroVector;
	int32 CarriedAmount = 0;
	EResourceType CarriedType = EResourceType::Timber;
	float ActionTimer = 0.f;
	float ReloadRemaining = 0.f;
	float FootstepTimer = 0.f;
	bool bHasAttackMoveDestination = false;
	UPROPERTY(Replicated)
	bool bHoldPosition = false;
	bool bPatrolTowardTarget = true;
	bool bPlayerPickedStance = false;
	EUnitStance StanceBeforeHold = EUnitStance::Aggressive;
	bool bMoraleShocked = false;
	FVector LastClientLocation = FVector::ZeroVector;
	bool bHasLastClientLocation = false;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> SelectionRing;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> MusketMesh;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> WheelMeshL;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> WheelMeshR;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TArray<TObjectPtr<USkeletalMeshComponent>> CrewMeshes;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<USkeletalMeshComponent> RiderMesh;

	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> InstrumentMesh;

	UPROPERTY(ReplicatedUsing = OnRep_UnitIdentity)
	EFaction Faction = EFaction::Continental;

	UPROPERTY(ReplicatedUsing = OnRep_UnitIdentity)
	EUnitType UnitType = EUnitType::Worker;

	UPROPERTY(Replicated)
	EUnitOrder CurrentOrder = EUnitOrder::Idle;

	UPROPERTY(Replicated)
	EUnitStance Stance = EUnitStance::Aggressive;

	UPROPERTY()
	FUnitStats Stats;

	UPROPERTY(Replicated)
	float Health = 50.f;

	UPROPERTY(Replicated)
	float Morale = 100.f;

	UPROPERTY(Replicated)
	float Sickness = 0.f;

	UPROPERTY(Replicated)
	float MaxHealth = 50.f;

	UPROPERTY(Replicated)
	bool bDead = false;

	UPROPERTY(ReplicatedUsing = OnRep_Downed)
	bool bDowned = false;

	UPROPERTY(Replicated)
	bool bRouting = false;

	UPROPERTY()
	bool bBeingCarried = false;

	UPROPERTY()
	bool bCarryingCasualty = false;

	UPROPERTY()
	bool bCarryingBody = false;

	UPROPERTY()
	bool bCapExempt = false;

	float DownedTimer = 0.f;
	float LastBloodTime = -10.f;

	UPROPERTY()
	bool bSelected = false;

	UFUNCTION()
	void OnRep_UnitIdentity();
	UFUNCTION()
	void OnRep_Downed();
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayShot(AActor* Target, bool bHit, FVector_NetQuantize Impact);
	void ApplyVisuals();
	void ApplyImportedMesh();
	void ApplyFieldGunMesh();
	void ApplyFieldGunMaterial(UStaticMeshComponent* MeshComp);
	void SetupArtilleryCrew();
	void UpdateArtilleryVisuals(bool bMoving, float DeltaSeconds);
	void PlayCrewAnimation(USkeletalMeshComponent* CrewMesh, UAnimSequence* Anim, bool bLoop, float PlayRate, bool bPauseAtStart);
	UAnimSequence* LoadCrewAnim(const TCHAR* ContinentalPath, const TCHAR* BritishPath) const;
	void UpdateWalkAnimation(bool bMoving);
	void UpdateCombatAnimation(float DeltaSeconds);
	void PlayUnitAnimation(UAnimSequence* Anim, bool bLoop, float PlayRate, float StartTime = 0.f);
	UAnimSequence* LoadCombatAnim(const TCHAR* ContinentalPath, const TCHAR* BritishPath) const;
	UAnimSequence* LoadUnitAnim(const TCHAR* Path) const;
	void PlayLoopingAnimation(USkeletalMeshComponent* MeshComp, UAnimSequence* Anim, FString& CurrentPath, const TCHAR* Path);
	void ApplyCavalryRider();
	const TCHAR* GetIdleAnimPath() const;
	const TCHAR* GetWalkAnimPath() const;
	const TCHAR* GetWorkAnimPath() const;
	void SetupMusket();
	void UpdateMusketPose();
	void HolsterMusket();
	FTransform GetHolsteredMusketTransform() const;
	FTransform GetAimedMusketTransform() const;
	FVector GetMuzzleLocation() const;
	void SpawnMuzzleSmoke();
	void SpawnMissImpact(const AActor* Target);
	float GetHitChance(const AActor* Target) const;
	void FinishMusketShot();
	void PlayShotVisuals(AActor* Target, bool bHit, const FVector& Impact);
	FVector ComputeMissImpact(const AActor* Target) const;
	void HandleDeath();
	void EnterDowned();
	void FinishPermanentDeath();
	void LeaveUnclaimedGrave();
	void UpdateMoraleAndSickness(float DeltaSeconds);
	void ApplyFullSicknessPenalty();
	float GetReloadDuration(float MinimumReload = 0.f) const;
	void ShockNearbyMorale();
	void ApplyMoraleSupportVisual();
	void UpdateSupportSound(float DeltaSeconds);
	float SupportSoundTimer = 0.f;

	UPROPERTY()
	TObjectPtr<class UAudioComponent> SupportLoop;
	void BeginRout();
	void DropCarriedBody();
	void FinishBurial();
	void SpawnBloodPuddle(bool bDeath);
	void ApplyDownedPose();
	void ClearDownedPose();

	enum class ECombatAnim : uint8
	{
		None,
		DrawShoot,
		Aim,
		Reload
	};
	FVector ChooseSteerPoint(const FVector& Goal, float Accept) const;
	bool IsPathClear(const FVector& From, const FVector& To, const FVector& Goal, float Accept) const;
	bool OverlapsBlockingBuilding(const FVector& Location, const FVector& Goal, float Accept) const;
	void MoveToward(const FVector& SteerTarget, const FVector& Goal, float Accept, float DeltaSeconds);
	void SeparateFromNearbyUnits();
	void UpdateStuckRecovery(const FVector& Goal, float DeltaSeconds);

	float StuckTimer = 0.f;
	float LastGoalDistance = -1.f;
	FVector LastStuckGoal = FVector::ZeroVector;
	bool bHasLastStuckGoal = false;
	int32 DetourSign = 1;
	float DetourHold = 0.f;

	TArray<FVector> QueuedDestinations;
	TArray<bool> QueuedAttackMoves;
	bool bInLineFormation = false;
	int32 FormationId = INDEX_NONE;
	FVector FormationSlot = FVector::ZeroVector;
	FVector FormationFacing = FVector::ForwardVector;
	bool bUsingImportedMesh = false;
	bool bWalkAnimationPlaying = false;
	FString CurrentLoopAnimPath;
	FString CurrentRiderAnimPath;
	ECombatAnim CombatAnim = ECombatAnim::None;
	bool bMusketDrawn = false;
	bool bShotResolved = false;
	float CombatAnimTime = 0.f;
	float CombatFireTime = 0.f;
	float CombatClipLength = 0.f;
	float MusketDrawAlpha = 0.f;
	FVector MusketLocalBarrelAxis = FVector::ForwardVector;
	FVector MusketLocalCenter = FVector::ZeroVector;
	float MusketHalfLength = 55.f;
	FName MusketSpineBone = TEXT("Spine02");
	FTransform MusketHolsterRelative = FTransform::Identity;
	TWeakObjectPtr<AActor> PendingShotTarget;
	float FieldGunScale = 1.f;
	float WheelSpinDegrees = 0.f;
	float WheelRadius = 47.f;
	FVector LastArtilleryLocation = FVector::ZeroVector;
	bool bArtilleryCrewReady = false;
	bool bCrewPoseInitialized = false;
	bool bLastArtilleryMoving = false;
	ECombatAnim LastCrewCombatAnim = ECombatAnim::None;
	TArray<bool> CrewWalkPlaying;
};
