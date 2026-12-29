#include "BuildingActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "HoldTheLineGameState.h"
#include "UnitCharacter.h"
#include "Engine/World.h"
#include "TerrainGround.h"
#include "HoldTheLineAudio.h"
#include "Net/UnrealNetwork.h"

ABuildingActor::ABuildingActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	SetRootComponent(CollisionBox);
	CollisionBox->SetCollisionProfileName(TEXT("BlockAll"));
	CollisionBox->SetCanEverAffectNavigation(true);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(CollisionBox);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Mesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);

	SelectionRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionRing"));
	SelectionRing->SetupAttachment(CollisionBox);
	SelectionRing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SelectionRing->SetHiddenInGame(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
	if (CylinderMesh.Succeeded())
	{
		SelectionRing->SetStaticMesh(CylinderMesh.Object);
	}
}

void ABuildingActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABuildingActor, Faction);
	DOREPLIFETIME(ABuildingActor, BuildingType);
	DOREPLIFETIME(ABuildingActor, Health);
	DOREPLIFETIME(ABuildingActor, MaxHealth);
	DOREPLIFETIME(ABuildingActor, bHasBeenDamaged);
	DOREPLIFETIME(ABuildingActor, ConstructionProgress);
	DOREPLIFETIME(ABuildingActor, bComplete);
	DOREPLIFETIME(ABuildingActor, bDestroyed);
	DOREPLIFETIME(ABuildingActor, TrainQueue);
	DOREPLIFETIME(ABuildingActor, TrainProgress);
	DOREPLIFETIME(ABuildingActor, bHasRallyPoint);
	DOREPLIFETIME(ABuildingActor, RallyPoint);
}

void ABuildingActor::OnRep_BuildingState()
{
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(BuildingType);
	MaxHealth = Stats.MaxHealth;
	BuildTime = Stats.BuildTime;
	if (CollisionBox)
	{
		CollisionBox->SetBoxExtent(Stats.Extent);
	}
	ApplyBuildingMesh();
	ApplyTrenchCollision();
	ApplyHeadquartersCollision();
	if (SelectionRing)
	{
		SelectionRing->SetRelativeLocation(FVector(0.f, 0.f, -Stats.Extent.Z + 6.f));
		SelectionRing->SetRelativeScale3D(FVector(Stats.Extent.X / 40.f, Stats.Extent.Y / 40.f, 0.04f));
	}
	ApplyVisuals();
	if (bDestroyed)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
	else if (!bGhostPreview && !bGrassCleared)
	{
		ClearGrassPad();
	}
}

void ABuildingActor::BeginPlay()
{
	Super::BeginPlay();
	if (!bGhostPreview)
	{
		if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			GS->RegisterBuilding(this);
		}
		if (!HasAuthority())
		{
			OnRep_BuildingState();
		}
	}
	ApplyVisuals();
}

void ABuildingActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		GS->UnregisterBuilding(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ABuildingActor::InitializeBuilding(EFaction InFaction, EBuildingType InType, bool bStartComplete)
{
	Faction = InFaction;
	BuildingType = InType;
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(BuildingType);
	MaxHealth = Stats.MaxHealth;
	BuildTime = Stats.BuildTime;
	CollisionBox->SetBoxExtent(Stats.Extent);
	if (!bGhostPreview)
	{
		SetActorLocation(HoldTheLineTerrain::SnapToGround(GetWorld(), GetActorLocation(), Stats.Extent.Z), false);
	}
	ApplyBuildingMesh();
	ApplyTrenchCollision();
	ApplyHeadquartersCollision();
	SelectionRing->SetRelativeLocation(FVector(0.f, 0.f, -Stats.Extent.Z + 6.f));
	SelectionRing->SetRelativeScale3D(FVector(Stats.Extent.X / 40.f, Stats.Extent.Y / 40.f, 0.04f));

	if (!bGhostPreview)
	{
		if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			GS->RegisterBuilding(this);
		}
	}

	if (bStartComplete)
	{
		FinishConstruction();
	}
	else
	{
		bComplete = false;
		ConstructionProgress = 0.f;
		Health = MaxHealth * 0.15f;
	}
	ApplyVisuals();
	ClearGrassPad();
}

