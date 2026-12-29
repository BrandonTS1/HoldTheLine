#include "TerrainGround.h"
#include "HoldTheLine.h"
#include "HoldTheLineGameState.h"
#include "BuildingActor.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "StaticMeshResources.h"
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "ProceduralMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/SkeletalMeshActor.h"

namespace
{
	float Fade(float T)
	{
		return T * T * (3.f - 2.f * T);
	}

	struct FTownPad
	{
		float X;
		float Y;
		float Radius;
		float Height;
	};

	const FTownPad TownPads[] = {
		{ -9200.f, 1800.f, 980.f, 22.f },
		{ -1800.f, 9200.f, 980.f, 22.f },
		{ 8600.f, -2200.f, 980.f, 22.f },
		{ 1800.f, -9000.f, 980.f, 22.f },
		{ -7800.f, -8800.f, 980.f, 22.f },
		{ 9000.f, 8200.f, 980.f, 22.f },
		{ -3200.f, 4200.f, 860.f, 22.f },
		{ 3800.f, -3600.f, 860.f, 22.f },
		{ 0.f, 0.f, 1100.f, 20.f }
	};

	float RoadDistance(float X, float Y)
	{
		return FMath::Abs(X - Y) / 1.41421356f;
	}

	float CrossDistance(float X, float Y)
	{
		return FMath::Abs(X + Y) / 1.41421356f;
	}

	bool NearPad(float X, float Y, float Radius)
	{
		if (FVector2D::Distance(FVector2D(X, Y), FVector2D(-5000.f, -5000.f)) < Radius
			|| FVector2D::Distance(FVector2D(X, Y), FVector2D(5000.f, 5000.f)) < Radius)
		{
			return true;
		}
		return false;
	}

	uint32 GrassHash(uint32 Value)
	{
		Value ^= Value >> 16;
		Value *= 0x7feb352du;
		Value ^= Value >> 15;
		Value *= 0x846ca68bu;
		Value ^= Value >> 16;
		return Value;
	}

	float GrassHash01(uint32 Value)
	{
		return float(GrassHash(Value) & 0x00ffffffu) / 16777215.f;
	}
}

float HoldTheLineTerrain::GetHeight(float X, float Y)
{
	float Height = 0.f;
	Height += 110.f * FMath::Sin(X * 0.00019f) * FMath::Cos(Y * 0.00016f);
	Height += 70.f * FMath::Sin(X * 0.00011f + Y * 0.00014f + 0.8f);
	Height += 40.f * FMath::Sin(X * 0.00041f + 1.3f) * FMath::Sin(Y * 0.00037f + 0.4f);
	Height += 22.f * FMath::Sin((X - Y) * 0.00053f);

	const float Road = RoadDistance(X, Y);
	const float RoadT = Fade(FMath::Clamp(1.f - Road / 520.f, 0.f, 1.f)) * 0.72f;
	Height = Height * (1.f - RoadT) + 18.f * RoadT;
	const float Cross = CrossDistance(X, Y);
	const float CrossT = Fade(FMath::Clamp(1.f - Cross / 380.f, 0.f, 1.f)) * 0.55f;
	Height = Height * (1.f - CrossT) + 18.f * CrossT;

	const TArray<FVector> Pads = {
		FVector(-5000.f, -5000.f, 1600.f),
		FVector(5000.f, 5000.f, 1600.f)
	};
	const TArray<float> Targets = { 24.f, 24.f };
	for (int32 i = 0; i < Pads.Num(); ++i)
	{
		const float Dist = FVector2D::Distance(FVector2D(X, Y), FVector2D(Pads[i].X, Pads[i].Y));
		const float PadT = Fade(FMath::Clamp(1.f - Dist / Pads[i].Z, 0.f, 1.f));
		Height = Height * (1.f - PadT) + Targets[i] * PadT;
	}
	for (const FTownPad& Town : TownPads)
	{
		const float Dist = FVector2D::Distance(FVector2D(X, Y), FVector2D(Town.X, Town.Y));
		const float PadT = Fade(FMath::Clamp(1.f - Dist / Town.Radius, 0.f, 1.f));
		Height = Height * (1.f - PadT) + Town.Height * PadT;
	}
	return Height;
}

float HoldTheLineTerrain::GetGroundHeight(const UWorld* World, float X, float Y)
{
	(void)World;
	return GetHeight(X, Y);
}

FVector HoldTheLineTerrain::SnapToGround(const UWorld* World, const FVector& Location, float HeightOffset)
{
	return FVector(Location.X, Location.Y, GetGroundHeight(World, Location.X, Location.Y) + HeightOffset);
}

