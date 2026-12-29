#include "MainMenuWidget.h"
#include "HoldTheLineGameInstance.h"
#include "HoldTheLineBindings.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Components/Slider.h"
#include "HoldTheLineAudio.h"

namespace
{
	const FLinearColor Ink(0.05f, 0.06f, 0.08f, 0.96f);
	const FLinearColor Panel(0.09f, 0.10f, 0.13f, 0.96f);
	const FLinearColor Brass(0.74f, 0.60f, 0.30f, 1.f);
	const FLinearColor Cream(0.93f, 0.89f, 0.78f, 1.f);
	const FLinearColor Mute(0.68f, 0.66f, 0.58f, 1.f);

	void StyleMenuButton(UButton* Button)
	{
		FButtonStyle Style = Button->GetStyle();
		Style.Normal.TintColor = FSlateColor(FLinearColor(0.14f, 0.16f, 0.20f, 1.f));
		Style.Hovered.TintColor = FSlateColor(FLinearColor(0.22f, 0.26f, 0.34f, 1.f));
		Style.Pressed.TintColor = FSlateColor(FLinearColor(0.16f, 0.28f, 0.46f, 1.f));
		Style.NormalPadding = FMargin(16.f, 10.f);
		Style.PressedPadding = FMargin(16.f, 11.f, 16.f, 9.f);
		Button->SetStyle(Style);
	}

	void StyleIconButton(UButton* Button)
	{
		FButtonStyle Style = Button->GetStyle();
		Style.Normal.DrawAs = ESlateBrushDrawType::NoDrawType;
		Style.Hovered.DrawAs = ESlateBrushDrawType::NoDrawType;
		Style.Pressed.DrawAs = ESlateBrushDrawType::NoDrawType;
		Style.Disabled.DrawAs = ESlateBrushDrawType::NoDrawType;
		Style.Normal.TintColor = FSlateColor(FLinearColor(1.f, 1.f, 1.f, 1.f));
		Style.Hovered.TintColor = FSlateColor(FLinearColor(1.f, 0.92f, 0.62f, 1.f));
		Style.Pressed.TintColor = FSlateColor(FLinearColor(0.86f, 0.74f, 0.38f, 1.f));
		Style.NormalPadding = FMargin(0.f);
		Style.PressedPadding = FMargin(0.f);
		Button->SetStyle(Style);
		Button->SetBackgroundColor(FLinearColor(1.f, 1.f, 1.f, 0.f));
	}
}

void UMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	BuildLayout();
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		SelectedDifficulty = Session->GetDifficulty();
		if (TreatyTimeSlider)
		{
			TreatyTimeSlider->SetValue(Session->GetTreatyTimeSeconds() / 600.f);
		}
	}
	RefreshSkirmishLabels();
	RefreshTreatyLabel();
	RefreshBindLabels();
	ShowPage(HomePage);
}

UHoldTheLineGameInstance* UMainMenuWidget::GetSession() const
{
	return GetWorld() ? Cast<UHoldTheLineGameInstance>(GetWorld()->GetGameInstance()) : nullptr;
}

UTextBlock* UMainMenuWidget::MakeLabel(const FString& Text, int32 Size, const FLinearColor& Color, bool bBold)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Label->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
	Label->SetColorAndOpacity(FSlateColor(Color));
	Label->SetText(FText::FromString(Text));
	return Label;
}

UTexture2D* UMainMenuWidget::LoadMenuTexture(const FString& FileName)
{
	const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("HoldTheLine/UI") / FileName);
	if (UTexture2D* Texture = FImageUtils::ImportFileAsTexture2D(Path))
	{
		MenuTextures.Add(Texture);
		return Texture;
	}
	return nullptr;
}

UButton* UMainMenuWidget::MakeIconButton(const FString& Label, UTexture2D* Icon, float IconSize)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	StyleIconButton(Button);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UImage* Image = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (Icon)
	{
		Image->SetBrushFromTexture(Icon, true);
		FSlateBrush Brush = Image->GetBrush();
		Brush.ImageSize = FVector2D(IconSize, IconSize);
		Image->SetBrush(Brush);
	}
	Image->SetDesiredSizeOverride(FVector2D(IconSize, IconSize));
	USizeBox* IconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	IconBox->SetWidthOverride(IconSize);
	IconBox->SetHeightOverride(IconSize);
	IconBox->AddChild(Image);
	UVerticalBoxSlot* ImageSlot = Column->AddChildToVerticalBox(IconBox);
	ImageSlot->SetHorizontalAlignment(HAlign_Center);

	UTextBlock* Text = MakeLabel(Label, 13, Brass, true);
	Text->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* TextSlot = Column->AddChildToVerticalBox(Text);
	TextSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 0.f));
	TextSlot->SetHorizontalAlignment(HAlign_Center);

	Button->AddChild(Column);
	return Button;
}

