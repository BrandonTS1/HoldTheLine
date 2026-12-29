#include "UnitCharacter.h"
#include "UnitAIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HoldTheLineGameState.h"
#include "ResourceNode.h"
#include "BuildingActor.h"
#include "HoldTheLine.h"
#include "TerrainGround.h"
#include "MusketSmokeActor.h"
#include "CannonCraterActor.h"
#include "BloodPuddleActor.h"
#include "GraveCrossActor.h"
#include "LineFormationManager.h"
#include "HoldTheLineAudio.h"
#include "Components/AudioComponent.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

AUnitCharacter::AUnitCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(true);

	GetCapsuleComponent()->InitCapsuleSize(42.f, 88.f);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 380.f;
	GetCharacterMovement()->bUseRVOAvoidance = false;
	GetCharacterMovement()->GravityScale = 0.f;
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->StopMovementImmediately();

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AUnitAIController::StaticClass();

	if (GetMesh())
	{
		GetMesh()->SetHiddenInGame(true);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BodyMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	BodyMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	BodyMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);

	SelectionRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionRing"));
	SelectionRing->SetupAttachment(GetCapsuleComponent());
	SelectionRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SelectionRing->SetHiddenInGame(true);
	SelectionRing->SetRelativeLocation(FVector(0.f, 0.f, -86.f));
	SelectionRing->SetRelativeScale3D(FVector(1.15f, 1.15f, 0.04f));

	MusketMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MusketMesh"));
	MusketMesh->SetupAttachment(GetMesh());
	MusketMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MusketMesh->SetHiddenInGame(true);
	MusketMesh->SetCastShadow(true);

	WheelMeshL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelMeshL"));
	WheelMeshL->SetupAttachment(BodyMesh);
	WheelMeshL->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WheelMeshL->SetHiddenInGame(true);
	WheelMeshL->SetCastShadow(true);

	WheelMeshR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelMeshR"));
	WheelMeshR->SetupAttachment(BodyMesh);
	WheelMeshR->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WheelMeshR->SetHiddenInGame(true);
	WheelMeshR->SetCastShadow(true);

	for (int32 CrewIndex = 0; CrewIndex < 5; ++CrewIndex)
	{
		USkeletalMeshComponent* CrewMesh = CreateDefaultSubobject<USkeletalMeshComponent>(*FString::Printf(TEXT("CrewMesh%d"), CrewIndex));
		CrewMesh->SetupAttachment(GetCapsuleComponent());
		CrewMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CrewMesh->SetHiddenInGame(true);
		CrewMesh->SetCastShadow(true);
		CrewMeshes.Add(CrewMesh);
	}

	RiderMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("RiderMesh"));
	RiderMesh->SetupAttachment(GetMesh());
	RiderMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RiderMesh->SetHiddenInGame(true);
	RiderMesh->SetCastShadow(true);

	InstrumentMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InstrumentMesh"));
	InstrumentMesh->SetupAttachment(GetCapsuleComponent());
	InstrumentMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InstrumentMesh->SetHiddenInGame(true);
	InstrumentMesh->SetCastShadow(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CylinderMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CylinderMesh.Object);
		SelectionRing->SetStaticMesh(CylinderMesh.Object);
	}
	else if (CubeMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void AUnitCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AUnitCharacter, Faction);
	DOREPLIFETIME(AUnitCharacter, UnitType);
	DOREPLIFETIME(AUnitCharacter, Health);
	DOREPLIFETIME(AUnitCharacter, MaxHealth);
	DOREPLIFETIME(AUnitCharacter, bDead);
	DOREPLIFETIME(AUnitCharacter, bDowned);
	DOREPLIFETIME(AUnitCharacter, bRouting);
	DOREPLIFETIME(AUnitCharacter, Morale);
	DOREPLIFETIME(AUnitCharacter, Sickness);
	DOREPLIFETIME(AUnitCharacter, Stance);
	DOREPLIFETIME(AUnitCharacter, bHoldPosition);
	DOREPLIFETIME(AUnitCharacter, CurrentOrder);
}

void AUnitCharacter::OnRep_UnitIdentity()
{
	Stats = FHoldTheLineData::GetUnitStats(Faction, UnitType);
	GetCapsuleComponent()->SetCapsuleSize(Stats.CapsuleRadius, Stats.CapsuleHalfHeight);
	SelectionRing->SetRelativeLocation(FVector(0.f, 0.f, -Stats.CapsuleHalfHeight + 4.f));
	ApplyImportedMesh();
	ApplyFieldGunMesh();
	ApplyVisuals();
}

void AUnitCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		GS->RegisterUnit(this);
	}
	if (!HasAuthority())
	{
		OnRep_UnitIdentity();
	}
	else
	{
		ApplyVisuals();
	}
}

void AUnitCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UHoldTheLineAudio* Audio = UHoldTheLineAudio::Get(this))
	{
		Audio->StopSupportLoop(SupportLoop);
	}
	SupportLoop = nullptr;
	LeaveFormation();
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		GS->UnregisterUnit(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AUnitCharacter::InitializeUnit(EFaction InFaction, EUnitType InType)
{
	Faction = InFaction;
	UnitType = InType;
	Stats = FHoldTheLineData::GetUnitStats(Faction, UnitType);
	MaxHealth = Stats.MaxHealth;
	Health = MaxHealth;
	GetCapsuleComponent()->SetCapsuleSize(Stats.CapsuleRadius, Stats.CapsuleHalfHeight);
	GetCharacterMovement()->MaxWalkSpeed = Stats.MoveSpeed;
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
	SelectionRing->SetRelativeLocation(FVector(0.f, 0.f, -Stats.CapsuleHalfHeight + 4.f));

	if (UnitType == EUnitType::Artillery)
	{
		BodyMesh->SetRelativeScale3D(FVector(1.3f, 0.7f, 0.55f));
		BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
	}
	else if (UnitType == EUnitType::Cavalry)
	{
		BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.7f));
	}
	else
	{
		BodyMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.55f));
	}

	ApplyImportedMesh();
	ApplyFieldGunMesh();
	ApplyVisuals();

	const FVector Snapped = HoldTheLineTerrain::SnapToGround(GetWorld(), GetActorLocation(), Stats.CapsuleHalfHeight);
	SetActorLocation(Snapped, false);
}

void AUnitCharacter::ApplyImportedMesh()
{
	bUsingImportedMesh = false;
	const TCHAR* MeshPath = nullptr;
	const bool bContinental = Faction == EFaction::Continental;

	if (UnitType == EUnitType::Worker || UnitType == EUnitType::Medic)
	{
		MeshPath = bContinental
			? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/SK_ContinentalMilitiaman.SK_ContinentalMilitiaman")
			: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/SK_BritishCampFollower.SK_BritishCampFollower");
	}
	else if (UnitType == EUnitType::Line || UnitType == EUnitType::Specialist || UnitType == EUnitType::Drummer || UnitType == EUnitType::Trumpeter)
	{
		MeshPath = bContinental
			? TEXT("/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular.SK_ContinentalRegular")
			: TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry.SK_BritishLineInfantry");
	}
	else if (UnitType == EUnitType::Cavalry)
	{
		MeshPath = TEXT("/Game/HoldTheLine/Units/CavalryHorse/SK_CavalryHorse.SK_CavalryHorse");
	}

	USkeletalMesh* ImportedMesh = MeshPath ? LoadObject<USkeletalMesh>(nullptr, MeshPath) : nullptr;
	if (ImportedMesh && GetMesh())
	{
		GetMesh()->SetSkeletalMeshAsset(ImportedMesh);
		GetMesh()->SetHiddenInGame(false);
		GetMesh()->SetVisibility(true, true);
		GetMesh()->SetRenderInMainPass(true);
		GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		GetMesh()->SetCollisionResponseToAllChannels(ECR_Ignore);
		GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
		GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -Stats.CapsuleHalfHeight));
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetRelativeScale3D(UnitType == EUnitType::Cavalry ? FVector(1.32f) : FVector(1.f));
		GetMesh()->bCastHiddenShadow = false;
		if (BodyMesh)
		{
			BodyMesh->SetHiddenInGame(true);
		}
		if (WheelMeshL)
		{
			WheelMeshL->SetHiddenInGame(true);
		}
		if (WheelMeshR)
		{
			WheelMeshR->SetHiddenInGame(true);
		}
		for (USkeletalMeshComponent* CrewMesh : CrewMeshes)
		{
			if (CrewMesh)
			{
				CrewMesh->SetHiddenInGame(true);
			}
		}
		bUsingImportedMesh = true;
		if (UnitType == EUnitType::Cavalry)
		{
			ApplyCavalryRider();
		}
		else if (UnitType != EUnitType::Medic && !IsMoraleSupport())
		{
			SetupMusket();
		}
		else if (MusketMesh)
		{
			MusketMesh->SetHiddenInGame(true);
		}
		ApplyMoraleSupportVisual();
		UpdateWalkAnimation(false);
		return;
	}
	ApplyMoraleSupportVisual();

	if (GetMesh())
	{
		GetMesh()->SetHiddenInGame(true);
	}
	if (RiderMesh)
	{
		RiderMesh->SetHiddenInGame(true);
	}
	if (BodyMesh)
	{
		BodyMesh->SetHiddenInGame(false);
	}
	if (MusketMesh)
	{
		MusketMesh->SetHiddenInGame(true);
	}
	if (WheelMeshL)
	{
		WheelMeshL->SetHiddenInGame(true);
	}
	if (WheelMeshR)
	{
		WheelMeshR->SetHiddenInGame(true);
	}
	for (USkeletalMeshComponent* CrewMesh : CrewMeshes)
	{
		if (CrewMesh)
		{
			CrewMesh->SetHiddenInGame(true);
		}
	}
}

