#include "HoldTheLineGameMode.h"
#include "HoldTheLine.h"
#include "HoldTheLinePlayerController.h"
#include "HoldTheLineGameState.h"
#include "HoldTheLineHUD.h"
#include "HoldTheLinePlayerState.h"
#include "HoldTheLineGameInstance.h"
#include "RTSCameraPawn.h"
#include "BuildingActor.h"
#include "UnitCharacter.h"
#include "ResourceNode.h"
#include "SkirmishAI.h"
#include "LineFormationManager.h"
#include "TerrainGround.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/PostProcessVolume.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AHoldTheLineGameMode::AHoldTheLineGameMode()
{
	PlayerControllerClass = AHoldTheLinePlayerController::StaticClass();
	DefaultPawnClass = ARTSCameraPawn::StaticClass();
	GameStateClass = AHoldTheLineGameState::StaticClass();
	HUDClass = AHoldTheLineHUD::StaticClass();
	PlayerStateClass = AHoldTheLinePlayerState::StaticClass();
}

void AHoldTheLineGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	if (const UHoldTheLineGameInstance* Session = GetGameInstance<UHoldTheLineGameInstance>())
	{
		MatchMode = Session->GetMatchMode();
		Difficulty = Session->GetDifficulty();
		TreatyTimeSeconds = Session->GetTreatyTimeSeconds();
	}

	const FString ModeStr = UGameplayStatics::ParseOption(Options, TEXT("Mode"));
	if (ModeStr.Equals(TEXT("Multiplayer"), ESearchCase::IgnoreCase))
	{
		MatchMode = EMatchMode::Multiplayer;
	}
	else if (ModeStr.Equals(TEXT("Skirmish"), ESearchCase::IgnoreCase))
	{
		MatchMode = EMatchMode::Skirmish;
	}

	const FString DiffStr = UGameplayStatics::ParseOption(Options, TEXT("Diff"));
	if (!DiffStr.IsEmpty())
	{
		Difficulty = static_cast<EAIDifficulty>(FMath::Clamp(FCString::Atoi(*DiffStr), 0, 2));
	}

	const FString TreatyStr = UGameplayStatics::ParseOption(Options, TEXT("Treaty"));
	if (!TreatyStr.IsEmpty())
	{
		TreatyTimeSeconds = FMath::Clamp(FCString::Atof(*TreatyStr), 0.f, 600.f);
	}
	if (MatchMode != EMatchMode::Multiplayer)
	{
		TreatyTimeSeconds = 0.f;
	}
}

void AHoldTheLineGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	if (MatchMode == EMatchMode::Multiplayer && GetNumPlayers() >= 2)
	{
		ErrorMessage = TEXT("This match already has two players.");
	}
}

void AHoldTheLineGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	if (AHoldTheLinePlayerState* PS = NewPlayer ? NewPlayer->GetPlayerState<AHoldTheLinePlayerState>() : nullptr)
	{
		PS->SetFaction(NextPlayerIndex == 0 ? EFaction::Continental : EFaction::British);
	}
	++NextPlayerIndex;
	if (MatchMode == EMatchMode::Multiplayer && NextPlayerIndex >= 2)
	{
		if (UHoldTheLineGameInstance* Session = GetGameInstance<UHoldTheLineGameInstance>())
		{
			Session->SetRemotePlayerJoined(true);
		}
	}
}

void AHoldTheLineGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
	if (MatchMode != EMatchMode::Multiplayer)
	{
		return;
	}

	if (UHoldTheLineGameInstance* Session = GetGameInstance<UHoldTheLineGameInstance>())
	{
		Session->SetRemotePlayerJoined(false);
		if (Exiting && Exiting->IsLocalController())
		{
			Session->ReturnToMenu();
		}
	}
}