AActor* HoldTheLineTerrain::SpawnMassachusettsTerrain(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsWithTag(World, TEXT("ColonyTerrain"), Existing);
	if (Existing.Num() > 0)
	{
		AActor* ExistingGround = Existing[0];
		if (UProceduralMeshComponent* ExistingMesh = ExistingGround ? ExistingGround->FindComponentByClass<UProceduralMeshComponent>() : nullptr)
		{
			if (ExistingMesh->GetNumSections() > 0)
			{
				return ExistingGround;
			}
		}
		if (ExistingGround)
		{
			ExistingGround->Destroy();
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (World->WorldType == EWorldType::Editor)
	{
		Params.ObjectFlags |= RF_Transient;
	}
	AActor* Ground = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (!Ground)
	{
		return nullptr;
	}

	Ground->Tags.Add(TEXT("ColonyTerrain"));
	USceneComponent* Root = NewObject<USceneComponent>(Ground, TEXT("TerrainRoot"));
	Ground->SetRootComponent(Root);
	Root->RegisterComponent();

	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(Ground, TEXT("TerrainMesh"));
	Mesh->SetupAttachment(Root);
	Mesh->RegisterComponent();
	Mesh->bUseAsyncCooking = false;
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCanEverAffectNavigation(true);

	const int32 Res = GridResolution;
	const float Step = (HalfExtent * 2.f) / float(Res - 1);
	TArray<FVector> Vertices;
	TArray<FVector> Normals;
	TArray<FVector2D> UV0;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;
	TArray<int32> Triangles;
	Vertices.Reserve(Res * Res);
	Normals.Reserve(Res * Res);
	UV0.Reserve(Res * Res);
	Colors.Reserve(Res * Res);
	Tangents.Reserve(Res * Res);
	Triangles.Reserve((Res - 1) * (Res - 1) * 6);

	for (int32 Y = 0; Y < Res; ++Y)
	{
		for (int32 X = 0; X < Res; ++X)
		{
			const float WX = -HalfExtent + Step * float(X);
			const float WY = -HalfExtent + Step * float(Y);
			const float WZ = GetHeight(WX, WY);
			Vertices.Add(FVector(WX, WY, WZ));
			UV0.Add(FVector2D(float(X) / float(Res - 1), float(Y) / float(Res - 1)));
			Colors.Add(FLinearColor::White);

			const float HL = GetHeight(WX - Step, WY);
			const float HR = GetHeight(WX + Step, WY);
			const float HD = GetHeight(WX, WY - Step);
			const float HU = GetHeight(WX, WY + Step);
			const FVector Normal = FVector(HL - HR, HD - HU, 2.f * Step).GetSafeNormal();
			Normals.Add(Normal);
			Tangents.Add(FProcMeshTangent(1.f, 0.f, 0.f));
		}
	}

	for (int32 Y = 0; Y < Res - 1; ++Y)
	{
		for (int32 X = 0; X < Res - 1; ++X)
		{
			const int32 I0 = Y * Res + X;
			const int32 I1 = I0 + 1;
			const int32 I2 = I0 + Res;
			const int32 I3 = I2 + 1;
			Triangles.Add(I0);
			Triangles.Add(I2);
			Triangles.Add(I1);
			Triangles.Add(I1);
			Triangles.Add(I2);
			Triangles.Add(I3);
		}
	}

	Mesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UV0, Colors, Tangents, true);
	Mesh->SetVisibility(true);
	Mesh->SetHiddenInGame(false);
	Ground->SetActorHiddenInGame(false);
#if WITH_EDITOR
	Ground->SetIsTemporarilyHiddenInEditor(false);
#endif

	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HoldTheLine/Terrain/M_MassachusettsGround.M_MassachusettsGround"));
	UTexture2D* Albedo = LoadObject<UTexture2D>(nullptr, TEXT("/Game/HoldTheLine/Terrain/T_MassachusettsAlbedo.T_MassachusettsAlbedo"));
	UTexture2D* NormalMap = LoadObject<UTexture2D>(nullptr, TEXT("/Game/HoldTheLine/Terrain/T_MassachusettsNormal.T_MassachusettsNormal"));
	if (Base)
	{
		UMaterialInstanceDynamic* Dyn = UMaterialInstanceDynamic::Create(Base, Ground);
		if (Dyn)
		{
			if (Albedo)
			{
				Dyn->SetTextureParameterValue(TEXT("Albedo"), Albedo);
			}
			if (NormalMap)
			{
				Dyn->SetTextureParameterValue(TEXT("NormalMap"), NormalMap);
			}
			Mesh->SetMaterial(0, Dyn);
		}
	}

	return Ground;
}

void HoldTheLineTerrain::SpawnColonyDressing(UWorld* World)
{
	if (!World)
	{
		return;
	}

	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsWithTag(World, TEXT("ColonyDecor"), Existing);
	if (Existing.Num() > 0)
	{
		return;
	}

	UStaticMesh* TreeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/HighPoly_Tree_Model/Meshes/SM_HP_Tree.SM_HP_Tree"));
	UE_LOG(LogHoldTheLine, Log, TEXT("Colony dressing tree=%s"), TreeMesh ? TEXT("SM_HP_Tree") : TEXT("missing"));
	UMaterialInterface* WallMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HoldTheLine/Terrain/M_StoneWall.M_StoneWall"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));

	auto SpawnMesh = [&](UStaticMesh* MeshAsset, const FVector2D& XY, int32 Seed, float TargetHeight, float RoadClear, float PadClear, float YawOverride = -1.f)
	{
		if (!MeshAsset)
		{
			return;
		}
		if (FMath::Abs(XY.X) > HalfExtent - 400.f || FMath::Abs(XY.Y) > HalfExtent - 400.f)
		{
			return;
		}
		if (RoadDistance(XY.X, XY.Y) < RoadClear || CrossDistance(XY.X, XY.Y) < RoadClear * 0.7f || NearPad(XY.X, XY.Y, PadClear))
		{
			return;
		}

		const float GroundZ = GetGroundHeight(World, XY.X, XY.Y);
		const float Yaw = YawOverride >= 0.f ? YawOverride : float((Seed * 47) % 360);
		AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(FVector(XY.X, XY.Y, GroundZ), FRotator(0.f, Yaw, 0.f));
		if (!Actor)
		{
			return;
		}
		Actor->Tags.Add(TEXT("ColonyDecor"));
		Actor->SetMobility(EComponentMobility::Static);
		if (UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent())
		{
			Comp->SetStaticMesh(MeshAsset);
			const FBoxSphereBounds Bounds = MeshAsset->GetBounds();
			const float MeshHeight = FMath::Max(1.f, Bounds.BoxExtent.Z * 2.f);
			const float Scale = TargetHeight / MeshHeight;
			Comp->SetWorldScale3D(FVector(Scale));
			const float Bottom = (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Scale;
			Actor->SetActorLocation(FVector(XY.X, XY.Y, GroundZ - Bottom));
			Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Comp->SetCollisionResponseToAllChannels(ECR_Ignore);
			Comp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		}
	};

	auto SpawnTree = [&](const FVector2D& XY, int32 Seed)
	{
		const float TargetHeight = 1080.f + float((Seed * 13) % 260);
		SpawnMesh(TreeMesh, XY, Seed, TargetHeight, 480.f, 1700.f);
	};

	auto SpawnWall = [&](const FVector2D& A, const FVector2D& B)
	{
		if (!Cube)
		{
			return;
		}
		const FVector2D Delta = B - A;
		const float Length = Delta.Size();
		if (Length < 80.f)
		{
			return;
		}
		const FVector2D Mid = (A + B) * 0.5f;
		if (RoadDistance(Mid.X, Mid.Y) < 700.f || CrossDistance(Mid.X, Mid.Y) < 520.f || NearPad(Mid.X, Mid.Y, 1400.f))
		{
			return;
		}
		const float GroundZ = GetGroundHeight(World, Mid.X, Mid.Y);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X));
		AStaticMeshActor* Wall = World->SpawnActor<AStaticMeshActor>(FVector(Mid.X, Mid.Y, GroundZ + 38.f), FRotator(0.f, Yaw, 0.f));
		if (!Wall)
		{
			return;
		}
		Wall->Tags.Add(TEXT("ColonyDecor"));
		Wall->SetMobility(EComponentMobility::Static);
		if (UStaticMeshComponent* Comp = Wall->GetStaticMeshComponent())
		{
			Comp->SetStaticMesh(Cube);
			Comp->SetWorldScale3D(FVector(Length / 100.f, 0.38f, 0.76f));
			Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Comp->SetCollisionResponseToAllChannels(ECR_Ignore);
			Comp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			if (WallMat)
			{
				Comp->SetMaterial(0, WallMat);
			}
		}
	};

	int32 Seed = 17;
	const TArray<FVector2D> Woodlots = {
		FVector2D(-2500.f, 6200.f),
		FVector2D(2800.f, -6400.f),
		FVector2D(-11000.f, 2000.f),
		FVector2D(11000.f, -1800.f),
		FVector2D(-2000.f, -11500.f),
		FVector2D(1600.f, 11200.f),
		FVector2D(-6400.f, 6400.f),
		FVector2D(6400.f, -6400.f),
		FVector2D(-9800.f, 6200.f),
		FVector2D(9800.f, -6200.f),
		FVector2D(-4200.f, -10800.f),
		FVector2D(4200.f, 10800.f),
		FVector2D(-11800.f, -4200.f),
		FVector2D(11800.f, 4200.f)
	};
	for (const FVector2D& Lot : Woodlots)
	{
		for (int32 i = 0; i < 28; ++i)
		{
			const float Angle = float(i) * 0.58f + float(Seed % 9) * 0.11f;
			const float Radius = 220.f + float((Seed * 17) % 1700);
			SpawnTree(Lot + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius, Seed++);
		}
	}

	for (int32 i = 0; i < 160; ++i)
	{
		const float X = -14800.f + float((i * 977) % 29600);
		const float Y = 11200.f + float((i * 353) % 3400);
		SpawnTree(FVector2D(X, Y), Seed++);
		SpawnTree(FVector2D(X, -Y), Seed++);
		SpawnTree(FVector2D(Y, X), Seed++);
		SpawnTree(FVector2D(-Y, X), Seed++);
	}

	const TArray<FVector4> Fields = {
		FVector4(-8200.f, -1800.f, -4200.f, 1800.f),
		FVector4(-1800.f, 4200.f, 1800.f, 8200.f),
		FVector4(4200.f, -8200.f, 8200.f, -4200.f),
		FVector4(-9000.f, 3500.f, -5200.f, 7800.f),
		FVector4(5200.f, -7800.f, 9000.f, -3500.f),
		FVector4(-2500.f, -9000.f, 1600.f, -5200.f),
		FVector4(2500.f, 5200.f, 7800.f, 9000.f),
		FVector4(-12800.f, -4200.f, -9800.f, -800.f),
		FVector4(9800.f, 800.f, 12800.f, 4200.f),
		FVector4(-4200.f, 9800.f, -800.f, 12800.f),
		FVector4(800.f, -12800.f, 4200.f, -9800.f),
		FVector4(-12800.f, 6200.f, -9800.f, 10800.f),
		FVector4(9800.f, -10800.f, 12800.f, -6200.f),
		FVector4(-6200.f, -12800.f, -1800.f, -9800.f),
		FVector4(1800.f, 9800.f, 6200.f, 12800.f)
	};
	for (const FVector4& Field : Fields)
	{
		SpawnWall(FVector2D(Field.X, Field.Y), FVector2D(Field.Z, Field.Y));
		SpawnWall(FVector2D(Field.Z, Field.Y), FVector2D(Field.Z, Field.W));
		SpawnWall(FVector2D(Field.Z, Field.W), FVector2D(Field.X, Field.W));
		SpawnWall(FVector2D(Field.X, Field.W), FVector2D(Field.X, Field.Y));
	}

	for (float T = -14000.f; T <= 14000.f; T += 980.f)
	{
		if (FMath::Abs(T) < 2200.f)
		{
			continue;
		}
		SpawnWall(FVector2D(T + 2100.f, T + 1680.f), FVector2D(T + 2580.f, T + 2160.f));
		SpawnWall(FVector2D(T - 2100.f, T - 1680.f), FVector2D(T - 2580.f, T - 2160.f));
	}

	static const TCHAR* GrassPaths[] = {
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_01.grass_01_Brush_01"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_02.grass_01_Brush_02"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_03.grass_01_Brush_03"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_04.grass_01_Brush_04"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_01.grass_02_Brush_01"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_02.grass_02_Brush_02"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_03.grass_02_Brush_03"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_04.grass_02_Brush_04"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_05.grass_02_Brush_05"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_06.grass_02_Brush_06"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_Brush_01.grass_03_Brush_01"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_Brush_02.grass_03_Brush_02"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_Brush_03.grass_03_Brush_03"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_Brush_04.grass_03_Brush_04"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_Brush_05.grass_03_Brush_05"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_04/grass_04_Brush_01.grass_04_Brush_01"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_brush_01.grass_05_brush_01"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_brush_02.grass_05_brush_02"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_brush_03.grass_05_brush_03"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_brush_04.grass_05_brush_04"),
		TEXT("/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_brush_05.grass_05_brush_05")
	};
	static const TCHAR* BushPaths[] = {
		TEXT("/Game/Light_Foliage/Meshes/SM_Bush_01.SM_Bush_01"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Bush_02.SM_Bush_02"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Bush_03.SM_Bush_03"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Bush_04.SM_Bush_04"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Bush_05.SM_Bush_05"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Shrub_01.SM_Shrub_01"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Shrub_02.SM_Shrub_02")
	};
	static const TCHAR* RockPaths[] = {
		TEXT("/Game/Light_Foliage/Meshes/SM_Rock_01.SM_Rock_01"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Rock_02.SM_Rock_02"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Rock_03.SM_Rock_03"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Rock_04.SM_Rock_04"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Rock_05.SM_Rock_05"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Rock_06.SM_Rock_06"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Rock_07.SM_Rock_07"),
		TEXT("/Game/Light_Foliage/Meshes/SM_Rock_08.SM_Rock_08")
	};
	UStaticMesh* FlowerMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Light_Foliage/Meshes/SM_Flowers_01.SM_Flowers_01"));
	TArray<UStaticMesh*> GrassMeshes;
	TArray<UStaticMesh*> BushMeshes;
	TArray<UStaticMesh*> RockMeshes;
	constexpr bool bPlantGrass = true;
	if (bPlantGrass)
	{
		for (const TCHAR* Path : GrassPaths)
		{
			if (UStaticMesh* MeshAsset = LoadObject<UStaticMesh>(nullptr, Path))
			{
				GrassMeshes.Add(MeshAsset);
			}
			else
			{
				UE_LOG(LogHoldTheLine, Warning, TEXT("Low-poly grass mesh missing: %s"), Path);
			}
		}
	}
	for (const TCHAR* Path : BushPaths)
	{
		if (UStaticMesh* MeshAsset = LoadObject<UStaticMesh>(nullptr, Path))
		{
			BushMeshes.Add(MeshAsset);
		}
	}
	for (const TCHAR* Path : RockPaths)
	{
		if (UStaticMesh* MeshAsset = LoadObject<UStaticMesh>(nullptr, Path))
		{
			RockMeshes.Add(MeshAsset);
		}
	}

	int32 GrassInstances = 0;
	const int32 ClumpInstances = 0;
	const int32 ClumpMeshCount = 0;
	FActorSpawnParameters GrassParams;
	GrassParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (bPlantGrass && GrassMeshes.Num() > 0)
	{
		if (UMaterialParameterCollection* WindParams = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/PN_LowpolyGras/Materials/PN_WindParameters.PN_WindParameters")))
		{
			UKismetMaterialLibrary::SetScalarParameterValue(World, WindParams, TEXT("WindStrength"), 2.45f);
			UKismetMaterialLibrary::SetScalarParameterValue(World, WindParams, TEXT("WindDirection"), 42.f);
		}

		if (AActor* GrassActor = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, GrassParams))
		{
			GrassActor->Tags.Add(TEXT("ColonyDecor"));
			GrassActor->Tags.Add(TEXT("ColonyGrass"));
			USceneComponent* GrassRoot = NewObject<USceneComponent>(GrassActor, TEXT("GrassRoot"));
			GrassActor->SetRootComponent(GrassRoot);
			GrassRoot->RegisterComponent();
			GrassActor->SetActorLocation(FVector::ZeroVector);

			TArray<UHierarchicalInstancedStaticMeshComponent*> GrassComps;
			TArray<TArray<FTransform>> GrassXforms;
			for (UStaticMesh* MeshAsset : GrassMeshes)
			{
				UHierarchicalInstancedStaticMeshComponent* Comp = NewObject<UHierarchicalInstancedStaticMeshComponent>(GrassActor);
				Comp->SetStaticMesh(MeshAsset);
				Comp->SetMobility(EComponentMobility::Movable);
				Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Comp->SetCastShadow(false);
				Comp->bEvaluateWorldPositionOffset = true;
				Comp->SetWorldPositionOffsetDisableDistance(0);
				Comp->InstanceStartCullDistance = 11000.f;
				Comp->InstanceEndCullDistance = 14500.f;
				Comp->bAutoRebuildTreeOnInstanceChanges = false;
				if (UMaterialInterface* BaseMat = Comp->GetMaterial(0))
				{
					if (UMaterialInstanceDynamic* Dyn = UMaterialInstanceDynamic::Create(BaseMat, Comp))
					{
						Dyn->SetVectorParameterValue(TEXT("BaseColor"), FLinearColor(0.055f, 0.175f, 0.028f));
						Dyn->SetScalarParameterValue(TEXT("SS Color"), 0.28f);
						Dyn->SetScalarParameterValue(TEXT("Wobble Strength 1"), 1.25f);
						Dyn->SetScalarParameterValue(TEXT("Wobble Strength 2"), 1.05f);
						Dyn->SetScalarParameterValue(TEXT("Wobble Strength 3"), 1.35f);
						Dyn->SetScalarParameterValue(TEXT("Wobble Frequenz 1"), 2.2f);
						Dyn->SetScalarParameterValue(TEXT("Wobble Frequenz 2"), 3.8f);
						Dyn->SetScalarParameterValue(TEXT("Wobble Frequenz 3"), 6.1f);
						Comp->SetMaterial(0, Dyn);
					}
				}
				Comp->SetupAttachment(GrassRoot);
				Comp->RegisterComponent();
				GrassComps.Add(Comp);
				GrassXforms.AddDefaulted();
			}

			auto CanPlantGrass = [&](float X, float Y) -> bool
			{
				if (FMath::Abs(X) > HalfExtent - 220.f || FMath::Abs(Y) > HalfExtent - 220.f)
				{
					return false;
				}
				return RoadDistance(X, Y) >= 260.f && CrossDistance(X, Y) >= 180.f && !NearPad(X, Y, 290.f);
			};

			auto QueueClump = [&](float X, float Y, int32 MeshIndex, int32 LocalSeed)
			{
				if (GrassComps.Num() == 0 || !CanPlantGrass(X, Y))
				{
					return;
				}

				const int32 Slot = FMath::Abs(MeshIndex) % GrassMeshes.Num();
				UStaticMesh* GrassMesh = GrassMeshes[Slot];
				const FBoxSphereBounds Bounds = GrassMesh->GetBounds();
				const float MeshWidth = FMath::Max(1.f, FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y) * 2.f);
				const float MeshHeight = FMath::Max(1.f, Bounds.BoxExtent.Z * 2.f);
				const float TargetWidth = 44.f + float((LocalSeed * 13) % 16);
				float Scale = TargetWidth / MeshWidth;
				Scale = FMath::Clamp(Scale, 1.05f, 2.15f);
				if (MeshHeight * Scale > 68.f)
				{
					Scale = 68.f / MeshHeight;
				}
				const float Bottom = (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Scale;
				const float GroundZ = GetGroundHeight(World, X, Y);
				const float Yaw = float((LocalSeed * 47) % 360);
				GrassXforms[Slot].Add(FTransform(FRotator(0.f, Yaw, 0.f), FVector(X, Y, GroundZ - Bottom), FVector(Scale)));
				++GrassInstances;
			};

			constexpr float GrassSpacing = 30.f;
			constexpr float GrassOrigin = -15540.f;
			const int32 GrassCount = 1036;
			for (int32 GX = 0; GX < GrassCount; ++GX)
			{
				for (int32 GY = 0; GY < GrassCount; ++GY)
				{
					const uint32 Cell = uint32(GX * 1973 + GY * 9277 + 104729);
					const float X = GrassOrigin + float(GX) * GrassSpacing + (GrassHash01(Cell) - 0.5f) * GrassSpacing * 0.92f;
					const float Y = GrassOrigin + float(GY) * GrassSpacing + (GrassHash01(Cell + 19u) - 0.5f) * GrassSpacing * 0.92f;
					QueueClump(X, Y, int32(GrassHash(Cell + 41u) % uint32(GrassMeshes.Num())), Seed + int32(GrassHash(Cell + 7u) % 97u));
					if (GrassHash01(Cell + 83u) > 0.42f)
					{
						const float X2 = X + (GrassHash01(Cell + 101u) - 0.5f) * 22.f;
						const float Y2 = Y + (GrassHash01(Cell + 131u) - 0.5f) * 22.f;
						QueueClump(X2, Y2, int32(GrassHash(Cell + 59u) % uint32(GrassMeshes.Num())), Seed + 23);
					}
					++Seed;
				}
			}

			for (int32 CompIndex = 0; CompIndex < GrassComps.Num(); ++CompIndex)
			{
				if (GrassXforms[CompIndex].Num() > 0)
				{
					GrassComps[CompIndex]->AddInstances(GrassXforms[CompIndex], false, true);
					GrassComps[CompIndex]->BuildTreeIfOutdated(false, true);
				}
			}
		}
	}

	for (int32 i = 0; i < 10; ++i)
	{
		const float X = -13000.f + float((i * 733) % 26000);
		const float Y = -13000.f + float((i * 419) % 26000);
		if (BushMeshes.Num() > 0)
		{
			SpawnMesh(BushMeshes[i % BushMeshes.Num()], FVector2D(X, Y), Seed++, 96.f + float(i % 18), 360.f, 1500.f);
		}
	}

	for (int32 i = 0; i < 72; ++i)
	{
		const float X = -12000.f + float((i * 887) % 24000);
		const float Y = -12000.f + float((i * 541) % 24000);
		SpawnMesh(FlowerMesh, FVector2D(X, Y), Seed++, 70.f + float(i % 16), 320.f, 1400.f);
	}

	for (int32 i = 0; i < 56; ++i)
	{
		const float X = -12000.f + float((i * 701) % 24000);
		const float Y = -12000.f + float((i * 389) % 24000);
		if (RockMeshes.Num() > 0)
		{
			SpawnMesh(RockMeshes[i % RockMeshes.Num()], FVector2D(X, Y), Seed++, 70.f + float((i * 11) % 50), 340.f, 1500.f);
		}
	}

	const TArray<FVector> BattleBodies = {
		FVector(-1800.f, -900.f, 0.f),
		FVector(-900.f, -200.f, 0.f),
		FVector(-200.f, 350.f, 0.f),
		FVector(450.f, 980.f, 0.f),
		FVector(-8600.f, 2100.f, 0.f),
		FVector(3900.f, -3300.f, 0.f),
		FVector(-3000.f, 4500.f, 0.f),
		FVector(8200.f, -1900.f, 0.f)
	};
	int32 BodyCount = 0;
	for (int32 i = 0; i < BattleBodies.Num(); ++i)
	{
		const EFaction Faction = (i % 2 == 0) ? EFaction::Continental : EFaction::British;
		if (SpawnDeadBody(World, BattleBodies[i], FRotator(0.f, float((i * 53) % 360), 0.f), Faction, 40 + i))
		{
			++BodyCount;
		}
	}

	UE_LOG(LogHoldTheLine, Log, TEXT("Colony dressing foliage grass=%d instances=%d clumps=%d clumpInstances=%d bushes=%d rocks=%d flowers=%s bodies=%d"),
		GrassMeshes.Num(), GrassInstances, ClumpMeshCount, ClumpInstances, BushMeshes.Num(), RockMeshes.Num(), FlowerMesh ? TEXT("yes") : TEXT("no"), BodyCount);

	ClearGrassUnderExistingBuildings(World);
}