void AUnitCharacter::ApplyFieldGunMaterial(UStaticMeshComponent* MeshComp)
{
	if (!MeshComp)
	{
		return;
	}

	if (UMaterialInterface* FieldGunMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HoldTheLine/Units/FieldGun/M_FieldGun.M_FieldGun")))
	{
		MeshComp->SetMaterial(0, FieldGunMaterial);
	}
}

void AUnitCharacter::ApplyFieldGunMesh()
{
	if (UnitType != EUnitType::Artillery || !BodyMesh)
	{
		if (WheelMeshL)
		{
			WheelMeshL->SetHiddenInGame(true);
		}
		if (WheelMeshR)
		{
			WheelMeshR->SetHiddenInGame(true);
		}
		for (USkeletalMeshComponent* CrewMesh : CrewMeshes)
		{
			if (CrewMesh)
			{
				CrewMesh->SetHiddenInGame(true);
			}
		}
		return;
	}

	UStaticMesh* CombinedMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/HoldTheLine/Units/FieldGun/SM_FieldGun.SM_FieldGun"));
	UStaticMesh* BodyGunMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/HoldTheLine/Units/FieldGun/SM_FieldGunBody.SM_FieldGunBody"));
	UStaticMesh* LeftWheel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/HoldTheLine/Units/FieldGun/SM_FieldGunWheelL.SM_FieldGunWheelL"));
	UStaticMesh* RightWheel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/HoldTheLine/Units/FieldGun/SM_FieldGunWheelR.SM_FieldGunWheelR"));
	const bool bSplitGun = BodyGunMesh && LeftWheel && RightWheel;
	UStaticMesh* FieldGunMesh = bSplitGun ? BodyGunMesh : CombinedMesh;
	if (!FieldGunMesh)
	{
		return;
	}

	BodyMesh->SetStaticMesh(FieldGunMesh);
	ApplyFieldGunMaterial(BodyMesh);
	const FBoxSphereBounds Bounds = CombinedMesh ? CombinedMesh->GetBounds() : FieldGunMesh->GetBounds();
	const FVector MeshSize = Bounds.BoxExtent * 2.f;
	const FVector TargetSize(280.f, 150.f, 120.f);
	const float ScaleX = MeshSize.X > 1.f ? TargetSize.X / MeshSize.X : 1.f;
	const float ScaleY = MeshSize.Y > 1.f ? TargetSize.Y / MeshSize.Y : 1.f;
	const float ScaleZ = MeshSize.Z > 1.f ? TargetSize.Z / MeshSize.Z : 1.f;
	FieldGunScale = FMath::Max(0.01f, FMath::Min3(ScaleX, ScaleY, ScaleZ));
	BodyMesh->SetRelativeScale3D(FVector(FieldGunScale));
	const float Bottom = (Bounds.Origin.Z - Bounds.BoxExtent.Z) * FieldGunScale;
	BodyMesh->SetRelativeLocation(FVector(-Bounds.Origin.X * FieldGunScale, -Bounds.Origin.Y * FieldGunScale, -Stats.CapsuleHalfHeight - Bottom));
	BodyMesh->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	BodyMesh->SetHiddenInGame(false);

	if (bSplitGun && WheelMeshL && WheelMeshR)
	{
		WheelMeshL->SetStaticMesh(LeftWheel);
		WheelMeshR->SetStaticMesh(RightWheel);
		ApplyFieldGunMaterial(WheelMeshL);
		ApplyFieldGunMaterial(WheelMeshR);
		WheelMeshL->SetRelativeScale3D(FVector(1.f));
		WheelMeshR->SetRelativeScale3D(FVector(1.f));
		WheelMeshL->SetRelativeLocation(FVector(-26.678f, 36.483f, 32.440f));
		WheelMeshR->SetRelativeLocation(FVector(-26.648f, -36.477f, 32.330f));
		WheelMeshL->SetRelativeRotation(FRotator::ZeroRotator);
		WheelMeshR->SetRelativeRotation(FRotator::ZeroRotator);
		WheelMeshL->SetHiddenInGame(false);
		WheelMeshR->SetHiddenInGame(false);
		WheelRadius = FMath::Max(18.f, LeftWheel->GetBounds().BoxExtent.Z * FieldGunScale);
	}
	else
	{
		if (WheelMeshL)
		{
			WheelMeshL->SetHiddenInGame(true);
		}
		if (WheelMeshR)
		{
			WheelMeshR->SetHiddenInGame(true);
		}
	}

	if (GetMesh())
	{
		GetMesh()->SetHiddenInGame(true);
	}
	if (MusketMesh)
	{
		MusketMesh->SetHiddenInGame(true);
	}
	bUsingImportedMesh = true;
	LastArtilleryLocation = GetActorLocation();
	SetupArtilleryCrew();
}

void AUnitCharacter::SetupArtilleryCrew()
{
	bArtilleryCrewReady = false;
	CrewWalkPlaying.Init(false, CrewMeshes.Num());
	if (UnitType != EUnitType::Artillery)
	{
		return;
	}

	const TCHAR* MeshPath = Faction == EFaction::Continental
		? TEXT("/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular.SK_ContinentalRegular")
		: TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry.SK_BritishLineInfantry");
	USkeletalMesh* CrewSkeletalMesh = LoadObject<USkeletalMesh>(nullptr, MeshPath);
	if (!CrewSkeletalMesh)
	{
		return;
	}

	const FVector CrewOffsets[5] = {
		FVector(-88.f, 42.f, -Stats.CapsuleHalfHeight),
		FVector(-28.f, 98.f, -Stats.CapsuleHalfHeight),
		FVector(-28.f, -98.f, -Stats.CapsuleHalfHeight),
		FVector(-118.f, -28.f, -Stats.CapsuleHalfHeight),
		FVector(-72.f, 8.f, -Stats.CapsuleHalfHeight)
	};

	for (int32 CrewIndex = 0; CrewIndex < CrewMeshes.Num(); ++CrewIndex)
	{
		USkeletalMeshComponent* CrewMesh = CrewMeshes[CrewIndex];
		if (!CrewMesh)
		{
			continue;
		}
		CrewMesh->SetSkeletalMeshAsset(CrewSkeletalMesh);
		CrewMesh->SetRelativeLocation(CrewOffsets[CrewIndex]);
		CrewMesh->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		CrewMesh->SetRelativeScale3D(FVector(1.f));
		CrewMesh->SetHiddenInGame(false);
		CrewMesh->SetVisibility(true, true);
		CrewMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		CrewMesh->bPauseAnims = false;
	}
	bArtilleryCrewReady = true;
	bCrewPoseInitialized = false;
}

UAnimSequence* AUnitCharacter::LoadCrewAnim(const TCHAR* ContinentalPath, const TCHAR* BritishPath) const
{
	const TCHAR* AnimPath = Faction == EFaction::Continental ? ContinentalPath : BritishPath;
	return AnimPath ? LoadObject<UAnimSequence>(nullptr, AnimPath) : nullptr;
}

void AUnitCharacter::PlayCrewAnimation(USkeletalMeshComponent* CrewMesh, UAnimSequence* Anim, bool bLoop, float PlayRate, bool bPauseAtStart)
{
	if (!CrewMesh || !Anim)
	{
		return;
	}

	CrewMesh->bPauseAnims = false;
	CrewMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	CrewMesh->PlayAnimation(Anim, bLoop);
	CrewMesh->SetPlayRate(PlayRate);
	if (bPauseAtStart)
	{
		CrewMesh->SetPosition(0.02f, false);
		CrewMesh->bPauseAnims = true;
	}
}

void AUnitCharacter::UpdateArtilleryVisuals(bool bMoving, float DeltaSeconds)
{
	if (UnitType != EUnitType::Artillery)
	{
		return;
	}

	const FVector CurrentLocation = GetActorLocation();
	const float Travel = FVector::Dist2D(CurrentLocation, LastArtilleryLocation);
	LastArtilleryLocation = CurrentLocation;
	if (bMoving && Travel > 0.05f && WheelRadius > 1.f)
	{
		WheelSpinDegrees = FMath::Fmod(WheelSpinDegrees + FMath::RadiansToDegrees(Travel / WheelRadius), 360.f);
	}
	if (WheelMeshL && !WheelMeshL->bHiddenInGame)
	{
		WheelMeshL->SetRelativeRotation(FRotator(WheelSpinDegrees, 0.f, 0.f));
	}
	if (WheelMeshR && !WheelMeshR->bHiddenInGame)
	{
		WheelMeshR->SetRelativeRotation(FRotator(WheelSpinDegrees, 0.f, 0.f));
	}

	if (!bArtilleryCrewReady)
	{
		return;
	}

	if (bCrewPoseInitialized && bMoving == bLastArtilleryMoving && CombatAnim == LastCrewCombatAnim)
	{
		return;
	}
	bCrewPoseInitialized = true;
	bLastArtilleryMoving = bMoving;
	LastCrewCombatAnim = CombatAnim;

	UAnimSequence* WalkAnim = LoadCrewAnim(
		TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Walk.A_ContinentalRegular_Walk"),
		TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Walk.A_BritishLineInfantry_Walk"));
	UAnimSequence* AimAnim = LoadCrewAnim(
		TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Aim.A_ContinentalRegular_Aim"),
		TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Aim.A_BritishLineInfantry_Aim"));
	UAnimSequence* ReloadAnim = LoadCrewAnim(
		TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Reload.A_ContinentalRegular_Reload"),
		TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Reload.A_BritishLineInfantry_Reload"));
	UAnimSequence* FireAnim = LoadCrewAnim(
		TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_DrawShoot.A_ContinentalRegular_DrawShoot"),
		TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_DrawShoot.A_BritishLineInfantry_DrawShoot"));

	const bool bFiring = CombatAnim != ECombatAnim::None;
	for (int32 CrewIndex = 0; CrewIndex < CrewMeshes.Num(); ++CrewIndex)
	{
		USkeletalMeshComponent* CrewMesh = CrewMeshes[CrewIndex];
		if (!CrewMesh)
		{
			continue;
		}

		if (bMoving)
		{
			if (!CrewWalkPlaying.IsValidIndex(CrewIndex) || !CrewWalkPlaying[CrewIndex])
			{
				PlayCrewAnimation(CrewMesh, WalkAnim, true, 1.f, false);
				if (CrewWalkPlaying.IsValidIndex(CrewIndex))
				{
					CrewWalkPlaying[CrewIndex] = true;
				}
			}
			continue;
		}

		if (CrewWalkPlaying.IsValidIndex(CrewIndex))
		{
			CrewWalkPlaying[CrewIndex] = false;
		}

		if (bFiring && CrewIndex == 0)
		{
			PlayCrewAnimation(CrewMesh, ReloadAnim, true, 1.15f, false);
		}
		else if (bFiring && CrewIndex == 4)
		{
			PlayCrewAnimation(CrewMesh, FireAnim, false, 1.2f, false);
		}
		else if (CrewIndex == 3)
		{
			PlayCrewAnimation(CrewMesh, AimAnim, false, 1.f, true);
		}
		else
		{
			CrewMesh->Stop();
			CrewMesh->bPauseAnims = false;
		}
	}
}

void AUnitCharacter::ApplyVisuals()
{
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!bUsingImportedMesh && BodyMesh && BaseMaterial)
	{
		UMaterialInstanceDynamic* Dyn = BodyMesh->CreateDynamicMaterialInstance(0, BaseMaterial);
		if (Dyn)
		{
			FLinearColor Color = FHoldTheLineData::GetFactionColor(Faction);
			if (UnitType == EUnitType::Worker)
			{
				Color = FMath::Lerp(Color, FLinearColor(0.72f, 0.62f, 0.38f), 0.25f);
			}
			Dyn->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
	if (SelectionRing && BaseMaterial)
	{
		UMaterialInstanceDynamic* Dyn = SelectionRing->CreateDynamicMaterialInstance(0, BaseMaterial);
		if (Dyn)
		{
			Dyn->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.85f, 0.15f));
		}
	}
}

void AUnitCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		if (bDowned)
		{
			ApplyDownedPose();
		}
		UpdateCombatAnimation(DeltaSeconds);
		UpdateMusketPose();
		const FVector Now = GetActorLocation();
		float ClientSpeed = 0.f;
		if (bHasLastClientLocation && DeltaSeconds > KINDA_SMALL_NUMBER)
		{
			ClientSpeed = FVector::Dist2D(Now, LastClientLocation) / DeltaSeconds;
		}
		LastClientLocation = Now;
		bHasLastClientLocation = true;
		const bool bMoving = !bDead && !bDowned && ClientSpeed > 40.f;
		UpdateWalkAnimation(bMoving);
		UpdateArtilleryVisuals(bMoving, DeltaSeconds);
		if (bMoving)
		{
			FootstepTimer -= DeltaSeconds;
			if (FootstepTimer <= 0.f)
			{
				FootstepTimer = UnitType == EUnitType::Cavalry ? 0.28f : 0.42f;
				UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Footstep, GetActorLocation(), FMath::FRandRange(0.92f, 1.08f));
			}
		}
		if (!bDead)
		{
			UpdateSupportSound(DeltaSeconds);
		}
		return;
	}
	if (AHoldTheLineGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		if (MatchState->IsMatchPaused() || MatchState->IsMatchOver())
		{
			UpdateCombatAnimation(DeltaSeconds);
			UpdateMusketPose();
			return;
		}
	}
	if (ReloadRemaining > 0.f)
	{
		ReloadRemaining -= DeltaSeconds;
	}
	if (!bDead)
	{
		UpdateMoraleAndSickness(DeltaSeconds);
		UpdateSupportSound(DeltaSeconds);
	}

	if (bDowned)
	{
		if (bBeingCarried)
		{
			if (AUnitCharacter* Medic = CarrierMedic.Get())
			{
				const FVector CarryLocation = Medic->GetActorLocation() - Medic->GetActorForwardVector() * 55.f + FVector(0.f, 0.f, 18.f);
				SetActorLocation(CarryLocation, false);
				SetActorRotation(Medic->GetActorRotation());
			}
			else
			{
				SetCarriedBy(nullptr);
			}
			return;
		}

		bool bClaimed = false;
		if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			for (AUnitCharacter* Other : GS->GetUnits())
			{
				if (IsValid(Other) && Other->IsMedic() && !Other->IsDead() && Other->RecoverTarget.Get() == this)
				{
					bClaimed = true;
					break;
				}
			}
		}
		if (!bClaimed)
		{
			DownedTimer += DeltaSeconds;
			if (DownedTimer >= 45.f)
			{
				LeaveUnclaimedGrave();
			}
		}
		return;
	}

	if (bDead)
	{
		return;
	}

	if (IsMedic() && CurrentOrder == EUnitOrder::Idle)
	{
		if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			if (AUnitCharacter* Downed = GS->FindNearestDownedUnit(GetActorLocation(), 2400.f, this))
			{
				IssueRecover(Downed);
			}
		}
	}

	if (IsWorker() && CurrentOrder == EUnitOrder::Idle)
	{
		if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			if (GS->FindNearestGraveyard(Faction, GetActorLocation()))
			{
				if (AActor* Body = GS->FindNearestUnburiedBody(GetActorLocation(), 2800.f))
				{
					IssueBury(Body);
				}
			}
		}
	}

	if (CurrentOrder == EUnitOrder::Bury)
	{
		AActor* Body = BuryTarget.Get();
		if (!bCarryingBody)
		{
			if (!Body || Body->IsHidden() || Body->ActorHasTag(TEXT("Buried")))
			{
				StopOrder();
			}
			else if (FVector::Dist2D(GetActorLocation(), Body->GetActorLocation()) <= 170.f)
			{
				bCarryingBody = true;
				Body->Tags.AddUnique(TEXT("ClaimedBody"));
				Body->SetActorHiddenInGame(true);
				ActionTimer = 0.f;
			}
		}
		else if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			if (ABuildingActor* Yard = GS->FindNearestGraveyard(Faction, GetActorLocation()))
			{
				if (FVector::Dist2D(GetActorLocation(), Yard->GetActorLocation()) <= 280.f)
				{
					ActionTimer += DeltaSeconds;
					if (ActionTimer >= 2.2f)
					{
						FinishBurial();
					}
				}
			}
			else
			{
				DropCarriedBody();
				StopOrder();
			}
		}
	}

	if (CurrentOrder == EUnitOrder::Recover)
	{
		AUnitCharacter* Downed = RecoverTarget.Get();
		if (!Downed || !Downed->IsDowned())
		{
			DropCarriedCasualty();
			StopOrder();
		}
		else if (!bCarryingCasualty && FVector::Dist2D(GetActorLocation(), Downed->GetActorLocation()) <= 180.f)
		{
			bCarryingCasualty = true;
			Downed->SetCarriedBy(this);
			ActionTimer = 0.f;
		}
		else if (bCarryingCasualty)
		{
			if (ABuildingActor* Tent = FindRecoveryTent())
			{
				if (FVector::Dist2D(GetActorLocation(), Tent->GetActorLocation()) <= 280.f)
				{
					ActionTimer += DeltaSeconds;
					if (ActionTimer >= 2.5f)
					{
						Downed->SetCarriedBy(nullptr);
						Downed->ReviveFromDowned(Faction);
						bCarryingCasualty = false;
						StopOrder();
					}
				}
			}
		}
	}

	UpdateCombatAnimation(DeltaSeconds);
	UpdateMusketPose();

	FVector Target = FVector::ZeroVector;
	bool bShouldMove = false;
	float Accept = 120.f;

	if (bInLineFormation)
	{
		Target = FormationSlot;
		const float SlotError = FVector::Dist2D(GetActorLocation(), FormationSlot);
		// Keep dressing into the assigned slot even while aiming or reloading.
		// Firing is allowed in range, but the soldier still has to walk the line.
		bShouldMove = SlotError > 56.f;
		Accept = 56.f;
	}
	else if (CurrentOrder == EUnitOrder::Move || CurrentOrder == EUnitOrder::AttackMove || CurrentOrder == EUnitOrder::Patrol)
	{
		Target = CurrentOrder == EUnitOrder::Patrol
			? (bPatrolTowardTarget ? PatrolTarget : PatrolHome)
			: MoveDestination;
		bShouldMove = true;
		Accept = 90.f;
	}
	else if (CurrentOrder == EUnitOrder::Gather)
	{
		if (CarriedAmount >= Stats.CarryCapacity)
		{
			ABuildingActor* DropOff = DropOffTarget.Get();
			if (!DropOff)
			{
				if (AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>())
				{
					DropOff = GS->FindNearestDropOff(Faction, CarriedType, GetActorLocation());
					DropOffTarget = DropOff;
				}
			}
			if (DropOff)
			{
				Target = DropOff->GetActorLocation();
				bShouldMove = true;
				Accept = 340.f;
			}
		}
		else if (AResourceNode* Node = GatherTarget.Get())
		{
			Target = Node->GetWorkLocation();
			bShouldMove = true;
			Accept = 140.f;
		}
	}
	else if (CurrentOrder == EUnitOrder::Build)
	{
		if (ABuildingActor* Site = BuildTarget.Get())
		{
			Target = Site->GetActorLocation();
			bShouldMove = true;
			Accept = 360.f;
		}
	}
	else if (CurrentOrder == EUnitOrder::Work)
	{
		if (ABuildingActor* Site = WorkTarget.Get())
		{
			Target = Site->GetActorLocation();
			bShouldMove = true;
			Accept = 360.f;
		}
	}
	else if (CurrentOrder == EUnitOrder::Recover)
	{
		if (bCarryingCasualty)
		{
			if (ABuildingActor* Tent = FindRecoveryTent())
			{
				Target = Tent->GetActorLocation();
				bShouldMove = true;
				Accept = 260.f;
			}
		}
		else if (AUnitCharacter* Downed = RecoverTarget.Get())
		{
			if (Downed->IsDowned())
			{
				Target = Downed->GetActorLocation();
				bShouldMove = true;
				Accept = 170.f;
			}
		}
	}
	else if (CurrentOrder == EUnitOrder::Bury)
	{
		if (bCarryingBody)
		{
			if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
			{
				if (ABuildingActor* Yard = GS->FindNearestGraveyard(Faction, GetActorLocation()))
				{
					Target = Yard->GetActorLocation();
					bShouldMove = true;
					Accept = 260.f;
				}
			}
		}
		else if (AActor* Body = BuryTarget.Get())
		{
			Target = Body->GetActorLocation();
			bShouldMove = true;
			Accept = 160.f;
		}
	}

	if (bRouting && !bDead)
	{
		if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			if (ABuildingActor* HQ = GS->FindHeadquarters(Faction))
			{
				Target = HQ->GetActorLocation() + HQ->GetActorForwardVector() * 420.f;
				bShouldMove = true;
				Accept = 180.f;
			}
		}
	}
	else if (CurrentOrder == EUnitOrder::Attack)
	{
		if (AActor* AttackActor = AttackTarget.Get())
		{
			Target = AttackActor->GetActorLocation();
			bShouldMove = true;
			const AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(AttackActor);
			Accept = (TargetUnit && TargetUnit->IsRouting())
				? 150.f
				: FMath::Max(80.f, Stats.AttackRange * 0.86f);
		}
	}

	if (!bInLineFormation && !bRouting && CurrentOrder == EUnitOrder::AttackMove && CanChase())
	{
		if (AActor* AttackActor = AttackTarget.Get())
		{
			bool bValidChaseTarget = true;
			if (const AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(AttackActor))
			{
				bValidChaseTarget = !TargetUnit->IsDead();
			}
			else if (const ABuildingActor* TargetBuilding = Cast<ABuildingActor>(AttackActor))
			{
				bValidChaseTarget = !TargetBuilding->IsDestroyed();
			}
			if (bValidChaseTarget)
			{
				const AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(AttackActor);
				const float FireAccept = (TargetUnit && TargetUnit->IsRouting())
					? 150.f
					: FMath::Max(80.f, Stats.AttackRange * 0.86f);
				if (FVector::Dist2D(GetActorLocation(), AttackActor->GetActorLocation()) > FireAccept)
				{
					Target = AttackActor->GetActorLocation();
					bShouldMove = true;
					Accept = FireAccept;
				}
				else
				{
					bShouldMove = false;
				}
			}
		}
	}

	const float BuildingClearance = HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius);
	const float TownClearance = HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius);
	if (HoldTheLineTerrain::OverlapsMovementObstacle(GetWorld(), GetActorLocation(), BuildingClearance, TownClearance))
	{
		FVector Freed = HoldTheLineTerrain::PushOutOfMovementObstacles(GetWorld(), GetActorLocation(), BuildingClearance, TownClearance);
		Freed.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Freed.X, Freed.Y) + Stats.CapsuleHalfHeight;
		SetActorLocation(Freed, false);
	}

	if (bInLineFormation || CurrentOrder == EUnitOrder::Move || CurrentOrder == EUnitOrder::AttackMove)
	{
		Target = HoldTheLineTerrain::PushOutOfMovementObstacles(GetWorld(), Target, BuildingClearance, TownClearance);
		Target.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Target.X, Target.Y) + Stats.CapsuleHalfHeight;
	}

	if (ABuildingActor* TargetBuilding = Cast<ABuildingActor>(AttackTarget.Get()))
	{
		if (CurrentOrder == EUnitOrder::Attack)
		{
			const FVector Footprint = TargetBuilding->GetFootprintExtent();
			Accept = FMath::Max(Accept, FMath::Max(Footprint.X, Footprint.Y) + BuildingClearance + 28.f);
		}
	}
	else if (CurrentOrder == EUnitOrder::Build || CurrentOrder == EUnitOrder::Work)
	{
		if (ABuildingActor* Site = CurrentOrder == EUnitOrder::Build ? BuildTarget.Get() : WorkTarget.Get())
		{
			const FVector Footprint = Site->GetFootprintExtent();
			Accept = FMath::Max(Accept, FMath::Max(Footprint.X, Footprint.Y) + BuildingClearance + 36.f);
		}
	}
	else if (CurrentOrder == EUnitOrder::Gather && CarriedAmount >= Stats.CarryCapacity)
	{
		if (ABuildingActor* DropOff = DropOffTarget.Get())
		{
			const FVector Footprint = DropOff->GetFootprintExtent();
			Accept = FMath::Max(Accept, FMath::Max(Footprint.X, Footprint.Y) + BuildingClearance + 36.f);
		}
	}

	if (bShouldMove && FVector::Dist2D(GetActorLocation(), Target) > Accept)
	{
		if (AUnitAIController* AI = GetUnitAI())
		{
			AI->StopMovement();
		}
		const float SlotError = bInLineFormation ? FVector::Dist2D(GetActorLocation(), FormationSlot) : 0.f;
		const bool bKeepFormationShot = bInLineFormation
			&& (CombatAnim == ECombatAnim::DrawShoot || CombatAnim == ECombatAnim::Reload || CombatAnim == ECombatAnim::Aim);
		if (!bKeepFormationShot && (!bInLineFormation || CurrentOrder != EUnitOrder::Attack || !AttackTarget.IsValid()))
		{
			CombatAnim = ECombatAnim::None;
			bMusketDrawn = false;
			MusketDrawAlpha = 0.f;
			if (GetMesh())
			{
				GetMesh()->bPauseAnims = false;
			}
		}
		UpdateStuckRecovery(Target, DeltaSeconds);
		const FVector SteerTarget = ChooseSteerPoint(Target, Accept);
		MoveToward(SteerTarget, Target, Accept, DeltaSeconds);
		SeparateFromNearbyUnits();
		UpdateWalkAnimation(true);
		UpdateArtilleryVisuals(true, DeltaSeconds);
		FootstepTimer -= DeltaSeconds;
		if (FootstepTimer <= 0.f)
		{
			FootstepTimer = UnitType == EUnitType::Cavalry ? 0.28f : (UnitType == EUnitType::Artillery ? 0.55f : 0.42f);
			UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Footstep, GetActorLocation(), FMath::FRandRange(0.92f, 1.08f));
		}
	}
	else
	{
		FVector Idle = GetActorLocation();
		if (HoldTheLineTerrain::OverlapsMovementObstacle(GetWorld(), Idle, HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius), HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius)))
		{
			Idle = HoldTheLineTerrain::PushOutOfMovementObstacles(GetWorld(), Idle, HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius), HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
		}
		Idle.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Idle.X, Idle.Y) + Stats.CapsuleHalfHeight;
		SetActorLocation(Idle, false);
		if (bInLineFormation)
		{
			if (AActor* AttackActor = AttackTarget.Get())
			{
				if (CurrentOrder == EUnitOrder::Attack)
				{
					FaceActor(AttackActor);
				}
			}
			else if (!FormationFacing.IsNearlyZero())
			{
				SetActorRotation(FormationFacing.Rotation());
			}
		}
		else if (AActor* AttackActor = AttackTarget.Get())
		{
			if (CurrentOrder == EUnitOrder::Attack || CurrentOrder == EUnitOrder::AttackMove)
			{
				FaceActor(AttackActor);
			}
		}
		if (CombatAnim == ECombatAnim::None)
		{
			UpdateWalkAnimation(false);
		}
		UpdateArtilleryVisuals(false, DeltaSeconds);
	}
}

