// BanditBaller

#include "GSBlackjackTable.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GSAttributeSet.h"
#include "GSGameMode.h"
#include "GSGameState.h"
#include "GSItemComponent.h"
#include "GSItemPool.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSRunRandom.h"
#include "GSRunStats.h"
#include "GSSlotMachineSettings.h"
#include "GSUpgradeData.h"

namespace
{
	bool GBlackjackMarkersShown = false;

	/** SetNextDeckForTest's cards (used by the next deal, then cleared). */
	TArray<uint8> GBlackjackNextDeck;

	FString DescribeBlackjackCards(const TArray<uint8>& Cards, int32 Shown = -1)
	{
		FString Text;
		for (int32 i = 0; i < Cards.Num(); ++i)
		{
			Text += (i > 0 ? TEXT(" ") : TEXT("")) + (Shown >= 0 && i >= Shown ? FString(TEXT("??")) : GSBlackjack::GetCardName(Cards[i]));
		}
		return Text;
	}
}

AGSBlackjackTable::AGSBlackjackTable()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	SetCanBeDamaged(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	TableMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TableMesh"));
	TableMesh->SetupAttachment(Root);
	TableMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TableMesh->SetCanEverAffectNavigation(false);
	TableMesh->SetGenerateOverlapEvents(false);

	DealerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DealerMesh"));
	DealerMesh->SetupAttachment(Root);
	DealerMesh->SetRelativeLocation(FVector(-75.f, 0.f, 0.f));
	DealerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DealerMesh->SetCanEverAffectNavigation(false);
	DealerMesh->SetGenerateOverlapEvents(false);

	// The table spans x -48..82 and y -122..122 (cm); the dealer stands at x -75. One box blocks both.
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->SetRelativeLocation(FVector(-10.f, 0.f, 60.f));
	Blocker->SetBoxExtent(FVector(95.f, 124.f, 60.f));
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Blocker->SetCanEverAffectNavigation(false);
	Blocker->SetGenerateOverlapEvents(false);

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(Root);
	BeaconMesh->SetRelativeLocation(FVector(-135.f, 0.f, 0.f));
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconMesh->SetCanEverAffectNavigation(false);
	BeaconMesh->SetCastShadow(false);
	BeaconMesh->SetRelativeScale3D(FVector(2.5f, 2.5f, 1.f)); // a 50 cm neon column, 16 m tall

	DiamondMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DiamondMesh"));
	DiamondMesh->SetupAttachment(Root);
	DiamondMesh->SetRelativeLocation(FVector(-135.f, 0.f, 1600.f + 160.f));
	DiamondMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DiamondMesh->SetCanEverAffectNavigation(false);
	DiamondMesh->SetCastShadow(false);
	DiamondMesh->SetRelativeScale3D(FVector(1.5f));

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(80.f, 0.f, 260.f));
	Glow->SetLightColor(FLinearColor(0.8f, 0.92f, 1.f));
	Glow->SetIntensity(8000.f);
	Glow->SetAttenuationRadius(900.f);
	Glow->SetCastShadows(false);
}

void AGSBlackjackTable::InitTable(const UGSBlackjackSettings* InSettings, const AGSEventSpot* InSpot, int32 InIndex)
{
	Settings = InSettings;
	Spot = InSpot;
	TableIndex = InIndex;
	Quarter = InSpot ? InSpot->GetQuarter() : EGSQuarter::Diamonds;
	StakePrices.Reset();
	StakeDeals.Reset();
	Deal = FGSBlackjackDeal();
	if (InSettings)
	{
		for (const FGSBlackjackStake& Stake : InSettings->Stakes)
		{
			StakePrices.Add(FMath::Max(Stake.StartPrice, 1));
			StakeDeals.Add(0);
		}
	}
}

FString AGSBlackjackTable::Describe() const
{
	return FString::Printf(TEXT("Table %d (%s)"), TableIndex, *AGSEventSpot::GetQuarterName(Quarter));
}

void AGSBlackjackTable::BeginPlay()
{
	Super::BeginPlay();
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Register(this);
	}
}