void HoldTheLineTerrain::SpawnColonialTowns(UWorld* World)
{
	(void)World;
}

void HoldTheLineTerrain::GetTownSites(TArray<FVector>& Centers, TArray<float>& Radii)
{
	Centers.Reset();
	Radii.Reset();
}

namespace
{
	struct FLocalHouseBox
	{
		float X;
		float Y;
		float ExtentX;
		float ExtentY;
	};

	// SM_Village is one combined town mesh with streets. These local boxes cover
	// the individual houses, including walls and lower wings, so troops can still
	// use the courtyard and lanes.
	const FLocalHouseBox VillageHouseBoxes[] = {
		{ -73.45f, 27.00f, 22.55f, 27.00f },
		{ -60.00f, -33.00f, 30.00f, 24.00f },
		{ -16.50f, 44.81f, 28.50f, 29.81f },
		{ -4.50f, -54.50f, 22.50f, 27.11f },
		{ 48.00f, 58.69f, 27.00f, 22.72f },
		{ 49.50f, -47.14f, 28.50f, 21.40f },
		{ 69.58f, 2.63f, 26.42f, 27.37f }
	};

	struct FLocalAabb
	{
		float MinX = 0.f;
		float MaxX = 0.f;
		float MinY = 0.f;
		float MaxY = 0.f;
	};