namespace
{
	bool SegmentHitsAabb2D(const FVector2D& A, const FVector2D& B, const FVector2D& Min, const FVector2D& Max)
	{
		const FVector2D Delta = B - A;
		float TMin = 0.f;
		float TMax = 1.f;

		auto Clip = [&](float P, float Q) -> bool
		{
			if (FMath::Abs(P) < KINDA_SMALL_NUMBER)
			{
				return Q >= 0.f;
			}
			const float R = Q / P;
			if (P < 0.f)
			{
				if (R > TMax)
				{
					return false;
				}
				if (R > TMin)
				{
					TMin = R;
				}
			}
			else
			{
				if (R < TMin)
				{
					return false;
				}
				if (R < TMax)
				{
					TMax = R;
				}
			}
			return true;
		};

		return Clip(-Delta.X, A.X - Min.X)
			&& Clip(Delta.X, Max.X - A.X)
			&& Clip(-Delta.Y, A.Y - Min.Y)
			&& Clip(Delta.Y, Max.Y - A.Y)
			&& TMin <= TMax;
	}

	float DistPointToSegment2D(const FVector& Point, const FVector& A, const FVector& B)
	{
		const FVector2D P(Point.X, Point.Y);
		const FVector2D Start(A.X, A.Y);
		const FVector2D End(B.X, B.Y);
		const FVector2D Delta = End - Start;
		const float LengthSq = Delta.SizeSquared();
		if (LengthSq <= KINDA_SMALL_NUMBER)
		{
			return FVector2D::Distance(P, Start);
		}
		const float T = FMath::Clamp(FVector2D::DotProduct(P - Start, Delta) / LengthSq, 0.f, 1.f);
		return FVector2D::Distance(P, Start + Delta * T);
	}

	bool IsGoalBuilding(const ABuildingActor* Building, const FVector& Goal, float Accept)
	{
		return Building && FVector::Dist2D(Building->GetActorLocation(), Goal) <= Accept + 60.f;
	}

	FVector2D UnitRotate2D(const FVector2D& Value, float YawDegrees)
	{
		const float Rad = FMath::DegreesToRadians(YawDegrees);
		const float CosYaw = FMath::Cos(Rad);
		const float SinYaw = FMath::Sin(Rad);
		return FVector2D(Value.X * CosYaw - Value.Y * SinYaw, Value.X * SinYaw + Value.Y * CosYaw);
	}

	bool SegmentHitsOrientedBox2D(const FVector2D& Start, const FVector2D& End, const FVector& Center, const FVector& Extent, float YawDegrees, float Clearance)
	{
		const FVector2D LocalStart = UnitRotate2D(Start - FVector2D(Center.X, Center.Y), -YawDegrees);
		const FVector2D LocalEnd = UnitRotate2D(End - FVector2D(Center.X, Center.Y), -YawDegrees);
		const FVector2D Min(-(Extent.X + Clearance), -(Extent.Y + Clearance));
		const FVector2D Max(Extent.X + Clearance, Extent.Y + Clearance);
		return SegmentHitsAabb2D(LocalStart, LocalEnd, Min, Max);
	}

	bool PointInOrientedBox2D(const FVector2D& Point, const FVector& Center, const FVector& Extent, float YawDegrees, float Clearance)
	{
		const FVector2D Local = UnitRotate2D(Point - FVector2D(Center.X, Center.Y), -YawDegrees);
		return FMath::Abs(Local.X) <= Extent.X + Clearance && FMath::Abs(Local.Y) <= Extent.Y + Clearance;
	}

	bool PathHitsOrientedObstacle(const FVector2D& Start, const FVector2D& End, const FVector& Center, const FVector& Footprint, float YawDegrees, float PathClearance, float CoreClearance)
	{
		if (!SegmentHitsOrientedBox2D(Start, End, Center, Footprint, YawDegrees, PathClearance))
		{
			return false;
		}

		if (!PointInOrientedBox2D(Start, Center, Footprint, YawDegrees, PathClearance))
		{
			return true;
		}

		return SegmentHitsOrientedBox2D(Start, End, Center, Footprint, YawDegrees, CoreClearance);
	}

	bool UnitOverlapsOrientedBox2D(const FVector& Location, const FVector& Center, const FVector& Extent, float YawDegrees, float Clearance)
	{
		return PointInOrientedBox2D(FVector2D(Location.X, Location.Y), Center, Extent, YawDegrees, Clearance);
	}

	bool OverlapsTownObstacle(const UWorld* World, const FVector& Location, float TownClearance)
	{
		TArray<FVector> TownCenters;
		TArray<FVector> TownExtents;
		TArray<float> TownYaws;
		HoldTheLineTerrain::GetTownObstacles(World, TownCenters, TownExtents, TownYaws);
		for (int32 i = 0; i < TownCenters.Num(); ++i)
		{
			const float Yaw = TownYaws.IsValidIndex(i) ? TownYaws[i] : 0.f;
			if (UnitOverlapsOrientedBox2D(Location, TownCenters[i], TownExtents[i], Yaw, TownClearance))
			{
				return true;
			}
		}
		return false;
	}

	void AddOrientedCorners(const FVector& Center, const FVector& Footprint, float YawDegrees, float CornerPad, float Z, TArray<FVector>& OutCorners)
	{
		const FVector Extent = Footprint + FVector(CornerPad, CornerPad, 0.f);
		const FVector2D LocalCorners[4] = {
			FVector2D(Extent.X, Extent.Y),
			FVector2D(Extent.X, -Extent.Y),
			FVector2D(-Extent.X, Extent.Y),
			FVector2D(-Extent.X, -Extent.Y)
		};
		for (const FVector2D& Local : LocalCorners)
		{
			const FVector2D World = UnitRotate2D(Local, YawDegrees);
			OutCorners.Add(FVector(Center.X + World.X, Center.Y + World.Y, Z));
		}

		const FVector2D LocalMids[4] = {
			FVector2D(Extent.X, 0.f),
			FVector2D(-Extent.X, 0.f),
			FVector2D(0.f, Extent.Y),
			FVector2D(0.f, -Extent.Y)
		};
		for (const FVector2D& Local : LocalMids)
		{
			const FVector2D World = UnitRotate2D(Local, YawDegrees);
			OutCorners.Add(FVector(Center.X + World.X, Center.Y + World.Y, Z));
		}
	}
}

bool AUnitCharacter::IsPathClear(const FVector& From, const FVector& To, const FVector& Goal, float Accept) const
{
	const float BuildingPathClearance = HoldTheLineTerrain::BuildingPathClearance(Stats.CapsuleRadius);
	const float TownPathClearance = HoldTheLineTerrain::TownPathClearance(Stats.CapsuleRadius);
	const float TownCoreClearance = HoldTheLineTerrain::TownBlockClearance(Stats.CapsuleRadius);
	const FVector2D Start(From.X, From.Y);
	const FVector2D End(To.X, To.Y);
	if (const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		for (ABuildingActor* Building : GS->GetBuildings())
		{
			if (!IsValid(Building) || !Building->BlocksUnitMovement() || IsGoalBuilding(Building, Goal, Accept))
			{
				continue;
			}

			if (PathHitsOrientedObstacle(Start, End, Building->GetActorLocation(), Building->GetFootprintExtent(), Building->GetActorRotation().Yaw, BuildingPathClearance, HoldTheLineTerrain::BuildingBlockClearance(Stats.CapsuleRadius)))
			{
				return false;
			}
		}
	}

	TArray<FVector> TownCenters;
	TArray<FVector> TownExtents;
	TArray<float> TownYaws;
	HoldTheLineTerrain::GetTownObstacles(GetWorld(), TownCenters, TownExtents, TownYaws);
	for (int32 i = 0; i < TownCenters.Num(); ++i)
	{
		const float Yaw = TownYaws.IsValidIndex(i) ? TownYaws[i] : 0.f;
		if (PathHitsOrientedObstacle(Start, End, TownCenters[i], TownExtents[i], Yaw, TownPathClearance, TownCoreClearance))
		{
			return false;
		}
	}
	return true;
}

bool AUnitCharacter::OverlapsBlockingBuilding(const FVector& Location, const FVector& Goal, float Accept) const
{
	const float BuildingClearance = HoldTheLineTerrain::BuildingBlockClearance(Stats.CapsuleRadius);
	const float TownClearance = HoldTheLineTerrain::TownBlockClearance(Stats.CapsuleRadius);
	if (const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		for (ABuildingActor* Building : GS->GetBuildings())
		{
			if (!IsValid(Building) || !Building->BlocksUnitMovement() || IsGoalBuilding(Building, Goal, Accept))
			{
				continue;
			}

			if (UnitOverlapsOrientedBox2D(Location, Building->GetActorLocation(), Building->GetFootprintExtent(), Building->GetActorRotation().Yaw, BuildingClearance))
			{
				return true;
			}
		}
	}

	TArray<FVector> TownCenters;
	TArray<FVector> TownExtents;
	TArray<float> TownYaws;
	HoldTheLineTerrain::GetTownObstacles(GetWorld(), TownCenters, TownExtents, TownYaws);
	for (int32 i = 0; i < TownCenters.Num(); ++i)
	{
		const float Yaw = TownYaws.IsValidIndex(i) ? TownYaws[i] : 0.f;
		if (UnitOverlapsOrientedBox2D(Location, TownCenters[i], TownExtents[i], Yaw, TownClearance))
		{
			return true;
		}
	}
	return false;
}

