#include "HoldTheLineHUD.h"
#include "HoldTheLinePlayerController.h"
#include "HoldTheLineGameState.h"
#include "UnitCharacter.h"
#include "BuildingActor.h"
#include "Engine/World.h"

void AHoldTheLineHUD::SetSelectionBox(bool bVisible, const FVector2D& Start, const FVector2D& End)
{
	bDrawSelectionBox = bVisible;
	BoxStart = Start;
	BoxEnd = End;
}

void AHoldTheLineHUD::SetFormationLine(bool bVisible, const FVector2D& Start, const FVector2D& End, int32 Ranks)
{
	bDrawFormationLine = bVisible;
	LineStart = Start;
	LineEnd = End;
	FormationRanks = FMath::Max(1, Ranks);
}

void AHoldTheLineHUD::SetRallyMarker(bool bVisible, const FVector2D& BuildingScreen, const FVector2D& RallyScreen)
{
	bDrawRallyMarker = bVisible;
	RallyBuildingScreen = BuildingScreen;
	RallyPointScreen = RallyScreen;
}

void AHoldTheLineHUD::DrawSelectedHealthBars()
{
	AHoldTheLinePlayerController* PC = Cast<AHoldTheLinePlayerController>(GetOwningPlayerController());
	if (!PC)
	{
		return;
	}

	auto DrawBar = [this, PC](const FVector& WorldLocation, float HeightOffset, float Percent, float Width)
	{
		FVector2D Screen;
		if (!PC->ProjectWorldLocationToScreen(WorldLocation + FVector(0.f, 0.f, HeightOffset), Screen))
		{
			return;
		}

		const float Height = Width > 40.f ? 6.f : 4.f;
		const float X = Screen.X - Width * 0.5f;
		const float Y = Screen.Y;
		DrawRect(FLinearColor(0.05f, 0.05f, 0.06f, 0.8f), X - 1.f, Y - 1.f, Width + 2.f, Height + 2.f);
		DrawRect(FLinearColor(0.16f, 0.16f, 0.18f, 0.9f), X, Y, Width, Height);
		const FLinearColor Fill = Percent < 0.35f
			? FLinearColor(0.78f, 0.28f, 0.22f, 0.95f)
			: FLinearColor(0.42f, 0.74f, 0.38f, 0.95f);
		DrawRect(Fill, X, Y, Width * FMath::Clamp(Percent, 0.f, 1.f), Height);
	};

	for (AUnitCharacter* Unit : PC->GetSelectedUnits())
	{
		if (!IsValid(Unit) || Unit->IsDead())
		{
			continue;
		}
		const float Percent = Unit->GetMaxHealth() > 0.f ? Unit->GetHealth() / Unit->GetMaxHealth() : 0.f;
		DrawBar(Unit->GetActorLocation(), Unit->GetStats().CapsuleHalfHeight + 18.f, Percent, 36.f);
	}

	ABuildingActor* SelectedBuilding = PC->GetSelectedBuilding();
	if (IsValid(SelectedBuilding) && !SelectedBuilding->IsDestroyed())
	{
		const float Percent = SelectedBuilding->IsComplete()
			? (SelectedBuilding->GetMaxHealth() > 0.f ? SelectedBuilding->GetHealth() / SelectedBuilding->GetMaxHealth() : 0.f)
			: SelectedBuilding->GetConstructionProgress();
		DrawBar(SelectedBuilding->GetActorLocation(), SelectedBuilding->GetFootprintExtent().Z + 24.f, Percent, 72.f);
	}

	if (const AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		for (ABuildingActor* Building : GS->GetBuildings())
		{
			if (!IsValid(Building) || Building->IsDestroyed() || Building->IsGhost() || !Building->HasBeenDamaged())
			{
				continue;
			}
			if (Building == SelectedBuilding)
			{
				continue;
			}
			const float Percent = Building->GetMaxHealth() > 0.f ? Building->GetHealth() / Building->GetMaxHealth() : 0.f;
			DrawBar(Building->GetActorLocation(), Building->GetFootprintExtent().Z + 28.f, Percent, 72.f);
		}
	}
}

void AHoldTheLineHUD::DrawHUD()
{
	Super::DrawHUD();
	DrawSelectedHealthBars();

	if (bDrawSelectionBox)
	{
		const float MinX = FMath::Min(BoxStart.X, BoxEnd.X);
		const float MinY = FMath::Min(BoxStart.Y, BoxEnd.Y);
		const float MaxX = FMath::Max(BoxStart.X, BoxEnd.X);
		const float MaxY = FMath::Max(BoxStart.Y, BoxEnd.Y);
		DrawRect(FLinearColor(0.86f, 0.74f, 0.38f, 0.10f), MinX, MinY, MaxX - MinX, MaxY - MinY);
		const FLinearColor Edge(0.90f, 0.78f, 0.42f, 0.95f);
		DrawLine(MinX, MinY, MaxX, MinY, Edge, 1.4f);
		DrawLine(MaxX, MinY, MaxX, MaxY, Edge, 1.4f);
		DrawLine(MaxX, MaxY, MinX, MaxY, Edge, 1.4f);
		DrawLine(MinX, MaxY, MinX, MinY, Edge, 1.4f);
	}

	if (bDrawFormationLine)
	{
		const FLinearColor LineColor(0.93f, 0.86f, 0.58f, 1.f);
		const FVector2D Delta = LineEnd - LineStart;
		const float Length = Delta.Size();
		const FVector2D Dir = Length > 1.f ? Delta / Length : FVector2D(1.f, 0.f);
		const FVector2D Side(-Dir.Y, Dir.X);
		for (int32 Rank = 0; Rank < FormationRanks; ++Rank)
		{
			const FVector2D Offset = Side * (Rank * 16.f);
			const FVector2D A = LineStart + Offset;
			const FVector2D B = LineEnd + Offset;
			DrawLine(A.X, A.Y, B.X, B.Y, LineColor, Rank == 0 ? 2.6f : 1.4f);
		}
	}

	if (bDrawRallyMarker)
	{
		const FLinearColor RallyColor(0.90f, 0.74f, 0.28f, 1.f);
		DrawLine(RallyBuildingScreen.X, RallyBuildingScreen.Y, RallyPointScreen.X, RallyPointScreen.Y, RallyColor, 1.5f);
		DrawRect(FLinearColor(0.90f, 0.74f, 0.28f, 0.9f), RallyPointScreen.X - 5.f, RallyPointScreen.Y - 5.f, 10.f, 10.f);
		DrawLine(RallyPointScreen.X, RallyPointScreen.Y - 16.f, RallyPointScreen.X, RallyPointScreen.Y + 5.f, RallyColor, 2.f);
	}
}
