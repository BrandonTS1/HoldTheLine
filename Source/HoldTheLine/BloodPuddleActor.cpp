#include "BloodPuddleActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

int32 ABloodPuddleActor::LivePuddleCount = 0;

ABloodPuddleActor::ABloodPuddleActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;

	PuddleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PuddleMesh"));
	SetRootComponent(PuddleMesh);
	PuddleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PuddleMesh->SetCastShadow(false);

	SplashMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SplashMesh"));
	SplashMesh->SetupAttachment(PuddleMesh);
	SplashMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SplashMesh->SetCastShadow(false);

	StainMeshB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StainMeshB"));
	StainMeshB->SetupAttachment(PuddleMesh);
	StainMeshB->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StainMeshB->SetCastShadow(false);

	StainMeshC = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StainMeshC"));
	StainMeshC->SetupAttachment(PuddleMesh);
	StainMeshC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StainMeshC->SetCastShadow(false);

	CoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoreMesh"));
	CoreMesh->SetupAttachment(PuddleMesh);
	CoreMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CoreMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		PuddleMesh->SetStaticMesh(CylinderMesh.Object);
		SplashMesh->SetStaticMesh(CylinderMesh.Object);
		StainMeshB->SetStaticMesh(CylinderMesh.Object);
		StainMeshC->SetStaticMesh(CylinderMesh.Object);
		CoreMesh->SetStaticMesh(CylinderMesh.Object);
	}
}

bool ABloodPuddleActor::CanSpawnPuddle()
{
	return LivePuddleCount < MaxLivePuddles;
}

void ABloodPuddleActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABloodPuddleActor, PuddleRadius);
}

void ABloodPuddleActor::BeginPlay()
{
	Super::BeginPlay();
	if (!bCountedLive)
	{
		++LivePuddleCount;
		bCountedLive = true;
	}
	ApplyPuddleVisuals();
	SpawnDroplets();
}

void ABloodPuddleActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bCountedLive)
	{
		LivePuddleCount = FMath::Max(0, LivePuddleCount - 1);
		bCountedLive = false;
	}
	Super::EndPlay(EndPlayReason);
}

void ABloodPuddleActor::InitPuddle(float Radius)
{
	PuddleRadius = FMath::Clamp(Radius, 16.f, 56.f);
	ApplyPuddleVisuals();
}

void ABloodPuddleActor::OnRep_Puddle()
{
	ApplyPuddleVisuals();
}

UStaticMeshComponent* ABloodPuddleActor::MakeBloodMesh(const FName& Name, UStaticMesh* MeshAsset)
{
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
	Comp->SetupAttachment(RootComponent);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(false);
	Comp->SetStaticMesh(MeshAsset);
	Comp->RegisterComponent();
	return Comp;
}

UMaterialInstanceDynamic* ABloodPuddleActor::MakeBloodMID(UStaticMeshComponent* MeshComp, const FLinearColor& Color, float Opacity)
{
	if (!MeshComp)
	{
		return nullptr;
	}

	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMaterial)
	{
		BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HoldTheLine/FX/M_MusketSmoke.M_MusketSmoke"));
	}
	if (!BaseMaterial)
	{
		return nullptr;
	}

	if (UMaterialInstanceDynamic* MID = MeshComp->CreateDynamicMaterialInstance(0, BaseMaterial))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Opacity"), Opacity);
		return MID;
	}
	return nullptr;
}

void ABloodPuddleActor::ApplyPuddleVisuals()
{
	const float SafeRadius = FMath::Max(16.f, PuddleRadius);
	const bool bDeath = SafeRadius >= 32.f;
	const float Grow = FMath::Lerp(0.35f, 1.f, FMath::Clamp(StainGrow, 0.f, 1.f));
	const bool bNeedMaterials = PuddleMesh && !Cast<UMaterialInstanceDynamic>(PuddleMesh->GetMaterial(0));

	if (PuddleMesh)
	{
		PuddleMesh->SetWorldScale3D(FVector((SafeRadius / 50.f) * Grow * 1.28f, (SafeRadius / 50.f) * Grow * 0.96f, 0.028f));
		if (bNeedMaterials)
		{
			MakeBloodMID(PuddleMesh, FLinearColor(0.28f, 0.018f, 0.012f), 0.96f);
		}
	}
	if (SplashMesh)
	{
		SplashMesh->SetRelativeLocation(FVector(16.f, -12.f, 1.4f));
		SplashMesh->SetRelativeScale3D(FVector(0.62f * Grow, 0.34f * Grow, 0.55f));
		if (bNeedMaterials)
		{
			MakeBloodMID(SplashMesh, FLinearColor(0.24f, 0.015f, 0.012f), 0.92f);
		}
	}
	if (StainMeshB)
	{
		StainMeshB->SetRelativeLocation(FVector(-14.f, 11.f, 1.1f));
		StainMeshB->SetRelativeRotation(FRotator(0.f, 38.f, 0.f));
		StainMeshB->SetRelativeScale3D(FVector((bDeath ? 0.58f : 0.42f) * Grow, (bDeath ? 0.30f : 0.24f) * Grow, 0.5f));
		if (bNeedMaterials)
		{
			MakeBloodMID(StainMeshB, FLinearColor(0.27f, 0.018f, 0.012f), 0.9f);
		}
	}
	if (StainMeshC)
	{
		StainMeshC->SetRelativeLocation(FVector(8.f, 18.f, 1.0f));
		StainMeshC->SetRelativeRotation(FRotator(0.f, -52.f, 0.f));
		StainMeshC->SetRelativeScale3D(FVector((bDeath ? 0.40f : 0.28f) * Grow, (bDeath ? 0.22f : 0.16f) * Grow, 0.45f));
		if (bNeedMaterials)
		{
			MakeBloodMID(StainMeshC, FLinearColor(0.20f, 0.012f, 0.01f), 0.88f);
		}
	}
	if (CoreMesh)
	{
		CoreMesh->SetRelativeLocation(FVector(2.f, -3.f, 1.6f));
		CoreMesh->SetRelativeScale3D(FVector(0.48f * Grow, 0.40f * Grow, 0.7f));
		if (bNeedMaterials)
		{
			MakeBloodMID(CoreMesh, FLinearColor(0.42f, 0.03f, 0.02f), 0.97f);
		}
	}
}

