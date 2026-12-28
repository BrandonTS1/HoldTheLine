#include "ResourceNode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TerrainGround.h"
#include "Net/UnrealNetwork.h"

AResourceNode::AResourceNode()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Mesh->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CylinderMesh.Object);
	}
}

void AResourceNode::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AResourceNode, ResourceType);
	DOREPLIFETIME(AResourceNode, Remaining);
}

void AResourceNode::OnRep_NodeState()
{
	if (Remaining <= 0)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		return;
	}
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	ApplyVisuals();
}

void AResourceNode::BeginPlay()
{
	Super::BeginPlay();
	ApplyVisuals();
}

void AResourceNode::InitializeNode(EResourceType InType, int32 InAmount)
{
	ResourceType = InType;
	Remaining = InAmount;
	SetActorLocation(HoldTheLineTerrain::SnapToGround(GetWorld(), GetActorLocation(), 0.f), false);
	ApplyVisuals();
}

UStaticMesh* AResourceNode::LoadResourceMesh() const
{
	const uint32 Hash = GetTypeHash(GetActorLocation());
	const TCHAR* Path = nullptr;

	switch (ResourceType)
	{
	case EResourceType::Timber:
	{
		Path = TEXT("/Game/HighPoly_Tree_Model/Meshes/SM_HP_Tree.SM_HP_Tree");
		break;
	}
	case EResourceType::Food:
		Path = (Hash & 1)
			? TEXT("/Game/HoldTheLine/Resources/Food/SM_WheatCrop.SM_WheatCrop")
			: TEXT("/Game/HoldTheLine/Resources/Food/SM_CornCrop.SM_CornCrop");
		break;
	default:
		Path = (Hash & 1)
			? TEXT("/Game/HoldTheLine/Resources/Powder/SM_PowderBarrel.SM_PowderBarrel")
			: TEXT("/Game/HoldTheLine/Resources/Powder/SM_PowderCrate.SM_PowderCrate");
		break;
	}

	return Path ? LoadObject<UStaticMesh>(nullptr, Path) : nullptr;
}

float AResourceNode::GetTargetHeight() const
{
	switch (ResourceType)
	{
	case EResourceType::Timber: return 980.f;
	case EResourceType::Food: return 160.f;
	default: return 150.f;
	}
}

void AResourceNode::ApplyVisuals()
{
	if (!Mesh)
	{
		return;
	}

	if (UStaticMesh* ImportedMesh = LoadResourceMesh())
	{
		Mesh->SetStaticMesh(ImportedMesh);
		const FBoxSphereBounds Bounds = ImportedMesh->GetBounds();
		const float MeshHeight = FMath::Max(1.f, Bounds.BoxExtent.Z * 2.f);
		const float MeshWidth = FMath::Max(1.f, FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y) * 2.f);
		float Scale = GetTargetHeight() / MeshHeight;
		if (ResourceType == EResourceType::Food && MeshWidth * Scale > 280.f)
		{
			Scale = 280.f / MeshWidth;
		}
		Mesh->SetRelativeScale3D(FVector(Scale));
		const float Bottom = (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Scale;
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, -Bottom));
		Mesh->SetRelativeRotation(FRotator(0.f, FMath::Fmod(GetActorLocation().X + GetActorLocation().Y, 360.f), 0.f));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		return;
	}

	FVector Scale(1.2f, 1.2f, 2.4f);
	FLinearColor Color(0.18f, 0.38f, 0.12f);

	switch (ResourceType)
	{
	case EResourceType::Timber:
		Scale = FVector(1.1f, 1.1f, 3.2f);
		Color = FLinearColor(0.16f, 0.34f, 0.10f);
		break;
	case EResourceType::Food:
		Scale = FVector(2.4f, 2.4f, 0.35f);
		Color = FLinearColor(0.72f, 0.62f, 0.18f);
		break;
	default:
		Scale = FVector(1.3f, 1.3f, 1.1f);
		Color = FLinearColor(0.22f, 0.22f, 0.24f);
		break;
	}

	Mesh->SetRelativeScale3D(Scale);
	Mesh->SetRelativeLocation(FVector::ZeroVector);

	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMaterial)
	{
		UMaterialInstanceDynamic* Dyn = Mesh->CreateDynamicMaterialInstance(0, BaseMaterial);
		if (Dyn)
		{
			Dyn->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}

int32 AResourceNode::Harvest(int32 Requested)
{
	const int32 Taken = FMath::Clamp(Requested, 0, Remaining);
	Remaining -= Taken;
	if (Remaining <= 0)
	{
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
	}
	else if (Mesh)
	{
		ApplyVisuals();
		const float Ratio = FMath::Clamp(Remaining / 400.f, 0.45f, 1.f);
		Mesh->SetRelativeScale3D(Mesh->GetRelativeScale3D() * Ratio);
		const FBoxSphereBounds Bounds = Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetBounds() : FBoxSphereBounds();
		const float Bottom = (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Mesh->GetRelativeScale3D().Z;
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, -Bottom));
	}
	return Taken;
}

FVector AResourceNode::GetWorkLocation() const
{
	if (ResourceType == EResourceType::Timber)
	{
		const FVector Camp = GetActorLocation().X < 0.f ? FVector(-5000.f, -5000.f, 0.f) : FVector(5000.f, 5000.f, 0.f);
		const FVector Dir = (Camp - GetActorLocation()).GetSafeNormal2D();
		return GetActorLocation() + Dir * 260.f;
	}
	return GetActorLocation();
}
