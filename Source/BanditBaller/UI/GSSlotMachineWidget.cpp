// BanditBaller

#include "GSSlotMachineWidget.h"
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
#include "GSGameMode.h"
#include "GSHealthComponent.h"
#include "GSPlayerState.h"
#include "GSUpgradeData.h"
#include "GSUpgradePool.h"
#include "GSUsable.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor SlotScreenGold(1.f, 0.78f, 0.2f);
	const FLinearColor SlotScreenGreen(0.3f, 1.f, 0.4f);

	UTextBlock* MakeSlotText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color, const TCHAR* Style = TEXT("Bold"))
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(FText::FromString(Text));
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(Style, Size));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(ETextJustify::Center);
		return Block;
	}

	FString FormatSlotDollars(int32 Amount)
	{
		return TEXT("$") + FText::AsNumber(Amount).ToString();
	}

	FString FormatSlotPercent(float Share)
	{
		const float Percent = Share * 100.f;
		// Up to two decimals, no trailing zeros: 80%, 81.75%, 0.25%, 22.5%.
		FString Text = FString::Printf(TEXT("%.2f"), Percent);
		while (Text.EndsWith(TEXT("0")))
		{
			Text.LeftChopInline(1);
		}
		Text.RemoveFromEnd(TEXT("."));
		return Text + TEXT("%");
	}

	/** The reels' symbols (cosmetic). */
	const TCHAR* const SlotReelSymbols[] = { TEXT("7"), TEXT("$"), TEXT("BAR"), TEXT("♠"), TEXT("♥"), TEXT("♦"), TEXT("♣") };
}

bool UGSSlotMachineWidget::Initialize()
{
	const bool bOk = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return bOk;
}

void UGSSlotMachineWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	if (PromptRoot)
	{
		PromptRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	HideScreen();
}

