// BanditBaller

#include "GSBookie.h"
#include "BanditBaller.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GSGameMode.h"
#include "GSGameState.h"
#include "GSItemComponent.h"
#include "GSItemPool.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSRunRandom.h"
#include "GSRunStats.h"

namespace
{
	bool GBookieMarkersShown = false;
}

AGSBookie::AGSBookie()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	SetCanBeDamaged(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	BoothMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoothMesh"));
	BoothMesh->SetupAttachment(Root);
	BoothMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoothMesh->SetCanEverAffectNavigation(false);
	BoothMesh->SetGenerateOverlapEvents(false);

	FigureMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FigureMesh"));
	FigureMesh->SetupAttachment(Root);
	FigureMesh->SetRelativeLocation(FVector(-15.f, 0.f, 0.f));
	FigureMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FigureMesh->SetCanEverAffectNavigation(false);
	FigureMesh->SetGenerateOverlapEvents(false);

	// The booth spans x -65..105 (the awning), y -85..85; the walls and counter end at x 75. One box blocks it.
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->SetRelativeLocation(FVector(5.f, 0.f, 120.f));
	Blocker->SetBoxExtent(FVector(70.f, 85.f, 120.f));
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Blocker->SetCanEverAffectNavigation(false);
	Blocker->SetGenerateOverlapEvents(false);

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(Root);
	BeaconMesh->SetRelativeLocation(FVector(-95.f, 0.f, 0.f));
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconMesh->SetCanEverAffectNavigation(false);
	BeaconMesh->SetCastShadow(false);
	BeaconMesh->SetRelativeScale3D(FVector(2.5f, 2.5f, 1.f)); // a 50 cm neon column, 16 m tall

	ClubMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ClubMesh"));
	ClubMesh->SetupAttachment(Root);
	ClubMesh->SetRelativeLocation(FVector(-95.f, 0.f, 1600.f + 130.f));
	ClubMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ClubMesh->SetCanEverAffectNavigation(false);
	ClubMesh->SetCastShadow(false);
	ClubMesh->SetRelativeScale3D(FVector(1.5f));

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(120.f, 0.f, 260.f));
	Glow->SetLightColor(FLinearColor(0.6f, 0.25f, 1.f));
	Glow->SetIntensity(8000.f);
	Glow->SetAttenuationRadius(900.f);
	Glow->SetCastShadows(false);
}

void AGSBookie::InitBookie(const UGSBookieSettings* InSettings, const AGSEventSpot* InSpot, int32 InIndex)
{
	Settings = InSettings;
	Spot = InSpot;
	BookieIndex = InIndex;
	Quarter = InSpot ? InSpot->GetQuarter() : EGSQuarter::Clubs;
	TierPrices.Reset();
	TierBets.Reset();
	Offers.Reset();
	bHasOffers = false;
	if (InSettings)
	{
		for (const FGSBookieTier& Tier : InSettings->Tiers)
		{
			TierPrices.Add(FMath::Max(Tier.StartPrice, 1));
			TierBets.Add(0);
		}
	}
}

FString AGSBookie::Describe() const
{
	return FString::Printf(TEXT("Bookie %d (%s)"), BookieIndex, *AGSEventSpot::GetQuarterName(Quarter));
}

void AGSBookie::BeginPlay()
{
	Super::BeginPlay();
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Register(this);
	}
}

void AGSBookie::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Unregister(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AGSBookie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (ClubMesh)
	{
		ClubMesh->AddLocalRotation(FRotator(0.f, ClubTurnSpeed * DeltaSeconds, 0.f)); // cosmetic
	}
#if ENABLE_DRAW_DEBUG
	if (GBookieMarkersShown)
	{
		const FVector L = GetActorLocation();
		const FColor Color = AGSEventSpot::GetQuarterDebugColor(Quarter);
		DrawDebugCylinder(GetWorld(), L, L + FVector(0.f, 0.f, 3000.f), 400.f, 16, Color, false, -1.f, 0, 10.f);
		FString Prices;
		for (int32 i = 0; i < TierPrices.Num(); ++i)
		{
			Prices += FString::Printf(TEXT("%s$%d"), i > 0 ? TEXT(" / ") : TEXT(""), TierPrices[i]);
		}
		DrawDebugString(GetWorld(), L + FVector(0.f, 0.f, 3200.f), FString::Printf(TEXT("%s  %s"), *Describe(), *Prices), nullptr, Color, 0.f, true, 1.6f);
	}
#endif
}

