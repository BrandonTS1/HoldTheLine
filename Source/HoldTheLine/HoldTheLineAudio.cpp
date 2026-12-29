#include "HoldTheLineAudio.h"
#include "HoldTheLineGameInstance.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundGroups.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "AudioDevice.h"
#include "Audio.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	constexpr int32 DefaultSampleRate = 22050;

	void WriteSample(TArray<int16>& Out, float Sample)
	{
		Out.Add(static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 32767.f));
	}

	float Env(float T, float Attack, float Decay)
	{
		if (T < Attack)
		{
			return T / FMath::Max(Attack, 0.0001f);
		}
		return FMath::Exp(-(T - Attack) / FMath::Max(Decay, 0.0001f));
	}

	float Noise()
	{
		return FMath::FRandRange(-1.f, 1.f);
	}

	TArray<int16> MakeBuffer(float Seconds, int32 SampleRate = DefaultSampleRate)
	{
		TArray<int16> Samples;
		Samples.Reserve(FMath::Max(1, FMath::RoundToInt(Seconds * SampleRate)));
		return Samples;
	}

	TArray<int16> MakeMusket()
	{
		const float Seconds = 0.22f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		float Low = 0.f;
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			const float Crack = Noise() * Env(T, 0.002f, 0.018f) * 0.95f;
			Low = Low * 0.86f + Noise() * 0.14f;
			const float Body = Low * Env(T, 0.004f, 0.07f) * 0.55f;
			const float Thump = FMath::Sin(2.f * PI * 92.f * T) * Env(T, 0.003f, 0.05f) * 0.35f;
			WriteSample(Out, Crack + Body + Thump);
		}
		return Out;
	}

	TArray<int16> MakeCannon()
	{
		const float Seconds = 0.62f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		float Rumble = 0.f;
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			Rumble = Rumble * 0.94f + Noise() * 0.06f;
			const float Boom = FMath::Sin(2.f * PI * (58.f - T * 18.f) * T) * Env(T, 0.006f, 0.22f) * 0.85f;
			const float Crack = Noise() * Env(T, 0.001f, 0.03f) * 0.45f;
			WriteSample(Out, Boom + Rumble * Env(T, 0.01f, 0.28f) * 0.7f + Crack);
		}
		return Out;
	}

	TArray<int16> MakeHit()
	{
		const float Seconds = 0.14f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		float Wet = 0.f;
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			Wet = Wet * 0.7f + Noise() * 0.3f;
			const float Thud = FMath::Sin(2.f * PI * 140.f * T) * Env(T, 0.002f, 0.04f) * 0.4f;
			WriteSample(Out, Wet * Env(T, 0.001f, 0.045f) * 0.7f + Thud);
		}
		return Out;
	}

	TArray<int16> MakeDeath()
	{
		const float Seconds = 0.38f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			const float Fall = FMath::Sin(2.f * PI * (210.f - T * 280.f) * T) * Env(T, 0.01f, 0.16f) * 0.35f;
			const float Body = Noise() * Env(T, 0.004f, 0.12f) * 0.28f;
			WriteSample(Out, Fall + Body);
		}
		return Out;
	}

	TArray<int16> MakeFootstep()
	{
		const float Seconds = 0.07f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		float Soft = 0.f;
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			Soft = Soft * 0.6f + Noise() * 0.4f;
			WriteSample(Out, Soft * Env(T, 0.002f, 0.02f) * 0.28f);
		}
		return Out;
	}

	TArray<int16> MakeGather()
	{
		const float Seconds = 0.16f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			const float Chop = Noise() * Env(T, 0.001f, 0.025f) * 0.55f;
			const float Wood = FMath::Sin(2.f * PI * 320.f * T) * Env(T, 0.002f, 0.05f) * 0.22f;
			WriteSample(Out, Chop + Wood);
		}
		return Out;
	}

	TArray<int16> MakeConstruction()
	{
		const float Seconds = 0.11f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			const float Tap = FMath::Sin(2.f * PI * 540.f * T) * Env(T, 0.001f, 0.03f) * 0.4f;
			WriteSample(Out, Tap + Noise() * Env(T, 0.001f, 0.018f) * 0.25f);
		}
		return Out;
	}

	TArray<int16> MakeChime(float A, float B, float Seconds)
	{
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			const float First = FMath::Sin(2.f * PI * A * T) * Env(T, 0.01f, 0.18f);
			const float SecondT = FMath::Max(0.f, T - 0.09f);
			const float Second = T >= 0.09f ? FMath::Sin(2.f * PI * B * SecondT) * Env(SecondT, 0.01f, 0.2f) : 0.f;
			WriteSample(Out, (First * 0.32f) + (Second * 0.28f));
		}
		return Out;
	}

	TArray<int16> MakeClick(float Freq, float Seconds, float Gain)
	{
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			WriteSample(Out, FMath::Sin(2.f * PI * Freq * T) * Env(T, 0.001f, Seconds * 0.35f) * Gain);
		}
		return Out;
	}

	TArray<int16> MakeFanfare(bool bVictory)
	{
		const float Seconds = bVictory ? 0.85f : 0.8f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		const float Notes[3] = {
			bVictory ? 392.f : 330.f,
			bVictory ? 494.f : 262.f,
			bVictory ? 587.f : 196.f
		};
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			float Sample = 0.f;
			for (int32 n = 0; n < 3; ++n)
			{
				const float Start = n * 0.18f;
				if (T >= Start)
				{
					const float Local = T - Start;
					Sample += FMath::Sin(2.f * PI * Notes[n] * Local) * Env(Local, 0.02f, 0.22f) * 0.22f;
				}
			}
			WriteSample(Out, Sample);
		}
		return Out;
	}

	TArray<int16> MakeTownCapture()
	{
		return MakeChime(349.f, 523.f, 0.55f);
	}

	TArray<int16> MakeDrum()
	{
		const float Seconds = 6.4f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		const float Hits[] = { 0.f, 0.4f, 0.8f, 1.2f, 1.6f, 2.0f, 2.4f, 2.8f, 3.2f, 3.6f, 4.0f, 4.4f, 4.8f, 5.2f, 5.6f, 6.0f };
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			float Sample = 0.f;
			for (float HitTime : Hits)
			{
				const float Local = T - HitTime;
				if (Local >= 0.f && Local < 0.18f)
				{
					const bool bAccent = FMath::IsNearlyEqual(FMath::Fmod(HitTime, 1.6f), 0.f, 0.05f);
					const float Body = FMath::Sin(2.f * PI * (bAccent ? 92.f : 140.f) * Local) * Env(Local, 0.002f, bAccent ? 0.09f : 0.05f);
					const float Snap = Noise() * Env(Local, 0.001f, 0.018f) * (bAccent ? 0.55f : 0.28f);
					Sample += Body * (bAccent ? 0.62f : 0.38f) + Snap;
				}
			}
			WriteSample(Out, Sample);
		}
		return Out;
	}

	TArray<int16> MakeTrumpet()
	{
		const float Seconds = 8.2f;
		TArray<int16> Out = MakeBuffer(Seconds);
		const int32 Count = FMath::RoundToInt(Seconds * DefaultSampleRate);
		const float Notes[] = { 349.23f, 440.f, 523.25f, 440.f, 392.f, 349.23f, 0.f, 392.f, 523.25f };
		const float Starts[] = { 0.1f, 0.9f, 1.7f, 2.6f, 3.4f, 4.2f, 5.2f, 5.8f, 6.7f };
		const float Lengths[] = { 0.55f, 0.55f, 0.7f, 0.55f, 0.55f, 0.7f, 0.f, 0.55f, 1.1f };
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / DefaultSampleRate;
			float Sample = 0.f;
			for (int32 n = 0; n < UE_ARRAY_COUNT(Notes); ++n)
			{
				if (Notes[n] <= 1.f)
				{
					continue;
				}
				const float Local = T - Starts[n];
				if (Local >= 0.f && Local < Lengths[n])
				{
					const float Harm = FMath::Sin(2.f * PI * Notes[n] * Local)
						+ 0.35f * FMath::Sin(2.f * PI * Notes[n] * 2.f * Local)
						+ 0.12f * FMath::Sin(2.f * PI * Notes[n] * 3.f * Local);
					Sample += Harm * Env(Local, 0.03f, Lengths[n] * 0.55f) * 0.22f;
				}
			}
			WriteSample(Out, Sample);
		}
		return Out;
	}
}

