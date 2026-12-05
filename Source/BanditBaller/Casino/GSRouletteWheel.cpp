// BanditBaller

#include "GSRouletteWheel.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GSAttributeSet.h"
#include "GSGameMode.h"
#include "GSGameState.h"
#include "GSHealthComponent.h"
#include "GSItemComponent.h"
#include "GSItemPool.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSRunRandom.h"
#include "GSRunStats.h"
#include "GSSlotMachineSettings.h"

namespace
{
	/** The wheel's hub (SM_RouletteHub) is 0.5 m high at its middle: the post stands on it (cm above the wheel). */
	constexpr float RoulettePostBaseZ = 54.f;
	/** The post's height (SM_RoulettePost, cm). */
	constexpr float RoulettePostHeight = 110.f;
	/** The pocket light's frame sits just above the wheel's top (cm). */
	constexpr float RouletteMarkerZ = 5.f;
}

AGSRouletteWheel::AGSRouletteWheel()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	SetCanBeDamaged(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	PostMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PostMesh"));
	PostMesh->SetupAttachment(Root);
	PostMesh->SetRelativeLocation(FVector(0.f, 0.f, RoulettePostBaseZ));
	PostMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PostMesh->SetCanEverAffectNavigation(false);

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, RoulettePostBaseZ + RoulettePostHeight * 0.5f));
	Blocker->SetBoxExtent(FVector(32.f, 32.f, RoulettePostHeight * 0.5f));
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Blocker->SetCanEverAffectNavigation(false);

	// The column rises from the back of the post's top (the button glows at its front).
	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(Root);
	BeaconMesh->SetRelativeLocation(FVector(-14.f, 0.f, RoulettePostBaseZ + RoulettePostHeight));
	BeaconMesh->SetRelativeScale3D(FVector(1.5f, 1.5f, 1.f)); // a 30 cm neon column, 16 m tall
	BeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BeaconMesh->SetCanEverAffectNavigation(false);
	BeaconMesh->SetCastShadow(false);

	BallPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BallPivot"));
	BallPivot->SetupAttachment(Root);
	BallPivot->SetRelativeLocation(FVector(-14.f, 0.f, RoulettePostBaseZ + RoulettePostHeight + 1600.f + 60.f));

	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BallMesh"));
	BallMesh->SetupAttachment(BallPivot);
	BallMesh->SetRelativeLocation(FVector(110.f, 0.f, 0.f));
	BallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BallMesh->SetCanEverAffectNavigation(false);
	BallMesh->SetCastShadow(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, 320.f));
	Glow->SetLightColor(FLinearColor(1.f, 0.08f, 0.05f));
	Glow->SetIntensity(8000.f);
	Glow->SetAttenuationRadius(900.f);
	Glow->SetCastShadows(false);

	LightPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LightPivot"));
	LightPivot->SetupAttachment(Root);
	LightPivot->SetRelativeLocation(FVector(0.f, 0.f, RouletteMarkerZ));

	PocketMarker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PocketMarker"));
	PocketMarker->SetupAttachment(LightPivot);
	PocketMarker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PocketMarker->SetCanEverAffectNavigation(false);
	PocketMarker->SetCastShadow(false);
	PocketMarker->SetVisibility(false);

	PocketLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PocketLight"));
	PocketLight->SetupAttachment(LightPivot);
	PocketLight->SetRelativeLocation(FVector(1375.f, 0.f, 250.f));
	PocketLight->SetLightColor(FLinearColor(1.f, 0.9f, 0.7f));
	PocketLight->SetIntensity(PocketLightIntensity);
	PocketLight->SetAttenuationRadius(900.f);
	PocketLight->SetCastShadows(false);
	PocketLight->SetVisibility(false);
}

void AGSRouletteWheel::InitWheel(const UGSRouletteSettings* InSettings)
{
	Settings = InSettings;
	Price = Settings ? Settings->StartPrice : 0;
}

FString AGSRouletteWheel::Describe() const
{
	const FVector L = GetActorLocation();
	return FString::Printf(TEXT("Roulette wheel at (%.0f, %.0f)"), L.X, L.Y);
}

