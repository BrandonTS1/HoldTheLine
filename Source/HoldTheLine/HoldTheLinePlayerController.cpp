#include "HoldTheLinePlayerController.h"
#include "HoldTheLine.h"
#include "RTSCameraPawn.h"
#include "UnitCharacter.h"
#include "BuildingActor.h"
#include "ResourceNode.h"
#include "HoldTheLineGameState.h"
#include "HoldTheLineHUD.h"
#include "HoldTheLinePlayerState.h"
#include "HoldTheLineBindings.h"
#include "SkirmishHUD.h"
#include "LineFormationManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputActionValue.h"
#include "Blueprint/UserWidget.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "TerrainGround.h"
#include "HoldTheLineGameInstance.h"
#include "HoldTheLineAudio.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/GameViewportClient.h"
#include "Components/CapsuleComponent.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

AHoldTheLinePlayerController::AHoldTheLinePlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
	DefaultMouseCursor = EMouseCursor::Default;
	PrimaryActorTick.bCanEverTick = true;
}

void AHoldTheLinePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	RestoreGameInput();

	if (UHoldTheLineGameInstance* Session = Cast<UHoldTheLineGameInstance>(GetGameInstance()))
	{
		Session->ApplyAudioVolumes();
		if (UHoldTheLineAudio* Audio = Session->GetAudio())
		{
			Audio->SetMenuMusic(false);
		}
	}

	HUDWidget = CreateWidget<USkirmishHUD>(this, USkirmishHUD::StaticClass());
	if (HUDWidget)
	{
		HUDWidget->SetOwnerController(this);
		HUDWidget->SetIsFocusable(false);
		HUDWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		HUDWidget->AddToViewport(10);
	}

	FocusCameraForFaction();
}

EFaction AHoldTheLinePlayerController::GetLocalFaction() const
{
	if (const AHoldTheLinePlayerState* PS = GetPlayerState<AHoldTheLinePlayerState>())
	{
		return PS->GetFaction();
	}
	return EFaction::Continental;
}

void AHoldTheLinePlayerController::FocusCameraForFaction()
{
	if (ARTSCameraPawn* CameraPawn = GetCameraPawn())
	{
		const bool bBritish = GetLocalFaction() == EFaction::British;
		CameraPawn->FocusOn(bBritish ? FVector(4800.f, 4800.f, 0.f) : FVector(-4800.f, -4800.f, 0.f));
		SetViewTarget(CameraPawn);
		if (GetPlayerState<AHoldTheLinePlayerState>())
		{
			bCameraFocused = true;
			FocusedFaction = GetLocalFaction();
		}
	}
}

TArray<AUnitCharacter*> AHoldTheLinePlayerController::FilterOwnedUnits(const TArray<AUnitCharacter*>& Units) const
{
	TArray<AUnitCharacter*> Owned;
	const EFaction Faction = GetLocalFaction();
	for (AUnitCharacter* Unit : Units)
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == Faction)
		{
			Owned.Add(Unit);
		}
	}
	return Owned;
}

void AHoldTheLinePlayerController::CreateRuntimeInput()
{
	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_HoldTheLine"));

	MoveAction = NewObject<UInputAction>(this, TEXT("IA_CameraMove"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;

	ZoomAction = NewObject<UInputAction>(this, TEXT("IA_CameraZoom"));
	ZoomAction->ValueType = EInputActionValueType::Axis1D;

	RotateAction = NewObject<UInputAction>(this, TEXT("IA_CameraRotate"));
	RotateAction->ValueType = EInputActionValueType::Axis1D;

	SelectAction = NewObject<UInputAction>(this, TEXT("IA_Select"));
	SelectAction->ValueType = EInputActionValueType::Boolean;

	CommandAction = NewObject<UInputAction>(this, TEXT("IA_Command"));
	CommandAction->ValueType = EInputActionValueType::Boolean;

	CancelAction = NewObject<UInputAction>(this, TEXT("IA_Cancel"));
	CancelAction->ValueType = EInputActionValueType::Boolean;

	AttackMoveAction = NewObject<UInputAction>(this, TEXT("IA_AttackMove"));
	AttackMoveAction->ValueType = EInputActionValueType::Boolean;

	MappingContext->MapKey(ZoomAction, EKeys::MouseWheelAxis);
}

void AHoldTheLinePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	CreateRuntimeInput();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(MappingContext, 0);
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AHoldTheLinePlayerController::OnCameraZoom);
	}
}

void AHoldTheLinePlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (!IsLocalController())
	{
		return;
	}

	if (!bCameraFocused || FocusedFaction != GetLocalFaction())
	{
		FocusCameraForFaction();
	}

	const bool bCancelDownEarly = FHoldTheLineBindings::IsDown(this, EBindAction::Cancel);
	if (bCancelDownEarly && !bCancelWasDown)
	{
		OnCancel();
	}
	bCancelWasDown = bCancelDownEarly;

	if (ARTSCameraPawn* CameraPawnEarly = GetCameraPawn())
	{
		FVector2D MoveAxis = FVector2D::ZeroVector;
		if (FHoldTheLineBindings::IsDown(this, EBindAction::CameraForward) || FHoldTheLineBindings::IsDown(this, EBindAction::CameraForwardAlt)) MoveAxis.Y += 1.f;
		if (FHoldTheLineBindings::IsDown(this, EBindAction::CameraBack) || FHoldTheLineBindings::IsDown(this, EBindAction::CameraBackAlt)) MoveAxis.Y -= 1.f;
		if (FHoldTheLineBindings::IsDown(this, EBindAction::CameraRight) || FHoldTheLineBindings::IsDown(this, EBindAction::CameraRightAlt)) MoveAxis.X += 1.f;
		if (FHoldTheLineBindings::IsDown(this, EBindAction::CameraLeft) || FHoldTheLineBindings::IsDown(this, EBindAction::CameraLeftAlt)) MoveAxis.X -= 1.f;
		CameraPawnEarly->AddCameraMove(MoveAxis);

		float Rotate = 0.f;
		if (FHoldTheLineBindings::IsDown(this, EBindAction::RotateLeft)) Rotate -= 1.f;
		if (FHoldTheLineBindings::IsDown(this, EBindAction::RotateRight)) Rotate += 1.f;
		if (!FMath::IsNearlyZero(Rotate))
		{
			CameraPawnEarly->AddYaw(Rotate);
		}
	}

	if (IsMatchPaused() || IsMatchOver())
	{
		return;
	}

	const bool bPhysicalSelect = FHoldTheLineBindings::IsPhysicalMouseDown(true);
	if (bPhysicalSelect)
	{
		bSelectSawPhysicalDown = true;
		UE_LOG(LogHoldTheLine, Warning, TEXT("Select mouse down"));
	}
	const bool bSelectHeld = FHoldTheLineBindings::IsDown(this, EBindAction::Select) && !(bSelectSawPhysicalDown && !bPhysicalSelect);
	const bool bSelectPressed = bSelectHeld || FHoldTheLineBindings::WasPressed(this, EBindAction::Select);
	if (bSelectPressed && !bSelectWasDown)
	{
		OnSelectStarted();
	}
	if (!bSelectHeld && bSelectWasDown)
	{
		OnSelectCompleted();
		bSelectSawPhysicalDown = false;
	}
	bSelectWasDown = bSelectHeld || (bSelectPressed && !bSelectHeld);

	const bool bPhysicalCommand = FHoldTheLineBindings::IsPhysicalMouseDown(false);
	if (bPhysicalCommand)
	{
		bCommandSawPhysicalDown = true;
	}
	const bool bCommandHeld = FHoldTheLineBindings::IsDown(this, EBindAction::Command) && !(bCommandSawPhysicalDown && !bPhysicalCommand);
	const bool bCommandPressed = bCommandHeld || FHoldTheLineBindings::WasPressed(this, EBindAction::Command);
	if (bCommandPressed && !bCommandWasDown)
	{
		OnCommandPressed();
	}
	if (!bCommandHeld && bCommandWasDown)
	{
		OnCommandReleased();
		bCommandSawPhysicalDown = false;
	}
	bCommandWasDown = bCommandHeld || (bCommandPressed && !bCommandHeld);


	if (bSelecting)
	{
		float X = 0.f, Y = 0.f;
		if (GetReliableMousePosition(X, Y))
		{
			SelectEnd = FVector2D(X, Y);
		}
		if (AHoldTheLineHUD* HUD = Cast<AHoldTheLineHUD>(GetHUD()))
		{
			HUD->SetSelectionBox(true, SelectStart, SelectEnd);
		}
	}

	if (bPlacingBuilding)
	{
		UpdateBuildGhost();
	}

	if (bDrawingBattleLine)
	{
		UpdateBattleLinePreview();
	}

	RefreshSelectedRaw();
	HandleBuildHotkeys();
	HandleSquadHotkeys();
	UpdateRallyMarker();
}

