// BanditBaller

#include "GSSlotMachine.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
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
#include "GSPlayerState.h"
#include "GSRunRandom.h"
#include "GSRunStats.h"
#include "GSUpgradeData.h"

namespace
{
	bool GSlotMachineMarkersShown = false;

	/** The flat distance from Location to the nearest of Picked (a big number if none). */
	float SlotSpotNearestPicked(const FVector& Location, const TArray<AGSEventSpot*>& Picked)
	{
		float Best = TNumericLimits<float>::Max();
		for (const AGSEventSpot* Other : Picked)
		{
			Best = FMath::Min(Best, FVector::Dist2D(Location, Other->GetActorLocation()));
		}
		return Best;
	}

	/** One spot from Candidates (removed from them): random among those MinSpacing from Picked, else the farthest. */
	AGSEventSpot* PickSpacedSlotSpot(TArray<AGSEventSpot*>& Candidates, const TArray<AGSEventSpot*>& Picked, FRandomStream& Stream, float MinSpacing)
	{
		if (Candidates.IsEmpty())
		{
			return nullptr;
		}
		TArray<int32> Spaced;
		int32 Farthest = 0;
		float FarthestDistance = -1.f;
		for (int32 i = 0; i < Candidates.Num(); ++i)
		{
			const float Distance = SlotSpotNearestPicked(Candidates[i]->GetActorLocation(), Picked);
			if (Distance >= MinSpacing)
			{
				Spaced.Add(i);
			}
			if (Distance > FarthestDistance)
			{
				FarthestDistance = Distance;
				Farthest = i;
			}
		}
		const int32 Index = Spaced.Num() > 0 ? Spaced[Stream.RandRange(0, Spaced.Num() - 1)] : Farthest;
		AGSEventSpot* Spot = Candidates[Index];
		Candidates.RemoveAt(Index);
		return Spot;
	}
}

AGSSlotMachine::AGSSlotMachine()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	SetCanBeDamaged(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	MachineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MachineMesh"));
	MachineMesh->SetupAttachment(Root);
	MachineMesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	MachineMesh->SetCanEverAffectNavigation(false);
	MachineMesh->SetGenerateOverlapEvents(false);

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(Root);
	BeaconMesh->SetRelativeLocation(FVector(-5.f, 0.f, 175.f));
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconMesh->SetCanEverAffectNavigation(false);
	BeaconMesh->SetCastShadow(false);
	BeaconMesh->SetRelativeScale3D(FVector(2.5f, 2.5f, 1.f)); // a 50 cm neon column

	CoinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoinMesh"));
	CoinMesh->SetupAttachment(Root);
	CoinMesh->SetRelativeLocation(FVector(-5.f, 0.f, 175.f + 1600.f + 125.f));
	CoinMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CoinMesh->SetCanEverAffectNavigation(false);
	CoinMesh->SetCastShadow(false);
	CoinMesh->SetRelativeScale3D(FVector(1.5f));

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(120.f, 0.f, 220.f));
	Glow->SetLightColor(FLinearColor(0.2f, 1.f, 0.3f));
	Glow->SetIntensity(8000.f);
	Glow->SetAttenuationRadius(900.f);
	Glow->SetCastShadows(false);
}

void AGSSlotMachine::InitMachine(const UGSSlotMachineSettings* InSettings, const AGSEventSpot* InSpot, int32 InIndex)
{
	Settings = InSettings;
	Spot = InSpot;
	MachineIndex = InIndex;
	Quarter = InSpot ? InSpot->GetQuarter() : EGSQuarter::Plaza;
	BetPrices.Reset();
	BetSpins.Reset();
	if (InSettings)
	{
		for (const FGSSlotBet& Bet : InSettings->Bets)
		{
			BetPrices.Add(FMath::Max(Bet.StartPrice, 1));
			BetSpins.Add(0);
		}
	}
}

FString AGSSlotMachine::Describe() const
{
	return FString::Printf(TEXT("Machine %d (%s)"), MachineIndex, *AGSEventSpot::GetQuarterName(Quarter));
}