UButton* UMainMenuWidget::MakeMenuButton(const FString& Label, UVerticalBox* Parent)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	StyleMenuButton(Button);
	UTextBlock* Text = MakeLabel(Label, 16, Cream, true);
	Text->SetJustification(ETextJustify::Center);
	Button->AddChild(Text);
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(360.f);
	Size->SetHeightOverride(48.f);
	Size->AddChild(Button);
	UVerticalBoxSlot* MenuSlot = Parent->AddChildToVerticalBox(Size);
	MenuSlot->SetPadding(FMargin(0.f, 6.f));
	MenuSlot->SetHorizontalAlignment(HAlign_Center);
	return Button;
}

void UMainMenuWidget::BuildLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	UImage* Background = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("MenuBackground"));
	if (UTexture2D* Cover = LoadMenuTexture(TEXT("MenuCover.jpg")))
	{
		Background->SetBrushFromTexture(Cover, false);
	}
	else
	{
		Background->SetColorAndOpacity(Ink);
	}
	UCanvasPanelSlot* BackgroundSlot = RootCanvas->AddChildToCanvas(Background);
	BackgroundSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BackgroundSlot->SetOffsets(FMargin(0.f));

	HomeOverlay = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HomeOverlay"));
	UCanvasPanelSlot* HomeSlot = RootCanvas->AddChildToCanvas(HomeOverlay);
	HomeSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	HomeSlot->SetOffsets(FMargin(0.f));

	UHorizontalBox* ModeRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ModeRow"));
	auto AddModeButton = [&](const FString& Label, UTexture2D* Icon, FName Handler)
	{
		UButton* Button = MakeIconButton(Label, Icon, 92.f);
		if (Handler == TEXT("Campaign")) Button->OnClicked.AddDynamic(this, &UMainMenuWidget::OnCampaign);
		else if (Handler == TEXT("Skirmish")) Button->OnClicked.AddDynamic(this, &UMainMenuWidget::OnSkirmish);
		else if (Handler == TEXT("Multiplayer")) Button->OnClicked.AddDynamic(this, &UMainMenuWidget::OnMultiplayer);
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(150.f);
		Size->SetHeightOverride(132.f);
		Size->AddChild(Button);
		UHorizontalBoxSlot* ModeSlot = ModeRow->AddChildToHorizontalBox(Size);
		ModeSlot->SetPadding(FMargin(18.f, 0.f));
		ModeSlot->SetVerticalAlignment(VAlign_Bottom);
	};
	AddModeButton(TEXT("CAMPAIGN"), LoadMenuTexture(TEXT("IconCampaign.png")), TEXT("Campaign"));
	AddModeButton(TEXT("SKIRMISH"), LoadMenuTexture(TEXT("IconSkirmish.png")), TEXT("Skirmish"));
	AddModeButton(TEXT("MULTIPLAYER"), LoadMenuTexture(TEXT("IconMultiplayer.png")), TEXT("Multiplayer"));
	UCanvasPanelSlot* ModeCanvasSlot = HomeOverlay->AddChildToCanvas(ModeRow);
	ModeCanvasSlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
	ModeCanvasSlot->SetAlignment(FVector2D(0.5f, 1.f));
	ModeCanvasSlot->SetAutoSize(false);
	ModeCanvasSlot->SetSize(FVector2D(560.f, 140.f));
	ModeCanvasSlot->SetPosition(FVector2D(0.f, -24.f));

	UButton* SettingsButton = MakeIconButton(TEXT("SETTINGS"), LoadMenuTexture(TEXT("IconSettings.png")), 72.f);
	SettingsButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnSettings);
	USizeBox* SettingsSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SettingsSize->SetWidthOverride(120.f);
	SettingsSize->SetHeightOverride(112.f);
	SettingsSize->AddChild(SettingsButton);
	UCanvasPanelSlot* SettingsSlot = HomeOverlay->AddChildToCanvas(SettingsSize);
	SettingsSlot->SetAnchors(FAnchors(1.f, 1.f, 1.f, 1.f));
	SettingsSlot->SetAlignment(FVector2D(1.f, 1.f));
	SettingsSlot->SetAutoSize(false);
	SettingsSlot->SetSize(FVector2D(120.f, 112.f));
	SettingsSlot->SetPosition(FVector2D(-24.f, -24.f));

	UButton* ExitButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ExitButton"));
	StyleMenuButton(ExitButton);
	UTextBlock* ExitLabel = MakeLabel(TEXT("EXIT"), 12, Cream, true);
	ExitLabel->SetJustification(ETextJustify::Center);
	ExitButton->AddChild(ExitLabel);
	ExitButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnExit);
	UCanvasPanelSlot* ExitSlot = HomeOverlay->AddChildToCanvas(ExitButton);
	ExitSlot->SetAnchors(FAnchors(1.f, 0.f, 1.f, 0.f));
	ExitSlot->SetAlignment(FVector2D(1.f, 0.f));
	ExitSlot->SetAutoSize(true);
	ExitSlot->SetPosition(FVector2D(-24.f, 18.f));

	UpdateButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("UpdateButton"));
	StyleMenuButton(UpdateButton);
	UTextBlock* UpdateLabel = MakeLabel(TEXT("UPDATE"), 12, Cream, true);
	UpdateLabel->SetJustification(ETextJustify::Center);
	UpdateButton->AddChild(UpdateLabel);
	UpdateButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnUpdate);
	UCanvasPanelSlot* UpdateSlot = HomeOverlay->AddChildToCanvas(UpdateButton);
	UpdateSlot->SetAnchors(FAnchors(0.f, 1.f, 0.f, 1.f));
	UpdateSlot->SetAlignment(FVector2D(0.f, 1.f));
	UpdateSlot->SetAutoSize(true);
	UpdateSlot->SetPosition(FVector2D(24.f, -24.f));

	UpdateStatusText = MakeLabel(TEXT(""), 12, Brass, false);
	UpdateStatusText->SetJustification(ETextJustify::Left);
	UCanvasPanelSlot* UpdateStatusSlot = HomeOverlay->AddChildToCanvas(UpdateStatusText);
	UpdateStatusSlot->SetAnchors(FAnchors(0.f, 1.f, 0.f, 1.f));
	UpdateStatusSlot->SetAlignment(FVector2D(0.f, 1.f));
	UpdateStatusSlot->SetAutoSize(true);
	UpdateStatusSlot->SetPosition(FVector2D(24.f, -64.f));

	HomePage = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HomePage"));

	SubPagePanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SubPagePanel"));
	SubPagePanel->SetBrushColor(Panel);
	SubPagePanel->SetPadding(FMargin(36.f, 28.f));
	UCanvasPanelSlot* SubSlot = RootCanvas->AddChildToCanvas(SubPagePanel);
	SubSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	SubSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	SubSlot->SetAutoSize(true);

	UVerticalBox* RootColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootColumn"));
	SubPagePanel->AddChild(RootColumn);

	UTextBlock* Title = MakeLabel(TEXT("HOLD THE LINE"), 28, Cream, true);
	Title->SetJustification(ETextJustify::Center);
	RootColumn->AddChildToVerticalBox(Title);
	UTextBlock* Subtitle = MakeLabel(TEXT("American Revolution"), 13, Brass, false);
	Subtitle->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* TitleSubSlot = RootColumn->AddChildToVerticalBox(Subtitle);
	TitleSubSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 18.f));

	auto MakePage = [&](const FName& Name) -> UVerticalBox*
	{
		UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), Name);
		UVerticalBoxSlot* PageSlot = RootColumn->AddChildToVerticalBox(Page);
		PageSlot->SetHorizontalAlignment(HAlign_Center);
		return Page;
	};

	SkirmishPage = MakePage(TEXT("SkirmishPage"));
	SkirmishPage->AddChildToVerticalBox(MakeLabel(TEXT("SKIRMISH"), 22, Brass, true));
	SkirmishPage->AddChildToVerticalBox(MakeLabel(TEXT("Single player"), 13, Mute, false));
	MapValueText = MakeLabel(TEXT("Map: Lexington Road"), 15, Cream, false);
	SkirmishPage->AddChildToVerticalBox(MapValueText);
	DifficultyValueText = MakeLabel(TEXT("AI Difficulty: Medium"), 15, Cream, false);
	SkirmishPage->AddChildToVerticalBox(DifficultyValueText);
	MakeMenuButton(TEXT("Change Difficulty"), SkirmishPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnCycleDifficulty);
	MakeMenuButton(TEXT("Play"), SkirmishPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnPlaySkirmish);
	MakeMenuButton(TEXT("Back"), SkirmishPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnBack);

	MultiplayerPage = MakePage(TEXT("MultiplayerPage"));
	MultiplayerPage->AddChildToVerticalBox(MakeLabel(TEXT("MULTIPLAYER"), 22, Brass, true));
	MultiplayerPage->AddChildToVerticalBox(MakeLabel(TEXT("Internet 1v1. Host a match, then share the room code."), 13, Mute, false));
	MultiplayerPage->AddChildToVerticalBox(MakeLabel(TEXT("Works across different networks. Same-WiFi LAN join is still available."), 12, Mute, false));
	MultiplayerPage->AddChildToVerticalBox(MakeLabel(TEXT("Optional treaty: no attacking or town capturing until it ends."), 12, Mute, false));
	{
		UHorizontalBox* TreatyRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TreatyRow"));
		UTextBlock* TreatyLabel = MakeLabel(TEXT("Treaty time"), 13, Cream, true);
		UHorizontalBoxSlot* TreatyLabelSlot = TreatyRow->AddChildToHorizontalBox(TreatyLabel);
		TreatyLabelSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
		TreatyLabelSlot->SetVerticalAlignment(VAlign_Center);

		TreatyTimeSlider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("TreatyTimeSlider"));
		TreatyTimeSlider->SetMinValue(0.f);
		TreatyTimeSlider->SetMaxValue(1.f);
		TreatyTimeSlider->SetValue(0.f);
		TreatyTimeSlider->SetSliderBarColor(FLinearColor(0.22f, 0.24f, 0.28f, 1.f));
		TreatyTimeSlider->SetSliderHandleColor(FLinearColor(0.74f, 0.60f, 0.30f, 1.f));
		TreatyTimeSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnTreatyTimeChanged);
		USizeBox* TreatySliderSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		TreatySliderSize->SetWidthOverride(220.f);
		TreatySliderSize->SetHeightOverride(22.f);
		TreatySliderSize->AddChild(TreatyTimeSlider);
		UHorizontalBoxSlot* TreatySliderSlot = TreatyRow->AddChildToHorizontalBox(TreatySliderSize);
		TreatySliderSlot->SetVerticalAlignment(VAlign_Center);

		TreatyTimeValue = MakeLabel(TEXT("Off"), 12, Brass, false);
		UHorizontalBoxSlot* TreatyValueSlot = TreatyRow->AddChildToHorizontalBox(TreatyTimeValue);
		TreatyValueSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
		TreatyValueSlot->SetVerticalAlignment(VAlign_Center);

		UVerticalBoxSlot* TreatyRowSlot = MultiplayerPage->AddChildToVerticalBox(TreatyRow);
		TreatyRowSlot->SetPadding(FMargin(0.f, 10.f, 0.f, 8.f));
		TreatyRowSlot->SetHorizontalAlignment(HAlign_Center);
	}
	MakeMenuButton(TEXT("Host Game"), MultiplayerPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnHost);
	MakeMenuButton(TEXT("Host Same WiFi"), MultiplayerPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnHostLan);
	HostCodeText = MakeLabel(TEXT("Room code appears after hosting."), 14, Cream, false);
	HostCodeText->SetJustification(ETextJustify::Center);
	MultiplayerPage->AddChildToVerticalBox(HostCodeText);
	JoinCodeBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("JoinCodeBox"));
	JoinCodeBox->SetHintText(FText::FromString(TEXT("Enter room code")));
	USizeBox* JoinSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	JoinSize->SetWidthOverride(360.f);
	JoinSize->SetHeightOverride(40.f);
	JoinSize->AddChild(JoinCodeBox);
	UVerticalBoxSlot* JoinSlot = MultiplayerPage->AddChildToVerticalBox(JoinSize);
	JoinSlot->SetPadding(FMargin(0.f, 10.f));
	JoinSlot->SetHorizontalAlignment(HAlign_Center);
	MakeMenuButton(TEXT("Join Game"), MultiplayerPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnJoin);
	MultiplayerStatusText = MakeLabel(TEXT(""), 13, Brass, false);
	MultiplayerStatusText->SetJustification(ETextJustify::Center);
	MultiplayerPage->AddChildToVerticalBox(MultiplayerStatusText);
	MakeMenuButton(TEXT("Back"), MultiplayerPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnBack);

	SettingsPage = MakePage(TEXT("SettingsPage"));
	SettingsPage->AddChildToVerticalBox(MakeLabel(TEXT("SETTINGS"), 22, Brass, true));
	SettingsPage->AddChildToVerticalBox(MakeLabel(TEXT("Volume"), 14, Cream, true));
	MasterVolumeSlider = MakeVolumeSlider(TEXT("Master"), MasterVolumeValue);
	MasterVolumeSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnMasterVolumeChanged);
	EffectsVolumeSlider = MakeVolumeSlider(TEXT("Effects"), EffectsVolumeValue);
	EffectsVolumeSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnEffectsVolumeChanged);
	UIVolumeSlider = MakeVolumeSlider(TEXT("UI"), UIVolumeValue);
	UIVolumeSlider->OnValueChanged.AddDynamic(this, &UMainMenuWidget::OnUIVolumeChanged);
	SettingsPage->AddChildToVerticalBox(MakeLabel(TEXT("Click a control, then press the new key."), 13, Mute, false));
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("BindScroll"));
	USizeBox* ScrollSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ScrollSize->SetWidthOverride(520.f);
	ScrollSize->SetHeightOverride(360.f);
	ScrollSize->AddChild(Scroll);
	SettingsPage->AddChildToVerticalBox(ScrollSize);
	BindList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BindList"));
	Scroll->AddChild(BindList);
	BindValueTexts.Reset();
	for (uint8 Index = 0; Index < static_cast<uint8>(EBindAction::Count); ++Index)
	{
		const EBindAction Action = static_cast<EBindAction>(Index);
		UButton* Row = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		StyleMenuButton(Row);
		UTextBlock* Value = MakeLabel(TEXT(""), 13, Cream, false);
		Value->SetJustification(ETextJustify::Center);
		Row->AddChild(Value);
		Row->OnClicked.AddDynamic(this, &UMainMenuWidget::OnBindClicked);
		BindList->AddChildToVerticalBox(Row);
		BindValueTexts.Add(Value);
	}
	MakeMenuButton(TEXT("Reset Defaults"), SettingsPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnResetBinds);
	MakeMenuButton(TEXT("Back"), SettingsPage)->OnClicked.AddDynamic(this, &UMainMenuWidget::OnBack);
}

