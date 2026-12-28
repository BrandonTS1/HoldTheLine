#include "HoldTheLineBindings.h"
#include "HoldTheLineGameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

void FHoldTheLineBindings::ResetToDefaults(TMap<EBindAction, FKey>& OutBindings)
{
	OutBindings.Reset();
	for (uint8 Index = 0; Index < static_cast<uint8>(EBindAction::Count); ++Index)
	{
		const EBindAction Action = static_cast<EBindAction>(Index);
		OutBindings.Add(Action, GetDefaultKey(Action));
	}
}

FKey FHoldTheLineBindings::GetDefaultKey(EBindAction Action)
{
	switch (Action)
	{
	case EBindAction::CameraForward: return EKeys::W;
	case EBindAction::CameraBack: return EKeys::S;
	case EBindAction::CameraLeft: return EKeys::A;
	case EBindAction::CameraRight: return EKeys::D;
	case EBindAction::CameraForwardAlt: return EKeys::Up;
	case EBindAction::CameraBackAlt: return EKeys::Down;
	case EBindAction::CameraLeftAlt: return EKeys::Left;
	case EBindAction::CameraRightAlt: return EKeys::Right;
	case EBindAction::RotateLeft: return EKeys::Q;
	case EBindAction::RotateRight: return EKeys::E;
	case EBindAction::BuildMode: return EKeys::B;
	case EBindAction::RotateBuildingLeft: return EKeys::Comma;
	case EBindAction::RotateBuildingRight: return EKeys::Period;
	case EBindAction::QueueModifier: return EKeys::LeftShift;
	case EBindAction::QueueModifierAlt: return EKeys::RightShift;
	case EBindAction::AttackMoveModifier: return EKeys::LeftControl;
	case EBindAction::AttackMoveModifierAlt: return EKeys::RightControl;
	case EBindAction::Cancel: return EKeys::Escape;
	case EBindAction::Select: return EKeys::LeftMouseButton;
	case EBindAction::Command: return EKeys::RightMouseButton;
	case EBindAction::Squad0: return EKeys::Zero;
	case EBindAction::Squad1: return EKeys::One;
	case EBindAction::Squad2: return EKeys::Two;
	case EBindAction::Squad3: return EKeys::Three;
	case EBindAction::Squad4: return EKeys::Four;
	case EBindAction::Squad5: return EKeys::Five;
	case EBindAction::Squad6: return EKeys::Six;
	case EBindAction::Squad7: return EKeys::Seven;
	case EBindAction::Squad8: return EKeys::Eight;
	case EBindAction::Squad9: return EKeys::Nine;
	default: return EKeys::Invalid;
	}
}

FString FHoldTheLineBindings::GetActionLabel(EBindAction Action)
{
	switch (Action)
	{
	case EBindAction::CameraForward: return TEXT("Camera Forward");
	case EBindAction::CameraBack: return TEXT("Camera Back");
	case EBindAction::CameraLeft: return TEXT("Camera Left");
	case EBindAction::CameraRight: return TEXT("Camera Right");
	case EBindAction::CameraForwardAlt: return TEXT("Camera Forward Alt");
	case EBindAction::CameraBackAlt: return TEXT("Camera Back Alt");
	case EBindAction::CameraLeftAlt: return TEXT("Camera Left Alt");
	case EBindAction::CameraRightAlt: return TEXT("Camera Right Alt");
	case EBindAction::RotateLeft: return TEXT("Rotate Camera Left");
	case EBindAction::RotateRight: return TEXT("Rotate Camera Right");
	case EBindAction::BuildMode: return TEXT("Build Mode");
	case EBindAction::RotateBuildingLeft: return TEXT("Rotate Building Left");
	case EBindAction::RotateBuildingRight: return TEXT("Rotate Building Right");
	case EBindAction::QueueModifier: return TEXT("Queue / Add Select");
	case EBindAction::QueueModifierAlt: return TEXT("Queue / Add Select Alt");
	case EBindAction::AttackMoveModifier: return TEXT("Attack Move Modifier");
	case EBindAction::AttackMoveModifierAlt: return TEXT("Attack Move Modifier Alt");
	case EBindAction::Cancel: return TEXT("Cancel");
	case EBindAction::Select: return TEXT("Select");
	case EBindAction::Command: return TEXT("Command");
	case EBindAction::Squad0: return TEXT("Squad 0");
	case EBindAction::Squad1: return TEXT("Squad 1");
	case EBindAction::Squad2: return TEXT("Squad 2");
	case EBindAction::Squad3: return TEXT("Squad 3");
	case EBindAction::Squad4: return TEXT("Squad 4");
	case EBindAction::Squad5: return TEXT("Squad 5");
	case EBindAction::Squad6: return TEXT("Squad 6");
	case EBindAction::Squad7: return TEXT("Squad 7");
	case EBindAction::Squad8: return TEXT("Squad 8");
	case EBindAction::Squad9: return TEXT("Squad 9");
	default: return TEXT("Unknown");
	}
}

