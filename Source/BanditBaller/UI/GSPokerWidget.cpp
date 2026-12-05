// BanditBaller

#include "GSPokerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "GSBlackjack.h"
#include "GSGameMode.h"
#include "GSHealthComponent.h"
#include "GSPlayerState.h"
#include "GSPokerCard.h"
#include "GSPokerHandIn.h"
#include "GSPokerSettings.h"
#include "GSUsable.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor PokerOrange(1.f, 0.55f, 0.15f);
	const FLinearColor PokerGold(1.f, 0.78f, 0.2f);

	UTextBlock* MakePokerText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color, const TCHAR* Style = TEXT("Bold"))
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(FText::FromString(Text));
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(Style, Size));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(ETextJustify::Center);
		return Block;
	}
}

bool UGSPokerWidget::Initialize()
{
	const bool bOk = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return bOk;
}

void UGSPokerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	HideScreen();
}

void UGSPokerWidget::BuildTree()
{
	UWidgetTree* Tree = WidgetTree;
	UOverlay* Root = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("PokerRoot"));
	Tree->RootWidget = Root;

	// The prompt (where the other casino prompts show; only one shows at a time).
	UBorder* Prompt = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptRoot"));
	Prompt->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Prompt->SetPadding(FMargin(18.f, 8.f));
	PromptText = MakePokerText(Tree, TEXT(""), 22, PokerOrange);
	Prompt->SetContent(PromptText);
	if (UOverlaySlot* PromptSlot = Root->AddChildToOverlay(Prompt))
	{
		PromptSlot->SetHorizontalAlignment(HAlign_Center);
		PromptSlot->SetVerticalAlignment(VAlign_Bottom);
		PromptSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 240.f));
	}
	PromptRoot = Prompt;

	// The HUD hand, bottom left above the health bar.
	UBorder* Hud = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HudRoot"));
	Hud->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.45f));
	Hud->SetPadding(FMargin(10.f, 6.f));
	UVerticalBox* HudColumn = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Hud->SetContent(HudColumn);
	HudHandName = MakePokerText(Tree, TEXT(""), 15, PokerOrange);
	HudColumn->AddChildToVerticalBox(HudHandName);
	HudCards = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* CardsSlot = HudColumn->AddChildToVerticalBox(HudCards))
	{
		CardsSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
	}
	if (UOverlaySlot* HudSlot = Root->AddChildToOverlay(Hud))
	{
		HudSlot->SetHorizontalAlignment(HAlign_Left);
		HudSlot->SetVerticalAlignment(VAlign_Bottom);
		HudSlot->SetPadding(FMargin(28.f, 0.f, 0.f, 120.f));
	}
	HudRoot = Hud;

	// The screen (swap or hand-in).
	UOverlay* Screen = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("ScreenRoot"));
	if (UOverlaySlot* ScreenSlot = Root->AddChildToOverlay(Screen))
	{
		ScreenSlot->SetHorizontalAlignment(HAlign_Fill);
		ScreenSlot->SetVerticalAlignment(VAlign_Fill);
	}
	ScreenRoot = Screen;
	UBorder* Dim = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
	if (UOverlaySlot* DimSlot = Screen->AddChildToOverlay(Dim))
	{
		DimSlot->SetHorizontalAlignment(HAlign_Fill);
		DimSlot->SetVerticalAlignment(VAlign_Fill);
	}
	UBorder* Frame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Frame->SetBrushColor(FLinearColor(0.75f, 0.03f, 0.03f, 1.f)); // House red
	Frame->SetPadding(FMargin(6.f));
	if (UOverlaySlot* FrameSlot = Screen->AddChildToOverlay(Frame))
	{
		FrameSlot->SetHorizontalAlignment(HAlign_Center);
		FrameSlot->SetVerticalAlignment(VAlign_Center);
	}
	UBorder* Panel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrushColor(FLinearColor(0.01f, 0.1f, 0.045f, 0.97f)); // the felt
	Panel->SetPadding(FMargin(32.f, 22.f));
	Frame->SetContent(Panel);
	USizeBox* PanelSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	PanelSize->SetMinDesiredWidth(560.f); // room for the prize line
	Panel->SetContent(PanelSize);
	UVerticalBox* Column = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PanelSize->SetContent(Column);
	auto AddRow = [Column](UWidget* Widget, float Bottom)
	{
		if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Widget))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Center);
			RowSlot->SetPadding(FMargin(0.f, 0.f, 0.f, Bottom));
		}
	};
	TitleText = MakePokerText(Tree, TEXT("POKER"), 30, PokerGold);
	AddRow(TitleText, 10.f);

	UHorizontalBox* NewRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* NewLabel = MakePokerText(Tree, TEXT("NEW CARD  "), 18, PokerOrange);
	if (UHorizontalBoxSlot* LabelSlot = NewRow->AddChildToHorizontalBox(NewLabel))
	{
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}
	NewCardBox = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	NewRow->AddChildToHorizontalBox(NewCardBox);
	AddRow(NewRow, 12.f);
	NewCardRow = NewRow;

	HintText = MakePokerText(Tree, TEXT(""), 16, FLinearColor(0.85f, 0.85f, 0.85f), TEXT("Regular"));
	AddRow(HintText, 6.f);

	UHorizontalBox* HandRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (int32 i = 0; i < 5; ++i)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.1f, 0.25f, 0.15f, 1.f));
		UVerticalBox* Content = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Button->AddChild(Content);
		if (UHorizontalBoxSlot* DropSlot = HandRow->AddChildToHorizontalBox(Button))
		{
			DropSlot->SetPadding(FMargin(5.f, 0.f));
		}
		DropButtons.Add(Button);
		DropContents.Add(Content);
	}
	DropButtons[0]->OnClicked.AddDynamic(this, &UGSPokerWidget::HandleDrop0Clicked);
	DropButtons[1]->OnClicked.AddDynamic(this, &UGSPokerWidget::HandleDrop1Clicked);
	DropButtons[2]->OnClicked.AddDynamic(this, &UGSPokerWidget::HandleDrop2Clicked);
	DropButtons[3]->OnClicked.AddDynamic(this, &UGSPokerWidget::HandleDrop3Clicked);
	DropButtons[4]->OnClicked.AddDynamic(this, &UGSPokerWidget::HandleDrop4Clicked);
	AddRow(HandRow, 12.f);

	HandNameText = MakePokerText(Tree, TEXT(""), 26, PokerGold);
	AddRow(HandNameText, 4.f);
	PrizeText = MakePokerText(Tree, TEXT(""), 20, FLinearColor::White);
	PrizeText->SetAutoWrapText(true);
	AddRow(PrizeText, 14.f);

	UHorizontalBox* Buttons = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ConfirmButton = Tree->ConstructWidget<UButton>(UButton::StaticClass());
	ConfirmButton->SetBackgroundColor(FLinearColor(0.9f, 0.68f, 0.15f, 1.f));
	ConfirmButton->AddChild(MakePokerText(Tree, TEXT("  HAND IN  (Enter)  "), 20, FLinearColor(0.05f, 0.02f, 0.02f)));
	ConfirmButton->OnClicked.AddDynamic(this, &UGSPokerWidget::HandleConfirmClicked);
	if (UHorizontalBoxSlot* ConfirmSlot = Buttons->AddChildToHorizontalBox(ConfirmButton))
	{
		ConfirmSlot->SetPadding(FMargin(8.f, 0.f));
	}
	UButton* Back = Tree->ConstructWidget<UButton>(UButton::StaticClass());
	Back->SetBackgroundColor(FLinearColor(0.5f, 0.5f, 0.55f, 1.f));
	BackText = MakePokerText(Tree, TEXT("  BACK  (E / Esc)  "), 20, FLinearColor(0.05f, 0.05f, 0.06f));
	Back->AddChild(BackText);
	Back->OnClicked.AddDynamic(this, &UGSPokerWidget::HandleBackClicked);
	if (UHorizontalBoxSlot* BackSlot = Buttons->AddChildToHorizontalBox(Back))
	{
		BackSlot->SetPadding(FMargin(8.f, 0.f));
	}
	AddRow(Buttons, 0.f);

	Prompt->SetVisibility(ESlateVisibility::Collapsed);
	Hud->SetVisibility(ESlateVisibility::Collapsed);
	Screen->SetVisibility(ESlateVisibility::Collapsed);
}

