// BanditBaller

#include "GSPokerCard.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GSBlackjack.h"
#include "GSPlayerController.h"
#include "GSPokerSettings.h"

namespace
{
	bool GPokerMarkersShown = false;

	/** The card's face height above the actor (cm): the card's centre. */
	constexpr float PokerCardCentreZ = 80.f;
	/** How far in front of the card's middle each face's text and pip sit (cm; the card is 2.4 cm thick with its frame). */
	constexpr float PokerCardFaceOffset = 1.5f;

	FString PokerRankText(uint8 InCard)
	{
		static const TCHAR* const Ranks[] = { TEXT("A"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("10"),
			TEXT("J"), TEXT("Q"), TEXT("K") };
		return Ranks[GSBlackjack::GetRank(InCard) - 1];
	}

	UTextRenderComponent* MakePokerRankText(AActor* Owner, const TCHAR* Name, USceneComponent* Parent, float X, float Yaw)
	{
		UTextRenderComponent* Text = Owner->CreateDefaultSubobject<UTextRenderComponent>(Name);
		Text->SetupAttachment(Parent);
		Text->SetRelativeLocationAndRotation(FVector(X, 0.f, 12.f), FRotator(0.f, Yaw, 0.f));
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetWorldSize(22.f);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Text->SetCastShadow(false);
		return Text;
	}

	UStaticMeshComponent* MakePokerPip(AActor* Owner, const TCHAR* Name, USceneComponent* Parent, float X)
	{
		UStaticMeshComponent* Pip = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Pip->SetupAttachment(Parent);
		Pip->SetRelativeLocation(FVector(X, 0.f, -11.f));
		Pip->SetRelativeScale3D(FVector(1.f, 1.2f, 1.2f));
		Pip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Pip->SetCanEverAffectNavigation(false);
		Pip->SetCastShadow(false);
		return Pip;
	}
}

AGSPokerCard::AGSPokerCard()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	SetCanBeDamaged(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Spinner = CreateDefaultSubobject<USceneComponent>(TEXT("Spinner"));
	Spinner->SetupAttachment(Root);
	Spinner->SetRelativeLocation(FVector(0.f, 0.f, PokerCardCentreZ));

	// No collision anywhere: the card is never picked up or blocked by walking over it.
	CardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CardMesh"));
	CardMesh->SetupAttachment(Spinner);
	CardMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CardMesh->SetCanEverAffectNavigation(false);
	CardMesh->SetGenerateOverlapEvents(false);

	RankFront = MakePokerRankText(this, TEXT("RankFront"), Spinner, PokerCardFaceOffset, 0.f);
	RankBack = MakePokerRankText(this, TEXT("RankBack"), Spinner, -PokerCardFaceOffset, 180.f);
	PipFront = MakePokerPip(this, TEXT("PipFront"), Spinner, PokerCardFaceOffset);
	PipBack = MakePokerPip(this, TEXT("PipBack"), Spinner, -PokerCardFaceOffset);

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(Root);
	BeaconMesh->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	BeaconMesh->SetRelativeScale3D(FVector(1.f, 1.f, 0.375f)); // a thin 20 cm column, 6 m tall (the other events': 50 cm, 16 m)
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconMesh->SetCanEverAffectNavigation(false);
	BeaconMesh->SetCastShadow(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 180.f));
	Glow->SetLightColor(FLinearColor(1.f, 0.85f, 0.5f));
	Glow->SetIntensity(3000.f);
	Glow->SetAttenuationRadius(500.f);
	Glow->SetCastShadows(false);
}

void AGSPokerCard::InitCard(const UGSPokerSettings* InSettings, const AGSEventSpot* InSpot, uint8 InCard)
{
	Settings = InSettings;
	Spot = InSpot;
	Quarter = InSpot ? InSpot->GetQuarter() : EGSQuarter::Plaza;
	SetCard(InCard);
}

void AGSPokerCard::SetCard(uint8 InCard)
{
	Card = InCard;
	const bool bRed = GSBlackjack::IsRedCard(Card);
	const FText Rank = FText::FromString(PokerRankText(Card));
	for (UTextRenderComponent* Text : { RankFront.Get(), RankBack.Get() })
	{
		Text->SetText(Rank);
		Text->SetTextRenderColor(bRed ? RedRankColor : BlackRankColor);
	}
	const int32 Suit = GSBlackjack::GetSuit(Card);
	UStaticMesh* PipMesh = PipMeshes.IsValidIndex(Suit) ? PipMeshes[Suit].Get() : nullptr;
	for (UStaticMeshComponent* Pip : { PipFront.Get(), PipBack.Get() })
	{
		Pip->SetStaticMesh(PipMesh);
		Pip->SetMaterial(0, bRed ? RedPipMaterial.Get() : BlackPipMaterial.Get());
	}
}

FString AGSPokerCard::Describe() const
{
	return FString::Printf(TEXT("%s (%s)"), *GSBlackjack::GetCardName(Card), *AGSEventSpot::GetQuarterName(Quarter));
}

void AGSPokerCard::BeginPlay()
{
	Super::BeginPlay();
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Register(this);
	}
}

void AGSPokerCard::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Unregister(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AGSPokerCard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Spinner)
	{
		Spinner->AddLocalRotation(FRotator(0.f, SpinSpeed * DeltaSeconds, 0.f)); // cosmetic
	}
#if ENABLE_DRAW_DEBUG
	if (GPokerMarkersShown)
	{
		const FVector L = GetActorLocation();
		const FColor Color = AGSEventSpot::GetQuarterDebugColor(Quarter);
		DrawDebugCylinder(GetWorld(), L, L + FVector(0.f, 0.f, 2000.f), 250.f, 12, Color, false, -1.f, 0, 8.f);
		DrawDebugString(GetWorld(), L + FVector(0.f, 0.f, 2200.f), FString::Printf(TEXT("Card %s"), *Describe()), nullptr, Color, 0.f, true, 1.6f);
	}
#endif
}

bool AGSPokerCard::IsInUseRange(const APawn* Pawn) const
{
	if (!Pawn || !Settings)
	{
		return false;
	}
	const FVector Delta = Pawn->GetActorLocation() - GetActorLocation();
	return Delta.Size2D() <= Settings->UseRadius && FMath::Abs(Delta.Z) <= Settings->UseHeight;
}

bool AGSPokerCard::UseBy(AGSPlayerController* Controller)
{
	return Controller && Controller->UsePokerCard(this);
}

TArray<AGSPokerCard*> AGSPokerCard::GetAll(const UWorld* World)
{
	TArray<AGSPokerCard*> Cards;
	if (World)
	{
		for (TActorIterator<AGSPokerCard> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				Cards.Add(*It);
			}
		}
	}
	// A fixed order: by position.
	Cards.Sort([](const AGSPokerCard& A, const AGSPokerCard& B)
	{
		const FVector LA = A.GetActorLocation();
		const FVector LB = B.GetActorLocation();
		return LA.X != LB.X ? LA.X < LB.X : LA.Y < LB.Y;
	});
	return Cards;
}

void AGSPokerCard::SetShowMarkers(bool bShow)
{
	GPokerMarkersShown = bShow;
}

bool AGSPokerCard::AreMarkersShown()
{
	return GPokerMarkersShown;
}
