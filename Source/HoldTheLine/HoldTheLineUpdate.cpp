#include "HoldTheLineUpdate.h"
#include "HoldTheLineGameInstance.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"

void UHoldTheLineUpdate::Initialize(UHoldTheLineGameInstance* InOwner)
{
	Owner = InOwner;
	LoadConfig();
	StatusText = FString::Printf(TEXT("Version %s"), *LocalVersion);
}

void UHoldTheLineUpdate::Shutdown()
{
	if (ActiveRequest.IsValid())
	{
		ActiveRequest->OnProcessRequestComplete().Unbind();
		ActiveRequest->CancelRequest();
		ActiveRequest.Reset();
	}
}

void UHoldTheLineUpdate::LoadConfig()
{
	GitHubOwner.Reset();
	GitHubRepo = TEXT("HoldTheLine");
	PackageAssetName = TEXT("HoldTheLine-Windows.zip");

	if (GConfig)
	{
		GConfig->GetString(TEXT("HoldTheLine.Updates"), TEXT("GitHubOwner"), GitHubOwner, GGameIni);
		GConfig->GetString(TEXT("HoldTheLine.Updates"), TEXT("GitHubRepo"), GitHubRepo, GGameIni);
		GConfig->GetString(TEXT("HoldTheLine.Updates"), TEXT("PackageAssetName"), PackageAssetName, GGameIni);
	}

	const FString Sidecar = FPaths::ConvertRelativePathToFull(FindInstallDir() / TEXT("Update.ini"));
	FString FileOwner;
	FString FileRepo;
	FString FileAsset;
	if (GConfig)
	{
		GConfig->LoadFile(Sidecar);
		GConfig->GetString(TEXT("HoldTheLine.Updates"), TEXT("GitHubOwner"), FileOwner, Sidecar);
		GConfig->GetString(TEXT("HoldTheLine.Updates"), TEXT("GitHubRepo"), FileRepo, Sidecar);
		GConfig->GetString(TEXT("HoldTheLine.Updates"), TEXT("PackageAssetName"), FileAsset, Sidecar);
	}
	if (!FileOwner.IsEmpty())
	{
		GitHubOwner = FileOwner;
	}
	if (!FileRepo.IsEmpty())
	{
		GitHubRepo = FileRepo;
	}
	if (!FileAsset.IsEmpty())
	{
		PackageAssetName = FileAsset;
	}

	FString VersionBody;
	if (FFileHelper::LoadFileToString(VersionBody, *FindLocalVersionPath()))
	{
		LocalVersion = NormalizeVersion(VersionBody);
	}
	else if (GConfig)
	{
		FString ProjectVersion;
		if (GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), ProjectVersion, GGameIni) && !ProjectVersion.IsEmpty())
		{
			LocalVersion = NormalizeVersion(ProjectVersion);
		}
	}
}

void UHoldTheLineUpdate::StartUpdate()
{
	if (bBusy)
	{
		return;
	}

	LoadConfig();
	if (!IsPackagedInstall())
	{
		Fail(TEXT("Failed: updates work in the packaged Windows build."));
		return;
	}
	if (GitHubOwner.IsEmpty() || GitHubRepo.IsEmpty())
	{
		Fail(TEXT("Failed: GitHub update source is not configured."));
		return;
	}
	if (FindUpdaterExecutable().IsEmpty())
	{
		Fail(TEXT("Failed: HoldTheLineUpdater.exe is missing. Keep it next to the game."));
		return;
	}

	bBusy = true;
	bWaitingForRestart = false;
	SetStatus(TEXT("Checking..."));

	ActiveRequest = FHttpModule::Get().CreateRequest();
	ActiveRequest->SetURL(VersionUrl());
	ActiveRequest->SetVerb(TEXT("GET"));
	ActiveRequest->SetHeader(TEXT("User-Agent"), TEXT("HoldTheLine-Updater"));
	ActiveRequest->SetHeader(TEXT("Accept"), TEXT("text/plain"));
	ActiveRequest->OnProcessRequestComplete().BindUObject(this, &UHoldTheLineUpdate::OnVersionResponse);
	if (!ActiveRequest->ProcessRequest())
	{
		Fail(TEXT("Failed: could not start the version check."));
	}
}

