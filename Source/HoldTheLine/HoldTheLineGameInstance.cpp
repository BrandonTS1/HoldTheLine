#include "HoldTheLineGameInstance.h"
#include "HoldTheLineBindings.h"
#include "HoldTheLineAudio.h"
#include "HoldTheLineUpdate.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "HAL/FileManager.h"
#include "GameFramework/PlayerController.h"

void UHoldTheLineGameInstance::Init()
{
	Super::Init();
	FHoldTheLineBindings::ResetToDefaults(Bindings);
	LoadSettings();
	Audio = NewObject<UHoldTheLineAudio>(this);
	if (Audio)
	{
		Audio->Initialize(this);
	}
	ApplyAudioVolumes();
	Updater = NewObject<UHoldTheLineUpdate>(this);
	if (Updater)
	{
		Updater->Initialize(this);
	}
	if (GEngine)
	{
		NetworkFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &UHoldTheLineGameInstance::OnNetworkFailure);
		TravelFailureHandle = GEngine->OnTravelFailure().AddUObject(this, &UHoldTheLineGameInstance::OnTravelFailure);
	}
	RelayTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UHoldTheLineGameInstance::TickRelay));
	UpdateTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UHoldTheLineGameInstance::TickUpdate));
	AudioTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UHoldTheLineGameInstance::TickAudio));
}

void UHoldTheLineGameInstance::Shutdown()
{
	if (RelayTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(RelayTickerHandle);
		RelayTickerHandle.Reset();
	}
	if (UpdateTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(UpdateTickerHandle);
		UpdateTickerHandle.Reset();
	}
	if (AudioTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(AudioTickerHandle);
		AudioTickerHandle.Reset();
	}
	if (Updater)
	{
		Updater->Shutdown();
	}
	StopRelay();
	if (GEngine)
	{
		GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
		GEngine->OnTravelFailure().Remove(TravelFailureHandle);
	}
	Super::Shutdown();
}

void UHoldTheLineGameInstance::SetMasterVolume(float Volume)
{
	MasterVolume = FMath::Clamp(Volume, 0.f, 1.f);
	SaveSettings();
	ApplyAudioVolumes();
}

void UHoldTheLineGameInstance::SetEffectsVolume(float Volume)
{
	EffectsVolume = FMath::Clamp(Volume, 0.f, 1.f);
	SaveSettings();
}

void UHoldTheLineGameInstance::SetTreatyTimeSeconds(float Seconds)
{
	TreatyTimeSeconds = FMath::Clamp(Seconds, 0.f, 600.f);
	SaveSettings();
}

void UHoldTheLineGameInstance::SetUIVolume(float Volume)
{
	UIVolume = FMath::Clamp(Volume, 0.f, 1.f);
	SaveSettings();
	ApplyAudioVolumes();
}

void UHoldTheLineGameInstance::ApplyAudioVolumes()
{
	if (Audio)
	{
		Audio->ApplyMasterVolume(this);
	}
}

FKey UHoldTheLineGameInstance::GetBoundKey(EBindAction Action) const
{
	if (const FKey* Found = Bindings.Find(Action))
	{
		return *Found;
	}
	return FHoldTheLineBindings::GetDefaultKey(Action);
}

void UHoldTheLineGameInstance::SetBoundKey(EBindAction Action, const FKey& Key)
{
	if (!Key.IsValid() || Action == EBindAction::Count)
	{
		return;
	}
	Bindings.Add(Action, Key);
	SaveSettings();
}

void UHoldTheLineGameInstance::ResetBindings()
{
	FHoldTheLineBindings::ResetToDefaults(Bindings);
	SaveSettings();
}

