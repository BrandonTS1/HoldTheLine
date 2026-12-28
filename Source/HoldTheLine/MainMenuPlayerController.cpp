#include "MainMenuPlayerController.h"
#include "MainMenuWidget.h"
#include "HoldTheLineGameInstance.h"
#include "Blueprint/UserWidget.h"

AMainMenuPlayerController::AMainMenuPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AMainMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;

	if (UHoldTheLineGameInstance* Session = Cast<UHoldTheLineGameInstance>(GetGameInstance()))
	{
		Session->ApplyAudioVolumes();
		Session->ClearReturnToMenuGuard();
		Session->SetHosting(false);
		Session->SetRemotePlayerJoined(false);
	}

	MenuWidget = CreateWidget<UMainMenuWidget>(this, UMainMenuWidget::StaticClass());
	if (MenuWidget)
	{
		MenuWidget->AddToViewport(20);
		MenuWidget->SetKeyboardFocus();
	}
}