void UGSSlotMachineWidget::BuildTree()
{
	UWidgetTree* Tree = WidgetTree;
	UOverlay* Root = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("SlotRoot"));
	Tree->RootWidget = Root;

	// The prompt, low in the middle of the screen.
	UBorder* Prompt = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptRoot"));
	Prompt->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Prompt->SetPadding(FMargin(18.f, 8.f));
	Prompt->SetContent(MakeSlotText(Tree, TEXT("[E]  Play the slot machine"), 22, SlotScreenGreen));
	if (UOverlaySlot* PromptSlot = Root->AddChildToOverlay(Prompt))
	{
		PromptSlot->SetHorizontalAlignment(HAlign_Center);
		PromptSlot->SetVerticalAlignment(VAlign_Bottom);
		PromptSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 240.f));
	}
	PromptRoot = Prompt;

	// The screen: a dim over everything and the machine's panel in the middle.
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
	Panel->SetBrushColor(FLinearColor(0.04f, 0.015f, 0.08f, 0.97f));
	Panel->SetPadding(FMargin(36.f, 24.f));
	Frame->SetContent(Panel);
	UVerticalBox* Column = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	Panel->SetContent(Column);
	auto AddRow = [Column](UWidget* Widget, float Bottom)
	{
		if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Widget))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Center);
			RowSlot->SetPadding(FMargin(0.f, 0.f, 0.f, Bottom));
		}
	};

	TitleText = MakeSlotText(Tree, TEXT("SLOT MACHINE"), 34, SlotScreenGold);
	AddRow(TitleText, 4.f);
	RunCashText = MakeSlotText(Tree, TEXT("Run cash: $0"), 22, FLinearColor::White, TEXT("Regular"));
	AddRow(RunCashText, 14.f);

	UHorizontalBox* Reels = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Reels"));
	for (int32 i = 0; i < 3; ++i)
	{
		USizeBox* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(150.f);
		Size->SetHeightOverride(130.f);
		UBorder* ReelBox = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		ReelBox->SetBrushColor(FLinearColor(0.95f, 0.92f, 0.85f, 1.f));
		ReelBox->SetHorizontalAlignment(HAlign_Center);
		ReelBox->SetVerticalAlignment(VAlign_Center);
		UTextBlock* Reel = MakeSlotText(Tree, TEXT("7"), 56, FLinearColor(0.6f, 0.02f, 0.02f));
		ReelBox->SetContent(Reel);
		Size->SetContent(ReelBox);
		if (UHorizontalBoxSlot* ReelSlot = Reels->AddChildToHorizontalBox(Size))
		{
			ReelSlot->SetPadding(FMargin(8.f, 0.f));
		}
		ReelTexts.Add(Reel);
	}
	AddRow(Reels, 14.f);

	ResultText = MakeSlotText(Tree, TEXT("Pick a bet"), 26, FLinearColor::White);
	AddRow(ResultText, 18.f);

	UHorizontalBox* Bets = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Bets"));
	for (int32 i = 0; i < 3; ++i)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.9f, 0.68f, 0.15f, 1.f));
		USizeBox* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(280.f);
		UVerticalBox* Content = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* BetText = MakeSlotText(Tree, TEXT("Bet"), 22, FLinearColor(0.05f, 0.02f, 0.02f));
		UTextBlock* Odds = MakeSlotText(Tree, TEXT(""), 13, FLinearColor(0.1f, 0.05f, 0.05f), TEXT("Regular"));
		Odds->SetAutoWrapText(true);
		Content->AddChildToVerticalBox(BetText);
		Content->AddChildToVerticalBox(Odds);
		Size->SetContent(Content);
		Button->AddChild(Size);
		if (UHorizontalBoxSlot* BetSlot = Bets->AddChildToHorizontalBox(Button))
		{
			BetSlot->SetPadding(FMargin(8.f, 0.f));
		}
		BetButtons.Add(Button);
		BetTexts.Add(BetText);
		OddsTexts.Add(Odds);
	}
	BetButtons[0]->OnClicked.AddDynamic(this, &UGSSlotMachineWidget::HandleBet0Clicked);
	BetButtons[1]->OnClicked.AddDynamic(this, &UGSSlotMachineWidget::HandleBet1Clicked);
	BetButtons[2]->OnClicked.AddDynamic(this, &UGSSlotMachineWidget::HandleBet2Clicked);
	AddRow(Bets, 14.f);

	AddRow(MakeSlotText(Tree, TEXT("1 / 2 / 3: spin     E or Esc: leave"), 15, FLinearColor(0.7f, 0.7f, 0.75f), TEXT("Regular")), 0.f);

	// Both start hidden (Initialize builds the tree after NativeOnInitialized has run).
	Prompt->SetVisibility(ESlateVisibility::Collapsed);
	Screen->SetVisibility(ESlateVisibility::Collapsed);
}

AGSPlayerState* UGSSlotMachineWidget::GetGSPlayerState() const
{
	return GetOwningPlayerState<AGSPlayerState>();
}

AGSSlotMachine* UGSSlotMachineWidget::GetMachine() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	return PS ? PS->GetActiveSlotMachine() : nullptr;
}

float UGSSlotMachineWidget::GetLuck() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	const UAbilitySystemComponent* ASC = PS ? PS->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(ASC->GetNumericAttribute(UGSAttributeSet::GetLuckAttribute()), 0.f) : 0.f;
}

double UGSSlotMachineWidget::GetRealTime() const
{
	return FPlatformTime::Seconds();
}