AGSPlayerState* UGSPokerWidget::GetGSPlayerState() const
{
	return GetOwningPlayerState<AGSPlayerState>();
}

UGSPokerHandComponent* UGSPokerWidget::GetHand() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	return PS ? PS->GetPokerHandComponent() : nullptr;
}

double UGSPokerWidget::GetRealTime() const
{
	return FPlatformTime::Seconds();
}

UWidget* UGSPokerWidget::MakeCard(uint8 Card, float Width, float Height, int32 FontSize)
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(Width);
	Size->SetHeightOverride(Height);
	UBorder* Face = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Face->SetBrushColor(FLinearColor(0.97f, 0.96f, 0.92f, 1.f));
	Face->SetHorizontalAlignment(HAlign_Center);
	Face->SetVerticalAlignment(VAlign_Center);
	Face->SetContent(MakePokerText(WidgetTree, GSBlackjack::GetCardName(Card), FontSize,
		GSBlackjack::IsRedCard(Card) ? FLinearColor(0.75f, 0.02f, 0.02f) : FLinearColor(0.05f, 0.05f, 0.06f)));
	Size->SetContent(Face);
	return Size;
}

UWidget* UGSPokerWidget::MakeEmptySlot(float Width, float Height)
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(Width);
	Size->SetHeightOverride(Height);
	UBorder* Empty = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Empty->SetBrushColor(FLinearColor(1.f, 1.f, 1.f, 0.12f));
	Size->SetContent(Empty);
	return Size;
}