void AGSRouletteWheel::BeginPlay()
{
	Super::BeginPlay();
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Register(this);
	}
}

void AGSRouletteWheel::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGSUseSubsystem* Use = UGSUseSubsystem::Get(this))
	{
		Use->Unregister(this);
	}
	Super::EndPlay(EndPlayReason);
}

float AGSRouletteWheel::GetTimeLeft() const
{
	return IsSpinning() && Settings ? FMath::Max(Settings->SpinDuration - Elapsed, 0.f) : 0.f;
}

bool AGSRouletteWheel::CanStartSpin(const AGSPlayerState* Player) const
{
	return Settings && Player && !IsSpinning() && Settings->GetPocketCount() > 0 && Player->GetRunCash() >= Price;
}

bool AGSRouletteWheel::StartSpin(AGSPlayerState* Player, int32 ForcedPocket)
{
	if (!CanStartSpin(Player) || !Player->TrySpendRunCash(Price, TEXT("Roulette")))
	{
		return false;
	}
	const int32 Count = Settings->GetPocketCount();
	Stake = Price;
	Price = Settings->GetRaisedPrice(Price);
	Bettor = Player;
	// The winner, rolled now (every pocket equally likely) and not shown until the light stops on it.
	FRandomStream& Stream = UGSRunRandom::GetStream(this);
	const int32 Rolled = Stream.RandRange(0, Count - 1);
	WinningPocket = ForcedPocket >= 0 && ForcedPocket < Count ? ForcedPocket : Rolled;
	StartPocket = LitPocket >= 0 ? LitPocket : 0;
	TotalSteps = FMath::Max(Settings->SpinLaps, 0) * Count + (((WinningPocket - StartPocket) % Count) + Count) % Count;
	Elapsed = 0.f;
	Phase = EGSRoulettePhase::Spinning;
	SetLitPocket(StartPocket);
	SetLightShown(true);

	if (const AGSGameState* GS = GetWorld()->GetGameState<AGSGameState>())
	{
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->RecordRouletteSpin(Stake);
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[roulette] %s spins for $%d (next $%d)%s; run cash $%d"), *Player->GetName(), Stake, Price,
		ForcedPocket >= 0 ? *FString::Printf(TEXT(", winner set to %s"), *Settings->DescribePocket(WinningPocket)) : TEXT(""), Player->GetRunCash());
	return true;
}

void AGSRouletteWheel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds); // game time: a pause (level-up, a casino screen) stops the spin
	if (BallPivot)
	{
		BallPivot->AddLocalRotation(FRotator(0.f, BallTurnSpeed * DeltaSeconds, 0.f)); // cosmetic
	}
	if (!Settings)
	{
		return;
	}
	if (Phase == EGSRoulettePhase::Spinning)
	{
		Elapsed += DeltaSeconds;
		const float T = FMath::Clamp(Elapsed / FMath::Max(Settings->SpinDuration, 0.01f), 0.f, 1.f);
		const float Progress = 1.f - FMath::Pow(1.f - T, FMath::Max(Settings->SlowdownPower, 1.f));
		const int32 Steps = FMath::Min(FMath::FloorToInt(Progress * static_cast<float>(TotalSteps) + 0.001f), TotalSteps);
		const int32 Count = Settings->GetPocketCount();
		SetLitPocket((StartPocket + Steps) % Count);
		if (T >= 1.f)
		{
			FinishSpin();
		}
	}
	else if (Phase == EGSRoulettePhase::Flashing)
	{
		Elapsed += DeltaSeconds;
		if (Elapsed >= Settings->FlashDuration)
		{
			Phase = EGSRoulettePhase::Idle;
			SetLightShown(false);
		}
		else
		{
			const float Cycle = FMath::Fmod(Elapsed * Settings->FlashRate, 1.f);
			SetLightShown(Cycle < 0.5f);
		}
	}
}