void AGSBlackjackTable::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Unregister(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AGSBlackjackTable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (DiamondMesh)
	{
		DiamondMesh->AddLocalRotation(FRotator(0.f, DiamondTurnSpeed * DeltaSeconds, 0.f)); // cosmetic
	}
#if ENABLE_DRAW_DEBUG
	if (GBlackjackMarkersShown)
	{
		const FVector L = GetActorLocation();
		const FColor Color = FColor(205, 235, 255);
		DrawDebugCylinder(GetWorld(), L, L + FVector(0.f, 0.f, 3000.f), 400.f, 16, Color, false, -1.f, 0, 10.f);
		FString Prices;
		for (int32 i = 0; i < StakePrices.Num(); ++i)
		{
			Prices += FString::Printf(TEXT("%s$%d"), i > 0 ? TEXT(" / ") : TEXT(""), StakePrices[i]);
		}
		DrawDebugString(GetWorld(), L + FVector(0.f, 0.f, 3200.f), FString::Printf(TEXT("Blackjack %s  %s"), *Describe(), *Prices), nullptr, Color, 0.f, true, 1.6f);
	}
#endif
}

bool AGSBlackjackTable::IsInUseRange(const APawn* Pawn) const
{
	if (!Pawn || !Settings)
	{
		return false;
	}
	const FVector Delta = Pawn->GetActorLocation() - GetActorLocation();
	return Delta.Size2D() <= Settings->UseRadius && FMath::Abs(Delta.Z) <= Settings->UseHeight;
}

bool AGSBlackjackTable::UseBy(AGSPlayerController* Controller)
{
	return Controller && Controller->UseBlackjackTable(this);
}

int32 AGSBlackjackTable::GetDealerShownTotal() const
{
	if (Deal.bHoleRevealed || Deal.DealerCards.Num() < 2)
	{
		return GSBlackjack::GetTotal(Deal.DealerCards);
	}
	return GSBlackjack::GetTotal({ Deal.DealerCards[0] });
}

bool AGSBlackjackTable::CanStartDeal(const AGSPlayerState* Player, int32 StakeIndex) const
{
	return Player && Settings && !Deal.IsInProgress() && StakePrices.IsValidIndex(StakeIndex) && StakePrices[StakeIndex] <= Player->GetRunCash();
}

uint8 AGSBlackjackTable::DrawCard()
{
	if (!Deal.Deck.IsValidIndex(Deal.NextCard))
	{
		// Never in a real deal (52 cards are plenty); a second shuffled deck keeps it safe.
		TArray<uint8> More = GSBlackjack::MakeDeck();
		GSBlackjack::Shuffle(More, UGSRunRandom::GetStream(this));
		Deal.Deck.Append(More);
	}
	return Deal.Deck[Deal.NextCard++];
}

void AGSBlackjackTable::CheckHandAfterCard(FGSBlackjackHand& Hand)
{
	const int32 Total = GSBlackjack::GetTotal(Hand.Cards);
	if (Total > 21)
	{
		Hand.Outcome = EGSBlackjackOutcome::Bust;
		Hand.bDone = true;
	}
	else if (Total == 21)
	{
		Hand.bDone = true; // nothing to gain by drawing on 21
	}
}