void UHoldTheLineGameInstance::LoadSettings()
{
	if (!GConfig)
	{
		return;
	}
	for (uint8 Index = 0; Index < static_cast<uint8>(EBindAction::Count); ++Index)
	{
		const EBindAction Action = static_cast<EBindAction>(Index);
		FString KeyName;
		const FString ConfigKey = FString::Printf(TEXT("Bind_%d"), Index);
		if (GConfig->GetString(TEXT("HoldTheLine.Bindings"), *ConfigKey, KeyName, GGameUserSettingsIni) && !KeyName.IsEmpty())
		{
			const FKey Loaded(*KeyName);
			if (Loaded.IsValid())
			{
				Bindings.Add(Action, Loaded);
			}
		}
	}

	int32 Diff = static_cast<int32>(Difficulty);
	GConfig->GetInt(TEXT("HoldTheLine.Match"), TEXT("Difficulty"), Diff, GGameUserSettingsIni);
	Difficulty = static_cast<EAIDifficulty>(FMath::Clamp(Diff, 0, 2));
	GConfig->GetFloat(TEXT("HoldTheLine.Match"), TEXT("TreatyTimeSeconds"), TreatyTimeSeconds, GGameUserSettingsIni);
	TreatyTimeSeconds = FMath::Clamp(TreatyTimeSeconds, 0.f, 600.f);

	GConfig->GetFloat(TEXT("HoldTheLine.Audio"), TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
	GConfig->GetFloat(TEXT("HoldTheLine.Audio"), TEXT("EffectsVolume"), EffectsVolume, GGameUserSettingsIni);
	GConfig->GetFloat(TEXT("HoldTheLine.Audio"), TEXT("UIVolume"), UIVolume, GGameUserSettingsIni);
	MasterVolume = FMath::Clamp(MasterVolume, 0.f, 1.f);
	EffectsVolume = FMath::Clamp(EffectsVolume, 0.f, 1.f);
	UIVolume = FMath::Clamp(UIVolume, 0.f, 1.f);
}

void UHoldTheLineGameInstance::SaveSettings() const
{
	if (!GConfig)
	{
		return;
	}
	for (uint8 Index = 0; Index < static_cast<uint8>(EBindAction::Count); ++Index)
	{
		const EBindAction Action = static_cast<EBindAction>(Index);
		const FString ConfigKey = FString::Printf(TEXT("Bind_%d"), Index);
		GConfig->SetString(TEXT("HoldTheLine.Bindings"), *ConfigKey, *GetBoundKey(Action).ToString(), GGameUserSettingsIni);
	}
	GConfig->SetInt(TEXT("HoldTheLine.Match"), TEXT("Difficulty"), static_cast<int32>(Difficulty), GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("HoldTheLine.Match"), TEXT("TreatyTimeSeconds"), TreatyTimeSeconds, GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("HoldTheLine.Audio"), TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("HoldTheLine.Audio"), TEXT("EffectsVolume"), EffectsVolume, GGameUserSettingsIni);
	GConfig->SetFloat(TEXT("HoldTheLine.Audio"), TEXT("UIVolume"), UIVolume, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UHoldTheLineGameInstance::OnNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString)
{
	(void)NetDriver;
	(void)FailureType;
	(void)ErrorString;
	if (World && World->GetNetMode() != NM_DedicatedServer)
	{
		ReturnToMenu();
	}
}

void UHoldTheLineGameInstance::OnTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString)
{
	(void)World;
	(void)FailureType;
	(void)ErrorString;
	ReturnToMenu();
}

void UHoldTheLineGameInstance::StartSkirmish()
{
	StopRelay();
	MatchMode = EMatchMode::Skirmish;
	bHosting = false;
	bLanSession = false;
	bRemotePlayerJoined = false;
	bReturningToMenu = false;
	bJoinPending = false;
	JoinCode.Reset();
	RelayStatus.Reset();
	SaveSettings();
	const FString Options = FString::Printf(TEXT("game=/Script/HoldTheLine.HoldTheLineGameMode?Mode=Skirmish?Diff=%d"), static_cast<int32>(Difficulty));
	UGameplayStatics::OpenLevel(this, FName(*SelectedMap), true, Options);
}

void UHoldTheLineGameInstance::HostMultiplayer()
{
	StartListenHost(false);
}

void UHoldTheLineGameInstance::HostLanMultiplayer()
{
	StartListenHost(true);
}

void UHoldTheLineGameInstance::StartListenHost(bool bLan)
{
	StopRelay();
	MatchMode = EMatchMode::Multiplayer;
	bHosting = true;
	bLanSession = bLan;
	bRemotePlayerJoined = false;
	bReturningToMenu = false;
	bJoinPending = false;
	bRelayHost = !bLan;
	JoinWaitSeconds = 0.f;
	RelayStatus.Reset();
	if (bLan)
	{
		JoinCode = EncodeJoinCode(GetLocalHostAddress(), 7777);
	}
	else
	{
		JoinCode.Reset();
		FString RelayError;
		if (!StartRelay(TEXT("host"), FString(), RelayError))
		{
			RelayStatus = RelayError;
			JoinCode = TEXT("ERROR");
		}
		else
		{
			RelayStatus = TEXT("Creating internet room...");
		}
	}
	const FString Options = FString::Printf(TEXT("listen?Port=7777?game=/Script/HoldTheLine.HoldTheLineGameMode?Mode=Multiplayer?Treaty=%.0f"), TreatyTimeSeconds);
	UGameplayStatics::OpenLevel(this, FName(*SelectedMap), true, Options);
}

bool UHoldTheLineGameInstance::JoinMultiplayer(const FString& Code, FString& OutError)
{
	FString Clean = Code;
	Clean.TrimStartAndEndInline();
	if (Clean.IsEmpty())
	{
		OutError = TEXT("Enter a room code.");
		return false;
	}

	if (LooksLikeLanTarget(Clean))
	{
		FString Host;
		int32 Port = 7777;
		if (Clean.Contains(TEXT(".")))
		{
			Host = Clean;
			int32 ColonIndex = INDEX_NONE;
			if (Clean.FindLastChar(TEXT(':'), ColonIndex) && ColonIndex > 0)
			{
				Host = Clean.Left(ColonIndex);
				Port = FMath::Max(1, FCString::Atoi(*Clean.Mid(ColonIndex + 1)));
			}
		}
		else if (!DecodeJoinCode(Clean, Host, Port))
		{
			OutError = TEXT("That LAN join code is not valid.");
			return false;
		}

		StopRelay();
		bLanSession = true;
		JoinCode = Clean.ToUpper();
		return TravelToJoinAddress(Host, Port, OutError);
	}

	const FString RoomCode = NormalizeRoomCode(Clean);
	if (!LooksLikeRoomCode(RoomCode))
	{
		OutError = TEXT("Enter the 6-character room code from the host.");
		return false;
	}

	StopRelay();
	if (!StartRelay(TEXT("join"), RoomCode, OutError))
	{
		return false;
	}

	MatchMode = EMatchMode::Multiplayer;
	bHosting = false;
	bLanSession = false;
	bRemotePlayerJoined = true;
	bReturningToMenu = false;
	bJoinPending = true;
	bRelayHost = false;
	JoinWaitSeconds = 0.f;
	JoinCode = RoomCode;
	RelayStatus = TEXT("Connecting to room...");
	return true;
}

bool UHoldTheLineGameInstance::TravelToJoinAddress(const FString& Host, int32 Port, FString& OutError)
{
	MatchMode = EMatchMode::Multiplayer;
	bHosting = false;
	bRemotePlayerJoined = true;
	bReturningToMenu = false;
	bJoinPending = false;
	const FString URL = FString::Printf(TEXT("%s:%d"), *Host, Port);
	if (APlayerController* PC = GetFirstLocalPlayerController())
	{
		PC->ClientTravel(URL, TRAVEL_Absolute);
		return true;
	}
	OutError = TEXT("Could not start the join.");
	return false;
}

void UHoldTheLineGameInstance::ReturnToMenu()
{
	if (bReturningToMenu)
	{
		return;
	}
	bReturningToMenu = true;
	bHosting = false;
	bLanSession = false;
	bRemotePlayerJoined = false;
	bJoinPending = false;
	bRelayHost = false;
	JoinCode.Reset();
	RelayStatus.Reset();
	StopRelay();

	if (UWorld* World = GetWorld())
	{
		if (World->GetNetMode() == NM_Client)
		{
			if (APlayerController* PC = GetFirstLocalPlayerController())
			{
				PC->ClientTravel(TEXT("/Game/Maps/MainMenu?game=/Script/HoldTheLine.MainMenuGameMode"), TRAVEL_Absolute);
				return;
			}
		}
	}

	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/MainMenu")), true, TEXT("game=/Script/HoldTheLine.MainMenuGameMode"));
}

void UHoldTheLineGameInstance::QuitGame()
{
	StopRelay();
	UKismetSystemLibrary::QuitGame(this, GetFirstLocalPlayerController(), EQuitPreference::Quit, false);
}

FString UHoldTheLineGameInstance::GetLocalHostAddress()
{
	if (ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
	{
		bool bCanBind = false;
		TSharedRef<FInternetAddr> Addr = Sockets->GetLocalHostAddr(*GLog, bCanBind);
		const FString Host = Addr->ToString(false);
		if (!Host.IsEmpty() && Host != TEXT("0.0.0.0"))
		{
			return Host;
		}
	}
	return TEXT("127.0.0.1");
}

FString UHoldTheLineGameInstance::EncodeJoinCode(const FString& Host, int32 Port)
{
	TArray<FString> Parts;
	Host.ParseIntoArray(Parts, TEXT("."), true);
	if (Parts.Num() != 4)
	{
		return TEXT("00000-00000");
	}

	uint8 Bytes[6];
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Bytes[Index] = static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Parts[Index]), 0, 255));
	}
	Bytes[4] = static_cast<uint8>((Port >> 8) & 0xFF);
	Bytes[5] = static_cast<uint8>(Port & 0xFF);

	static const TCHAR* Alphabet = TEXT("0123456789ABCDEFGHJKMNPQRSTVWXYZ");
	FString Code;
	int32 Buffer = 0;
	int32 Bits = 0;
	for (int32 Index = 0; Index < 6; ++Index)
	{
		Buffer = (Buffer << 8) | Bytes[Index];
		Bits += 8;
		while (Bits >= 5)
		{
			Bits -= 5;
			Code.AppendChar(Alphabet[(Buffer >> Bits) & 31]);
		}
	}
	if (Bits > 0)
	{
		Code.AppendChar(Alphabet[(Buffer << (5 - Bits)) & 31]);
	}
	if (Code.Len() >= 10)
	{
		return Code.Left(5) + TEXT("-") + Code.Mid(5, 5);
	}
	return Code;
}