FKey FHoldTheLineBindings::GetKey(EBindAction Action)
{
	if (GEngine)
	{
		if (const UHoldTheLineGameInstance* Session = Cast<UHoldTheLineGameInstance>(GEngine->GameViewport ? GEngine->GameViewport->GetGameInstance() : nullptr))
		{
			return Session->GetBoundKey(Action);
		}
	}
	return GetDefaultKey(Action);
}

static const UHoldTheLineGameInstance* SessionFromPC(const APlayerController* PC)
{
	return PC && PC->GetWorld() ? Cast<UHoldTheLineGameInstance>(PC->GetWorld()->GetGameInstance()) : nullptr;
}

bool FHoldTheLineBindings::IsDown(const APlayerController* PC, EBindAction Action)
{
	if (!PC)
	{
		return false;
	}
	const UHoldTheLineGameInstance* Session = SessionFromPC(PC);
	const FKey Key = Session ? Session->GetBoundKey(Action) : GetDefaultKey(Action);
	if (!Key.IsValid())
	{
		return false;
	}
#if PLATFORM_WINDOWS
	const bool bMouseButton = Key == EKeys::LeftMouseButton || Key == EKeys::RightMouseButton || Key == EKeys::MiddleMouseButton;
	if (bMouseButton)
	{
		const UINT MouseVirtualKey = Key == EKeys::LeftMouseButton ? VK_LBUTTON : (Key == EKeys::RightMouseButton ? VK_RBUTTON : VK_MBUTTON);
		DWORD ForegroundPid = 0;
		GetWindowThreadProcessId(GetForegroundWindow(), &ForegroundPid);
		const bool bPhysicalDown = (GetAsyncKeyState(static_cast<int>(MouseVirtualKey)) & 0x8000) != 0;
		if (ForegroundPid == GetCurrentProcessId())
		{
			return PC->IsInputKeyDown(Key) || bPhysicalDown;
		}
		return PC->IsInputKeyDown(Key) || bPhysicalDown;
	}
#endif
	if (PC->IsInputKeyDown(Key))
	{
		return true;
	}
#if PLATFORM_WINDOWS
	UINT VirtualKey = 0;
	if (Key == EKeys::W) VirtualKey = 0x57;
	else if (Key == EKeys::A) VirtualKey = 0x41;
	else if (Key == EKeys::S) VirtualKey = 0x53;
	else if (Key == EKeys::D) VirtualKey = 0x44;
	else if (Key == EKeys::Q) VirtualKey = 0x51;
	else if (Key == EKeys::E) VirtualKey = 0x45;
	else if (Key == EKeys::B) VirtualKey = 0x42;
	else if (Key == EKeys::Up) VirtualKey = VK_UP;
	else if (Key == EKeys::Down) VirtualKey = VK_DOWN;
	else if (Key == EKeys::Left) VirtualKey = VK_LEFT;
	else if (Key == EKeys::Right) VirtualKey = VK_RIGHT;
	else if (Key == EKeys::LeftShift || Key == EKeys::RightShift) VirtualKey = VK_SHIFT;
	else if (Key == EKeys::LeftControl || Key == EKeys::RightControl) VirtualKey = VK_CONTROL;
	else if (Key == EKeys::Escape) VirtualKey = VK_ESCAPE;
	else if (Key == EKeys::LeftMouseButton) VirtualKey = VK_LBUTTON;
	else if (Key == EKeys::RightMouseButton) VirtualKey = VK_RBUTTON;
	else if (Key.GetFName().ToString().Len() == 1)
	{
		VirtualKey = TChar<TCHAR>::ToUpper(Key.GetFName().ToString()[0]);
	}
	if (VirtualKey != 0)
	{
		DWORD ForegroundPid = 0;
		GetWindowThreadProcessId(GetForegroundWindow(), &ForegroundPid);
		if (ForegroundPid == GetCurrentProcessId() && (GetAsyncKeyState(static_cast<int>(VirtualKey)) & 0x8000) != 0)
		{
			return true;
		}
	}
#endif
	return false;
}

bool FHoldTheLineBindings::IsPhysicalMouseDown(bool bLeftButton)
{
#if PLATFORM_WINDOWS
	const int VirtualKey = bLeftButton ? VK_LBUTTON : VK_RBUTTON;
	return (GetAsyncKeyState(VirtualKey) & 0x8000) != 0;
#else
	return false;
#endif
}

bool FHoldTheLineBindings::WasPressed(const APlayerController* PC, EBindAction Action)
{
	if (!PC)
	{
		return false;
	}
	const UHoldTheLineGameInstance* Session = SessionFromPC(PC);
	const FKey Key = Session ? Session->GetBoundKey(Action) : GetDefaultKey(Action);
	return Key.IsValid() && PC->WasInputKeyJustPressed(Key);
}

bool FHoldTheLineBindings::IsQueueDown(const APlayerController* PC)
{
	return IsDown(PC, EBindAction::QueueModifier) || IsDown(PC, EBindAction::QueueModifierAlt);
}

bool FHoldTheLineBindings::IsAttackMoveModDown(const APlayerController* PC)
{
	return IsDown(PC, EBindAction::AttackMoveModifier) || IsDown(PC, EBindAction::AttackMoveModifierAlt);
}
