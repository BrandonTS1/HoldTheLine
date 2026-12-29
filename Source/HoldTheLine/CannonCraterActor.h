#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CannonCraterActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class HOLDTHELINE_API ACannonCraterActor : public AActor
{
	GENERATED_BODY()

public:
	ACannonCraterActor();

	void InitCrater(float Radius);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Crater")
	TObjectPtr<UStaticMeshComponent> PitMesh;

	UPROPERTY(VisibleAnywhere, Category = "Crater")
	TObjectPtr<UStaticMeshComponent> RimMesh;

	UPROPERTY(ReplicatedUsing = OnRep_Radius)
	float CraterRadius = 80.f;

	UFUNCTION()
	void OnRep_Radius();
};