void AHoldTheLineGameMode::StartPlay()
{
	EnsureWorldBasics();
	SpawnSkirmish();
	if (AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
	{
		GS->MatchMode = MatchMode;
		GS->Difficulty = Difficulty;
		if (MatchMode == EMatchMode::Multiplayer)
		{
			GS->StartTreaty(TreatyTimeSeconds);
		}
	}
	Super::StartPlay();
}

void AHoldTheLineGameMode::EnsureWorldBasics()
{
	EnsureWorldBasics(GetWorld());
}

namespace
{
	void ApplySkirmishLook(UWorld* World, bool bEditorPreview)
	{
		if (!World)
		{
			return;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (bEditorPreview)
		{
			SpawnParams.ObjectFlags |= RF_Transient;
		}

		TArray<AActor*> Lights;
		UGameplayStatics::GetAllActorsOfClass(World, ADirectionalLight::StaticClass(), Lights);
		if (Lights.Num() == 0)
		{
			ADirectionalLight* SpawnedSun = World->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 2000.f), FRotator(-50.f, 35.f, 0.f), SpawnParams);
			if (SpawnedSun)
			{
				Lights.Add(SpawnedSun);
			}
		}
		for (AActor* LightActor : Lights)
		{
			if (ADirectionalLight* Sun = Cast<ADirectionalLight>(LightActor))
			{
				Sun->SetActorRotation(FRotator(-36.f, 48.f, 0.f));
				if (UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
				{
					Light->SetMobility(EComponentMobility::Movable);
					Light->SetIntensity(15.5f);
					Light->SetAtmosphereSunLight(true);
					Light->SetLightColor(FLinearColor(1.f, 0.93f, 0.80f));
					Light->SetCastShadows(true);
					Light->SetDynamicShadowDistanceMovableLight(22000.f);
					Light->ContactShadowLength = 0.14f;
					Light->bCastVolumetricShadow = true;
				}
			}
		}

		TArray<AActor*> Skies;
		UGameplayStatics::GetAllActorsOfClass(World, ASkyLight::StaticClass(), Skies);
		if (Skies.Num() == 0)
		{
			if (ASkyLight* SpawnedSky = World->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
			{
				Skies.Add(SpawnedSky);
			}
		}
		for (AActor* SkyActor : Skies)
		{
			if (ASkyLight* Sky = Cast<ASkyLight>(SkyActor))
			{
				if (USkyLightComponent* SkyComp = Sky->GetLightComponent())
				{
					SkyComp->SetMobility(EComponentMobility::Movable);
					SkyComp->SetIntensity(2.35f);
					SkyComp->SetLightColor(FLinearColor(0.78f, 0.82f, 0.88f));
					SkyComp->RecaptureSky();
				}
			}
		}

		TArray<AActor*> Fogs;
		UGameplayStatics::GetAllActorsOfClass(World, AExponentialHeightFog::StaticClass(), Fogs);
		if (Fogs.Num() == 0)
		{
			if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
			{
				Fogs.Add(Fog);
			}
		}
		for (AActor* FogActor : Fogs)
		{
			if (AExponentialHeightFog* Fog = Cast<AExponentialHeightFog>(FogActor))
			{
				if (UExponentialHeightFogComponent* FogComp = Fog->GetComponent())
				{
					FogComp->SetFogDensity(0.009f);
					FogComp->SetFogHeightFalloff(0.14f);
					FogComp->SetFogInscatteringColor(FLinearColor(0.68f, 0.70f, 0.66f));
					FogComp->SetVolumetricFog(false);
				}
			}
		}

		TArray<AActor*> Atmospheres;
		UGameplayStatics::GetAllActorsOfClass(World, ASkyAtmosphere::StaticClass(), Atmospheres);
		if (Atmospheres.Num() == 0)
		{
			World->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		}

		TArray<AActor*> PostVolumes;
		UGameplayStatics::GetAllActorsOfClass(World, APostProcessVolume::StaticClass(), PostVolumes);
		if (PostVolumes.Num() == 0)
		{
			if (APostProcessVolume* PP = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams))
			{
				PP->bUnbound = true;
				PP->Settings.bOverride_AutoExposureMethod = true;
				PP->Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
				PP->Settings.bOverride_AutoExposureBias = true;
				PP->Settings.AutoExposureBias = 0.35f;
				PP->Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
				PP->Settings.AutoExposureApplyPhysicalCameraExposure = false;
				PP->Settings.bOverride_AmbientOcclusionIntensity = true;
				PP->Settings.AmbientOcclusionIntensity = 0.72f;
				PP->Settings.bOverride_AmbientOcclusionRadius = true;
				PP->Settings.AmbientOcclusionRadius = 160.f;
				PP->Settings.bOverride_BloomIntensity = true;
				PP->Settings.BloomIntensity = 0.28f;
				PP->Settings.bOverride_VignetteIntensity = true;
				PP->Settings.VignetteIntensity = 0.32f;
				PP->Settings.bOverride_ColorSaturation = true;
				PP->Settings.ColorSaturation = FVector4(0.94f, 0.96f, 0.88f, 1.f);
				PP->Settings.bOverride_ColorContrast = true;
				PP->Settings.ColorContrast = FVector4(1.08f, 1.06f, 1.03f, 1.f);
				PP->Settings.bOverride_ColorGain = true;
				PP->Settings.ColorGain = FVector4(1.04f, 1.00f, 0.92f, 1.f);
			}
		}
	}

	void HidePlaceholderGround(UWorld* World, bool bHideInEditor)
	{
		TArray<AActor*> Meshes;
		UGameplayStatics::GetAllActorsOfClass(World, AStaticMeshActor::StaticClass(), Meshes);
		for (AActor* Actor : Meshes)
		{
			if (Actor && Actor->ActorHasTag(TEXT("SkirmishGround")))
			{
				Actor->SetActorHiddenInGame(true);
				Actor->SetActorEnableCollision(false);
#if WITH_EDITOR
				if (bHideInEditor)
				{
					Actor->SetIsTemporarilyHiddenInEditor(true);
				}
#endif
			}
		}
	}
}

void AHoldTheLineGameMode::EnsureWorldBasics(UWorld* World)
{
	if (!World)
	{
		return;
	}

	ApplySkirmishLook(World, false);
	HidePlaceholderGround(World, false);
	HoldTheLineTerrain::SpawnMassachusettsTerrain(World);
	HoldTheLineTerrain::SpawnColonyDressing(World);
}

void AHoldTheLineGameMode::EnsureEditorPreview(UWorld* World)
{
#if WITH_EDITOR
	if (!World || World->WorldType != EWorldType::Editor)
	{
		return;
	}

	const FString MapName = World->GetMapName();
	const FString PackageName = World->GetOutermost() ? World->GetOutermost()->GetName() : FString();
	if (!MapName.Contains(TEXT("Skirmish_LexingtonRoad")) && !PackageName.Contains(TEXT("Skirmish_LexingtonRoad")))
	{
		return;
	}

	ApplySkirmishLook(World, true);
	HidePlaceholderGround(World, true);
	AActor* Ground = HoldTheLineTerrain::SpawnMassachusettsTerrain(World);
	UE_LOG(LogHoldTheLine, Log, TEXT("Editor preview ready for %s ground=%s"), *MapName, Ground ? TEXT("yes") : TEXT("no"));
#else
	(void)World;
#endif
}

ABuildingActor* AHoldTheLineGameMode::SpawnBuilding(EFaction Faction, EBuildingType Type, const FVector& Location, bool bComplete)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(Type);
	const FVector Snapped = HoldTheLineTerrain::SnapToGround(GetWorld(), Location, Stats.Extent.Z);
	ABuildingActor* Building = GetWorld()->SpawnActor<ABuildingActor>(ABuildingActor::StaticClass(), Snapped, FRotator::ZeroRotator, Params);
	if (Building)
	{
		Building->InitializeBuilding(Faction, Type, bComplete);
	}
	return Building;
}

