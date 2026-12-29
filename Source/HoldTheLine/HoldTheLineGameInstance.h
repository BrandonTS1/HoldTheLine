#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/GameInstance.h"
#include "Engine/EngineBaseTypes.h"
#include "FactionTypes.h"
#include "HoldTheLineGameInstance.generated.h"

class UHoldTheLineAudio;
class UHoldTheLineUpdate;
class UWorld;
class UNetDriver;

UCLASS()
class HOLDTHELINE_API UHoldTheLineGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	EMatchMode GetMatchMode() const { return MatchMode; }
	EAIDifficulty GetDifficulty() const { return Difficulty; }
	float GetTreatyTimeSeconds() const { return TreatyTimeSeconds; }
	FString GetSelectedMap() const { return SelectedMap; }
	FString GetJoinCode() const { return JoinCode; }
	FString GetRelayStatus() const { return RelayStatus; }
	bool IsHosting() const { return bHosting; }
	bool IsLanSession() const { return bLanSession; }
	bool HasRemotePlayer() const { return bRemotePlayerJoined; }
	bool IsJoinPending() const { return bJoinPending; }

	void SetMatchMode(EMatchMode InMode) { MatchMode = InMode; }
	void SetDifficulty(EAIDifficulty InDifficulty) { Difficulty = InDifficulty; }
	void SetTreatyTimeSeconds(float Seconds);
	void SetSelectedMap(const FString& InMap) { SelectedMap = InMap; }
	void SetJoinCode(const FString& InCode) { JoinCode = InCode; }
	void SetHosting(bool bInHosting) { bHosting = bInHosting; }
	void SetRemotePlayerJoined(bool bJoined) { bRemotePlayerJoined = bJoined; }
	void ClearReturnToMenuGuard() { bReturningToMenu = false; }

	float GetMasterVolume() const { return MasterVolume; }
	float GetEffectsVolume() const { return EffectsVolume; }
	float GetUIVolume() const { return UIVolume; }
	void SetMasterVolume(float Volume);
	void SetEffectsVolume(float Volume);
	void SetUIVolume(float Volume);
	UHoldTheLineAudio* GetAudio() const { return Audio; }
	UHoldTheLineUpdate* GetUpdater() const { return Updater; }
	void ApplyAudioVolumes();
	void StartGameUpdate();
	FString GetUpdateStatus() const;
	bool IsUpdateBusy() const;

	FKey GetBoundKey(EBindAction Action) const;
	void SetBoundKey(EBindAction Action, const FKey& Key);
	void ResetBindings();
	const TMap<EBindAction, FKey>& GetBindings() const { return Bindings; }

	void StartSkirmish();
	void HostMultiplayer();
	void HostLanMultiplayer();
	bool JoinMultiplayer(const FString& Code, FString& OutError);
	void ReturnToMenu();
	void QuitGame();

	static FString EncodeJoinCode(const FString& Host, int32 Port);
	static bool DecodeJoinCode(const FString& Code, FString& OutHost, int32& OutPort);
	static FString GetLocalHostAddress();
	static FString NormalizeRoomCode(const FString& Code);
	static bool LooksLikeRoomCode(const FString& Code);
	static bool LooksLikeLanTarget(const FString& Code);

private:
	void LoadSettings();
	void SaveSettings() const;
	void OnNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
	void OnTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString);
	void StartListenHost(bool bLan);
	bool StartRelay(const FString& Mode, const FString& Code, FString& OutError);
	void StopRelay();
	bool TickRelay(float DeltaTime);
	bool TickUpdate(float DeltaTime);
	bool TickAudio(float DeltaTime);
	void PollRelayStatus();
	FString FindRelayExecutable() const;
	FString RelayStatusPath() const;
	FString RelayLogPath() const;
	bool TravelToJoinAddress(const FString& Host, int32 Port, FString& OutError);

	EMatchMode MatchMode = EMatchMode::Skirmish;
	EAIDifficulty Difficulty = EAIDifficulty::Medium;
	float TreatyTimeSeconds = 0.f;
	FString SelectedMap = TEXT("/Game/Maps/Skirmish_LexingtonRoad");
	FString JoinCode;
	FString RelayStatus;
	bool bHosting = false;
	bool bLanSession = false;
	bool bRemotePlayerJoined = false;
	bool bReturningToMenu = false;
	bool bJoinPending = false;
	bool bRelayHost = false;
	float JoinWaitSeconds = 0.f;
	FProcHandle RelayHandle;
	FTSTicker::FDelegateHandle RelayTickerHandle;
	FTSTicker::FDelegateHandle UpdateTickerHandle;
	FTSTicker::FDelegateHandle AudioTickerHandle;
	FDelegateHandle NetworkFailureHandle;
	FDelegateHandle TravelFailureHandle;
	TMap<EBindAction, FKey> Bindings;
	float MasterVolume = 0.85f;
	float EffectsVolume = 0.90f;
	float UIVolume = 0.80f;

	UPROPERTY()
	TObjectPtr<UHoldTheLineAudio> Audio;

	UPROPERTY()
	TObjectPtr<UHoldTheLineUpdate> Updater;
};