bool UHoldTheLineGameInstance::DecodeJoinCode(const FString& Code, FString& OutHost, int32& OutPort)
{
	FString Clean = Code.ToUpper();
	Clean.ReplaceInline(TEXT("-"), TEXT(""));
	Clean.ReplaceInline(TEXT(" "), TEXT(""));
	if (Clean.Len() < 10)
	{
		return false;
	}

	auto DecodeChar = [](TCHAR Char) -> int32
	{
		if (Char >= '0' && Char <= '9') return Char - '0';
		if (Char >= 'A' && Char <= 'H') return 10 + (Char - 'A');
		if (Char == 'J' || Char == 'K') return 18 + (Char - 'J');
		if (Char == 'M' || Char == 'N') return 20 + (Char - 'M');
		if (Char >= 'P' && Char <= 'T') return 22 + (Char - 'P');
		if (Char >= 'V' && Char <= 'Z') return 27 + (Char - 'V');
		return INDEX_NONE;
	};

	uint8 Bytes[6] = {0, 0, 0, 0, 0, 0};
	int32 Buffer = 0;
	int32 Bits = 0;
	int32 OutIndex = 0;
	for (int32 Index = 0; Index < 10; ++Index)
	{
		const int32 Value = DecodeChar(Clean[Index]);
		if (Value == INDEX_NONE)
		{
			return false;
		}
		Buffer = (Buffer << 5) | Value;
		Bits += 5;
		if (Bits >= 8 && OutIndex < 6)
		{
			Bits -= 8;
			Bytes[OutIndex++] = static_cast<uint8>((Buffer >> Bits) & 0xFF);
		}
	}
	if (OutIndex < 6)
	{
		return false;
	}

	OutHost = FString::Printf(TEXT("%d.%d.%d.%d"), Bytes[0], Bytes[1], Bytes[2], Bytes[3]);
	OutPort = (static_cast<int32>(Bytes[4]) << 8) | Bytes[5];
	return OutPort > 0;
}

