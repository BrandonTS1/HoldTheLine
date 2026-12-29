#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "HoldTheLineAudio.generated.h"

class UAudioComponent;
class UHoldTheLineGameInstance;

UCLASS()
class HOLDTHELINE_API UHoldTheLineLoopWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	void SetLoopPcm(const TArray<uint8>& InPcm, int32 InSampleRate, int32 InChannels);

protected:
	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

private:
	TArray<uint8> LoopPcm;
	int32 Cursor = 0;
	int32 Channels = 1;
};

UENUM()
enum class EHoldTheLineSound : uint8
{
	MusketFire,
	CannonFire,
	Hit,
	Death,
	Footstep,
	Gather,
	Construction,
	BuildingComplete,
	TrainComplete,
	UIClick,
	Pause,
	TownCapture,
	Victory,
	Defeat,
	Drum,
	Trumpet,
	Count
};

UCLASS()
class HOLDTHELINE_API UHoldTheLineAudio : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(UHoldTheLineGameInstance* InOwner);
	void Play(const UObject* WorldContext, EHoldTheLineSound Sound, const FVector* Location = nullptr, float Pitch = 1.f);
	void PlayUI(const UObject* WorldContext, EHoldTheLineSound Sound = EHoldTheLineSound::UIClick);
	void ApplyMasterVolume(const UObject* WorldContext) const;
	void TickRecovery(float DeltaSeconds);
	void SetMenuMusic(bool bPlay);
	UAudioComponent* SpawnSupportLoop(const UObject* WorldContext, EHoldTheLineSound Sound, const FVector& Location);
	void UpdateSupportLoop(UAudioComponent* Component, EHoldTheLineSound Sound, const FVector& Location) const;
	void StopSupportLoop(UAudioComponent* Component) const;

	static UHoldTheLineAudio* Get(const UObject* WorldContext);
	static void PlayCue(const UObject* WorldContext, EHoldTheLineSound Sound, const FVector& Location, float Pitch = 1.f);
	static void PlayCue2D(const UObject* WorldContext, EHoldTheLineSound Sound, float Pitch = 1.f);

private:
	void BuildCues();
	void BuildCue(EHoldTheLineSound Sound, const TArray<int16>& Samples, int32 SampleRate);
	void LoadRecordedCues();
	bool TryLoadWavCue(EHoldTheLineSound Sound, const TCHAR* FileName);
	bool LoadPcmWav(const TCHAR* FileName, TArray<uint8>& OutPcm, int32& OutSampleRate, int32& OutChannels, bool bForceMono) const;
	UHoldTheLineLoopWave* MakeLoopWave(EHoldTheLineSound Sound) const;
	USoundWaveProcedural* MakePlaybackWave(EHoldTheLineSound Sound);
	void PruneLiveWaves();
	bool ShouldPlay(EHoldTheLineSound Sound) const;
	void MarkPlayed(EHoldTheLineSound Sound);
	float GetPlayVolume(EHoldTheLineSound Sound, const UObject* WorldContext, const FVector* Location) const;
	bool IsUISound(EHoldTheLineSound Sound) const;

	UPROPERTY()
	TObjectPtr<UHoldTheLineGameInstance> OwnerInstance;

	UPROPERTY()
	TArray<TObjectPtr<USoundWaveProcedural>> LiveWaves;

	TArray<float> LiveWaveExpire;

	UPROPERTY()
	TObjectPtr<UAudioComponent> MenuMusicComponent;

	UPROPERTY()
	TObjectPtr<UHoldTheLineLoopWave> MenuMusicWave;

	bool bMenuMusicReady = false;

	TMap<EHoldTheLineSound, TArray<uint8>> CuePCM;
	TMap<EHoldTheLineSound, float> CueDuration;
	TMap<EHoldTheLineSound, int32> CueSampleRate;
	TMap<EHoldTheLineSound, float> LastPlayTime;
	TMap<EHoldTheLineSound, int32> RecentPlayCount;
	float RecentWindowStart = 0.f;
	float RecoveryTimer = 0.f;
};
