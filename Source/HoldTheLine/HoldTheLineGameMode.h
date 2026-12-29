#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FactionTypes.h"
#include "HoldTheLineGameMode.generated.h"

class ABuildingActor;
class AUnitCharacter;
class AResourceNode;

UCLASS()
class HOLDTHELINE_API AHoldTheLineGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHoldTheLineGameMode();

	virtual void StartPlay() override;
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	EMatchMode GetMatchMode() const { return MatchMode; }
	EAIDifficulty GetDifficulty() const { return Difficulty; }
	float GetTreatyTimeSeconds() const { return TreatyTimeSeconds; }

	static void EnsureWorldBasics(UWorld* World);
	static void EnsureEditorPreview(UWorld* World);

protected:
	void EnsureWorldBasics();
	void SpawnSkirmish();
	EMatchMode MatchMode = EMatchMode::Skirmish;
	EAIDifficulty Difficulty = EAIDifficulty::Medium;
	float TreatyTimeSeconds = 0.f;
	int32 NextPlayerIndex = 0;
	ABuildingActor* SpawnBuilding(EFaction Faction, EBuildingType Type, const FVector& Location, bool bComplete);
	AUnitCharacter* SpawnUnit(EFaction Faction, EUnitType Type, const FVector& Location);
	AResourceNode* SpawnResource(EResourceType Type, const FVector& Location, int32 Amount);
};
