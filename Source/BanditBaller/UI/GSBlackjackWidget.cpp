// BanditBaller

#include "GSBlackjackWidget.h"
#include "AbilitySystemComponent.h"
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
#include "GSAttributeSet.h"
#include "GSBlackjackTable.h"
#include "GSGameMode.h"
#include "GSHealthComponent.h"
#include "GSPlayerState.h"
#include "GSSlotMachineSettings.h"
#include "GSUpgradeData.h"
#include "GSUpgradePool.h"
#include "GSUsable.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor BlackjackGold(1.f, 0.78f, 0.2f);
	const FLinearColor BlackjackIce(0.8f, 0.93f, 1.f);
	const FLinearColor BlackjackCardRed(0.75f, 0.02f, 0.02f);
	const FLinearColor BlackjackCardBlack(0.05f, 0.05f, 0.06f);

	UTextBlock* MakeBlackjackText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color, const TCHAR* Style = TEXT("Bold"))
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(FText::FromString(Text));
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(Style, Size));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(ETextJustify::Center);
		return Block;
	}

	FString FormatBlackjackDollars(int32 Amount)
	{
		return TEXT("$") + FText::AsNumber(Amount).ToString();
	}

	FString FormatBlackjackPercent(float Share)
	{
		FString Text = FString::Printf(TEXT("%.2f"), Share * 100.f);
		while (Text.EndsWith(TEXT("0")))
		{
			Text.LeftChopInline(1);
		}
		Text.RemoveFromEnd(TEXT("."));
		return Text + TEXT("%");
	}
}

bool UGSBlackjackWidget::Initialize()
{
	const bool bOk = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return bOk;
}

void UGSBlackjackWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	if (PromptRoot)
	{
		PromptRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	HideScreen();
}

