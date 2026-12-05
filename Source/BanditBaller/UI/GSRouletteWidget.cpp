// BanditBaller

#include "GSRouletteWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GSHealthComponent.h"
#include "GSPlayerState.h"
#include "GSRouletteWheel.h"
#include "GSUsable.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FLinearColor RouletteRed(1.f, 0.22f, 0.18f);
	const FLinearColor RouletteBlackText(0.82f, 0.82f, 0.86f); // "black" pockets read on the dark panels
	const FLinearColor RouletteGreen(0.2f, 0.9f, 0.4f);
	const FLinearColor RouletteGold(1.f, 0.78f, 0.2f);
	const FLinearColor RouletteGrey(0.55f, 0.55f, 0.58f);

	UTextBlock* MakeRouletteText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color, const TCHAR* Style = TEXT("Bold"))
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(FText::FromString(Text));
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(Style, Size));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetJustification(ETextJustify::Center);
		return Block;
	}
}

bool UGSRouletteWidget::Initialize()
{
	const bool bOk = Super::Initialize();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildTree();
	}
	return bOk;
}

void UGSRouletteWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible); // never takes input
}

void UGSRouletteWidget::BuildTree()
{
	UWidgetTree* Tree = WidgetTree;
	UOverlay* Root = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("RouletteRoot"));
	Tree->RootWidget = Root;

	// The prompt, low in the middle (where the other casino prompts show; only one shows at a time).
	UBorder* Prompt = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptRoot"));
	Prompt->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	Prompt->SetPadding(FMargin(18.f, 8.f));
	PromptText = MakeRouletteText(Tree, TEXT("[E]  Spin the wheel"), 22, RouletteRed);
	Prompt->SetContent(PromptText);
	if (UOverlaySlot* PromptSlot = Root->AddChildToOverlay(Prompt))
	{
		PromptSlot->SetHorizontalAlignment(HAlign_Center);
		PromptSlot->SetVerticalAlignment(VAlign_Bottom);
		PromptSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 240.f));
	}
	PromptRoot = Prompt;

	// The spin tracker, top middle.
	UBorder* Tracker = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TrackerRoot"));
	Tracker->SetBrushColor(FLinearColor(0.09f, 0.01f, 0.01f, 0.82f));
	Tracker->SetPadding(FMargin(20.f, 10.f));
	USizeBox* TrackerSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	TrackerSize->SetMinDesiredWidth(360.f);
	Tracker->SetContent(TrackerSize);
	UVerticalBox* Column = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TrackerSize->SetContent(Column);
	TrackerPocket = MakeRouletteText(Tree, TEXT(""), 20, FLinearColor::White);
	TrackerTime = MakeRouletteText(Tree, TEXT(""), 18, RouletteGold);
	for (UWidget* Widget : { static_cast<UWidget*>(MakeRouletteText(Tree, TEXT("ROULETTE"), 20, RouletteRed)),
		static_cast<UWidget*>(MakeRouletteText(Tree, TEXT("Stand on red or black"), 18, FLinearColor::White, TEXT("Regular"))),
		static_cast<UWidget*>(TrackerPocket), static_cast<UWidget*>(TrackerTime) })
	{
		if (UVerticalBoxSlot* RowSlot = Column->AddChildToVerticalBox(Widget))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Center);
			RowSlot->SetPadding(FMargin(0.f, 1.f));
		}
	}
	if (UOverlaySlot* TrackerSlot = Root->AddChildToOverlay(Tracker))
	{
		TrackerSlot->SetHorizontalAlignment(HAlign_Center);
		TrackerSlot->SetVerticalAlignment(VAlign_Top);
		TrackerSlot->SetPadding(FMargin(0.f, 120.f, 0.f, 0.f));
	}
	TrackerRoot = Tracker;

	// The result pop-up, upper middle (below the bookie's).
	UBorder* Popup = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PopupRoot"));
	Popup->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.7f));
	Popup->SetPadding(FMargin(28.f, 12.f));
	UVerticalBox* PopupColumn = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Popup->SetContent(PopupColumn);
	PopupPocket = MakeRouletteText(Tree, TEXT(""), 34, FLinearColor::White);
	PopupText = MakeRouletteText(Tree, TEXT(""), 22, RouletteGold);
	for (UWidget* Widget : { static_cast<UWidget*>(PopupPocket), static_cast<UWidget*>(PopupText) })
	{
		if (UVerticalBoxSlot* RowSlot = PopupColumn->AddChildToVerticalBox(Widget))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Center);
			RowSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
	if (UOverlaySlot* PopupSlot = Root->AddChildToOverlay(Popup))
	{
		PopupSlot->SetHorizontalAlignment(HAlign_Center);
		PopupSlot->SetVerticalAlignment(VAlign_Top);
		PopupSlot->SetPadding(FMargin(0.f, 310.f, 0.f, 0.f));
	}
	PopupRoot = Popup;

	Prompt->SetVisibility(ESlateVisibility::Collapsed);
	Tracker->SetVisibility(ESlateVisibility::Collapsed);
	Popup->SetVisibility(ESlateVisibility::Collapsed);
}

