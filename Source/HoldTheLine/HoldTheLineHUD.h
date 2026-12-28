#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HoldTheLineHUD.generated.h"

UCLASS()
class HOLDTHELINE_API AHoldTheLineHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	void SetSelectionBox(bool bVisible, const FVector2D& Start, const FVector2D& End);
	void SetFormationLine(bool bVisible, const FVector2D& Start, const FVector2D& End, int32 Ranks);
	void SetRallyMarker(bool bVisible, const FVector2D& BuildingScreen, const FVector2D& RallyScreen);

protected:
	void DrawSelectedHealthBars();

	bool bDrawSelectionBox = false;
	FVector2D BoxStart = FVector2D::ZeroVector;
	FVector2D BoxEnd = FVector2D::ZeroVector;
	bool bDrawFormationLine = false;
	FVector2D LineStart = FVector2D::ZeroVector;
	FVector2D LineEnd = FVector2D::ZeroVector;
	int32 FormationRanks = 1;
	bool bDrawRallyMarker = false;
	FVector2D RallyBuildingScreen = FVector2D::ZeroVector;
	FVector2D RallyPointScreen = FVector2D::ZeroVector;
};