void UGSBlackjackWidget::BuildTree()
{
	UWidgetTree* Tree = WidgetTree;
	UOverlay* Root = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("BlackjackRoot"));
	Tree->RootWidget = Root;

	// The prompt, low in the middle of the screen (where the slot machine's shows; only one shows at a time).
	UBorder* Prompt = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptRoot"));
	Prompt->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Prompt->SetPadding(FMargin(18.f, 8.f));
	Prompt->SetContent(MakeBlackjackText(Tree, TEXT("[E]  Play blackjack"), 22, BlackjackIce));
	if (UOverlaySlot* PromptSlot = Root->AddChildToOverlay(Prompt))
	{
		PromptSlot->SetHorizontalAlignment(HAlign_Center);
		PromptSlot->SetVerticalAlignment(VAlign_Bottom);
		PromptSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 240.f));
	}
	PromptRoot = Prompt;

	UOverlay* Screen = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("ScreenRoot"));
	if (UOverlaySlot* ScreenSlot = Root->AddChildToOverlay(Screen))
	{
		ScreenSlot->SetHorizontalAlignment(HAlign_Fill);
		ScreenSlot->SetVerticalAlignment(VAlign_Fill);
	}
	ScreenRoot = Screen;
	UBorder* Dim = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Dim"));
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.55f));
	if (UOverlaySlot* DimSlot = Screen->AddChildToOverlay(Dim))
	{
		DimSlot->SetHorizontalAlignment(HAlign_Fill);
		DimSlot->SetVerticalAlignment(VAlign_Fill);
	}

	UBorder* Frame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Frame"));
	Frame->SetBrushColor(FLinearColor(0.75f, 0.03f, 0.03f, 1.f)); // House red
	Frame->SetPadding(FMargin(6.f));
	if (UOverlaySlot* FrameSlot = Screen->AddChildToOverlay(Frame))
	{
		FrameSlot->SetHorizontalAlignment(HAlign_Center);
		FrameSlot->SetVerticalAlignment(VAlign_Center);
	}
	UBorder* Panel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Panel"));
	Panel->SetBrushColor(FLinearColor(0.01f, 0.1f, 0.045f, 0.97f)); // the felt
	Panel->SetPadding(FMargin(36.f, 22.f));
	Frame->SetContent(Panel);
	USizeBox* PanelSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	PanelSize->SetMinDesiredWidth(900.f);
	Panel->SetContent(PanelSize);
	UVerticalBox* Column = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	PanelSize->SetContent(Column);
	auto AddRow = [Column](UWidget* Widget, float Bottom)
	{
		if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Widget))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Center);
			RowSlot->SetPadding(FMargin(0.f, 0.f, 0.f, Bottom));
		}
	};

	TitleText = MakeBlackjackText(Tree, TEXT("BLACKJACK"), 32, BlackjackGold);
	AddRow(TitleText, 2.f);
	RunCashText = MakeBlackjackText(Tree, TEXT("Run cash: $0"), 20, FLinearColor::White, TEXT("Regular"));
	AddRow(RunCashText, 12.f);

	AddRow(MakeBlackjackText(Tree, TEXT("DEALER"), 16, BlackjackIce), 4.f);
	DealerRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("DealerRow"));
	AddRow(DealerRow, 4.f);
	DealerTotalText = MakeBlackjackText(Tree, TEXT(""), 18, FLinearColor::White, TEXT("Regular"));
	AddRow(DealerTotalText, 14.f);

	AddRow(MakeBlackjackText(Tree, TEXT("YOUR HANDS"), 16, BlackjackIce), 4.f);
	HandsBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("HandsBox"));
	AddRow(HandsBox, 10.f);

	ResultText = MakeBlackjackText(Tree, TEXT("Pick a stake to deal"), 22, FLinearColor::White);
	AddRow(ResultText, 14.f);

	// The moves.
	UHorizontalBox* Moves = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Moves"));
	const TCHAR* MoveNames[] = { TEXT("H  HIT"), TEXT("S  STAND"), TEXT("D  DOUBLE"), TEXT("P  SPLIT") };
	for (int32 i = 0; i < 4; ++i)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.85f, 0.9f, 0.95f, 1.f));
		USizeBox* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(170.f);
		Size->SetContent(MakeBlackjackText(Tree, MoveNames[i], 20, FLinearColor(0.04f, 0.04f, 0.06f)));
		Button->AddChild(Size);
		if (UHorizontalBoxSlot* MoveSlot = Moves->AddChildToHorizontalBox(Button))
		{
			MoveSlot->SetPadding(FMargin(6.f, 0.f));
		}
		MoveButtons.Add(Button);
	}
	MoveButtons[0]->OnClicked.AddDynamic(this, &UGSBlackjackWidget::HandleHitClicked);
	MoveButtons[1]->OnClicked.AddDynamic(this, &UGSBlackjackWidget::HandleStandClicked);
	MoveButtons[2]->OnClicked.AddDynamic(this, &UGSBlackjackWidget::HandleDoubleClicked);
	MoveButtons[3]->OnClicked.AddDynamic(this, &UGSBlackjackWidget::HandleSplitClicked);
	AddRow(Moves, 12.f);

	// The stakes.
	UHorizontalBox* Stakes = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Stakes"));
	for (int32 i = 0; i < 3; ++i)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.9f, 0.68f, 0.15f, 1.f));
		USizeBox* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(260.f);
		UVerticalBox* Content = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* StakeText = MakeBlackjackText(Tree, TEXT("Deal"), 20, FLinearColor(0.05f, 0.02f, 0.02f));
		UTextBlock* Odds = MakeBlackjackText(Tree, TEXT(""), 13, FLinearColor(0.1f, 0.05f, 0.05f), TEXT("Regular"));
		Content->AddChildToVerticalBox(StakeText);
		Content->AddChildToVerticalBox(Odds);
		Size->SetContent(Content);
		Button->AddChild(Size);
		if (UHorizontalBoxSlot* StakeSlot = Stakes->AddChildToHorizontalBox(Button))
		{
			StakeSlot->SetPadding(FMargin(6.f, 0.f));
		}
		StakeButtons.Add(Button);
		StakeTexts.Add(StakeText);
		StakeOddsTexts.Add(Odds);
	}
	StakeButtons[0]->OnClicked.AddDynamic(this, &UGSBlackjackWidget::HandleStake0Clicked);
	StakeButtons[1]->OnClicked.AddDynamic(this, &UGSBlackjackWidget::HandleStake1Clicked);
	StakeButtons[2]->OnClicked.AddDynamic(this, &UGSBlackjackWidget::HandleStake2Clicked);
	AddRow(Stakes, 12.f);

	AddRow(MakeBlackjackText(Tree, TEXT("1 / 2 / 3: deal     H S D P: hit, stand, double, split     E or Esc: leave (not mid-deal)"), 14,
		FLinearColor(0.7f, 0.75f, 0.72f), TEXT("Regular")), 0.f);

	Prompt->SetVisibility(ESlateVisibility::Collapsed);
	Screen->SetVisibility(ESlateVisibility::Collapsed);
}