FVector AUnitCharacter::ChooseSteerPoint(const FVector& Goal, float Accept) const
{
	const FVector From = GetActorLocation();
	if (OverlapsBlockingBuilding(From, Goal, Accept) || OverlapsTownObstacle(GetWorld(), From, HoldTheLineTerrain::TownBlockClearance(Stats.CapsuleRadius)))
	{
		return HoldTheLineTerrain::PushOutOfMovementObstacles(
			GetWorld(),
			From,
			HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius),
			HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
	}
	if (IsPathClear(From, Goal, Goal, Accept))
	{
		return Goal;
	}

	const float BuildingCornerPad = HoldTheLineTerrain::BuildingCornerPad(Stats.CapsuleRadius) + (DetourHold > 0.f ? 24.f : 0.f);
	const float TownCornerPad = HoldTheLineTerrain::TownCornerPad(Stats.CapsuleRadius) + (DetourHold > 0.f ? 18.f : 0.f);
	const float SearchRadius = 980.f;
	TArray<FVector> Candidates;
	Candidates.Reserve(64);

	if (const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		for (ABuildingActor* Building : GS->GetBuildings())
		{
			if (!IsValid(Building) || !Building->BlocksUnitMovement() || IsGoalBuilding(Building, Goal, Accept))
			{
				continue;
			}

			const FVector BuildingCenter = Building->GetActorLocation();
			if (DistPointToSegment2D(BuildingCenter, From, Goal) > SearchRadius && FVector::Dist2D(From, BuildingCenter) > 720.f)
			{
				continue;
			}
			AddOrientedCorners(BuildingCenter, Building->GetFootprintExtent(), Building->GetActorRotation().Yaw, BuildingCornerPad, From.Z, Candidates);
		}
	}

	TArray<FVector> TownCenters;
	TArray<FVector> TownExtents;
	TArray<float> TownYaws;
	HoldTheLineTerrain::GetTownObstacles(GetWorld(), TownCenters, TownExtents, TownYaws);
	for (int32 i = 0; i < TownCenters.Num(); ++i)
	{
		if (DistPointToSegment2D(TownCenters[i], From, Goal) > SearchRadius && FVector::Dist2D(From, TownCenters[i]) > 720.f)
		{
			continue;
		}
		const float Yaw = TownYaws.IsValidIndex(i) ? TownYaws[i] : 0.f;
		AddOrientedCorners(TownCenters[i], TownExtents[i], Yaw, TownCornerPad, From.Z, Candidates);
	}

	TArray<FVector> TownSites;
	TArray<float> TownRadii;
	HoldTheLineTerrain::GetTownSites(TownSites, TownRadii);
	for (int32 i = 0; i < TownSites.Num(); ++i)
	{
		if (DistPointToSegment2D(TownSites[i], From, Goal) > SearchRadius + 200.f && FVector::Dist2D(From, TownSites[i]) > 900.f)
		{
			continue;
		}
		FVector Courtyard = TownSites[i];
		Courtyard.Z = From.Z;
		Candidates.Add(Courtyard);
		const float Ring = TownRadii.IsValidIndex(i) ? TownRadii[i] + 80.f : 900.f;
		Candidates.Add(FVector(TownSites[i].X + Ring, TownSites[i].Y, From.Z));
		Candidates.Add(FVector(TownSites[i].X - Ring, TownSites[i].Y, From.Z));
		Candidates.Add(FVector(TownSites[i].X, TownSites[i].Y + Ring, From.Z));
		Candidates.Add(FVector(TownSites[i].X, TownSites[i].Y - Ring, From.Z));
	}

	for (FVector& Candidate : Candidates)
	{
		Candidate = HoldTheLineTerrain::PushOutOfMovementObstacles(
			GetWorld(),
			Candidate,
			HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius),
			HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
		Candidate.Z = From.Z;
	}

	if (Candidates.Num() > 40)
	{
		Candidates.Sort([&From, &Goal](const FVector& A, const FVector& B)
		{
			const float ScoreA = DistPointToSegment2D(A, From, Goal) + FVector::Dist2D(From, A) * 0.15f;
			const float ScoreB = DistPointToSegment2D(B, From, Goal) + FVector::Dist2D(From, B) * 0.15f;
			return ScoreA < ScoreB;
		});
		Candidates.SetNum(40);
	}

	TArray<FVector> Nodes;
	Nodes.Add(From);
	for (const FVector& Candidate : Candidates)
	{
		if (OverlapsBlockingBuilding(Candidate, Goal, Accept))
		{
			continue;
		}
		bool bDuplicate = false;
		for (const FVector& Existing : Nodes)
		{
			if (FVector::Dist2D(Existing, Candidate) < 36.f)
			{
				bDuplicate = true;
				break;
			}
		}
		if (!bDuplicate)
		{
			Nodes.Add(Candidate);
		}
	}
	Nodes.Add(Goal);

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
			if (!IsPathClear(Nodes[BestIndex], Nodes[Next], Goal, Accept))
			{
				continue;
			}

			float StepCost = Cost[BestIndex] + FVector::Dist2D(Nodes[BestIndex], Nodes[Next]);
			if (DetourHold > 0.f)
			{
				const FVector Side(-((Goal - From).GetSafeNormal2D().Y), (Goal - From).GetSafeNormal2D().X, 0.f);
				StepCost -= FVector::DotProduct((Nodes[Next] - From).GetSafeNormal2D(), Side) * float(DetourSign) * 40.f;
			}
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

	FVector BestStep = Goal;
	float BestScore = TNumericLimits<float>::Max();
	bool bFoundStep = false;
	for (int32 i = 1; i < NodeCount - 1; ++i)
	{
		if (!IsPathClear(From, Nodes[i], Goal, Accept))
		{
			continue;
		}
		const float Score = FVector::Dist2D(From, Nodes[i]) + FVector::Dist2D(Nodes[i], Goal);
		if (FVector::Dist2D(From, Nodes[i]) < 80.f && !IsPathClear(Nodes[i], Goal, Goal, Accept))
		{
			continue;
		}
		if (!bFoundStep || Score < BestScore)
		{
			BestStep = Nodes[i];
			BestScore = Score;
			bFoundStep = true;
		}
	}
	if (bFoundStep)
	{
		return BestStep;
	}

	const FVector Forward = (Goal - From).GetSafeNormal2D();
	const FVector Side(-Forward.Y, Forward.X, 0.f);
	const FVector Slide = HoldTheLineTerrain::PushOutOfMovementObstacles(
		GetWorld(),
		From + Side * float(DetourSign) * 120.f + Forward * 40.f,
		HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius),
		HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
	return Slide;
}

void AUnitCharacter::MoveToward(const FVector& SteerTarget, const FVector& Goal, float Accept, float DeltaSeconds)
{
	FVector Next = GetActorLocation();
	if (OverlapsBlockingBuilding(Next, Goal, Accept))
	{
		Next = HoldTheLineTerrain::PushOutOfMovementObstacles(
			GetWorld(),
			Next,
			HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius),
			HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
		Next.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Next.X, Next.Y) + Stats.CapsuleHalfHeight;
		SetActorLocation(Next, false);
	}

	const FVector Dest(SteerTarget.X, SteerTarget.Y, Next.Z);
	Next = FMath::VInterpConstantTo(Next, Dest, DeltaSeconds, Stats.MoveSpeed);
	Next.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Next.X, Next.Y) + Stats.CapsuleHalfHeight;

	if (OverlapsBlockingBuilding(Next, Goal, Accept))
	{
		const FVector Origin = GetActorLocation();
		FVector Forward = (Dest - Origin).GetSafeNormal2D();
		if (Forward.IsNearlyZero())
		{
			Forward = (Goal - Origin).GetSafeNormal2D();
		}
		const FVector Side(-Forward.Y, Forward.X, 0.f);
		const float Step = Stats.MoveSpeed * DeltaSeconds;
		const FVector Candidates[6] = {
			Origin + Side * Step,
			Origin - Side * Step,
			Origin + (Side + Forward * 0.45f).GetSafeNormal2D() * Step,
			Origin + (-Side + Forward * 0.45f).GetSafeNormal2D() * Step,
			Origin + (Side - Forward * 0.2f).GetSafeNormal2D() * Step,
			Origin + (-Side - Forward * 0.2f).GetSafeNormal2D() * Step
		};

		bool bFoundSlide = false;
		float BestSlideScore = TNumericLimits<float>::Max();
		FVector BestSlide = Origin;
		for (const FVector& Candidate : Candidates)
		{
			FVector Slide = Candidate;
			Slide.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Slide.X, Slide.Y) + Stats.CapsuleHalfHeight;
			if (OverlapsBlockingBuilding(Slide, Goal, Accept))
			{
				continue;
			}

			const float Score = FVector::Dist2D(Slide, Dest) + FVector::Dist2D(Slide, Goal) * 0.15f;
			if (!bFoundSlide || Score < BestSlideScore)
			{
				BestSlide = Slide;
				BestSlideScore = Score;
				bFoundSlide = true;
			}
		}

		if (bFoundSlide)
		{
			Next = BestSlide;
		}
		else
		{
			Next = HoldTheLineTerrain::PushOutOfMovementObstacles(
				GetWorld(),
				Origin,
				HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius),
				HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
			Next.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Next.X, Next.Y) + Stats.CapsuleHalfHeight;
		}
	}

	SetActorLocation(Next, false);
	const FVector Dir = (Dest - GetActorLocation()).GetSafeNormal2D();
	if (!Dir.IsNearlyZero())
	{
		SetActorRotation(Dir.Rotation());
	}
}

void AUnitCharacter::UpdateStuckRecovery(const FVector& Goal, float DeltaSeconds)
{
	if (DetourHold > 0.f)
	{
		DetourHold = FMath::Max(0.f, DetourHold - DeltaSeconds);
	}

	const float GoalDistance = FVector::Dist2D(GetActorLocation(), Goal);
	if (bHasLastStuckGoal && FVector::Dist2D(Goal, LastStuckGoal) > 14.f)
	{
		// A retreating target or moving formation slot is not a stuck path.
		StuckTimer = 0.f;
		LastGoalDistance = GoalDistance;
		LastStuckGoal = Goal;
		return;
	}
	LastStuckGoal = Goal;
	bHasLastStuckGoal = true;

	if (LastGoalDistance < 0.f || GoalDistance + 18.f < LastGoalDistance)
	{
		StuckTimer = 0.f;
		LastGoalDistance = GoalDistance;
		return;
	}

	StuckTimer += DeltaSeconds;
	LastGoalDistance = FMath::Min(LastGoalDistance, GoalDistance);
	if (StuckTimer >= 0.85f)
	{
		DetourSign = -DetourSign;
		DetourHold = 1.6f;
		StuckTimer = 0.f;
		FVector Freed = HoldTheLineTerrain::PushOutOfMovementObstacles(
			GetWorld(),
			GetActorLocation(),
			HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius),
			HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
		Freed.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Freed.X, Freed.Y) + Stats.CapsuleHalfHeight;
		SetActorLocation(Freed, false);
	}
}

void AUnitCharacter::SeparateFromNearbyUnits()
{
	if (bDead)
	{
		return;
	}

	const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	const float MinDist = bInLineFormation ? 98.f : 86.f;
	FVector Push = FVector::ZeroVector;
	for (AUnitCharacter* Other : GS->GetUnits())
	{
		if (!IsValid(Other) || Other == this || Other->IsDead() || Other->IsDowned())
		{
			continue;
		}
		if (bInLineFormation && (!Other->IsInLineFormation() || Other->GetFormationId() != FormationId))
		{
			continue;
		}

		FVector Delta = GetActorLocation() - Other->GetActorLocation();
		Delta.Z = 0.f;
		const float Dist = Delta.Size();
		if (Dist < 1.f)
		{
			Push += GetActorRightVector().GetSafeNormal2D() * 12.f;
			continue;
		}
		if (Dist < MinDist)
		{
			Push += (Delta / Dist) * ((MinDist - Dist) * 0.45f);
		}
	}

	if (Push.IsNearlyZero())
	{
		return;
	}

	FVector Next = GetActorLocation() + Push.GetClampedToMaxSize(bInLineFormation ? 16.f : 12.f);
	if (OverlapsBlockingBuilding(Next, FormationSlot, 22.f))
	{
		const FVector Away = Push.GetSafeNormal2D();
		const FVector Side(-Away.Y, Away.X, 0.f);
		const FVector SlideA = GetActorLocation() + Side * 14.f;
		const FVector SlideB = GetActorLocation() - Side * 14.f;
		if (!OverlapsBlockingBuilding(SlideA, FormationSlot, 22.f))
		{
			Next = SlideA;
		}
		else if (!OverlapsBlockingBuilding(SlideB, FormationSlot, 22.f))
		{
			Next = SlideB;
		}
		else
		{
			return;
		}
	}
	Next.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Next.X, Next.Y) + Stats.CapsuleHalfHeight;
	SetActorLocation(Next, false);
}

UAnimSequence* AUnitCharacter::LoadUnitAnim(const TCHAR* Path) const
{
	return Path ? LoadObject<UAnimSequence>(nullptr, Path) : nullptr;
}

void AUnitCharacter::PlayLoopingAnimation(USkeletalMeshComponent* MeshComp, UAnimSequence* Anim, FString& CurrentPath, const TCHAR* Path)
{
	if (!MeshComp || !Anim || !Path)
	{
		return;
	}
	if (CurrentPath == Path && !MeshComp->bPauseAnims)
	{
		return;
	}

	MeshComp->bPauseAnims = false;
	MeshComp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	MeshComp->PlayAnimation(Anim, true);
	CurrentPath = Path;
}

const TCHAR* AUnitCharacter::GetIdleAnimPath() const
{
	const bool bContinental = Faction == EFaction::Continental;
	if (UnitType == EUnitType::Worker || UnitType == EUnitType::Medic)
	{
		return bContinental
			? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Idle.A_ContinentalMilitiaman_Idle")
			: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Idle.A_BritishCampFollower_Idle");
	}
	if (UnitType == EUnitType::Cavalry)
	{
		return TEXT("/Game/HoldTheLine/Units/CavalryHorse/A_CavalryHorse_Idle.A_CavalryHorse_Idle");
	}
	return bContinental
		? TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Idle.A_ContinentalRegular_Idle")
		: TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Idle.A_BritishLineInfantry_Idle");
}

const TCHAR* AUnitCharacter::GetWalkAnimPath() const
{
	const bool bContinental = Faction == EFaction::Continental;
	if (UnitType == EUnitType::Worker || UnitType == EUnitType::Medic)
	{
		if (UnitType == EUnitType::Medic)
		{
			if (bCarryingCasualty)
			{
				return bContinental
					? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Carry.A_ContinentalMilitiaman_Carry")
					: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Carry.A_BritishCampFollower_Carry");
			}
			return bContinental
				? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Walk.A_ContinentalMilitiaman_Walk")
				: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Walk.A_BritishCampFollower_Walk");
		}
		if (CarriedAmount > 0)
		{
			return bContinental
				? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Carry.A_ContinentalMilitiaman_Carry")
				: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Carry.A_BritishCampFollower_Carry");
		}
		return bContinental
			? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Walk.A_ContinentalMilitiaman_Walk")
			: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Walk.A_BritishCampFollower_Walk");
	}
	if (UnitType == EUnitType::Cavalry)
	{
		return TEXT("/Game/HoldTheLine/Units/CavalryHorse/A_CavalryHorse_Canter.A_CavalryHorse_Canter");
	}
	return bContinental
		? TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Walk.A_ContinentalRegular_Walk")
		: TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Walk.A_BritishLineInfantry_Walk");
}