void UHoldTheLineAudio::Initialize(UHoldTheLineGameInstance* InOwner)
{
	OwnerInstance = InOwner;
	FApp::SetUnfocusedVolumeMultiplier(1.f);
	FApp::SetVolumeMultiplier(1.f);
	BuildCues();
}

UHoldTheLineAudio* UHoldTheLineAudio::Get(const UObject* WorldContext)
{
	if (!WorldContext)
	{
		return nullptr;
	}
	const UWorld* World = WorldContext->GetWorld();
	UHoldTheLineGameInstance* GI = World ? Cast<UHoldTheLineGameInstance>(World->GetGameInstance()) : Cast<UHoldTheLineGameInstance>(const_cast<UObject*>(WorldContext));
	return GI ? GI->GetAudio() : nullptr;
}

void UHoldTheLineAudio::PlayCue(const UObject* WorldContext, EHoldTheLineSound Sound, const FVector& Location, float Pitch)
{
	if (UHoldTheLineAudio* Audio = Get(WorldContext))
	{
		Audio->Play(WorldContext, Sound, &Location, Pitch);
	}
}

void UHoldTheLineAudio::PlayCue2D(const UObject* WorldContext, EHoldTheLineSound Sound, float Pitch)
{
	if (UHoldTheLineAudio* Audio = Get(WorldContext))
	{
		Audio->Play(WorldContext, Sound, nullptr, Pitch);
	}
}