	float DistanceToLocalAabb(float X, float Y, const FLocalAabb& Box)
	{
		const float DX = (X < Box.MinX) ? (Box.MinX - X) : ((X > Box.MaxX) ? (X - Box.MaxX) : 0.f);
		const float DY = (Y < Box.MinY) ? (Box.MinY - Y) : ((Y > Box.MaxY) ? (Y - Box.MaxY) : 0.f);
		return FMath::Sqrt(DX * DX + DY * DY);
	}

	void SeparateLocalHouseBoxes(TArray<FLocalAabb>& Boxes)
	{
		for (int32 Iter = 0; Iter < 4; ++Iter)
		{
			bool bMoved = false;
			for (int32 i = 0; i < Boxes.Num(); ++i)
			{
				for (int32 j = i + 1; j < Boxes.Num(); ++j)
				{
					FLocalAabb& A = Boxes[i];
					FLocalAabb& B = Boxes[j];
					const float OverlapX = FMath::Min(A.MaxX, B.MaxX) - FMath::Max(A.MinX, B.MinX);
					const float OverlapY = FMath::Min(A.MaxY, B.MaxY) - FMath::Max(A.MinY, B.MinY);
					if (OverlapX <= 0.f || OverlapY <= 0.f)
					{
						continue;
					}

					bMoved = true;
					if (OverlapX < OverlapY)
					{
						const float Mid = (FMath::Max(A.MinX, B.MinX) + FMath::Min(A.MaxX, B.MaxX)) * 0.5f;
						if ((A.MinX + A.MaxX) < (B.MinX + B.MaxX))
						{
							A.MaxX = Mid - 0.5f;
							B.MinX = Mid + 0.5f;
						}
						else
						{
							B.MaxX = Mid - 0.5f;
							A.MinX = Mid + 0.5f;
						}
					}
					else
					{
						const float Mid = (FMath::Max(A.MinY, B.MinY) + FMath::Min(A.MaxY, B.MaxY)) * 0.5f;
						if ((A.MinY + A.MaxY) < (B.MinY + B.MaxY))
						{
							A.MaxY = Mid - 0.5f;
							B.MinY = Mid + 0.5f;
						}
						else
						{
							B.MaxY = Mid - 0.5f;
							A.MinY = Mid + 0.5f;
						}
					}
				}
			}
			if (!bMoved)
			{
				break;
			}
		}
	}