AGSPlayerState* UGSBlackjackWidget::GetGSPlayerState() const
{
	return GetOwningPlayerState<AGSPlayerState>();
}

AGSBlackjackTable* UGSBlackjackWidget::GetTable() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	return PS ? PS->GetActiveBlackjackTable() : nullptr;
}

float UGSBlackjackWidget::GetLuck() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	const UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(ASC->GetNumericAttribute(UGSAttributeSet::GetLuckAttribute()), 0.f) : 0.f;
}

double UGSBlackjackWidget::GetRealTime() const
{
	return FPlatformTime::Seconds();
}

bool UGSBlackjackWidget::OpenScreen()
{
	AGSBlackjackTable* Table = GetTable();
	if (!Table || !ScreenRoot)
	{
		return false;
	}
	bScreenOpen = true;
	Notice.Reset();
	InputUnlockTime = GetRealTime() + InputLockDuration;
	TitleText->SetText(FText::FromString(FString::Printf(TEXT("BLACKJACK  -  %s"), *Table->Describe().ToUpper())));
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

bool UGSBlackjackWidget::CloseScreen()
{
	UWorld* World = GetWorld();
	AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	if (GameMode && !GameMode->CloseBlackjackTable(GetGSPlayerState()))
	{
		Notice = TEXT("Finish the hand first");
		Refresh();
		return false;
	}
	HideScreen();
	return true;
}

void UGSBlackjackWidget::HideScreen()
{
	const bool bWasOpen = bScreenOpen;
	bScreenOpen = false;
	if (ScreenRoot)
	{
		ScreenRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible); // stays on screen (ticks, shows the prompt), lets input through
	if (bWasOpen)
	{
		if (APlayerController* PC = GetOwningPlayer())
		{
			PC->SetInputMode(FInputModeGameOnly());
			PC->SetShowMouseCursor(false);
		}
	}
}

bool UGSBlackjackWidget::IsStakeEnabled(int32 StakeIndex) const
{
	const AGSBlackjackTable* Table = GetTable();
	return Table && Table->CanStartDeal(GetGSPlayerState(), StakeIndex);
}

bool UGSBlackjackWidget::IsMoveEnabled(EGSBlackjackMove Move) const
{
	const AGSBlackjackTable* Table = GetTable();
	return Table && Table->CanMove(GetGSPlayerState(), Move);
}

bool UGSBlackjackWidget::TryDeal(int32 StakeIndex)
{
	AGSBlackjackTable* Table = GetTable();
	if (!bScreenOpen || !Table || GetRealTime() < InputUnlockTime || !Table->StartDeal(GetGSPlayerState(), StakeIndex))
	{
		return false;
	}
	Notice.Reset();
	Refresh();
	return true;
}

bool UGSBlackjackWidget::TryMove(EGSBlackjackMove Move)
{
	AGSBlackjackTable* Table = GetTable();
	if (!bScreenOpen || !Table || GetRealTime() < InputUnlockTime || !Table->MakeMove(GetGSPlayerState(), Move))
	{
		return false;
	}
	Notice.Reset();
	Refresh();
	return true;
}

FText UGSBlackjackWidget::GetRunCashText() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	return FText::FromString(FString::Printf(TEXT("Run cash: %s"), *FormatBlackjackDollars(PS ? PS->GetRunCash() : 0)));
}

FText UGSBlackjackWidget::GetStakeText(int32 StakeIndex) const
{
	const AGSBlackjackTable* Table = GetTable();
	const UGSBlackjackSettings* Settings = Table ? Table->GetSettings() : nullptr;
	const FGSBlackjackStake* Stake = Settings ? Settings->GetStake(StakeIndex) : nullptr;
	return Stake ? FText::FromString(FString::Printf(TEXT("%d  %s  %s"), StakeIndex + 1, *Stake->Name.ToString().ToUpper(), *FormatBlackjackDollars(Table->GetStakePrice(StakeIndex))))
		: FText::GetEmpty();
}