void UHoldTheLineUpdate::OnVersionResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSucceeded)
{
	ActiveRequest.Reset();
	if (!bSucceeded || !Response.IsValid())
	{
		Fail(TEXT("Failed: could not reach GitHub."));
		return;
	}

	const int32 Code = Response->GetResponseCode();
	if (Code == 404)
	{
		Fail(TEXT("Failed: no published GitHub release was found."));
		return;
	}
	if (Code < 200 || Code >= 300)
	{
		Fail(FString::Printf(TEXT("Failed: GitHub version check returned %d."), Code));
		return;
	}

	const FString RemoteVersion = NormalizeVersion(Response->GetContentAsString());
	if (RemoteVersion.IsEmpty())
	{
		Fail(TEXT("Failed: the published version file was empty."));
		return;
	}

	if (CompareVersions(RemoteVersion, LocalVersion) <= 0)
	{
		bBusy = false;
		SetStatus(TEXT("Up to date"));
		return;
	}

	PendingRemoteVersion = RemoteVersion;
	SetStatus(TEXT("Downloading..."));
	FString Error;
	if (!LaunchUpdater(RemoteVersion, Error))
	{
		Fail(Error);
	}
}

bool UHoldTheLineUpdate::LaunchUpdater(const FString& RemoteVersion, FString& OutError)
{
	const FString SourceExe = FindUpdaterExecutable();
	const FString TempDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Updates"));
	IFileManager::Get().MakeDirectory(*TempDir, true);
	const FString TempExe = TempDir / TEXT("HoldTheLineUpdater.exe");
	IFileManager::Get().Copy(*TempExe, *SourceExe, true, true);
	if (!FPaths::FileExists(TempExe))
	{
		OutError = TEXT("Failed: could not start the updater helper.");
		return false;
	}

	const FString StatusPath = StatusFilePath();
	IFileManager::Get().Delete(*StatusPath, false, true, true);
	FFileHelper::SaveStringToFile(TEXT("Downloading...\n"), *StatusPath);

	const FString Args = FString::Printf(
		TEXT("--pid %u --zip-url \"%s\" --dest \"%s\" --launch HoldTheLine.exe --status \"%s\" --version %s"),
		FPlatformProcess::GetCurrentProcessId(),
		*PackageUrl(),
		*FindInstallDir(),
		*StatusPath,
		*RemoteVersion);

	const FProcHandle Handle = FPlatformProcess::CreateProc(*TempExe, *Args, true, true, true, nullptr, 0, *TempDir, nullptr);
	if (!Handle.IsValid())
	{
		OutError = TEXT("Failed: could not start the updater helper.");
		return false;
	}
	return true;
}

void UHoldTheLineUpdate::Tick(float DeltaTime)
{
	if (bWaitingForRestart)
	{
		RestartQuitSeconds -= DeltaTime;
		if (RestartQuitSeconds <= 0.f)
		{
			if (UHoldTheLineGameInstance* Session = Owner.Get())
			{
				Session->QuitGame();
			}
		}
		return;
	}

	if (bBusy && !PendingRemoteVersion.IsEmpty())
	{
		PollUpdaterStatus();
	}
}

void UHoldTheLineUpdate::PollUpdaterStatus()
{
	FString Body;
	if (!FFileHelper::LoadFileToString(Body, *StatusFilePath()))
	{
		return;
	}
	Body.TrimStartAndEndInline();
	if (Body.IsEmpty())
	{
		return;
	}

	if (Body.StartsWith(TEXT("Failed")))
	{
		Fail(Body);
		PendingRemoteVersion.Reset();
		return;
	}

	SetStatus(Body);
	if (Body.StartsWith(TEXT("Restart needed")))
	{
		bWaitingForRestart = true;
		RestartQuitSeconds = 1.25f;
		bBusy = true;
	}
}