const TCHAR* AUnitCharacter::GetWorkAnimPath() const
{
	if (UnitType != EUnitType::Worker)
	{
		return nullptr;
	}

	const bool bContinental = Faction == EFaction::Continental;
	EResourceType WorkType = CarriedType;
	if (CurrentOrder == EUnitOrder::Gather)
	{
		if (AResourceNode* Node = GatherTarget.Get())
		{
			WorkType = Node->GetResourceType();
		}
	}
	else if (CurrentOrder == EUnitOrder::Work)
	{
		if (ABuildingActor* Site = WorkTarget.Get())
		{
			if (Site->GetBuildingType() == EBuildingType::Farm)
			{
				WorkType = EResourceType::Food;
			}
			else if (Site->GetBuildingType() == EBuildingType::PowderMill)
			{
				WorkType = EResourceType::Powder;
			}
			else
			{
				WorkType = EResourceType::Timber;
			}
		}
	}
	else if (CurrentOrder != EUnitOrder::Build)
	{
		return nullptr;
	}

	if (CurrentOrder == EUnitOrder::Build || WorkType == EResourceType::Timber)
	{
		return bContinental
			? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Chop.A_ContinentalMilitiaman_Chop")
			: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Chop.A_BritishCampFollower_Chop");
	}
	if (WorkType == EResourceType::Food)
	{
		return bContinental
			? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Farm.A_ContinentalMilitiaman_Farm")
			: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Farm.A_BritishCampFollower_Farm");
	}
	return bContinental
		? TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Collect.A_ContinentalMilitiaman_Collect")
		: TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Collect.A_BritishCampFollower_Collect");
}

void AUnitCharacter::ApplyCavalryRider()
{
	if (!RiderMesh || UnitType != EUnitType::Cavalry)
	{
		return;
	}

	const TCHAR* RiderPath = Faction == EFaction::Continental
		? TEXT("/Game/HoldTheLine/Units/ContinentalLightDragoon/SK_ContinentalLightDragoon.SK_ContinentalLightDragoon")
		: TEXT("/Game/HoldTheLine/Units/BritishDragoon/SK_BritishDragoon.SK_BritishDragoon");
	USkeletalMesh* RiderAsset = LoadObject<USkeletalMesh>(nullptr, RiderPath);
	if (!RiderAsset)
	{
		RiderMesh->SetHiddenInGame(true);
		return;
	}

	RiderMesh->SetSkeletalMeshAsset(RiderAsset);
	RiderMesh->SetHiddenInGame(false);
	RiderMesh->SetVisibility(true, true);
	RiderMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RiderMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	RiderMesh->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	RiderMesh->SetRelativeLocation(FVector(-6.f, 0.f, 8.f));
	RiderMesh->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
	RiderMesh->SetRelativeScale3D(FVector(0.92f));
	RiderMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform);

	const TCHAR* SitPath = Faction == EFaction::Continental
		? TEXT("/Game/HoldTheLine/Units/ContinentalLightDragoon/A_ContinentalLightDragoon_Sit.A_ContinentalLightDragoon_Sit")
		: TEXT("/Game/HoldTheLine/Units/BritishDragoon/A_BritishDragoon_Sit.A_BritishDragoon_Sit");
	if (UAnimSequence* SitAnim = LoadUnitAnim(SitPath))
	{
		PlayLoopingAnimation(RiderMesh, SitAnim, CurrentRiderAnimPath, SitPath);
	}
}

void AUnitCharacter::UpdateWalkAnimation(bool bMoving)
{
	if (!bUsingImportedMesh || !GetMesh() || CombatAnim != ECombatAnim::None)
	{
		return;
	}

	const TCHAR* AnimPath = nullptr;
	if (bMoving)
	{
		AnimPath = GetWalkAnimPath();
	}
	else if (const TCHAR* WorkPath = GetWorkAnimPath())
	{
		AnimPath = WorkPath;
	}
	else
	{
		AnimPath = GetIdleAnimPath();
	}

	UAnimSequence* Anim = LoadUnitAnim(AnimPath);
	if (!Anim && !bMoving)
	{
		AnimPath = GetIdleAnimPath();
		Anim = LoadUnitAnim(AnimPath);
	}
	if (!Anim && bMoving)
	{
		AnimPath = GetWalkAnimPath();
		Anim = LoadUnitAnim(AnimPath);
	}
	if (!Anim)
	{
		return;
	}

	PlayLoopingAnimation(GetMesh(), Anim, CurrentLoopAnimPath, AnimPath);
	bWalkAnimationPlaying = bMoving;

	if (UnitType == EUnitType::Cavalry && RiderMesh && !RiderMesh->bHiddenInGame)
	{
		const TCHAR* SitPath = Faction == EFaction::Continental
			? TEXT("/Game/HoldTheLine/Units/ContinentalLightDragoon/A_ContinentalLightDragoon_Sit.A_ContinentalLightDragoon_Sit")
			: TEXT("/Game/HoldTheLine/Units/BritishDragoon/A_BritishDragoon_Sit.A_BritishDragoon_Sit");
		if (UAnimSequence* SitAnim = LoadUnitAnim(SitPath))
		{
			PlayLoopingAnimation(RiderMesh, SitAnim, CurrentRiderAnimPath, SitPath);
		}
	}
}

UAnimSequence* AUnitCharacter::LoadCombatAnim(const TCHAR* ContinentalPath, const TCHAR* BritishPath) const
{
	const TCHAR* AnimPath = Faction == EFaction::Continental ? ContinentalPath : BritishPath;
	return AnimPath ? LoadObject<UAnimSequence>(nullptr, AnimPath) : nullptr;
}

void AUnitCharacter::PlayUnitAnimation(UAnimSequence* Anim, bool bLoop, float PlayRate, float StartTime)
{
	if (!Anim || !GetMesh())
	{
		return;
	}

	GetMesh()->bPauseAnims = false;
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	GetMesh()->PlayAnimation(Anim, bLoop);
	GetMesh()->SetPlayRate(PlayRate);
	if (StartTime > 0.f)
	{
		GetMesh()->SetPosition(StartTime, false);
	}
	CombatClipLength = FMath::Max(0.f, Anim->GetPlayLength() - StartTime);
	bWalkAnimationPlaying = false;
	CurrentLoopAnimPath.Reset();
}

void AUnitCharacter::FaceActor(const AActor* Target)
{
	if (!Target)
	{
		return;
	}

	const FVector Dir = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (!Dir.IsNearlyZero())
	{
		SetActorRotation(Dir.Rotation());
	}
}

float AUnitCharacter::GetReloadDuration(float MinimumReload) const
{
	float Reload = FMath::Max(Stats.ReloadTime, MinimumReload);
	Reload *= FMath::Lerp(1.55f, 1.f, Morale / 100.f);
	if (Sickness >= 100.f)
	{
		Reload *= 1.75f;
	}
	return Reload;
}

bool AUnitCharacter::IsTreatyBlockingCombat() const
{
	const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	return GS && GS->IsTreatyActive();
}