void ABuildingActor::SetGhostPreview(bool bGhost, bool bValidPlacement)
{
	const bool bWasGhost = bGhostPreview;
	bGhostPreview = bGhost;
	if (bGhost)
	{
		SetReplicates(false);
		if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
		{
			GS->UnregisterBuilding(this);
		}
	}
	SetActorEnableCollision(!bGhost);
	CollisionBox->SetCollisionEnabled(bGhost ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	if (Mesh)
	{
		Mesh->SetScalarParameterValueOnMaterials(TEXT("Unused"), 0.f);
	}
	if (!bWasGhost || !bGhost)
	{
		ApplyVisuals();
		ApplyTrenchCollision();
		ApplyHeadquartersCollision();
	}
	if (bGhost)
	{
		const FLinearColor GhostColor = bValidPlacement ? FLinearColor(0.2f, 0.8f, 0.3f, 0.45f) : FLinearColor(0.8f, 0.15f, 0.1f, 0.45f);
		if (Mesh)
		{
			if (UMaterialInstanceDynamic* Dyn = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
			{
				Dyn->SetVectorParameterValue(TEXT("Color"), GhostColor);
			}
		}
		for (UStaticMeshComponent* Detail : DetailMeshes)
		{
			if (Detail)
			{
				if (UMaterialInstanceDynamic* Dyn = Cast<UMaterialInstanceDynamic>(Detail->GetMaterial(0)))
				{
					Dyn->SetVectorParameterValue(TEXT("Color"), GhostColor);
				}
			}
		}
	}
}

void ABuildingActor::ClearDetailMeshes()
{
	for (UStaticMeshComponent* Detail : DetailMeshes)
	{
		if (Detail)
		{
			Detail->DestroyComponent();
		}
	}
	DetailMeshes.Reset();
}

UStaticMeshComponent* ABuildingActor::AddDetailMesh(const FVector& RelativeLocation, const FVector& Scale, const FLinearColor& Color, const FRotator& Rotation)
{
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!CubeMesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Detail = NewObject<UStaticMeshComponent>(this);
	Detail->SetupAttachment(CollisionBox);
	Detail->SetStaticMesh(CubeMesh);
	Detail->SetRelativeLocation(RelativeLocation);
	Detail->SetRelativeRotation(Rotation);
	Detail->SetRelativeScale3D(Scale);
	Detail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Detail->RegisterComponent();
	if (BaseMaterial)
	{
		if (UMaterialInstanceDynamic* Dyn = Detail->CreateDynamicMaterialInstance(0, BaseMaterial))
		{
			Dyn->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
	DetailMeshes.Add(Detail);
	return Detail;
}

void ABuildingActor::ApplyFortificationVisuals()
{
	if (bGhostPreview && DetailMeshes.Num() > 0)
	{
		return;
	}

	ClearDetailMeshes();
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(BuildingType);
	const float BuildScale = bComplete ? 1.f : FMath::Lerp(0.35f, 1.f, ConstructionProgress);
	const float Ground = -Stats.Extent.Z;

	if (Mesh)
	{
		Mesh->SetHiddenInGame(true);
	}

	if (BuildingType == EBuildingType::Trench)
	{
		AddDetailMesh(FVector(0.f, 38.f, Ground + 30.f * BuildScale), FVector(4.8f * BuildScale, 0.40f, 0.60f * BuildScale), FLinearColor(0.33f, 0.22f, 0.11f));
		AddDetailMesh(FVector(0.f, 0.f, Ground + 5.f * BuildScale), FVector(4.7f * BuildScale, 0.78f, 0.10f * BuildScale), FLinearColor(0.12f, 0.08f, 0.04f));
		AddDetailMesh(FVector(0.f, -40.f, Ground + 16.f * BuildScale), FVector(4.8f * BuildScale, 0.30f, 0.32f * BuildScale), FLinearColor(0.27f, 0.18f, 0.09f));
		return;
	}

	if (BuildingType == EBuildingType::Fort)
	{
		const float WallH = 0.9f * BuildScale;
		const float WallZ = Ground + 45.f * BuildScale;
		AddDetailMesh(FVector(0.f, 0.f, Ground + 6.f), FVector(5.6f, 5.6f, 0.12f), FLinearColor(0.24f, 0.18f, 0.10f));
		AddDetailMesh(FVector(0.f, 250.f, WallZ), FVector(5.2f, 0.38f, WallH), FLinearColor(0.34f, 0.24f, 0.13f));
		AddDetailMesh(FVector(0.f, -250.f, WallZ), FVector(5.2f, 0.38f, WallH), FLinearColor(0.34f, 0.24f, 0.13f));
		AddDetailMesh(FVector(250.f, 0.f, WallZ), FVector(0.38f, 5.2f, WallH), FLinearColor(0.34f, 0.24f, 0.13f));
		AddDetailMesh(FVector(-250.f, 0.f, WallZ), FVector(0.38f, 5.2f, WallH), FLinearColor(0.34f, 0.24f, 0.13f));
		AddDetailMesh(FVector(250.f, 250.f, WallZ + 8.f), FVector(0.7f, 0.7f, WallH + 0.15f), FLinearColor(0.28f, 0.20f, 0.11f));
		AddDetailMesh(FVector(250.f, -250.f, WallZ + 8.f), FVector(0.7f, 0.7f, WallH + 0.15f), FLinearColor(0.28f, 0.20f, 0.11f));
		AddDetailMesh(FVector(-250.f, 250.f, WallZ + 8.f), FVector(0.7f, 0.7f, WallH + 0.15f), FLinearColor(0.28f, 0.20f, 0.11f));
		AddDetailMesh(FVector(-250.f, -250.f, WallZ + 8.f), FVector(0.7f, 0.7f, WallH + 0.15f), FLinearColor(0.28f, 0.20f, 0.11f));
		return;
	}

	if (BuildingType == EBuildingType::MedicalTent)
	{
		const FLinearColor Canvas(0.86f, 0.82f, 0.70f);
		const FLinearColor CanvasShade(0.70f, 0.66f, 0.54f);
		const FLinearColor Interior(0.28f, 0.24f, 0.18f);
		const FLinearColor Cross(0.78f, 0.10f, 0.10f);
		const FLinearColor Pole(0.28f, 0.20f, 0.12f);
		AddDetailMesh(FVector(0.f, 0.f, Ground + 6.f * BuildScale), FVector(3.5f * BuildScale, 3.1f * BuildScale, 0.10f), FLinearColor(0.24f, 0.20f, 0.12f));
		AddDetailMesh(FVector(-145.f * BuildScale, 0.f, Ground + 48.f * BuildScale), FVector(0.10f, 2.7f * BuildScale, 0.78f * BuildScale), CanvasShade);
		AddDetailMesh(FVector(145.f * BuildScale, 0.f, Ground + 48.f * BuildScale), FVector(0.10f, 2.7f * BuildScale, 0.78f * BuildScale), CanvasShade);
		AddDetailMesh(FVector(0.f, -128.f * BuildScale, Ground + 48.f * BuildScale), FVector(2.9f * BuildScale, 0.10f, 0.78f * BuildScale), Canvas);
		AddDetailMesh(FVector(-70.f * BuildScale, 128.f * BuildScale, Ground + 48.f * BuildScale), FVector(1.15f * BuildScale, 0.08f, 0.78f * BuildScale), Canvas);
		AddDetailMesh(FVector(70.f * BuildScale, 128.f * BuildScale, Ground + 48.f * BuildScale), FVector(1.15f * BuildScale, 0.08f, 0.78f * BuildScale), Canvas);
		AddDetailMesh(FVector(0.f, 118.f * BuildScale, Ground + 42.f * BuildScale), FVector(0.85f * BuildScale, 0.06f, 0.62f * BuildScale), Interior);
		AddDetailMesh(FVector(-78.f * BuildScale, 0.f, Ground + 108.f * BuildScale), FVector(1.85f * BuildScale, 2.85f * BuildScale, 0.08f), Canvas, FRotator(0.f, 0.f, 34.f));
		AddDetailMesh(FVector(78.f * BuildScale, 0.f, Ground + 108.f * BuildScale), FVector(1.85f * BuildScale, 2.85f * BuildScale, 0.08f), CanvasShade, FRotator(0.f, 0.f, -34.f));
		AddDetailMesh(FVector(0.f, 0.f, Ground + 148.f * BuildScale), FVector(0.12f, 2.9f * BuildScale, 0.12f), Pole);
		AddDetailMesh(FVector(-150.f * BuildScale, 130.f * BuildScale, Ground + 70.f * BuildScale), FVector(0.10f, 0.10f, 1.35f * BuildScale), Pole);
		AddDetailMesh(FVector(150.f * BuildScale, 130.f * BuildScale, Ground + 70.f * BuildScale), FVector(0.10f, 0.10f, 1.35f * BuildScale), Pole);
		AddDetailMesh(FVector(-150.f * BuildScale, -130.f * BuildScale, Ground + 70.f * BuildScale), FVector(0.10f, 0.10f, 1.35f * BuildScale), Pole);
		AddDetailMesh(FVector(150.f * BuildScale, -130.f * BuildScale, Ground + 70.f * BuildScale), FVector(0.10f, 0.10f, 1.35f * BuildScale), Pole);
		AddDetailMesh(FVector(0.f, 0.f, Ground + 156.f * BuildScale), FVector(0.62f * BuildScale, 0.16f, 0.10f), Cross);
		AddDetailMesh(FVector(0.f, 0.f, Ground + 156.f * BuildScale), FVector(0.16f, 0.62f * BuildScale, 0.10f), Cross);
		AddDetailMesh(FVector(0.f, 136.f * BuildScale, Ground + 92.f * BuildScale), FVector(0.42f * BuildScale, 0.08f, 0.10f), Cross);
		AddDetailMesh(FVector(0.f, 136.f * BuildScale, Ground + 92.f * BuildScale), FVector(0.10f, 0.08f, 0.42f * BuildScale), Cross);
		return;
	}

	if (BuildingType == EBuildingType::Graveyard)
	{
		const FLinearColor Earth(0.22f, 0.16f, 0.10f);
		const FLinearColor Wood(0.34f, 0.24f, 0.14f);
		AddDetailMesh(FVector(0.f, 0.f, Ground + 6.f), FVector(3.4f, 3.0f, 0.12f), Earth);
		AddDetailMesh(FVector(-70.f, -40.f, Ground + 28.f), FVector(0.10f, 0.10f, 0.55f), Wood);
		AddDetailMesh(FVector(-70.f, -40.f, Ground + 48.f), FVector(0.42f, 0.08f, 0.08f), Wood);
		AddDetailMesh(FVector(40.f, 30.f, Ground + 28.f), FVector(0.10f, 0.10f, 0.55f), Wood);
		AddDetailMesh(FVector(40.f, 30.f, Ground + 48.f), FVector(0.42f, 0.08f, 0.08f), Wood);
	}
}

void ABuildingActor::ApplyTrenchCollision()
{
	if (!CollisionBox || BuildingType != EBuildingType::Trench)
	{
		return;
	}

	CollisionBox->SetCanEverAffectNavigation(false);
	if (!bGhostPreview)
	{
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		CollisionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
		CollisionBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
}

bool ABuildingActor::BlocksUnitMovement() const
{
	return !bDestroyed && !bGhostPreview
		&& BuildingType != EBuildingType::Trench;
}

void ABuildingActor::ApplyHeadquartersCollision()
{
	if (!CollisionBox || BuildingType != EBuildingType::Headquarters)
	{
		return;
	}

	CollisionBox->SetCanEverAffectNavigation(true);
	if (!bGhostPreview)
	{
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		CollisionBox->SetCollisionProfileName(TEXT("BlockAll"));
	}
}

void ABuildingActor::ApplyConstructionStages()
{
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(BuildingType);
	const float Ground = -Stats.Extent.Z;
	const FLinearColor Stone(0.42f, 0.38f, 0.32f);
	const FLinearColor Timber(0.36f, 0.24f, 0.12f);
	const FLinearColor Roof(0.28f, 0.16f, 0.10f);
	const float Width = FMath::Max(1.2f, Stats.Extent.X / 50.f);
	const float Depth = FMath::Max(1.2f, Stats.Extent.Y / 50.f);

	ClearDetailMeshes();
	if (Mesh)
	{
		Mesh->SetHiddenInGame(true);
	}

	if (BuildingType == EBuildingType::Trench)
	{
		AddDetailMesh(FVector(0.f, 0.f, Ground + 4.f), FVector(4.6f, 1.5f, 0.10f), Stone);
		if (ConstructionProgress >= 0.34f)
		{
			AddDetailMesh(FVector(0.f, 70.f, Ground + 22.f), FVector(4.6f, 0.28f, 0.42f), Timber);
		}
		if (ConstructionProgress >= 0.67f)
		{
			AddDetailMesh(FVector(0.f, 78.f, Ground + 40.f), FVector(4.4f, 0.16f, 0.16f), Roof);
		}
		bUsingImportedMesh = true;
		return;
	}

	if (BuildingType == EBuildingType::Fort || BuildingType == EBuildingType::MedicalTent || BuildingType == EBuildingType::Graveyard)
	{
		AddDetailMesh(FVector(0.f, 0.f, Ground + 8.f), FVector(Width, Depth, 0.16f), Stone);
		if (ConstructionProgress >= 0.34f)
		{
			AddDetailMesh(FVector(0.f, Stats.Extent.Y * 0.82f, Ground + 50.f), FVector(Width * 0.9f, 0.16f, 1.1f), Timber);
			AddDetailMesh(FVector(0.f, -Stats.Extent.Y * 0.82f, Ground + 50.f), FVector(Width * 0.9f, 0.16f, 1.1f), Timber);
		}
		if (ConstructionProgress >= 0.67f)
		{
			AddDetailMesh(FVector(0.f, 0.f, Ground + Stats.Extent.Z), FVector(Width, Depth * 0.7f, 0.16f), Roof);
		}
		bUsingImportedMesh = true;
		return;
	}

	AddDetailMesh(FVector(0.f, 0.f, Ground + 8.f), FVector(Width, Depth, 0.16f), Stone);
	if (ConstructionProgress >= 0.34f)
	{
		const float WallH = FMath::Max(0.8f, Stats.Extent.Z / 70.f);
		AddDetailMesh(FVector(0.f, Stats.Extent.Y * 0.82f, Ground + 18.f + WallH * 25.f), FVector(Width * 0.92f, 0.12f, WallH), Timber);
		AddDetailMesh(FVector(0.f, -Stats.Extent.Y * 0.82f, Ground + 18.f + WallH * 25.f), FVector(Width * 0.92f, 0.12f, WallH), Timber);
		AddDetailMesh(FVector(Stats.Extent.X * 0.82f, 0.f, Ground + 18.f + WallH * 25.f), FVector(0.12f, Depth * 0.92f, WallH), Timber);
		AddDetailMesh(FVector(-Stats.Extent.X * 0.82f, 0.f, Ground + 18.f + WallH * 25.f), FVector(0.12f, Depth * 0.92f, WallH), Timber);
	}
	if (ConstructionProgress >= 0.67f)
	{
		AddDetailMesh(FVector(0.f, 0.f, Ground + Stats.Extent.Z * 1.15f), FVector(Width * 1.05f, Depth * 1.05f, 0.18f), Roof, FRotator(0.f, 0.f, 8.f));
	}
	bUsingImportedMesh = true;
}

void ABuildingActor::ApplyDamageLook()
{
	if (!bHasBeenDamaged || MaxHealth <= 0.f)
	{
		return;
	}

	const float HealthPct = FMath::Clamp(Health / MaxHealth, 0.f, 1.f);
	if (HealthPct > 0.72f)
	{
		return;
	}

	const FLinearColor Scar(0.18f, 0.12f, 0.08f);
	if (Mesh && !Mesh->bHiddenInGame)
	{
		for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
		{
			if (UMaterialInstanceDynamic* Dyn = Mesh->CreateDynamicMaterialInstance(Index))
			{
				Dyn->SetVectorParameterValue(TEXT("Tint"), FMath::Lerp(Scar, FLinearColor::White, HealthPct));
				Dyn->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(Scar, FLinearColor::White, HealthPct));
			}
		}
	}
}

void ABuildingActor::ApplyBuildingMesh()
{
	bUsingImportedMesh = false;
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(BuildingType);
	const TCHAR* MeshPath = nullptr;

	if (!bGhostPreview)
	{
		switch (BuildingType)
		{
		case EBuildingType::Headquarters:
			MeshPath = Faction == EFaction::British
				? TEXT("/Game/HoldTheLine/Buildings/BritishHeadquarters/SM_BritishHeadquarters.SM_BritishHeadquarters")
				: TEXT("/Game/HoldTheLine/Buildings/ContinentalHeadquarters/SM_ContinentalHeadquarters.SM_ContinentalHeadquarters");
			break;
		case EBuildingType::Farm:
			MeshPath = TEXT("/Game/HoldTheLine/Buildings/Farm/SM_Farm.SM_Farm");
			break;
		case EBuildingType::LumberCamp:
			MeshPath = TEXT("/Game/HoldTheLine/Buildings/LumberCamp/SM_LumberCamp.SM_LumberCamp");
			break;
		case EBuildingType::PowderMill:
			MeshPath = TEXT("/Game/HoldTheLine/Buildings/PowderMill/SM_PowderMill.SM_PowderMill");
			break;
		case EBuildingType::Barracks:
			MeshPath = TEXT("/Game/HoldTheLine/Buildings/Barracks/SM_Barracks.SM_Barracks");
			break;
		case EBuildingType::ArtilleryPark:
			MeshPath = TEXT("/Game/HoldTheLine/Buildings/ArtilleryPark/SM_ArtilleryPark.SM_ArtilleryPark");
			break;
		default:
			break;
		}
	}

	if (!bComplete && !bGhostPreview)
	{
		ApplyConstructionStages();
		return;
	}

	if (BuildingType == EBuildingType::Trench || BuildingType == EBuildingType::Fort || BuildingType == EBuildingType::MedicalTent || BuildingType == EBuildingType::Graveyard)
	{
		ApplyFortificationVisuals();
		bUsingImportedMesh = true;
		return;
	}

	ClearDetailMeshes();
	if (Mesh)
	{
		Mesh->SetHiddenInGame(false);
	}

	UStaticMesh* ImportedMesh = MeshPath ? LoadObject<UStaticMesh>(nullptr, MeshPath) : nullptr;
	if (ImportedMesh && Mesh)
	{
		Mesh->SetStaticMesh(ImportedMesh);
		const FBoxSphereBounds Bounds = ImportedMesh->GetBounds();
		const FVector MeshSize = Bounds.BoxExtent * 2.f;
		const FVector TargetSize = Stats.Extent * 2.f;
		const float ScaleX = MeshSize.X > 1.f ? TargetSize.X / MeshSize.X : 1.f;
		const float ScaleY = MeshSize.Y > 1.f ? TargetSize.Y / MeshSize.Y : 1.f;
		const float ScaleZ = MeshSize.Z > 1.f ? TargetSize.Z / MeshSize.Z : 1.f;
		const float Scale = FMath::Max(0.01f, FMath::Min3(ScaleX, ScaleY, ScaleZ));
		Mesh->SetRelativeScale3D(FVector(Scale));
		const float Bottom = (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Scale;
		Mesh->SetRelativeLocation(FVector(-Bounds.Origin.X * Scale, -Bounds.Origin.Y * Scale, -Stats.Extent.Z - Bottom));
		bUsingImportedMesh = true;
		return;
	}

	static UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Mesh && CubeMesh)
	{
		Mesh->SetStaticMesh(CubeMesh);
		Mesh->SetRelativeScale3D(Stats.Extent / 50.f);
		Mesh->SetRelativeLocation(FVector::ZeroVector);
	}
}

void ABuildingActor::ApplyFarmFields()
{
	if (BuildingType != EBuildingType::Farm || !bComplete)
	{
		return;
	}

	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(BuildingType);
	const float BuildScale = bComplete ? 1.f : FMath::Lerp(0.35f, 1.f, ConstructionProgress);
	const float Ground = -Stats.Extent.Z + 4.f;
	const FLinearColor Soil(0.28f, 0.20f, 0.10f);
	const FLinearColor Crop(0.42f, 0.52f, 0.18f);
	const FLinearColor CropDark(0.32f, 0.42f, 0.14f);
	const FVector FieldOffsets[4] = {
		FVector(250.f, 0.f, 0.f),
		FVector(-250.f, 0.f, 0.f),
		FVector(0.f, 250.f, 0.f),
		FVector(0.f, -250.f, 0.f)
	};

	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector Offset = FieldOffsets[Index] * BuildScale;
		AddDetailMesh(FVector(Offset.X, Offset.Y, Ground), FVector(2.2f * BuildScale, 2.2f * BuildScale, 0.08f), Soil);
		AddDetailMesh(FVector(Offset.X, Offset.Y, Ground + 6.f * BuildScale), FVector(1.9f * BuildScale, 0.18f, 0.10f * BuildScale), Index % 2 == 0 ? Crop : CropDark);
		AddDetailMesh(FVector(Offset.X, Offset.Y + 40.f * BuildScale, Ground + 6.f * BuildScale), FVector(1.9f * BuildScale, 0.18f, 0.10f * BuildScale), Index % 2 == 0 ? CropDark : Crop);
		AddDetailMesh(FVector(Offset.X, Offset.Y - 40.f * BuildScale, Ground + 6.f * BuildScale), FVector(1.9f * BuildScale, 0.18f, 0.10f * BuildScale), Index % 2 == 0 ? Crop : CropDark);
	}
}

void ABuildingActor::ApplyVisuals()
{
	ApplyBuildingMesh();
	ApplyFarmFields();
	ApplyDamageLook();
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!bUsingImportedMesh && Mesh && BaseMaterial)
	{
		UMaterialInstanceDynamic* Dyn = Mesh->CreateDynamicMaterialInstance(0, BaseMaterial);
		if (Dyn)
		{
			FLinearColor Color = FHoldTheLineData::GetFactionColor(Faction);
			if (!bComplete)
			{
				Color *= 0.55f;
			}
			Dyn->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
	if (SelectionRing && BaseMaterial)
	{
		UMaterialInstanceDynamic* Dyn = SelectionRing->CreateDynamicMaterialInstance(0, BaseMaterial);
		if (Dyn)
		{
			Dyn->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.85f, 0.2f));
		}
	}
}

void ABuildingActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bGhostPreview || bDestroyed)
	{
		return;
	}
	if (AHoldTheLineGameState* MatchState = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		if (MatchState->IsMatchPaused() || MatchState->IsMatchOver())
		{
			return;
		}
	}
	if (!HasAuthority())
	{
		ApplyVisuals();
		return;
	}

	if (!bComplete)
	{
		AddConstructionWork(DeltaSeconds);
		UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Construction, GetActorLocation(), FMath::FRandRange(0.9f, 1.1f));
	}

	if (bComplete && BuildingType == EBuildingType::PowderMill)
	{
		PowderTimer += DeltaSeconds;
		if (PowderTimer >= 5.f)
		{
			PowderTimer = 0.f;
			if (AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>())
			{
				GS->AddResource(Faction, EResourceType::Powder, 1);
			}
		}
	}
	else
	{
		PowderTimer = 0.f;
	}

	if (bComplete && BuildingType == EBuildingType::Farm)
	{
		const int32 Workers = CountPresentWorkers();
		if (Workers > 0)
		{
			FarmTimer += DeltaSeconds;
			if (FarmTimer >= 3.f)
			{
				FarmTimer = 0.f;
				if (AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>())
				{
					GS->AddResource(Faction, EResourceType::Food, 4 * Workers);
					UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Gather, GetActorLocation());
				}
			}
		}
		else
		{
			FarmTimer = 0.f;
		}
	}

	if (bComplete && TrainQueue.Num() > 0)
	{
		const FUnitStats Stats = FHoldTheLineData::GetUnitStats(Faction, TrainQueue[0]);
		TrainProgress += DeltaSeconds;
		if (TrainProgress >= Stats.TrainTime)
		{
			const EUnitType Finished = TrainQueue[0];
			TrainQueue.RemoveAt(0);
			TrainProgress = 0.f;
			SpawnTrainedUnit(Finished);
			UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::TrainComplete, GetActorLocation());
		}
	}
}