void AGSSlotMachine::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (CoinMesh)
	{
		CoinMesh->AddLocalRotation(FRotator(0.f, CoinTurnSpeed * DeltaSeconds, 0.f)); // cosmetic
	}
#if ENABLE_DRAW_DEBUG
	if (GSlotMachineMarkersShown)
	{
		const FVector L = GetActorLocation();
		const FColor Color = AGSEventSpot::GetQuarterDebugColor(Quarter);
		DrawDebugCylinder(GetWorld(), L, L + FVector(0.f, 0.f, 3000.f), 400.f, 16, Color, false, -1.f, 0, 10.f);
		FString Prices;
		for (int32 i = 0; i < BetPrices.Num(); ++i)
		{
			Prices += FString::Printf(TEXT("%s$%d"), i > 0 ? TEXT(" / ") : TEXT(""), BetPrices[i]);
		}
		DrawDebugString(GetWorld(), L + FVector(0.f, 0.f, 3200.f), FString::Printf(TEXT("%s  %s"), *Describe(), *Prices), nullptr, Color, 0.f, true, 1.6f);
	}
#endif
}

bool AGSSlotMachine::IsInUseRange(const APawn* Pawn) const
{
	if (!Pawn || !Settings)
	{
		return false;
	}
	const FVector Delta = Pawn->GetActorLocation() - GetActorLocation();
	return Delta.Size2D() <= Settings->UseRadius && FMath::Abs(Delta.Z) <= Settings->UseHeight;
}

bool AGSSlotMachine::Spin(AGSPlayerState* Player, int32 BetIndex, FGSSlotResult& OutResult)
{
	OutResult = FGSSlotResult();
	OutResult.BetIndex = BetIndex;
	const UGSSlotMachineSettings* S = Settings.Get();
	if (!HasAuthority() || !Player || !S || !BetPrices.IsValidIndex(BetIndex) || !S->GetBet(BetIndex))
	{
		return false;
	}
	UGSItemComponent* Items = Player->GetItemComponent();
	const AGSGameMode* GameMode = GetWorld()->GetAuthGameMode<AGSGameMode>();
	const UGSItemPool* Pool = GameMode ? GameMode->GetItemPool() : nullptr;
	const FString BetName = S->Bets[BetIndex].Name.ToString();
	const int32 Price = BetPrices[BetIndex];
	if (!Player->TrySpendRunCash(Price, TEXT("SlotMachine")))
	{
		UE_LOG(LogBanditBaller, Log, TEXT("[slots] %s: %s bet $%d refused (run cash $%d)."), *Describe(), *BetName, Price, Player->GetRunCash());
		return false;
	}
	BetPrices[BetIndex] = S->GetRaisedPrice(Price); // this machine, this bet only
	++BetSpins[BetIndex];
	OutResult.Price = Price;

	FRandomStream& Stream = UGSRunRandom::GetStream(this);
	const UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent();
	const float Luck = ASC ? FMath::Max(ASC->GetNumericAttribute(UGSAttributeSet::GetLuckAttribute()), 0.f) : 0.f;
	const FGSSlotRoll Roll = S->RollSpin(Stream, BetIndex, Price, Luck);
	OutResult.Outcome = Roll.Outcome;
	OutResult.CashWon = Roll.CashWon;
	OutResult.bJackpot = Roll.bJackpot;
	OutResult.Rarity = Roll.Rarity;

	if (Roll.Outcome == EGSSlotOutcome::Item)
	{
		const UGSUpgradeData* Item = Pool && Items ? PickItem(Stream, *Pool, *Items, Roll.Rarity, *S, &OutResult.bFirstItem) : nullptr;
		OutResult.ItemValue = Item ? Items->GrantItem(Item, Roll.Rarity, TEXT("SlotMachine")) : 0.f;
		if (Item && OutResult.ItemValue > 0.f)
		{
			OutResult.Item = Item;
		}
		else
		{
			// Nothing left to win (every item at its limit): the spin pays as a cash win instead.
			OutResult.Outcome = EGSSlotOutcome::Cash;
			OutResult.bFirstItem = false;
			OutResult.CashWon = FMath::RoundToInt(static_cast<float>(Price) * Stream.FRandRange(S->CashWinMin, FMath::Max(S->CashWinMin, S->CashWinMax)));
			UE_LOG(LogBanditBaller, Log, TEXT("[slots] %s: no item can be given at %s; paid as cash."), *Describe(), *UGSUpgradeData::GetRarityName(Roll.Rarity));
		}
	}
	if (OutResult.Outcome == EGSSlotOutcome::Cash && OutResult.CashWon > 0)
	{
		Player->AddRunCash(OutResult.CashWon, TEXT("SlotWin"));
	}

	if (const AGSGameState* GS = GetWorld()->GetGameState<AGSGameState>())
	{
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->RecordSlotSpin(Price, OutResult.Outcome == EGSSlotOutcome::Cash ? OutResult.CashWon : 0, OutResult.Outcome == EGSSlotOutcome::Item);
		}
	}

	FString What;
	switch (OutResult.Outcome)
	{
	case EGSSlotOutcome::Cash:
		What = FString::Printf(TEXT("%s$%d"), OutResult.bJackpot ? TEXT("JACKPOT ") : TEXT("cash "), OutResult.CashWon);
		break;
	case EGSSlotOutcome::Item:
		What = FString::Printf(TEXT("%s %s (%s%s)"), OutResult.bFirstItem ? TEXT("first item") : TEXT("item"), *GetNameSafe(OutResult.Item),
			*UGSUpgradeData::GetRarityName(OutResult.Rarity), *FString::Printf(TEXT(", %s"), *OutResult.Item->FormatValue(OutResult.ItemValue)));
		break;
	default:
		What = TEXT("nothing");
		break;
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[slots] %s: %s bet $%d (spin %d, Luck %.2f) -> %s; next %s price $%d; run cash $%d"),
		*Describe(), *BetName, Price, BetSpins[BetIndex], Luck, *What, *BetName, BetPrices[BetIndex], Player->GetRunCash());
	return true;
}