void UMainMenuWidget::ShowPage(UVerticalBox* Page)
{
	const bool bHome = Page == HomePage;
	if (HomeOverlay) HomeOverlay->SetVisibility(bHome ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (SubPagePanel) SubPagePanel->SetVisibility(bHome ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	if (SkirmishPage) SkirmishPage->SetVisibility(Page == SkirmishPage ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (MultiplayerPage) MultiplayerPage->SetVisibility(Page == MultiplayerPage ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (SettingsPage) SettingsPage->SetVisibility(Page == SettingsPage ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	bWaitingForBind = false;
}

void UMainMenuWidget::RefreshSkirmishLabels()
{
	if (MapValueText)
	{
		MapValueText->SetText(FText::FromString(TEXT("Map: Lexington Road")));
	}
	if (DifficultyValueText)
	{
		const TCHAR* Name = TEXT("Medium");
		if (SelectedDifficulty == EAIDifficulty::Easy) Name = TEXT("Easy");
		if (SelectedDifficulty == EAIDifficulty::Hard) Name = TEXT("Hard");
		DifficultyValueText->SetText(FText::FromString(FString::Printf(TEXT("AI Difficulty: %s"), Name)));
	}
}

void UMainMenuWidget::RefreshBindLabels()
{
	UHoldTheLineGameInstance* Session = GetSession();
	for (uint8 Index = 0; Index < static_cast<uint8>(EBindAction::Count); ++Index)
	{
		if (!BindValueTexts.IsValidIndex(Index) || !BindValueTexts[Index])
		{
			continue;
		}
		const EBindAction Action = static_cast<EBindAction>(Index);
		const FKey Key = Session ? Session->GetBoundKey(Action) : FHoldTheLineBindings::GetDefaultKey(Action);
		const bool bWaiting = bWaitingForBind && PendingBindAction == Action;
		const FString KeyText = bWaiting ? TEXT("Press a key...") : Key.GetDisplayName().ToString();
		BindValueTexts[Index]->SetText(FText::FromString(FString::Printf(TEXT("%s    %s"), *FHoldTheLineBindings::GetActionLabel(Action), *KeyText)));
	}
}

void UMainMenuWidget::BeginBind(EBindAction Action)
{
	PendingBindAction = Action;
	bWaitingForBind = true;
	RefreshBindLabels();
	SetKeyboardFocus();
}

void UMainMenuWidget::ApplyBind(const FKey& Key)
{
	if (!bWaitingForBind || !Key.IsValid() || Key == EKeys::Escape)
	{
		bWaitingForBind = false;
		RefreshBindLabels();
		return;
	}
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->SetBoundKey(PendingBindAction, Key);
	}
	bWaitingForBind = false;
	RefreshBindLabels();
}

FReply UMainMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (bWaitingForBind)
	{
		ApplyBind(InKeyEvent.GetKey());
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UMainMenuWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bWaitingForBind)
	{
		ApplyBind(InMouseEvent.GetEffectingButton());
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

USlider* UMainMenuWidget::MakeVolumeSlider(const FString& Name, TObjectPtr<UTextBlock>& OutValue)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* Label = MakeLabel(Name, 13, Cream, true);
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label);
	LabelSlot->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
	LabelSlot->SetVerticalAlignment(VAlign_Center);

	USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	Slider->SetMinValue(0.f);
	Slider->SetMaxValue(1.f);
	Slider->SetValue(0.8f);
	Slider->SetSliderBarColor(FLinearColor(0.22f, 0.24f, 0.28f, 1.f));
	Slider->SetSliderHandleColor(FLinearColor(0.74f, 0.60f, 0.30f, 1.f));
	USizeBox* SliderSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SliderSize->SetWidthOverride(220.f);
	SliderSize->SetHeightOverride(22.f);
	SliderSize->AddChild(Slider);
	UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(SliderSize);
	SliderSlot->SetVerticalAlignment(VAlign_Center);

	OutValue = MakeLabel(TEXT("80%"), 12, Brass, false);
	UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(OutValue);
	ValueSlot->SetPadding(FMargin(10.f, 0.f, 0.f, 0.f));
	ValueSlot->SetVerticalAlignment(VAlign_Center);
	SettingsPage->AddChildToVerticalBox(Row);
	return Slider;
}

void UMainMenuWidget::RefreshVolumeLabels()
{
	UHoldTheLineGameInstance* Session = GetSession();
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

void UMainMenuWidget::OnCampaign() { UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick); }
void UMainMenuWidget::OnSkirmish() { UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick); ShowPage(SkirmishPage); }
void UMainMenuWidget::OnMultiplayer()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		if (TreatyTimeSlider)
		{
			TreatyTimeSlider->SetValue(Session->GetTreatyTimeSeconds() / 600.f);
		}
	}
	RefreshTreatyLabel();
	ShowPage(MultiplayerPage);
}
void UMainMenuWidget::OnSettings() { UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick); RefreshBindLabels(); RefreshVolumeLabels(); ShowPage(SettingsPage); }
void UMainMenuWidget::OnBack() { UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick); ShowPage(HomePage); }