void AHoldTheLinePlayerController::OnCameraMove(const FInputActionValue& Value)
{
}

void AHoldTheLinePlayerController::OnCameraZoom(const FInputActionValue& Value)
{
	if (ARTSCameraPawn* CameraPawn = GetCameraPawn())
	{
		CameraPawn->AddZoom(Value.Get<float>());
	}
}

void AHoldTheLinePlayerController::OnCameraRotate(const FInputActionValue& Value)
{
}

void AHoldTheLinePlayerController::OnSelectStarted()
{
	if (HUDWidget && HUDWidget->IsPointerOverCommandUI())
	{
		UE_LOG(LogHoldTheLine, Warning, TEXT("Select blocked by command UI"));
		return;
	}
	UE_LOG(LogHoldTheLine, Warning, TEXT("Select started"));

	if (bPlacingBuilding)
	{
		ConfirmBuildPlacement();
		return;
	}

	if (bDemolishMode)
	{
		FHitResult Hit;
		if (GetMouseWorldHit(Hit) && TryDemolishAt(Hit))
		{
			bCommandClickConsumed = true;
			return;
		}
	}

	if (IssuePendingCommandClick())
	{
		bCommandClickConsumed = true;
		return;
	}

	bSelecting = true;
	float X = 0.f, Y = 0.f;
	GetReliableMousePosition(X, Y);
	SelectStart = FVector2D(X, Y);
	SelectEnd = SelectStart;
}

void AHoldTheLinePlayerController::OnSelectCompleted()
{
	if (bCommandClickConsumed)
	{
		bCommandClickConsumed = false;
		return;
	}
	if (!bSelecting)
	{
		return;
	}
	bSelecting = false;
	if (AHoldTheLineHUD* HUD = Cast<AHoldTheLineHUD>(GetHUD()))
	{
		HUD->SetSelectionBox(false, SelectStart, SelectEnd);
	}

	float EndX = 0.f, EndY = 0.f;
	if (GetReliableMousePosition(EndX, EndY))
	{
		SelectEnd = FVector2D(EndX, EndY);
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const bool bDoubleClickPending = LastClickedUnit.IsValid() && (Now - LastSelectClickTime) <= 0.55f;
	const float Drag = FVector2D::Distance(SelectStart, SelectEnd);
	AUnitCharacter* HoveredUnit = FindFriendlyUnitNearCursor(bDoubleClickPending ? 96.f : 80.f);
	const float ClickSlop = bDoubleClickPending ? 32.f : 20.f;
	if (Drag < ClickSlop || (HoveredUnit && Drag < 48.f))
	{
		AUnitCharacter* Unit = HoveredUnit;
		if (!Unit && bDoubleClickPending)
		{
			Unit = FindFriendlyUnitNearCursor(110.f);
			if (Unit && Unit->GetUnitType() != LastClickedUnit->GetUnitType())
			{
				Unit = nullptr;
			}
			if (!Unit)
			{
				float MouseX = 0.f;
				float MouseY = 0.f;
				FVector2D LastScreen;
				if (GetReliableMousePosition(MouseX, MouseY) && ProjectWorldLocationToScreen(LastClickedUnit->GetActorLocation(), LastScreen)
					&& FVector2D::Distance(LastScreen, FVector2D(MouseX, MouseY)) <= 110.f)
				{
					Unit = LastClickedUnit.Get();
				}
			}
		}

		if (Unit && Unit->GetFaction() == GetLocalFaction() && !Unit->IsDead())
		{
			const bool bAdd = FHoldTheLineBindings::IsQueueDown(this);
			const bool bDoubleClick = LastClickedUnit.Get() == Unit && (Now - LastSelectClickTime) <= 0.55f;
			LastSelectClickTime = Now;
			LastClickedUnit = Unit;
			if (bDoubleClick)
			{
				SelectAllOfSameType(Unit, bAdd);
			}
			else
			{
				SelectUnit(Unit, bAdd);
			}
			return;
		}

		FHitResult Hit;
		if (GetMouseWorldHit(Hit))
		{
			if (ABuildingActor* Building = Cast<ABuildingActor>(Hit.GetActor()))
			{
				if (Building->GetFaction() == GetLocalFaction() && !Building->IsGhost())
				{
					SelectBuilding(Building);
					return;
				}
			}
		}
		if (!(FHoldTheLineBindings::IsQueueDown(this)))
		{
			ClearSelection();
		}
	}
	else
	{
		FinishBoxSelect();
	}
}

int32 AHoldTheLinePlayerController::CountSelectedLineTroops() const
{
	const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	int32 Count = 0;
	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->CanFormLine() && (!GS || GS->UsesLineDoctrine(Unit->GetFaction())))
		{
			++Count;
		}
	}
	return Count;
}

bool AHoldTheLinePlayerController::CanDrawBattleLine(const FHitResult& Hit) const
{
	if (CountSelectedLineTroops() < 2)
	{
		return false;
	}

	if (const AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(Hit.GetActor()))
	{
		if (TargetUnit->GetFaction() != GetLocalFaction())
		{
			return false;
		}
	}
	if (const ABuildingActor* Building = Cast<ABuildingActor>(Hit.GetActor()))
	{
		return false;
	}
	if (Cast<AResourceNode>(Hit.GetActor()))
	{
		return false;
	}
	if (FindFriendlyBuildingNear(Hit.Location))
	{
		return false;
	}
	return true;
}

void AHoldTheLinePlayerController::UpdateBattleLinePreview()
{
	FHitResult Hit;
	if (GetMouseWorldHit(Hit))
	{
		DrawLineEndWorld = Hit.Location;
	}

	const float Drag = FVector::Dist2D(DrawLineStartWorld, DrawLineEndWorld);
	const int32 TroopCount = CountSelectedLineTroops();
	int32 Files = 1;
	int32 Ranks = 1;
	FVector PreviewStart = DrawLineStartWorld;
	FVector PreviewEnd = DrawLineEndWorld;
	if (Drag >= 160.f)
	{
		if (ALineFormationManager* Formations = ALineFormationManager::Get(GetWorld()))
		{
			Formations->FitDrawnLine(PreviewStart, PreviewEnd, TroopCount);
			const float Length = FVector::Dist2D(PreviewStart, PreviewEnd);
			Files = Formations->DrawnFilesFor(Length, TroopCount);
		}
		else
		{
			int32 BattleFiles = TroopCount;
			if (TroopCount > 25)
			{
				BattleFiles = FMath::DivideAndRoundUp(TroopCount, 3);
			}
			else if (TroopCount > 12)
			{
				BattleFiles = FMath::DivideAndRoundUp(TroopCount, 2);
			}
			const float Needed = FMath::Max(0, BattleFiles - 1) * 124.f;
			FVector Along = (PreviewEnd - PreviewStart).GetSafeNormal2D();
			if (Along.IsNearlyZero())
			{
				Along = FVector::RightVector;
			}
			const float LengthNow = FVector::Dist2D(PreviewStart, PreviewEnd);
			if (LengthNow < Needed)
			{
				const FVector Mid = (PreviewStart + PreviewEnd) * 0.5f;
				PreviewStart = Mid - Along * (Needed * 0.5f);
				PreviewEnd = Mid + Along * (Needed * 0.5f);
			}
			const float Length = FVector::Dist2D(PreviewStart, PreviewEnd);
			Files = Length < 124.f * 0.65f ? 1 : FMath::FloorToInt(Length / 124.f) + 1;
			Files = FMath::Clamp(Files, 1, FMath::Max(1, TroopCount));
		}
		Ranks = FMath::DivideAndRoundUp(FMath::Max(1, TroopCount), FMath::Max(1, Files));
		StatusMessage = FString::Printf(TEXT("Battle line: %d across, %d rank%s. Release to place."), Files, Ranks, Ranks == 1 ? TEXT("") : TEXT("s"));
	}
	else
	{
		const int32 ColumnFiles = TroopCount <= 6 ? 2 : TroopCount <= 12 ? 3 : TroopCount <= 20 ? 4 : 5;
		StatusMessage = FString::Printf(TEXT("Release to march in a column %d files wide."), FMath::Min(ColumnFiles, FMath::Max(1, TroopCount)));
		Ranks = 1;
	}

	if (AHoldTheLineHUD* HUD = Cast<AHoldTheLineHUD>(GetHUD()))
	{
		FVector2D StartScreen;
		FVector2D EndScreen;
		const bool bStart = ProjectWorldLocationToScreen(PreviewStart, StartScreen);
		const bool bEnd = ProjectWorldLocationToScreen(PreviewEnd, EndScreen);
		HUD->SetFormationLine(bStart && bEnd && Drag >= 160.f, StartScreen, EndScreen, Ranks);
	}
}

