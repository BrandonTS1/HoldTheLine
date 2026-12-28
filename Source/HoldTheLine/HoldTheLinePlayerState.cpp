#include "HoldTheLinePlayerState.h"
#include "Net/UnrealNetwork.h"

AHoldTheLinePlayerState::AHoldTheLinePlayerState()
{
	bReplicates = true;
}

void AHoldTheLinePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHoldTheLinePlayerState, Faction);
}

void AHoldTheLinePlayerState::OnRep_Faction()
{
}

void AHoldTheLinePlayerState::SetFaction(EFaction InFaction)
{
	Faction = InFaction;
}
