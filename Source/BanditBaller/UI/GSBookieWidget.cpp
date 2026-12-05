// BanditBaller

#include "GSBookieWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "GSBookie.h"
#include "GSBookieBetComponent.h"
#include "GSBookieSettings.h"
#include "GSGameMode.h"
#include "GSHealthComponent.h"
#include "GSPlayerState.h"
#include "GSUsable.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor BookieViolet(0.72f, 0.45f, 1.f);
	const FLinearColor BookieGold(1.f, 0.78f, 0.2f);
	const FLinearColor BookieLost(1.f, 0.35f, 0.3f);

	UTextBlock* MakeBookieText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color, const TCHAR* Style = TEXT("Bold"))
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(FText::FromString(Text));
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(Style, Size));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(ETextJustify::Center);
		return Block;
	}

	FString FormatBookieDollars(int32 Amount)
	{
		return TEXT("$") + FText::AsNumber(Amount).ToString();
	}

	FString FormatBookieAmount(float Value, bool bCount)
	{
		return bCount ? FString::FromInt(FMath::FloorToInt(Value + KINDA_SMALL_NUMBER)) : FString::Printf(TEXT("%.1f"), Value);
	}
}

bool UGSBookieWidget::Initialize()
{
	const bool bOk = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return bOk;
}

void UGSBookieWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	if (PromptRoot)
	{
		PromptRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	HideScreen();
}