void AHoldTheLinePlayerController::FinishBattleLineDraw()
{
	if (!HasAuthority())
	{
		bDrawingBattleLine = false;
		if (AHoldTheLineHUD* HUD = Cast<AHoldTheLineHUD>(GetHUD()))
		{
			HUD->SetFormationLine(false, FVector2D::ZeroVector, FVector2D::ZeroVector, 1);
		}
		FHitResult Hit;
		if (GetMouseWorldHit(Hit))
		{
			DrawLineEndWorld = Hit.Location;
		}
		ServerFinishBattleLine(SelectedUnits, DrawLineStartWorld, DrawLineEndWorld, bAttackMovePending || FHoldTheLineBindings::IsAttackMoveModDown(this));
		bAttackMovePending = false;
		StatusMessage = TEXT("Battle line ordered.");
		return;
	}

	bDrawingBattleLine = false;
	if (AHoldTheLineHUD* HUD = Cast<AHoldTheLineHUD>(GetHUD()))
	{
		HUD->SetFormationLine(false, FVector2D::ZeroVector, FVector2D::ZeroVector, 1);
	}

	FHitResult Hit;
	if (GetMouseWorldHit(Hit))
	{
		DrawLineEndWorld = Hit.Location;
	}

	TArray<AUnitCharacter*> LineUnits;
	TArray<AUnitCharacter*> Others;
	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (!IsValid(Unit) || Unit->IsDead())
		{
			continue;
		}
		if (Unit->CanFormLine())
		{
			LineUnits.Add(Unit);
		}
		else
		{
			Others.Add(Unit);
		}
	}

	ALineFormationManager* Formations = ALineFormationManager::Get(GetWorld());
	const FVector Destination = DrawLineStartWorld;
	const float Drag = FVector::Dist2D(DrawLineStartWorld, DrawLineEndWorld);
	const bool bAttackMove = bAttackMovePending || FHoldTheLineBindings::IsAttackMoveModDown(this);
	if (LineUnits.Num() >= 2 && Formations && Drag >= 160.f)
	{
		Formations->FormDrawnLine(GetLocalFaction(), LineUnits, DrawLineStartWorld, DrawLineEndWorld);
		StatusMessage = TEXT("Battle line placed. Extra ranks stand behind the line you drew.");
	}
	else if (LineUnits.Num() >= 2 && Formations)
	{
		Formations->FormColumn(GetLocalFaction(), LineUnits, Destination, bAttackMove);
		StatusMessage = TEXT("Column formed. The troops will march in file.");
	}
	else
	{
		for (AUnitCharacter* Unit : LineUnits)
		{
			Unit->IssueMove(Destination, bAttackMove);
		}
	}

	FVector SupportAnchor = Destination;
	FVector SupportFacing = FVector::ForwardVector;
	if (LineUnits.Num() > 0)
	{
		FVector LineCentroid = FVector::ZeroVector;
		for (AUnitCharacter* Unit : LineUnits)
		{
			LineCentroid += Unit->GetActorLocation();
		}
		LineCentroid /= LineUnits.Num();
		if (Drag >= 160.f)
		{
			SupportAnchor = (DrawLineStartWorld + DrawLineEndWorld) * 0.5f;
			const FVector Along = (DrawLineEndWorld - DrawLineStartWorld).GetSafeNormal2D();
			SupportFacing = FVector(-Along.Y, Along.X, 0.f);
			if (!SupportFacing.IsNearlyZero() && FVector::DotProduct(SupportFacing, SupportAnchor - LineCentroid) < 0.f)
			{
				SupportFacing *= -1.f;
			}
		}
		else
		{
			SupportFacing = (Destination - LineCentroid).GetSafeNormal2D();
		}
	}
	IssueSupportMoves(Others, SupportAnchor, SupportFacing, bAttackMove);
	bAttackMovePending = false;
}

void AHoldTheLinePlayerController::OnCommandPressed()
{
	if (HUDWidget && HUDWidget->IsPointerOverCommandUI())
	{
		return;
	}
	if (bPlacingBuilding)
	{
		CancelBuildPlacement();
		StatusMessage = TEXT("Placement cancelled. Click a building, or press B to leave build mode.");
		return;
	}

	FHitResult Hit;
	if (!GetMouseWorldHit(Hit))
	{
		return;
	}

	if (TrySetRallyPoint(Hit))
	{
		return;
	}

	if (bPatrolPending)
	{
		IssuePatrolCommand(Hit.Location);
		bPatrolPending = false;
		return;
	}

	if (bAttackMovePending)
	{
		const bool bQueue = FHoldTheLineBindings::IsQueueDown(this);
		IssueContextCommand(Hit, bQueue);
		bAttackMovePending = false;
		return;
	}

	if (CanDrawBattleLine(Hit))
	{
		bDrawingBattleLine = true;
		DrawLineStartWorld = Hit.Location;
		DrawLineEndWorld = Hit.Location;
		StatusMessage = TEXT("Drag the battle line. Release without dragging to march in column.");
		return;
	}

	const bool bQueue = FHoldTheLineBindings::IsQueueDown(this);
	IssueContextCommand(Hit, bQueue);
	bAttackMovePending = false;
}

void AHoldTheLinePlayerController::IssuePatrolCommand(const FVector& Destination)
{
	if (!HasAuthority())
	{
		ServerPatrol(SelectedUnits, Destination);
		StatusMessage = TEXT("Patrol route set.");
		return;
	}

	int32 Index = 0;
	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (!IsValid(Unit) || Unit->IsDead())
		{
			continue;
		}
		const float Angle = (2.f * PI * Index) / FMath::Max(1, SelectedUnits.Num());
		const FVector Offset = SelectedUnits.Num() > 1 ? FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * 90.f : FVector::ZeroVector;
		Unit->IssuePatrol(Destination + Offset);
		++Index;
	}
	StatusMessage = TEXT("Patrol route set.");
}

void AHoldTheLinePlayerController::OnCommandReleased()
{
	if (!bDrawingBattleLine)
	{
		return;
	}
	FinishBattleLineDraw();
}

void AHoldTheLinePlayerController::OnCancel()
{
	if (bDrawingBattleLine)
	{
		bDrawingBattleLine = false;
		if (AHoldTheLineHUD* HUD = Cast<AHoldTheLineHUD>(GetHUD()))
		{
			HUD->SetFormationLine(false, FVector2D::ZeroVector, FVector2D::ZeroVector, 1);
		}
		StatusMessage = TEXT("Line order cancelled.");
		return;
	}
	if (bPlacingBuilding)
	{
		CancelBuildPlacement();
		StatusMessage = TEXT("Placement cancelled. Click a building, or press B to leave build mode.");
		return;
	}
	if (bBuildMode)
	{
		SetBuildMode(false);
		return;
	}
	bAttackMovePending = false;
	bPatrolPending = false;
	bDemolishMode = false;
	if (IsMatchOver())
	{
		ClearSelection();
		return;
	}
	if (IsMatchPaused())
	{
		ResumeMatch();
		return;
	}
	SetMatchPaused(true);
	StatusMessage = TEXT("Paused.");
}

void AHoldTheLinePlayerController::OnAttackMove()
{
	BeginAttackMove();
}

bool AHoldTheLinePlayerController::HasSelectedUnits() const
{
	return SelectedUnits.Num() > 0;
}

void AHoldTheLinePlayerController::BeginAttackMove()
{
	if (!HasSelectedUnits())
	{
		return;
	}
	if (const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		if (GS->IsTreatyActive())
		{
			StatusMessage = TEXT("Treaty time: attacking is not allowed yet.");
			return;
		}
	}
	bAttackMovePending = true;
	bPatrolPending = false;
	bDemolishMode = false;
	StatusMessage = TEXT("Attack-move: click a destination. Shift queues the order.");
}

void AHoldTheLinePlayerController::BeginPatrol()
{
	if (!HasSelectedUnits())
	{
		return;
	}
	bPatrolPending = true;
	bAttackMovePending = false;
	bDemolishMode = false;
	StatusMessage = TEXT("Patrol: click a destination.");
}

void AHoldTheLinePlayerController::HoldSelectedUnits()
{
	if (!HasAuthority())
	{
		ServerHoldUnits(SelectedUnits);
		if (HasSelectedUnits())
		{
			StatusMessage = TEXT("Holding position.");
		}
		return;
	}

	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (IsValid(Unit) && !Unit->IsDead())
		{
			Unit->IssueHold();
		}
	}
	if (HasSelectedUnits())
	{
		StatusMessage = TEXT("Holding position.");
	}
}