void AGSRouletteWheel::SetLitPocket(int32 Index)
{
	LitPocket = Index;
	if (LightPivot && Settings)
	{
		LightPivot->SetRelativeRotation(FRotator(0.f, Settings->GetPocketYaw(Index), 0.f));
	}
}

void AGSRouletteWheel::SetLightShown(bool bShown)
{
	if (PocketMarker)
	{
		PocketMarker->SetVisibility(bShown);
	}
	if (PocketLight)
	{
		PocketLight->SetIntensity(PocketLightIntensity);
		PocketLight->SetVisibility(bShown);
	}
}

void AGSRouletteWheel::FinishSpin()
{
	SetLitPocket(WinningPocket);
	Phase = EGSRoulettePhase::Flashing;
	Elapsed = 0.f;

	FGSRouletteResult Result;
	Result.WinningPocket = WinningPocket;
	Result.Stake = Stake;
	AGSPlayerState* Player = Bettor.Get();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	const bool bAlive = Pawn && !(Health && Health->IsDead());
	Result.PlayerPocket = bAlive ? GetPocketUnder(Pawn) : INDEX_NONE;

	const EGSRouletteColor WinColor = Settings->GetPocketColor(WinningPocket);
	int32 Prizes = 0;
	EGSUpgradeRarity FixedRarity = Settings->JackpotRarity;
	if (Result.PlayerPocket == WinningPocket && Result.PlayerPocket != INDEX_NONE)
	{
		Result.bJackpot = true; // in place of the colour win
		Prizes = Settings->JackpotItems;
	}
	else if (Result.PlayerPocket != INDEX_NONE && WinColor != EGSRouletteColor::Green && Settings->GetPocketColor(Result.PlayerPocket) == WinColor)
	{
		Result.bColorWin = true;
		Prizes = Settings->ColorWinItems;
	}
	else
	{
		Result.Reason = !Player ? TEXT("no bettor") : !bAlive ? TEXT("dead") : Result.PlayerPocket == INDEX_NONE ? TEXT("off the wheel")
			: FString::Printf(TEXT("on %s"), *Settings->DescribePocket(Result.PlayerPocket));
	}

	FString Given;
	if (Prizes > 0 && Player)
	{
		FRandomStream& Stream = UGSRunRandom::GetStream(this);
		const AGSGameMode* GameMode = GetWorld()->GetAuthGameMode<AGSGameMode>();
		const UGSItemPool* Pool = GameMode ? GameMode->GetItemPool() : nullptr;
		const UGSSlotMachineSettings* SlotSettings = GameMode ? GameMode->GetSlotMachineSettings() : nullptr;
		UGSItemComponent* Items = Player->GetItemComponent();
		const UAbilitySystemComponent* ASC = Player->GetAbilitySystemComponent();
		const float Luck = ASC ? FMath::Max(ASC->GetNumericAttribute(UGSAttributeSet::GetLuckAttribute()), 0.f) : 0.f;
		for (int32 i = 0; i < Prizes; ++i)
		{
			EGSUpgradeRarity Rarity = FixedRarity;
			if (Result.bColorWin)
			{
				// The slot machines' high bet's weights with Luck, never below Epic.
				const EGSUpgradeRarity Rolled = SlotSettings ? SlotSettings->RollRarity(Stream, Settings->ColorWinSlotBet, Luck) : Settings->ColorWinMinRarity;
				Rarity = static_cast<EGSUpgradeRarity>(FMath::Max(static_cast<uint8>(Rolled), static_cast<uint8>(Settings->ColorWinMinRarity)));
			}
			const UGSUpgradeData* Item = Pool && Items ? Pool->PickPrize(Stream, *Items, Rarity) : nullptr;
			const float Value = Item ? Items->GrantItem(Item, Rarity, TEXT("Roulette")) : 0.f;
			if (Item && Value > 0.f)
			{
				Result.Items.Add(Item);
				Result.Rarities.Add(Rarity);
				Given += FString::Printf(TEXT("%s%s %s (%s)"), Given.IsEmpty() ? TEXT("") : TEXT(", "), *UGSUpgradeData::GetRarityName(Rarity),
					*GetNameSafe(Item), *Item->FormatValue(Value));
			}
			else
			{
				Result.Cash += FMath::RoundToInt(static_cast<float>(Stake) * Settings->NoItemStakeMultiplier); // every item at its limit
			}
		}
		if (Result.Cash > 0)
		{
			Player->AddRunCash(Result.Cash, TEXT("Roulette"));
		}
	}

	if (const AGSGameState* GS = GetWorld()->GetGameState<AGSGameState>())
	{
		if (UGSRunStats* Stats = GS->GetRunStats())
		{
			Stats->RecordRouletteResult(Result.Items.Num());
		}
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[roulette] %s stopped on %s; %s stood on %s -> %s%s"), *Describe(), *Settings->DescribePocket(WinningPocket),
		*GetNameSafe(Player), *Settings->DescribePocket(Result.PlayerPocket),
		Result.bJackpot ? *FString::Printf(TEXT("JACKPOT: %s"), *Given) : Result.bColorWin ? *FString::Printf(TEXT("%s wins: %s"), *UGSRouletteSettings::GetColorName(WinColor), *Given)
			: *FString::Printf(TEXT("nothing (%s)"), *Result.Reason),
		Result.Cash > 0 ? *FString::Printf(TEXT(", $%d"), Result.Cash) : TEXT(""));
	LastResult = Result;
	++SpinsFinished;
	Bettor.Reset();
}

