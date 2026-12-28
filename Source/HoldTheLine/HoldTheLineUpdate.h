#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Interfaces/IHttpRequest.h"
#include "HoldTheLineUpdate.generated.h"

class UHoldTheLineGameInstance;

UCLASS()
class HOLDTHELINE_API UHoldTheLineUpdate : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(UHoldTheLineGameInstance* InOwner);
	void Shutdown();
	void StartUpdate();
	void Tick(float DeltaTime);

	FString GetStatusText() const { return StatusText; }
	FString GetLocalVersion() const { return LocalVersion; }
	bool IsBusy() const { return bBusy; }

private:
	void LoadConfig();
	void SetStatus(const FString& Text);
	void Fail(const FString& Reason);
	FString FindInstallDir() const;
	FString FindLocalVersionPath() const;
	FString FindUpdaterExecutable() const;
	FString StatusFilePath() const;
	FString VersionUrl() const;
	FString PackageUrl() const;
	bool IsPackagedInstall() const;
	static FString NormalizeVersion(const FString& InVersion);
	static int32 CompareVersions(const FString& Left, const FString& Right);
	void OnVersionResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSucceeded);
	bool LaunchUpdater(const FString& RemoteVersion, FString& OutError);
	void PollUpdaterStatus();

	TWeakObjectPtr<UHoldTheLineGameInstance> Owner;
	FString GitHubOwner;
	FString GitHubRepo;
	FString PackageAssetName = TEXT("HoldTheLine-Windows.zip");
	FString LocalVersion = TEXT("0.0.0");
	FString StatusText;
	FString PendingRemoteVersion;
	bool bBusy = false;
	bool bWaitingForRestart = false;
	float RestartQuitSeconds = 0.f;
	FHttpRequestPtr ActiveRequest;
};