void AHoldTheLinePlayerController::CycleSelectedStance()
{
	AUnitCharacter* First = nullptr;
	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (IsValid(Unit) && !Unit->IsDead())
		{
			First = Unit;
			break;
		}
	}
	if (!First)
	{
		return;
	}

	EUnitStance NextStance = EUnitStance::Aggressive;
	switch (First->GetStance())
	{
	case EUnitStance::Aggressive:
		NextStance = EUnitStance::Defensive;
		break;
	case EUnitStance::Defensive:
		NextStance = EUnitStance::StandGround;
		break;
	case EUnitStance::StandGround:
		NextStance = EUnitStance::NoAttack;
		break;
	default:
		NextStance = EUnitStance::Aggressive;
		break;
	}

	if (!HasAuthority())
	{
		ServerCycleStance(SelectedUnits);
		StatusMessage = FString::Printf(TEXT("Stance: %s."), *FHoldTheLineData::GetStanceName(NextStance).ToString());
		return;
	}

	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (IsValid(Unit) && !Unit->IsDead())
		{
			Unit->SetStance(NextStance);
		}
	}
	StatusMessage = FString::Printf(TEXT("Stance: %s."), *FHoldTheLineData::GetStanceName(NextStance).ToString());
}

void AHoldTheLinePlayerController::ToggleDemolishMode()
{
	bDemolishMode = !bDemolishMode;
	bAttackMovePending = false;
	bPatrolPending = false;
	CancelBuildPlacement();
	StatusMessage = bDemolishMode
		? TEXT("Demolish: click a building. Headquarters cannot be demolished.")
		: TEXT("Demolish cancelled.");
}

void AHoldTheLinePlayerController::DemolishSelectedBuilding()
{
	ABuildingActor* Building = SelectedBuilding.Get();
	if (!Building)
	{
		ToggleDemolishMode();
		return;
	}
	if (!HasAuthority())
	{
		ServerDemolish(Building);
		SelectedBuilding.Reset();
		StatusMessage = TEXT("Building demolished. Resources refunded.");
		return;
	}
	if (Building->Demolish())
	{
		SelectedBuilding.Reset();
		StatusMessage = TEXT("Building demolished. Resources refunded.");
	}
	else
	{
		StatusMessage = TEXT("Headquarters cannot be demolished.");
	}
}

bool AHoldTheLinePlayerController::TryDemolishAt(const FHitResult& Hit)
{
	ABuildingActor* Building = Cast<ABuildingActor>(Hit.GetActor());
	if (!Building)
	{
		Building = FindFriendlyBuildingNear(Hit.Location);
	}
	if (!Building || Building->GetFaction() != GetLocalFaction() || Building->IsGhost())
	{
		return false;
	}
	if (!HasAuthority())
	{
		ServerDemolish(Building);
		if (SelectedBuilding.Get() == Building)
		{
			SelectedBuilding.Reset();
		}
		StatusMessage = TEXT("Building demolished. Resources refunded.");
		return true;
	}
	if (Building->Demolish())
	{
		if (SelectedBuilding.Get() == Building)
		{
			SelectedBuilding.Reset();
		}
		StatusMessage = TEXT("Building demolished. Resources refunded.");
		return true;
	}
	StatusMessage = TEXT("Headquarters cannot be demolished.");
	return true;
}

bool AHoldTheLinePlayerController::IssuePendingCommandClick()
{
	if (!bAttackMovePending && !bPatrolPending)
	{
		return false;
	}

	FHitResult Hit;
	if (!GetMouseWorldHit(Hit))
	{
		return true;
	}

	if (bPatrolPending)
	{
		IssuePatrolCommand(Hit.Location);
		bPatrolPending = false;
		return true;
	}

	const bool bQueue = FHoldTheLineBindings::IsQueueDown(this);
	IssueContextCommand(Hit, bQueue);
	bAttackMovePending = false;
	return true;
}

void AHoldTheLinePlayerController::HandleBuildHotkeys()
{
	const bool bBuildKeyDown = FHoldTheLineBindings::IsDown(this, EBindAction::BuildMode);
	if (bBuildKeyDown && !bBuildKeyWasDown)
	{
		ToggleBuildMode();
	}
	bBuildKeyWasDown = bBuildKeyDown;

	if (!bPlacingBuilding)
	{
		return;
	}
	if (FHoldTheLineBindings::WasPressed(this, EBindAction::RotateBuildingLeft))
	{
		BuildGhostYaw -= BuildRotateStep;
	}
	if (FHoldTheLineBindings::WasPressed(this, EBindAction::RotateBuildingRight))
	{
		BuildGhostYaw += BuildRotateStep;
	}
}

void AHoldTheLinePlayerController::RestoreGameInput()
{
	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

void AHoldTheLinePlayerController::SetBuildMode(bool bEnabled)
{
	bBuildMode = bEnabled;
	if (!bBuildMode)
	{
		CancelBuildPlacement();
		StatusMessage = TEXT("WASD pans the camera. Press B to build.");
	}
	else
	{
		ClearSelection();
		bDemolishMode = false;
		bAttackMovePending = false;
		bPatrolPending = false;
		StatusMessage = TEXT("Build mode. Click a building, then place it. WASD still pans.");
	}
	RestoreGameInput();
}

void AHoldTheLinePlayerController::ToggleBuildMode()
{
	SetBuildMode(!bBuildMode);
}

FVector AHoldTheLinePlayerController::SnapBuildLocation(const FVector& Location) const
{
	FVector Snapped = Location;
	Snapped.X = FMath::GridSnap(Location.X, BuildGridSize);
	Snapped.Y = FMath::GridSnap(Location.Y, BuildGridSize);
	return Snapped;
}

ARTSCameraPawn* AHoldTheLinePlayerController::GetCameraPawn() const
{
	return Cast<ARTSCameraPawn>(GetPawn());
}

bool AHoldTheLinePlayerController::GetMouseWorldHit(FHitResult& Hit) const
{
	return GetHitResultUnderCursor(ECC_Visibility, false, Hit) || GetHitResultUnderCursor(ECC_Camera, false, Hit);
}

bool AHoldTheLinePlayerController::GetReliableMousePosition(float& OutX, float& OutY) const
{
	float X = 0.f;
	float Y = 0.f;
	if (GetMousePosition(X, Y))
	{
		OutX = X;
		OutY = Y;
		LastReliableMouse = FVector2D(X, Y);
		bHasReliableMouse = true;
		return true;
	}

	if (FSlateApplication::IsInitialized())
	{
		if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
		{
			if (UGameViewportClient* ViewportClient = LocalPlayer->ViewportClient)
			{
				FVector2D ViewportMouse = FVector2D::ZeroVector;
				if (ViewportClient->GetMousePosition(ViewportMouse))
				{
					OutX = ViewportMouse.X;
					OutY = ViewportMouse.Y;
					LastReliableMouse = ViewportMouse;
					bHasReliableMouse = true;
					return true;
				}
			}
		}
	}

	if (bHasReliableMouse)
	{
		OutX = LastReliableMouse.X;
		OutY = LastReliableMouse.Y;
		return true;
	}
	return false;
}

AUnitCharacter* AHoldTheLinePlayerController::FindFriendlyUnitNearCursor(float MaxScreenDistance) const
{
	FHitResult Hit;
	if (GetHitResultUnderCursor(ECC_Visibility, true, Hit) || GetMouseWorldHit(Hit))
	{
		if (AUnitCharacter* HitUnit = Cast<AUnitCharacter>(Hit.GetActor()))
		{
			if (HitUnit->GetFaction() == GetLocalFaction() && !HitUnit->IsDead())
			{
				return HitUnit;
			}
		}
	}

	const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return nullptr;
	}

	AUnitCharacter* BestUnit = nullptr;
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (GetReliableMousePosition(MouseX, MouseY))
	{
		const FVector2D Mouse(MouseX, MouseY);
		float BestDistSq = FMath::Square(MaxScreenDistance);
		for (AUnitCharacter* Unit : GS->GetUnits())
		{
			if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFaction() != GetLocalFaction())
			{
				continue;
			}

			const float HalfHeight = Unit->GetCapsuleComponent() ? Unit->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 88.f;
			const FVector Points[3] = {
				Unit->GetActorLocation(),
				Unit->GetActorLocation() + FVector(0.f, 0.f, HalfHeight * 0.7f),
				Unit->GetActorLocation() - FVector(0.f, 0.f, HalfHeight * 0.85f)
			};

			for (const FVector& Point : Points)
			{
				FVector2D Screen;
				if (!ProjectWorldLocationToScreen(Point, Screen))
				{
					continue;
				}

				const float DistSq = FVector2D::DistSquared(Screen, Mouse);
				if (DistSq <= BestDistSq)
				{
					BestDistSq = DistSq;
					BestUnit = Unit;
				}
			}
		}
		if (BestUnit)
		{
			return BestUnit;
		}
	}

	if (GetMouseWorldHit(Hit))
	{
		float BestWorldSq = FMath::Square(180.f);
		for (AUnitCharacter* Unit : GS->GetUnits())
		{
			if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFaction() != GetLocalFaction())
			{
				continue;
			}
			const float DistSq = FVector::DistSquared2D(Unit->GetActorLocation(), Hit.Location);
			if (DistSq <= BestWorldSq)
			{
				BestWorldSq = DistSq;
				BestUnit = Unit;
			}
		}
	}
	return BestUnit;
}