void ABloodPuddleActor::SpawnDroplets()
{
	if (DropletMeshes.Num() > 0)
	{
		return;
	}

	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (!SphereMesh)
	{
		return;
	}

	const bool bDeath = PuddleRadius >= 32.f;
	const int32 Count = bDeath ? 11 : 7;
	SprayDuration = bDeath ? 0.64f : 0.48f;
	DropletVelocity.Reset();
	DropletOrigin.Reset();

	for (int32 i = 0; i < Count; ++i)
	{
		UStaticMeshComponent* Drop = MakeBloodMesh(*FString::Printf(TEXT("Droplet_%d"), i), SphereMesh);
		const float Scale = FMath::FRandRange(bDeath ? 0.07f : 0.05f, bDeath ? 0.12f : 0.085f);
		Drop->SetRelativeLocation(FVector(FMath::FRandRange(-6.f, 6.f), FMath::FRandRange(-6.f, 6.f), FMath::FRandRange(28.f, 52.f)));
		Drop->SetWorldScale3D(FVector(Scale));
		MakeBloodMID(Drop, FLinearColor(0.62f, 0.05f, 0.035f), 0.96f);
		DropletMeshes.Add(Drop);
		DropletOrigin.Add(Drop->GetRelativeLocation());
		DropletVelocity.Add(FVector(
			FMath::FRandRange(-70.f, 70.f),
			FMath::FRandRange(-70.f, 70.f),
			FMath::FRandRange(40.f, bDeath ? 130.f : 95.f)));
	}

	bSprayActive = true;
	SprayAge = 0.f;
	StainGrow = 0.45f;
	ApplyPuddleVisuals();
}

void ABloodPuddleActor::UpdateSpray(float DeltaSeconds)
{
	if (!bSprayActive)
	{
		return;
	}

	SprayAge += DeltaSeconds;
	StainGrow = FMath::Clamp(0.45f + SprayAge / 0.28f, 0.45f, 1.f);
	ApplyPuddleVisuals();

	const float Alpha = FMath::Clamp(SprayAge / SprayDuration, 0.f, 1.f);
	for (int32 i = 0; i < DropletMeshes.Num(); ++i)
	{
		UStaticMeshComponent* Drop = DropletMeshes[i];
		if (!Drop)
		{
			continue;
		}
		if (DropletVelocity.IsValidIndex(i))
		{
			DropletVelocity[i].Z -= 420.f * DeltaSeconds;
			Drop->AddWorldOffset(DropletVelocity[i] * DeltaSeconds, false);
		}
		const float Scale = Drop->GetComponentScale().X * FMath::Lerp(1.f, 0.35f, Alpha);
		Drop->SetWorldScale3D(FVector(FMath::Max(0.012f, Scale)));
		if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Drop->GetMaterial(0)))
		{
			MID->SetScalarParameterValue(TEXT("Opacity"), 0.9f * (1.f - Alpha));
		}
		if (Drop->GetComponentLocation().Z < GetActorLocation().Z + 2.f)
		{
			Drop->SetWorldScale3D(FVector(FMath::Max(0.02f, Scale * 1.6f), FMath::Max(0.02f, Scale * 1.2f), 0.012f));
			Drop->SetHiddenInGame(false);
		}
	}

	if (SprayAge >= SprayDuration)
	{
		bSprayActive = false;
		for (UStaticMeshComponent* Drop : DropletMeshes)
		{
			if (Drop)
			{
				Drop->SetHiddenInGame(true);
			}
		}
		SetActorTickEnabled(false);
	}
}

void ABloodPuddleActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateSpray(DeltaSeconds);
}