void UHoldTheLineUpdate::SetStatus(const FString& Text)
{
	StatusText = Text;
}

void UHoldTheLineUpdate::Fail(const FString& Reason)
{
	bBusy = false;
	bWaitingForRestart = false;
	PendingRemoteVersion.Reset();
	StatusText = Reason.StartsWith(TEXT("Failed")) ? Reason : FString::Printf(TEXT("Failed: %s"), *Reason);
}

FString UHoldTheLineUpdate::FindInstallDir() const
{
	return FPaths::ConvertRelativePathToFull(FPaths::LaunchDir());
}

FString UHoldTheLineUpdate::FindLocalVersionPath() const
{
	const TArray<FString> Candidates = {
		FindInstallDir() / TEXT("version.txt"),
		FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("version.txt")),
		FPaths::ConvertRelativePathToFull(FPaths::LaunchDir() / TEXT("HoldTheLine/version.txt"))
	};
	for (const FString& Path : Candidates)
	{
		if (FPaths::FileExists(Path))
		{
			return Path;
		}
	}
	return Candidates[0];
}

FString UHoldTheLineUpdate::FindUpdaterExecutable() const
{
	const TArray<FString> Candidates = {
		FindInstallDir() / TEXT("HoldTheLineUpdater.exe"),
		FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Binaries/Win64/HoldTheLineUpdater.exe")),
		FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Tools/Updater/HoldTheLineUpdater.exe"))
	};
	for (const FString& Path : Candidates)
	{
		if (FPaths::FileExists(Path))
		{
			return Path;
		}
	}
	return FString();
}

FString UHoldTheLineUpdate::StatusFilePath() const
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Updates/status.txt"));
}

FString UHoldTheLineUpdate::VersionUrl() const
{
	return FString::Printf(TEXT("https://github.com/%s/%s/releases/latest/download/version.txt"), *GitHubOwner, *GitHubRepo);
}

FString UHoldTheLineUpdate::PackageUrl() const
{
	return FString::Printf(TEXT("https://github.com/%s/%s/releases/latest/download/%s"), *GitHubOwner, *GitHubRepo, *PackageAssetName);
}

bool UHoldTheLineUpdate::IsPackagedInstall() const
{
#if WITH_EDITOR
	return false;
#else
	return FPaths::FileExists(FindInstallDir() / TEXT("HoldTheLine.exe"));
#endif
}

FString UHoldTheLineUpdate::NormalizeVersion(const FString& InVersion)
{
	FString Clean = InVersion;
	Clean.TrimStartAndEndInline();
	Clean.ReplaceInline(TEXT("\r"), TEXT(""));
	Clean.ReplaceInline(TEXT("\n"), TEXT(""));
	if (Clean.StartsWith(TEXT("v")) || Clean.StartsWith(TEXT("V")))
	{
		Clean.RightChopInline(1);
	}
	return Clean;
}

int32 UHoldTheLineUpdate::CompareVersions(const FString& Left, const FString& Right)
{
	TArray<FString> LeftParts;
	TArray<FString> RightParts;
	Left.ParseIntoArray(LeftParts, TEXT("."), true);
	Right.ParseIntoArray(RightParts, TEXT("."), true);
	const int32 Count = FMath::Max(LeftParts.Num(), RightParts.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 LeftValue = LeftParts.IsValidIndex(Index) ? FCString::Atoi(*LeftParts[Index]) : 0;
		const int32 RightValue = RightParts.IsValidIndex(Index) ? FCString::Atoi(*RightParts[Index]) : 0;
		if (LeftValue != RightValue)
		{
			return LeftValue > RightValue ? 1 : -1;
		}
	}
	return 0;
}