	FVector2D Rotate2D(const FVector2D& Value, float YawDegrees)
	{
		const float Rad = FMath::DegreesToRadians(YawDegrees);
		const float CosYaw = FMath::Cos(Rad);
		const float SinYaw = FMath::Sin(Rad);
		return FVector2D(Value.X * CosYaw - Value.Y * SinYaw, Value.X * SinYaw + Value.Y * CosYaw);
	}

	FVector2D WorldToLocal2D(const FVector& Location, const FVector& Center, float YawDegrees)
	{
		return Rotate2D(FVector2D(Location.X - Center.X, Location.Y - Center.Y), -YawDegrees);
	}

	void AddWorldHouseBox(const FTransform& Transform, float LocalX, float LocalY, float LocalExtentX, float LocalExtentY, TArray<FVector>& Centers, TArray<FVector>& Extents, TArray<float>& Yaws)
	{
		const FVector Scale = Transform.GetScale3D();
		const float ScaleX = FMath::Abs(Scale.X);
		const float ScaleY = FMath::Abs(Scale.Y);
		const FVector WorldCenter = Transform.TransformPosition(FVector(LocalX, LocalY, 0.f));
		Centers.Add(FVector(WorldCenter.X, WorldCenter.Y, WorldCenter.Z));
		// Village meshes are scaled up to town size, which left streets narrower than a soldier.
		// Keep the houses solid, but inset the boxes so lanes and courtyards stay walkable.
		constexpr float StreetInset = 36.f;
		Extents.Add(FVector(
			FMath::Max(72.f, LocalExtentX * ScaleX - StreetInset),
			FMath::Max(72.f, LocalExtentY * ScaleY - StreetInset),
			80.f));
		Yaws.Add(Transform.Rotator().Yaw);
	}

	bool ExtractVillageHouseBoxes(UStaticMeshComponent* MeshComp, TArray<FVector>& Centers, TArray<FVector>& Extents, TArray<float>& Yaws)
	{
		if (!MeshComp)
		{
			return false;
		}

		UStaticMesh* MeshAsset = MeshComp->GetStaticMesh();
		const FStaticMeshRenderData* RenderData = MeshAsset ? MeshAsset->GetRenderData() : nullptr;
		if (!RenderData || RenderData->LODResources.Num() == 0)
		{
			return false;
		}

		const FPositionVertexBuffer& Positions = RenderData->LODResources[0].VertexBuffers.PositionVertexBuffer;
		const uint32 VertexCount = Positions.GetNumVertices();
		if (VertexCount < 32)
		{
			return false;
		}

		float MinZ = TNumericLimits<float>::Max();
		float MaxZ = TNumericLimits<float>::Lowest();
		for (uint32 Index = 0; Index < VertexCount; ++Index)
		{
			const float Z = Positions.VertexPosition(Index).Z;
			MinZ = FMath::Min(MinZ, Z);
			MaxZ = FMath::Max(MaxZ, Z);
		}

		const float RoofThresh = MinZ + (MaxZ - MinZ) * 0.55f;
		const float Cell = 3.f;
		TMap<FIntPoint, float> MaxCellZ;
		MaxCellZ.Reserve(static_cast<int32>(VertexCount / 8));
		for (uint32 Index = 0; Index < VertexCount; ++Index)
		{
			const FVector3f& Point = Positions.VertexPosition(Index);
			const FIntPoint CellKey(FMath::FloorToInt(Point.X / Cell), FMath::FloorToInt(Point.Y / Cell));
			float& CellZ = MaxCellZ.FindOrAdd(CellKey, TNumericLimits<float>::Lowest());
			CellZ = FMath::Max(CellZ, Point.Z);
		}

		TSet<FIntPoint> RoofCells;
		for (const TPair<FIntPoint, float>& Pair : MaxCellZ)
		{
			if (Pair.Value >= RoofThresh)
			{
				RoofCells.Add(Pair.Key);
			}
		}

		TSet<FIntPoint> Seen;
		TArray<FLocalAabb> LocalBoxes;
		for (const FIntPoint& Start : RoofCells)
		{
			if (Seen.Contains(Start))
			{
				continue;
			}

			TArray<FIntPoint> Stack;
			TArray<FIntPoint> Members;
			Stack.Add(Start);
			Seen.Add(Start);
			while (Stack.Num() > 0)
			{
				const FIntPoint CellKey = Stack.Pop(EAllowShrinking::No);
				Members.Add(CellKey);
				for (int32 DX = -1; DX <= 1; ++DX)
				{
					for (int32 DY = -1; DY <= 1; ++DY)
					{
						if (DX == 0 && DY == 0)
						{
							continue;
						}
						const FIntPoint Next(CellKey.X + DX, CellKey.Y + DY);
						if (RoofCells.Contains(Next) && !Seen.Contains(Next))
						{
							Seen.Add(Next);
							Stack.Add(Next);
						}
					}
				}
			}

			if (Members.Num() < 12)
			{
				continue;
			}

			int32 MinX = Members[0].X;
			int32 MaxX = Members[0].X;
			int32 MinY = Members[0].Y;
			int32 MaxY = Members[0].Y;
			for (const FIntPoint& Member : Members)
			{
				MinX = FMath::Min(MinX, Member.X);
				MaxX = FMath::Max(MaxX, Member.X);
				MinY = FMath::Min(MinY, Member.Y);
				MaxY = FMath::Max(MaxY, Member.Y);
			}

			FLocalAabb Box;
			Box.MinX = MinX * Cell;
			Box.MaxX = (MaxX + 1) * Cell;
			Box.MinY = MinY * Cell;
			Box.MaxY = (MaxY + 1) * Cell;
			LocalBoxes.Add(Box);
		}

		if (LocalBoxes.Num() < 5)
		{
			return false;
		}

		const TArray<FLocalAabb> RoofBoxes = LocalBoxes;
		const float WallThresh = MinZ + (MaxZ - MinZ) * 0.16f;
		const float MaxPad = 16.f;
		for (uint32 Index = 0; Index < VertexCount; ++Index)
		{
			const FVector3f& Point = Positions.VertexPosition(Index);
			if (Point.Z < WallThresh)
			{
				continue;
			}

			int32 BestIndex = INDEX_NONE;
			float BestDist = TNumericLimits<float>::Max();
			for (int32 BoxIndex = 0; BoxIndex < RoofBoxes.Num(); ++BoxIndex)
			{
				const float Dist = DistanceToLocalAabb(Point.X, Point.Y, RoofBoxes[BoxIndex]);
				if (Dist < BestDist)
				{
					BestDist = Dist;
					BestIndex = BoxIndex;
				}
			}
			if (BestIndex == INDEX_NONE || BestDist > MaxPad)
			{
				continue;
			}

			FLocalAabb& Box = LocalBoxes[BestIndex];
			Box.MinX = FMath::Min(Box.MinX, Point.X);
			Box.MaxX = FMath::Max(Box.MaxX, Point.X);
			Box.MinY = FMath::Min(Box.MinY, Point.Y);
			Box.MaxY = FMath::Max(Box.MaxY, Point.Y);
		}

		SeparateLocalHouseBoxes(LocalBoxes);

		const FTransform Transform = MeshComp->GetComponentTransform();
		for (const FLocalAabb& Box : LocalBoxes)
		{
			AddWorldHouseBox(
				Transform,
				(Box.MinX + Box.MaxX) * 0.5f,
				(Box.MinY + Box.MaxY) * 0.5f,
				(Box.MaxX - Box.MinX) * 0.5f,
				(Box.MaxY - Box.MinY) * 0.5f,
				Centers,
				Extents,
				Yaws);
		}

		return LocalBoxes.Num() > 0;
	}