void ABuildingActor::AddConstructionWork(float Amount)
{
	if (bComplete || bDestroyed || bGhostPreview)
	{
		return;
	}

	const float PreviousProgress = ConstructionProgress;
	ConstructionProgress = FMath::Clamp(ConstructionProgress + Amount / FMath::Max(BuildTime, 0.1f), 0.f, 1.f);
	const float PreviousCap = MaxHealth * FMath::Lerp(0.15f, 1.f, PreviousProgress);
	const float NewCap = MaxHealth * FMath::Lerp(0.15f, 1.f, ConstructionProgress);
	Health = FMath::Min(NewCap, Health + (NewCap - PreviousCap));
	if (ConstructionProgress >= 1.f)
	{
		FinishConstruction();
		UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::BuildingComplete, GetActorLocation());
	}
	else if ((PreviousProgress < 0.34f && ConstructionProgress >= 0.34f)
		|| (PreviousProgress < 0.67f && ConstructionProgress >= 0.67f))
	{
		ApplyVisuals();
	}
}

void ABuildingActor::FinishConstruction()
{
	bComplete = true;
	ConstructionProgress = 1.f;
	if (!bHasBeenDamaged)
	{
		Health = MaxHealth;
	}
	else
	{
		Health = FMath::Clamp(Health, 1.f, MaxHealth);
	}
	ApplyVisuals();
	if (!bGhostPreview)
	{
		ClearGrassPad();
	}
}

