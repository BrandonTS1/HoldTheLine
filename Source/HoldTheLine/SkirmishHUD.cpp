#include "SkirmishHUD.h"
#include "HoldTheLinePlayerController.h"
#include "HoldTheLineGameState.h"
#include "HoldTheLineGameInstance.h"
#include "UnitCharacter.h"
#include "BuildingActor.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ProgressBar.h"
#include "Components/WrapBox.h"
#include "Components/WrapBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/Slider.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Styling/SlateTypes.h"
#include "Styling/CoreStyle.h"
#include "HoldTheLineAudio.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "HAL/FileManager.h"
#include "GenericPlatform/GenericPlatformFile.h"

namespace
{
	const FLinearColor HudInk(0.06f, 0.07f, 0.09f, 0.94f);
	const FLinearColor HudPanel(0.09f, 0.10f, 0.13f, 0.96f);
	const FLinearColor HudBrass(0.74f, 0.60f, 0.30f, 1.f);
	const FLinearColor HudCream(0.93f, 0.89f, 0.78f, 1.f);
	const FLinearColor HudMute(0.68f, 0.66f, 0.58f, 1.f);
	const FLinearColor TimberColor(0.72f, 0.50f, 0.28f, 1.f);
	const FLinearColor FoodColor(0.82f, 0.68f, 0.30f, 1.f);
	const FLinearColor PowderColor(0.62f, 0.66f, 0.70f, 1.f);
	const FLinearColor SoldierColor(0.42f, 0.62f, 0.92f, 1.f);

	FSlateFontInfo MakeFont(int32 Size, bool bBold)
	{
		FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
		return Font;
	}

	void StyleButton(UButton* Button, const FLinearColor& Normal, const FLinearColor& Hovered, const FLinearColor& Pressed)
	{
		FButtonStyle Style = Button->GetStyle();
		Style.Normal.TintColor = FSlateColor(Normal);
		Style.Hovered.TintColor = FSlateColor(Hovered);
		Style.Pressed.TintColor = FSlateColor(Pressed);
		Style.Disabled.TintColor = FSlateColor(FLinearColor(0.10f, 0.11f, 0.13f, 0.7f));
		Style.NormalPadding = FMargin(10.f, 6.f);
		Style.PressedPadding = FMargin(10.f, 7.f, 10.f, 5.f);
		Button->SetStyle(Style);
	}
}

void USkirmishHUD::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void USkirmishHUD::SetOwnerController(AHoldTheLinePlayerController* InController)
{
	OwnerController = InController;
}

UTextBlock* USkirmishHUD::MakeText(const FString& Name, int32 Size, const FLinearColor& Color, bool bBold)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *Name);
	Text->SetFont(MakeFont(Size, bBold));
	Text->SetColorAndOpacity(FSlateColor(Color));
	return Text;
}

UBorder* USkirmishHUD::MakeChip(const FString& Name, const FString& Label, const FLinearColor& Accent, TObjectPtr<UTextBlock>& OutValue)
{
	UBorder* Chip = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *Name);
	Chip->SetBrushColor(FLinearColor(0.12f, 0.13f, 0.16f, 0.96f));
	Chip->SetPadding(FMargin(10.f, 6.f));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Chip->AddChild(Row);

	UTextBlock* LabelText = MakeText(Name + TEXT("Label"), 11, Accent, true);
	LabelText->SetText(FText::FromString(Label));
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelText);
	LabelSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
	LabelSlot->SetVerticalAlignment(VAlign_Center);

	OutValue = MakeText(Name + TEXT("Value"), 16, HudCream, true);
	OutValue->SetText(FText::FromString(TEXT("0")));
	UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(OutValue);
	ValueSlot->SetVerticalAlignment(VAlign_Center);
	return Chip;
}

