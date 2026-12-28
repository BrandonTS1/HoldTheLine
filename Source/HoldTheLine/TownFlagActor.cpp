#include "TownFlagActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TerrainGround.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

ATownFlagActor::ATownFlagActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	PoleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PoleMesh"));
	SetRootComponent(PoleMesh);
	PoleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	FlagMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FlagMesh"));
	FlagMesh->SetupAttachment(PoleMesh);
	FlagMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CylinderMesh.Succeeded())
	{
		PoleMesh->SetStaticMesh(CylinderMesh.Object);
	}
	if (CubeMesh.Succeeded())
	{
		FlagMesh->SetStaticMesh(CubeMesh.Object);
	}

	PoleMesh->SetRelativeScale3D(FVector(0.22f, 0.22f, 5.0f));
	FlagMesh->SetRelativeScale3D(FVector(0.12f, 2.3f, 1.35f));
}

void ATownFlagActor::InitializeFlag(int32 InTownIndex, const FVector& TownCenter)
{
	TownIndex = InTownIndex;
	const FVector Location = HoldTheLineTerrain::SnapToGround(GetWorld(), TownCenter + FVector(0.f, 1120.f, 0.f), 250.f);
	SetActorLocation(Location);
	SetActorRotation(FRotator(0.f, 35.f, 0.f));
	OwnerFaction = EFaction::Neutral;
	RaiseAlpha = 0.f;
	TargetRaiseAlpha = 0.f;
	bMaterialsApplied = false;
	ApplyFlagMaterials();
	ApplyFlagPose();
}

void ATownFlagActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATownFlagActor, OwnerFaction);
	DOREPLIFETIME(ATownFlagActor, TownIndex);
	DOREPLIFETIME(ATownFlagActor, bRaised);
}

void ATownFlagActor::OnRep_FlagState()
{
	bMaterialsApplied = false;
	ApplyFlagMaterials();
	TargetRaiseAlpha = bRaised ? 1.f : 0.f;
	ApplyFlagPose();
}

void ATownFlagActor::SetOwnerFaction(EFaction NewOwner)
{
	if (OwnerFaction == NewOwner && bMaterialsApplied)
	{
		return;
	}
	OwnerFaction = NewOwner;
	bMaterialsApplied = false;
	ApplyFlagMaterials();
	ApplyFlagPose();
}

void ATownFlagActor::SetRaised(bool bInRaised)
{
	bRaised = bInRaised;
	TargetRaiseAlpha = bRaised ? 1.f : 0.f;
}

void ATownFlagActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	RaiseAlpha = FMath::FInterpConstantTo(RaiseAlpha, TargetRaiseAlpha, DeltaSeconds, 0.85f);
	ApplyFlagPose();
}

void ATownFlagActor::ApplyFlagPose()
{
	const float FlagZ = FMath::Lerp(-160.f, 160.f, RaiseAlpha);
	if (FlagMesh)
	{
		FlagMesh->SetRelativeLocation(FVector(0.f, 120.f, FlagZ));
		FlagMesh->SetHiddenInGame(false);
	}
}

void ATownFlagActor::ApplyFlagMaterials()
{
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMaterial)
	{
		return;
	}

	if (PoleMesh)
	{
		if (UMaterialInstanceDynamic* Dyn = PoleMesh->CreateDynamicMaterialInstance(0, BaseMaterial))
		{
			Dyn->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.22f, 0.14f));
		}
	}

	if (FlagMesh)
	{
		FLinearColor Color(0.55f, 0.55f, 0.52f);
		if (OwnerFaction == EFaction::Continental)
		{
			Color = FLinearColor(0.18f, 0.32f, 0.62f);
		}
		else if (OwnerFaction == EFaction::British)
		{
			Color = FLinearColor(0.62f, 0.12f, 0.12f);
		}
		if (UMaterialInstanceDynamic* Dyn = FlagMesh->CreateDynamicMaterialInstance(0, BaseMaterial))
		{
			Dyn->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
	bMaterialsApplied = true;
}