void ABuildingActor::ClearGrassPad()
{
	if (bGhostPreview || bDestroyed)
	{
		return;
	}

	const FVector Footprint = GetFootprintExtent();
	FVector Extent = Footprint;
	const float Yaw = GetActorRotation().Yaw;
	const FRotator InverseYaw(0.f, -Yaw, 0.f);
	auto ExpandFromMesh = [&](UStaticMeshComponent* Comp)
	{
		if (!Comp || Comp->bHiddenInGame || !Comp->GetStaticMesh())
		{
			return;
		}
		const FBoxSphereBounds Bounds = Comp->Bounds;
		const FVector Local = InverseYaw.RotateVector(Bounds.Origin - GetActorLocation());
		Extent.X = FMath::Max(Extent.X, FMath::Abs(Local.X) + Bounds.BoxExtent.X);
		Extent.Y = FMath::Max(Extent.Y, FMath::Abs(Local.Y) + Bounds.BoxExtent.Y);
	};
	ExpandFromMesh(Mesh);
	for (UStaticMeshComponent* Detail : DetailMeshes)
	{
		if (BuildingType == EBuildingType::Farm && Detail)
		{
			const FVector Rel = Detail->GetRelativeLocation();
			if (FMath::Abs(Rel.X) > 180.f || FMath::Abs(Rel.Y) > 180.f)
			{
				continue;
			}
		}
		ExpandFromMesh(Detail);
	}

	Extent.X = FMath::Clamp(Extent.X, Footprint.X, Footprint.X + 80.f);
	Extent.Y = FMath::Clamp(Extent.Y, Footprint.Y, Footprint.Y + 80.f);
	HoldTheLineTerrain::ClearGrassUnderFootprint(GetWorld(), GetActorLocation(), Extent, Yaw, 30.f);
	bGrassCleared = true;
	SpawnFoundationGravel();
}