	void AddFallbackVillageHouses(UStaticMeshComponent* MeshComp, TArray<FVector>& Centers, TArray<FVector>& Extents, TArray<float>& Yaws)
	{
		if (!MeshComp)
		{
			return;
		}

		const FTransform Transform = MeshComp->GetComponentTransform();
		for (const FLocalHouseBox& Box : VillageHouseBoxes)
		{
			AddWorldHouseBox(Transform, Box.X, Box.Y, Box.ExtentX, Box.ExtentY, Centers, Extents, Yaws);
		}
	}

	bool OverlapsAabb2D(const FVector& Location, const FVector& Center, const FVector& Extent, float Clearance)
	{
		return FMath::Abs(Location.X - Center.X) < Extent.X + Clearance
			&& FMath::Abs(Location.Y - Center.Y) < Extent.Y + Clearance;
	}

	bool OverlapsOrientedBox2D(const FVector& Location, const FVector& Center, const FVector& Extent, float YawDegrees, float Clearance)
	{
		const FVector2D Local = WorldToLocal2D(Location, Center, YawDegrees);
		return FMath::Abs(Local.X) < Extent.X + Clearance && FMath::Abs(Local.Y) < Extent.Y + Clearance;
	}

	FVector PushOutOfAabb2D(const FVector& Location, const FVector& Center, const FVector& Extent, float Clearance)
	{
		const float MinX = Center.X - Extent.X - Clearance;
		const float MaxX = Center.X + Extent.X + Clearance;
		const float MinY = Center.Y - Extent.Y - Clearance;
		const float MaxY = Center.Y + Extent.Y + Clearance;
		const float Left = Location.X - MinX;
		const float Right = MaxX - Location.X;
		const float Down = Location.Y - MinY;
		const float Up = MaxY - Location.Y;
		const float Best = FMath::Min(FMath::Min(Left, Right), FMath::Min(Down, Up));

		FVector Out = Location;
		if (Best == Left)
		{
			Out.X = MinX - 2.f;
		}
		else if (Best == Right)
		{
			Out.X = MaxX + 2.f;
		}
		else if (Best == Down)
		{
			Out.Y = MinY - 2.f;
		}
		else
		{
			Out.Y = MaxY + 2.f;
		}
		return Out;
	}

	FVector PushOutOfOrientedBox2D(const FVector& Location, const FVector& Center, const FVector& Extent, float YawDegrees, float Clearance)
	{
		FVector2D Local = WorldToLocal2D(Location, Center, YawDegrees);
		const float LimitX = Extent.X + Clearance;
		const float LimitY = Extent.Y + Clearance;
		if (FMath::Abs(Local.X) >= LimitX || FMath::Abs(Local.Y) >= LimitY)
		{
			return Location;
		}

		const float Left = Local.X + LimitX;
		const float Right = LimitX - Local.X;
		const float Down = Local.Y + LimitY;
		const float Up = LimitY - Local.Y;
		const float Best = FMath::Min(FMath::Min(Left, Right), FMath::Min(Down, Up));
		if (Best == Left)
		{
			Local.X = -LimitX - 2.f;
		}
		else if (Best == Right)
		{
			Local.X = LimitX + 2.f;
		}
		else if (Best == Down)
		{
			Local.Y = -LimitY - 2.f;
		}
		else
		{
			Local.Y = LimitY + 2.f;
		}

		const FVector2D World = Rotate2D(Local, YawDegrees);
		return FVector(Center.X + World.X, Center.Y + World.Y, Location.Z);
	}
}

void HoldTheLineTerrain::GetTownObstacles(const UWorld* World, TArray<FVector>& Centers, TArray<FVector>& Extents, TArray<float>& Yaws)
{
	(void)World;
	Centers.Reset();
	Extents.Reset();
	Yaws.Reset();
}

void HoldTheLineTerrain::CollectMovementObstacles(const UWorld* World, TArray<FVector>& Centers, TArray<FVector>& Extents)
{
	Centers.Reset();
	Extents.Reset();
	if (!World)
	{
		return;
	}

	if (const AHoldTheLineGameState* GS = World->GetGameState<AHoldTheLineGameState>())
	{
		for (ABuildingActor* Building : GS->GetBuildings())
		{
			if (!IsValid(Building) || !Building->BlocksUnitMovement())
			{
				continue;
			}
			Centers.Add(Building->GetActorLocation());
			Extents.Add(Building->GetFootprintExtent());
		}
	}

	TArray<FVector> TownCenters;
	TArray<FVector> TownExtents;
	TArray<float> TownYaws;
	GetTownObstacles(World, TownCenters, TownExtents, TownYaws);
	Centers.Append(TownCenters);
	Extents.Append(TownExtents);
}

float HoldTheLineTerrain::BuildingMoveClearance(float CapsuleRadius)
{
	return CapsuleRadius + 8.f;
}

float HoldTheLineTerrain::TownMoveClearance(float CapsuleRadius)
{
	return CapsuleRadius + 10.f;
}

float HoldTheLineTerrain::BuildingPathClearance(float CapsuleRadius)
{
	return CapsuleRadius + 28.f;
}

float HoldTheLineTerrain::TownPathClearance(float CapsuleRadius)
{
	return CapsuleRadius + 18.f;
}

float HoldTheLineTerrain::BuildingCornerPad(float CapsuleRadius)
{
	return CapsuleRadius + 42.f;
}

float HoldTheLineTerrain::TownCornerPad(float CapsuleRadius)
{
	return CapsuleRadius + 32.f;
}

float HoldTheLineTerrain::BuildingBlockClearance(float CapsuleRadius)
{
	return CapsuleRadius + 8.f;
}

float HoldTheLineTerrain::TownBlockClearance(float CapsuleRadius)
{
	return CapsuleRadius + 8.f;
}

bool HoldTheLineTerrain::OverlapsMovementObstacle(const UWorld* World, const FVector& Location, float BuildingClearance, float TownClearance)
{
	if (!World)
	{
		return false;
	}

	if (const AHoldTheLineGameState* GS = World->GetGameState<AHoldTheLineGameState>())
	{
		for (ABuildingActor* Building : GS->GetBuildings())
		{
			if (!IsValid(Building) || !Building->BlocksUnitMovement())
			{
				continue;
			}
			if (OverlapsOrientedBox2D(Location, Building->GetActorLocation(), Building->GetFootprintExtent(), Building->GetActorRotation().Yaw, BuildingClearance))
			{
				return true;
			}
		}
	}

	TArray<FVector> TownCenters;
	TArray<FVector> TownExtents;
	TArray<float> TownYaws;
	GetTownObstacles(World, TownCenters, TownExtents, TownYaws);
	for (int32 Index = 0; Index < TownCenters.Num(); ++Index)
	{
		const float Yaw = TownYaws.IsValidIndex(Index) ? TownYaws[Index] : 0.f;
		if (OverlapsOrientedBox2D(Location, TownCenters[Index], TownExtents[Index], Yaw, TownClearance))
		{
			return true;
		}
	}
	return false;
}