void USkirmishHUD::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	TopBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TopBar"));
	TopBar->SetBrushColor(HudInk);
	TopBar->SetPadding(FMargin(18.f, 8.f));
	UCanvasPanelSlot* TopSlot = Root->AddChildToCanvas(TopBar);
	TopSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 0.f));
	TopSlot->SetOffsets(FMargin(0.f, 0.f, 0.f, 58.f));

	UHorizontalBox* TopRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TopRow"));
	TopBar->AddChild(TopRow);

	UVerticalBox* TitleBlock = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TitleBlock"));
	UTextBlock* Title = MakeText(TEXT("Title"), 16, HudCream, true);
	Title->SetText(FText::FromString(TEXT("HOLD THE LINE")));
	TitleBlock->AddChildToVerticalBox(Title);
	UTextBlock* Subtitle = MakeText(TEXT("Subtitle"), 10, HudBrass, false);
	Subtitle->SetText(FText::FromString(TEXT("Massachusetts Fields")));
	TitleBlock->AddChildToVerticalBox(Subtitle);
	UHorizontalBoxSlot* TitleSlot = TopRow->AddChildToHorizontalBox(TitleBlock);
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 0.f, 18.f, 0.f));

	JoinCodeText = MakeText(TEXT("JoinCodeText"), 13, HudBrass, true);
	JoinCodeText->SetVisibility(ESlateVisibility::Collapsed);
	UHorizontalBoxSlot* JoinSlot = TopRow->AddChildToHorizontalBox(JoinCodeText);
	JoinSlot->SetVerticalAlignment(VAlign_Center);
	JoinSlot->SetPadding(FMargin(0.f, 0.f, 18.f, 0.f));

	TreatyText = MakeText(TEXT("TreatyText"), 13, HudBrass, true);
	TreatyText->SetVisibility(ESlateVisibility::Collapsed);
	UHorizontalBoxSlot* TreatySlot = TopRow->AddChildToHorizontalBox(TreatyText);
	TreatySlot->SetVerticalAlignment(VAlign_Center);
	TreatySlot->SetPadding(FMargin(0.f, 0.f, 18.f, 0.f));

	USpacer* TopSpacer = WidgetTree->ConstructWidget<USpacer>(USpacer::StaticClass(), TEXT("TopSpacer"));
	UHorizontalBoxSlot* SpacerSlot = TopRow->AddChildToHorizontalBox(TopSpacer);
	SpacerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	auto AddChip = [&](UBorder* Chip)
	{
		UHorizontalBoxSlot* ChipSlot = TopRow->AddChildToHorizontalBox(Chip);
		ChipSlot->SetPadding(FMargin(6.f, 0.f));
		ChipSlot->SetVerticalAlignment(VAlign_Center);
	};
	AddChip(MakeChip(TEXT("TimberChip"), TEXT("TIMBER"), TimberColor, TimberText));
	AddChip(MakeChip(TEXT("FoodChip"), TEXT("FOOD"), FoodColor, FoodText));
	AddChip(MakeChip(TEXT("PowderChip"), TEXT("POWDER"), PowderColor, PowderText));
	AddChip(MakeChip(TEXT("SoldierChip"), TEXT("SOLDIERS"), SoldierColor, SoldierText));
	AddChip(MakeChip(TEXT("TownChip"), TEXT("TOWNS"), HudBrass, TownText));

	BottomBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BottomBar"));
	BottomBar->SetBrushColor(HudInk);
	BottomBar->SetPadding(FMargin(16.f, 10.f));
	UCanvasPanelSlot* BottomSlot = Root->AddChildToCanvas(BottomBar);
	BottomSlot->SetAnchors(FAnchors(0.f, 1.f, 1.f, 1.f));
	BottomSlot->SetOffsets(FMargin(0.f, -52.f, 0.f, 0.f));

	UVerticalBox* BottomColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BottomColumn"));
	BottomBar->AddChild(BottomColumn);

	SquadBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SquadBar"));
	SquadBar->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.f));
	SquadBar->SetPadding(FMargin(0.f));
	UHorizontalBox* SquadRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SquadRow"));
	SquadBar->AddChild(SquadRow);
	SquadButtons.Reset();
	SquadLabels.Reset();
	for (int32 Index = 0; Index < 10; ++Index)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
		Button->IsFocusable = false;
		PRAGMA_ENABLE_DEPRECATION_WARNINGS
		StyleButton(Button, FLinearColor(0.12f, 0.13f, 0.16f, 1.f), FLinearColor(0.20f, 0.24f, 0.30f, 1.f), FLinearColor(0.16f, 0.28f, 0.46f, 1.f));
		USizeBox* SquadSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SquadSize->SetWidthOverride(34.f);
		SquadSize->SetHeightOverride(28.f);
		UTextBlock* Label = MakeText(FString::Printf(TEXT("SquadLabel%d"), Index), 11, HudMute, true);
		Label->SetText(FText::FromString(FString::FromInt(Index)));
		Label->SetJustification(ETextJustify::Center);
		Button->AddChild(Label);
		Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnSquadClicked);
		SquadSize->AddChild(Button);
		UHorizontalBoxSlot* ButtonSlot = SquadRow->AddChildToHorizontalBox(SquadSize);
		ButtonSlot->SetPadding(FMargin(0.f, 0.f, 4.f, 0.f));
		SquadButtons.Add(Button);
		SquadLabels.Add(Label);
	}
	BottomColumn->AddChildToVerticalBox(SquadBar);

	CommandDeck = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CommandDeck"));
	CommandDeck->SetVisibility(ESlateVisibility::Collapsed);
	UVerticalBoxSlot* DeckSlot = BottomColumn->AddChildToVerticalBox(CommandDeck);
	DeckSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));

	CommandPad = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), TEXT("CommandPad"));
	CommandPad->SetInnerSlotPadding(FVector2D(6.f, 6.f));
	USizeBox* PadSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PadSize"));
	PadSize->SetWidthOverride(250.f);
	PadSize->AddChild(CommandPad);
	UHorizontalBoxSlot* PadSlot = CommandDeck->AddChildToHorizontalBox(PadSize);
	PadSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
	PadSlot->SetVerticalAlignment(VAlign_Center);

	UBorder* SelectionCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SelectionCard"));
	SelectionCard->SetBrushColor(HudPanel);
	SelectionCard->SetPadding(FMargin(12.f, 10.f));
	USizeBox* SelectionSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SelectionSize"));
	SelectionSize->SetWidthOverride(300.f);
	SelectionSize->SetMinDesiredHeight(118.f);
	SelectionSize->AddChild(SelectionCard);
	UHorizontalBoxSlot* SelectionSlot = CommandDeck->AddChildToHorizontalBox(SelectionSize);
	SelectionSlot->SetPadding(FMargin(0.f, 0.f, 14.f, 0.f));
	SelectionSlot->SetVerticalAlignment(VAlign_Fill);

	UVerticalBox* SelectionColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SelectionColumn"));
	SelectionCard->AddChild(SelectionColumn);
	SelectionTitle = MakeText(TEXT("SelectionTitle"), 16, HudCream, true);
	SelectionTitle->SetText(FText::FromString(TEXT("No selection")));
	SelectionColumn->AddChildToVerticalBox(SelectionTitle);
	HealthBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("HealthBar"));
	HealthBar->SetPercent(1.f);
	HealthBar->SetFillColorAndOpacity(FLinearColor(0.38f, 0.70f, 0.36f, 1.f));
	USizeBox* HealthSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("HealthSize"));
	HealthSize->SetHeightOverride(8.f);
	HealthSize->AddChild(HealthBar);
	UVerticalBoxSlot* HealthSlot = SelectionColumn->AddChildToVerticalBox(HealthSize);
	HealthSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 4.f));
	MoraleBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("MoraleBar"));
	MoraleBar->SetPercent(1.f);
	MoraleBar->SetFillColorAndOpacity(FLinearColor(0.74f, 0.60f, 0.30f, 1.f));
	USizeBox* MoraleSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("MoraleSize"));
	MoraleSize->SetHeightOverride(6.f);
	MoraleSize->AddChild(MoraleBar);
	UVerticalBoxSlot* MoraleSlot = SelectionColumn->AddChildToVerticalBox(MoraleSize);
	MoraleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
	SelectionDetail = MakeText(TEXT("SelectionDetail"), 11, HudMute, false);
	SelectionDetail->SetAutoWrapText(true);
	SelectionColumn->AddChildToVerticalBox(SelectionDetail);

	CommandRow = WidgetTree->ConstructWidget<UWrapBox>(UWrapBox::StaticClass(), TEXT("CommandRow"));
	CommandRow->SetInnerSlotPadding(FVector2D(8.f, 8.f));
	UHorizontalBoxSlot* CommandSlot = CommandDeck->AddChildToHorizontalBox(CommandRow);
	CommandSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	CommandSlot->SetVerticalAlignment(VAlign_Center);

	StatusToast = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("StatusToast"));
	StatusToast->SetBrushColor(FLinearColor(0.06f, 0.07f, 0.09f, 0.88f));
	StatusToast->SetPadding(FMargin(14.f, 7.f));
	StatusToast->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* ToastSlot = Root->AddChildToCanvas(StatusToast);
	ToastSlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
	ToastSlot->SetAlignment(FVector2D(0.5f, 1.f));
	ToastSlot->SetOffsets(FMargin(0.f, -64.f, 0.f, 0.f));
	ToastSlot->SetAutoSize(true);
	StatusText = MakeText(TEXT("StatusText"), 12, HudCream, false);
	StatusToast->AddChild(StatusText);

	ResultBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ResultBanner"));
	ResultBanner->SetBrushColor(FLinearColor(0.06f, 0.07f, 0.09f, 0.96f));
	ResultBanner->SetPadding(FMargin(36.f, 22.f));
	ResultBanner->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* ResultSlot = Root->AddChildToCanvas(ResultBanner);
	ResultSlot->SetAnchors(FAnchors(0.5f, 0.28f, 0.5f, 0.28f));
	ResultSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	ResultSlot->SetAutoSize(true);
	UVerticalBox* ResultColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ResultColumn"));
	ResultText = MakeText(TEXT("ResultText"), 28, HudBrass, true);
	ResultText->SetJustification(ETextJustify::Center);
	ResultColumn->AddChildToVerticalBox(ResultText);
	ResultSubtitle = MakeText(TEXT("ResultSubtitle"), 14, HudCream, false);
	ResultSubtitle->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* ResultSubSlot = ResultColumn->AddChildToVerticalBox(ResultSubtitle);
	ResultSubSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 14.f));
	UButton* ResultReturn = MakeBannerButton(TEXT("Return to Menu"));
	ResultReturn->OnClicked.AddDynamic(this, &USkirmishHUD::OnResultReturnToMenu);
	ResultColumn->AddChildToVerticalBox(ResultReturn);
	ResultBanner->AddChild(ResultColumn);

	PauseBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PauseBanner"));
	PauseBanner->SetBrushColor(FLinearColor(0.06f, 0.07f, 0.09f, 0.96f));
	PauseBanner->SetPadding(FMargin(36.f, 22.f));
	PauseBanner->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* PauseSlot = Root->AddChildToCanvas(PauseBanner);
	PauseSlot->SetAnchors(FAnchors(0.5f, 0.42f, 0.5f, 0.42f));
	PauseSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	PauseSlot->SetAutoSize(true);
	UVerticalBox* PauseColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PauseColumn"));
	PauseMainBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PauseMainBox"));
	UTextBlock* PauseTitle = MakeText(TEXT("PauseTitle"), 26, HudBrass, true);
	PauseTitle->SetText(FText::FromString(TEXT("Paused")));
	PauseTitle->SetJustification(ETextJustify::Center);
	PauseMainBox->AddChildToVerticalBox(PauseTitle);
	PauseHint = MakeText(TEXT("PauseHint"), 13, HudCream, false);
	PauseHint->SetText(FText::FromString(TEXT("Esc resumes the match.")));
	PauseHint->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* PauseHintSlot = PauseMainBox->AddChildToVerticalBox(PauseHint);
	PauseHintSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 14.f));
	UButton* ResumeButton = MakeBannerButton(TEXT("Resume"));
	ResumeButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnPauseResume);
	PauseMainBox->AddChildToVerticalBox(ResumeButton);
	UButton* SettingsButton = MakeBannerButton(TEXT("Settings"));
	SettingsButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnPauseSettings);
	UVerticalBoxSlot* SettingsSlot = PauseMainBox->AddChildToVerticalBox(SettingsButton);
	SettingsSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	UButton* FeedbackButton = MakeBannerButton(TEXT("Feedback"));
	FeedbackButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnPauseFeedback);
	UVerticalBoxSlot* FeedbackSlot = PauseMainBox->AddChildToVerticalBox(FeedbackButton);
	FeedbackSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	UButton* PauseReturn = MakeBannerButton(TEXT("Return to Menu"));
	PauseReturn->OnClicked.AddDynamic(this, &USkirmishHUD::OnPauseReturnToMenu);
	UVerticalBoxSlot* PauseReturnSlot = PauseMainBox->AddChildToVerticalBox(PauseReturn);
	PauseReturnSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	PauseColumn->AddChildToVerticalBox(PauseMainBox);

	PauseSettingsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PauseSettingsBox"));
	PauseSettingsBox->SetVisibility(ESlateVisibility::Collapsed);
	UTextBlock* SettingsTitle = MakeText(TEXT("PauseSettingsTitle"), 24, HudBrass, true);
	SettingsTitle->SetText(FText::FromString(TEXT("Settings")));
	SettingsTitle->SetJustification(ETextJustify::Center);
	PauseSettingsBox->AddChildToVerticalBox(SettingsTitle);
	UTextBlock* SettingsHint = MakeText(TEXT("PauseSettingsHint"), 12, HudCream, false);
	SettingsHint->SetText(FText::FromString(TEXT("Master, Effects, and UI are saved. Music follows Master and UI.")));
	SettingsHint->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* SettingsHintSlot = PauseSettingsBox->AddChildToVerticalBox(SettingsHint);
	SettingsHintSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 12.f));
	MasterVolumeSlider = MakeVolumeSlider(TEXT("Master"), PauseSettingsBox, MasterVolumeValue);
	MasterVolumeSlider->OnValueChanged.AddDynamic(this, &USkirmishHUD::OnMasterVolumeChanged);
	EffectsVolumeSlider = MakeVolumeSlider(TEXT("Effects"), PauseSettingsBox, EffectsVolumeValue);
	EffectsVolumeSlider->OnValueChanged.AddDynamic(this, &USkirmishHUD::OnEffectsVolumeChanged);
	UIVolumeSlider = MakeVolumeSlider(TEXT("UI"), PauseSettingsBox, UIVolumeValue);
	UIVolumeSlider->OnValueChanged.AddDynamic(this, &USkirmishHUD::OnUIVolumeChanged);
	UButton* SettingsBack = MakeBannerButton(TEXT("Back"));
	SettingsBack->OnClicked.AddDynamic(this, &USkirmishHUD::OnPauseSettingsBack);
	UVerticalBoxSlot* SettingsBackSlot = PauseSettingsBox->AddChildToVerticalBox(SettingsBack);
	SettingsBackSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	PauseColumn->AddChildToVerticalBox(PauseSettingsBox);

	PauseFeedbackBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PauseFeedbackBox"));
	PauseFeedbackBox->SetVisibility(ESlateVisibility::Collapsed);
	UTextBlock* FeedbackTitle = MakeText(TEXT("PauseFeedbackTitle"), 24, HudBrass, true);
	FeedbackTitle->SetText(FText::FromString(TEXT("Feedback")));
	FeedbackTitle->SetJustification(ETextJustify::Center);
	PauseFeedbackBox->AddChildToVerticalBox(FeedbackTitle);
	UTextBlock* FeedbackHint = MakeText(TEXT("PauseFeedbackHint"), 12, HudCream, false);
	FeedbackHint->SetText(FText::FromString(TEXT("Tell us what needs changed. Notes are saved on this PC.")));
	FeedbackHint->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* FeedbackHintSlot = PauseFeedbackBox->AddChildToVerticalBox(FeedbackHint);
	FeedbackHintSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 10.f));
	FeedbackBox = WidgetTree->ConstructWidget<UMultiLineEditableTextBox>(UMultiLineEditableTextBox::StaticClass(), TEXT("FeedbackBox"));
	FeedbackBox->SetHintText(FText::FromString(TEXT("What should change?")));
	USizeBox* FeedbackSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	FeedbackSize->SetMinDesiredWidth(360.f);
	FeedbackSize->SetMinDesiredHeight(140.f);
	FeedbackSize->AddChild(FeedbackBox);
	PauseFeedbackBox->AddChildToVerticalBox(FeedbackSize);
	FeedbackStatusText = MakeText(TEXT("FeedbackStatusText"), 12, HudBrass, false);
	FeedbackStatusText->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* FeedbackStatusSlot = PauseFeedbackBox->AddChildToVerticalBox(FeedbackStatusText);
	FeedbackStatusSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 8.f));
	UButton* FeedbackSend = MakeBannerButton(TEXT("Send"));
	FeedbackSend->OnClicked.AddDynamic(this, &USkirmishHUD::OnPauseFeedbackSend);
	PauseFeedbackBox->AddChildToVerticalBox(FeedbackSend);
	UButton* FeedbackBack = MakeBannerButton(TEXT("Back"));
	FeedbackBack->OnClicked.AddDynamic(this, &USkirmishHUD::OnPauseFeedbackBack);
	UVerticalBoxSlot* FeedbackBackSlot = PauseFeedbackBox->AddChildToVerticalBox(FeedbackBack);
	FeedbackBackSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	PauseColumn->AddChildToVerticalBox(PauseFeedbackBox);
	PauseBanner->AddChild(PauseColumn);
}