FString UGSPokerWidget::DescribePrize(EGSPokerHand Hand) const
{
	const UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSPokerSettings* Settings = GameMode ? GameMode->GetPokerSettings() : nullptr;
	const FGSPokerPrize* Prize = Settings ? Settings->GetPrize(Hand) : nullptr;
	if (!Prize || Prize->Count <= 0)
	{
		return TEXT("No prize");
	}
	return FString::Printf(TEXT("Prize: %s %s item%s"), Prize->Count == 1 ? TEXT("one") : *FString::FromInt(Prize->Count),
		*UGSUpgradeData::GetRarityName(Prize->Rarity), Prize->Count == 1 ? TEXT("") : TEXT("s"));
}

FText UGSPokerWidget::GetPromptText() const
{
	return PromptText ? PromptText->GetText() : FText::GetEmpty();
}

FText UGSPokerWidget::GetHandNameText() const
{
	return HudHandName ? HudHandName->GetText() : FText::GetEmpty();
}

bool UGSPokerWidget::OpenScreen()
{
	const UGSPokerHandComponent* Hand = GetHand();
	if (!Hand || Hand->GetOpenScreen() == EGSPokerScreen::None || !ScreenRoot)
	{
		return false;
	}
	bScreenOpen = true;
	ShownScreen = Hand->GetOpenScreen();
	HandInsAtOpen = Hand->GetHandIns();
	InputUnlockTime = GetRealTime() + InputLockDuration;
	ScreenRoot->SetVisibility(ESlateVisibility::Visible);
	PromptRoot->SetVisibility(ESlateVisibility::Collapsed);
	bPromptShown = false;
	SetVisibility(ESlateVisibility::Visible);
	Refresh();
	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
		PC->SetInputMode(InputMode);
		PC->SetShowMouseCursor(true);
	}
	SetKeyboardFocus();
	return true;
}