void UGSBookieWidget::BuildTree()
{
	UWidgetTree* Tree = WidgetTree;
	UOverlay* Root = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("BookieRoot"));
	Tree->RootWidget = Root;

	// The prompt, low in the middle (where the other casino prompts show; only one shows at a time).
	UBorder* Prompt = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptRoot"));
	Prompt->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Prompt->SetPadding(FMargin(18.f, 8.f));
	Prompt->SetContent(MakeBookieText(Tree, TEXT("[E]  Talk to the bookie"), 22, BookieViolet));
	if (UOverlaySlot* PromptSlot = Root->AddChildToOverlay(Prompt))
	{
		PromptSlot->SetHorizontalAlignment(HAlign_Center);
		PromptSlot->SetVerticalAlignment(VAlign_Bottom);
		PromptSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 240.f));
	}
	PromptRoot = Prompt;

	// The bet tracker, top right under the cash.
	UBorder* Tracker = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TrackerRoot"));
	Tracker->SetBrushColor(FLinearColor(0.05f, 0.01f, 0.09f, 0.8f));
	Tracker->SetPadding(FMargin(16.f, 10.f));
	USizeBox* TrackerSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	TrackerSize->SetWidthOverride(340.f);
	Tracker->SetContent(TrackerSize);
	UVerticalBox* TrackerColumn = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TrackerSize->SetContent(TrackerColumn);
	TrackerTitle = MakeBookieText(Tree, TEXT("BET"), 18, BookieViolet);
	TrackerDescription = MakeBookieText(Tree, TEXT(""), 14, FLinearColor::White, TEXT("Regular"));
	TrackerDescription->SetAutoWrapText(true);
	TrackerProgress = MakeBookieText(Tree, TEXT(""), 20, FLinearColor::White);
	TrackerBar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	TrackerBar->SetFillColorAndOpacity(BookieViolet);
	TrackerTime = MakeBookieText(Tree, TEXT(""), 16, BookieGold);
	for (UWidget* Widget : { static_cast<UWidget*>(TrackerTitle), static_cast<UWidget*>(TrackerDescription), static_cast<UWidget*>(TrackerProgress),
		static_cast<UWidget*>(TrackerBar), static_cast<UWidget*>(TrackerTime) })
	{
		if (UVerticalBoxSlot* TrackerSlot = TrackerColumn->AddChildToVerticalBox(Widget))
		{
			TrackerSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
	if (UOverlaySlot* TrackerSlot = Root->AddChildToOverlay(Tracker))
	{
		TrackerSlot->SetHorizontalAlignment(HAlign_Right);
		TrackerSlot->SetVerticalAlignment(VAlign_Top);
		TrackerSlot->SetPadding(FMargin(0.f, 90.f, 30.f, 0.f));
	}
	TrackerRoot = Tracker;

	// The won / lost pop-up, upper middle.
	UBorder* Popup = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PopupRoot"));
	Popup->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.65f));
	Popup->SetPadding(FMargin(26.f, 12.f));
	PopupText = MakeBookieText(Tree, TEXT(""), 30, BookieGold);
	Popup->SetContent(PopupText);
	if (UOverlaySlot* PopupSlot = Root->AddChildToOverlay(Popup))
	{
		PopupSlot->SetHorizontalAlignment(HAlign_Center);
		PopupSlot->SetVerticalAlignment(VAlign_Top);
		PopupSlot->SetPadding(FMargin(0.f, 230.f, 0.f, 0.f));
	}
	PopupRoot = Popup;

	// The screen.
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
	Panel->SetBrushColor(FLinearColor(0.06f, 0.02f, 0.1f, 0.97f));
	Panel->SetPadding(FMargin(32.f, 22.f));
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
	TitleText = MakeBookieText(Tree, TEXT("THE BOOKIE"), 32, BookieGold);
	AddRow(TitleText, 2.f);
	RunCashText = MakeBookieText(Tree, TEXT("Run cash: $0"), 20, FLinearColor::White, TEXT("Regular"));
	AddRow(RunCashText, 8.f);
	NoticeText = MakeBookieText(Tree, TEXT("Pick a bet"), 20, BookieViolet);
	NoticeText->SetAutoWrapText(true);
	AddRow(NoticeText, 12.f);

	UHorizontalBox* Offers = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Offers"));
	for (int32 i = 0; i < 3; ++i)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.3f, 0.16f, 0.42f, 1.f)); // dark cards: the rarity colours read on them
		USizeBox* Size = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetWidthOverride(270.f);
		Size->SetMinDesiredHeight(300.f);
		UVerticalBox* Content = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UTextBlock* Stake = MakeBookieText(Tree, TEXT(""), 20, FLinearColor::White);
		USizeBox* IconSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		IconSize->SetWidthOverride(72.f);
		IconSize->SetHeightOverride(72.f);
		UImage* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass());
		IconSize->SetContent(Icon);
		UTextBlock* ItemText = MakeBookieText(Tree, TEXT(""), 18, FLinearColor::White);
		ItemText->SetAutoWrapText(true);
		UTextBlock* Challenge = MakeBookieText(Tree, TEXT(""), 18, BookieGold);
		UTextBlock* Description = MakeBookieText(Tree, TEXT(""), 14, FLinearColor(0.88f, 0.85f, 0.92f), TEXT("Regular"));
		Description->SetAutoWrapText(true);
		auto AddToCard = [Content](UWidget* Widget, float Bottom)
		{
			if (UVerticalBoxSlot* CardSlot = Content->AddChildToVerticalBox(Widget))
			{
				CardSlot->SetHorizontalAlignment(HAlign_Center);
				CardSlot->SetPadding(FMargin(4.f, 0.f, 4.f, Bottom));
			}
		};
		AddToCard(Stake, 8.f);
		AddToCard(IconSize, 6.f);
		AddToCard(ItemText, 10.f);
		AddToCard(Challenge, 4.f);
		AddToCard(Description, 0.f);
		Size->SetContent(Content);
		Button->AddChild(Size);
		if (UHorizontalBoxSlot* OfferSlot = Offers->AddChildToHorizontalBox(Button))
		{
			OfferSlot->SetPadding(FMargin(8.f, 0.f));
		}
		OfferButtons.Add(Button);
		OfferStakeTexts.Add(Stake);
		OfferIcons.Add(Icon);
		OfferItemTexts.Add(ItemText);
		OfferChallengeTexts.Add(Challenge);
		OfferDescriptionTexts.Add(Description);
	}
	OfferButtons[0]->OnClicked.AddDynamic(this, &UGSBookieWidget::HandleTake0Clicked);
	OfferButtons[1]->OnClicked.AddDynamic(this, &UGSBookieWidget::HandleTake1Clicked);
	OfferButtons[2]->OnClicked.AddDynamic(this, &UGSBookieWidget::HandleTake2Clicked);
	AddRow(Offers, 14.f);
	OffersRow = Offers;
	AddRow(MakeBookieText(Tree, TEXT("1 / 2 / 3: take a bet     E or Esc: leave"), 14, FLinearColor(0.7f, 0.68f, 0.75f), TEXT("Regular")), 0.f);

	Prompt->SetVisibility(ESlateVisibility::Collapsed);
	Tracker->SetVisibility(ESlateVisibility::Collapsed);
	Popup->SetVisibility(ESlateVisibility::Collapsed);
	Screen->SetVisibility(ESlateVisibility::Collapsed);
}

