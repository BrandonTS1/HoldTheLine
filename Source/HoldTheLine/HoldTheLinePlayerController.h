#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FactionTypes.h"
#include "HoldTheLinePlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class ARTSCameraPawn;
class AUnitCharacter;
class ABuildingActor;
class USkirmishHUD;
class AResourceNode;

UCLASS()
class HOLDTHELINE_API AHoldTheLinePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AHoldTheLinePlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	const TArray<AUnitCharacter*>& GetSelectedUnits() const { return SelectedUnits; }
	ABuildingActor* GetSelectedBuilding() const { return SelectedBuilding.Get(); }
	FString GetStatusMessage() const { return StatusMessage; }
	int32 GetSquadCount(int32 SquadIndex) const;
	EFaction GetLocalFaction() const;

	void BeginBuildPlacement(EBuildingType BuildingType);
	void TrainFromSelectedBuilding(EUnitType UnitType);
	void StopSelectedUnits();
	void BeginAttackMove();
	void BeginPatrol();
	void HoldSelectedUnits();
	void CycleSelectedStance();
	void ToggleDemolishMode();
	void DemolishSelectedBuilding();
	void ToggleBuildMode();
	void SetBuildMode(bool bEnabled);
	void RestoreGameInput();
	bool IsDemolishMode() const { return bDemolishMode; }
	bool IsBuildMode() const { return bBuildMode; }
	bool IsPlacingBuilding() const { return bPlacingBuilding; }
	EBuildingType GetPendingBuilding() const { return PendingBuilding; }
	bool IsBuildPlacementValid() const;
	FString GetBuildPlacementHint() const;
	bool IsMatchPaused() const;
	bool IsMatchOver() const;
	void SetMatchPaused(bool bPaused);
	void ResumeMatch();
	void ReturnToMenuFromMatch();
	void HandleSquadHotkeys();
	void AssignSquad(int32 SquadIndex);
	void SelectSquad(int32 SquadIndex);