ABuildingActor* AHoldTheLinePlayerController::FindFriendlyBuildingNear(const FVector& Location) const
{
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return nullptr;
	}

	ABuildingActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (ABuildingActor* Building : GS->GetBuildings())
	{
		if (!IsValid(Building) || Building->IsDestroyed() || Building->IsGhost() || Building->GetFaction() != GetLocalFaction())
		{
			continue;
		}
		const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(Building->GetBuildingType());
		const float Radius = FMath::Max(Stats.Extent.X, Stats.Extent.Y) + 80.f;
		const float DistSq = FVector::DistSquared2D(Building->GetActorLocation(), Location);
		if (DistSq <= FMath::Square(Radius) && DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Building;
		}
	}
	return Best;
}

void AHoldTheLinePlayerController::ClearSelection()
{
	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (IsValid(Unit))
		{
			Unit->SetSelected(false);
		}
	}
	SelectedUnits.Reset();
	SelectedUnitPtrs.Reset();
	if (SelectedBuilding.IsValid())
	{
		SelectedBuilding->SetSelected(false);
	}
	SelectedBuilding.Reset();
}

void AHoldTheLinePlayerController::SelectUnit(AUnitCharacter* Unit, bool bAdd)
{
	if (bBuildMode)
	{
		bBuildMode = false;
		CancelBuildPlacement();
	}
	if (!bAdd)
	{
		ClearSelection();
	}
	if (SelectedBuilding.IsValid())
	{
		SelectedBuilding->SetSelected(false);
		SelectedBuilding.Reset();
	}
	if (Unit && !SelectedUnits.Contains(Unit))
	{
		if (SelectedUnits.Num() >= MaxSelectedUnits)
		{
			StatusMessage = TEXT("You can select up to 25 troops at a time.");
			return;
		}
		Unit->SetSelected(true);
		SelectedUnitPtrs.Add(Unit);
		SelectedUnits.Add(Unit);
	}
}

void AHoldTheLinePlayerController::SelectAllOfSameType(AUnitCharacter* Unit, bool bAdd)
{
	if (!Unit)
	{
		return;
	}

	if (!bAdd)
	{
		ClearSelection();
	}

	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		SelectUnit(Unit, true);
		return;
	}

	TArray<AUnitCharacter*> Matches;
	for (AUnitCharacter* Other : GS->GetUnits())
	{
		if (IsValid(Other) && !Other->IsDead() && Other->GetFaction() == GetLocalFaction() && Other->GetUnitType() == Unit->GetUnitType())
		{
			Matches.Add(Other);
		}
	}

	Matches.Sort([Unit](const AUnitCharacter& A, const AUnitCharacter& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Unit->GetActorLocation())
			< FVector::DistSquared2D(B.GetActorLocation(), Unit->GetActorLocation());
	});

	for (AUnitCharacter* Match : Matches)
	{
		SelectUnit(Match, true);
		if (SelectedUnits.Num() >= MaxSelectedUnits)
		{
			break;
		}
	}

	StatusMessage = FString::Printf(TEXT("Selected %d %s."), SelectedUnits.Num(), *Unit->GetStats().DisplayName.ToString());
}

void AHoldTheLinePlayerController::SelectBuilding(ABuildingActor* Building)
{
	if (bBuildMode)
	{
		bBuildMode = false;
		CancelBuildPlacement();
	}
	ClearSelection();
	SelectedBuilding = Building;
	if (Building)
	{
		Building->SetSelected(true);
	}
}

void AHoldTheLinePlayerController::FinishBoxSelect()
{
	const bool bAdd = FHoldTheLineBindings::IsQueueDown(this);
	if (!bAdd)
	{
		ClearSelection();
	}

	const float MinX = FMath::Min(SelectStart.X, SelectEnd.X);
	const float MinY = FMath::Min(SelectStart.Y, SelectEnd.Y);
	const float MaxX = FMath::Max(SelectStart.X, SelectEnd.X);
	const float MaxY = FMath::Max(SelectStart.Y, SelectEnd.Y);

	AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>();
	if (!GS)
	{
		return;
	}

	for (AUnitCharacter* Unit : GS->GetUnits())
	{
		if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFaction() != GetLocalFaction())
		{
			continue;
		}
		FVector2D Screen;
		if (ProjectWorldLocationToScreen(Unit->GetActorLocation(), Screen))
		{
			if (Screen.X >= MinX && Screen.X <= MaxX && Screen.Y >= MinY && Screen.Y <= MaxY)
			{
				SelectUnit(Unit, true);
				if (SelectedUnits.Num() >= MaxSelectedUnits)
				{
					break;
				}
			}
		}
	}
}

bool AHoldTheLinePlayerController::IsMatchPaused() const
{
	const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	return GS && GS->IsMatchPaused();
}

bool AHoldTheLinePlayerController::IsMatchOver() const
{
	const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	return GS && GS->IsMatchOver();
}

void AHoldTheLinePlayerController::SetMatchPaused(bool bPaused)
{
	if (!HasAuthority())
	{
		ServerSetMatchPaused(bPaused);
		return;
	}
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		if (!GS->IsMatchOver())
		{
			GS->SetMatchPaused(bPaused);
		}
	}
}

void AHoldTheLinePlayerController::ServerSetMatchPaused_Implementation(bool bPaused)
{
	SetMatchPaused(bPaused);
}

void AHoldTheLinePlayerController::ResumeMatch()
{
	SetMatchPaused(false);
	StatusMessage = TEXT("Match resumed.");
}

void AHoldTheLinePlayerController::ReturnToMenuFromMatch()
{
	if (UHoldTheLineGameInstance* Session = GetWorld() ? Cast<UHoldTheLineGameInstance>(GetWorld()->GetGameInstance()) : nullptr)
	{
		Session->ReturnToMenu();
	}
}