void ABuildingActor::SpawnFoundationGravel()
{
	if (bGhostPreview || bDestroyed || bFoundationSpawned)
	{
		return;
	}

	const FVector Footprint = GetFootprintExtent();
	FVector Extent = Footprint;
	const float Yaw = GetActorRotation().Yaw;
	const FRotator InverseYaw(0.f, -Yaw, 0.f);
	auto ExpandFromMesh = [&](UStaticMeshComponent* Comp)
	{
		if (!Comp || Comp->bHiddenInGame || !Comp->GetStaticMesh())
		{
			return;
		}
		const FBoxSphereBounds Bounds = Comp->Bounds;
		const FVector Local = InverseYaw.RotateVector(Bounds.Origin - GetActorLocation());
		Extent.X = FMath::Max(Extent.X, FMath::Abs(Local.X) + Bounds.BoxExtent.X);
		Extent.Y = FMath::Max(Extent.Y, FMath::Abs(Local.Y) + Bounds.BoxExtent.Y);
	};
	ExpandFromMesh(Mesh);
	for (UStaticMeshComponent* Detail : DetailMeshes)
	{
		if (BuildingType == EBuildingType::Farm && Detail)
		{
			const FVector Rel = Detail->GetRelativeLocation();
			if (FMath::Abs(Rel.X) > 180.f || FMath::Abs(Rel.Y) > 180.f)
			{
				continue;
			}
		}
		ExpandFromMesh(Detail);
	}

	Extent.X = FMath::Clamp(Extent.X, Footprint.X, Footprint.X + 80.f);
	Extent.Y = FMath::Clamp(Extent.Y, Footprint.Y, Footprint.Y + 80.f);
	HoldTheLineTerrain::SpawnFoundationGravel(GetWorld(), GetActorLocation(), Extent, Yaw, 8.f, 42.f);
	bFoundationSpawned = true;
}

