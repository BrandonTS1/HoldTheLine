#include "CannonCraterActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

ACannonCraterActor::ACannonCraterActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;

	PitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PitMesh"));
	SetRootComponent(PitMesh);
	PitMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PitMesh->SetCastShadow(false);

	RimMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RimMesh"));
	RimMesh->SetupAttachment(PitMesh);
	RimMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RimMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		PitMesh->SetStaticMesh(CylinderMesh.Object);
		RimMesh->SetStaticMesh(CylinderMesh.Object);
	}
}

void ACannonCraterActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACannonCraterActor, CraterRadius);
}

void ACannonCraterActor::OnRep_Radius()
{
	InitCrater(CraterRadius);
}

void ACannonCraterActor::InitCrater(float Radius)
{
	CraterRadius = Radius;
	const float SafeRadius = FMath::Max(40.f, Radius);
	PitMesh->SetWorldScale3D(FVector(SafeRadius / 50.f, SafeRadius / 50.f, 0.08f));
	RimMesh->SetRelativeLocation(FVector(0.f, 0.f, 8.f));
	RimMesh->SetRelativeScale3D(FVector(1.28f, 1.28f, 0.35f));

	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMaterial)
	{
		return;
	}

	if (UMaterialInstanceDynamic* PitMat = PitMesh->CreateDynamicMaterialInstance(0, BaseMaterial))
	{
		PitMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.07f, 0.05f, 0.03f));
	}
	if (UMaterialInstanceDynamic* RimMat = RimMesh->CreateDynamicMaterialInstance(0, BaseMaterial))
	{
		RimMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.20f, 0.11f));
	}
}
