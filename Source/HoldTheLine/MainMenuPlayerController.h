#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MainMenuPlayerController.generated.h"

class UMainMenuWidget;

UCLASS()
class HOLDTHELINE_API AMainMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMainMenuPlayerController();
	virtual void BeginPlay() override;

protected:
	UPROPERTY()
	TObjectPtr<UMainMenuWidget> MenuWidget;
};