FString UHoldTheLineGameInstance::NormalizeRoomCode(const FString& Code)
{
	FString Clean = Code.ToUpper();
	Clean.ReplaceInline(TEXT("-"), TEXT(""));
	Clean.ReplaceInline(TEXT(" "), TEXT(""));
	Clean.TrimStartAndEndInline();
	if (Clean.StartsWith(TEXT("HTL")))
	{
		Clean.RightChopInline(3);
	}
	return Clean;
}

bool UHoldTheLineGameInstance::LooksLikeRoomCode(const FString& Code)
{
	const FString Clean = NormalizeRoomCode(Code);
	if (Clean.Len() != 6)
	{
		return false;
	}
	for (int32 Index = 0; Index < Clean.Len(); ++Index)
	{
		const TCHAR Char = Clean[Index];
		const bool bOk = (Char >= '2' && Char <= '9')
			|| (Char >= 'A' && Char <= 'H')
			|| (Char >= 'J' && Char <= 'N')
			|| (Char >= 'P' && Char <= 'Z');
		if (!bOk)
		{
			return false;
		}
	}
	return true;
}

bool UHoldTheLineGameInstance::LooksLikeLanTarget(const FString& Code)
{
	FString Clean = Code;
	Clean.TrimStartAndEndInline();
	if (Clean.Contains(TEXT(".")))
	{
		return true;
	}
	FString Compact = Clean.ToUpper();
	Compact.ReplaceInline(TEXT("-"), TEXT(""));
	Compact.ReplaceInline(TEXT(" "), TEXT(""));
	return Compact.Len() >= 10;
}