USlider* USkirmishHUD::MakeVolumeSlider(const FString& Name, UVerticalBox* Parent, TObjectPtr<UTextBlock>& OutValue)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* Label = MakeText(Name + TEXT("Label"), 13, HudCream, true);
	Label->SetText(FText::FromString(Name));
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label);
	LabelSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	LabelSlot->SetVerticalAlignment(VAlign_Center);

	USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), *FString(Name + TEXT("Slider")));
	Slider->SetMinValue(0.f);
	Slider->SetMaxValue(1.f);
	Slider->SetValue(0.8f);
	Slider->SetSliderBarColor(FLinearColor(0.22f, 0.24f, 0.28f, 1.f));
	Slider->SetSliderHandleColor(FLinearColor(0.74f, 0.60f, 0.30f, 1.f));
	USizeBox* SliderSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SliderSize->SetMinDesiredWidth(180.f);
	SliderSize->SetMinDesiredHeight(22.f);
	SliderSize->AddChild(Slider);
	UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(SliderSize);
	SliderSlot->SetVerticalAlignment(VAlign_Center);

	OutValue = MakeText(Name + TEXT("Value"), 12, HudBrass, false);
	OutValue->SetText(FText::FromString(TEXT("80%")));
	UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(OutValue);
	ValueSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
	ValueSlot->SetVerticalAlignment(VAlign_Center);

	UVerticalBoxSlot* RowSlot = Parent->AddChildToVerticalBox(Row);
	RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 4.f));
	return Slider;
}

UButton* USkirmishHUD::MakeCommandButton(const FString& Title, const FString& Cost)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	Button->IsFocusable = false;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	StyleButton(Button, FLinearColor(0.14f, 0.16f, 0.20f, 1.f), FLinearColor(0.22f, 0.26f, 0.34f, 1.f), FLinearColor(0.16f, 0.28f, 0.46f, 1.f));

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* TitleText = MakeText(Title + TEXT("Title"), 12, HudCream, true);
	TitleText->SetText(FText::FromString(Title));
	Column->AddChildToVerticalBox(TitleText);
	if (!Cost.IsEmpty())
	{
		UTextBlock* CostText = MakeText(Title + TEXT("Cost"), 10, HudBrass, false);
		CostText->SetText(FText::FromString(Cost));
		Column->AddChildToVerticalBox(CostText);
	}
	Button->AddChild(Column);

	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetMinDesiredWidth(118.f);
	Size->SetMinDesiredHeight(48.f);
	Size->AddChild(Button);
	CommandRow->AddChildToWrapBox(Size);
	return Button;
}

