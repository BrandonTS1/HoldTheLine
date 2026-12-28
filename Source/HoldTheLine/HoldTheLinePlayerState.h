#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "FactionTypes.h"
#include "HoldTheLinePlayerState.generated.h"

UCLASS()
class HOLDTHELINE_API AHoldTheLinePlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AHoldTheLinePlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetFaction(EFaction InFaction);
	EFaction GetFaction() const { return Faction; }

protected:
	UPROPERTY(ReplicatedUsing = OnRep_Faction)
	EFaction Faction = EFaction::Continental;

	UFUNCTION()
	void OnRep_Faction();
};