bool AUnitCharacter::TryBeginMusketShot(AActor* Target)
{
	if (!Target || bDead || bRouting || IsNonCombatSupport() || ReloadRemaining > 0.f || CombatAnim == ECombatAnim::DrawShoot || CombatAnim == ECombatAnim::Reload || IsTreatyBlockingCombat())
	{
		return false;
	}

	PendingShotTarget = Target;
	bShotResolved = false;
	FaceActor(Target);

	if (UnitType == EUnitType::Artillery)
	{
		CombatAnim = ECombatAnim::DrawShoot;
		CombatAnimTime = 0.f;
		CombatFireTime = 0.55f;
		CombatClipLength = 1.7f;
		ReloadRemaining = GetReloadDuration(1.7f);
		return true;
	}

	if (!bUsingImportedMesh || UnitType == EUnitType::Cavalry)
	{
		FinishMusketShot();
		ReloadRemaining = GetReloadDuration();
		return true;
	}

	UAnimSequence* DrawShoot = nullptr;
	UAnimSequence* AimAnim = nullptr;
	if (UnitType == EUnitType::Worker)
	{
		DrawShoot = LoadCombatAnim(
			TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_DrawShoot.A_ContinentalMilitiaman_DrawShoot"),
			TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_DrawShoot.A_BritishCampFollower_DrawShoot"));
		AimAnim = LoadCombatAnim(
			TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Aim.A_ContinentalMilitiaman_Aim"),
			TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Aim.A_BritishCampFollower_Aim"));
	}
	else
	{
		DrawShoot = LoadCombatAnim(
			TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_DrawShoot.A_ContinentalRegular_DrawShoot"),
			TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_DrawShoot.A_BritishLineInfantry_DrawShoot"));
		AimAnim = LoadCombatAnim(
			TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Aim.A_ContinentalRegular_Aim"),
			TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Aim.A_BritishLineInfantry_Aim"));
	}

	if (!DrawShoot)
	{
		FinishMusketShot();
		ReloadRemaining = GetReloadDuration();
		return true;
	}

	CombatAnimTime = 0.f;
	if (!bMusketDrawn)
	{
		CombatAnim = ECombatAnim::DrawShoot;
		CombatFireTime = (DrawShoot->GetPlayLength() * 0.62f) / 1.85f;
		PlayUnitAnimation(DrawShoot, false, 1.85f);
		ReloadRemaining = GetReloadDuration(DrawShoot->GetPlayLength() / 1.85f);
	}
	else
	{
		CombatAnim = ECombatAnim::DrawShoot;
		const float StartTime = DrawShoot->GetPlayLength() * 0.48f;
		CombatFireTime = (DrawShoot->GetPlayLength() * 0.18f) / 1.7f;
		PlayUnitAnimation(DrawShoot, false, 1.7f, StartTime);
		ReloadRemaining = GetReloadDuration((DrawShoot->GetPlayLength() - StartTime) / 1.7f);
		if (AimAnim)
		{
			// Keep the aim clip loaded so the hold pose is ready after the shot.
		}
	}
	return true;
}

void AUnitCharacter::UpdateCombatAnimation(float DeltaSeconds)
{
	if (CombatAnim == ECombatAnim::None)
	{
		return;
	}

	CombatAnimTime += DeltaSeconds;
	if (AActor* Target = PendingShotTarget.Get())
	{
		FaceActor(Target);
	}

	if (UnitType == EUnitType::Artillery)
	{
		if (!bShotResolved && CombatAnimTime >= CombatFireTime)
		{
			FinishMusketShot();
			CombatAnim = ECombatAnim::Reload;
		}
		if (CombatAnimTime >= CombatClipLength)
		{
			CombatAnim = ECombatAnim::None;
		}
		return;
	}

	if (!GetMesh())
	{
		return;
	}

	if (CombatAnim == ECombatAnim::DrawShoot && !bShotResolved && CombatAnimTime >= CombatFireTime)
	{
		FinishMusketShot();
	}

	UAnimSingleNodeInstance* SingleNode = GetMesh()->GetSingleNodeInstance();
	UAnimSequence* Current = SingleNode ? Cast<UAnimSequence>(SingleNode->GetAnimationAsset()) : nullptr;
	const float PlayRate = FMath::Max(SingleNode ? SingleNode->GetPlayRate() : GetMesh()->GetPlayRate(), 0.1f);
	const float ClipLength = Current ? Current->GetPlayLength() : CombatClipLength;
	const bool bClipDone = Current && !GetMesh()->bPauseAnims && SingleNode && !SingleNode->IsPlaying();
	const bool bTimedOut = ClipLength > 0.f && CombatAnimTime >= (ClipLength / PlayRate) + 0.05f;
	const bool bMissingClip = !Current && CombatAnimTime >= 0.4f;
	if (!bClipDone && !bTimedOut && !bMissingClip && CombatAnim != ECombatAnim::Aim)
	{
		return;
	}

	if (CombatAnim == ECombatAnim::DrawShoot)
	{
		if (!bShotResolved)
		{
			FinishMusketShot();
		}
		bMusketDrawn = true;

		UAnimSequence* ReloadAnim = nullptr;
		if (UnitType == EUnitType::Worker)
		{
			ReloadAnim = LoadCombatAnim(
				TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Reload.A_ContinentalMilitiaman_Reload"),
				TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Reload.A_BritishCampFollower_Reload"));
		}
		else
		{
			ReloadAnim = LoadCombatAnim(
				TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Reload.A_ContinentalRegular_Reload"),
				TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Reload.A_BritishLineInfantry_Reload"));
		}

		if (ReloadAnim)
		{
			CombatAnim = ECombatAnim::Reload;
			CombatAnimTime = 0.f;
			PlayUnitAnimation(ReloadAnim, false, 1.45f);
			return;
		}
	}

	if (CombatAnim == ECombatAnim::Reload || CombatAnim == ECombatAnim::DrawShoot)
	{
		UAnimSequence* AimAnim = nullptr;
		if (UnitType == EUnitType::Worker)
		{
			AimAnim = LoadCombatAnim(
				TEXT("/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Aim.A_ContinentalMilitiaman_Aim"),
				TEXT("/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Aim.A_BritishCampFollower_Aim"));
		}
		else
		{
			AimAnim = LoadCombatAnim(
				TEXT("/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Aim.A_ContinentalRegular_Aim"),
				TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Aim.A_BritishLineInfantry_Aim"));
		}

		if (AimAnim)
		{
			CombatAnim = ECombatAnim::Aim;
			CombatAnimTime = 0.f;
			PlayUnitAnimation(AimAnim, false, 1.f);
			GetMesh()->SetPosition(0.02f, false);
			GetMesh()->bPauseAnims = true;
			return;
		}
	}

	if (CombatAnim != ECombatAnim::Aim)
	{
		CombatAnim = ECombatAnim::None;
	}
}

float AUnitCharacter::GetHitChance(const AActor* Target) const
{
	float Chance = 0.66f;
	if (UnitType == EUnitType::Specialist)
	{
		Chance = Faction == EFaction::Continental ? 0.80f : 0.70f;
	}
	else if (UnitType == EUnitType::Artillery)
	{
		Chance = 0.50f;
	}
	else if (UnitType == EUnitType::Worker)
	{
		Chance = 0.56f;
	}
	else if (UnitType == EUnitType::Cavalry)
	{
		Chance = 0.60f;
	}

	if (Target)
	{
		const float RangeT = FMath::Clamp(FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) / FMath::Max(Stats.AttackRange, 1.f), 0.f, 1.f);
		Chance *= FMath::Lerp(1.f, UnitType == EUnitType::Artillery ? 0.58f : 0.64f, RangeT);
	}
	Chance *= FMath::Lerp(0.55f, 1.f, Morale / 100.f);
	if (Sickness >= 35.f)
	{
		Chance *= 0.82f;
	}
	return FMath::Clamp(Chance, 0.16f, 0.90f);
}

FVector AUnitCharacter::ComputeMissImpact(const AActor* Target) const
{
	UWorld* World = GetWorld();
	if (!World || !Target)
	{
		return Target ? Target->GetActorLocation() : GetActorLocation();
	}

	const bool bCannon = UnitType == EUnitType::Artillery;
	const FVector TargetLoc = Target->GetActorLocation();
	const FVector Away = (TargetLoc - GetActorLocation()).GetSafeNormal2D();
	const FVector Side(-Away.Y, Away.X, 0.f);
	const float SideSign = FMath::RandBool() ? 1.f : -1.f;
	FVector Impact = TargetLoc
		+ Side * SideSign * FMath::FRandRange(bCannon ? 90.f : 55.f, bCannon ? 170.f : 110.f)
		+ Away * FMath::FRandRange(bCannon ? -40.f : -25.f, bCannon ? 70.f : 40.f);
	return HoldTheLineTerrain::SnapToGround(World, Impact, bCannon ? 6.f : 10.f);
}

void AUnitCharacter::SpawnMissImpact(const AActor* Target)
{
	UWorld* World = GetWorld();
	if (!World || !Target)
	{
		return;
	}

	const bool bCannon = UnitType == EUnitType::Artillery;
	const FVector Impact = ComputeMissImpact(Target);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const int32 PuffCount = bCannon ? 7 : 4;
	for (int32 i = 0; i < PuffCount; ++i)
	{
		if (!AMusketSmokeActor::CanSpawnPuff())
		{
			break;
		}
		const FVector Offset = FVector(FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(6.f, 20.f));
		AMusketSmokeActor* Puff = World->SpawnActor<AMusketSmokeActor>(Impact + Offset, FRotator::ZeroRotator, Params);
		if (Puff)
		{
			const FVector Velocity = FVector(FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(22.f, 48.f));
			if (bCannon)
			{
				Puff->InitPuff(Velocity, FMath::FRandRange(0.42f, 0.68f), FMath::FRandRange(1.8f, 2.6f), 3.4f);
			}
			else
			{
				Puff->InitPuff(Velocity, FMath::FRandRange(0.20f, 0.34f), FMath::FRandRange(1.35f, 1.9f), 2.8f);
			}
		}
	}

	if (bCannon)
	{
		UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Hit, Impact, 0.82f);
	}

	if (bCannon && HasAuthority())
	{
		const float Radius = FMath::FRandRange(70.f, 105.f);
		ACannonCraterActor* Crater = World->SpawnActor<ACannonCraterActor>(Impact, FRotator::ZeroRotator, Params);
		if (Crater)
		{
			Crater->InitCrater(Radius);
		}
		if (AHoldTheLineGameState* GS = World->GetGameState<AHoldTheLineGameState>())
		{
			GS->NotifyCannonCrater(Impact, Radius);
		}
	}
}

void AUnitCharacter::PlayShotVisuals(AActor* Target, bool bHit, const FVector& Impact)
{
	SpawnMuzzleSmoke();
	UHoldTheLineAudio::PlayCue(this, UnitType == EUnitType::Artillery ? EHoldTheLineSound::CannonFire : EHoldTheLineSound::MusketFire, GetMuzzleLocation(), FMath::FRandRange(0.94f, 1.06f));
	if (!bHit && Target)
	{
		UWorld* World = GetWorld();
		if (!World)
		{
			return;
		}
		const bool bCannon = UnitType == EUnitType::Artillery;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const int32 PuffCount = bCannon ? 7 : 4;
		for (int32 i = 0; i < PuffCount; ++i)
		{
			if (!AMusketSmokeActor::CanSpawnPuff())
			{
				break;
			}
			const FVector Offset = FVector(FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(6.f, 20.f));
			AMusketSmokeActor* Puff = World->SpawnActor<AMusketSmokeActor>(Impact + Offset, FRotator::ZeroRotator, Params);
			if (Puff)
			{
				const FVector Velocity = FVector(FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(22.f, 48.f));
				if (bCannon)
				{
					Puff->InitPuff(Velocity, FMath::FRandRange(0.42f, 0.68f), FMath::FRandRange(1.8f, 2.6f), 3.4f);
				}
				else
				{
					Puff->InitPuff(Velocity, FMath::FRandRange(0.20f, 0.34f), FMath::FRandRange(1.35f, 1.9f), 2.8f);
				}
			}
		}
		if (bCannon)
		{
			UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Hit, Impact, 0.82f);
		}
	}
}

void AUnitCharacter::MulticastPlayShot_Implementation(AActor* Target, bool bHit, FVector_NetQuantize Impact)
{
	if (HasAuthority())
	{
		PlayShotVisuals(Target, bHit, Impact);
		return;
	}

	PendingShotTarget = Target;
	if (Target)
	{
		FaceActor(Target);
	}
	if (CombatAnim == ECombatAnim::None)
	{
		TryBeginMusketShot(Target);
	}
	PlayShotVisuals(Target, bHit, Impact);
	bShotResolved = true;
}

void AUnitCharacter::FinishMusketShot()
{
	if (bShotResolved)
	{
		return;
	}
	bShotResolved = true;
	if (!HasAuthority())
	{
		return;
	}

	AActor* Target = PendingShotTarget.Get();
	bool bHit = false;
	FVector Impact = Target ? Target->GetActorLocation() : GetActorLocation();
	if (Target && !IsTreatyBlockingCombat())
	{
		if (FMath::FRand() > GetHitChance(Target))
		{
			Impact = ComputeMissImpact(Target);
			if (UnitType == EUnitType::Artillery)
			{
				UWorld* World = GetWorld();
				if (World)
				{
					FActorSpawnParameters Params;
					Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
					const float Radius = FMath::FRandRange(70.f, 105.f);
					ACannonCraterActor* Crater = World->SpawnActor<ACannonCraterActor>(Impact, FRotator::ZeroRotator, Params);
					if (Crater)
					{
						Crater->InitCrater(Radius);
					}
					if (AHoldTheLineGameState* GS = World->GetGameState<AHoldTheLineGameState>())
					{
						GS->NotifyCannonCrater(Impact, Radius);
					}
				}
			}
		}
		else
		{
			bHit = true;
			const float Damage = Stats.AttackDamage;
			if (AUnitCharacter* TargetUnit = Cast<AUnitCharacter>(Target))
			{
				if (!TargetUnit->IsDead())
				{
					TargetUnit->ApplyDamageAmount(Damage);
				}
			}
			else if (ABuildingActor* TargetBuilding = Cast<ABuildingActor>(Target))
			{
				if (!TargetBuilding->IsDestroyed())
				{
					TargetBuilding->ApplyDamageAmount(Damage);
				}
			}
		}
	}

	MulticastPlayShot(Target, bHit, Impact);
}

void AUnitCharacter::SetupMusket()
{
	if (!MusketMesh || !GetMesh() || !bUsingImportedMesh)
	{
		return;
	}

	const bool bContinental = Faction == EFaction::Continental;
	const TCHAR* MeshPath = nullptr;
	const TCHAR* MaterialPath = nullptr;
	const TCHAR* MaskedBodyPath = nullptr;
	if (UnitType == EUnitType::Worker)
	{
		MeshPath = TEXT("/Game/HoldTheLine/Units/Muskets/SM_WorkerMusket.SM_WorkerMusket");
		MaterialPath = TEXT("/Game/HoldTheLine/Units/Muskets/M_WorkerMusket.M_WorkerMusket");
	}
	else if (bContinental)
	{
		MeshPath = TEXT("/Game/HoldTheLine/Units/ContinentalRegular/SM_ContinentalRegular_Musket.SM_ContinentalRegular_Musket");
		MaterialPath = TEXT("/Game/HoldTheLine/Units/ContinentalRegular/M_ContinentalRegular_Musket.M_ContinentalRegular_Musket");
		MaskedBodyPath = TEXT("/Game/HoldTheLine/Units/ContinentalRegular/M_ContinentalRegular_Combat.M_ContinentalRegular_Combat");
	}
	else
	{
		MeshPath = TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/SM_BritishLineInfantry_Musket.SM_BritishLineInfantry_Musket");
		MaterialPath = TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/M_BritishLineInfantry_Musket.M_BritishLineInfantry_Musket");
		MaskedBodyPath = TEXT("/Game/HoldTheLine/Units/BritishLineInfantry/M_BritishLineInfantry_Combat.M_BritishLineInfantry_Combat");
	}

	if (MaskedBodyPath)
	{
		if (UMaterialInterface* MaskedBody = LoadObject<UMaterialInterface>(nullptr, MaskedBodyPath))
		{
			GetMesh()->SetMaterial(0, MaskedBody);
		}
	}

	UStaticMesh* LoadedMusket = MeshPath ? LoadObject<UStaticMesh>(nullptr, MeshPath) : nullptr;
	if (!LoadedMusket)
	{
		MusketMesh->SetHiddenInGame(true);
		return;
	}

	MusketMesh->SetStaticMesh(LoadedMusket);
	if (UMaterialInterface* MusketMaterial = LoadObject<UMaterialInterface>(nullptr, MaterialPath))
	{
		MusketMesh->SetMaterial(0, MusketMaterial);
	}
	MusketMesh->SetHiddenInGame(false);
	MusketMesh->SetVisibility(true, true);

	const FBox Bounds = LoadedMusket->GetBoundingBox();
	MusketLocalCenter = Bounds.GetCenter();
	const FVector Extent = Bounds.GetExtent();
	if (Extent.X >= Extent.Y && Extent.X >= Extent.Z)
	{
		MusketLocalBarrelAxis = FVector::ForwardVector;
		MusketHalfLength = Extent.X;
	}
	else if (Extent.Y >= Extent.X && Extent.Y >= Extent.Z)
	{
		MusketLocalBarrelAxis = FVector::RightVector;
		MusketHalfLength = Extent.Y;
	}
	else
	{
		MusketLocalBarrelAxis = FVector::UpVector;
		MusketHalfLength = Extent.Z;
	}

	// The barrel is the thinner end of the musket.
	const FVector PositiveEnd = MusketLocalCenter + MusketLocalBarrelAxis * MusketHalfLength;
	const FVector NegativeEnd = MusketLocalCenter - MusketLocalBarrelAxis * MusketHalfLength;
	if (UnitType != EUnitType::Worker && PositiveEnd.Z < NegativeEnd.Z)
	{
		// Extracted muskets sit on the back with the barrel high on +Z.
		MusketLocalBarrelAxis *= -1.f;
	}

	MusketSpineBone = GetMesh()->GetBoneIndex(TEXT("Spine02")) != INDEX_NONE ? TEXT("Spine02")
		: (GetMesh()->GetBoneIndex(TEXT("Spine01")) != INDEX_NONE ? TEXT("Spine01") : TEXT("Spine"));
	HolsterMusket();
}

void AUnitCharacter::HolsterMusket()
{
	if (!MusketMesh || !GetMesh())
	{
		return;
	}

	if (UnitType == EUnitType::Worker)
	{
		MusketHolsterRelative = FTransform(FRotator(0.f, 0.f, 55.f), FVector(-8.f, 0.f, 18.f));
	}
	else
	{
		// Extracted muskets are already in the soldier bind-pose space.
		MusketMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		MusketMesh->SetRelativeLocation(FVector::ZeroVector);
		MusketMesh->SetRelativeRotation(FRotator::ZeroRotator);
		MusketMesh->SetRelativeScale3D(FVector(1.f));
		const FTransform Spine = GetMesh()->GetSocketTransform(MusketSpineBone, RTS_World);
		MusketHolsterRelative = MusketMesh->GetComponentTransform().GetRelativeTransform(Spine);
	}

	MusketMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, MusketSpineBone);
	MusketMesh->SetRelativeTransform(MusketHolsterRelative);
	MusketDrawAlpha = 0.f;
}

FTransform AUnitCharacter::GetHolsteredMusketTransform() const
{
	if (!GetMesh())
	{
		return GetActorTransform();
	}

	return MusketHolsterRelative * GetMesh()->GetSocketTransform(MusketSpineBone, RTS_World);
}

FTransform AUnitCharacter::GetAimedMusketTransform() const
{
	const FVector Forward = GetActorForwardVector();
	const FVector Right = GetActorRightVector();
	FVector Grip = GetActorLocation() + Forward * 24.f + Right * 8.f + FVector(0.f, 0.f, 46.f);
	if (GetMesh() && GetMesh()->GetBoneIndex(TEXT("RightHand")) != INDEX_NONE)
	{
		const FVector RightHand = GetMesh()->GetSocketLocation(TEXT("RightHand"));
		Grip = FMath::Lerp(Grip, RightHand + Forward * 10.f, 0.35f);
	}

	const FVector LocalUp = FMath::Abs(MusketLocalBarrelAxis.Z) > 0.9f ? FVector::ForwardVector : FVector::UpVector;
	const FQuat AimRotation = FRotationMatrix::MakeFromXZ(Forward, FVector::UpVector).ToQuat()
		* FRotationMatrix::MakeFromXZ(MusketLocalBarrelAxis, LocalUp).ToQuat().Inverse();
	const FVector Location = Grip - AimRotation.RotateVector(MusketLocalCenter) - Forward * (MusketHalfLength * 0.18f);
	return FTransform(AimRotation, Location);
}

FVector AUnitCharacter::GetMuzzleLocation() const
{
	if (UnitType == EUnitType::Artillery)
	{
		return GetActorLocation() + GetActorForwardVector() * 145.f + FVector(0.f, 0.f, 42.f);
	}
	if (MusketMesh && !MusketMesh->bHiddenInGame)
	{
		const FTransform MusketTM = MusketMesh->GetComponentTransform();
		return MusketTM.TransformPosition(MusketLocalCenter + MusketLocalBarrelAxis * MusketHalfLength);
	}
	return GetActorLocation() + GetActorForwardVector() * 70.f + FVector(0.f, 0.f, 38.f);
}

void AUnitCharacter::UpdateMusketPose()
{
	if (!MusketMesh || MusketMesh->bHiddenInGame || !GetMesh())
	{
		return;
	}

	float TargetAlpha = 0.f;
	if (CombatAnim == ECombatAnim::DrawShoot && !bMusketDrawn)
	{
		const float DrawWindow = FMath::Max(0.18f, CombatFireTime * 0.55f);
		TargetAlpha = FMath::Clamp(CombatAnimTime / DrawWindow, 0.f, 1.f);
	}
	else if (bMusketDrawn || CombatAnim == ECombatAnim::Reload || CombatAnim == ECombatAnim::Aim || CombatAnim == ECombatAnim::DrawShoot)
	{
		TargetAlpha = 1.f;
	}

	MusketDrawAlpha = FMath::FInterpTo(MusketDrawAlpha, TargetAlpha, GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f, 10.f);
	if (MusketDrawAlpha <= 0.02f)
	{
		HolsterMusket();
		return;
	}

	const FTransform Holstered = GetHolsteredMusketTransform();
	const FTransform Aimed = GetAimedMusketTransform();
	FTransform Blended;
	Blended.Blend(Holstered, Aimed, MusketDrawAlpha);
	MusketMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	MusketMesh->SetWorldTransform(Blended);
}

void AUnitCharacter::SpawnMuzzleSmoke()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Forward = GetActorForwardVector();
	const FVector Right = GetActorRightVector();
	const FVector Muzzle = GetMuzzleLocation();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const bool bCannon = UnitType == EUnitType::Artillery;

	if (AMusketSmokeActor::CanSpawnPuff())
	{
		AMusketSmokeActor* Flash = World->SpawnActor<AMusketSmokeActor>(Muzzle, FRotator::ZeroRotator, Params);
		if (Flash)
		{
			Flash->InitPuff(Forward * (bCannon ? 80.f : 34.f), bCannon ? 0.62f : 0.26f, bCannon ? 0.28f : 0.18f, bCannon ? 3.6f : 3.0f);
			Flash->SetFlash(true);
		}
	}

	const int32 PuffCount = bCannon ? 11 : 7;
	for (int32 i = 0; i < PuffCount; ++i)
	{
		if (!AMusketSmokeActor::CanSpawnPuff())
		{
			break;
		}
		const float Spread = bCannon ? 34.f : 14.f;
		const FVector Offset = Right * FMath::FRandRange(-Spread, Spread) + FVector(0.f, 0.f, FMath::FRandRange(bCannon ? -6.f : -3.f, bCannon ? 22.f : 12.f));
		AMusketSmokeActor* Puff = World->SpawnActor<AMusketSmokeActor>(Muzzle + Offset, FRotator::ZeroRotator, Params);
		if (Puff)
		{
			const FVector Velocity = Forward * FMath::FRandRange(bCannon ? 70.f : 36.f, bCannon ? 180.f : 92.f)
				+ Right * FMath::FRandRange(bCannon ? -38.f : -18.f, bCannon ? 38.f : 18.f)
				+ FVector(0.f, 0.f, FMath::FRandRange(bCannon ? 24.f : 16.f, bCannon ? 70.f : 42.f));
			if (bCannon)
			{
				Puff->InitPuff(Velocity, FMath::FRandRange(1.25f, 2.05f), FMath::FRandRange(3.2f, 4.6f), 5.1f);
			}
			else
			{
				Puff->InitPuff(Velocity, FMath::FRandRange(0.42f, 0.70f), FMath::FRandRange(2.2f, 3.05f), 4.1f);
			}
		}
	}
}

void AUnitCharacter::SetSelected(bool bSelectedIn)
{
	bSelected = bSelectedIn;
	if (SelectionRing)
	{
		SelectionRing->SetHiddenInGame(!bSelected);
	}
}

AUnitAIController* AUnitCharacter::GetUnitAI() const
{
	return Cast<AUnitAIController>(GetController());
}

bool AUnitCharacter::CanFireIndependently() const
{
	return !bInLineFormation;
}

void AUnitCharacter::JoinFormation(int32 InFormationId, const FVector& Slot, const FVector& Facing)
{
	bInLineFormation = true;
	FormationId = InFormationId;
	FormationSlot = Slot;
	FormationFacing = Facing.GetSafeNormal2D();
}

void AUnitCharacter::SetFormationSlot(const FVector& Slot, const FVector& Facing)
{
	FormationSlot = Slot;
	FormationFacing = Facing.GetSafeNormal2D();
	if (bInLineFormation && (CurrentOrder == EUnitOrder::Move || CurrentOrder == EUnitOrder::AttackMove || CurrentOrder == EUnitOrder::Idle))
	{
		MoveDestination = Slot;
	}
}

void AUnitCharacter::ClearFormation()
{
	bInLineFormation = false;
	FormationId = INDEX_NONE;
}

void AUnitCharacter::LeaveFormation()
{
	if (!bInLineFormation)
	{
		return;
	}
	if (ALineFormationManager* Manager = ALineFormationManager::Get(GetWorld()))
	{
		Manager->ReleaseUnit(this);
		return;
	}
	ClearFormation();
}

void AUnitCharacter::IssueFormationMove(const FVector& Slot, bool bAttackMove)
{
	if (bDead) return;
	if (bAttackMove && IsTreatyBlockingCombat())
	{
		bAttackMove = false;
	}
	ClearQueuedOrders();
	RestoreHoldStanceIfNeeded();
	CurrentOrder = bAttackMove ? EUnitOrder::AttackMove : EUnitOrder::Move;
	MoveDestination = Slot;
	FormationSlot = Slot;
	bHasAttackMoveDestination = bAttackMove;
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
}

void AUnitCharacter::IssueFormationAttack(AActor* Target, const FVector& Slot)
{
	if (bDead || !Target) return;
	if (IsTreatyBlockingCombat())
	{
		IssueFormationMove(Slot, false);
		return;
	}
	CurrentOrder = EUnitOrder::Attack;
	AttackTarget = Target;
	MoveDestination = Slot;
	FormationSlot = Slot;
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
}

void AUnitCharacter::IssueFormationHold(const FVector& Slot, const FVector& Facing)
{
	if (bDead) return;
	CurrentOrder = EUnitOrder::Idle;
	MoveDestination = Slot;
	FormationSlot = Slot;
	FormationFacing = Facing.GetSafeNormal2D();
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
}

void AUnitCharacter::IssueMove(const FVector& Destination, bool bAttackMove, bool bQueue)
{
	if (bDead) return;
	if (bAttackMove && IsTreatyBlockingCombat())
	{
		bAttackMove = false;
	}
	if (bQueue && CurrentOrder != EUnitOrder::Idle && CurrentOrder != EUnitOrder::Hold)
	{
		FVector Queued = HoldTheLineTerrain::PushOutOfMovementObstacles(
			GetWorld(),
			Destination,
			HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius),
			HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
		Queued.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), Queued.X, Queued.Y) + Stats.CapsuleHalfHeight;
		QueuedDestinations.Add(Queued);
		QueuedAttackMoves.Add(bAttackMove);
		return;
	}

	LeaveFormation();
	ClearQueuedOrders();
	RestoreHoldStanceIfNeeded();
	CurrentOrder = bAttackMove ? EUnitOrder::AttackMove : EUnitOrder::Move;
	MoveDestination = HoldTheLineTerrain::PushOutOfMovementObstacles(
		GetWorld(),
		Destination,
		HoldTheLineTerrain::BuildingMoveClearance(Stats.CapsuleRadius),
		HoldTheLineTerrain::TownMoveClearance(Stats.CapsuleRadius));
	MoveDestination.Z = HoldTheLineTerrain::GetGroundHeight(GetWorld(), MoveDestination.X, MoveDestination.Y) + Stats.CapsuleHalfHeight;
	bHasAttackMoveDestination = bAttackMove;
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
	if (AUnitAIController* AI = GetUnitAI())
	{
		AI->MoveToWorld(MoveDestination);
	}
}

