#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FactionTypes.h"
#include "SkirmishHUD.generated.h"

class UTextBlock;
class UButton;
class UVerticalBox;
class UHorizontalBox;
class UBorder;
class UProgressBar;
class UWrapBox;
class USlider;
class UVerticalBox;
class UMultiLineEditableTextBox;
class AHoldTheLinePlayerController;

UCLASS()
class HOLDTHELINE_API USkirmishHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void SetOwnerController(AHoldTheLinePlayerController* InController);
	bool IsPointerOverCommandUI() const;

protected:
	UPROPERTY()
	TObjectPtr<AHoldTheLinePlayerController> OwnerController;

	UPROPERTY()
	TObjectPtr<UTextBlock> TimberText;

	UPROPERTY()
	TObjectPtr<UTextBlock> FoodText;

	UPROPERTY()
	TObjectPtr<UTextBlock> PowderText;

	UPROPERTY()
	TObjectPtr<UTextBlock> SoldierText;

	UPROPERTY()
	TObjectPtr<UTextBlock> TownText;

	UPROPERTY()
	TObjectPtr<UTextBlock> JoinCodeText;

	UPROPERTY()
	TObjectPtr<UTextBlock> TreatyText;

	UPROPERTY()
	TObjectPtr<UTextBlock> SelectionTitle;

	UPROPERTY()
	TObjectPtr<UTextBlock> SelectionDetail;

	UPROPERTY()
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY()
	TObjectPtr<UProgressBar> MoraleBar;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY()
	TObjectPtr<UBorder> StatusToast;

	UPROPERTY()
	TObjectPtr<UTextBlock> ResultText;

	UPROPERTY()
	TObjectPtr<UTextBlock> ResultSubtitle;

	UPROPERTY()
	TObjectPtr<UBorder> ResultBanner;

	UPROPERTY()
	TObjectPtr<UTextBlock> PauseHint;

	UPROPERTY()
	TObjectPtr<UBorder> PauseBanner;

	UPROPERTY()
	TObjectPtr<UVerticalBox> PauseMainBox;

	UPROPERTY()
	TObjectPtr<UVerticalBox> PauseSettingsBox;

	UPROPERTY()
	TObjectPtr<UVerticalBox> PauseFeedbackBox;

	UPROPERTY()
	TObjectPtr<UMultiLineEditableTextBox> FeedbackBox;

	UPROPERTY()
	TObjectPtr<UTextBlock> FeedbackStatusText;

	UPROPERTY()
	TObjectPtr<USlider> MasterVolumeSlider;

	UPROPERTY()
	TObjectPtr<USlider> EffectsVolumeSlider;

	UPROPERTY()
	TObjectPtr<USlider> UIVolumeSlider;

	UPROPERTY()
	TObjectPtr<UTextBlock> MasterVolumeValue;

	UPROPERTY()
	TObjectPtr<UTextBlock> EffectsVolumeValue;

	UPROPERTY()
	TObjectPtr<UTextBlock> UIVolumeValue;

	UPROPERTY()
	TObjectPtr<UWrapBox> CommandRow;

	UPROPERTY()
	TObjectPtr<UWrapBox> CommandPad;

	UPROPERTY()
	TObjectPtr<UBorder> TopBar;

	UPROPERTY()
	TObjectPtr<UBorder> BottomBar;

	UPROPERTY()
	TObjectPtr<UBorder> SquadBar;

	UPROPERTY()
	TObjectPtr<UHorizontalBox> CommandDeck;

	UPROPERTY()
	TArray<TObjectPtr<UButton>> SquadButtons;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> SquadLabels;

	UFUNCTION()
	void OnBuildFarm();
	UFUNCTION()
	void OnBuildLumberCamp();
	UFUNCTION()
	void OnBuildPowderMill();
	UFUNCTION()
	void OnBuildBarracks();
	UFUNCTION()
	void OnBuildArtilleryPark();
	UFUNCTION()
	void OnBuildTrench();
	UFUNCTION()
	void OnBuildFort();
	UFUNCTION()
	void OnBuildMedicalTent();
	UFUNCTION()
	void OnBuildGraveyard();
	UFUNCTION()
	void OnPauseResume();
	UFUNCTION()
	void OnPauseReturnToMenu();
	UFUNCTION()
	void OnPauseSettings();
	UFUNCTION()
	void OnPauseSettingsBack();
	UFUNCTION()
	void OnPauseFeedback();
	UFUNCTION()
	void OnPauseFeedbackBack();
	UFUNCTION()
	void OnPauseFeedbackSend();
	UFUNCTION()
	void OnMasterVolumeChanged(float Value);
	UFUNCTION()
	void OnEffectsVolumeChanged(float Value);
	UFUNCTION()
	void OnUIVolumeChanged(float Value);
	UFUNCTION()
	void OnResultReturnToMenu();
	UFUNCTION()
	void OnTrainWorker();
	UFUNCTION()
	void OnTrainLine();
	UFUNCTION()
	void OnTrainSpecialist();
	UFUNCTION()
	void OnTrainCavalry();
	UFUNCTION()
	void OnTrainArtillery();
	UFUNCTION()
	void OnTrainMedic();
	UFUNCTION()
	void OnTrainDrummer();
	UFUNCTION()
	void OnTrainTrumpeter();
	UFUNCTION()
	void OnStopOrders();
	UFUNCTION()
	void OnAttackMove();
	UFUNCTION()
	void OnHoldPosition();
	UFUNCTION()
	void OnPatrol();
	UFUNCTION()
	void OnCycleStance();
	UFUNCTION()
	void OnDemolish();
	UFUNCTION()
	void OnSquadClicked();

	void BuildLayout();
	UTextBlock* MakeText(const FString& Name, int32 Size, const FLinearColor& Color, bool bBold = false);
	UBorder* MakeChip(const FString& Name, const FString& Label, const FLinearColor& Accent, TObjectPtr<UTextBlock>& OutValue);
	UButton* MakeCommandButton(const FString& Title, const FString& Cost);
	UButton* MakeBannerButton(const FString& Title);
	UButton* MakePadButton(const FString& Title, const FString& Hint);
	void RefreshCommandButtons();
	void RefreshCommandPad();
	void RefreshSquadButtons();
	void RequestBuild(EBuildingType BuildingType);
	void RequestTrain(EUnitType UnitType);
	FString FormatCost(const FResourceWallet& Cost) const;
	void ShowPauseSettings(bool bShow);
	void ShowPauseFeedback(bool bShow);
	void ShowPauseMain();
	void RefreshPauseSettings();
	bool SaveTesterFeedback(const FString& FeedbackText, FString& OutPath) const;
	void PlayUIClick();
	USlider* MakeVolumeSlider(const FString& Name, UVerticalBox* Parent, TObjectPtr<UTextBlock>& OutValue);

	FString LastCommandSignature;
	FString LastPadSignature;
	bool bPauseSettingsOpen = false;
	bool bPauseFeedbackOpen = false;
	bool bPlayedResultSound = false;
	bool bPauseWasVisible = false;
};
