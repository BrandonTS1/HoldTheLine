#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GraveCrossActor.generated.h"

class UStaticMeshComponent;

UCLASS()
class HOLDTHELINE_API AGraveCrossActor : public AActor
{
	GENERATED_BODY()

public:
	AGraveCrossActor();

	virtual void BeginPlay() override;
	void InitCross();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Grave")
	TObjectPtr<UStaticMeshComponent> PostMesh;

	UPROPERTY(VisibleAnywhere, Category = "Grave")
	TObjectPtr<UStaticMeshComponent> BarMesh;

	void ApplyCrossVisuals();
};