bool UGSSlotMachineWidget::OpenScreen()
{
	AGSSlotMachine* Machine = GetMachine();
	if (!Machine || !ScreenRoot)
	{
		return false;
	}
	bScreenOpen = true;
	bHasResult = false;
	SpinElapsed = -1.f;
	InputUnlockTime = GetRealTime() + InputLockDuration;
	const UGSSlotMachineSettings* Settings = Machine->GetSettings();
	SpinDuration = Settings ? Settings->SpinDuration : 1.5f;
	TitleText->SetText(FText::FromString(FString::Printf(TEXT("SLOT MACHINE  -  %s"), *Machine->Describe().ToUpper())));
	ResultText->SetText(FText::FromString(TEXT("Pick a bet")));
	ResultText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	for (int32 i = 0; i < ReelTexts.Num(); ++i)
	{
		SetReel(i, TEXT("7"), FLinearColor(0.6f, 0.02f, 0.02f));
	}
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

void UGSSlotMachineWidget::CloseScreen()
{
	UWorld* World = GetWorld();
	if (AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
	{
		GameMode->CloseSlotMachine(GetGSPlayerState());
	}
	HideScreen();
}

void UGSSlotMachineWidget::HideScreen()
{
	const bool bWasOpen = bScreenOpen;
	bScreenOpen = false;
	SpinElapsed = -1.f;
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

bool UGSSlotMachineWidget::TrySpin(int32 BetIndex)
{
	if (!bScreenOpen || IsSpinning() || GetRealTime() < InputUnlockTime || !IsBetEnabled(BetIndex))
	{
		return false;
	}
	UWorld* World = GetWorld();
	AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	FGSSlotResult Result;
	if (!GameMode || !GameMode->SpinSlotMachine(GetGSPlayerState(), BetIndex, Result))
	{
		return false;
	}
	LastResult = Result;
	bHasResult = true;

	// The reels land on the result (cosmetic): 7 7 7 a jackpot, $ $ $ cash, a suit by the item's rarity, a mix for nothing.
	FinalSymbols.Reset();
	FinalColors.Reset();
	const FLinearColor Red(0.6f, 0.02f, 0.02f);
	switch (Result.Outcome)
	{
	case EGSSlotOutcome::Cash:
		FinalSymbols = Result.bJackpot ? TArray<FString>{ TEXT("7"), TEXT("7"), TEXT("7") } : TArray<FString>{ TEXT("$"), TEXT("$"), TEXT("$") };
		FinalColors = { Red, Red, Red };
		break;
	case EGSSlotOutcome::Item:
	{
		const TCHAR* Suit = Result.Rarity == EGSUpgradeRarity::Legendary ? TEXT("♠") : Result.Rarity == EGSUpgradeRarity::Epic ? TEXT("♥")
			: Result.Rarity == EGSUpgradeRarity::Rare ? TEXT("♦") : TEXT("♣");
		const FLinearColor* Color = RarityColors.Find(Result.Rarity);
		const FLinearColor Tint = Color ? *Color * 0.8f : Red;
		FinalSymbols = { Suit, Suit, Suit };
		FinalColors = { Tint, Tint, Tint };
		break;
	}
	default:
		FinalSymbols = { TEXT("7"), TEXT("BAR"), TEXT("$") };
		FinalColors = { Red, Red, Red };
		break;
	}
	SpinElapsed = 0.f;
	SymbolTimer = 0.f;
	ResultText->SetText(FText::FromString(TEXT("Spinning...")));
	ResultText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	Refresh();
	return true;
}

void UGSSlotMachineWidget::FinishSpin()
{
	if (!IsSpinning())
	{
		return;
	}
	SpinElapsed = -1.f;
	ShowFinalReels();
	FString Text;
	FLinearColor Color = FLinearColor::White;
	switch (LastResult.Outcome)
	{
	case EGSSlotOutcome::Cash:
		Text = LastResult.bJackpot ? FString::Printf(TEXT("JACKPOT!  %s"), *FormatSlotDollars(LastResult.CashWon))
			: FString::Printf(TEXT("Cash back:  %s"), *FormatSlotDollars(LastResult.CashWon));
		Color = LastResult.bJackpot ? SlotScreenGold : SlotScreenGreen;
		break;
	case EGSSlotOutcome::Item:
		if (const UGSUpgradeData* Item = LastResult.Item)
		{
			Text = FString::Printf(TEXT("%s  %s  (%s)"), *UGSUpgradeData::GetRarityName(LastResult.Rarity).ToUpper(), *Item->DisplayName.ToString().ToUpper(),
				*Item->FormatValue(LastResult.ItemValue));
		}
		if (const FLinearColor* Rarity = RarityColors.Find(LastResult.Rarity))
		{
			Color = *Rarity;
		}
		break;
	default:
		Text = TEXT("Nothing this time");
		Color = FLinearColor(0.7f, 0.7f, 0.7f);
		break;
	}
	ResultText->SetText(FText::FromString(Text));
	ResultText->SetColorAndOpacity(FSlateColor(Color));
	Refresh();
}

void UGSSlotMachineWidget::ShowFinalReels()
{
	for (int32 i = 0; i < ReelTexts.Num() && i < FinalSymbols.Num(); ++i)
	{
		SetReel(i, FinalSymbols[i], FinalColors.IsValidIndex(i) ? FinalColors[i] : FLinearColor::Black);
	}
}

void UGSSlotMachineWidget::SetReel(int32 Reel, const FString& Symbol, const FLinearColor& Color)
{
	if (ReelTexts.IsValidIndex(Reel) && ReelTexts[Reel])
	{
		ReelTexts[Reel]->SetText(FText::FromString(Symbol));
		ReelTexts[Reel]->SetColorAndOpacity(FSlateColor(Color));
	}
}

bool UGSSlotMachineWidget::IsBetEnabled(int32 BetIndex) const
{
	const AGSSlotMachine* Machine = GetMachine();
	const AGSPlayerState* PS = GetGSPlayerState();
	return Machine && PS && BetIndex >= 0 && BetIndex < Machine->GetNumBets() && Machine->GetBetPrice(BetIndex) <= PS->GetRunCash();
}

FText UGSSlotMachineWidget::GetBetText(int32 BetIndex) const
{
	const AGSSlotMachine* Machine = GetMachine();
	const UGSSlotMachineSettings* Settings = Machine ? Machine->GetSettings() : nullptr;
	const FGSSlotBet* Bet = Settings ? Settings->GetBet(BetIndex) : nullptr;
	return Bet ? FText::FromString(FString::Printf(TEXT("%d  %s  %s"), BetIndex + 1, *Bet->Name.ToString().ToUpper(), *FormatSlotDollars(Machine->GetBetPrice(BetIndex))))
		: FText::GetEmpty();
}

FText UGSSlotMachineWidget::GetOddsText(int32 BetIndex) const
{
	const AGSSlotMachine* Machine = GetMachine();
	const UGSSlotMachineSettings* Settings = Machine ? Machine->GetSettings() : nullptr;
	const FGSSlotBet* Bet = Settings ? Settings->GetBet(BetIndex) : nullptr;
	if (!Bet)
	{
		return FText::GetEmpty();
	}
	const float Luck = GetLuck();
	FString Rarities;
	const TCHAR* Letters[] = { TEXT("C"), TEXT("R"), TEXT("E"), TEXT("L") };
	int32 i = 0;
	for (const EGSUpgradeRarity Rarity : UGSUpgradePool::GetAllRarities())
	{
		Rarities += FString::Printf(TEXT("%s%s %s"), i > 0 ? TEXT("  ") : TEXT(""), Letters[FMath::Min(i, 3)], *FormatSlotPercent(Bet->GetRarityShare(Rarity, Luck)));
		++i;
	}
	return FText::FromString(FString::Printf(TEXT("Item %s  Cash %s  None %s\n%s"), *FormatSlotPercent(Bet->GetItemChance()), *FormatSlotPercent(Bet->CashChance),
		*FormatSlotPercent(Bet->NothingChance), *Rarities));
}

FText UGSSlotMachineWidget::GetResultText() const
{
	return ResultText ? ResultText->GetText() : FText::GetEmpty();
}

FText UGSSlotMachineWidget::GetRunCashText() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	return FText::FromString(FString::Printf(TEXT("Run cash: %s"), *FormatSlotDollars(PS ? PS->GetRunCash() : 0)));
}

void UGSSlotMachineWidget::Refresh()
{
	if (!bScreenOpen)
	{
		return;
	}
	RunCashText->SetText(GetRunCashText());
	for (int32 i = 0; i < BetButtons.Num(); ++i)
	{
		const bool bExists = GetMachine() && i < GetMachine()->GetNumBets();
		BetButtons[i]->SetVisibility(bExists ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		BetButtons[i]->SetIsEnabled(IsBetEnabled(i) && !IsSpinning());
		BetTexts[i]->SetText(GetBetText(i));
		OddsTexts[i]->SetText(GetOddsText(i));
	}
}

void UGSSlotMachineWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime); // real time: widgets tick while the game is paused

	if (bScreenOpen)
	{
		if (!GetMachine())
		{
			HideScreen(); // the machine closed elsewhere (death, a new run)
			return;
		}
		if (IsSpinning())
		{
			SpinElapsed += InDeltaTime;
			SymbolTimer -= InDeltaTime;
			const bool bNewSymbols = SymbolTimer <= 0.f;
			if (bNewSymbols)
			{
				SymbolTimer = 0.06f;
			}
			// The reels stop one after another; the last at SpinDuration.
			for (int32 i = 0; i < ReelTexts.Num(); ++i)
			{
				const float StopAt = SpinDuration * (0.6f + 0.2f * i);
				if (SpinElapsed >= StopAt && FinalSymbols.IsValidIndex(i))
				{
					SetReel(i, FinalSymbols[i], FinalColors.IsValidIndex(i) ? FinalColors[i] : FLinearColor::Black);
				}
				else if (bNewSymbols)
				{
					SetReel(i, SlotReelSymbols[FMath::RandRange(0, UE_ARRAY_COUNT(SlotReelSymbols) - 1)], FLinearColor(0.3f, 0.3f, 0.3f)); // cosmetic
				}
			}
			if (SpinElapsed >= SpinDuration)
			{
				FinishSpin();
			}
		}
		return;
	}

	// The prompt: a machine in reach, the player alive and nothing else on screen.
	const APawn* Pawn = GetOwningPlayerPawn();
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	// Prompt 85: only while a machine is the nearest usable thing (what the Use input would use).
	const bool bShow = Pawn && !(Health && Health->IsDead()) && Cast<AGSSlotMachine>(UGSUseSubsystem::FindUsableFor(Pawn)) != nullptr;
	if (bShow != bPromptShown && PromptRoot)
	{
		bPromptShown = bShow;
		PromptRoot->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

bool UGSSlotMachineWidget::HandleSlotKey(const FKey& Key)
{
	if (!bScreenOpen)
	{
		return false;
	}
	if (CloseKeys.Contains(Key))
	{
		if (GetRealTime() < InputUnlockTime)
		{
			return true;
		}
		if (IsSpinning())
		{
			FinishSpin(); // first press: the result now
		}
		else
		{
			CloseScreen();
		}
		return true;
	}
	int32 Index = BetKeys.IndexOfByKey(Key);
	if (Index == INDEX_NONE)
	{
		Index = BetKeysAlt.IndexOfByKey(Key);
	}
	if (Index != INDEX_NONE)
	{
		TrySpin(Index);
		return true;
	}
	return false;
}

FReply UGSSlotMachineWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!InKeyEvent.IsRepeat() && HandleSlotKey(InKeyEvent.GetKey()))
	{
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UGSSlotMachineWidget::HandleBet0Clicked() { TrySpin(0); }
void UGSSlotMachineWidget::HandleBet1Clicked() { TrySpin(1); }
void UGSSlotMachineWidget::HandleBet2Clicked() { TrySpin(2); }