AUnitCharacter* AHoldTheLineGameMode::SpawnUnit(EFaction Faction, EUnitType Type, const FVector& Location)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FUnitStats Stats = FHoldTheLineData::GetUnitStats(Faction, Type);
	const FVector Snapped = HoldTheLineTerrain::SnapToGround(GetWorld(), Location, Stats.CapsuleHalfHeight);
	AUnitCharacter* Unit = GetWorld()->SpawnActor<AUnitCharacter>(AUnitCharacter::StaticClass(), Snapped, FRotator::ZeroRotator, Params);
	if (Unit)
	{
		Unit->InitializeUnit(Faction, Type);
	}
	return Unit;
}

AResourceNode* AHoldTheLineGameMode::SpawnResource(EResourceType Type, const FVector& Location, int32 Amount)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Snapped = HoldTheLineTerrain::SnapToGround(GetWorld(), Location, 0.f);
	AResourceNode* Node = GetWorld()->SpawnActor<AResourceNode>(AResourceNode::StaticClass(), Snapped, FRotator::ZeroRotator, Params);
	if (Node)
	{
		Node->InitializeNode(Type, Amount);
	}
	return Node;
}

void AHoldTheLineGameMode::SpawnSkirmish()
{
	FActorSpawnParameters FormationParams;
	FormationParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GetWorld()->SpawnActor<ALineFormationManager>(ALineFormationManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, FormationParams);

	const FVector ContinentalHQ = HoldTheLineTerrain::SnapToGround(GetWorld(), FVector(-5000.f, -5000.f, 0.f), 180.f);
	const FVector BritishHQ = HoldTheLineTerrain::SnapToGround(GetWorld(), FVector(5000.f, 5000.f, 0.f), 180.f);
	SpawnBuilding(EFaction::Continental, EBuildingType::Headquarters, ContinentalHQ, true);
	SpawnBuilding(EFaction::British, EBuildingType::Headquarters, BritishHQ, true);

	for (int32 i = 0; i < 5; ++i)
	{
		SpawnUnit(EFaction::Continental, EUnitType::Worker, ContinentalHQ + FVector(460.f + i * 90.f, 620.f, 0.f));
		SpawnUnit(EFaction::British, EUnitType::Worker, BritishHQ + FVector(-460.f - i * 90.f, -620.f, 0.f));
	}
	for (int32 i = 0; i < 6; ++i)
	{
		SpawnUnit(EFaction::Continental, EUnitType::Line, ContinentalHQ + FVector(280.f + i * 118.f, 560.f, 0.f));
		SpawnUnit(EFaction::British, EUnitType::Line, BritishHQ + FVector(-280.f - i * 118.f, -560.f, 0.f));
	}
	SpawnUnit(EFaction::Continental, EUnitType::Cavalry, ContinentalHQ + FVector(220.f, 720.f, 0.f));
	SpawnUnit(EFaction::British, EUnitType::Cavalry, BritishHQ + FVector(-220.f, -720.f, 0.f));

	// Starting stores around each camp, then timber, crops, and powder across the fields and towns.
	for (int32 i = 0; i < 8; ++i)
	{
		SpawnResource(EResourceType::Timber, FVector(-6200.f + (i % 4) * 180.f, -4300.f - (i / 4) * 180.f, 0.f), 420);
		SpawnResource(EResourceType::Timber, FVector(6200.f - (i % 4) * 180.f, 4300.f + (i / 4) * 180.f, 0.f), 420);
	}
	for (int32 i = 0; i < 4; ++i)
	{
		SpawnResource(EResourceType::Food, FVector(-4300.f, -6200.f + i * 220.f, 0.f), 380);
		SpawnResource(EResourceType::Food, FVector(4300.f, 6200.f - i * 220.f, 0.f), 380);
		SpawnResource(EResourceType::Powder, FVector(-3600.f, -4700.f + i * 160.f, 0.f), 300);
		SpawnResource(EResourceType::Powder, FVector(3600.f, 4700.f - i * 160.f, 0.f), 300);
	}

	const FVector TimberGroves[] = {
		FVector(-11000.f, 2200.f, 0.f), FVector(11000.f, -2000.f, 0.f),
		FVector(-2200.f, -11400.f, 0.f), FVector(1800.f, 11200.f, 0.f),
		FVector(-6400.f, 6600.f, 0.f), FVector(6600.f, -6400.f, 0.f)
	};
	for (const FVector& Grove : TimberGroves)
	{
		for (int32 i = 0; i < 5; ++i)
		{
			SpawnResource(EResourceType::Timber, Grove + FVector((i % 3) * 170.f, (i / 3) * 170.f, 0.f), 380);
		}
	}

	const FVector CropFields[] = {
		FVector(-9000.f, 1600.f, 0.f), FVector(-1600.f, 9000.f, 0.f),
		FVector(8400.f, -2000.f, 0.f), FVector(1600.f, -8800.f, 0.f),
		FVector(-7600.f, -8600.f, 0.f), FVector(8800.f, 8000.f, 0.f),
		FVector(-3000.f, 4000.f, 0.f), FVector(3600.f, -3400.f, 0.f)
	};
	for (const FVector& Field : CropFields)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			SpawnResource(EResourceType::Food, Field + FVector(i * 200.f, (i % 2) * 180.f, 0.f), 340);
		}
	}

	const FVector PowderStores[] = {
		FVector(-3000.f, 4500.f, 0.f), FVector(4000.f, -3900.f, 0.f),
		FVector(-8600.f, -8200.f, 0.f), FVector(8400.f, 7600.f, 0.f),
		FVector(200.f, 200.f, 0.f)
	};
	for (const FVector& Store : PowderStores)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			SpawnResource(EResourceType::Powder, Store + FVector(i * 150.f, 80.f, 0.f), 280);
		}
	}

	if (MatchMode != EMatchMode::Multiplayer)
	{
		ASkirmishAI* AI = GetWorld()->SpawnActor<ASkirmishAI>(ASkirmishAI::StaticClass(), BritishHQ, FRotator::ZeroRotator);
		if (AI)
		{
			AI->InitializeAI(EFaction::British);
			AI->SetDifficulty(Difficulty);
		}
	}

	if (AHoldTheLineGameState* GS = GetWorld()->GetGameState<AHoldTheLineGameState>())
	{
		GS->InitializeTowns();
	}
}