UButton* USkirmishHUD::MakeBannerButton(const FString& Title)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	Button->IsFocusable = false;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	StyleButton(Button, FLinearColor(0.14f, 0.16f, 0.20f, 1.f), FLinearColor(0.22f, 0.26f, 0.34f, 1.f), FLinearColor(0.16f, 0.28f, 0.46f, 1.f));

	UTextBlock* TitleText = MakeText(Title + TEXT("BannerTitle"), 14, HudCream, true);
	TitleText->SetText(FText::FromString(Title));
	TitleText->SetJustification(ETextJustify::Center);
	Button->AddChild(TitleText);

	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetMinDesiredWidth(180.f);
	Size->SetMinDesiredHeight(42.f);
	Size->AddChild(Button);
	return Button;
}

UButton* USkirmishHUD::MakePadButton(const FString& Title, const FString& Hint)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	Button->IsFocusable = false;
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
	StyleButton(Button, FLinearColor(0.14f, 0.16f, 0.20f, 1.f), FLinearColor(0.22f, 0.26f, 0.34f, 1.f), FLinearColor(0.16f, 0.28f, 0.46f, 1.f));

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UTextBlock* TitleText = MakeText(Title + TEXT("PadTitle"), 11, HudCream, true);
	TitleText->SetText(FText::FromString(Title));
	Column->AddChildToVerticalBox(TitleText);
	if (!Hint.IsEmpty())
	{
		UTextBlock* HintText = MakeText(Title + TEXT("PadHint"), 9, HudBrass, false);
		HintText->SetText(FText::FromString(Hint));
		Column->AddChildToVerticalBox(HintText);
	}
	Button->AddChild(Column);

	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetMinDesiredWidth(114.f);
	Size->SetMinDesiredHeight(42.f);
	Size->AddChild(Button);
	CommandPad->AddChildToWrapBox(Size);
	return Button;
}

FString USkirmishHUD::FormatCost(const FResourceWallet& Cost) const
{
	TArray<FString> Parts;
	if (Cost.Timber > 0)
	{
		Parts.Add(FString::Printf(TEXT("%d timber"), Cost.Timber));
	}
	if (Cost.Food > 0)
	{
		Parts.Add(FString::Printf(TEXT("%d food"), Cost.Food));
	}
	if (Cost.Powder > 0)
	{
		Parts.Add(FString::Printf(TEXT("%d powder"), Cost.Powder));
	}
	return FString::Join(Parts, TEXT("  "));
}

void USkirmishHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
	if (!GS || !OwnerController)
	{
		return;
	}

	const EFaction LocalFaction = OwnerController->GetLocalFaction();
	const FResourceWallet Wallet = GS->GetWallet(LocalFaction);
	if (TimberText)
	{
		TimberText->SetText(FText::AsNumber(Wallet.Timber));
	}
	if (FoodText)
	{
		FoodText->SetText(FText::AsNumber(Wallet.Food));
	}
	if (PowderText)
	{
		PowderText->SetText(FText::AsNumber(Wallet.Powder));
	}
	if (SoldierText)
	{
		SoldierText->SetText(FText::FromString(FString::Printf(
			TEXT("%d / %d"),
			GS->GetSoldierCount(LocalFaction) + GS->GetQueuedSoldierCount(LocalFaction),
			GS->GetSoldierCap())));
	}
	if (TownText)
	{
		int32 TownFood = 0;
		int32 TownPowder = 0;
		GS->GetTownIncomePerTick(LocalFaction, TownFood, TownPowder);
		FString TownLabel = FString::Printf(TEXT("%d"), GS->GetOwnedTownCount(LocalFaction));
		if (TownFood > 0 || TownPowder > 0)
		{
			TownLabel += FString::Printf(TEXT("   +%d food"), TownFood);
		}

		FString CaptureHint;
		const TArray<AUnitCharacter*>& TownUnits = OwnerController->GetSelectedUnits();
		for (int32 TownIndex = 0; TownIndex < GS->GetTownCount(); ++TownIndex)
		{
			const EFaction Challenger = GS->GetTownChallenger(TownIndex);
			const float Progress = GS->GetTownCaptureProgress(TownIndex);
			if (Challenger == EFaction::Neutral || Progress <= 0.f)
			{
				continue;
			}

			bool bLocalNearby = false;
			const FVector Center = GS->GetTownCenter(TownIndex);
			const float Radius = GS->GetTownRadius(TownIndex);
			for (AUnitCharacter* Unit : TownUnits)
			{
				if (Unit && FVector::Dist2D(Unit->GetActorLocation(), Center) <= Radius)
				{
					bLocalNearby = true;
					break;
				}
			}
			if (!bLocalNearby && Challenger != LocalFaction)
			{
				continue;
			}

			if (Challenger == LocalFaction)
			{
				CaptureHint = FString::Printf(TEXT("Capturing %.0f%%"), Progress * 100.f);
			}
			else
			{
				CaptureHint = FString::Printf(TEXT("Losing town %.0f%%"), Progress * 100.f);
			}
			break;
		}
		if (!CaptureHint.IsEmpty())
		{
			TownLabel += TEXT("   ");
			TownLabel += CaptureHint;
		}
		TownText->SetText(FText::FromString(TownLabel));
	}

	const TArray<AUnitCharacter*>& Units = OwnerController->GetSelectedUnits();
	ABuildingActor* Building = OwnerController->GetSelectedBuilding();
	if (CommandDeck)
	{
		CommandDeck->SetVisibility(ESlateVisibility::Visible);
	}
	if (BottomBar)
	{
		if (UCanvasPanelSlot* BottomSlot = Cast<UCanvasPanelSlot>(BottomBar->Slot))
		{
			BottomSlot->SetOffsets(FMargin(0.f, -312.f, 0.f, 0.f));
		}
	}

	const bool bBuildMode = OwnerController->IsBuildMode();
	const bool bPlacing = OwnerController->IsPlacingBuilding();
	FString Title = bBuildMode ? TEXT("Build") : TEXT("No selection");
	FString Detail = bBuildMode
		? TEXT("Click a building to place it. WASD still pans the camera.")
		: TEXT("Press B to build. Left-click a troop, double-click to select its kind.");
	float HealthPct = 0.f;
	bool bShowHealth = false;

	if (bPlacing)
	{
		const FBuildingStats PlaceStats = FHoldTheLineData::GetBuildingStats(OwnerController->GetPendingBuilding());
		Title = FString::Printf(TEXT("Place %s"), *PlaceStats.DisplayName.ToString());
		Detail = OwnerController->GetBuildPlacementHint();
		if (OwnerController->IsBuildPlacementValid())
		{
			Detail += TEXT("  Green pad is clear.");
		}
		else
		{
			Detail += TEXT("  Red pad is blocked.");
		}
	}
	else if (Units.Num() == 1 && Units[0])
	{
		Title = Units[0]->GetStats().DisplayName.ToString();
		Detail = FString::Printf(TEXT("Health  %.0f / %.0f"), Units[0]->GetHealth(), Units[0]->GetMaxHealth());
		HealthPct = Units[0]->GetMaxHealth() > 0.f ? Units[0]->GetHealth() / Units[0]->GetMaxHealth() : 0.f;
		bShowHealth = true;
		if (Units[0]->IsWorker())
		{
			Detail += TEXT("\nWorker. Gather, build, or bury the fallen.");
			if (Units[0]->GetOrder() == EUnitOrder::Bury)
			{
				Detail += TEXT(" Burying a body.");
			}
			else if (Units[0]->GetOrder() == EUnitOrder::Build)
			{
				Detail += TEXT(" Building.");
			}
		}
		else if (Units[0]->IsLineInfantry())
		{
			Detail += TEXT("\nLine infantry");
		}
		else if (Units[0]->IsMedic())
		{
			Detail += TEXT("\nMedic. Recovers wounded and carries them to a tent.");
			if (Units[0]->IsCarryingCasualty())
			{
				Detail += TEXT(" Carrying a casualty.");
			}
		}
		else if (Units[0]->IsDrummer())
		{
			Detail += TEXT("\nDrummer. Nearby friends recover morale faster.");
		}
		else if (Units[0]->IsTrumpeter())
		{
			Detail += TEXT("\nTrumpeter. Nearby friends recover morale and resist routing.");
		}
		Detail += FString::Printf(TEXT("\n%s    Morale %.0f"), *FHoldTheLineData::GetStanceName(Units[0]->GetStance()).ToString(), Units[0]->GetMorale());
		if (Units[0]->GetMorale() <= 30.f)
		{
			Detail += TEXT("  Low");
		}
		if (Units[0]->GetSickness() >= 8.f)
		{
			Detail += FString::Printf(TEXT("    Sick %.0f"), Units[0]->GetSickness());
			if (Units[0]->IsFullySick())
			{
				Detail += TEXT("  Half health, slow reload. Needs a tent");
			}
			else if (Units[0]->IsSick())
			{
				Detail += TEXT("  Needs a tent");
			}
		}
		if (Units[0]->IsRouting())
		{
			Detail += TEXT("\nRouting. Rally near friends or a medical tent.");
		}
		if (Units[0]->IsHoldingPosition())
		{
			Detail += TEXT("    Holding ground");
		}
	}
	else if (Units.Num() > 1)
	{
		int32 LineCount = 0;
		int32 RoutingCount = 0;
		int32 SickCount = 0;
		float HealthSum = 0.f;
		float MaxSum = 0.f;
		float MoraleSum = 0.f;
		int32 Counted = 0;
		for (AUnitCharacter* Unit : Units)
		{
			if (!Unit)
			{
				continue;
			}
			HealthSum += Unit->GetHealth();
			MaxSum += Unit->GetMaxHealth();
			MoraleSum += Unit->GetMorale();
			++Counted;
			if (Unit->CanFormLine())
			{
				++LineCount;
			}
			if (Unit->IsRouting())
			{
				++RoutingCount;
			}
			if (Unit->IsSick() || Unit->GetSickness() >= 8.f)
			{
				++SickCount;
			}
		}
		Title = FString::Printf(TEXT("%d units selected"), Units.Num());
		HealthPct = MaxSum > 0.f ? HealthSum / MaxSum : 0.f;
		bShowHealth = true;
		Detail = FString::Printf(TEXT("Average morale %.0f"), Counted > 0 ? MoraleSum / Counted : 0.f);
		if (RoutingCount > 0)
		{
			Detail += FString::Printf(TEXT("    %d routing"), RoutingCount);
		}
		if (SickCount > 0)
		{
			Detail += FString::Printf(TEXT("    %d sick"), SickCount);
		}
		if (LineCount >= 2 && GS->UsesLineDoctrine(LocalFaction))
		{
			Detail += TEXT("\nUse the left command buttons. Drag to draw a line.");
		}
		else
		{
			Detail += TEXT("\nUse the left command buttons for orders.");
		}
	}
	else if (Building)
	{
		const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(Building->GetBuildingType());
		Title = Stats.DisplayName.ToString();
		if (!Building->IsComplete())
		{
			const float Progress = Building->GetConstructionProgress();
			const TCHAR* Stage = TEXT("Foundation");
			if (Progress >= 0.67f)
			{
				Stage = TEXT("Roof");
			}
			else if (Progress >= 0.34f)
			{
				Stage = TEXT("Frame");
			}
			Detail = FString::Printf(TEXT("%s  %.0f%%"), Stage, Progress * 100.f);
			Detail += FString::Printf(TEXT("\nWorkers  %d on site / %d assigned"), Building->CountPresentWorkers(), Building->CountAssignedWorkers());
			HealthPct = Progress;
			bShowHealth = true;
		}
		else
		{
			Detail = FString::Printf(TEXT("Health  %.0f / %.0f"), Building->GetHealth(), Building->GetMaxHealth());
			HealthPct = Building->GetMaxHealth() > 0.f ? Building->GetHealth() / Building->GetMaxHealth() : 0.f;
			bShowHealth = true;
			if (Building->GetTrainQueue().Num() > 0)
			{
				Detail += FString::Printf(TEXT("\nTraining %d    %.0f%%"), Building->GetTrainQueue().Num(), Building->GetTrainProgress() > 0.f ? FMath::Clamp(Building->GetTrainProgress() / FMath::Max(FHoldTheLineData::GetUnitStats(LocalFaction, Building->GetTrainQueue()[0]).TrainTime, 0.1f), 0.f, 1.f) * 100.f : 0.f);
			}
			if (Building->GetBuildingType() == EBuildingType::MedicalTent)
			{
				Detail += FString::Printf(TEXT("\nMedics %d / 2. Nearby troops recover here."), Building->CountAssignedMedics());
			}
			else if (Building->GetBuildingType() == EBuildingType::Graveyard)
			{
				Detail += FString::Printf(TEXT("\nWorkers %d. Send workers here to bury the fallen."), Building->CountAssignedWorkers());
			}
			else if (Building->GetBuildingType() == EBuildingType::Farm)
			{
				Detail += FString::Printf(TEXT("\nWorkers %d on site. Farms need workers present to produce food."), Building->CountPresentWorkers());
			}
			else if (Building->CanAssignWorkers())
			{
				Detail += FString::Printf(TEXT("\nWorkers %d assigned / %d on site"), Building->CountAssignedWorkers(), Building->CountPresentWorkers());
			}
			if (Building->CanSetRallyPoint())
			{
				Detail += TEXT("\nRight-click the ground to set a rally point.");
			}
		}
	}

	if (SelectionTitle)
	{
		SelectionTitle->SetText(FText::FromString(Title));
	}
	if (SelectionDetail)
	{
		SelectionDetail->SetText(FText::FromString(Detail));
	}
	if (HealthBar)
	{
		HealthBar->SetVisibility(bShowHealth ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		HealthBar->SetPercent(FMath::Clamp(HealthPct, 0.f, 1.f));
		const bool bConstructing = Building && !Building->IsComplete() && Units.Num() == 0 && !OwnerController->IsPlacingBuilding();
		HealthBar->SetFillColorAndOpacity(bConstructing
			? FLinearColor(0.74f, 0.60f, 0.30f, 1.f)
			: (HealthPct < 0.35f
				? FLinearColor(0.78f, 0.28f, 0.22f, 1.f)
				: FLinearColor(0.38f, 0.70f, 0.36f, 1.f)));
	}
	if (MoraleBar)
	{
		float MoralePct = 0.f;
		bool bShowMorale = false;
		if (Units.Num() == 1 && Units[0])
		{
			MoralePct = Units[0]->GetMorale() / 100.f;
			bShowMorale = true;
		}
		else if (Units.Num() > 1)
		{
			float Sum = 0.f;
			int32 Counted = 0;
			for (AUnitCharacter* Unit : Units)
			{
				if (!Unit)
				{
					continue;
				}
				Sum += Unit->GetMorale();
				++Counted;
			}
			MoralePct = Counted > 0 ? (Sum / Counted) / 100.f : 0.f;
			bShowMorale = Counted > 0;
		}
		MoraleBar->SetVisibility(bShowMorale ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		MoraleBar->SetPercent(FMath::Clamp(MoralePct, 0.f, 1.f));
		MoraleBar->SetFillColorAndOpacity(MoralePct < 0.30f
			? FLinearColor(0.78f, 0.28f, 0.22f, 1.f)
			: FLinearColor(0.74f, 0.60f, 0.30f, 1.f));
	}

	if (StatusText && StatusToast)
	{
		const FString Status = OwnerController->GetStatusMessage();
		const bool bShowStatus = !Status.IsEmpty();
		StatusToast->SetVisibility(bShowStatus ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		StatusText->SetText(FText::FromString(Status));
		if (UCanvasPanelSlot* ToastSlot = Cast<UCanvasPanelSlot>(StatusToast->Slot))
		{
			ToastSlot->SetOffsets(FMargin(0.f, -324.f, 0.f, 0.f));
		}
	}

	if (JoinCodeText)
	{
		const UHoldTheLineGameInstance* Session = GetWorld() ? Cast<UHoldTheLineGameInstance>(GetWorld()->GetGameInstance()) : nullptr;
		const bool bShowJoin = Session && Session->IsHosting() && !Session->HasRemotePlayer();
		JoinCodeText->SetVisibility(bShowJoin ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bShowJoin)
		{
			if (!Session->GetJoinCode().IsEmpty())
			{
				const FString Label = Session->IsLanSession() ? TEXT("LAN CODE") : TEXT("ROOM CODE");
				JoinCodeText->SetText(FText::FromString(FString::Printf(TEXT("%s  %s"), *Label, *Session->GetJoinCode())));
			}
			else
			{
				JoinCodeText->SetText(FText::FromString(TEXT("CREATING ROOM...")));
			}
		}
	}

	if (TreatyText)
	{
		const bool bShowTreaty = GS->IsTreatyActive();
		TreatyText->SetVisibility(bShowTreaty ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bShowTreaty)
		{
			const int32 Total = FMath::Max(0, FMath::CeilToInt(GS->GetTreatyRemaining()));
			TreatyText->SetText(FText::FromString(FString::Printf(TEXT("TREATY  %d:%02d  no attacks or captures"), Total / 60, Total % 60)));
		}
	}

	if (ResultText && ResultBanner)
	{
		const bool bContinentalWin = GS->GetMatchResult() == EMatchResult::ContinentalVictory;
		const bool bBritishWin = GS->GetMatchResult() == EMatchResult::BritishVictory;
		if (bContinentalWin || bBritishWin)
		{
			const bool bWon = (LocalFaction == EFaction::Continental && bContinentalWin) || (LocalFaction == EFaction::British && bBritishWin);
			ResultText->SetText(bWon
				? NSLOCTEXT("HoldTheLine", "Victory", "Victory")
				: NSLOCTEXT("HoldTheLine", "Defeat", "Defeat"));
			if (ResultSubtitle)
			{
				ResultSubtitle->SetText(bWon
					? NSLOCTEXT("HoldTheLine", "VictoryDetail", "The enemy headquarters has fallen.")
					: NSLOCTEXT("HoldTheLine", "DefeatDetail", "Your headquarters has fallen."));
			}
			ResultBanner->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			ResultBanner->SetVisibility(ESlateVisibility::Collapsed);
			bPlayedResultSound = false;
		}

		if ((bContinentalWin || bBritishWin) && !bPlayedResultSound)
		{
			const bool bWon = (LocalFaction == EFaction::Continental && bContinentalWin) || (LocalFaction == EFaction::British && bBritishWin);
			UHoldTheLineAudio::PlayCue2D(this, bWon ? EHoldTheLineSound::Victory : EHoldTheLineSound::Defeat);
			bPlayedResultSound = true;
		}
	}

	if (PauseBanner)
	{
		const bool bShowPause = OwnerController->IsMatchPaused() && !GS->IsMatchOver();
		PauseBanner->SetVisibility(bShowPause ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShowPause && !bPauseWasVisible)
		{
			UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::Pause);
			ShowPauseMain();
			RefreshPauseSettings();
		}
		if (!bShowPause)
		{
			bPauseSettingsOpen = false;
			bPauseFeedbackOpen = false;
		}
		bPauseWasVisible = bShowPause;
	}

	RefreshSquadButtons();
	RefreshCommandPad();
	RefreshCommandButtons();
}

void USkirmishHUD::RefreshSquadButtons()
{
	if (!OwnerController)
	{
		return;
	}

	for (int32 Index = 0; Index < SquadButtons.Num(); ++Index)
	{
		const int32 Count = OwnerController->GetSquadCount(Index);
		if (SquadLabels.IsValidIndex(Index) && SquadLabels[Index])
		{
			SquadLabels[Index]->SetText(FText::FromString(Count > 0
				? FString::Printf(TEXT("%d  %d"), Index, Count)
				: FString::FromInt(Index)));
			SquadLabels[Index]->SetColorAndOpacity(FSlateColor(Count > 0 ? HudCream : HudMute));
		}
	}
}

void USkirmishHUD::RefreshCommandButtons()
{
	if (!CommandRow || !OwnerController)
	{
		return;
	}

	const TArray<AUnitCharacter*>& Units = OwnerController->GetSelectedUnits();
	ABuildingActor* Building = OwnerController->GetSelectedBuilding();
	bool bHasWorker = false;
	for (AUnitCharacter* Unit : Units)
	{
		if (Unit && Unit->IsWorker())
		{
			bHasWorker = true;
			break;
		}
	}

	const FResourceWallet Wallet = GetWorld() && GetWorld()->GetGameState<AHoldTheLineGameState>()
		? GetWorld()->GetGameState<AHoldTheLineGameState>()->GetWallet(OwnerController->GetLocalFaction())
		: FResourceWallet();
	FString Signature = FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"),
		Units.Num(),
		bHasWorker ? 1 : 0,
		Building ? static_cast<int32>(Building->GetBuildingType()) : -1,
		Building && Building->IsComplete() ? 1 : 0,
		Building ? Building->GetTrainQueue().Num() : 0,
		Building ? Building->CountAssignedMedics() : 0,
		OwnerController->IsDemolishMode() ? 1 : 0,
		OwnerController->IsBuildMode() ? 1 : 0,
		OwnerController->IsPlacingBuilding() ? 1 : 0,
		Wallet.Timber,
		Wallet.Food,
		Wallet.Powder);
	if (Signature == LastCommandSignature)
	{
		return;
	}
	LastCommandSignature = Signature;
	CommandRow->ClearChildren();

	if (OwnerController->IsBuildMode())
	{
		AHoldTheLineGameState* GS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr;
		auto AddBuild = [&](EBuildingType Type, const FString& Label, UButton*& OutButton)
		{
			const FBuildingStats Stats = FHoldTheLineData::GetBuildingStats(Type);
			UButton* Button = MakeCommandButton(Label, FormatCost(Stats.Cost));
			if (GS && !GS->CanAfford(OwnerController->GetLocalFaction(), Stats.Cost))
			{
				Button->SetIsEnabled(false);
			}
			OutButton = Button;
		};
		UButton* FarmButton = nullptr;
		UButton* LumberButton = nullptr;
		UButton* PowderButton = nullptr;
		UButton* BarracksButton = nullptr;
		UButton* ArtilleryButton = nullptr;
		UButton* FortButton = nullptr;
		UButton* TentButton = nullptr;
		UButton* GraveButton = nullptr;
		AddBuild(EBuildingType::Farm, TEXT("Farm"), FarmButton);
		AddBuild(EBuildingType::LumberCamp, TEXT("Lumber Camp"), LumberButton);
		AddBuild(EBuildingType::PowderMill, TEXT("Powder Mill"), PowderButton);
		AddBuild(EBuildingType::Barracks, TEXT("Barracks"), BarracksButton);
		AddBuild(EBuildingType::ArtilleryPark, TEXT("Artillery Park"), ArtilleryButton);
		AddBuild(EBuildingType::Fort, TEXT("Fort"), FortButton);
		AddBuild(EBuildingType::MedicalTent, TEXT("Medical Tent"), TentButton);
		AddBuild(EBuildingType::Graveyard, TEXT("Graveyard"), GraveButton);
		if (FarmButton) FarmButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnBuildFarm);
		if (LumberButton) LumberButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnBuildLumberCamp);
		if (PowderButton) PowderButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnBuildPowderMill);
		if (BarracksButton) BarracksButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnBuildBarracks);
		if (ArtilleryButton) ArtilleryButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnBuildArtilleryPark);
		if (FortButton) FortButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnBuildFort);
		if (TentButton) TentButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnBuildMedicalTent);
		if (GraveButton) GraveButton->OnClicked.AddDynamic(this, &USkirmishHUD::OnBuildGraveyard);
	}

	if (Building && Building->IsComplete() && OwnerController && Building->GetFaction() == OwnerController->GetLocalFaction())
	{
		auto AddTrain = [&](EUnitType UnitType, const FString& Label)
		{
			if (!FHoldTheLineData::CanTrain(Building->GetBuildingType(), UnitType))
			{
				return;
			}
			const FUnitStats Stats = FHoldTheLineData::GetUnitStats(OwnerController->GetLocalFaction(), UnitType);
			FString Cost = FormatCost(Stats.TrainCost);
			const int32 SoldierCost = FHoldTheLineData::GetTrainSoldierCost(UnitType);
			if (SoldierCost > 0)
			{
				Cost += Cost.IsEmpty() ? FString() : TEXT("  ");
				Cost += FString::Printf(TEXT("%d soldier%s"), SoldierCost, SoldierCost == 1 ? TEXT("") : TEXT("s"));
			}
			UButton* Button = MakeCommandButton(Label, Cost);
			if (AHoldTheLineGameState* TrainGS = GetWorld() ? GetWorld()->GetGameState<AHoldTheLineGameState>() : nullptr)
			{
				if (!TrainGS->CanAfford(OwnerController->GetLocalFaction(), Stats.TrainCost)
					|| !TrainGS->CanAddSoldiers(OwnerController->GetLocalFaction(), SoldierCost)
					|| (UnitType == EUnitType::Medic && Building->CountAssignedMedics() >= 2)
					|| Building->GetTrainQueue().Num() >= 5)
				{
					Button->SetIsEnabled(false);
				}
			}
			if (UnitType == EUnitType::Worker) Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnTrainWorker);
			else if (UnitType == EUnitType::Line) Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnTrainLine);
			else if (UnitType == EUnitType::Specialist) Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnTrainSpecialist);
			else if (UnitType == EUnitType::Cavalry) Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnTrainCavalry);
			else if (UnitType == EUnitType::Artillery) Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnTrainArtillery);
			else if (UnitType == EUnitType::Medic) Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnTrainMedic);
			else if (UnitType == EUnitType::Drummer) Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnTrainDrummer);
			else if (UnitType == EUnitType::Trumpeter) Button->OnClicked.AddDynamic(this, &USkirmishHUD::OnTrainTrumpeter);
		};
		AddTrain(EUnitType::Worker, TEXT("Train Worker"));
		AddTrain(EUnitType::Line, TEXT("Train Regulars"));
		const FUnitStats SpecialistStats = FHoldTheLineData::GetUnitStats(OwnerController->GetLocalFaction(), EUnitType::Specialist);
		AddTrain(EUnitType::Specialist, FString::Printf(TEXT("Train %s"), *SpecialistStats.DisplayName.ToString()));
		AddTrain(EUnitType::Cavalry, TEXT("Train Dragoons"));
		AddTrain(EUnitType::Drummer, TEXT("Train Drummer"));
		AddTrain(EUnitType::Trumpeter, TEXT("Train Trumpeter"));
		AddTrain(EUnitType::Artillery, TEXT("Train Field Gun"));
		AddTrain(EUnitType::Medic, TEXT("Train Medic"));
	}

}

