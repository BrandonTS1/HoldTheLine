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

protected:
	UPROPERTY(VisibleAnywhere, Category = "Crater")
	TObjectPtr<UStaticMeshComponent> PitMesh;

	UPROPERTY(VisibleAnywhere, Category = "Crater")
	TObjectPtr<UStaticMeshComponent> RimMesh;
};
