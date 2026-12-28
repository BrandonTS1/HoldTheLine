#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactionTypes.h"
#include "TownFlagActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class HOLDTHELINE_API ATownFlagActor : public AActor
{
	GENERATED_BODY()

public:
	ATownFlagActor();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void InitializeFlag(int32 InTownIndex, const FVector& TownCenter);
	void SetOwnerFaction(EFaction NewOwner);
	void SetRaised(bool bRaised);
	EFaction GetOwnerFaction() const { return OwnerFaction; }
	int32 GetTownIndex() const { return TownIndex; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Flag")
	TObjectPtr<UStaticMeshComponent> PoleMesh;

	UPROPERTY(VisibleAnywhere, Category = "Flag")
	TObjectPtr<UStaticMeshComponent> FlagMesh;

	UPROPERTY(ReplicatedUsing = OnRep_FlagState)
	EFaction OwnerFaction = EFaction::Neutral;

	UPROPERTY(Replicated)
	int32 TownIndex = INDEX_NONE;

	UPROPERTY(ReplicatedUsing = OnRep_FlagState)
	bool bRaised = false;

	float RaiseAlpha = 0.f;
	float TargetRaiseAlpha = 0.f;
	bool bMaterialsApplied = false;

	UFUNCTION()
	void OnRep_FlagState();

	void ApplyFlagPose();
	void ApplyFlagMaterials();
};
