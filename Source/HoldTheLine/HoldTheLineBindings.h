#pragma once

#include "CoreMinimal.h"
#include "FactionTypes.h"
#include "InputCoreTypes.h"

class APlayerController;

struct FHoldTheLineBindings
{
	static void ResetToDefaults(TMap<EBindAction, FKey>& OutBindings);
	static FString GetActionLabel(EBindAction Action);
	static FKey GetDefaultKey(EBindAction Action);
	static bool IsDown(const APlayerController* PC, EBindAction Action);
	static bool WasPressed(const APlayerController* PC, EBindAction Action);
	static bool IsPhysicalMouseDown(bool bLeftButton);
	static bool IsQueueDown(const APlayerController* PC);
	static bool IsAttackMoveModDown(const APlayerController* PC);
	static FKey GetKey(EBindAction Action);
};