int32 AGSRouletteWheel::GetPocketAt(const FVector& Location) const
{
	if (!Settings)
	{
		return INDEX_NONE;
	}
	const FVector Local = GetActorTransform().InverseTransformPositionNoScale(Location);
	const float Radius = FVector2D(Local.X, Local.Y).Size();
	if (Radius < Settings->PocketInnerRadius || Radius > Settings->PocketOuterRadius || Local.Z > Settings->MaxPocketHeight || Local.Z < -100.f)
	{
		return INDEX_NONE;
	}
	return Settings->GetPocketAtYaw(FMath::RadiansToDegrees(FMath::Atan2(Local.Y, Local.X)));
}

int32 AGSRouletteWheel::GetPocketUnder(const APawn* Pawn) const
{
	if (!Pawn)
	{
		return INDEX_NONE;
	}
	FVector Feet = Pawn->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		Feet.Z -= Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	return GetPocketAt(Feet);
}

FVector AGSRouletteWheel::GetPocketLocation(int32 Index, float RadiusAlpha) const
{
	if (!Settings)
	{
		return GetActorLocation();
	}
	const float Radius = FMath::Lerp(Settings->PocketInnerRadius, Settings->PocketOuterRadius, RadiusAlpha);
	const FVector Local = FRotator(0.f, Settings->GetPocketYaw(Index), 0.f).RotateVector(FVector(Radius, 0.f, 0.f));
	return GetActorTransform().TransformPositionNoScale(Local);
}

bool AGSRouletteWheel::IsInUseRange(const APawn* Pawn) const
{
	if (!Pawn || !Settings || IsSpinning())
	{
		return false;
	}
	const FVector Delta = Pawn->GetActorLocation() - GetActorLocation();
	return Delta.Size2D() <= Settings->UseRadius && FMath::Abs(Delta.Z) <= Settings->UseHeight;
}

bool AGSRouletteWheel::UseBy(AGSPlayerController* Controller)
{
	return Controller && Controller->UseRouletteWheel(this);
}

TArray<AGSRouletteWheel*> AGSRouletteWheel::GetAll(const UWorld* World)
{
	TArray<AGSRouletteWheel*> Wheels;
	if (World)
	{
		for (TActorIterator<AGSRouletteWheel> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				Wheels.Add(*It);
			}
		}
	}
	return Wheels;
}

AGSRouletteWheel* AGSRouletteWheel::Get(const UWorld* World)
{
	const TArray<AGSRouletteWheel*> Wheels = GetAll(World);
	return Wheels.Num() > 0 ? Wheels[0] : nullptr;
}