bool AGSBookie::IsInUseRange(const APawn* Pawn) const
{
	if (!Pawn || !Settings)
	{
		return false;
	}
	const FVector Delta = Pawn->GetActorLocation() - GetActorLocation();
	return Delta.Size2D() <= Settings->UseRadius && FMath::Abs(Delta.Z) <= Settings->UseHeight;
}

bool AGSBookie::UseBy(AGSPlayerController* Controller)
{
	return Controller && Controller->UseBookie(this);
}

FGSBookieContext AGSBookie::MakeContext() const
{
	FGSBookieContext Context;
	const UWorld* World = GetWorld();
	const AGSGameState* GS = World ? World->GetGameState<AGSGameState>() : nullptr;
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	Context.Round = GS ? FMath::Max(GS->GetRoundNumber(), 1) : 1;
	Context.RoundCrowdCount = GameMode ? GameMode->GetCurrentRoundCrowdCount() : 0;
	return Context;
}

void AGSBookie::EnsureOffers(const AGSPlayerState* Player)
{
	if (!bHasOffers)
	{
		RollOffers(Player);
	}
}

void AGSBookie::RollOffers(const AGSPlayerState* Player)
{
	Offers.Reset();
	bHasOffers = true;
	if (!Settings)
	{
		return;
	}
	FRandomStream& Stream = UGSRunRandom::GetStream(this);
	const FGSBookieContext Context = MakeContext();
	// Three different challenges among those offered this round, in a random order on the run stream.
	TArray<int32> Available;
	for (int32 i = 0; i < Settings->Challenges.Num(); ++i)
	{
		const FGSBookieChallengeDef& Def = Settings->Challenges[i];
		const UGSBookieChallenge* CDO = Def.ChallengeClass ? Def.ChallengeClass->GetDefaultObject<UGSBookieChallenge>() : nullptr;
		if (CDO && CDO->IsAvailable(Def, Context.Round))
		{
			Available.Add(i);
		}
	}
	for (int32 i = Available.Num() - 1; i > 0; --i)
	{
		Available.Swap(i, Stream.RandRange(0, i));
	}
	const AGSGameMode* GameMode = GetWorld()->GetAuthGameMode<AGSGameMode>();
	const UGSItemPool* Pool = GameMode ? GameMode->GetItemPool() : nullptr;
	const UGSItemComponent* Items = Player ? Player->GetItemComponent() : nullptr;
	FString Rolled;
	for (int32 t = 0; t < Settings->Tiers.Num(); ++t)
	{
		FGSBookieOffer& Offer = Offers.AddDefaulted_GetRef();
		Offer.Tier = t;
		Offer.Challenge = Available.IsValidIndex(t) ? Available[t] : INDEX_NONE;
		Offer.Rarity = Settings->Tiers[t].Rarity;
		// The item the bet wins, picked now by the shared pick at the tier's rarity (the run's first item: Dash or Extra Jump).
		Offer.Item = Pool && Items ? Pool->PickPrize(Stream, *Items, Offer.Rarity, &Offer.bFirstItem) : nullptr;
		const FGSBookieChallengeDef* Def = Settings->GetChallenge(Offer.Challenge);
		Rolled += FString::Printf(TEXT("%s%s: %s for %s %s"), t > 0 ? TEXT("; ") : TEXT(""), *Settings->Tiers[t].Name.ToString(),
			Def ? *DescribeOffer(t).ToString() : TEXT("no challenge"), *UGSUpgradeData::GetRarityName(Offer.Rarity), *GetNameSafe(Offer.Item));
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[bookie] %s offers (round %d, crowd %d): %s"), *Describe(), Context.Round, Context.RoundCrowdCount, *Rolled);
}

float AGSBookie::GetOfferTarget(int32 Tier) const
{
	const FGSBookieOffer* Offer = GetOffer(Tier);
	const FGSBookieChallengeDef* Def = Offer && Settings ? Settings->GetChallenge(Offer->Challenge) : nullptr;
	const FGSBookieChallengeNumbers* Numbers = Def ? Def->GetNumbers(Tier) : nullptr;
	const UGSBookieChallenge* CDO = Def && Def->ChallengeClass ? Def->ChallengeClass->GetDefaultObject<UGSBookieChallenge>() : nullptr;
	return CDO && Numbers ? CDO->ComputeTarget(*Def, *Numbers, MakeContext()) : 0.f;
}

FText AGSBookie::DescribeOffer(int32 Tier) const
{
	const FGSBookieOffer* Offer = GetOffer(Tier);
	const FGSBookieChallengeDef* Def = Offer && Settings ? Settings->GetChallenge(Offer->Challenge) : nullptr;
	const FGSBookieChallengeNumbers* Numbers = Def ? Def->GetNumbers(Tier) : nullptr;
	return Def && Numbers ? UGSBookieChallenge::Describe(*Def, *Numbers, GetOfferTarget(Tier)) : FText::GetEmpty();
}

bool AGSBookie::CanTakeBet(const AGSPlayerState* Player, int32 Tier) const
{
	const UWorld* World = GetWorld();
	const AGSGameMode* GameMode = World ? World->GetAuthGameMode<AGSGameMode>() : nullptr;
	const FGSBookieOffer* Offer = GetOffer(Tier);
	return Player && Settings && bHasOffers && Offer && Offer->IsValid() && TierPrices.IsValidIndex(Tier) && TierPrices[Tier] <= Player->GetRunCash()
		&& GameMode && !GameMode->IsAnyBookieBetRunning();
}

bool AGSBookie::TakeBet(AGSPlayerState* Player, int32 Tier)
{
	if (!HasAuthority() || !CanTakeBet(Player, Tier))
	{
		return false;
	}
	UGSBookieBetComponent* Bets = Player->GetBookieBetComponent();
	const FGSBookieOffer Offer = Offers[Tier];
	const FGSBookieChallengeDef* Def = Settings->GetChallenge(Offer.Challenge);
	const FGSBookieChallengeNumbers* Numbers = Def ? Def->GetNumbers(Tier) : nullptr;
	const int32 Price = TierPrices[Tier];
	if (!Bets || !Def || !Numbers || !Player->TrySpendRunCash(Price, TEXT("Bookie")))
	{
		return false;
	}
	if (!Bets->StartBet(this, Offer, Price, *Def, GetOfferTarget(Tier), Numbers->TimeLimit, Settings->NoItemCashMultiplier))
	{
		Player->AddRunCash(Price, TEXT("BookieRefund")); // can't happen when CanTakeBet passed; keep the cash whole
		return false;
	}
	TierPrices[Tier] = Settings->GetRaisedPrice(Price); // this bookie, this bet only
	++TierBets[Tier];
	if (const AGSGameState* GS = GetWorld()->GetGameState<AGSGameState>())
	{
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->RecordBookieBet(Price);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[bookie] %s: %s bet taken for $%d (\"%s\"); next %s price $%d; run cash $%d"), *Describe(),
		*Settings->Tiers[Tier].Name.ToString(), Price, *DescribeOffer(Tier).ToString(), *Settings->Tiers[Tier].Name.ToString(), TierPrices[Tier],
		Player->GetRunCash());
	return true;
}

void AGSBookie::SetOfferChallengeForTest(int32 Tier, int32 ChallengeIndex)
{
	if (Offers.IsValidIndex(Tier) && Settings && Settings->GetChallenge(ChallengeIndex))
	{
		Offers[Tier].Challenge = ChallengeIndex;
	}
}

TArray<AGSBookie*> AGSBookie::GetAll(const UWorld* World)
{
	TArray<AGSBookie*> Bookies;
	if (World)
	{
		for (TActorIterator<AGSBookie> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				Bookies.Add(*It);
			}
		}
	}
	Bookies.Sort([](const AGSBookie& A, const AGSBookie& B) { return A.GetBookieIndex() < B.GetBookieIndex(); });
	return Bookies;
}

AGSBookie* AGSBookie::FindNearest(const UWorld* World, const FVector& Location)
{
	AGSBookie* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (AGSBookie* Bookie : GetAll(World))
	{
		const float Distance = FVector::Dist2D(Location, Bookie->GetActorLocation());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Bookie;
		}
	}
	return Best;
}

void AGSBookie::SetShowMarkers(bool bShow)
{
	GBookieMarkersShown = bShow;
}

bool AGSBookie::AreMarkersShown()
{
	return GBookieMarkersShown;
}