bool AGSBlackjackTable::StartDeal(AGSPlayerState* Player, int32 StakeIndex)
{
	if (!HasAuthority() || !CanStartDeal(Player, StakeIndex))
	{
		return false;
	}
	const int32 Price = StakePrices[StakeIndex];
	const FString StakeName = Settings->Stakes[StakeIndex].Name.ToString();
	if (!Player->TrySpendRunCash(Price, TEXT("Blackjack")))
	{
		UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s: %s stake $%d refused (run cash $%d)."), *Describe(), *StakeName, Price, Player->GetRunCash());
		return false;
	}
	StakePrices[StakeIndex] = Settings->GetRaisedPrice(Price); // this table, this stake only
	++StakeDeals[StakeIndex];

	Deal = FGSBlackjackDeal();
	Deal.Phase = EGSBlackjackPhase::PlayerTurn;
	Deal.StakeIndex = StakeIndex;
	Deal.Price = Price;

	// A fresh 52-card deck on the run stream. Luck never touches it.
	Deal.Deck = GSBlackjack::MakeDeck();
	GSBlackjack::Shuffle(Deal.Deck, UGSRunRandom::GetStream(this));
	if (GBlackjackNextDeck.Num() > 0)
	{
		for (const uint8 Card : GBlackjackNextDeck)
		{
			Deal.Deck.RemoveSingle(Card);
		}
		Deal.Deck.Insert(GBlackjackNextDeck, 0);
		UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s: the test's deck: %s ..."), *Describe(), *DescribeBlackjackCards(GBlackjackNextDeck));
		GBlackjackNextDeck.Reset();
	}

	FGSBlackjackHand& Hand = Deal.Hands.AddDefaulted_GetRef();
	Hand.Stake = Price;
	Hand.Cards.Add(DrawCard());
	Deal.DealerCards.Add(DrawCard());
	Hand.Cards.Add(DrawCard());
	Deal.DealerCards.Add(DrawCard());

	if (const AGSGameState* GS = GetWorld()->GetGameState<AGSGameState>())
	{
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->RecordBlackjackStake(Price, true);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s: %s deal $%d (deal %d of this stake); next %s price $%d; run cash $%d; %s"),
		*Describe(), *StakeName, Price, StakeDeals[StakeIndex], *StakeName, StakePrices[StakeIndex], Player->GetRunCash(), *DescribeDeal());

	// A natural on either side ends the deal at once.
	Deal.bDealerNatural = GSBlackjack::IsNaturalPair(Deal.DealerCards);
	if (Deal.bDealerNatural || GSBlackjack::IsNaturalPair(Hand.Cards))
	{
		Hand.bDone = true;
		FinishDeal(Player, false);
	}
	return true;
}

bool AGSBlackjackTable::CanMove(const AGSPlayerState* Player, EGSBlackjackMove Move) const
{
	if (!Player || !Deal.IsInProgress() || !Deal.Hands.IsValidIndex(Deal.ActiveHand))
	{
		return false;
	}
	const FGSBlackjackHand& Hand = Deal.Hands[Deal.ActiveHand];
	if (Hand.bDone)
	{
		return false;
	}
	const bool bAfford = Deal.Price <= Player->GetRunCash();
	switch (Move)
	{
	case EGSBlackjackMove::Hit:
	case EGSBlackjackMove::Stand:
		return true;
	case EGSBlackjackMove::Double:
		return bAfford && Hand.Cards.Num() == 2 && !Hand.bDoubled;
	case EGSBlackjackMove::Split:
		return bAfford && !Deal.bSplitUsed && Deal.Hands.Num() == 1 && Hand.Cards.Num() == 2
			&& GSBlackjack::GetRank(Hand.Cards[0]) == GSBlackjack::GetRank(Hand.Cards[1]);
	default:
		return false;
	}
}

