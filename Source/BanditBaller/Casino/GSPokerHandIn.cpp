// BanditBaller

#include "GSPokerHandIn.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSPokerCard.h"
#include "GSPokerHandComponent.h"
#include "GSPokerSettings.h"

AGSPokerHandIn::AGSPokerHandIn()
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

	DealerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DealerMesh"));
	DealerMesh->SetupAttachment(Root);
	DealerMesh->SetRelativeLocation(FVector(-75.f, 0.f, 0.f));
	DealerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DealerMesh->SetCanEverAffectNavigation(false);

	// The table is 1.24 m across; the dealer stands at x -75. One box blocks both.
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->SetRelativeLocation(FVector(-25.f, 0.f, 60.f));
	Blocker->SetBoxExtent(FVector(90.f, 62.f, 60.f));
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Blocker->SetCanEverAffectNavigation(false);

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(Root);
	BeaconMesh->SetRelativeLocation(FVector(-125.f, 0.f, 0.f));
	BeaconMesh->SetRelativeScale3D(FVector(2.5f, 2.5f, 1.f)); // a 50 cm neon column, 16 m tall
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconMesh->SetCanEverAffectNavigation(false);
	BeaconMesh->SetCastShadow(false);

	HeartMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeartMesh"));
	HeartMesh->SetupAttachment(Root);
	HeartMesh->SetRelativeLocation(FVector(-125.f, 0.f, 1600.f + 90.f));
	HeartMesh->SetRelativeScale3D(FVector(10.f)); // the 16 cm pip, 1.6 m wide
	HeartMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeartMesh->SetCanEverAffectNavigation(false);
	HeartMesh->SetCastShadow(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(80.f, 0.f, 260.f));
	Glow->SetLightColor(FLinearColor(1.f, 0.45f, 0.1f));
	Glow->SetIntensity(8000.f);
	Glow->SetAttenuationRadius(900.f);
	Glow->SetCastShadows(false);
}

void AGSPokerHandIn::InitHandIn(const UGSPokerSettings* InSettings, const AGSEventSpot* InSpot, int32 InIndex)
{
	Settings = InSettings;
	Spot = InSpot;
	HandInIndex = InIndex;
	Quarter = InSpot ? InSpot->GetQuarter() : EGSQuarter::Hearts;
}

FString AGSPokerHandIn::Describe() const
{
	return FString::Printf(TEXT("Hand-in %d (%s)"), HandInIndex, *AGSEventSpot::GetQuarterName(Quarter));
}

void AGSPokerHandIn::BeginPlay()
{
	Super::BeginPlay();
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Register(this);
	}
}

void AGSPokerHandIn::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Unregister(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AGSPokerHandIn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HeartMesh)
	{
		HeartMesh->AddLocalRotation(FRotator(0.f, HeartTurnSpeed * DeltaSeconds, 0.f)); // cosmetic
	}
#if ENABLE_DRAW_DEBUG
	if (AGSPokerCard::AreMarkersShown())
	{
		const FVector L = GetActorLocation();
		const FColor Color = AGSEventSpot::GetQuarterDebugColor(Quarter);
		DrawDebugCylinder(GetWorld(), L, L + FVector(0.f, 0.f, 3000.f), 400.f, 16, Color, false, -1.f, 0, 10.f);
		DrawDebugString(GetWorld(), L + FVector(0.f, 0.f, 3200.f), Describe(), nullptr, Color, 0.f, true, 1.6f);
	}
#endif
}

bool AGSPokerHandIn::IsNear(const APawn* Pawn) const
{
	if (!Pawn || !Settings)
	{
		return false;
	}
	const FVector Delta = Pawn->GetActorLocation() - GetActorLocation();
	return Delta.Size2D() <= Settings->UseRadius && FMath::Abs(Delta.Z) <= Settings->UseHeight;
}

bool AGSPokerHandIn::IsInUseRange(const APawn* Pawn) const
{
	// "[E] Hand in your cards" only with a full hand.
	const AGSPlayerState* PS = Pawn ? Pawn->GetPlayerState<AGSPlayerState>() : nullptr;
	const UGSPokerHandComponent* Hand = PS ? PS->GetPokerHandComponent() : nullptr;
	return Hand && Settings && Hand->GetCards().Num() >= Settings->HandSize && IsNear(Pawn);
}

bool AGSPokerHandIn::UseBy(AGSPlayerController* Controller)
{
	return Controller && Controller->UsePokerHandIn(this);
}

TArray<AGSPokerHandIn*> AGSPokerHandIn::GetAll(const UWorld* World)
{
	TArray<AGSPokerHandIn*> Places;
	if (World)
	{
		for (TActorIterator<AGSPokerHandIn> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				Places.Add(*It);
			}
		}
	}
	Places.Sort([](const AGSPokerHandIn& A, const AGSPokerHandIn& B) { return A.GetHandInIndex() < B.GetHandInIndex(); });
	return Places;
}