FVector HoldTheLineTerrain::PushOutOfMovementObstacles(const UWorld* World, const FVector& Location, float BuildingClearance, float TownClearance)
{
	FVector Out = Location;
	TArray<FVector> BuildingCenters;
	TArray<FVector> BuildingExtents;
	TArray<float> BuildingYaws;
	if (World)
	{
		if (const AHoldTheLineGameState* GS = World->GetGameState<AHoldTheLineGameState>())
		{
			for (ABuildingActor* Building : GS->GetBuildings())
			{
				if (!IsValid(Building) || !Building->BlocksUnitMovement())
				{
					continue;
				}
				BuildingCenters.Add(Building->GetActorLocation());
				BuildingExtents.Add(Building->GetFootprintExtent());
				BuildingYaws.Add(Building->GetActorRotation().Yaw);
			}
		}
	}

	TArray<FVector> TownCenters;
	TArray<FVector> TownExtents;
	TArray<float> TownYaws;
	GetTownObstacles(World, TownCenters, TownExtents, TownYaws);

	for (int32 Iter = 0; Iter < 8; ++Iter)
	{
		bool bMoved = false;
		for (int32 Index = 0; Index < BuildingCenters.Num(); ++Index)
		{
			const float Yaw = BuildingYaws.IsValidIndex(Index) ? BuildingYaws[Index] : 0.f;
			if (OverlapsOrientedBox2D(Out, BuildingCenters[Index], BuildingExtents[Index], Yaw, BuildingClearance))
			{
				Out = PushOutOfOrientedBox2D(Out, BuildingCenters[Index], BuildingExtents[Index], Yaw, BuildingClearance);
				bMoved = true;
			}
		}
		for (int32 Index = 0; Index < TownCenters.Num(); ++Index)
		{
			const float Yaw = TownYaws.IsValidIndex(Index) ? TownYaws[Index] : 0.f;
			if (OverlapsOrientedBox2D(Out, TownCenters[Index], TownExtents[Index], Yaw, TownClearance))
			{
				Out = PushOutOfOrientedBox2D(Out, TownCenters[Index], TownExtents[Index], Yaw, TownClearance);
				bMoved = true;
			}
		}
		if (!bMoved)
		{
			break;
		}
	}
	Out.Z = GetGroundHeight(World, Out.X, Out.Y) + (Location.Z - GetGroundHeight(World, Location.X, Location.Y));
	return Out;
}

AActor* HoldTheLineTerrain::SpawnDeadBody(UWorld* World, const FVector& Location, const FRotator& Rotation, EFaction Faction, int32 Seed)
{
	if (!World)
	{
		return nullptr;
	}

	USkeletalMesh* BodyMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DeadBodies_Poses_nikoff/Demo/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (!BodyMesh)
	{
		UE_LOG(LogHoldTheLine, Warning, TEXT("Dead body mesh missing"));
		return nullptr;
	}

	static const TCHAR* LiePaths[] = {
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_01.AS_DeadBody_Pose_Lie_01"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_03.AS_DeadBody_Pose_Lie_03"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_06.AS_DeadBody_Pose_Lie_06"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_09.AS_DeadBody_Pose_Lie_09"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_12.AS_DeadBody_Pose_Lie_12"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_15.AS_DeadBody_Pose_Lie_15"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_18.AS_DeadBody_Pose_Lie_18"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_21.AS_DeadBody_Pose_Lie_21")
	};
	static const TCHAR* SitPaths[] = {
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Sit_01.AS_DeadBody_Pose_Sit_01"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Sit_04.AS_DeadBody_Pose_Sit_04"),
		TEXT("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Sit_07.AS_DeadBody_Pose_Sit_07")
	};

	const bool bSit = (FMath::Abs(Seed) % 5) == 0;
	const TCHAR* PosePath = bSit
		? SitPaths[FMath::Abs(Seed) % UE_ARRAY_COUNT(SitPaths)]
		: LiePaths[FMath::Abs(Seed) % UE_ARRAY_COUNT(LiePaths)];
	UAnimSequence* Pose = LoadObject<UAnimSequence>(nullptr, PosePath);

	const FVector Ground = SnapToGround(World, Location, 2.f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ASkeletalMeshActor* Corpse = World->SpawnActor<ASkeletalMeshActor>(Ground, Rotation, Params);
	if (!Corpse)
	{
		return nullptr;
	}

	Corpse->Tags.Add(TEXT("DeadBody"));
	if (USkeletalMeshComponent* Comp = Corpse->GetSkeletalMeshComponent())
	{
		Comp->SetSkeletalMeshAsset(BodyMesh);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		if (Pose)
		{
			Comp->PlayAnimation(Pose, false);
			Comp->SetPosition(FMath::Max(0.f, Pose->GetPlayLength() - 0.01f), false);
			Comp->bPauseAnims = true;
		}

		const FLinearColor Tint = (Faction == EFaction::British)
			? FLinearColor(0.55f, 0.12f, 0.10f)
			: FLinearColor(0.12f, 0.18f, 0.42f);
		for (int32 MatIndex = 0; MatIndex < Comp->GetNumMaterials(); ++MatIndex)
		{
			if (UMaterialInstanceDynamic* Dyn = Comp->CreateDynamicMaterialInstance(MatIndex))
			{
				Dyn->SetVectorParameterValue(TEXT("Tint"), Tint);
				Dyn->SetVectorParameterValue(TEXT("Color"), Tint);
			}
		}
	}
	return Corpse;
}

void HoldTheLineTerrain::ClearGrassUnderFootprint(UWorld* World, const FVector& Location, const FVector& Extent, float YawDegrees, float Pad)
{
	if (!World)
	{
		return;
	}

	static TWeakObjectPtr<UWorld> CachedGrassWorld;
	static TArray<TWeakObjectPtr<AActor>> CachedGrassActors;
	if (CachedGrassWorld.Get() != World || CachedGrassActors.Num() == 0)
	{
		CachedGrassWorld = World;
		CachedGrassActors.Reset();
		TArray<AActor*> GrassActors;
		UGameplayStatics::GetAllActorsWithTag(World, TEXT("ColonyGrass"), GrassActors);
		for (AActor* GrassActor : GrassActors)
		{
			CachedGrassActors.Add(GrassActor);
		}
	}
	if (CachedGrassActors.Num() == 0)
	{
		return;
	}

	const float ClearX = FMath::Clamp(FMath::Max(40.f, Extent.X) + Pad, 40.f, 520.f);
	const float ClearY = FMath::Clamp(FMath::Max(40.f, Extent.Y) + Pad, 40.f, 520.f);
	const float QueryRadius = FMath::Sqrt(ClearX * ClearX + ClearY * ClearY) + 90.f;
	FVector QueryCenter = Location;
	QueryCenter.Z = GetGroundHeight(World, Location.X, Location.Y);
	const FRotator InverseYaw(0.f, -YawDegrees, 0.f);

	int32 Hidden = 0;
	for (const TWeakObjectPtr<AActor>& GrassActorPtr : CachedGrassActors)
	{
		AActor* GrassActor = GrassActorPtr.Get();
		if (!IsValid(GrassActor))
		{
			continue;
		}

		TArray<UHierarchicalInstancedStaticMeshComponent*> GrassComps;
		GrassActor->GetComponents<UHierarchicalInstancedStaticMeshComponent>(GrassComps);
		for (UHierarchicalInstancedStaticMeshComponent* Comp : GrassComps)
		{
			if (!Comp)
			{
				continue;
			}

			TArray<int32> Candidates = Comp->GetInstancesOverlappingSphere(QueryCenter, QueryRadius, true);
			if (Candidates.Num() == 0)
			{
				continue;
			}

			bool bChanged = false;
			for (const int32 InstanceIndex : Candidates)
			{
				FTransform InstanceTransform;
				if (!Comp->GetInstanceTransform(InstanceIndex, InstanceTransform, true))
				{
					continue;
				}
				if (InstanceTransform.GetScale3D().IsNearlyZero())
				{
					continue;
				}

				const FVector Local = InverseYaw.RotateVector(InstanceTransform.GetLocation() - QueryCenter);
				if (FMath::Abs(Local.X) <= ClearX && FMath::Abs(Local.Y) <= ClearY)
				{
					InstanceTransform.SetScale3D(FVector::ZeroVector);
					Comp->UpdateInstanceTransform(InstanceIndex, InstanceTransform, true, false, true);
					bChanged = true;
					++Hidden;
				}
			}

			if (bChanged)
			{
				Comp->MarkRenderStateDirty();
			}
		}
	}

	if (Hidden > 0)
	{
		UE_LOG(LogHoldTheLine, Verbose, TEXT("Hid %d grass instances under building at %.0f, %.0f"), Hidden, Location.X, Location.Y);
	}
}