bool AGSBlackjackTable::PayExtraStake(AGSPlayerState* Player, const TCHAR* What)
{
	if (!Player->TrySpendRunCash(Deal.Price, TEXT("Blackjack")))
	{
		return false;
	}
	if (const AGSGameState* GS = GetWorld()->GetGameState<AGSGameState>())
	{
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->RecordBlackjackStake(Deal.Price, false);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s: %s for $%d (run cash $%d)."), *Describe(), What, Deal.Price, Player->GetRunCash());
	return true;
}

bool AGSBlackjackTable::MakeMove(AGSPlayerState* Player, EGSBlackjackMove Move)
{
	if (!HasAuthority() || !CanMove(Player, Move))
	{
		return false;
	}
	const int32 Index = Deal.ActiveHand;
	switch (Move)
	{
	case EGSBlackjackMove::Hit:
	{
		FGSBlackjackHand& Hand = Deal.Hands[Index];
		Hand.Cards.Add(DrawCard());
		CheckHandAfterCard(Hand);
		break;
	}
	case EGSBlackjackMove::Stand:
		Deal.Hands[Index].bDone = true;
		break;
	case EGSBlackjackMove::Double:
	{
		if (!PayExtraStake(Player, TEXT("double down")))
		{
			return false;
		}
		FGSBlackjackHand& Hand = Deal.Hands[Index];
		Hand.Stake += Deal.Price;
		Hand.bDoubled = true;
		Hand.Cards.Add(DrawCard());
		CheckHandAfterCard(Hand);
		Hand.bDone = true; // exactly one card
		break;
	}
	case EGSBlackjackMove::Split:
	{
		if (!PayExtraStake(Player, TEXT("split")))
		{
			return false;
		}
		Deal.bSplitUsed = true;
		FGSBlackjackHand Second;
		Second.Stake = Deal.Price;
		Second.bFromSplit = true;
		Second.Cards.Add(Deal.Hands[Index].Cards.Pop());
		Deal.Hands[Index].bFromSplit = true;
		Deal.Hands.Insert(Second, Index + 1);
		const bool bAces = GSBlackjack::GetRank(Deal.Hands[Index].Cards[0]) == 1;
		// Each hand gets its second card now, the first hand's first.
		for (const int32 HandIndex : { Index, Index + 1 })
		{
			FGSBlackjackHand& Hand = Deal.Hands[HandIndex];
			Hand.Cards.Add(DrawCard());
			CheckHandAfterCard(Hand);
			Hand.bDone |= bAces; // split aces get one card each and stand
		}
		break;
	}
	default:
		return false;
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s: %s on hand %d -> %s"), *Describe(),
		*StaticEnum<EGSBlackjackMove>()->GetNameStringByValue(static_cast<int64>(Move)), Index + 1, *DescribeDeal());
	if (Deal.Hands[Deal.ActiveHand].bDone)
	{
		AdvanceHand(Player);
	}
	return true;
}

void AGSBlackjackTable::AdvanceHand(AGSPlayerState* Player)
{
	for (int32 i = Deal.ActiveHand + 1; i < Deal.Hands.Num(); ++i)
	{
		if (!Deal.Hands[i].bDone)
		{
			Deal.ActiveHand = i;
			return;
		}
	}
	FinishDeal(Player, true);
}

EGSUpgradeRarity AGSBlackjackTable::RollPrizeRarity(FRandomStream& Stream, const UGSSlotMachineSettings* SlotSettings, int32 SlotBet, float Luck, int32 StepsUp)
{
	const EGSUpgradeRarity Rolled = SlotSettings ? SlotSettings->RollRarity(Stream, SlotBet, Luck) : EGSUpgradeRarity::Common;
	return GSBlackjack::RaiseRarity(Rolled, StepsUp);
}

void AGSBlackjackTable::FinishDeal(AGSPlayerState* Player, bool bDrawCards)
{
	Deal.bHoleRevealed = true;
	const bool bAnyLive = Deal.Hands.ContainsByPredicate([](const FGSBlackjackHand& Hand) { return Hand.Outcome != EGSBlackjackOutcome::Bust; });
	if (bDrawCards && bAnyLive)
	{
		// The dealer draws to DealerStandsOn and stands on every total from it, soft ones included.
		while (GSBlackjack::GetTotal(Deal.DealerCards) < Settings->DealerStandsOn)
		{
			Deal.DealerCards.Add(DrawCard());
		}
	}
	const int32 DealerTotal = GSBlackjack::GetTotal(Deal.DealerCards);
	const bool bDealerBust = DealerTotal > 21;

	// Each hand is paid on its own.
	FRandomStream& Stream = UGSRunRandom::GetStream(this);
	const AGSGameMode* GameMode = GetWorld()->GetAuthGameMode<AGSGameMode>();
	const UGSItemPool* Pool = GameMode ? GameMode->GetItemPool() : nullptr;
	const UGSSlotMachineSettings* SlotSettings = GameMode ? GameMode->GetSlotMachineSettings() : nullptr;
	UGSItemComponent* Items = Player ? Player->GetItemComponent() : nullptr;
	const UAbilitySystemComponent* ASC = Player ? Player->GetAbilitySystemComponent() : nullptr;
	const float Luck = ASC ? FMath::Max(ASC->GetNumericAttribute(UGSAttributeSet::GetLuckAttribute()), 0.f) : 0.f;
	const FGSBlackjackStake* Stake = Settings->GetStake(Deal.StakeIndex);
	const int32 SlotBet = Stake ? Stake->SlotBetForRarity : Deal.StakeIndex;
	int32 CashTotal = 0;
	int32 ItemTotal = 0;
	FString Paid;
	for (int32 h = 0; h < Deal.Hands.Num(); ++h)
	{
		FGSBlackjackHand& Hand = Deal.Hands[h];
		Hand.bDone = true;
		if (Hand.Outcome != EGSBlackjackOutcome::Bust)
		{
			const bool bNatural = !Hand.bFromSplit && GSBlackjack::IsNaturalPair(Hand.Cards);
			const int32 Total = GSBlackjack::GetTotal(Hand.Cards);
			if (Deal.bDealerNatural)
			{
				Hand.Outcome = bNatural ? EGSBlackjackOutcome::Push : EGSBlackjackOutcome::Lose;
			}
			else if (bNatural)
			{
				Hand.Outcome = EGSBlackjackOutcome::Natural;
			}
			else if (bDealerBust || Total > DealerTotal)
			{
				Hand.Outcome = EGSBlackjackOutcome::Win;
			}
			else
			{
				Hand.Outcome = Total == DealerTotal ? EGSBlackjackOutcome::Push : EGSBlackjackOutcome::Lose;
			}
		}

		int32 Prizes = 0;
		switch (Hand.Outcome)
		{
		case EGSBlackjackOutcome::Natural:
			Hand.CashBack = FMath::RoundToInt(static_cast<float>(Hand.Stake) * Settings->NaturalCashMultiplier);
			Prizes = Settings->WinItems;
			break;
		case EGSBlackjackOutcome::Win:
			Prizes = Hand.bDoubled ? Settings->DoubledWinItems : Settings->WinItems;
			break;
		case EGSBlackjackOutcome::Push:
			Hand.CashBack = Hand.Stake;
			break;
		default:
			break;
		}
		for (int32 p = 0; p < Prizes; ++p)
		{
			// Each item rolled on its own: a slot spin's rarity at the same stake, raised a step.
			FGSBlackjackPrize Prize;
			Prize.Rarity = RollPrizeRarity(Stream, SlotSettings, SlotBet, Luck, Settings->RarityStepsUp);
			const UGSUpgradeData* Item = Pool && Items ? Pool->PickPrize(Stream, *Items, Prize.Rarity, &Prize.bFirstItem) : nullptr;
			Prize.Value = Item ? Items->GrantItem(Item, Prize.Rarity, TEXT("Blackjack")) : 0.f;
			if (Item && Prize.Value > 0.f)
			{
				Prize.Item = Item;
				Hand.Prizes.Add(Prize);
			}
			else
			{
				// Nothing left to win (every item at its limit): run cash instead.
				Hand.CashBack += FMath::RoundToInt(static_cast<float>(Deal.Price) * Settings->NoItemCashMultiplier);
				UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s: no item can be given at %s; paid as cash."), *Describe(), *UGSUpgradeData::GetRarityName(Prize.Rarity));
			}
		}
		if (Hand.CashBack > 0 && Player)
		{
			Player->AddRunCash(Hand.CashBack, TEXT("Blackjack"));
		}
		CashTotal += Hand.CashBack;
		ItemTotal += Hand.Prizes.Num();
		FString Won;
		for (const FGSBlackjackPrize& Prize : Hand.Prizes)
		{
			Won += FString::Printf(TEXT(", %s%s %s (%s)"), Prize.bFirstItem ? TEXT("first item ") : TEXT(""), *UGSUpgradeData::GetRarityName(Prize.Rarity),
				*GetNameSafe(Prize.Item), *Prize.Item->FormatValue(Prize.Value));
		}
		Paid += FString::Printf(TEXT("%shand %d %s%s%s"), h > 0 ? TEXT("; ") : TEXT(""), h + 1, *GSBlackjack::GetOutcomeName(Hand.Outcome),
			Hand.CashBack > 0 ? *FString::Printf(TEXT(", $%d back"), Hand.CashBack) : TEXT(""), *Won);
	}
	Deal.Phase = EGSBlackjackPhase::Finished;

	if (const AGSGameState* GS = GetWorld()->GetGameState<AGSGameState>())
	{
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->RecordBlackjackPayout(CashTotal, ItemTotal);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s: %s (Luck %.2f) -> %s; run cash $%d"), *Describe(), *DescribeDeal(), Luck, *Paid,
		Player ? Player->GetRunCash() : 0);
}

void AGSBlackjackTable::AbandonDeal()
{
	if (Deal.IsInProgress())
	{
		UE_LOG(LogBanditBaller, Log, TEXT("[blackjack] %s: the deal is dropped (the run ended under it): %s"), *Describe(), *DescribeDeal());
		Deal.Phase = EGSBlackjackPhase::Finished;
	}
}

FString AGSBlackjackTable::DescribeDeal() const
{
	if (Deal.Phase == EGSBlackjackPhase::None)
	{
		return TEXT("no deal");
	}
	const FGSBlackjackStake* Stake = Settings ? Settings->GetStake(Deal.StakeIndex) : nullptr;
	FString Hands;
	for (int32 i = 0; i < Deal.Hands.Num(); ++i)
	{
		const FGSBlackjackHand& Hand = Deal.Hands[i];
		Hands += FString::Printf(TEXT("%s[%s = %d%s]"), i > 0 ? TEXT(" / ") : TEXT(""), *DescribeBlackjackCards(Hand.Cards), GSBlackjack::GetTotal(Hand.Cards),
			Hand.bDoubled ? TEXT(", doubled") : TEXT(""));
	}
	return FString::Printf(TEXT("%s $%d: %s vs dealer [%s = %d]"), Stake ? *Stake->Name.ToString() : TEXT("?"), Deal.Price, *Hands,
		*DescribeBlackjackCards(Deal.DealerCards, Deal.bHoleRevealed ? -1 : 1), GetDealerShownTotal());
}

void AGSBlackjackTable::SetNextDeckForTest(const TArray<uint8>& Cards)
{
	GBlackjackNextDeck = Cards;
}

bool AGSBlackjackTable::HasNextDeckForTest()
{
	return GBlackjackNextDeck.Num() > 0;
}

TArray<AGSEventSpot*> AGSBlackjackTable::PickSpots(TArray<AGSEventSpot*> Spots, const TArray<const AGSEventSpot*>& Used, FRandomStream& Stream, int32 Count,
	float MinSpacing, EGSQuarter InQuarter)
{
	AGSEventSpot::SortByLocation(Spots);
	TArray<AGSEventSpot*> Candidates = Spots.FilterByPredicate([&Used, InQuarter](const AGSEventSpot* Spot)
	{
		return Spot->GetQuarter() == InQuarter && !Used.Contains(Spot);
	});
	TArray<AGSEventSpot*> Picked;
	while (Picked.Num() < Count)
	{
		AGSEventSpot* Spot = AGSEventSpot::TakeSpaced(Candidates, Picked, Stream, MinSpacing);
		if (!Spot)
		{
			break; // fewer free spots in the quarter than tables
		}
		Picked.Add(Spot);
	}
	return Picked;
}

TArray<AGSBlackjackTable*> AGSBlackjackTable::GetAll(const UWorld* World)
{
	TArray<AGSBlackjackTable*> Tables;
	if (World)
	{
		for (TActorIterator<AGSBlackjackTable> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				Tables.Add(*It);
			}
		}
	}
	Tables.Sort([](const AGSBlackjackTable& A, const AGSBlackjackTable& B) { return A.GetTableIndex() < B.GetTableIndex(); });
	return Tables;
}

AGSBlackjackTable* AGSBlackjackTable::FindNearest(const UWorld* World, const FVector& Location)
{
	AGSBlackjackTable* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (AGSBlackjackTable* Table : GetAll(World))
	{
		const float Distance = FVector::Dist2D(Location, Table->GetActorLocation());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Table;
		}
	}
	return Best;
}

void AGSBlackjackTable::SetShowMarkers(bool bShow)
{
	GBlackjackMarkersShown = bShow;
}

bool AGSBlackjackTable::AreMarkersShown()
{
	return GBlackjackMarkersShown;
}