FText UGSBlackjackWidget::GetStakeOddsText(int32 StakeIndex) const
{
	const AGSBlackjackTable* Table = GetTable();
	const UGSBlackjackSettings* Settings = Table ? Table->GetSettings() : nullptr;
	const FGSBlackjackStake* Stake = Settings ? Settings->GetStake(StakeIndex) : nullptr;
	const UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSSlotMachineSettings* SlotSettings = GameMode ? GameMode->GetSlotMachineSettings() : nullptr;
	const FGSSlotBet* Bet = SlotSettings && Stake ? SlotSettings->GetBet(Stake->SlotBetForRarity) : nullptr;
	if (!Bet)
	{
		return FText::GetEmpty();
	}
	// The slot bet's rarity shares (with Luck), each raised RarityStepsUp.
	float Shares[4] = { 0.f, 0.f, 0.f, 0.f };
	const float Luck = GetLuck();
	for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
	{
		Shares[static_cast<int32>(GSBlackjack::RaiseRarity(Rarity, Settings->RarityStepsUp))] += Bet->GetRarityShare(Rarity, Luck);
	}
	const TCHAR* Letters[] = { TEXT("C"), TEXT("R"), TEXT("E"), TEXT("L") };
	FString Text = TEXT("Win:");
	for (int32 i = 0; i < 4; ++i)
	{
		if (Shares[i] > 0.f)
		{
			Text += FString::Printf(TEXT("  %s %s"), Letters[i], *FormatBlackjackPercent(Shares[i]));
		}
	}
	return FText::FromString(Text);
}

FText UGSBlackjackWidget::GetResultText() const
{
	return ResultText ? ResultText->GetText() : FText::GetEmpty();
}

UWidget* UGSBlackjackWidget::MakeCardWidget(uint8 Card, bool bFaceDown)
{
	UWidgetTree* Tree = WidgetTree;
	USizeBox* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Size->SetWidthOverride(62.f);
	Size->SetHeightOverride(86.f);
	UBorder* Face = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Face->SetBrushColor(bFaceDown ? FLinearColor(0.6f, 0.03f, 0.03f, 1.f) : FLinearColor(0.97f, 0.96f, 0.92f, 1.f));
	Face->SetHorizontalAlignment(HAlign_Center);
	Face->SetVerticalAlignment(VAlign_Center);
	Face->SetContent(bFaceDown ? MakeBlackjackText(Tree, TEXT("?"), 28, BlackjackGold)
		: MakeBlackjackText(Tree, GSBlackjack::GetCardName(Card), 22, GSBlackjack::IsRedCard(Card) ? BlackjackCardRed : BlackjackCardBlack));
	Size->SetContent(Face);
	return Size;
}