void USkirmishHUD::RefreshCommandPad()
{
	if (!CommandPad || !OwnerController)
	{
		return;
	}

	const FString Signature = OwnerController->IsDemolishMode() ? TEXT("1") : TEXT("0");
	if (Signature == LastPadSignature)
	{
		return;
	}
	LastPadSignature = Signature;
	CommandPad->ClearChildren();

	MakePadButton(TEXT("Attack"), TEXT("Move"))->OnClicked.AddDynamic(this, &USkirmishHUD::OnAttackMove);
	MakePadButton(TEXT("Stop"), TEXT("Halt"))->OnClicked.AddDynamic(this, &USkirmishHUD::OnStopOrders);
	MakePadButton(TEXT("Hold"), TEXT("Ground"))->OnClicked.AddDynamic(this, &USkirmishHUD::OnHoldPosition);
	MakePadButton(TEXT("Patrol"), TEXT("Route"))->OnClicked.AddDynamic(this, &USkirmishHUD::OnPatrol);
	MakePadButton(TEXT("Stance"), TEXT("Cycle"))->OnClicked.AddDynamic(this, &USkirmishHUD::OnCycleStance);
	MakePadButton(TEXT("Demolish"), OwnerController->IsDemolishMode() ? TEXT("Click building") : TEXT("Raze"))->OnClicked.AddDynamic(this, &USkirmishHUD::OnDemolish);
}