AGSPlayerState* UGSRouletteWidget::GetGSPlayerState() const
{
	return GetOwningPlayerState<AGSPlayerState>();
}

double UGSRouletteWidget::GetRealTime() const
{
	return FPlatformTime::Seconds();
}

FLinearColor UGSRouletteWidget::GetPocketColor(const UGSRouletteSettings* Settings, int32 Pocket) const
{
	if (!Settings || Pocket == INDEX_NONE)
	{
		return RouletteGrey;
	}
	switch (Settings->GetPocketColor(Pocket))
	{
	case EGSRouletteColor::Red: return RouletteRed;
	case EGSRouletteColor::Black: return RouletteBlackText;
	default: return RouletteGreen;
	}
}

FText UGSRouletteWidget::GetPromptText() const
{
	return PromptText ? PromptText->GetText() : FText::GetEmpty();
}

FText UGSRouletteWidget::GetTrackerText() const
{
	return TrackerPocket ? FText::FromString(TrackerPocket->GetText().ToString() + TEXT(" / ") + TrackerTime->GetText().ToString()) : FText::GetEmpty();
}

FText UGSRouletteWidget::GetPopupText() const
{
	return PopupText ? FText::FromString(PopupPocket->GetText().ToString() + TEXT("\n") + PopupText->GetText().ToString()) : FText::GetEmpty();
}