FString UHoldTheLineGameInstance::FindRelayExecutable() const
{
	TArray<FString> Candidates;
	Candidates.Add(FPaths::ConvertRelativePathToFull(FPaths::LaunchDir() / TEXT("HoldTheLineRelay.exe")));
	Candidates.Add(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Binaries/Win64/HoldTheLineRelay.exe")));
	Candidates.Add(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Tools/PeerRelay/HoldTheLineRelay.exe")));
	for (const FString& Path : Candidates)
	{
		if (FPaths::FileExists(Path))
		{
			return Path;
		}
	}
	return FString();
}

FString UHoldTheLineGameInstance::RelayStatusPath() const
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("PeerRelay/status.txt"));
}

FString UHoldTheLineGameInstance::RelayLogPath() const
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("PeerRelay/relay.log"));
}

bool UHoldTheLineGameInstance::StartRelay(const FString& Mode, const FString& Code, FString& OutError)
{
	const FString Exe = FindRelayExecutable();
	if (Exe.IsEmpty())
	{
		OutError = TEXT("HoldTheLineRelay.exe is missing. Keep it next to the game.");
		return false;
	}

	const FString StatusPath = RelayStatusPath();
	const FString RelayLogFile = RelayLogPath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(StatusPath), true);
	IFileManager::Get().Delete(*StatusPath, false, true, true);
	IFileManager::Get().Delete(*RelayLogFile, false, true, true);

	FString Args = FString::Printf(
		TEXT("--mode %s --status \"%s\" --log \"%s\" --game-port 7777 --listen-port 17777 --parent-pid %u"),
		*Mode,
		*StatusPath,
		*RelayLogFile,
		FPlatformProcess::GetCurrentProcessId());
	if (!Code.IsEmpty())
	{
		Args += FString::Printf(TEXT(" --code %s"), *Code);
	}

	RelayHandle = FPlatformProcess::CreateProc(*Exe, *Args, true, true, true, nullptr, 0, *FPaths::GetPath(Exe), nullptr);
	if (!RelayHandle.IsValid())
	{
		OutError = TEXT("Could not start the internet relay helper.");
		return false;
	}
	return true;
}