bool ABuildingActor::CanSetRallyPoint() const
{
	return bComplete && !bDestroyed && !bGhostPreview
		&& (BuildingType == EBuildingType::Barracks || BuildingType == EBuildingType::ArtilleryPark || BuildingType == EBuildingType::MedicalTent);
}

void ABuildingActor::SetRallyPoint(const FVector& Location)
{
	if (!CanSetRallyPoint())
	{
		return;
	}

	const FUnitStats UnitStats = FHoldTheLineData::GetUnitStats(Faction, EUnitType::Line);
	RallyPoint = HoldTheLineTerrain::SnapToGround(GetWorld(), Location, UnitStats.CapsuleHalfHeight);
	bHasRallyPoint = true;
}

bool ABuildingActor::QueueTrain(EUnitType UnitType)
{
	if (!bComplete || bDestroyed || !FHoldTheLineData::CanTrain(BuildingType, UnitType))
	{
		return false;
	}
	if (TrainQueue.Num() >= 5)
	{
		return false;
	}

	AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>();
	if (!GS)
	{
		return false;
	}

	if (UnitType == EUnitType::Medic && CountAssignedMedics() >= 2)
	{
		return false;
	}

	const int32 SoldierCost = FHoldTheLineData::GetTrainSoldierCost(UnitType);
	if (!GS->CanAddSoldiers(Faction, SoldierCost))
	{
		return false;
	}

	const FUnitStats Stats = FHoldTheLineData::GetUnitStats(Faction, UnitType);
	if (!GS->Spend(Faction, Stats.TrainCost))
	{
		return false;
	}

	TrainQueue.Add(UnitType);
	return true;
}