void AHoldTheLinePlayerController::IssueContextCommand(const FHitResult& Hit, bool bQueue)
{
	if (IsMatchOver() || IsMatchPaused())
	{
		return;
	}
	if (!HasAuthority())
	{
		const AHoldTheLineGameState* TreatyState = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
		const bool bTreaty = TreatyState && TreatyState->IsTreatyActive();
		const bool bAttackMove = !bTreaty && (bAttackMovePending || FHoldTheLineBindings::IsAttackMoveModDown(this));
		ServerIssueContext(SelectedUnits, Hit.GetActor(), Hit.Location, bQueue, bAttackMove);
		if (bTreaty)
		{
			if (const AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(Hit.GetActor()))
			{
				if (TargetUnit->GetFaction() != GetLocalFaction())
				{
					StatusMessage = TEXT("Treaty time: attacking is not allowed yet.");
					return;
				}
			}
			else if (const ABuildingActor* TargetBuilding = Cast<ABuildingActor>(Hit.GetActor()))
			{
				if (TargetBuilding->GetFaction() != GetLocalFaction() && !TargetBuilding->IsGhost())
				{
					StatusMessage = TEXT("Treaty time: attacking is not allowed yet.");
					return;
				}
			}
		}
		StatusMessage = TEXT("Order issued.");
		return;
	}

	AActor* HitActor = Hit.GetActor();
	const bool bAttackMove = bAttackMovePending || FHoldTheLineBindings::IsAttackMoveModDown(this);

	if (bQueue)
	{
		if (ALineFormationManager* QueueFormations = ALineFormationManager::Get(GetWorld()))
		{
			TArray<AUnitCharacter*> QueueUnits;
			for (AUnitCharacter* Unit : SelectedUnits)
			{
				if (IsValid(Unit) && !Unit->IsDead())
				{
					QueueUnits.Add(Unit);
				}
			}
			if (QueueFormations->QueueFormationWaypoint(QueueUnits, Hit.Location, bAttackMove))
			{
				for (AUnitCharacter* Unit : QueueUnits)
				{
					if (!Unit->IsInLineFormation())
					{
						Unit->IssueMove(Hit.Location, bAttackMove, true);
					}
				}
				StatusMessage = TEXT("Order queued.");
				return;
			}
		}
	}

	TArray<AUnitCharacter*> LineUnits;
	TArray<AUnitCharacter*> SupportUnits;
	AActor* LineAttackTarget = nullptr;
	ALineFormationManager* Formations = ALineFormationManager::Get(GetWorld());

	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (!IsValid(Unit) || Unit->IsDead())
		{
			continue;
		}

		if (AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(HitActor))
		{
			if (TargetUnit->IsDowned())
			{
				if (Unit->IsMedic())
				{
					Unit->IssueRecover(TargetUnit);
					StatusMessage = TEXT("Medic sent to recover the soldier.");
				}
				continue;
			}
			if (TargetUnit->GetFaction() != Unit->GetFaction())
			{
				if (const AHoldTheLineGameState* TreatyState = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
				{
					if (TreatyState->IsTreatyActive())
					{
						Unit->IssueMove(Hit.Location, false, bQueue);
						StatusMessage = TEXT("Treaty time: attacking is not allowed yet.");
						continue;
					}
				}
				if (Formations && Formations->ShouldUseLineFormation(Unit))
				{
					LineUnits.AddUnique(Unit);
					LineAttackTarget = TargetUnit;
					continue;
				}
				Unit->IssueAttackUnit(TargetUnit);
				continue;
			}
		}
		ABuildingActor* TargetBuilding = Cast<ABuildingActor>(HitActor);
		if (!TargetBuilding && !Cast<AResourceNode>(HitActor) && !Cast<AUnitCharacter>(HitActor))
		{
			TargetBuilding = FindFriendlyBuildingNear(Hit.Location);
		}
		if (TargetBuilding)
		{
			if (TargetBuilding->GetFaction() != Unit->GetFaction() && !TargetBuilding->IsGhost())
			{
				if (const AHoldTheLineGameState* TreatyState = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
				{
					if (TreatyState->IsTreatyActive())
					{
						Unit->IssueMove(Hit.Location, false, bQueue);
						StatusMessage = TEXT("Treaty time: attacking is not allowed yet.");
						continue;
					}
				}
				if (Formations && Formations->ShouldUseLineFormation(Unit))
				{
					LineUnits.AddUnique(Unit);
					LineAttackTarget = TargetBuilding;
					continue;
				}
				Unit->IssueAttackBuilding(TargetBuilding);
				continue;
			}
			if (Unit->IsWorker() && TargetBuilding->GetFaction() == Unit->GetFaction() && !TargetBuilding->IsGhost())
			{
				if (!TargetBuilding->IsComplete())
				{
					Unit->IssueBuild(TargetBuilding);
					StatusMessage = TEXT("Builder sent to finish construction.");
				}
				else
				{
					Unit->IssueAssign(TargetBuilding);
					StatusMessage = TEXT("Worker assigned to the building.");
				}
				continue;
			}
		}
		if (AResourceNode* Node = Cast<AResourceNode>(HitActor))
		{
			if (Unit->IsWorker() && !Node->IsDepleted())
			{
				Unit->IssueGather(Node);
				continue;
			}
		}

		if (!bQueue && Formations && Formations->ShouldUseLineFormation(Unit))
		{
			LineUnits.AddUnique(Unit);
			continue;
		}

		SupportUnits.AddUnique(Unit);
	}

	if (!bQueue && LineUnits.Num() >= 2 && Formations)
	{
		FVector Destination = Hit.Location;
		if (LineAttackTarget)
		{
			Destination = LineAttackTarget->GetActorLocation();
		}
		FVector LineCentroid = FVector::ZeroVector;
		for (AUnitCharacter* Unit : LineUnits)
		{
			LineCentroid += Unit->GetActorLocation();
		}
		LineCentroid /= LineUnits.Num();
		const FVector SupportFacing = (Destination - LineCentroid).GetSafeNormal2D();
		if (LineAttackTarget)
		{
			Formations->FormLine(GetLocalFaction(), LineUnits, Destination, LineAttackTarget, bAttackMove);
			StatusMessage = TEXT("Line formed. The troops will close and fire together.");
			IssueSupportMoves(SupportUnits, LineCentroid, SupportFacing, bAttackMove);
		}
		else
		{
			Formations->FormColumn(GetLocalFaction(), LineUnits, Destination, bAttackMove);
			StatusMessage = TEXT("Column formed. The troops will march in file.");
			IssueSupportMoves(SupportUnits, Destination, SupportFacing, bAttackMove);
		}
	}
	else
	{
		for (int32 SupportIndex = 0; SupportIndex < SupportUnits.Num(); ++SupportIndex)
		{
			const float Angle = (2.f * PI * SupportIndex) / FMath::Max(1, SupportUnits.Num());
			const FVector Offset = SupportUnits.Num() > 1 ? FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * 90.f : FVector::ZeroVector;
			SupportUnits[SupportIndex]->IssueMove(Hit.Location + Offset, bAttackMove, bQueue);
		}
		for (AUnitCharacter* Unit : LineUnits)
		{
			if (!IsValid(Unit) || Unit->IsDead())
			{
				continue;
			}
			if (AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(LineAttackTarget))
			{
				Unit->IssueAttackUnit(TargetUnit);
			}
			else if (ABuildingActor* TargetBuilding = Cast<ABuildingActor>(LineAttackTarget))
			{
				Unit->IssueAttackBuilding(TargetBuilding);
			}
			else
			{
				Unit->IssueMove(Hit.Location, bAttackMove, bQueue);
			}
		}
		if (bQueue)
		{
			StatusMessage = TEXT("Order queued.");
		}
	}
}

void AHoldTheLinePlayerController::IssueSupportMoves(const TArray<AUnitCharacter*>& SupportUnits, const FVector& Anchor, const FVector& Facing, bool bAttackMove)
{
	FVector Back = -Facing.GetSafeNormal2D();
	if (Back.IsNearlyZero())
	{
		Back = -FVector::ForwardVector;
	}
	const FVector Right(-Back.Y, Back.X, 0.f);
	const FVector SupportAnchor = Anchor + Back * 260.f;
	for (int32 Index = 0; Index < SupportUnits.Num(); ++Index)
	{
		if (!IsValid(SupportUnits[Index]) || SupportUnits[Index]->IsDead())
		{
			continue;
		}
		const float Side = (static_cast<float>(Index) - (static_cast<float>(SupportUnits.Num()) - 1.f) * 0.5f) * 100.f;
		SupportUnits[Index]->IssueMove(SupportAnchor + Right * Side, bAttackMove);
	}
}

void AHoldTheLinePlayerController::BeginBuildPlacement(EBuildingType BuildingType)
{
	if (IsMatchOver() || IsMatchPaused())
	{
		return;
	}
	if (BuildingType == EBuildingType::Trench)
	{
		StatusMessage = TEXT("Trenches unlock later from research.");
		return;
	}

	CancelBuildPlacement();
	ClearSelection();
	bBuildMode = true;
	bDemolishMode = false;
	bAttackMovePending = false;
	bPatrolPending = false;
	PendingBuilding = BuildingType;
	bPlacingBuilding = true;
	bHasLastBuildGhostLocation = false;
	BuildGhostYaw = 0.f;
	RestoreGameInput();
	StatusMessage = TEXT("Place the building. WASD pans, comma/period rotate, left-click places, right-click or Esc stops.");

	BuildGhost = GetWorld()->SpawnActorDeferred<ABuildingActor>(
		ABuildingActor::StaticClass(),
		FTransform::Identity,
		nullptr,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (BuildGhost)
	{
		BuildGhost->SetGhostPreview(true, true);
		BuildGhost->InitializeBuilding(GetLocalFaction(), BuildingType, false);
		BuildGhost->FinishSpawning(FTransform::Identity);
	}
}

void AHoldTheLinePlayerController::UpdateBuildGhost()
{
	if (!BuildGhost)
	{
		return;
	}
	FHitResult Hit;
	if (GetMouseWorldHit(Hit))
	{
		const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(PendingBuilding);
		FVector Location = SnapBuildLocation(Hit.Location);
		Location.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Location.X, Location.Y) + Stats.Extent.Z;
		if (PendingBuilding == EBuildingType::Trench && bHasLastBuildGhostLocation)
		{
			const FVector Delta = Location - LastBuildGhostLocation;
			if (Delta.Size2D() > 35.f)
			{
				BuildGhostYaw = Delta.Rotation().Yaw;
			}
		}
		LastBuildGhostLocation = Location;
		bHasLastBuildGhostLocation = true;
		BuildGhost->SetActorLocation(Location);
		BuildGhost->SetActorRotation(FRotator(0.f, BuildGhostYaw, 0.f));
		const bool bValid = CanPlaceBuilding(Location);
		BuildGhost->SetGhostPreview(true, bValid);
		StatusMessage = GetBuildPlacementHint();
	}
}

bool AHoldTheLinePlayerController::IsBuildPlacementValid() const
{
	return bPlacingBuilding && BuildGhost && CanPlaceBuilding(BuildGhost->GetActorLocation());
}

FString AHoldTheLinePlayerController::GetBuildPlacementHint() const
{
	if (!bPlacingBuilding)
	{
		return TEXT("Build mode. Click a building, then place it. WASD still pans.");
	}

	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(PendingBuilding);
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (GS && !GS->CanAfford(GetLocalFaction(), Stats.Cost))
	{
		return FString::Printf(TEXT("Not enough resources for %s. Right-click or Esc cancels."), *Stats.DisplayName.ToString());
	}

	if (BuildGhost)
	{
		const FVector Location = BuildGhost->GetActorLocation();
		if (FMath::Abs(Location.X) >= HoldTheLineTerrain::PlaceLimit || FMath::Abs(Location.Y) >= HoldTheLineTerrain::PlaceLimit)
		{
			return TEXT("Too close to the map edge. Move inland, or right-click to cancel.");
		}
		if (!CanPlaceBuilding(Location))
		{
			return TEXT("Too close to another building. Pick a clear pad, or right-click to cancel.");
		}
	}

	return FString::Printf(TEXT("Place %s. Left-click places, comma/period rotate, right-click or Esc cancels."), *Stats.DisplayName.ToString());
}

bool AHoldTheLinePlayerController::CanPlaceBuilding(const FVector& Location) const
{
	AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>();
	if (!GS)
	{
		return false;
	}
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(PendingBuilding);
	if (!GS->CanAfford(GetLocalFaction(), Stats.Cost))
	{
		return false;
	}

	for (ABuildingActor* Building : GS->GetBuildings())
	{
		if (!IsValid(Building))
		{
			continue;
		}

		const FVector OtherExtent = Building->GetFootprintExtent();
		float MinDist = 380.f;
		const bool bPendingTrench = PendingBuilding == EBuildingType::Trench;
		const bool bOtherTrench = Building->GetBuildingType() == EBuildingType::Trench;
		if (bPendingTrench && bOtherTrench)
		{
			MinDist = 160.f;
		}
		else if (bPendingTrench)
		{
			MinDist = FMath::Max(OtherExtent.X, OtherExtent.Y) + 70.f;
		}
		else if (bOtherTrench)
		{
			MinDist = FMath::Max(Stats.Extent.X, Stats.Extent.Y) + 70.f;
		}
		else if (PendingBuilding == EBuildingType::Fort || Building->GetBuildingType() == EBuildingType::Fort)
		{
			MinDist = 460.f;
		}

		if (FVector::Dist2D(Building->GetActorLocation(), Location) < MinDist)
		{
			return false;
		}
	}
	return FMath::Abs(Location.X) < HoldTheLineTerrain::PlaceLimit && FMath::Abs(Location.Y) < HoldTheLineTerrain::PlaceLimit;
}

void AHoldTheLinePlayerController::ConfirmBuildPlacement()
{
	if (IsMatchOver() || IsMatchPaused())
	{
		return;
	}
	if (!bPlacingBuilding || !BuildGhost)
	{
		return;
	}

	const FVector Location = BuildGhost->GetActorLocation();
	if (!CanPlaceBuilding(Location))
	{
		StatusMessage = TEXT("Cannot build there.");
		return;
	}

	AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>();
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(PendingBuilding);
	if (!GS || !GS->CanAfford(GetLocalFaction(), Stats.Cost))
	{
		StatusMessage = TEXT("Not enough resources.");
		return;
	}

	if (!HasAuthority())
	{
		const EBuildingType PlacedType = PendingBuilding;
		const float SavedYaw = BuildGhost->GetActorRotation().Yaw;
		TArray<AUnitCharacter*> Builders = SelectedUnits;
		ServerConfirmBuild(PlacedType, Location, SavedYaw, Builders);
		CancelBuildPlacement();
		BeginBuildPlacement(PlacedType);
		BuildGhostYaw = SavedYaw;
		if (BuildGhost)
		{
			BuildGhost->SetActorRotation(FRotator(0.f, SavedYaw, 0.f));
		}
		StatusMessage = TEXT("Construction started. Buildings finish on their own; workers speed the work.");
		return;
	}

	if (!GS->Spend(GetLocalFaction(), Stats.Cost))
	{
		StatusMessage = TEXT("Not enough resources.");
		return;
	}

	const EBuildingType PlacedType = PendingBuilding;
	const FRotator PlaceRotation = BuildGhost->GetActorRotation();
	const float SavedYaw = PlaceRotation.Yaw;
	TArray<AUnitCharacter*> Builders = SelectedUnits;
	CancelBuildPlacement();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABuildingActor* Site = GetWorld()->SpawnActor<ABuildingActor>(ABuildingActor::StaticClass(), Location, PlaceRotation, Params);
	if (Site)
	{
		Site->InitializeBuilding(GetLocalFaction(), PlacedType, false);
		for (AUnitCharacter* Unit : Builders)
		{
			if (Unit && Unit->IsWorker())
			{
				Unit->IssueBuild(Site);
			}
		}
		StatusMessage = TEXT("Construction started. Buildings finish on their own; workers speed the work.");
	}

	BeginBuildPlacement(PlacedType);
	BuildGhostYaw = SavedYaw;
	if (BuildGhost)
	{
		BuildGhost->SetActorRotation(FRotator(0.f, SavedYaw, 0.f));
	}
	if (GS && !GS->CanAfford(GetLocalFaction(), Stats.Cost))
	{
		CancelBuildPlacement();
		StatusMessage = TEXT("Construction started. Not enough resources to place another.");
	}
	else
	{
		RestoreGameInput();
		StatusMessage = TEXT("Construction started. Keep placing, or right-click to stop. WASD still pans.");
	}
}

void AHoldTheLinePlayerController::CancelBuildPlacement()
{
	bPlacingBuilding = false;
	if (BuildGhost)
	{
		BuildGhost->Destroy();
		BuildGhost = nullptr;
	}
	RestoreGameInput();
}

void AHoldTheLinePlayerController::TrainFromSelectedBuilding(EUnitType UnitType)
{
	if (IsMatchOver() || IsMatchPaused())
	{
		return;
	}
	if (!SelectedBuilding.IsValid())
	{
		return;
	}
	if (!HasAuthority())
	{
		ServerTrain(SelectedBuilding.Get(), UnitType);
		StatusMessage = TEXT("Training queued.");
		return;
	}
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		const int32 SoldierCost = FHoldTheLineData::GetTrainSoldierCost(UnitType);
		if (!GS->CanAddSoldiers(GetLocalFaction(), SoldierCost))
		{
			StatusMessage = FString::Printf(TEXT("Soldier cap reached (%d/%d)."), GS->GetSoldierCount(GetLocalFaction()) + GS->GetQueuedSoldierCount(GetLocalFaction()), GS->GetSoldierCap());
			return;
		}
	}
	if (UnitType == EUnitType::Medic && SelectedBuilding->CountAssignedMedics() >= 2)
	{
		StatusMessage = TEXT("This tent already has 2 medics.");
		return;
	}
	if (SelectedBuilding->QueueTrain(UnitType))
	{
		StatusMessage = TEXT("Training queued.");
	}
	else
	{
		StatusMessage = TEXT("Cannot train that unit right now.");
	}
}