void UHoldTheLineGameInstance::StopRelay()
{
	if (RelayHandle.IsValid())
	{
		FPlatformProcess::TerminateProc(RelayHandle, true);
		FPlatformProcess::CloseProc(RelayHandle);
		RelayHandle.Reset();
	}
}

void UHoldTheLineGameInstance::PollRelayStatus()
{
	FString Body;
	if (!FFileHelper::LoadFileToString(Body, *RelayStatusPath()))
	{
		return;
	}

	FString State;
	FString Code;
	FString Error;
	TArray<FString> Lines;
	Body.ParseIntoArrayLines(Lines);
	for (const FString& Line : Lines)
	{
		if (Line.StartsWith(TEXT("state=")))
		{
			State = Line.Mid(6).TrimStartAndEnd();
		}
		else if (Line.StartsWith(TEXT("code=")))
		{
			Code = Line.Mid(5).TrimStartAndEnd();
		}
		else if (Line.StartsWith(TEXT("error=")))
		{
			Error = Line.Mid(6).TrimStartAndEnd();
		}
	}

	if (State == TEXT("waiting") || State == TEXT("starting"))
	{
		if (!Code.IsEmpty())
		{
			JoinCode = Code;
		}
		RelayStatus = TEXT("Share this room code. Waiting for the other player...");
	}
	else if (State == TEXT("connecting"))
	{
		RelayStatus = TEXT("Connecting to room...");
	}
	else if (State == TEXT("connected"))
	{
		if (!Code.IsEmpty() && bRelayHost)
		{
			JoinCode = Code;
		}
		RelayStatus = TEXT("Peer connected.");
		if (bJoinPending)
		{
			FString TravelError;
			if (!TravelToJoinAddress(TEXT("127.0.0.1"), 17777, TravelError))
			{
				RelayStatus = TravelError;
				bJoinPending = false;
			}
		}
	}
	else if (State == TEXT("error"))
	{
		RelayStatus = Error.IsEmpty() ? TEXT("Internet room failed.") : Error;
		if (bRelayHost && JoinCode.IsEmpty())
		{
			JoinCode = TEXT("ERROR");
		}
		bJoinPending = false;
	}
}

bool UHoldTheLineGameInstance::TickRelay(float DeltaTime)
{
	if (RelayHandle.IsValid())
	{
		PollRelayStatus();
		if (bJoinPending)
		{
			JoinWaitSeconds += DeltaTime;
			if (JoinWaitSeconds > 28.f)
			{
				bJoinPending = false;
				RelayStatus = TEXT("Join timed out. Check the room code and that the host is waiting.");
				StopRelay();
			}
		}
	}
	return true;
}

bool UHoldTheLineGameInstance::TickUpdate(float DeltaTime)
{
	if (Updater)
	{
		Updater->Tick(DeltaTime);
	}
	return true;
}

bool UHoldTheLineGameInstance::TickAudio(float DeltaTime)
{
	if (Audio)
	{
		Audio->TickRecovery(DeltaTime);
	}
	return true;
}

void UHoldTheLineGameInstance::StartGameUpdate()
{
	if (Updater)
	{
		Updater->StartUpdate();
	}
}

FString UHoldTheLineGameInstance::GetUpdateStatus() const
{
	return Updater ? Updater->GetStatusText() : FString();
}

bool UHoldTheLineGameInstance::IsUpdateBusy() const
{
	return Updater && Updater->IsBusy();
}