AUnitCharacter* ABuildingActor::SpawnOneTrainedUnit(EUnitType UnitType, const FVector& Location)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	AUnitCharacter* Unit = World->SpawnActor<AUnitCharacter>(AUnitCharacter::StaticClass(), Location, GetActorRotation(), Params);
	if (Unit)
	{
		Unit->InitializeUnit(Faction, UnitType);
		if (UnitType == EUnitType::Medic)
		{
			Unit->SetHomeTent(this);
		}
		if (bHasRallyPoint)
		{
			Unit->IssueMove(RallyPoint, false);
		}
	}
	return Unit;
}

void ABuildingActor::SpawnTrainedUnit(EUnitType UnitType)
{
	const FVector SpawnLocation = GetSpawnLocation();
	const int32 SpawnCount = (UnitType == EUnitType::Specialist) ? 2 : 1;
	const FVector Right = GetActorRightVector();
	for (int32 Index = 0; Index < SpawnCount; ++Index)
	{
		const FVector Offset = SpawnCount > 1 ? Right * ((Index == 0) ? -55.f : 55.f) : FVector::ZeroVector;
		AUnitCharacter* Unit = SpawnOneTrainedUnit(UnitType, SpawnLocation + Offset);
		if (Unit && bHasRallyPoint && SpawnCount > 1)
		{
			Unit->IssueMove(RallyPoint + Offset, false);
		}
	}
}