void UGSRouletteWidget::RefreshPrompt()
{
	const APawn* Pawn = GetOwningPlayerPawn();
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	const AGSPlayerState* PS = GetGSPlayerState();
	const bool bCanUse = Pawn && !(Health && Health->IsDead()) && !(PS && PS->IsAnyCasinoScreenOpen());
	const AGSRouletteWheel* Wheel = bCanUse ? Cast<AGSRouletteWheel>(UGSUseSubsystem::FindUsableFor(Pawn)) : nullptr;
	const bool bShow = Wheel != nullptr;
	if (bShow)
	{
		const bool bAfford = Wheel->CanStartSpin(GetGSPlayerState());
		PromptText->SetText(FText::FromString(FString::Printf(TEXT("[E]  Spin the wheel: $%s%s"), *FText::AsNumber(Wheel->GetPrice()).ToString(),
			bAfford ? TEXT("") : TEXT("   (not enough run cash)"))));
		PromptText->SetColorAndOpacity(FSlateColor(bAfford ? RouletteRed : RouletteGrey));
	}
	if (bShow != bPromptShown && PromptRoot)
	{
		bPromptShown = bShow;
		PromptRoot->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UGSRouletteWidget::RefreshTracker()
{
	const AGSRouletteWheel* Wheel = AGSRouletteWheel::Get(GetWorld());
	const bool bShow = Wheel && Wheel->IsSpinning() && Wheel->GetBettor() == GetGSPlayerState();
	if (bShow != bTrackerShown && TrackerRoot)
	{
		bTrackerShown = bShow;
		TrackerRoot->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (!bShow)
	{
		return;
	}
	const UGSRouletteSettings* Settings = Wheel->GetSettings();
	const int32 Pocket = Wheel->GetPocketUnder(GetOwningPlayerPawn());
	TrackerPocket->SetText(FText::FromString(Pocket == INDEX_NONE ? FString(TEXT("You: off the wheel"))
		: FString::Printf(TEXT("You: %s"), *Settings->DescribePocket(Pocket).ToUpper())));
	TrackerPocket->SetColorAndOpacity(FSlateColor(GetPocketColor(Settings, Pocket)));
	TrackerTime->SetText(FText::FromString(FString::Printf(TEXT("%.1f s left"), Wheel->GetTimeLeft())));
}

void UGSRouletteWidget::ShowResult(const AGSRouletteWheel& Wheel, const FGSRouletteResult& Result)
{
	const UGSRouletteSettings* Settings = Wheel.GetSettings();
	if (!Settings || !PopupRoot)
	{
		return;
	}
	PopupPocket->SetText(FText::FromString(Settings->DescribePocket(Result.WinningPocket).ToUpper()));
	PopupPocket->SetColorAndOpacity(FSlateColor(GetPocketColor(Settings, Result.WinningPocket)));
	FString Items;
	EGSUpgradeRarity Best = EGSUpgradeRarity::Common;
	for (int32 i = 0; i < Result.Items.Num(); ++i)
	{
		const EGSUpgradeRarity Rarity = Result.Rarities.IsValidIndex(i) ? Result.Rarities[i] : EGSUpgradeRarity::Common;
		Best = static_cast<EGSUpgradeRarity>(FMath::Max(static_cast<uint8>(Best), static_cast<uint8>(Rarity)));
		Items += FString::Printf(TEXT("%s%s %s"), Items.IsEmpty() ? TEXT("") : TEXT(", "), *UGSUpgradeData::GetRarityName(Rarity).ToUpper(),
			Result.Items[i] ? *Result.Items[i]->DisplayName.ToString().ToUpper() : TEXT("?"));
	}
	if (Result.Cash > 0)
	{
		Items += FString::Printf(TEXT("%s$%s"), Items.IsEmpty() ? TEXT("") : TEXT(", "), *FText::AsNumber(Result.Cash).ToString());
	}
	FString Text;
	FLinearColor Color = RouletteGrey;
	if (Result.bJackpot)
	{
		Text = FString::Printf(TEXT("JACKPOT! YOU STOOD ON IT\n%s"), *Items);
		Color = RouletteGold;
	}
	else if (Result.bColorWin)
	{
		Text = FString::Printf(TEXT("%s WINS!\n%s"), *UGSRouletteSettings::GetColorName(Settings->GetPocketColor(Result.WinningPocket)).ToUpper(), *Items);
		const FLinearColor* RarityColor = RarityColors.Find(Best);
		Color = RarityColor ? *RarityColor : RouletteGold;
	}
	else
	{
		Text = FString::Printf(TEXT("NOTHING   (you were %s)"), *Result.Reason);
	}
	PopupText->SetText(FText::FromString(Text));
	PopupText->SetColorAndOpacity(FSlateColor(Color));
	PopupRoot->SetVisibility(ESlateVisibility::HitTestInvisible);
	PopupUntil = GetRealTime() + Settings->ResultPopupTime;
}

void UGSRouletteWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// The pop-up when a spin ends.
	if (const AGSRouletteWheel* Wheel = AGSRouletteWheel::Get(GetWorld()))
	{
		if (SeenWheel.Get() != Wheel)
		{
			SeenWheel = const_cast<AGSRouletteWheel*>(Wheel); // a new run's wheel
			SeenSpinsFinished = Wheel->GetSpinsFinished();
		}
		if (Wheel->GetSpinsFinished() > SeenSpinsFinished)
		{
			SeenSpinsFinished = Wheel->GetSpinsFinished();
			ShowResult(*Wheel, Wheel->GetLastResult());
		}
	}
	if (PopupUntil > 0.0 && GetRealTime() >= PopupUntil)
	{
		PopupUntil = 0.0;
		PopupRoot->SetVisibility(ESlateVisibility::Collapsed);
	}
	RefreshTracker();
	RefreshPrompt();
}