void UGSBlackjackWidget::FillCardRow(UHorizontalBox* Row, const TArray<uint8>& Cards, int32 FaceDownFrom)
{
	for (int32 i = 0; i < Cards.Num(); ++i)
	{
		if (UHorizontalBoxSlot* CardSlot = Row->AddChildToHorizontalBox(MakeCardWidget(Cards[i], FaceDownFrom >= 0 && i >= FaceDownFrom)))
		{
			CardSlot->SetPadding(FMargin(4.f, 0.f));
			CardSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}

FString UGSBlackjackWidget::DescribeHandResult(const FGSBlackjackHand& Hand) const
{
	FString Text;
	switch (Hand.Outcome)
	{
	case EGSBlackjackOutcome::Natural: Text = TEXT("BLACKJACK!"); break;
	case EGSBlackjackOutcome::Win: Text = TEXT("WIN"); break;
	case EGSBlackjackOutcome::Push: Text = TEXT("PUSH"); break;
	case EGSBlackjackOutcome::Lose: Text = TEXT("LOSE"); break;
	case EGSBlackjackOutcome::Bust: Text = TEXT("BUST"); break;
	default: return Text;
	}
	for (const FGSBlackjackPrize& Prize : Hand.Prizes)
	{
		if (const UGSUpgradeData* Item = Prize.Item)
		{
			Text += FString::Printf(TEXT("  %s %s"), *UGSUpgradeData::GetRarityName(Prize.Rarity).ToUpper(), *Item->DisplayName.ToString().ToUpper());
		}
	}
	if (Hand.CashBack > 0)
	{
		Text += FString::Printf(TEXT("  +%s"), *FormatBlackjackDollars(Hand.CashBack));
	}
	return Text;
}

void UGSBlackjackWidget::Refresh()
{
	const AGSBlackjackTable* Table = GetTable();
	if (!bScreenOpen || !Table)
	{
		return;
	}
	const FGSBlackjackDeal& Deal = Table->GetDeal();
	RunCashText->SetText(GetRunCashText());

	// The dealer.
	DealerRow->ClearChildren();
	FillCardRow(DealerRow, Deal.DealerCards, Deal.bHoleRevealed ? -1 : 1);
	DealerTotalText->SetText(Deal.DealerCards.IsEmpty() ? FText::GetEmpty()
		: FText::FromString(FString::Printf(TEXT("%s%d"), Deal.bHoleRevealed ? TEXT("") : TEXT("Showing "), Table->GetDealerShownTotal())));

	// The hands.
	HandsBox->ClearChildren();
	for (int32 h = 0; h < Deal.Hands.Num(); ++h)
	{
		const FGSBlackjackHand& Hand = Deal.Hands[h];
		const bool bActive = Deal.IsInProgress() && h == Deal.ActiveHand;
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* MarkerSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		MarkerSize->SetWidthOverride(30.f);
		MarkerSize->SetContent(MakeBlackjackText(WidgetTree, bActive ? TEXT(">") : TEXT(""), 26, BlackjackGold));
		if (UHorizontalBoxSlot* MarkerSlot = Row->AddChildToHorizontalBox(MarkerSize))
		{
			MarkerSlot->SetVerticalAlignment(VAlign_Center);
		}
		FillCardRow(Row, Hand.Cards, -1);
		bool bSoft = false;
		const int32 Total = GSBlackjack::GetTotal(Hand.Cards, &bSoft);
		const FString Info = FString::Printf(TEXT("%s%d   stake %s%s   %s"), bSoft && Total < 21 ? TEXT("soft ") : TEXT(""), Total, *FormatBlackjackDollars(Hand.Stake),
			Hand.bDoubled ? TEXT(" (doubled)") : TEXT(""), *DescribeHandResult(Hand));
		FLinearColor InfoColor = FLinearColor::White;
		if (Hand.Prizes.Num() > 0)
		{
			if (const FLinearColor* Color = RarityColors.Find(Hand.Prizes.Last().Rarity))
			{
				InfoColor = *Color;
			}
		}
		else if (Hand.Outcome == EGSBlackjackOutcome::Lose || Hand.Outcome == EGSBlackjackOutcome::Bust)
		{
			InfoColor = FLinearColor(0.65f, 0.65f, 0.65f);
		}
		UTextBlock* InfoText = MakeBlackjackText(WidgetTree, Info, 18, InfoColor);
		InfoText->SetJustification(ETextJustify::Left);
		if (UHorizontalBoxSlot* InfoSlot = Row->AddChildToHorizontalBox(InfoText))
		{
			InfoSlot->SetPadding(FMargin(14.f, 0.f, 0.f, 0.f));
			InfoSlot->SetVerticalAlignment(VAlign_Center);
		}
		if (UVerticalBoxSlot* RowSlot = HandsBox->AddChildToVerticalBox(Row))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Left);
			RowSlot->SetPadding(FMargin(0.f, 3.f));
		}
	}

	// The result line.
	FString Result;
	FLinearColor ResultColor = FLinearColor::White;
	if (!Notice.IsEmpty())
	{
		Result = Notice;
		ResultColor = FLinearColor(1.f, 0.5f, 0.4f);
	}
	else if (Deal.Phase == EGSBlackjackPhase::None)
	{
		Result = TEXT("Pick a stake to deal");
	}
	else if (Deal.IsInProgress())
	{
		Result = Deal.Hands.Num() > 1 ? FString::Printf(TEXT("Hand %d: your move"), Deal.ActiveHand + 1) : FString(TEXT("Your move"));
	}
	else
	{
		const int32 Items = Deal.GetTotalItems();
		const int32 Cash = Deal.GetTotalCashBack();
		Result = Deal.bDealerNatural ? TEXT("Dealer blackjack.  ") : (GSBlackjack::GetTotal(Deal.DealerCards) > 21 ? TEXT("Dealer busts.  ") : TEXT(""));
		Result += Items > 0 ? FString::Printf(TEXT("%d item%s won"), Items, Items > 1 ? TEXT("s") : TEXT("")) : FString(TEXT("No item"));
		if (Cash > 0)
		{
			Result += FString::Printf(TEXT(", %s back"), *FormatBlackjackDollars(Cash));
		}
		Result += TEXT("  -  deal again or leave");
		ResultColor = Items > 0 ? BlackjackGold : FLinearColor(0.8f, 0.8f, 0.8f);
	}
	ResultText->SetText(FText::FromString(Result));
	ResultText->SetColorAndOpacity(FSlateColor(ResultColor));

	const EGSBlackjackMove Moves[] = { EGSBlackjackMove::Hit, EGSBlackjackMove::Stand, EGSBlackjackMove::Double, EGSBlackjackMove::Split };
	for (int32 i = 0; i < MoveButtons.Num(); ++i)
	{
		MoveButtons[i]->SetIsEnabled(IsMoveEnabled(Moves[i]));
	}
	for (int32 i = 0; i < StakeButtons.Num(); ++i)
	{
		const bool bExists = i < Table->GetNumStakes();
		StakeButtons[i]->SetVisibility(bExists ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		StakeButtons[i]->SetIsEnabled(IsStakeEnabled(i));
		StakeTexts[i]->SetText(GetStakeText(i));
		StakeOddsTexts[i]->SetText(GetStakeOddsText(i));
	}
}

void UGSBlackjackWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime); // real time: widgets tick while the game is paused

	if (bScreenOpen)
	{
		if (!GetTable())
		{
			HideScreen(); // the table closed elsewhere (death, a new run)
		}
		return;
	}

	// The prompt: a table is the nearest usable thing in reach, the player alive.
	const APawn* Pawn = GetOwningPlayerPawn();
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	const bool bShow = Pawn && !(Health && Health->IsDead()) && Cast<AGSBlackjackTable>(UGSUseSubsystem::FindUsableFor(Pawn)) != nullptr;
	if (bShow != bPromptShown && PromptRoot)
	{
		bPromptShown = bShow;
		PromptRoot->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

bool UGSBlackjackWidget::HandleBlackjackKey(const FKey& Key)
{
	if (!bScreenOpen)
	{
		return false;
	}
	if (GetRealTime() < InputUnlockTime)
	{
		return CloseKeys.Contains(Key) || MoveKeys.Contains(Key) || StakeKeys.Contains(Key);
	}
	if (CloseKeys.Contains(Key))
	{
		CloseScreen();
		return true;
	}
	const EGSBlackjackMove Moves[] = { EGSBlackjackMove::Hit, EGSBlackjackMove::Stand, EGSBlackjackMove::Double, EGSBlackjackMove::Split };
	int32 Index = MoveKeys.IndexOfByKey(Key);
	if (Index == INDEX_NONE)
	{
		Index = MoveKeysGamepad.IndexOfByKey(Key);
	}
	if (Index != INDEX_NONE && Index < UE_ARRAY_COUNT(Moves))
	{
		TryMove(Moves[Index]);
		return true;
	}
	Index = StakeKeys.IndexOfByKey(Key);
	if (Index == INDEX_NONE)
	{
		Index = StakeKeysAlt.IndexOfByKey(Key);
	}
	if (Index == INDEX_NONE)
	{
		Index = StakeKeysGamepad.IndexOfByKey(Key);
	}
	if (Index != INDEX_NONE)
	{
		TryDeal(Index);
		return true;
	}
	return false;
}

FReply UGSBlackjackWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!InKeyEvent.IsRepeat() && HandleBlackjackKey(InKeyEvent.GetKey()))
	{
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UGSBlackjackWidget::HandleHitClicked() { TryMove(EGSBlackjackMove::Hit); }
void UGSBlackjackWidget::HandleStandClicked() { TryMove(EGSBlackjackMove::Stand); }
void UGSBlackjackWidget::HandleDoubleClicked() { TryMove(EGSBlackjackMove::Double); }
void UGSBlackjackWidget::HandleSplitClicked() { TryMove(EGSBlackjackMove::Split); }
void UGSBlackjackWidget::HandleStake0Clicked() { TryDeal(0); }
void UGSBlackjackWidget::HandleStake1Clicked() { TryDeal(1); }
void UGSBlackjackWidget::HandleStake2Clicked() { TryDeal(2); }