void UHoldTheLineAudio::BuildCue(EHoldTheLineSound Sound, const TArray<int16>& Samples, int32 SampleRate)
{
	TArray<uint8> PCM;
	PCM.SetNumUninitialized(Samples.Num() * sizeof(int16));
	FMemory::Memcpy(PCM.GetData(), Samples.GetData(), PCM.Num());
	CuePCM.Add(Sound, MoveTemp(PCM));
	CueDuration.Add(Sound, static_cast<float>(Samples.Num()) / static_cast<float>(SampleRate));
	CueSampleRate.Add(Sound, SampleRate);
}

void UHoldTheLineAudio::BuildCues()
{
	CuePCM.Reset();
	BuildCue(EHoldTheLineSound::MusketFire, MakeMusket(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::CannonFire, MakeCannon(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Hit, MakeHit(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Death, MakeDeath(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Footstep, MakeFootstep(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Gather, MakeGather(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Construction, MakeConstruction(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::BuildingComplete, MakeChime(392.f, 523.f, 0.42f), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::TrainComplete, MakeChime(330.f, 440.f, 0.38f), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::UIClick, MakeClick(880.f, 0.045f, 0.28f), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Pause, MakeClick(420.f, 0.08f, 0.3f), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::TownCapture, MakeTownCapture(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Victory, MakeFanfare(true), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Defeat, MakeFanfare(false), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Drum, MakeDrum(), DefaultSampleRate);
	BuildCue(EHoldTheLineSound::Trumpet, MakeTrumpet(), DefaultSampleRate);
	LoadRecordedCues();
}

void UHoldTheLineAudio::LoadRecordedCues()
{
	TryLoadWavCue(EHoldTheLineSound::MusketFire, TEXT("MusketFire.wav"));
	TryLoadWavCue(EHoldTheLineSound::CannonFire, TEXT("CannonFire.wav"));
	TryLoadWavCue(EHoldTheLineSound::UIClick, TEXT("UIClick.wav"));
	TryLoadWavCue(EHoldTheLineSound::Pause, TEXT("Pause.wav"));
	TryLoadWavCue(EHoldTheLineSound::Hit, TEXT("Hit.wav"));
	TryLoadWavCue(EHoldTheLineSound::Death, TEXT("Death.wav"));
	TryLoadWavCue(EHoldTheLineSound::Footstep, TEXT("Footstep.wav"));
	TryLoadWavCue(EHoldTheLineSound::Gather, TEXT("Gather.wav"));
	TryLoadWavCue(EHoldTheLineSound::Construction, TEXT("Construction.wav"));
	TryLoadWavCue(EHoldTheLineSound::BuildingComplete, TEXT("BuildingComplete.wav"));
	TryLoadWavCue(EHoldTheLineSound::TrainComplete, TEXT("TrainComplete.wav"));
	TryLoadWavCue(EHoldTheLineSound::TownCapture, TEXT("TownCapture.wav"));
	TryLoadWavCue(EHoldTheLineSound::Victory, TEXT("Victory.wav"));
	TryLoadWavCue(EHoldTheLineSound::Defeat, TEXT("Defeat.wav"));
	TryLoadWavCue(EHoldTheLineSound::Drum, TEXT("Drum.wav"));
	TryLoadWavCue(EHoldTheLineSound::Trumpet, TEXT("Trumpet.wav"));

	TArray<uint8> MusicPcm;
	int32 MusicRate = 0;
	int32 MusicChannels = 0;
	bMenuMusicReady = LoadPcmWav(TEXT("MenuMusic.wav"), MusicPcm, MusicRate, MusicChannels, false);
	if (bMenuMusicReady)
	{
		MenuMusicWave = NewObject<UHoldTheLineLoopWave>(this);
		MenuMusicWave->SetLoopPcm(MusicPcm, MusicRate, MusicChannels);
		MenuMusicWave->SoundGroup = SOUNDGROUP_UI;
	}
}

bool UHoldTheLineAudio::LoadPcmWav(const TCHAR* FileName, TArray<uint8>& OutPcm, int32& OutSampleRate, int32& OutChannels, bool bForceMono) const
{
	OutPcm.Reset();
	OutSampleRate = 0;
	OutChannels = 0;
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("HoldTheLine/Audio") / FileName);
	TArray<uint8> FileData;
	if (!FFileHelper::LoadFileToArray(FileData, *Path) || FileData.Num() < 44)
	{
		return false;
	}

	FWaveModInfo WaveInfo;
	if (!WaveInfo.ReadWaveInfo(FileData.GetData(), FileData.Num()) || !WaveInfo.SampleDataStart || WaveInfo.SampleDataSize == 0)
	{
		return false;
	}

	const int32 BitsPerSample = WaveInfo.pBitsPerSample ? static_cast<int32>(*WaveInfo.pBitsPerSample) : 0;
	const int32 NumChannels = WaveInfo.pChannels ? static_cast<int32>(*WaveInfo.pChannels) : 0;
	const int32 SampleRate = WaveInfo.pSamplesPerSec ? static_cast<int32>(*WaveInfo.pSamplesPerSec) : 0;
	const uint16 FormatTag = WaveInfo.pFormatTag ? *WaveInfo.pFormatTag : 0;
	if (FormatTag != FWaveModInfo::WAVE_INFO_FORMAT_PCM || BitsPerSample != 16 || NumChannels < 1 || SampleRate <= 0)
	{
		return false;
	}

	const int32 TotalSamples = static_cast<int32>(WaveInfo.SampleDataSize / sizeof(int16));
	const int32 NumFrames = TotalSamples / NumChannels;
	if (NumFrames <= 0)
	{
		return false;
	}

	const int16* Interleaved = reinterpret_cast<const int16*>(WaveInfo.SampleDataStart);
	if (!bForceMono && NumChannels > 1)
	{
		OutChannels = NumChannels;
		OutSampleRate = SampleRate;
		OutPcm.SetNumUninitialized(NumFrames * NumChannels * sizeof(int16));
		FMemory::Memcpy(OutPcm.GetData(), Interleaved, OutPcm.Num());
		return true;
	}

	TArray<int16> Mono;
	Mono.SetNumUninitialized(NumFrames);
	if (NumChannels == 1)
	{
		FMemory::Memcpy(Mono.GetData(), Interleaved, NumFrames * sizeof(int16));
	}
	else
	{
		for (int32 Frame = 0; Frame < NumFrames; ++Frame)
		{
			int32 Sum = 0;
			for (int32 Channel = 0; Channel < NumChannels; ++Channel)
			{
				Sum += Interleaved[Frame * NumChannels + Channel];
			}
			Mono[Frame] = static_cast<int16>(Sum / NumChannels);
		}
	}
	OutChannels = 1;
	OutSampleRate = SampleRate;
	OutPcm.SetNumUninitialized(Mono.Num() * sizeof(int16));
	FMemory::Memcpy(OutPcm.GetData(), Mono.GetData(), OutPcm.Num());
	return true;
}

bool UHoldTheLineAudio::TryLoadWavCue(EHoldTheLineSound Sound, const TCHAR* FileName)
{
	TArray<uint8> Pcm;
	int32 SampleRate = 0;
	int32 Channels = 0;
	if (!LoadPcmWav(FileName, Pcm, SampleRate, Channels, true))
	{
		return false;
	}
	TArray<int16> Mono;
	Mono.SetNumUninitialized(Pcm.Num() / sizeof(int16));
	FMemory::Memcpy(Mono.GetData(), Pcm.GetData(), Pcm.Num());
	BuildCue(Sound, Mono, SampleRate);
	return true;
}

bool UHoldTheLineAudio::IsUISound(EHoldTheLineSound Sound) const
{
	return Sound == EHoldTheLineSound::UIClick
		|| Sound == EHoldTheLineSound::Pause
		|| Sound == EHoldTheLineSound::Victory
		|| Sound == EHoldTheLineSound::Defeat;
}

bool UHoldTheLineAudio::ShouldPlay(EHoldTheLineSound Sound) const
{
	const UWorld* World = OwnerInstance ? OwnerInstance->GetWorld() : nullptr;
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	const float* Last = LastPlayTime.Find(Sound);
	const int32* Count = RecentPlayCount.Find(Sound);

	float MinInterval = 0.02f;
	int32 MaxRecent = 8;
	switch (Sound)
	{
	case EHoldTheLineSound::MusketFire: MinInterval = 0.028f; MaxRecent = 10; break;
	case EHoldTheLineSound::CannonFire: MinInterval = 0.08f; MaxRecent = 4; break;
	case EHoldTheLineSound::Hit: MinInterval = 0.04f; MaxRecent = 6; break;
	case EHoldTheLineSound::Death: MinInterval = 0.06f; MaxRecent = 4; break;
	case EHoldTheLineSound::Footstep: MinInterval = 0.09f; MaxRecent = 3; break;
	case EHoldTheLineSound::Gather: MinInterval = 0.14f; MaxRecent = 3; break;
	case EHoldTheLineSound::Construction: MinInterval = 0.28f; MaxRecent = 2; break;
	case EHoldTheLineSound::UIClick: MinInterval = 0.03f; MaxRecent = 4; break;
	case EHoldTheLineSound::Drum: MinInterval = 1.2f; MaxRecent = 2; break;
	case EHoldTheLineSound::Trumpet: MinInterval = 1.6f; MaxRecent = 2; break;
	default: break;
	}

	if (Last && (Now - *Last) < MinInterval)
	{
		return false;
	}
	if (Count && (Now - RecentWindowStart) < 0.2f && *Count >= MaxRecent)
	{
		return false;
	}
	return CuePCM.Contains(Sound);
}

void UHoldTheLineAudio::MarkPlayed(EHoldTheLineSound Sound)
{
	const UWorld* World = OwnerInstance ? OwnerInstance->GetWorld() : nullptr;
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	if ((Now - RecentWindowStart) >= 0.2f)
	{
		RecentWindowStart = Now;
		RecentPlayCount.Reset();
	}
	LastPlayTime.Add(Sound, Now);
	RecentPlayCount.FindOrAdd(Sound) += 1;
}

float UHoldTheLineAudio::GetPlayVolume(EHoldTheLineSound Sound, const UObject* WorldContext, const FVector* Location) const
{
	const UHoldTheLineGameInstance* GI = OwnerInstance;
	const float Category = GI ? (IsUISound(Sound) ? GI->GetUIVolume() : GI->GetEffectsVolume()) : 1.f;
	float DistanceScale = 1.f;
	if (Location)
	{
		if (const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr)
		{
			if (APlayerController* PC = World->GetFirstPlayerController())
			{
				if (PC->PlayerCameraManager)
				{
					const float Dist = FVector::Dist(PC->PlayerCameraManager->GetCameraLocation(), *Location);
					DistanceScale = FMath::Clamp(1.15f - Dist / 14000.f, 0.12f, 1.f);
				}
			}
		}
	}

	float CueGain = 1.f;
	switch (Sound)
	{
	case EHoldTheLineSound::Footstep: CueGain = 0.35f; break;
	case EHoldTheLineSound::Gather: CueGain = 0.55f; break;
	case EHoldTheLineSound::Construction: CueGain = 0.5f; break;
	case EHoldTheLineSound::MusketFire: CueGain = 0.85f; break;
	case EHoldTheLineSound::CannonFire: CueGain = 1.f; break;
	case EHoldTheLineSound::Drum: CueGain = 0.72f; break;
	case EHoldTheLineSound::Trumpet: CueGain = 0.68f; break;
	default: break;
	}
	return FMath::Clamp(Category * DistanceScale * CueGain, 0.f, 1.f);
}

USoundWaveProcedural* UHoldTheLineAudio::MakePlaybackWave(EHoldTheLineSound Sound)
{
	const TArray<uint8>* PCM = CuePCM.Find(Sound);
	if (!PCM || PCM->Num() == 0)
	{
		return nullptr;
	}

	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	const int32 SampleRate = CueSampleRate.FindRef(Sound);
	Wave->SetSampleRate(SampleRate > 0 ? SampleRate : DefaultSampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = CueDuration.FindRef(Sound);
	Wave->SoundGroup = IsUISound(Sound) ? SOUNDGROUP_UI : SOUNDGROUP_Effects;
	Wave->bLooping = false;
	Wave->bProcedural = true;
	Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	Wave->SampleByteSize = sizeof(int16);
	Wave->QueueAudio(PCM->GetData(), PCM->Num());

	const UWorld* World = OwnerInstance ? OwnerInstance->GetWorld() : nullptr;
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	LiveWaves.Add(Wave);
	LiveWaveExpire.Add(Now + FMath::Max(Wave->Duration, 0.05f) + 0.35f);
	return Wave;
}

void UHoldTheLineAudio::PruneLiveWaves()
{
	const UWorld* World = OwnerInstance ? OwnerInstance->GetWorld() : nullptr;
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	for (int32 Index = LiveWaves.Num() - 1; Index >= 0; --Index)
	{
		const bool bExpired = !LiveWaveExpire.IsValidIndex(Index) || Now >= LiveWaveExpire[Index];
		if (bExpired || !LiveWaves[Index])
		{
			LiveWaves.RemoveAt(Index);
			if (LiveWaveExpire.IsValidIndex(Index))
			{
				LiveWaveExpire.RemoveAt(Index);
			}
		}
	}
	while (LiveWaveExpire.Num() > LiveWaves.Num())
	{
		LiveWaveExpire.RemoveAt(LiveWaveExpire.Num() - 1);
	}
}

void UHoldTheLineAudio::Play(const UObject* WorldContext, EHoldTheLineSound Sound, const FVector* Location, float Pitch)
{
	if (!WorldContext || !ShouldPlay(Sound))
	{
		return;
	}

	const float Volume = GetPlayVolume(Sound, WorldContext, Location);
	if (Volume <= 0.001f)
	{
		return;
	}

	PruneLiveWaves();
	if (!IsUISound(Sound) && LiveWaves.Num() >= 24)
	{
		return;
	}

	USoundWaveProcedural* Wave = MakePlaybackWave(Sound);
	if (!Wave)
	{
		return;
	}

	MarkPlayed(Sound);
	const float SafePitch = FMath::Clamp(Pitch, 0.7f, 1.35f);
	if (Location)
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Wave, *Location, Volume, SafePitch);
	}
	else
	{
		UGameplayStatics::PlaySound2D(WorldContext, Wave, Volume, SafePitch, 0.f, nullptr, nullptr, IsUISound(Sound));
	}
}

void UHoldTheLineAudio::PlayUI(const UObject* WorldContext, EHoldTheLineSound Sound)
{
	Play(WorldContext, Sound, nullptr, 1.f);
}

void UHoldTheLineAudio::TickRecovery(float DeltaSeconds)
{
	RecoveryTimer += DeltaSeconds;
	PruneLiveWaves();
	if (RecoveryTimer < 0.5f)
	{
		return;
	}
	RecoveryTimer = 0.f;
	ApplyMasterVolume(OwnerInstance);
}

void UHoldTheLineAudio::ApplyMasterVolume(const UObject* WorldContext) const
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : (OwnerInstance ? OwnerInstance->GetWorld() : nullptr);
	if (!World)
	{
		return;
	}
	if (FAudioDevice* Device = World->GetAudioDeviceRaw())
	{
		const float Master = OwnerInstance ? OwnerInstance->GetMasterVolume() : 1.f;
		Device->SetTransientPrimaryVolume(FMath::Clamp(Master, 0.f, 1.f));
		FApp::SetVolumeMultiplier(1.f);
	}
	if (MenuMusicComponent)
	{
		const float UI = OwnerInstance ? OwnerInstance->GetUIVolume() : 1.f;
		MenuMusicComponent->SetVolumeMultiplier(FMath::Clamp(UI * 0.72f, 0.f, 1.f));
	}
}

void UHoldTheLineLoopWave::SetLoopPcm(const TArray<uint8>& InPcm, int32 InSampleRate, int32 InChannels)
{
	LoopPcm = InPcm;
	Cursor = 0;
	Channels = FMath::Max(1, InChannels);
	bProcedural = true;
	bLooping = true;
	NumChannels = Channels;
	const int32 Rate = InSampleRate > 0 ? InSampleRate : 22050;
	SetSampleRate(Rate);
	Duration = LoopPcm.Num() > 0 ? static_cast<float>(LoopPcm.Num() / sizeof(int16) / Channels) / static_cast<float>(Rate) : 1.f;
	SampleByteSize = sizeof(int16);
}

int32 UHoldTheLineLoopWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	const int32 Total = LoopPcm.Num() / static_cast<int32>(sizeof(int16));
	if (Total <= 0 || NumSamples <= 0)
	{
		return 0;
	}
	OutAudio.SetNumUninitialized(NumSamples * sizeof(int16));
	int16* Dest = reinterpret_cast<int16*>(OutAudio.GetData());
	const int16* Src = reinterpret_cast<const int16*>(LoopPcm.GetData());
	for (int32 Index = 0; Index < NumSamples; ++Index)
	{
		Dest[Index] = Src[Cursor];
		Cursor = (Cursor + 1) % Total;
	}
	return NumSamples;
}

UHoldTheLineLoopWave* UHoldTheLineAudio::MakeLoopWave(EHoldTheLineSound Sound) const
{
	const TArray<uint8>* PCM = CuePCM.Find(Sound);
	if (!PCM || PCM->Num() == 0)
	{
		return nullptr;
	}
	UHoldTheLineLoopWave* Wave = NewObject<UHoldTheLineLoopWave>(const_cast<UHoldTheLineAudio*>(this));
	const int32 SampleRate = CueSampleRate.FindRef(Sound);
	Wave->SetLoopPcm(*PCM, SampleRate > 0 ? SampleRate : DefaultSampleRate, 1);
	Wave->SoundGroup = SOUNDGROUP_Effects;
	return Wave;
}

void UHoldTheLineAudio::SetMenuMusic(bool bPlay)
{
	if (!bPlay)
	{
		if (MenuMusicComponent)
		{
			MenuMusicComponent->Stop();
			MenuMusicComponent = nullptr;
		}
		return;
	}
	if (!bMenuMusicReady || !MenuMusicWave || !OwnerInstance)
	{
		return;
	}
	if (MenuMusicComponent && MenuMusicComponent->IsPlaying())
	{
		ApplyMasterVolume(OwnerInstance);
		return;
	}
	const UWorld* World = OwnerInstance->GetWorld();
	if (!World)
	{
		return;
	}
	const float UI = OwnerInstance->GetUIVolume();
	MenuMusicComponent = UGameplayStatics::SpawnSound2D(OwnerInstance, MenuMusicWave, FMath::Clamp(UI * 0.72f, 0.f, 1.f), 1.f, 0.f, nullptr, false, true);
}

UAudioComponent* UHoldTheLineAudio::SpawnSupportLoop(const UObject* WorldContext, EHoldTheLineSound Sound, const FVector& Location)
{
	if (!WorldContext || (Sound != EHoldTheLineSound::Drum && Sound != EHoldTheLineSound::Trumpet))
	{
		return nullptr;
	}
	UHoldTheLineLoopWave* Wave = MakeLoopWave(Sound);
	if (!Wave)
	{
		return nullptr;
	}
	const float Volume = GetPlayVolume(Sound, WorldContext, &Location);
	return UGameplayStatics::SpawnSoundAtLocation(WorldContext, Wave, Location, FRotator::ZeroRotator, Volume, 1.f, 0.f, nullptr, nullptr, true);
}

void UHoldTheLineAudio::UpdateSupportLoop(UAudioComponent* Component, EHoldTheLineSound Sound, const FVector& Location) const
{
	if (!Component)
	{
		return;
	}
	Component->SetWorldLocation(Location);
	const float Volume = GetPlayVolume(Sound, OwnerInstance, &Location);
	Component->SetVolumeMultiplier(Volume);
}

void UHoldTheLineAudio::StopSupportLoop(UAudioComponent* Component) const
{
	if (Component)
	{
		Component->Stop();
	}
}