void AUnitCharacter::IssueAttackUnit(AUnitCharacter* Target)
{
	if (bDead || !Target) return;
	if (IsMoraleSupport())
	{
		const FVector Away = (GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
		IssueMove(Target->GetActorLocation() + Away * 420.f, false);
		return;
	}
	if (IsTreatyBlockingCombat())
	{
		IssueMove(Target->GetActorLocation(), false);
		return;
	}
	LeaveFormation();
	ClearQueuedOrders();
	RestoreHoldStanceIfNeeded();
	CurrentOrder = EUnitOrder::Attack;
	AttackTarget = Target;
	MoveDestination = GetActorLocation();
	bHasAttackMoveDestination = false;
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
}

void AUnitCharacter::IssueAttackBuilding(ABuildingActor* Target)
{
	if (bDead || !Target) return;
	if (IsMoraleSupport())
	{
		const FVector Away = (GetActorLocation() - Target->GetActorLocation()).GetSafeNormal2D();
		IssueMove(Target->GetActorLocation() + Away * 420.f, false);
		return;
	}
	if (IsTreatyBlockingCombat())
	{
		IssueMove(Target->GetActorLocation(), false);
		return;
	}
	LeaveFormation();
	ClearQueuedOrders();
	RestoreHoldStanceIfNeeded();
	CurrentOrder = EUnitOrder::Attack;
	AttackTarget = Target;
	MoveDestination = GetActorLocation();
	bHasAttackMoveDestination = false;
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
}

void AUnitCharacter::IssueGather(AResourceNode* Node)
{
	if (bDead || !IsWorker() || !Node) return;
	LeaveFormation();
	ClearQueuedOrders();
	bHoldPosition = false;
	CurrentOrder = EUnitOrder::Gather;
	GatherTarget = Node;
	CarriedType = Node->GetResourceType();
	AttackTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
	DropOffTarget.Reset();
	ActionTimer = 0.f;
}

void AUnitCharacter::IssueBuild(ABuildingActor* Site)
{
	if (bDead || !IsWorker() || !Site) return;
	LeaveFormation();
	ClearQueuedOrders();
	bHoldPosition = false;
	CurrentOrder = EUnitOrder::Build;
	BuildTarget = Site;
	AttackTarget.Reset();
	GatherTarget.Reset();
	WorkTarget.Reset();
}

void AUnitCharacter::IssueRecover(AUnitCharacter* Target)
{
	if (bDead || !IsMedic() || !Target || !Target->IsDowned()) return;
	if (bCarryingCasualty && RecoverTarget.Get() != Target)
	{
		return;
	}
	LeaveFormation();
	ClearQueuedOrders();
	bHoldPosition = false;
	CurrentOrder = EUnitOrder::Recover;
	RecoverTarget = Target;
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
	ActionTimer = 0.f;
}

void AUnitCharacter::IssueBury(AActor* Body)
{
	if (bDead || !IsWorker() || !Body || Body->IsHidden() || Body->ActorHasTag(TEXT("Buried")) || Body->ActorHasTag(TEXT("ClaimedBody")))
	{
		return;
	}
	LeaveFormation();
	ClearQueuedOrders();
	bHoldPosition = false;
	CurrentOrder = EUnitOrder::Bury;
	BuryTarget = Body;
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
	ActionTimer = 0.f;
}

void AUnitCharacter::DropCarriedBody()
{
	if (AActor* Body = BuryTarget.Get())
	{
		if (bCarryingBody && !Body->ActorHasTag(TEXT("Buried")))
		{
			Body->Tags.Remove(TEXT("ClaimedBody"));
			Body->SetActorHiddenInGame(false);
			Body->SetActorLocation(HoldTheLineTerrain::SnapToGround(GetWorld(), GetActorLocation(), 2.f));
		}
	}
	bCarryingBody = false;
}

void AUnitCharacter::FinishBurial()
{
	AActor* Body = BuryTarget.Get();
	FVector GraveLocation = GetActorLocation();
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		if (ABuildingActor* Yard = GS->FindNearestGraveyard(Faction, GetActorLocation()))
		{
			GraveLocation = Yard->GetActorLocation() + FVector(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-80.f, 80.f), 0.f);
		}
	}
	if (Body)
	{
		Body->Tags.AddUnique(TEXT("Buried"));
		Body->Destroy();
	}
	bCarryingBody = false;
	BuryTarget.Reset();

	if (UWorld* World = GetWorld())
	{
		FVector CrossLocation = HoldTheLineTerrain::SnapToGround(World, GraveLocation, 31.f);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AGraveCrossActor* Cross = World->SpawnActor<AGraveCrossActor>(CrossLocation, FRotator(0.f, GetActorRotation().Yaw, 0.f), Params))
		{
			Cross->InitCross();
		}
	}
	StopOrder();
}

ABuildingActor* AUnitCharacter::FindRecoveryTent() const
{
	if (ABuildingActor* Tent = HomeTent.Get())
	{
		if (!Tent->IsDestroyed() && Tent->IsComplete() && Tent->GetFaction() == Faction && Tent->GetBuildingType() == EBuildingType::MedicalTent)
		{
			return Tent;
		}
	}
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		return GS->FindNearestMedicalTent(Faction, GetActorLocation());
	}
	return nullptr;
}

void AUnitCharacter::SetCarriedBy(AUnitCharacter* Medic)
{
	bBeingCarried = Medic != nullptr;
	CarrierMedic = Medic;
}

void AUnitCharacter::DropCarriedCasualty()
{
	if (AUnitCharacter* Downed = RecoverTarget.Get())
	{
		if (Downed->IsBeingCarried())
		{
			Downed->SetCarriedBy(nullptr);
		}
	}
	bCarryingCasualty = false;
}

void AUnitCharacter::SetHomeTent(ABuildingActor* Tent)
{
	HomeTent = Tent;
}

void AUnitCharacter::IssueAssign(ABuildingActor* Building)
{
	if (bDead || !IsWorker() || !Building || Building->IsDestroyed() || Building->IsGhost()) return;
	LeaveFormation();
	ClearQueuedOrders();
	bHoldPosition = false;
	if (!Building->IsComplete())
	{
		IssueBuild(Building);
		return;
	}
	CurrentOrder = EUnitOrder::Work;
	WorkTarget = Building;
	DropOffTarget = Building;
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	ActionTimer = 0.f;
}

void AUnitCharacter::StopOrder()
{
	LeaveFormation();
	ClearQueuedOrders();
	RestoreHoldStanceIfNeeded();
	bHasAttackMoveDestination = false;
	CurrentOrder = EUnitOrder::Idle;
	CombatAnim = ECombatAnim::None;
	bMusketDrawn = false;
	PendingShotTarget.Reset();
	if (GetMesh())
	{
		GetMesh()->bPauseAnims = false;
	}
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
	DropOffTarget.Reset();
	DropCarriedCasualty();
	DropCarriedBody();
	RecoverTarget.Reset();
	BuryTarget.Reset();
	if (AUnitAIController* AI = GetUnitAI())
	{
		AI->StopMovement();
	}
}

bool AUnitCharacter::CanAutoEngage() const
{
	return !IsMoraleSupport() && Stance != EUnitStance::NoAttack && !IsTreatyBlockingCombat();
}

bool AUnitCharacter::CanChase() const
{
	return CanAutoEngage() && Stance != EUnitStance::StandGround && !IsHoldingPosition();
}

float AUnitCharacter::GetEffectiveAggroRange() const
{
	if (!CanAutoEngage())
	{
		return 0.f;
	}
	if (IsHoldingPosition() || Stance == EUnitStance::StandGround)
	{
		return Stats.AttackRange;
	}
	if (Stance == EUnitStance::Defensive)
	{
		return Stats.AggroRange * 0.55f;
	}
	return Stats.AggroRange;
}

void AUnitCharacter::FlipPatrolDirection()
{
	bPatrolTowardTarget = !bPatrolTowardTarget;
	MoveDestination = bPatrolTowardTarget ? PatrolTarget : PatrolHome;
}

void AUnitCharacter::IssuePatrol(const FVector& Destination)
{
	if (bDead) return;
	LeaveFormation();
	ClearQueuedOrders();
	RestoreHoldStanceIfNeeded();
	CurrentOrder = EUnitOrder::Patrol;
	PatrolHome = GetActorLocation();
	PatrolTarget = Destination;
	bPatrolTowardTarget = true;
	MoveDestination = Destination;
	bHasAttackMoveDestination = true;
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
}

void AUnitCharacter::IssueHold()
{
	if (bDead) return;
	LeaveFormation();
	ClearQueuedOrders();
	if (!bPlayerPickedStance)
	{
		StanceBeforeHold = Stance;
	}
	bHoldPosition = true;
	Stance = EUnitStance::StandGround;
	CurrentOrder = EUnitOrder::Hold;
	MoveDestination = GetActorLocation();
	bHasAttackMoveDestination = false;
	AttackTarget.Reset();
	GatherTarget.Reset();
	BuildTarget.Reset();
	WorkTarget.Reset();
	if (AUnitAIController* AI = GetUnitAI())
	{
		AI->StopMovement();
	}
}

