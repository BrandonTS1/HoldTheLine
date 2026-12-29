#pragma once

#include "CoreMinimal.h"
#include "FactionTypes.h"

class UWorld;
class AActor;
class UMaterialInterface;
class UProceduralMeshComponent;

namespace HoldTheLineTerrain
{
	inline constexpr float HalfExtent = 16000.f;
	inline constexpr float CameraLimit = 14800.f;
	inline constexpr float PlaceLimit = 14200.f;
	inline constexpr int32 GridResolution = 513;

	float GetHeight(float X, float Y);
	float GetGroundHeight(const UWorld* World, float X, float Y);
	FVector SnapToGround(const UWorld* World, const FVector& Location, float HeightOffset);
	AActor* SpawnMassachusettsTerrain(UWorld* World);
	void SpawnColonyDressing(UWorld* World);
	void ClearGrassUnderFootprint(UWorld* World, const FVector& Location, const FVector& Extent, float YawDegrees, float Pad = 80.f);
	void SpawnFoundationGravel(UWorld* World, const FVector& Location, const FVector& Extent, float YawDegrees, float InnerPad, float OuterPad);
	void ClearGrassUnderExistingBuildings(UWorld* World);
	void SpawnColonialTowns(UWorld* World);
	void GetTownSites(TArray<FVector>& Centers, TArray<float>& Radii);
	void GetTownObstacles(const UWorld* World, TArray<FVector>& Centers, TArray<FVector>& Extents, TArray<float>& Yaws);
	void CollectMovementObstacles(const UWorld* World, TArray<FVector>& Centers, TArray<FVector>& Extents);
	float BuildingMoveClearance(float CapsuleRadius);
	float TownMoveClearance(float CapsuleRadius);
	float BuildingPathClearance(float CapsuleRadius);
	float TownPathClearance(float CapsuleRadius);
	float BuildingCornerPad(float CapsuleRadius);
	float TownCornerPad(float CapsuleRadius);
	float BuildingBlockClearance(float CapsuleRadius);
	float TownBlockClearance(float CapsuleRadius);
	bool OverlapsMovementObstacle(const UWorld* World, const FVector& Location, float BuildingClearance, float TownClearance);
	FVector PushOutOfMovementObstacles(const UWorld* World, const FVector& Location, float BuildingClearance, float TownClearance);
	AActor* SpawnDeadBody(UWorld* World, const FVector& Location, const FRotator& Rotation, EFaction Faction, int32 Seed);
}