bool USkirmishHUD::IsPointerOverCommandUI() const
{
	if (TopBar && TopBar->IsHovered())
	{
		return true;
	}
	if (BottomBar && BottomBar->IsHovered())
	{
		return true;
	}
	if (PauseBanner && PauseBanner->GetVisibility() == ESlateVisibility::Visible && PauseBanner->IsHovered())
	{
		return true;
	}
	if (ResultBanner && ResultBanner->GetVisibility() == ESlateVisibility::Visible && ResultBanner->IsHovered())
	{
		return true;
	}
	return false;
}

void USkirmishHUD::PlayUIClick()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
}

void USkirmishHUD::ShowPauseMain()
{
	bPauseSettingsOpen = false;
	bPauseFeedbackOpen = false;
	if (PauseMainBox)
	{
		PauseMainBox->SetVisibility(ESlateVisibility::Visible);
	}
	if (PauseSettingsBox)
	{
		PauseSettingsBox->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (PauseFeedbackBox)
	{
		PauseFeedbackBox->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USkirmishHUD::ShowPauseSettings(bool bShow)
{
	if (!bShow)
	{
		ShowPauseMain();
		return;
	}
	bPauseSettingsOpen = true;
	bPauseFeedbackOpen = false;
	if (PauseMainBox)
	{
		PauseMainBox->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (PauseSettingsBox)
	{
		PauseSettingsBox->SetVisibility(ESlateVisibility::Visible);
	}
	if (PauseFeedbackBox)
	{
		PauseFeedbackBox->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void USkirmishHUD::ShowPauseFeedback(bool bShow)
{
	if (!bShow)
	{
		ShowPauseMain();
		return;
	}
	bPauseSettingsOpen = false;
	bPauseFeedbackOpen = true;
	if (PauseMainBox)
	{
		PauseMainBox->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (PauseSettingsBox)
	{
		PauseSettingsBox->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (PauseFeedbackBox)
	{
		PauseFeedbackBox->SetVisibility(ESlateVisibility::Visible);
	}
	if (FeedbackStatusText)
	{
		FeedbackStatusText->SetText(FText::GetEmpty());
	}
}

void USkirmishHUD::RefreshPauseSettings()
{
	const UHoldTheLineGameInstance* Session = GetWorld() ? Cast<UHoldTheLineGameInstance>(GetWorld()->GetGameInstance()) : nullptr;
	if (!Session)
	{
		return;
	}

	auto ApplySlider = [](USlider* Slider, UTextBlock* ValueText, float Value)
	{
		if (Slider)
		{
			Slider->SetValue(Value);
		}
		if (ValueText)
		{
			ValueText->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.f))));
		}
	};

	ApplySlider(MasterVolumeSlider, MasterVolumeValue, Session->GetMasterVolume());
	ApplySlider(EffectsVolumeSlider, EffectsVolumeValue, Session->GetEffectsVolume());
	ApplySlider(UIVolumeSlider, UIVolumeValue, Session->GetUIVolume());
}

void USkirmishHUD::RequestBuild(EBuildingType BuildingType)
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->BeginBuildPlacement(BuildingType);
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::RequestTrain(EUnitType UnitType)
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->TrainFromSelectedBuilding(UnitType);
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::OnBuildFarm() { RequestBuild(EBuildingType::Farm); }
void USkirmishHUD::OnBuildLumberCamp() { RequestBuild(EBuildingType::LumberCamp); }
void USkirmishHUD::OnBuildPowderMill() { RequestBuild(EBuildingType::PowderMill); }
void USkirmishHUD::OnBuildBarracks() { RequestBuild(EBuildingType::Barracks); }
void USkirmishHUD::OnBuildArtilleryPark() { RequestBuild(EBuildingType::ArtilleryPark); }
void USkirmishHUD::OnBuildTrench() { RequestBuild(EBuildingType::Trench); }
void USkirmishHUD::OnBuildFort() { RequestBuild(EBuildingType::Fort); }
void USkirmishHUD::OnBuildMedicalTent() { RequestBuild(EBuildingType::MedicalTent); }
void USkirmishHUD::OnBuildGraveyard() { RequestBuild(EBuildingType::Graveyard); }
void USkirmishHUD::OnTrainWorker() { RequestTrain(EUnitType::Worker); }
void USkirmishHUD::OnTrainLine() { RequestTrain(EUnitType::Line); }
void USkirmishHUD::OnTrainSpecialist() { RequestTrain(EUnitType::Specialist); }
void USkirmishHUD::OnTrainCavalry() { RequestTrain(EUnitType::Cavalry); }
void USkirmishHUD::OnTrainArtillery() { RequestTrain(EUnitType::Artillery); }
void USkirmishHUD::OnTrainMedic() { RequestTrain(EUnitType::Medic); }
void USkirmishHUD::OnTrainDrummer() { RequestTrain(EUnitType::Drummer); }
void USkirmishHUD::OnTrainTrumpeter() { RequestTrain(EUnitType::Trumpeter); }
void USkirmishHUD::OnStopOrders()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->StopSelectedUnits();
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::OnAttackMove()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->BeginAttackMove();
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::OnHoldPosition()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->HoldSelectedUnits();
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::OnPatrol()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->BeginPatrol();
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::OnCycleStance()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->CycleSelectedStance();
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::OnDemolish()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->DemolishSelectedBuilding();
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::OnPauseResume()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->ResumeMatch();
		OwnerController->RestoreGameInput();
	}
}

void USkirmishHUD::OnPauseReturnToMenu()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->ReturnToMenuFromMatch();
	}
}