const UGSUpgradeData* AGSSlotMachine::PickItem(FRandomStream& Stream, const UGSItemPool& Pool, const UGSItemComponent& Items,
	EGSUpgradeRarity Rarity, const UGSSlotMachineSettings& Settings, bool* bOutFirstItem)
{
	if (bOutFirstItem)
	{
		*bOutFirstItem = false;
	}
	TArray<const UGSUpgradeData*> Normal;
	TArray<const UGSUpgradeData*> LegendaryOnly;
	TArray<const UGSUpgradeData*> Movement;
	for (const UGSUpgradeData* Item : Pool.Items)
	{
		if (!Item || !Item->IsItem() || Normal.Contains(Item) || LegendaryOnly.Contains(Item) || !Items.CanGrantItem(Item, Rarity))
		{
			continue; // at its limit, or a Legendary-only item at another rarity
		}
		(Item->bLegendaryOnly ? LegendaryOnly : Normal).Add(Item);
		// Prompt 80: the first item's choices are listed (Dash, Extra Jump; Wall Kick is a movement item but not one of them).
		if (Settings.FirstItemChoices.IsEmpty() ? Item->bMovementItem : Settings.FirstItemChoices.Contains(Item))
		{
			Movement.Add(Item);
		}
	}

	// The run's first item is Dash or Extra Jump (FirstItemChoices), each equally likely, at the rarity rolled.
	if (Settings.bFirstItemIsMovement && Items.GetRunGrants() == 0 && Movement.Num() > 0)
	{
		if (bOutFirstItem)
		{
			*bOutFirstItem = true;
		}
		return Movement[Stream.RandRange(0, Movement.Num() - 1)];
	}

	// A Legendary is a Legendary-only item one time in four (LegendaryOnlyChance), when one can be given.
	const bool bLegendaryOnly = Rarity == EGSUpgradeRarity::Legendary && LegendaryOnly.Num() > 0
		&& (Normal.IsEmpty() || Stream.FRand() < Settings.LegendaryOnlyChance);
	const TArray<const UGSUpgradeData*>& From = bLegendaryOnly ? LegendaryOnly : Normal;
	return From.Num() > 0 ? From[Stream.RandRange(0, From.Num() - 1)] : nullptr;
}