void UMainMenuWidget::OnExit()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->QuitGame();
	}
}

void UMainMenuWidget::OnUpdate()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->StartGameUpdate();
		if (UpdateStatusText)
		{
			UpdateStatusText->SetText(FText::FromString(Session->GetUpdateStatus()));
		}
	}
}

void UMainMenuWidget::OnCycleDifficulty()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	SelectedDifficulty = static_cast<EAIDifficulty>((static_cast<uint8>(SelectedDifficulty) + 1) % 3);
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->SetDifficulty(SelectedDifficulty);
	}
	RefreshSkirmishLabels();
}

void UMainMenuWidget::OnPlaySkirmish()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->SetDifficulty(SelectedDifficulty);
		Session->StartSkirmish();
	}
}

void UMainMenuWidget::OnMasterVolumeChanged(float Value)
{
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->SetMasterVolume(Value);
	}
	if (MasterVolumeValue)
	{
		MasterVolumeValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.f))));
	}
}

void UMainMenuWidget::OnEffectsVolumeChanged(float Value)
{
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->SetEffectsVolume(Value);
	}
	if (EffectsVolumeValue)
	{
		EffectsVolumeValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.f))));
	}
}

void UMainMenuWidget::OnUIVolumeChanged(float Value)
{
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->SetUIVolume(Value);
	}
	if (UIVolumeValue)
	{
		UIVolumeValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value * 100.f))));
	}
}

void UMainMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (UHoldTheLineGameInstance* MusicSession = GetSession())
	{
		if (UHoldTheLineAudio* Audio = MusicSession->GetAudio())
		{
			Audio->SetMenuMusic(true);
		}
	}
	UHoldTheLineGameInstance* Session = GetSession();
	if (!Session)
	{
		return;
	}
	if (UpdateStatusText)
	{
		UpdateStatusText->SetText(FText::FromString(Session->GetUpdateStatus()));
	}
	if (UpdateButton)
	{
		UpdateButton->SetIsEnabled(!Session->IsUpdateBusy());
	}
	if (!MultiplayerStatusText)
	{
		return;
	}
	if (Session->IsJoinPending() || !Session->GetRelayStatus().IsEmpty())
	{
		MultiplayerStatusText->SetText(FText::FromString(Session->GetRelayStatus()));
	}
}

void UMainMenuWidget::RefreshTreatyLabel()
{
	const UHoldTheLineGameInstance* Session = GetSession();
	const float Seconds = Session ? Session->GetTreatyTimeSeconds() : 0.f;
	FString Label = TEXT("Off");
	if (Seconds > 0.f)
	{
		const int32 Total = FMath::RoundToInt(Seconds);
		Label = FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60);
	}
	if (TreatyTimeValue)
	{
		TreatyTimeValue->SetText(FText::FromString(Label));
	}
}