void USkirmishHUD::OnPauseSettings()
{
	PlayUIClick();
	RefreshPauseSettings();
	ShowPauseSettings(true);
}

void USkirmishHUD::OnPauseSettingsBack()
{
	PlayUIClick();
	ShowPauseSettings(false);
}

void USkirmishHUD::OnPauseFeedback()
{
	PlayUIClick();
	ShowPauseFeedback(true);
}

void USkirmishHUD::OnPauseFeedbackBack()
{
	PlayUIClick();
	ShowPauseFeedback(false);
}

bool USkirmishHUD::SaveTesterFeedback(const FString& FeedbackText, FString& OutPath) const
{
	const FString Directory = FPaths::ProjectSavedDir() / TEXT("Feedback");
	IFileManager::Get().MakeDirectory(*Directory, true);

	const FDateTime Now = FDateTime::Now();
	const FString Stamp = Now.ToString(TEXT("%Y%m%d_%H%M%S"));
	OutPath = Directory / FString::Printf(TEXT("Feedback_%s.txt"), *Stamp);

	FString MapName = TEXT("Unknown");
	FString ModeName = TEXT("Unknown");
	if (const UWorld* World = GetWorld())
	{
		MapName = World->GetMapName();
		MapName.RemoveFromStart(World->StreamingLevelsPrefix);
		if (const AHoldTheLineGameState* GS = World->GetGameState<AHoldTheLineGameState>())
		{
			ModeName = GS->MatchMode == EMatchMode::Multiplayer ? TEXT("Multiplayer") : TEXT("Skirmish");
		}
		else if (const UHoldTheLineGameInstance* Session = Cast<UHoldTheLineGameInstance>(World->GetGameInstance()))
		{
			ModeName = Session->GetMatchMode() == EMatchMode::Multiplayer ? TEXT("Multiplayer") : TEXT("Skirmish");
		}
	}

	const FString Body = FString::Printf(
		TEXT("Hold the Line tester feedback\nTimestamp: %s\nMap: %s\nMatch mode: %s\n---\n%s\n"),
		*Now.ToString(),
		*MapName,
		*ModeName,
		*FeedbackText);

	if (!FFileHelper::SaveStringToFile(Body, *OutPath))
	{
		return false;
	}

	const FString FeedbackLogPath = Directory / TEXT("feedback_log.txt");
	FFileHelper::SaveStringToFile(Body + TEXT("\n"), *FeedbackLogPath, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append);
	return true;
}

void USkirmishHUD::OnPauseFeedbackSend()
{
	PlayUIClick();
	if (!FeedbackBox)
	{
		return;
	}

	FString Note = FeedbackBox->GetText().ToString();
	Note.TrimStartAndEndInline();
	if (Note.IsEmpty())
	{
		if (FeedbackStatusText)
		{
			FeedbackStatusText->SetText(FText::FromString(TEXT("Write a note before sending.")));
		}
		return;
	}

	FString SavedPath;
	if (SaveTesterFeedback(Note, SavedPath))
	{
		FeedbackBox->SetText(FText::GetEmpty());
		if (FeedbackStatusText)
		{
			FeedbackStatusText->SetText(FText::FromString(TEXT("Saved locally under Saved/Feedback.")));
		}
	}
	else if (FeedbackStatusText)
	{
		FeedbackStatusText->SetText(FText::FromString(TEXT("Could not save feedback.")));
	}
}

void USkirmishHUD::OnMasterVolumeChanged(float Value)
{
	if (UHoldTheLineGameInstance* Session = GetWorld() ? Cast<UHoldTheLineGameInstance>(GetWorld()->GetGameInstance()) : nullptr)
	{
		Session->SetMasterVolume(Value);
	}
	if (MasterVolumeValue)
	{
		MasterVolumeValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.f))));
	}
}

void USkirmishHUD::OnEffectsVolumeChanged(float Value)
{
	if (UHoldTheLineGameInstance* Session = GetWorld() ? Cast<UHoldTheLineGameInstance>(GetWorld()->GetGameInstance()) : nullptr)
	{
		Session->SetEffectsVolume(Value);
	}
	if (EffectsVolumeValue)
	{
		EffectsVolumeValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.f))));
	}
}

void USkirmishHUD::OnUIVolumeChanged(float Value)
{
	if (UHoldTheLineGameInstance* Session = GetWorld() ? Cast<UHoldTheLineGameInstance>(GetWorld()->GetGameInstance()) : nullptr)
	{
		Session->SetUIVolume(Value);
	}
	if (UIVolumeValue)
	{
		UIVolumeValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.f))));
	}
}

void USkirmishHUD::OnResultReturnToMenu()
{
	PlayUIClick();
	if (OwnerController)
	{
		OwnerController->ReturnToMenuFromMatch();
	}
}

void USkirmishHUD::OnSquadClicked()
{
	if (!OwnerController)
	{
		return;
	}

	for (int32 Index = 0; Index < SquadButtons.Num(); ++Index)
	{
		if (SquadButtons[Index] && SquadButtons[Index]->IsHovered())
		{
			PlayUIClick();
			OwnerController->SelectSquad(Index);
			OwnerController->RestoreGameInput();
			return;
		}
	}
}