void AHoldTheLinePlayerController::StopSelectedUnits()
{
	if (!HasAuthority())
	{
		ServerStopUnits(SelectedUnits);
		return;
	}

	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (IsValid(Unit))
		{
			Unit->StopOrder();
		}
	}
}

void AHoldTheLinePlayerController::HandleSquadHotkeys()
{
	const bool bShift = FHoldTheLineBindings::IsQueueDown(this);
	const EBindAction SquadActions[10] = {
		EBindAction::Squad0, EBindAction::Squad1, EBindAction::Squad2, EBindAction::Squad3, EBindAction::Squad4,
		EBindAction::Squad5, EBindAction::Squad6, EBindAction::Squad7, EBindAction::Squad8, EBindAction::Squad9
	};
	const FKey NumPadKeys[10] = {
		EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour,
		EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine
	};

	for (int32 SquadIndex = 0; SquadIndex < 10; ++SquadIndex)
	{
		if (FHoldTheLineBindings::WasPressed(this, SquadActions[SquadIndex]) || WasInputKeyJustPressed(NumPadKeys[SquadIndex]))
		{
			if (bShift)
			{
				AssignSquad(SquadIndex);
			}
			else
			{
				SelectSquad(SquadIndex);
			}
			return;
		}
	}
}

void AHoldTheLinePlayerController::AssignSquad(int32 SquadIndex)
{
	if (SquadIndex < 0 || SquadIndex > 9)
	{
		return;
	}

	Squads[SquadIndex].Reset();
	for (AUnitCharacter* Unit : SelectedUnits)
	{
		if (IsValid(Unit) && !Unit->IsDead() && Unit->GetFaction() == GetLocalFaction())
		{
			Squads[SquadIndex].Add(Unit);
			if (Squads[SquadIndex].Num() >= MaxSelectedUnits)
			{
				break;
			}
		}
	}

	StatusMessage = Squads[SquadIndex].Num() > 0
		? FString::Printf(TEXT("Squad %d assigned: %d troops."), SquadIndex, Squads[SquadIndex].Num())
		: FString::Printf(TEXT("Squad %d cleared."), SquadIndex);
}