TArray<AGSEventSpot*> AGSSlotMachine::PickSpots(TArray<AGSEventSpot*> Spots, FRandomStream& Stream, int32 Count, float MinSpacing)
{
	Spots.RemoveAll([](const AGSEventSpot* Spot) { return Spot == nullptr; });
	// A fixed order (the level's actor order is not something to rely on), so the same seed picks the same spots.
	Spots.Sort([](const AGSEventSpot& A, const AGSEventSpot& B)
	{
		const FVector LA = A.GetActorLocation();
		const FVector LB = B.GetActorLocation();
		return LA.X != LB.X ? LA.X < LB.X : (LA.Y != LB.Y ? LA.Y < LB.Y : LA.Z < LB.Z);
	});

	TArray<AGSEventSpot*> Picked;
	for (const EGSQuarter Suit : { EGSQuarter::Diamonds, EGSQuarter::Hearts, EGSQuarter::Clubs, EGSQuarter::Spades })
	{
		if (Picked.Num() >= Count)
		{
			break;
		}
		TArray<AGSEventSpot*> InQuarter = Spots.FilterByPredicate([Suit](const AGSEventSpot* Spot) { return Spot->GetQuarter() == Suit; });
		if (AGSEventSpot* Spot = PickSpacedSlotSpot(InQuarter, Picked, Stream, MinSpacing))
		{
			Picked.Add(Spot);
		}
	}
	TArray<AGSEventSpot*> Rest = Spots.FilterByPredicate([&Picked](AGSEventSpot* Spot) { return !Picked.Contains(Spot); });
	while (Picked.Num() < Count)
	{
		AGSEventSpot* Spot = PickSpacedSlotSpot(Rest, Picked, Stream, MinSpacing);
		if (!Spot)
		{
			break;
		}
		Picked.Add(Spot);
	}
	return Picked;
}

TArray<AGSSlotMachine*> AGSSlotMachine::GetAll(const UWorld* World)
{
	TArray<AGSSlotMachine*> Machines;
	if (World)
	{
		for (TActorIterator<AGSSlotMachine> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				Machines.Add(*It);
			}
		}
	}
	Machines.Sort([](const AGSSlotMachine& A, const AGSSlotMachine& B) { return A.GetMachineIndex() < B.GetMachineIndex(); });
	return Machines;
}

AGSSlotMachine* AGSSlotMachine::FindNearest(const UWorld* World, const FVector& Location, float MaxDistance)
{
	AGSSlotMachine* Best = nullptr;
	float BestDistance = MaxDistance >= 0.f ? MaxDistance : TNumericLimits<float>::Max();
	for (AGSSlotMachine* Machine : GetAll(World))
	{
		const float Distance = FVector::Dist2D(Location, Machine->GetActorLocation());
		if (Distance <= BestDistance)
		{
			BestDistance = Distance;
			Best = Machine;
		}
	}
	return Best;
}

AGSSlotMachine* AGSSlotMachine::FindUsable(const APawn* Pawn)
{
	if (!Pawn)
	{
		return nullptr;
	}
	AGSSlotMachine* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (AGSSlotMachine* Machine : GetAll(Pawn->GetWorld()))
	{
		const float Distance = FVector::Dist2D(Pawn->GetActorLocation(), Machine->GetActorLocation());
		if (Machine->IsInUseRange(Pawn) && Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Machine;
		}
	}
	return Best;
}

void AGSSlotMachine::SetShowMarkers(bool bShow)
{
	GSlotMachineMarkersShown = bShow;
}

bool AGSSlotMachine::AreMarkersShown()
{
	return GSlotMachineMarkersShown;
}