protected:
	UPROPERTY()
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY()
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY()
	TObjectPtr<UInputAction> ZoomAction;

	UPROPERTY()
	TObjectPtr<UInputAction> RotateAction;

	UPROPERTY()
	TObjectPtr<UInputAction> SelectAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CommandAction;

	UPROPERTY()
	TObjectPtr<UInputAction> CancelAction;

	UPROPERTY()
	TObjectPtr<UInputAction> AttackMoveAction;

	UPROPERTY()
	TObjectPtr<USkirmishHUD> HUDWidget;

	UPROPERTY()
	TArray<TObjectPtr<AUnitCharacter>> SelectedUnitPtrs;

	TArray<AUnitCharacter*> SelectedUnits;

	UPROPERTY()
	TWeakObjectPtr<ABuildingActor> SelectedBuilding;

	UPROPERTY()
	TObjectPtr<ABuildingActor> BuildGhost;

	bool bSelecting = false;
	bool bDrawingBattleLine = false;
	bool bAttackMovePending = false;
	bool bPatrolPending = false;
	bool bDemolishMode = false;
	bool bBuildMode = false;
	bool bBuildKeyWasDown = false;
	bool bSelectWasDown = false;
	bool bSelectSawPhysicalDown = false;
	bool bCommandWasDown = false;
	bool bCommandSawPhysicalDown = false;
	bool bCancelWasDown = false;
	bool bCameraFocused = false;
	EFaction FocusedFaction = EFaction::Neutral;
	bool bCommandClickConsumed = false;
	FVector DrawLineStartWorld = FVector::ZeroVector;
	FVector DrawLineEndWorld = FVector::ZeroVector;
	bool bPlacingBuilding = false;
	EBuildingType PendingBuilding = EBuildingType::Farm;
	FVector LastBuildGhostLocation = FVector::ZeroVector;
	bool bHasLastBuildGhostLocation = false;
	float BuildGhostYaw = 0.f;
	FVector2D SelectStart = FVector2D::ZeroVector;
	FVector2D SelectEnd = FVector2D::ZeroVector;
	mutable FVector2D LastReliableMouse = FVector2D::ZeroVector;
	mutable bool bHasReliableMouse = false;
	float LastSelectClickTime = -10.f;
	TWeakObjectPtr<AUnitCharacter> LastClickedUnit;
	FString StatusMessage = TEXT("WASD pans the camera. Press B to build.");
	static constexpr int32 MaxSelectedUnits = 25;
	static constexpr float BuildGridSize = 100.f;
	static constexpr float BuildRotateStep = 15.f;
	TArray<TWeakObjectPtr<AUnitCharacter>> Squads[10];

	void CreateRuntimeInput();
	void OnCameraMove(const struct FInputActionValue& Value);
	void OnCameraZoom(const struct FInputActionValue& Value);
	void OnCameraRotate(const struct FInputActionValue& Value);
	void OnSelectStarted();
	void OnSelectCompleted();
	void OnCommandPressed();
	void OnCommandReleased();
	void OnCancel();
	bool CanDrawBattleLine(const FHitResult& Hit) const;
	void UpdateBattleLinePreview();
	void FinishBattleLineDraw();
	int32 CountSelectedLineTroops() const;
	void OnAttackMove();
	void HandleBuildHotkeys();
	bool HasSelectedUnits() const;
	bool IssuePendingCommandClick();
	bool TryDemolishAt(const FHitResult& Hit);
	void IssuePatrolCommand(const FVector& Destination);
	FVector SnapBuildLocation(const FVector& Location) const;

	ARTSCameraPawn* GetCameraPawn() const;
	bool GetMouseWorldHit(FHitResult& Hit) const;
	bool GetReliableMousePosition(float& OutX, float& OutY) const;
	AUnitCharacter* FindFriendlyUnitNearCursor(float MaxScreenDistance) const;
	ABuildingActor* FindFriendlyBuildingNear(const FVector& Location) const;
	void ClearSelection();
	void SelectUnit(AUnitCharacter* Unit, bool bAdd);
	void SelectAllOfSameType(AUnitCharacter* Unit, bool bAdd);
	void SelectBuilding(ABuildingActor* Building);
	void FinishBoxSelect();
	void IssueContextCommand(const FHitResult& Hit, bool bQueue = false);
	void IssueSupportMoves(const TArray<AUnitCharacter*>& SupportUnits, const FVector& Anchor, const FVector& Facing, bool bAttackMove);
	void UpdateBuildGhost();
	void ConfirmBuildPlacement();
	void CancelBuildPlacement();
	bool CanPlaceBuilding(const FVector& Location) const;
	void RefreshSelectedRaw();
	void UpdateRallyMarker();
	bool TrySetRallyPoint(const FHitResult& Hit);
	void FocusCameraForFaction();
	TArray<AUnitCharacter*> FilterOwnedUnits(const TArray<AUnitCharacter*>& Units) const;

	UFUNCTION(Server, Reliable)
	void ServerIssueContext(const TArray<AUnitCharacter*>& Units, AActor* HitActor, FVector Location, bool bQueue, bool bAttackMove);

	UFUNCTION(Server, Reliable)
	void ServerFinishBattleLine(const TArray<AUnitCharacter*>& Units, FVector LineStart, FVector LineEnd, bool bAttackMove);

	UFUNCTION(Server, Reliable)
	void ServerConfirmBuild(EBuildingType BuildingType, FVector Location, float Yaw, const TArray<AUnitCharacter*>& Builders);

	UFUNCTION(Server, Reliable)
	void ServerTrain(ABuildingActor* Building, EUnitType UnitType);

	UFUNCTION(Server, Reliable)
	void ServerDemolish(ABuildingActor* Building);

	UFUNCTION(Server, Reliable)
	void ServerStopUnits(const TArray<AUnitCharacter*>& Units);

	UFUNCTION(Server, Reliable)
	void ServerHoldUnits(const TArray<AUnitCharacter*>& Units);

	UFUNCTION(Server, Reliable)
	void ServerCycleStance(const TArray<AUnitCharacter*>& Units);

	UFUNCTION(Server, Reliable)
	void ServerPatrol(const TArray<AUnitCharacter*>& Units, FVector Destination);

	UFUNCTION(Server, Reliable)
	void ServerSetRally(ABuildingActor* Building, FVector Location);

	UFUNCTION(Server, Reliable)
	void ServerSetMatchPaused(bool bPaused);
};
