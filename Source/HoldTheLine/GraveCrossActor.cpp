#include "GraveCrossActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AGraveCrossActor::AGraveCrossActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;

	PostMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PostMesh"));
	SetRootComponent(PostMesh);
	PostMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PostMesh->SetCastShadow(true);

	BarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarMesh"));
	BarMesh->SetupAttachment(PostMesh);
	BarMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BarMesh->SetCastShadow(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		PostMesh->SetStaticMesh(CubeMesh.Object);
		BarMesh->SetStaticMesh(CubeMesh.Object);
	}
}

void AGraveCrossActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyCrossVisuals();
}

void AGraveCrossActor::InitCross()
{
	ApplyCrossVisuals();
}

void AGraveCrossActor::ApplyCrossVisuals()
{
	if (PostMesh)
	{
		PostMesh->SetWorldScale3D(FVector(0.08f, 0.08f, 0.62f));
	}
	if (BarMesh)
	{
		BarMesh->SetRelativeLocation(FVector(0.f, 0.f, 18.f));
		BarMesh->SetRelativeScale3D(FVector(3.4f, 1.f, 0.16f));
	}

	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMaterial)
	{
		return;
	}

	const FLinearColor Wood(0.32f, 0.20f, 0.09f);
	if (PostMesh)
	{
		if (UMaterialInstanceDynamic* PostMat = PostMesh->CreateDynamicMaterialInstance(0, BaseMaterial))
		{
			PostMat->SetVectorParameterValue(TEXT("Color"), Wood);
		}
	}
	if (BarMesh)
	{
		if (UMaterialInstanceDynamic* BarMat = BarMesh->CreateDynamicMaterialInstance(0, BaseMaterial))
		{
			BarMat->SetVectorParameterValue(TEXT("Color"), Wood);
		}
	}
}