void UMainMenuWidget::OnTreatyTimeChanged(float Value)
{
	const float Snapped = FMath::RoundToFloat(FMath::Clamp(Value, 0.f, 1.f) * 20.f) / 20.f;
	if (TreatyTimeSlider && !FMath::IsNearlyEqual(TreatyTimeSlider->GetValue(), Snapped))
	{
		TreatyTimeSlider->SetValue(Snapped);
	}
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->SetTreatyTimeSeconds(Snapped * 600.f);
	}
	RefreshTreatyLabel();
}

void UMainMenuWidget::OnHost()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		if (TreatyTimeSlider)
		{
			OnTreatyTimeChanged(TreatyTimeSlider->GetValue());
		}
		Session->HostMultiplayer();
	}
}

void UMainMenuWidget::OnHostLan()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		if (TreatyTimeSlider)
		{
			OnTreatyTimeChanged(TreatyTimeSlider->GetValue());
		}
		Session->HostLanMultiplayer();
	}
}

void UMainMenuWidget::OnJoin()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	UHoldTheLineGameInstance* Session = GetSession();
	if (!Session || !JoinCodeBox)
	{
		return;
	}
	FString Error;
	if (!Session->JoinMultiplayer(JoinCodeBox->GetText().ToString(), Error) && MultiplayerStatusText)
	{
		MultiplayerStatusText->SetText(FText::FromString(Error));
	}
	else if (MultiplayerStatusText)
	{
		MultiplayerStatusText->SetText(FText::FromString(Session->GetRelayStatus()));
	}
}

void UMainMenuWidget::OnResetBinds()
{
	UHoldTheLineAudio::PlayCue2D(this, EHoldTheLineSound::UIClick);
	if (UHoldTheLineGameInstance* Session = GetSession())
	{
		Session->ResetBindings();
	}
	bWaitingForBind = false;
	RefreshBindLabels();
}

void UMainMenuWidget::OnBindClicked()
{
	for (int32 Index = 0; Index < BindList->GetChildrenCount(); ++Index)
	{
		if (UButton* Button = Cast<UButton>(BindList->GetChildAt(Index)))
		{
			if (Button->IsHovered())
			{
				BeginBind(static_cast<EBindAction>(Index));
				return;
			}
		}
	}
}
