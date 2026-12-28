#include "MusketSmokeActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

int32 AMusketSmokeActor::LivePuffCount = 0;

AMusketSmokeActor::AMusketSmokeActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetReceivesDecals(false);

	HaloMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HaloMesh"));
	HaloMesh->SetupAttachment(Mesh);
	HaloMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HaloMesh->SetCastShadow(false);
	HaloMesh->SetReceivesDecals(false);

	WispMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WispMesh"));
	WispMesh->SetupAttachment(Mesh);
	WispMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WispMesh->SetCastShadow(false);
	WispMesh->SetReceivesDecals(false);

	GroundMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GroundMesh"));
	GroundMesh->SetupAttachment(Mesh);
	GroundMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GroundMesh->SetCastShadow(false);
	GroundMesh->SetReceivesDecals(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
		HaloMesh->SetStaticMesh(SphereMesh.Object);
		WispMesh->SetStaticMesh(SphereMesh.Object);
		GroundMesh->SetStaticMesh(SphereMesh.Object);
	}
}

bool AMusketSmokeActor::CanSpawnPuff()
{
	return LivePuffCount < MaxLivePuffs;
}

void AMusketSmokeActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bCountedLive)
	{
		LivePuffCount = FMath::Max(0, LivePuffCount - 1);
		bCountedLive = false;
	}
	Super::EndPlay(EndPlayReason);
}