void AUnitCharacter::RestoreHoldStanceIfNeeded()
{
	bHoldPosition = false;
	if (!bPlayerPickedStance)
	{
		Stance = StanceBeforeHold;
	}
}

void AUnitCharacter::SetStance(EUnitStance NewStance)
{
	bPlayerPickedStance = true;
	Stance = NewStance;
	StanceBeforeHold = NewStance;
	if (Stance != EUnitStance::StandGround)
	{
		bHoldPosition = false;
		if (CurrentOrder == EUnitOrder::Hold)
		{
			CurrentOrder = EUnitOrder::Idle;
		}
	}
}

void AUnitCharacter::CycleStance()
{
	switch (Stance)
	{
	case EUnitStance::Aggressive:
		SetStance(EUnitStance::Defensive);
		break;
	case EUnitStance::Defensive:
		SetStance(EUnitStance::StandGround);
		break;
	case EUnitStance::StandGround:
		SetStance(EUnitStance::NoAttack);
		break;
	default:
		SetStance(EUnitStance::Aggressive);
		break;
	}
}

void AUnitCharacter::ClearQueuedOrders()
{
	QueuedDestinations.Reset();
	QueuedAttackMoves.Reset();
}

bool AUnitCharacter::AdvanceQueuedOrder()
{
	if (QueuedDestinations.Num() == 0)
	{
		return false;
	}

	const FVector NextDestination = QueuedDestinations[0];
	const bool bNextAttackMove = QueuedAttackMoves.IsValidIndex(0) ? QueuedAttackMoves[0] : false;
	QueuedDestinations.RemoveAt(0);
	if (QueuedAttackMoves.Num() > 0)
	{
		QueuedAttackMoves.RemoveAt(0);
	}

	TArray<FVector> RemainingDestinations = QueuedDestinations;
	TArray<bool> RemainingAttackMoves = QueuedAttackMoves;
	IssueMove(NextDestination, bNextAttackMove, false);
	QueuedDestinations = RemainingDestinations;
	QueuedAttackMoves = RemainingAttackMoves;
	return true;
}

void AUnitCharacter::ApplyDamageAmount(float Amount)
{
	if (bDead) return;
	Health -= Amount;
	if (Amount > 0.f)
	{
		SpawnBloodPuddle(false);
		UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Hit, GetActorLocation(), FMath::FRandRange(0.92f, 1.08f));
	}
	if (Health <= 0.f)
	{
		HandleDeath();
	}
}

void AUnitCharacter::ApplyMoraleSupportVisual()
{
	if (!InstrumentMesh)
	{
		return;
	}
	if (!IsMoraleSupport() || bDead)
	{
		InstrumentMesh->SetHiddenInGame(true);
		return;
	}

	UStaticMesh* Shape = nullptr;
	if (IsDrummer())
	{
		Shape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		InstrumentMesh->SetRelativeLocation(FVector(18.f, 22.f, 28.f));
		InstrumentMesh->SetRelativeRotation(FRotator(0.f, 0.f, 78.f));
		InstrumentMesh->SetRelativeScale3D(FVector(0.34f, 0.34f, 0.22f));
	}
	else
	{
		Shape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
		if (!Shape)
		{
			Shape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		}
		InstrumentMesh->SetRelativeLocation(FVector(28.f, 8.f, 52.f));
		InstrumentMesh->SetRelativeRotation(FRotator(0.f, 90.f, 18.f));
		InstrumentMesh->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.46f));
	}
	if (Shape)
	{
		InstrumentMesh->SetStaticMesh(Shape);
	}
	InstrumentMesh->SetHiddenInGame(false);
	if (UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
	{
		if (UMaterialInstanceDynamic* Dyn = InstrumentMesh->CreateDynamicMaterialInstance(0, BaseMaterial))
		{
			Dyn->SetVectorParameterValue(TEXT("Color"), IsDrummer()
				? FLinearColor(0.42f, 0.22f, 0.10f)
				: FLinearColor(0.78f, 0.62f, 0.22f));
		}
	}
	if (MusketMesh)
	{
		MusketMesh->SetHiddenInGame(true);
	}
}

void AUnitCharacter::UpdateSupportSound(float DeltaSeconds)
{
	(void)DeltaSeconds;
	UHoldTheLineAudio* Audio = UHoldTheLineAudio::Get(this);
	if (!Audio)
	{
		return;
	}
	const bool bShouldPlay = IsMoraleSupport() && !bDead && !bDowned && !bRouting;
	if (!bShouldPlay)
	{
		if (SupportLoop)
		{
			Audio->StopSupportLoop(SupportLoop);
			SupportLoop = nullptr;
		}
		return;
	}
	const EHoldTheLineSound Sound = IsDrummer() ? EHoldTheLineSound::Drum : EHoldTheLineSound::Trumpet;
	if (!SupportLoop || !SupportLoop->IsPlaying())
	{
		SupportLoop = Audio->SpawnSupportLoop(this, Sound, GetActorLocation());
	}
	else
	{
		Audio->UpdateSupportLoop(SupportLoop, Sound, GetActorLocation());
	}
}

void AUnitCharacter::AdjustMorale(float Delta)
{
	Morale = FMath::Clamp(Morale + Delta, 0.f, 100.f);
}

void AUnitCharacter::AdjustSickness(float Delta)
{
	Sickness = FMath::Clamp(Sickness + Delta, 0.f, 100.f);
	ApplyFullSicknessPenalty();
}

void AUnitCharacter::ApplyFullSicknessPenalty()
{
	if (bDead || Sickness < 100.f)
	{
		return;
	}
	const float HalfHealth = MaxHealth * 0.5f;
	if (Health > HalfHealth)
	{
		Health = HalfHealth;
	}
}

void AUnitCharacter::TreatAtMedicalTent(float DeltaSeconds)
{
	if (bDead)
	{
		return;
	}
	Sickness = FMath::Max(0.f, Sickness - 22.f * DeltaSeconds);
	Morale = FMath::Min(100.f, Morale + 14.f * DeltaSeconds);
}

void AUnitCharacter::ShockNearbyMorale()
{
	if (bMoraleShocked)
	{
		return;
	}
	bMoraleShocked = true;
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return;
	}
	for (AUnitCharacter* Other : GS->GetUnits())
	{
		if (!IsValid(Other) || Other == this || Other->IsDead() || Other->GetFaction() != Faction)
		{
			continue;
		}
		if (FVector::Dist2D(Other->GetActorLocation(), GetActorLocation()) <= 900.f)
		{
			Other->AdjustMorale(-2.f);
		}
	}
}

void AUnitCharacter::BeginRout()
{
	if (bRouting || bDead)
	{
		return;
	}
	bRouting = true;
	LeaveFormation();
	ClearQueuedOrders();
	CurrentOrder = EUnitOrder::Move;
	bHoldPosition = false;
	AttackTarget.Reset();
}

void AUnitCharacter::UpdateMoraleAndSickness(float DeltaSeconds)
{
	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	float MoraleDelta = 1.6f * DeltaSeconds;
	if (bInLineFormation)
	{
		MoraleDelta += 2.4f * DeltaSeconds;
	}
	if (ABuildingActor* HQ = GS->FindHeadquarters(Faction))
	{
		if (FVector::Dist2D(GetActorLocation(), HQ->GetActorLocation()) <= 1400.f)
		{
			MoraleDelta += 2.2f * DeltaSeconds;
		}
	}

	bool bNearDrummer = false;
	bool bNearTrumpeter = false;
	for (AUnitCharacter* Other : GS->GetUnits())
	{
		if (!IsValid(Other) || Other == this || Other->IsDead() || Other->IsDowned() || Other->GetFaction() != Faction)
		{
			continue;
		}
		const float Dist = FVector::Dist2D(Other->GetActorLocation(), GetActorLocation());
		if (Other->IsDrummer() && Dist <= 1100.f)
		{
			bNearDrummer = true;
		}
		else if (Other->IsTrumpeter() && Dist <= 1200.f)
		{
			bNearTrumpeter = true;
		}
		if (bNearDrummer && bNearTrumpeter)
		{
			break;
		}
	}
	if (bNearDrummer)
	{
		MoraleDelta += 5.4f * DeltaSeconds;
	}
	if (bNearTrumpeter)
	{
		MoraleDelta += 3.8f * DeltaSeconds;
		if (bRouting)
		{
			MoraleDelta += 4.2f * DeltaSeconds;
		}
	}

	TArray<AActor*> Bodies;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), TEXT("DeadBody"), Bodies);
	int32 NearbyBodies = 0;
	for (AActor* Body : Bodies)
	{
		if (!IsValid(Body) || Body->IsHidden() || Body->ActorHasTag(TEXT("Buried")) || Body->ActorHasTag(TEXT("ClaimedBody")))
		{
			continue;
		}
		if (FVector::Dist2D(GetActorLocation(), Body->GetActorLocation()) <= 720.f)
		{
			++NearbyBodies;
		}
	}
	if (NearbyBodies > 0)
	{
		const float BodyDrain = FMath::Min(2.0f, (3.4f + NearbyBodies * 1.1f) * 0.25f);
		MoraleDelta -= BodyDrain * DeltaSeconds;
		Sickness = FMath::Clamp(Sickness + (0.22f + NearbyBodies * 0.08f) * DeltaSeconds, 0.f, 100.f);
	}

	for (AUnitCharacter* Other : GS->GetUnits())
	{
		if (!IsValid(Other) || Other == this || Other->IsDead() || Other->GetFaction() != Faction)
		{
			continue;
		}
		if (Other->GetSickness() >= 40.f && FVector::Dist2D(Other->GetActorLocation(), GetActorLocation()) <= 280.f)
		{
			Sickness = FMath::Clamp(Sickness + 0.14f * DeltaSeconds, 0.f, 100.f);
		}
	}

	if (Sickness < 20.f)
	{
		Sickness = FMath::Max(0.f, Sickness - 0.6f * DeltaSeconds);
	}
	ApplyFullSicknessPenalty();

	Morale = FMath::Clamp(Morale + MoraleDelta, 0.f, 100.f);
	if (bRouting)
	{
		bRouting = false;
	}
}

void AUnitCharacter::HandleDeath()
{
	SpawnBloodPuddle(true);
	UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Death, GetActorLocation(), FMath::FRandRange(0.9f, 1.05f));
	if (UnitType == EUnitType::Artillery)
	{
		FinishPermanentDeath();
		return;
	}
	EnterDowned();
}

void AUnitCharacter::EnterDowned()
{
	bDowned = true;
	bDead = true;
	Health = 0.f;
	DownedTimer = 0.f;
	if (InstrumentMesh)
	{
		InstrumentMesh->SetHiddenInGame(true);
	}
	SetSelected(false);
	LeaveFormation();
	StopOrder();
	RecoverTarget.Reset();
	ShockNearbyMorale();
	ApplyDownedPose();
}

void AUnitCharacter::OnRep_Downed()
{
	if (bDowned)
	{
		ApplyDownedPose();
	}
	else
	{
		ClearDownedPose();
	}
}

void AUnitCharacter::FinishPermanentDeath()
{
	bDowned = false;
	bDead = true;
	Health = 0.f;
	SetSelected(false);
	LeaveFormation();
	StopOrder();
	ShockNearbyMorale();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HoldTheLineTerrain::SpawnDeadBody(GetWorld(), GetActorLocation(), GetActorRotation(), Faction, GetTypeHash(GetActorLocation()));
	if (AHoldTheLineGameState* NotifyGS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		NotifyGS->NotifyDeadBody(GetActorLocation(), GetActorRotation(), Faction, GetTypeHash(GetActorLocation()));
	}
	SetActorHiddenInGame(true);
	if (AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>())
	{
		GS->UnregisterUnit(this);
	}
	SetLifeSpan(0.2f);
}

void AUnitCharacter::LeaveUnclaimedGrave()
{
	bDowned = false;
	bDead = true;
	Health = 0.f;
	SetSelected(false);
	LeaveFormation();
	StopOrder();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShockNearbyMorale();
	HoldTheLineTerrain::SpawnDeadBody(GetWorld(), GetActorLocation(), GetActorRotation(), Faction, GetTypeHash(GetActorLocation()) + 17);
	if (AHoldTheLineGameState* NotifyGS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		NotifyGS->NotifyDeadBody(GetActorLocation(), GetActorRotation(), Faction, GetTypeHash(GetActorLocation()) + 17);
	}
	SetActorHiddenInGame(true);
	if (AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>())
	{
		GS->UnregisterUnit(this);
	}
	SetLifeSpan(0.2f);
}

void AUnitCharacter::SpawnBloodPuddle(bool bDeath)
{
	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	if (!bDeath && (Now - LastBloodTime) < 0.35f)
	{
		return;
	}
	LastBloodTime = Now;

	const FVector Offset(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-12.f, 12.f), 0.f);
	const FVector Location = HoldTheLineTerrain::SnapToGround(World, GetActorLocation() + Offset, 2.f);
	if (!ABloodPuddleActor::CanSpawnPuddle())
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ABloodPuddleActor* Puddle = World->SpawnActor<ABloodPuddleActor>(Location, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Params))
	{
		Puddle->InitPuddle(bDeath ? FMath::FRandRange(36.f, 52.f) : FMath::FRandRange(18.f, 28.f));
	}
}

void AUnitCharacter::ApplyDownedPose()
{
	if (MusketMesh)
	{
		MusketMesh->SetHiddenInGame(true);
	}
	if (RiderMesh)
	{
		RiderMesh->SetHiddenInGame(true);
	}
	if (SelectionRing)
	{
		SelectionRing->SetHiddenInGame(true);
	}
	if (GetMesh() && bUsingImportedMesh)
	{
		GetMesh()->SetRelativeRotation(FRotator(-88.f, -90.f, 0.f));
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -Stats.CapsuleHalfHeight + 18.f));
		GetMesh()->bPauseAnims = true;
	}
	else if (BodyMesh)
	{
		BodyMesh->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AUnitCharacter::ClearDownedPose()
{
	if (GetMesh() && bUsingImportedMesh)
	{
		GetMesh()->bPauseAnims = false;
		GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
		GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -Stats.CapsuleHalfHeight));
		GetMesh()->SetRelativeScale3D(UnitType == EUnitType::Cavalry ? FVector(1.32f) : FVector(1.f));
	}
	if (BodyMesh)
	{
		BodyMesh->SetRelativeRotation(FRotator::ZeroRotator);
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void AUnitCharacter::ReviveFromDowned(EFaction NewFaction)
{
	if (!bDowned)
	{
		return;
	}

	const bool bConverted = NewFaction != EFaction::Neutral && NewFaction != Faction;
	bDowned = false;
	bDead = false;
	bBeingCarried = false;
	CarrierMedic.Reset();
	DownedTimer = 0.f;
	if (bConverted)
	{
		Faction = NewFaction;
		bCapExempt = true;
		Stats = FHoldTheLineData::GetUnitStats(Faction, UnitType);
		MaxHealth = Stats.MaxHealth;
	}
	Health = FMath::Max(1.f, MaxHealth * 0.6f);
	CurrentOrder = EUnitOrder::Idle;
	RecoverTarget.Reset();
	ClearDownedPose();
	SetActorHiddenInGame(false);
	ApplyImportedMesh();
	ApplyVisuals();
	UpdateWalkAnimation(false);
}
