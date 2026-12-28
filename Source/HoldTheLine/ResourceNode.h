#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactionTypes.h"
#include "ResourceNode.generated.h"

class UStaticMeshComponent;
class USceneComponent;

UCLASS()
class HOLDTHELINE_API AResourceNode : public AActor
{
	GENERATED_BODY()

public:
	AResourceNode();

	void InitializeNode(EResourceType InType, int32 InAmount);
	EResourceType GetResourceType() const { return ResourceType; }
	int32 GetRemaining() const { return Remaining; }
	bool IsDepleted() const { return Remaining <= 0; }
	int32 Harvest(int32 Requested);
	FVector GetWorkLocation() const;

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(VisibleAnywhere, Category = "Resource")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, Category = "Resource")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(ReplicatedUsing = OnRep_NodeState, VisibleAnywhere, Category = "Resource")
	EResourceType ResourceType = EResourceType::Timber;

	UPROPERTY(ReplicatedUsing = OnRep_NodeState, VisibleAnywhere, Category = "Resource")
	int32 Remaining = 400;

	UFUNCTION()
	void OnRep_NodeState();

	void ApplyVisuals();
	UStaticMesh* LoadResourceMesh() const;
	float GetTargetHeight() const;
};