void AMusketSmokeActor::ApplySmokeMaterials()
{
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HoldTheLine/FX/M_MusketSmoke.M_MusketSmoke"));
	if (!BaseMaterial)
	{
		BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"));
	}
	if (!BaseMaterial)
	{
		BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	if (!BaseMaterial)
	{
		return;
	}

	auto MakeMID = [BaseMaterial](UStaticMeshComponent* Comp) -> UMaterialInstanceDynamic*
	{
		return Comp ? Comp->CreateDynamicMaterialInstance(0, BaseMaterial) : nullptr;
	};

	CoreMID = MakeMID(Mesh);
	HaloMID = MakeMID(HaloMesh);
	WispMID = MakeMID(WispMesh);
	GroundMID = MakeMID(GroundMesh);
	UpdateSmokeVisuals(0.f);
}

void AMusketSmokeActor::InitPuff(const FVector& Velocity, float StartScale, float LifeSeconds, float InGrowScale)
{
	if (!bCountedLive)
	{
		++LivePuffCount;
		bCountedLive = true;
	}

	DriftVelocity = Velocity;
	Wind = FVector(FMath::FRandRange(-18.f, 22.f), FMath::FRandRange(-16.f, 16.f), FMath::FRandRange(4.f, 12.f));
	BaseScale = StartScale;
	GrowScale = FMath::Max(1.35f, InGrowScale);
	Lifetime = FMath::Max(0.4f, LifeSeconds);
	Age = 0.f;
	SpinRate = FMath::FRandRange(-28.f, 28.f);
	Stretch = FMath::FRandRange(0.86f, 1.18f);
	SetActorScale3D(FVector(BaseScale * Stretch, BaseScale / Stretch, BaseScale * 0.92f));
	SetActorRotation(FRotator(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(0.f, 360.f), FMath::FRandRange(-8.f, 8.f)));

	if (HaloMesh)
	{
		HaloMesh->SetRelativeLocation(FVector(FMath::FRandRange(-8.f, 8.f), FMath::FRandRange(-8.f, 8.f), FMath::FRandRange(-4.f, 6.f)));
		HaloMesh->SetRelativeScale3D(FVector(1.38f, 1.22f, 1.12f));
	}
	if (WispMesh)
	{
		WispMesh->SetRelativeLocation(FVector(FMath::FRandRange(-14.f, 14.f), FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(6.f, 16.f)));
		WispMesh->SetRelativeScale3D(FVector(0.72f, 0.64f, 0.88f));
	}
	if (GroundMesh)
	{
		GroundMesh->SetRelativeLocation(FVector(FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(-18.f, -8.f)));
		GroundMesh->SetRelativeScale3D(FVector(1.72f, 1.48f, 0.42f));
	}

	ApplySmokeMaterials();
}

void AMusketSmokeActor::UpdateSmokeVisuals(float Alpha)
{
	const float FadeIn = FMath::Clamp(Alpha / 0.12f, 0.f, 1.f);
	const float FadeOut = 1.f - FMath::SmoothStep(0.28f, 1.f, Alpha);
	const float Density = FadeIn * FadeOut;
	const FLinearColor Fresh = bFlash ? FLinearColor(1.f, 0.74f, 0.28f) : FLinearColor(0.78f, 0.76f, 0.70f);
	const FLinearColor Aged = bFlash ? FLinearColor(0.72f, 0.42f, 0.16f) : FLinearColor(0.34f, 0.35f, 0.32f);
	const FLinearColor Color = FMath::Lerp(Fresh, Aged, Alpha);

	if (CoreMID)
	{
		CoreMID->SetVectorParameterValue(TEXT("Color"), Color * (bFlash ? 1.f : 0.86f));
		CoreMID->SetScalarParameterValue(TEXT("Opacity"), (bFlash ? 0.90f : 0.74f) * Density);
	}
	if (HaloMID)
	{
		HaloMID->SetVectorParameterValue(TEXT("Color"), Color * 0.92f);
		HaloMID->SetScalarParameterValue(TEXT("Opacity"), (bFlash ? 0.42f : 0.40f) * Density);
	}
	if (WispMID)
	{
		WispMID->SetVectorParameterValue(TEXT("Color"), Color * 1.04f);
		WispMID->SetScalarParameterValue(TEXT("Opacity"), (bFlash ? 0.28f : 0.30f) * Density);
	}
	if (GroundMID)
	{
		GroundMID->SetVectorParameterValue(TEXT("Color"), Color * 0.72f);
		GroundMID->SetScalarParameterValue(TEXT("Opacity"), (bFlash ? 0.18f : 0.38f) * Density);
	}
}

void AMusketSmokeActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float Alpha = FMath::Clamp(Age / Lifetime, 0.f, 1.f);

	DriftVelocity += Wind * DeltaSeconds;
	DriftVelocity.Z += (bFlash ? 8.f : 22.f) * DeltaSeconds;
	AddActorWorldOffset(DriftVelocity * DeltaSeconds, false);
	DriftVelocity *= FMath::Clamp(1.f - DeltaSeconds * 0.55f, 0.28f, 1.f);
	AddActorWorldRotation(FRotator(SpinRate * 0.25f * DeltaSeconds, SpinRate * DeltaSeconds, SpinRate * 0.15f * DeltaSeconds));

	const float Expand = FMath::InterpEaseOut(1.f, GrowScale, Alpha, 1.6f);
	const float Flatten = FMath::Lerp(0.92f, 1.18f, Alpha);
	SetActorScale3D(FVector(BaseScale * Stretch * Expand, BaseScale / Stretch * Expand * 0.96f, BaseScale * Flatten * Expand * 0.84f));

	if (WispMesh)
	{
		WispMesh->AddLocalOffset(FVector(6.f, -3.f, 10.f) * DeltaSeconds);
	}

	UpdateSmokeVisuals(Alpha);

	if (Age >= Lifetime)
	{
		Destroy();
	}
}

void AMusketSmokeActor::SetFlash(bool bInFlash)
{
	bFlash = bInFlash;
	if (HaloMesh)
	{
		HaloMesh->SetHiddenInGame(bFlash);
	}
	if (WispMesh)
	{
		WispMesh->SetHiddenInGame(bFlash);
	}
	if (GroundMesh)
	{
		GroundMesh->SetHiddenInGame(bFlash);
	}
	UpdateSmokeVisuals(0.f);
}