void HoldTheLineTerrain::ClearGrassUnderExistingBuildings(UWorld* World)
{
	if (!World)
	{
		return;
	}

	TArray<AActor*> Buildings;
	UGameplayStatics::GetAllActorsOfClass(World, ABuildingActor::StaticClass(), Buildings);
	for (AActor* Actor : Buildings)
	{
		ABuildingActor* Building = Cast<ABuildingActor>(Actor);
		if (!IsValid(Building) || Building->IsGhost() || Building->IsDestroyed())
		{
			continue;
		}

		Building->ClearGrassPad();
	}
}

void HoldTheLineTerrain::SpawnFoundationGravel(UWorld* World, const FVector& Location, const FVector& Extent, float YawDegrees, float InnerPad, float OuterPad)
{
	if (!World)
	{
		return;
	}

	const FString Tag = FString::Printf(TEXT("Foundation_%.0f_%.0f"), Location.X, Location.Y);
	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsWithTag(World, FName(*Tag), Existing);
	if (Existing.Num() > 0)
	{
		return;
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Rock = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Light_Foliage/Meshes/SM_Rock_03.SM_Rock_03"));
	UMaterialInterface* StoneMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HoldTheLine/Terrain/M_StoneWall.M_StoneWall"));
	UMaterialInterface* BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube && !Sphere)
	{
		return;
	}

	AActor* RootActor = World->SpawnActor<AActor>(AActor::StaticClass(), Location, FRotator(0.f, YawDegrees, 0.f));
	if (!RootActor)
	{
		return;
	}
	RootActor->Tags.Add(TEXT("ColonyDecor"));
	RootActor->Tags.Add(FName(*Tag));
	RootActor->SetActorEnableCollision(false);
	USceneComponent* Root = NewObject<USceneComponent>(RootActor, TEXT("FoundationRoot"));
	RootActor->SetRootComponent(Root);
	Root->RegisterComponent();
	RootActor->SetActorLocation(Location);
	RootActor->SetActorRotation(FRotator(0.f, YawDegrees, 0.f));

	auto MakeStoneComp = [&](const TCHAR* Name, UStaticMesh* MeshAsset) -> UInstancedStaticMeshComponent*
	{
		if (!MeshAsset)
		{
			return nullptr;
		}
		UInstancedStaticMeshComponent* Comp = NewObject<UInstancedStaticMeshComponent>(RootActor, Name);
		Comp->SetStaticMesh(MeshAsset);
		Comp->SetMobility(EComponentMobility::Movable);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCastShadow(true);
		Comp->SetupAttachment(Root);
		Comp->RegisterComponent();
		if (StoneMat)
		{
			Comp->SetMaterial(0, StoneMat);
		}
		else if (BaseMaterial)
		{
			if (UMaterialInstanceDynamic* Dyn = Comp->CreateDynamicMaterialInstance(0, BaseMaterial))
			{
				Dyn->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.38f, 0.35f, 0.30f));
			}
		}
		return Comp;
	};

	UInstancedStaticMeshComponent* CubeComp = MakeStoneComp(TEXT("FoundationCubes"), Cube);
	UInstancedStaticMeshComponent* SphereComp = MakeStoneComp(TEXT("FoundationSpheres"), Sphere);
	UInstancedStaticMeshComponent* RockComp = MakeStoneComp(TEXT("FoundationRocks"), Rock);

	const float InnerX = FMath::Clamp(FMath::Max(40.f, Extent.X) + InnerPad, 40.f, 480.f);
	const float InnerY = FMath::Clamp(FMath::Max(40.f, Extent.Y) + InnerPad, 40.f, 480.f);
	const float OuterX = InnerX + OuterPad;
	const float OuterY = InnerY + OuterPad;
	const int32 Count = FMath::Clamp(FMath::RoundToInt((OuterX + OuterY) / 18.f), 18, 36);
	const FRotator YawRot(0.f, YawDegrees, 0.f);

	for (int32 Index = 0; Index < Count; ++Index)
	{
		uint32 Seed = uint32(FMath::Abs(Location.X) * 13.f + FMath::Abs(Location.Y) * 7.f + Index * 97);
		Seed ^= Seed >> 16;
		Seed *= 0x7feb352du;
		Seed ^= Seed >> 15;
		const float SidePick = float(Seed & 0x00ffffffu) / 16777215.f;
		auto Hash01 = [](uint32 Value) -> float
		{
			Value ^= Value >> 16;
			Value *= 0x7feb352du;
			Value ^= Value >> 15;
			return float(Value & 0x00ffffffu) / 16777215.f;
		};
		float LocalX = 0.f;
		float LocalY = 0.f;
		if (SidePick < 0.25f)
		{
			LocalX = FMath::Lerp(InnerX, OuterX, Hash01(Seed + 1));
			LocalY = FMath::Lerp(-OuterY, OuterY, Hash01(Seed + 2));
		}
		else if (SidePick < 0.5f)
		{
			LocalX = -FMath::Lerp(InnerX, OuterX, Hash01(Seed + 1));
			LocalY = FMath::Lerp(-OuterY, OuterY, Hash01(Seed + 2));
		}
		else if (SidePick < 0.75f)
		{
			LocalX = FMath::Lerp(-OuterX, OuterX, Hash01(Seed + 1));
			LocalY = FMath::Lerp(InnerY, OuterY, Hash01(Seed + 2));
		}
		else
		{
			LocalX = FMath::Lerp(-OuterX, OuterX, Hash01(Seed + 1));
			LocalY = -FMath::Lerp(InnerY, OuterY, Hash01(Seed + 2));
		}

		const FVector WorldOffset = YawRot.RotateVector(FVector(LocalX, LocalY, 0.f));
		const float GroundZ = GetGroundHeight(World, Location.X + WorldOffset.X, Location.Y + WorldOffset.Y);
		UStaticMesh* MeshAsset = (Rock && (Index % 3) == 0) ? Rock : ((Index % 2) == 0 && Sphere ? Sphere : Cube);
		UInstancedStaticMeshComponent* Comp = MeshAsset == Rock ? RockComp : (MeshAsset == Sphere ? SphereComp : CubeComp);
		if (!Comp)
		{
			continue;
		}

		const float ScaleXY = 0.10f + Hash01(Seed + 3) * 0.10f;
		const float ScaleZ = 0.04f + Hash01(Seed + 4) * 0.04f;
		const FVector Scale = (MeshAsset == Rock)
			? FVector(0.08f + Hash01(Seed + 5) * 0.06f)
			: FVector(ScaleXY, ScaleXY * (0.8f + Hash01(Seed + 6) * 0.4f), ScaleZ);
		const FTransform StoneXform(
			FRotator(0.f, float(Seed % 360), 0.f),
			FVector(Location.X + WorldOffset.X, Location.Y + WorldOffset.Y, GroundZ + 4.f),
			Scale);
		Comp->AddInstance(StoneXform, true);
	}
}