void UGSPokerWidget::CloseScreen()
{
	UWorld* World = GetWorld();
	if (AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
	{
		GameMode->ClosePokerScreen(GetGSPlayerState());
	}
	HideScreen();
}

void UGSPokerWidget::HideScreen()
{
	const bool bWasOpen = bScreenOpen;
	bScreenOpen = false;
	ShownScreen = EGSPokerScreen::None;
	if (ScreenRoot)
	{
		ScreenRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (bWasOpen)
	{
		if (APlayerController* PC = GetOwningPlayer())
		{
			PC->SetInputMode(FInputModeGameOnly());
			PC->SetShowMouseCursor(false);
		}
	}
}

bool UGSPokerWidget::TryDrop(int32 Index)
{
	UWorld* World = GetWorld();
	AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (!bScreenOpen || ShownScreen != EGSPokerScreen::Swap || GetRealTime() < InputUnlockTime || !GameMode
		|| !GameMode->SwapPokerCard(GetGSPlayerState(), Index))
	{
		return false;
	}
	HideScreen(); // the GameMode closed it
	return true;
}

bool UGSPokerWidget::TryConfirm()
{
	UWorld* World = GetWorld();
	AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	FGSPokerHandInResult Result;
	if (!bScreenOpen || ShownScreen != EGSPokerScreen::HandIn || GetRealTime() < InputUnlockTime || !GameMode
		|| !GameMode->HandInPokerHand(GetGSPlayerState(), Result))
	{
		return false;
	}
	Refresh(); // shows what it gave
	return true;
}

void UGSPokerWidget::Refresh()
{
	const UGSPokerHandComponent* Hand = GetHand();
	if (!bScreenOpen || !Hand)
	{
		return;
	}
	const bool bSwap = ShownScreen == EGSPokerScreen::Swap;
	const AGSPokerCard* NewCard = bSwap ? Cast<AGSPokerCard>(Hand->GetScreenTarget()) : nullptr;
	const AGSPokerHandIn* Place = !bSwap ? Cast<AGSPokerHandIn>(Hand->GetScreenTarget()) : nullptr;
	const bool bHandedIn = !bSwap && Hand->GetHandIns() > HandInsAtOpen;

	TitleText->SetText(FText::FromString(bSwap ? TEXT("SWAP A CARD") : FString::Printf(TEXT("HAND IN YOUR CARDS  -  %s"),
		Place ? *Place->Describe().ToUpper() : TEXT(""))));
	NewCardRow->SetVisibility(bSwap ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	NewCardBox->ClearChildren();
	if (NewCard)
	{
		NewCardBox->AddChildToHorizontalBox(MakeCard(NewCard->GetCard(), 76.f, 106.f, 28));
	}
	HintText->SetText(FText::FromString(bSwap ? TEXT("Pick the card to drop (1-5). It stays on the ground here.") : TEXT("")));

	// The five cards: on the swap screen each says what the hand becomes without it.
	const TArray<uint8>& Cards = bHandedIn ? Hand->GetLastHandIn().Cards : Hand->GetCards();
	for (int32 i = 0; i < DropButtons.Num(); ++i)
	{
		UVerticalBox* Content = DropContents[i];
		Content->ClearChildren();
		const bool bHas = Cards.IsValidIndex(i);
		if (UVerticalBoxSlot* CardSlot = Content->AddChildToVerticalBox(bHas ? MakeCard(Cards[i], 64.f, 90.f, 24) : MakeEmptySlot(64.f, 90.f)))
		{
			CardSlot->SetHorizontalAlignment(HAlign_Center);
		}
		if (bSwap && bHas && NewCard)
		{
			const FString After = FString::Printf(TEXT("%d: %s"), i + 1, *GSPoker::GetHandName(Hand->GetHandAfterSwap(i, NewCard->GetCard())));
			UTextBlock* Label = MakePokerText(WidgetTree, After, 13, FLinearColor(0.9f, 0.9f, 0.9f), TEXT("Regular"));
			if (UVerticalBoxSlot* LabelSlot = Content->AddChildToVerticalBox(Label))
			{
				LabelSlot->SetHorizontalAlignment(HAlign_Center);
				LabelSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
			}
		}
		DropButtons[i]->SetIsEnabled(bHas); // on the hand-in screen the cards are only shown (TryDrop ignores them)
	}

	if (bSwap)
	{
		HandNameText->SetText(FText::FromString(FString::Printf(TEXT("Now: %s"), *GSPoker::GetHandName(Hand->GetBestHand()))));
		PrizeText->SetText(FText::GetEmpty());
	}
	else if (bHandedIn)
	{
		const FGSPokerHandInResult& Result = Hand->GetLastHandIn();
		FString Won;
		for (int32 i = 0; i < Result.Items.Num(); ++i)
		{
			Won += FString::Printf(TEXT("%s%s %s"), i > 0 ? TEXT(", ") : TEXT(""), *UGSUpgradeData::GetRarityName(Result.Rarities[i]).ToUpper(),
				Result.Items[i] ? *Result.Items[i]->DisplayName.ToString().ToUpper() : TEXT("?"));
		}
		if (Result.Cash > 0)
		{
			Won += FString::Printf(TEXT("%s$%d"), Won.IsEmpty() ? TEXT("") : TEXT(", "), Result.Cash);
		}
		HandNameText->SetText(FText::FromString(GSPoker::GetHandName(Result.Hand).ToUpper()));
		PrizeText->SetText(FText::FromString(FString::Printf(TEXT("You won: %s\nEight new cards are out on the Strip."), Won.IsEmpty() ? TEXT("nothing") : *Won)));
		const FLinearColor* Color = Result.Rarities.Num() > 0 ? RarityColors.Find(Result.Rarities[0]) : nullptr;
		PrizeText->SetColorAndOpacity(FSlateColor(Color ? *Color : FLinearColor::White));
	}
	else
	{
		const EGSPokerHand Best = Hand->GetBestHand();
		HandNameText->SetText(FText::FromString(GSPoker::GetHandName(Best).ToUpper()));
		PrizeText->SetText(FText::FromString(DescribePrize(Best)));
		PrizeText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	}
	ConfirmButton->SetVisibility(!bSwap && !bHandedIn ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	BackText->SetText(FText::FromString(bHandedIn ? TEXT("  LEAVE  (E / Esc)  ") : TEXT("  BACK  (E / Esc)  ")));
}

void UGSPokerWidget::RefreshHud()
{
	const UGSPokerHandComponent* Hand = GetHand();
	const UWorld* World = GetWorld();
	// Shown in a run that has the poker hand (hand-in places on the map) or while cards are held.
	const bool bShow = Hand && (Hand->GetCards().Num() > 0 || AGSPokerHandIn::GetAll(World).Num() > 0);
	if (bShow != bHandShown && HudRoot)
	{
		bHandShown = bShow;
		HudRoot->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (!bShow || (bHudBuilt && HudShownCards == Hand->GetCards()))
	{
		return;
	}
	bHudBuilt = true;
	HudShownCards = Hand->GetCards();
	HudCards->ClearChildren();
	for (int32 i = 0; i < 5; ++i)
	{
		UWidget* CardWidget = HudShownCards.IsValidIndex(i) ? MakeCard(HudShownCards[i], 40.f, 56.f, 16) : MakeEmptySlot(40.f, 56.f);
		if (UHorizontalBoxSlot* CardSlot = HudCards->AddChildToHorizontalBox(CardWidget))
		{
			CardSlot->SetPadding(FMargin(2.f, 0.f));
		}
	}
	HudHandName->SetText(FText::FromString(FString::Printf(TEXT("HAND: %s"), *GSPoker::GetHandName(Hand->GetBestHand()).ToUpper())));
}

void UGSPokerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshHud();

	const UGSPokerHandComponent* Hand = GetHand();
	if (bScreenOpen)
	{
		if (!Hand || Hand->GetOpenScreen() == EGSPokerScreen::None)
		{
			HideScreen(); // closed elsewhere (death, a new run)
		}
		return;
	}

	// The prompt: the nearest usable thing is a card, or a hand-in place (usable only with a full hand).
	const APawn* Pawn = GetOwningPlayerPawn();
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	AActor* Usable = Pawn && !(Health && Health->IsDead()) ? UGSUseSubsystem::FindUsableFor(Pawn) : nullptr;
	FString Text;
	if (const AGSPokerCard* Card = Cast<AGSPokerCard>(Usable))
	{
		const UWorld* World = GetWorld();
		const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
		const UGSPokerSettings* Settings = GameMode ? GameMode->GetPokerSettings() : nullptr;
		const bool bFull = Hand && Settings && Hand->GetCards().Num() >= Settings->HandSize;
		Text = FString::Printf(TEXT("[E]  %s %s"), bFull ? TEXT("Swap in") : TEXT("Pick up"), *GSPoker::GetCardLongName(Card->GetCard()));
	}
	else if (Cast<AGSPokerHandIn>(Usable))
	{
		Text = TEXT("[E]  Hand in your cards");
	}
	const bool bShow = !Text.IsEmpty();
	if (bShow)
	{
		PromptText->SetText(FText::FromString(Text));
	}
	if (bShow != bPromptShown && PromptRoot)
	{
		bPromptShown = bShow;
		PromptRoot->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

bool UGSPokerWidget::HandlePokerKey(const FKey& Key)
{
	if (!bScreenOpen)
	{
		return false;
	}
	if (GetRealTime() < InputUnlockTime)
	{
		return CloseKeys.Contains(Key) || DropKeys.Contains(Key) || ConfirmKeys.Contains(Key);
	}
	if (CloseKeys.Contains(Key))
	{
		CloseScreen();
		return true;
	}
	if (ShownScreen == EGSPokerScreen::Swap)
	{
		const int32 Index = DropKeys.IndexOfByKey(Key);
		if (Index != INDEX_NONE)
		{
			TryDrop(Index);
			return true;
		}
	}
	else if (ConfirmKeys.Contains(Key) || Key == EKeys::One)
	{
		TryConfirm();
		return true;
	}
	return false;
}

FReply UGSPokerWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!InKeyEvent.IsRepeat() && HandlePokerKey(InKeyEvent.GetKey()))
	{
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UGSPokerWidget::HandleDrop0Clicked() { TryDrop(0); }
void UGSPokerWidget::HandleDrop1Clicked() { TryDrop(1); }
void UGSPokerWidget::HandleDrop2Clicked() { TryDrop(2); }
void UGSPokerWidget::HandleDrop3Clicked() { TryDrop(3); }
void UGSPokerWidget::HandleDrop4Clicked() { TryDrop(4); }
void UGSPokerWidget::HandleConfirmClicked() { TryConfirm(); }
void UGSPokerWidget::HandleBackClicked() { CloseScreen(); }