void ABuildingActor::ApplyDamageAmount(float Amount)
{
	if (bDestroyed || bGhostPreview)
	{
		return;
	}
	if (Amount > 0.f)
	{
		bHasBeenDamaged = true;
		UHoldTheLineAudio::PlayCue(this, EHoldTheLineSound::Hit, GetActorLocation(), 0.88f);
	}
	Health -= Amount;
	if (Health <= 0.f)
	{
		HandleDestroyed();
	}
	else
	{
		ApplyVisuals();
	}
}

bool ABuildingActor::Demolish()
{
	if (bDestroyed || bGhostPreview || BuildingType == EBuildingType::Headquarters)
	{
		return false;
	}

	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(BuildingType);
		const float RefundScale = bComplete ? 0.5f : 0.75f;
		GS->AddResource(Faction, EResourceType::Timber, FMath::RoundToInt(Stats.Cost.Timber * RefundScale));
		GS->AddResource(Faction, EResourceType::Food, FMath::RoundToInt(Stats.Cost.Food * RefundScale));
		GS->AddResource(Faction, EResourceType::Powder, FMath::RoundToInt(Stats.Cost.Powder * RefundScale));
	}

	HandleDestroyed();
	return true;
}

void ABuildingActor::HandleDestroyed()
{
	bDestroyed = true;
	Health = 0.f;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);

	if (BuildingType == EBuildingType::Headquarters)
	{
		if (AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>())
		{
			GS->NotifyHeadquartersDestroyed(Faction);
		}
	}

	Destroy();
}

void ABuildingActor::SetSelected(bool bSelectedIn)
{
	bSelected = bSelectedIn;
	if (SelectionRing)
	{
		SelectionRing->SetHiddenInGame(!bSelected);
	}
}

bool ABuildingActor::CanAssignWorkers() const
{
	return bComplete && !bDestroyed && !bGhostPreview;
}

int32 ABuildingActor::CountAssignedMedics() const
{
	int32 Count = 0;
	for (const EUnitType QueuedType : TrainQueue)
	{
		if (QueuedType == EUnitType::Medic)
		{
			++Count;
		}
	}
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		for (AUnitCharacter* Unit : GS->GetUnits())
		{
			if (IsValid(Unit) && Unit->IsMedic() && Unit->GetHomeTent() == this && (!Unit->IsDead() || Unit->IsDowned()))
			{
				++Count;
			}
		}
	}
	return Count;
}

int32 ABuildingActor::CountAssignedWorkers() const
{
	int32 Count = 0;
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		for (AUnitCharacter* Unit : GS->GetUnits())
		{
			if (IsValid(Unit) && !Unit->IsDead() && Unit->IsWorker() && Unit->GetWorkTarget() == this)
			{
				++Count;
			}
		}
	}
	return Count;
}

int32 ABuildingActor::CountPresentWorkers() const
{
	int32 Count = 0;
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		for (AUnitCharacter* Unit : GS->GetUnits())
		{
			if (IsValid(Unit) && !Unit->IsDead() && Unit->IsWorker() && Unit->GetWorkTarget() == this
				&& FVector::Dist2D(Unit->GetActorLocation(), GetActorLocation()) <= 420.f)
			{
				++Count;
			}
		}
	}
	return Count;
}

FVector ABuildingActor::GetFootprintExtent() const
{
	return CollisionBox ? CollisionBox->GetScaledBoxExtent() : FHoldTheLineData::GetBuildingStats(BuildingType).Extent;
}

FVector ABuildingActor::GetDropOffLocation() const
{
	return GetActorLocation() + GetActorForwardVector() * (CollisionBox->GetScaledBoxExtent().X + 80.f);
}

FVector ABuildingActor::GetSpawnLocation() const
{
	const FVector Offset = GetActorLocation() + GetActorForwardVector() * (CollisionBox->GetScaledBoxExtent().X + 140.f);
	const FUnitStats UnitStats = FHoldTheLineData::GetUnitStats(Faction, EUnitType::Worker);
	return HoldTheLineTerrain::SnapToGround(GetWorld(), Offset, UnitStats.CapsuleHalfHeight);
}