AGSPlayerState* UGSBookieWidget::GetGSPlayerState() const
{
	return GetOwningPlayerState<AGSPlayerState>();
}

AGSBookie* UGSBookieWidget::GetBookie() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	return PS ? PS->GetActiveBookie() : nullptr;
}

UGSBookieBetComponent* UGSBookieWidget::GetBets() const
{
	const AGSPlayerState* PS = GetGSPlayerState();
	return PS ? PS->GetBookieBetComponent() : nullptr;
}

double UGSBookieWidget::GetRealTime() const
{
	return FPlatformTime::Seconds();
}

bool UGSBookieWidget::OpenScreen()
{
	AGSBookie* Bookie = GetBookie();
	if (!Bookie || !ScreenRoot)
	{
		return false;
	}
	bScreenOpen = true;
	InputUnlockTime = GetRealTime() + InputLockDuration;
	TitleText->SetText(FText::FromString(FString::Printf(TEXT("THE BOOKIE  -  %s"), *Bookie->Describe().ToUpper())));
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

void UGSBookieWidget::CloseScreen()
{
	UWorld* World = GetWorld();
	if (AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr)
	{
		GameMode->CloseBookie(GetGSPlayerState());
	}
	HideScreen();
}

void UGSBookieWidget::HideScreen()
{
	const bool bWasOpen = bScreenOpen;
	bScreenOpen = false;
	if (ScreenRoot)
	{
		ScreenRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible); // stays on screen (prompt, tracker, pop-up), lets input through
	if (bWasOpen)
	{
		if (APlayerController* PC = GetOwningPlayer())
		{
			PC->SetInputMode(FInputModeGameOnly());
			PC->SetShowMouseCursor(false);
		}
	}
}

bool UGSBookieWidget::IsOfferEnabled(int32 Tier) const
{
	const AGSBookie* Bookie = GetBookie();
	return Bookie && Bookie->CanTakeBet(GetGSPlayerState(), Tier);
}

bool UGSBookieWidget::TryTake(int32 Tier)
{
	AGSBookie* Bookie = GetBookie();
	if (!bScreenOpen || !Bookie || GetRealTime() < InputUnlockTime || !Bookie->TakeBet(GetGSPlayerState(), Tier))
	{
		return false;
	}
	CloseScreen(); // the bet runs in the world: the game unpauses
	RefreshTracker();
	return true;
}

void UGSBookieWidget::Refresh()
{
	const AGSBookie* Bookie = GetBookie();
	const UGSBookieSettings* Settings = Bookie ? Bookie->GetSettings() : nullptr;
	if (!bScreenOpen || !Bookie || !Settings)
	{
		return;
	}
	const AGSPlayerState* PS = GetGSPlayerState();
	RunCashText->SetText(FText::FromString(FString::Printf(TEXT("Run cash: %s"), *FormatBookieDollars(PS ? PS->GetRunCash() : 0))));
	const UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	const bool bBetRunning = GameMode && GameMode->IsAnyBookieBetRunning();
	NoticeText->SetText(FText::FromString(bBetRunning ? TEXT("\"You've got a bet running. Come back when it's settled.\"") : TEXT("Pick a bet")));
	OffersRow->SetVisibility(bBetRunning ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	for (int32 i = 0; i < OfferButtons.Num(); ++i)
	{
		const FGSBookieOffer* Offer = Bookie->GetOffer(i);
		const FGSBookieTier* Tier = Settings->GetTier(i);
		const FGSBookieChallengeDef* Def = Offer ? Settings->GetChallenge(Offer->Challenge) : nullptr;
		const bool bExists = Offer && Tier;
		OfferButtons[i]->SetVisibility(bExists ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!bExists)
		{
			continue;
		}
		OfferButtons[i]->SetIsEnabled(IsOfferEnabled(i));
		OfferStakeTexts[i]->SetText(FText::FromString(FString::Printf(TEXT("%d  %s  %s"), i + 1, *Tier->Name.ToString().ToUpper(),
			*FormatBookieDollars(Bookie->GetTierPrice(i)))));
		const UGSUpgradeData* Item = Offer->Item;
		UTexture2D* IconTexture = Item ? Item->Icon.LoadSynchronous() : nullptr;
		OfferIcons[i]->SetBrushFromTexture(IconTexture);
		OfferIcons[i]->SetVisibility(IconTexture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		const FLinearColor* RarityColor = RarityColors.Find(Offer->Rarity);
		OfferItemTexts[i]->SetText(FText::FromString(Item ? FString::Printf(TEXT("%s\n%s"), *Item->DisplayName.ToString().ToUpper(),
			*UGSUpgradeData::GetRarityName(Offer->Rarity).ToUpper()) : FString(TEXT("NOTHING TO WIN"))));
		OfferItemTexts[i]->SetColorAndOpacity(FSlateColor(RarityColor ? *RarityColor : FLinearColor::White));
		OfferChallengeTexts[i]->SetText(Def ? Def->DisplayName : FText::GetEmpty());
		OfferDescriptionTexts[i]->SetText(Bookie->DescribeOffer(i));
	}
}

void UGSBookieWidget::RefreshTracker()
{
	const UGSBookieBetComponent* Bets = GetBets();
	const bool bShow = Bets && Bets->IsBetRunning() && Bets->GetChallenge();
	if (bShow != bTrackerShown && TrackerRoot)
	{
		bTrackerShown = bShow;
		TrackerRoot->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (!bShow)
	{
		return;
	}
	const UGSBookieChallenge* Challenge = Bets->GetChallenge();
	const FGSBookieChallengeDef& Def = Challenge->GetDef();
	const FGSBookieOffer& Offer = Bets->GetOffer();
	const FGSBookieChallengeNumbers* Numbers = Def.GetNumbers(Offer.Tier);
	const TCHAR* TierNames[] = { TEXT("EASY"), TEXT("MEDIUM"), TEXT("HARD") };
	TrackerTitle->SetText(FText::FromString(FString::Printf(TEXT("BET: %s (%s)"), *Def.DisplayName.ToString().ToUpper(),
		Offer.Tier >= 0 && Offer.Tier < 3 ? TierNames[Offer.Tier] : TEXT("?"))));
	TrackerDescription->SetText(Numbers ? UGSBookieChallenge::Describe(Def, *Numbers, Challenge->GetTarget()) : FText::GetEmpty());
	const bool bCount = Challenge->IsCountTarget();
	TrackerProgress->SetText(FText::FromString(FString::Printf(TEXT("%s / %s %s"), *FormatBookieAmount(Challenge->GetProgress(), bCount),
		*FormatBookieAmount(Challenge->GetTarget(), bCount), *Def.ProgressUnit.ToString())));
	TrackerBar->SetPercent(Challenge->GetTarget() > 0.f ? FMath::Clamp(Challenge->GetProgress() / Challenge->GetTarget(), 0.f, 1.f) : 0.f);
	TrackerTime->SetText(FText::FromString(FString::Printf(TEXT("%.1f s left   prize: %s %s"), Bets->GetTimeLeft(),
		*UGSUpgradeData::GetRarityName(Offer.Rarity).ToUpper(), Offer.Item ? *Offer.Item->DisplayName.ToString().ToUpper() : TEXT("?"))));
}

void UGSBookieWidget::ShowPopup(const FString& Text, const FLinearColor& Color)
{
	if (!PopupRoot)
	{
		return;
	}
	const AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	const UGSBookieSettings* Settings = GameMode ? GameMode->GetBookieSettings() : nullptr;
	PopupText->SetText(FText::FromString(Text));
	PopupText->SetColorAndOpacity(FSlateColor(Color));
	PopupRoot->SetVisibility(ESlateVisibility::HitTestInvisible);
	PopupUntil = GetRealTime() + (Settings ? Settings->ResultPopupTime : 3.f);
}

FText UGSBookieWidget::GetPopupText() const
{
	return PopupText ? PopupText->GetText() : FText::GetEmpty();
}

FText UGSBookieWidget::GetTrackerText() const
{
	return TrackerProgress ? TrackerProgress->GetText() : FText::GetEmpty();
}

void UGSBookieWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// The pop-up when a bet ends (won or lost), and its end.
	if (const UGSBookieBetComponent* Bets = GetBets())
	{
		if (Bets->GetBetsEnded() < SeenBetsEnded)
		{
			SeenBetsEnded = Bets->GetBetsEnded(); // a new run
		}
		if (Bets->GetBetsEnded() > SeenBetsEnded)
		{
			SeenBetsEnded = Bets->GetBetsEnded();
			const FGSBookieBetResult& Result = Bets->GetLastResult();
			if (Result.bWon)
			{
				const FString Prize = Result.CashWon > 0 ? FormatBookieDollars(Result.CashWon)
					: FString::Printf(TEXT("%s %s"), *UGSUpgradeData::GetRarityName(Result.Offer.Rarity).ToUpper(),
						Result.Offer.Item ? *Result.Offer.Item->DisplayName.ToString().ToUpper() : TEXT(""));
				const FLinearColor* Color = RarityColors.Find(Result.Offer.Rarity);
				ShowPopup(FString::Printf(TEXT("BET WON!   %s"), *Prize), Color ? *Color : BookieGold);
			}
			else
			{
				ShowPopup(FString::Printf(TEXT("BET LOST   -%s   (%s)"), *FormatBookieDollars(Result.Stake), *Result.Reason), BookieLost);
			}
		}
	}
	if (PopupUntil > 0.0 && GetRealTime() >= PopupUntil)
	{
		PopupUntil = 0.0;
		PopupRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	RefreshTracker();

	if (bScreenOpen)
	{
		if (!GetBookie())
		{
			HideScreen(); // closed elsewhere (death, a new run)
		}
		else
		{
			Refresh(); // run cash and the bet-running notice can change
		}
		return;
	}

	const APawn* Pawn = GetOwningPlayerPawn();
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	const bool bShow = Pawn && !(Health && Health->IsDead()) && Cast<AGSBookie>(UGSUseSubsystem::FindUsableFor(Pawn)) != nullptr;
	if (bShow != bPromptShown && PromptRoot)
	{
		bPromptShown = bShow;
		PromptRoot->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

bool UGSBookieWidget::HandleBookieKey(const FKey& Key)
{
	if (!bScreenOpen)
	{
		return false;
	}
	if (GetRealTime() < InputUnlockTime)
	{
		return CloseKeys.Contains(Key) || TakeKeys.Contains(Key);
	}
	if (CloseKeys.Contains(Key))
	{
		CloseScreen();
		return true;
	}
	int32 Index = TakeKeys.IndexOfByKey(Key);
	if (Index == INDEX_NONE)
	{
		Index = TakeKeysAlt.IndexOfByKey(Key);
	}
	if (Index == INDEX_NONE)
	{
		Index = TakeKeysGamepad.IndexOfByKey(Key);
	}
	if (Index != INDEX_NONE)
	{
		TryTake(Index);
		return true;
	}
	return false;
}

FReply UGSBookieWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!InKeyEvent.IsRepeat() && HandleBookieKey(InKeyEvent.GetKey()))
	{
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UGSBookieWidget::HandleTake0Clicked() { TryTake(0); }
void UGSBookieWidget::HandleTake1Clicked() { TryTake(1); }
void UGSBookieWidget::HandleTake2Clicked() { TryTake(2); }