int32 AHoldTheLinePlayerController::GetSquadCount(int32 SquadIndex) const
{
	if (SquadIndex < 0 || SquadIndex > 9)
	{
		return 0;
	}

	int32 Living = 0;
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Squads[SquadIndex])
	{
		const AUnitCharacter* Unit = Entry.Get();
		if (IsValid(Unit) && !Unit->IsDead())
		{
			++Living;
		}
	}
	return Living;
}

void AHoldTheLinePlayerController::SelectSquad(int32 SquadIndex)
{
	if (SquadIndex < 0 || SquadIndex > 9)
	{
		return;
	}

	ClearSelection();
	int32 Living = 0;
	for (const TWeakObjectPtr<AUnitCharacter>& Entry : Squads[SquadIndex])
	{
		AUnitCharacter* Unit = Entry.Get();
		if (!IsValid(Unit) || Unit->IsDead() || Unit->GetFaction() != GetLocalFaction())
		{
			continue;
		}
		SelectUnit(Unit, true);
		++Living;
		if (SelectedUnits.Num() >= MaxSelectedUnits)
		{
			break;
		}
	}

	StatusMessage = Living > 0
		? FString::Printf(TEXT("Squad %d selected."), SquadIndex)
		: FString::Printf(TEXT("Squad %d is empty."), SquadIndex);
}

bool AHoldTheLinePlayerController::TrySetRallyPoint(const FHitResult& Hit)
{
	ABuildingActor* Building = SelectedBuilding.Get();
	if (!Building || !Building->CanSetRallyPoint())
	{
		return false;
	}

	if (!HasAuthority())
	{
		ServerSetRally(Building, Hit.Location);
		StatusMessage = TEXT("Rally point set. New troops will walk there after spawning.");
		return true;
	}

	Building->SetRallyPoint(Hit.Location);
	StatusMessage = TEXT("Rally point set. New troops will walk there after spawning.");
	return true;
}

void AHoldTheLinePlayerController::UpdateRallyMarker()
{
	AHoldTheLineHUD* HUD = Cast<AHoldTheLineHUD>(GetHUD());
	if (!HUD)
	{
		return;
	}

	ABuildingActor* Building = SelectedBuilding.Get();
	if (!Building || !Building->HasRallyPoint())
	{
		HUD->SetRallyMarker(false, FVector2D::ZeroVector, FVector2D::ZeroVector);
		return;
	}

	FVector2D BuildingScreen;
	FVector2D RallyScreen;
	const bool bBuilding = ProjectWorldLocationToScreen(Building->GetActorLocation(), BuildingScreen);
	const bool bRally = ProjectWorldLocationToScreen(Building->GetRallyPoint(), RallyScreen);
	HUD->SetRallyMarker(bBuilding && bRally, BuildingScreen, RallyScreen);
}

void AHoldTheLinePlayerController::RefreshSelectedRaw()
{
	SelectedUnits.Reset();
	for (int32 i = SelectedUnitPtrs.Num() - 1; i >= 0; --i)
	{
		AUnitCharacter* Unit = SelectedUnitPtrs[i];
		if (!IsValid(Unit) || Unit->IsDead())
		{
			SelectedUnitPtrs.RemoveAt(i);
		}
	}
	for (AUnitCharacter* Unit : SelectedUnitPtrs)
	{
		SelectedUnits.Add(Unit);
	}
	if (SelectedBuilding.IsValid() && SelectedBuilding->IsDestroyed())
	{
		SelectedBuilding.Reset();
	}
}

void AHoldTheLinePlayerController::ServerIssueContext_Implementation(const TArray<AUnitCharacter*>& Units, AActor* HitActor, FVector Location, bool bQueue, bool bAttackMove)
{
	SelectedUnits = FilterOwnedUnits(Units);
	const bool bSavedAttackMove = bAttackMovePending;
	bAttackMovePending = bAttackMove;
	FHitResult Hit;
	Hit.bBlockingHit = true;
	Hit.Location = Location;
	Hit.ImpactPoint = Location;
	Hit.HitObjectHandle = FActorInstanceHandle(HitActor);
	IssueContextCommand(Hit, bQueue);
	bAttackMovePending = bSavedAttackMove;
}

void AHoldTheLinePlayerController::ServerFinishBattleLine_Implementation(const TArray<AUnitCharacter*>& Units, FVector LineStart, FVector LineEnd, bool bAttackMove)
{
	SelectedUnits = FilterOwnedUnits(Units);
	DrawLineStartWorld = LineStart;
	DrawLineEndWorld = LineEnd;
	bDrawingBattleLine = true;
	const bool bSavedAttackMove = bAttackMovePending;
	bAttackMovePending = bAttackMove;
	FinishBattleLineDraw();
	bAttackMovePending = bSavedAttackMove;
}

void AHoldTheLinePlayerController::ServerConfirmBuild_Implementation(EBuildingType BuildingType, FVector Location, float Yaw, const TArray<AUnitCharacter*>& Builders)
{
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(BuildingType);
	if (!GS || !GS->Spend(GetLocalFaction(), Stats.Cost))
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABuildingActor* Site = GetWorld()->SpawnActor<ABuildingActor>(ABuildingActor::StaticClass(), Location, FRotator(0.f, Yaw, 0.f), Params);
	if (!Site)
	{
		return;
	}
	Site->InitializeBuilding(GetLocalFaction(), BuildingType, false);
	for (AUnitCharacter* Unit : FilterOwnedUnits(Builders))
	{
		if (Unit->IsWorker())
		{
			Unit->IssueBuild(Site);
		}
	}
}

void AHoldTheLinePlayerController::ServerTrain_Implementation(ABuildingActor* Building, EUnitType UnitType)
{
	if (!IsValid(Building) || Building->GetFaction() != GetLocalFaction())
	{
		return;
	}
	SelectedBuilding = Building;
	TrainFromSelectedBuilding(UnitType);
}

void AHoldTheLinePlayerController::ServerDemolish_Implementation(ABuildingActor* Building)
{
	if (!IsValid(Building) || Building->GetFaction() != GetLocalFaction() || Building->IsGhost())
	{
		return;
	}
	Building->Demolish();
}

void AHoldTheLinePlayerController::ServerStopUnits_Implementation(const TArray<AUnitCharacter*>& Units)
{
	SelectedUnits = FilterOwnedUnits(Units);
	StopSelectedUnits();
}

void AHoldTheLinePlayerController::ServerHoldUnits_Implementation(const TArray<AUnitCharacter*>& Units)
{
	SelectedUnits = FilterOwnedUnits(Units);
	HoldSelectedUnits();
}

void AHoldTheLinePlayerController::ServerCycleStance_Implementation(const TArray<AUnitCharacter*>& Units)
{
	SelectedUnits = FilterOwnedUnits(Units);
	CycleSelectedStance();
}

void AHoldTheLinePlayerController::ServerPatrol_Implementation(const TArray<AUnitCharacter*>& Units, FVector Destination)
{
	SelectedUnits = FilterOwnedUnits(Units);
	IssuePatrolCommand(Destination);
}

void AHoldTheLinePlayerController::ServerSetRally_Implementation(ABuildingActor* Building, FVector Location)
{
	if (!IsValid(Building) || Building->GetFaction() != GetLocalFaction())
	{
		return;
	}
	Building->SetRallyPoint(Location);
}
