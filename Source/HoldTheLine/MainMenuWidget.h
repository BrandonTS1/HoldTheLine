#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FactionTypes.h"
#include "MainMenuWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class UEditableTextBox;
class UBorder;
class UCanvasPanel;
class UTexture2D;
class UHoldTheLineGameInstance;
class USlider;
class UHorizontalBox;

UCLASS()
class HOLDTHELINE_API UMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

protected:
	UPROPERTY()
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY()
	TObjectPtr<UCanvasPanel> HomeOverlay;

	UPROPERTY()
	TObjectPtr<UBorder> SubPagePanel;

	UPROPERTY()
	TObjectPtr<UVerticalBox> HomePage;

	UPROPERTY()
	TObjectPtr<UVerticalBox> SkirmishPage;

	UPROPERTY()
	TObjectPtr<UVerticalBox> MultiplayerPage;

	UPROPERTY()
	TObjectPtr<UVerticalBox> SettingsPage;

	UPROPERTY()
	TObjectPtr<UTextBlock> MapValueText;

	UPROPERTY()
	TObjectPtr<UTextBlock> DifficultyValueText;

	UPROPERTY()
	TObjectPtr<UTextBlock> HostCodeText;

	UPROPERTY()
	TObjectPtr<USlider> TreatyTimeSlider;

	UPROPERTY()
	TObjectPtr<UTextBlock> TreatyTimeValue;

	UPROPERTY()
	TObjectPtr<UTextBlock> MultiplayerStatusText;

	UPROPERTY()
	TObjectPtr<UTextBlock> UpdateStatusText;

	UPROPERTY()
	TObjectPtr<UButton> UpdateButton;

	UPROPERTY()
	TObjectPtr<UEditableTextBox> JoinCodeBox;

	UPROPERTY()
	TObjectPtr<UVerticalBox> BindList;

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
	TArray<TObjectPtr<UTextBlock>> BindValueTexts;

	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> MenuTextures;

	EAIDifficulty SelectedDifficulty = EAIDifficulty::Medium;
	EBindAction PendingBindAction = EBindAction::Count;
	bool bWaitingForBind = false;

	UHoldTheLineGameInstance* GetSession() const;
	void BuildLayout();
	void ShowPage(UVerticalBox* Page);
	UTexture2D* LoadMenuTexture(const FString& FileName);
	UButton* MakeMenuButton(const FString& Label, UVerticalBox* Parent);
	UButton* MakeIconButton(const FString& Label, UTexture2D* Icon, float IconSize);
	UTextBlock* MakeLabel(const FString& Text, int32 Size, const FLinearColor& Color, bool bBold);
	void RefreshSkirmishLabels();
	void RefreshTreatyLabel();
	void RefreshBindLabels();
	void BeginBind(EBindAction Action);
	void ApplyBind(const FKey& Key);

	UFUNCTION()
	void OnCampaign();
	UFUNCTION()
	void OnSkirmish();
	UFUNCTION()
	void OnMultiplayer();
	UFUNCTION()
	void OnSettings();
	UFUNCTION()
	void OnExit();
	UFUNCTION()
	void OnBack();
	UFUNCTION()
	void OnCycleDifficulty();
	UFUNCTION()
	void OnPlaySkirmish();
	UFUNCTION()
	void OnHost();
	UFUNCTION()
	void OnHostLan();
	UFUNCTION()
	void OnJoin();
	UFUNCTION()
	void OnResetBinds();
	UFUNCTION()
	void OnBindClicked();
	UFUNCTION()
	void OnMasterVolumeChanged(float Value);
	UFUNCTION()
	void OnEffectsVolumeChanged(float Value);
	UFUNCTION()
	void OnUIVolumeChanged(float Value);
	UFUNCTION()
	void OnTreatyTimeChanged(float Value);
	UFUNCTION()
	void OnUpdate();

	void RefreshVolumeLabels();
	USlider* MakeVolumeSlider(const FString& Name, TObjectPtr<UTextBlock>& OutValue);
};
