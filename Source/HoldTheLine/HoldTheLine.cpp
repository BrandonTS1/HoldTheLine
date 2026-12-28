#include "HoldTheLine.h"
#include "HoldTheLineGameMode.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"

class FHoldTheLineModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		// Editor viewports never call InitializeActorsForPlay, so OnWorldInitializedActors
		// does not run when a map is opened. OnPostWorldInitialization does.
		WorldInitHandle = FWorldDelegates::OnPostWorldInitialization.AddRaw(this, &FHoldTheLineModule::HandleWorldInitialized);
	}

	virtual void ShutdownModule() override
	{
		FWorldDelegates::OnPostWorldInitialization.Remove(WorldInitHandle);
	}

private:
	void HandleWorldInitialized(UWorld* World, const UWorld::InitializationValues IVS)
	{
		(void)IVS;
		if (!World)
		{
			return;
		}

		TWeakObjectPtr<UWorld> WeakWorld(World);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakWorld](float)
		{
			if (UWorld* LiveWorld = WeakWorld.Get())
			{
				AHoldTheLineGameMode::EnsureEditorPreview(LiveWorld);
			}
			return false;
		}));
	}

	FDelegateHandle WorldInitHandle;
};

IMPLEMENT_PRIMARY_GAME_MODULE(FHoldTheLineModule, HoldTheLine, "HoldTheLine");

DEFINE_LOG_CATEGORY(LogHoldTheLine)
