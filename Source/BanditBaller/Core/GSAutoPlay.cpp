// BanditBaller

#include "GSAutoPlay.h"
#include "BanditBaller.h"
#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GSAbilitySystemComponent.h"
#include "GSCharacter.h"
#include "GSCrowdSubsystem.h"
#include "GSGameMode.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"
#include "GSPlayerController.h"
#include "GSPlayerState.h"
#include "GSRouletteWheel.h"
#include "GSSlotMachine.h"
#include "GSWeaponComponent.h"
#include "GSWeaponData.h"
#include "HAL/IConsoleManager.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

namespace GSAutoPlayLocal
{
	TAutoConsoleVariable<int32> CVarAutoPlay(
		TEXT("gs.Debug.AutoPlay"), 0,
		TEXT("Prompt 89, measuring: 1 = the automatic player plays the run by fixed rules (a wide loop away from thick groups, ")
		TEXT("shoots the nearest enemy in sight, takes card offers by the auto-pick rule, spins the low bet at the nearest slot ")
		TEXT("machine when it can pay and no enemy is within 10 m). 2 = the same without gambling, and level-up offers are dropped ")
		TEXT("(a fixed build). 0 = off. No god mode; its run logs name it and aren't marked as cheating."),
		ECVF_Cheat);

	/** The loop: points on a circle round the plaza's wheel (between the wheel's rim, 20 m, and the palms, 32 m). */
	constexpr float AutoPlayLoopRadius = 2600.f;
	constexpr int32 AutoPlayLoopPoints = 12;
	constexpr float AutoPlayPointReach = 400.f;
	constexpr float AutoPlayPathPointReach = 150.f;
	constexpr double AutoPlayRepathInterval = 0.5;
	/** A thick group: this many guards within this distance pushes it away; one closer than the turn distance in front turns it round. */
	constexpr float AutoPlayGroupRadius = 1500.f;
	constexpr int32 AutoPlayGroupCount = 6;
	constexpr float AutoPlayTurnDistance = 1000.f;
	constexpr double AutoPlayTurnCooldown = 3.0;
	/** Targets: re-chosen this often, from this many nearest, within the gun's range up to this. */
	constexpr double AutoPlayTargetInterval = 0.1;
	constexpr int32 AutoPlayTargetCandidates = 16;
	constexpr float AutoPlayMaxRange = 8000.f;
	/** Slot machines: no enemy within this, decided this often. */
	constexpr float AutoPlaySlotClearRadius = 1000.f;
	constexpr double AutoPlayDecideInterval = 0.5;
	/** Stuck: slower than this for this long. */
	constexpr float AutoPlayStuckSpeed = 100.f;
	constexpr double AutoPlayStuckTime = 1.5;

	FVector AutoPlayFlat(const FVector& V)
	{
		return FVector(V.X, V.Y, 0.f);
	}

	bool AutoPlayAnyEnemyWithin(UWorld& World, const FVector& Location, float Radius)
	{
		TArray<FGSTarget> Near;
		GSTargets::GatherInSphere(&World, Location, Radius, Near);
		return Near.Num() > 0;
	}
}

int32 GSAutoPlay::GetMode()
{
#if UE_BUILD_SHIPPING
	return 0;
#else
	return GSAutoPlayLocal::CVarAutoPlay.GetValueOnGameThread();
#endif
}

bool GSAutoPlay::IsEnabled()
{
	return GetMode() > 0;
}

FString FGSAutoPlay::Describe() const
{
	return FString::Printf(TEXT("%s, loop point %d (%s), target %s, %d spins (%d trips, %d called off), %d frames firing"),
		Mode == EMode::Loop ? TEXT("loop") : TEXT("to a slot machine"), LoopIndex, LoopDir > 0 ? TEXT("forward") : TEXT("back"),
		Target.IsSet() ? *GSTargets::Describe(Target) : TEXT("none"), Spins, TripsStarted, TripsAbandoned, ShotFrames);
}

void FGSAutoPlay::SetUpLoop(const UWorld& World, const FVector& PawnLocation)
{
	using namespace GSAutoPlayLocal;
	// Round the plaza's roulette wheel on the Strip; elsewhere a circle through where it starts.
	LoopCenter = PawnLocation + FVector(AutoPlayLoopRadius, 0.f, 0.f);
	for (TActorIterator<AGSRouletteWheel> It(&World); It; ++It)
	{
		LoopCenter = It->GetActorLocation();
		break;
	}
	LoopCenter.Z = PawnLocation.Z;
	// Start at the loop point nearest the pawn.
	float Best = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < AutoPlayLoopPoints; ++Index)
	{
		const float D = FVector::DistSquared2D(GetLoopPoint(Index), PawnLocation);
		if (D < Best)
		{
			Best = D;
			LoopIndex = Index;
		}
	}
	bLoopReady = true;
}

FVector FGSAutoPlay::GetLoopPoint(int32 Index) const
{
	using namespace GSAutoPlayLocal;
	const float Angle = 2.f * UE_PI * static_cast<float>(Index) / static_cast<float>(AutoPlayLoopPoints);
	return LoopCenter + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * AutoPlayLoopRadius;
}

void FGSAutoPlay::Repath(UWorld& World, const FVector& From, const FVector& Goal, double Now)
{
	PathPoints.Reset();
	PathIndex = 1;
	PathGoal = Goal;
	NextPathAt = Now + GSAutoPlayLocal::AutoPlayRepathInterval;
	const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(&World, From, Goal);
	if (Path && Path->IsValid() && Path->PathPoints.Num() >= 2)
	{
		PathPoints = Path->PathPoints;
	}
	else
	{
		PathPoints = { From, Goal }; // no NavMesh: straight there
	}
}

void FGSAutoPlay::UpdateTarget(UWorld& World, const AGSPlayerController& PC, const APawn& Pawn, double Now)
{
	using namespace GSAutoPlayLocal;
	if (Now < NextTargetAt && Target.IsSet() && GSTargets::IsAlive(&World, Target))
	{
		return;
	}
	NextTargetAt = Now + AutoPlayTargetInterval;
	Target.Reset();
	const AGSCharacter* Character = Cast<AGSCharacter>(&Pawn);
	const UGSWeaponComponent* Weapons = Character ? Character->GetWeaponComponent() : nullptr;
	const UGSWeaponData* Weapon = Weapons ? Weapons->GetCurrentWeaponData() : nullptr;
	const float Range = FMath::Min(Weapon ? Weapon->Range : AutoPlayMaxRange, AutoPlayMaxRange);
	const FVector Eye = PC.PlayerCameraManager ? PC.PlayerCameraManager->GetCameraLocation() : Pawn.GetPawnViewLocation();
	TArray<TPair<float, FGSTarget>> Candidates;
	GSTargets::GatherNearest(&World, Pawn.GetActorLocation(), Range, Candidates);
	for (int32 Index = 0; Index < Candidates.Num() && Index < AutoPlayTargetCandidates; ++Index)
	{
		if (GSTargets::HasClearLine(&World, Eye, Candidates[Index].Value, &Pawn))
		{
			Target = Candidates[Index].Value;
			return;
		}
	}
}

void FGSAutoPlay::AimAndFire(AGSPlayerController& PC, UWorld& World)
{
	const AGSCharacter* Character = Cast<AGSCharacter>(PC.GetPawn());
	const AGSPlayerState* PS = PC.GetPlayerState<AGSPlayerState>();
	UGSAbilitySystemComponent* ASC = PS ? PS->GetGSAbilitySystemComponent() : nullptr;
	FVector Center;
	if (!Character || !ASC || !Target.IsSet() || !GSTargets::GetCenter(&World, Target, Center))
	{
		return;
	}
	PC.SetControlRotation(Character->GetControlRotationToAim(Center));
	const UGSWeaponComponent* Weapons = Character->GetWeaponComponent();
	if (Weapons && Weapons->GetCurrentWeaponData() && Weapons->GetCurrentAmmo() <= 0)
	{
		ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Reload);
		ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Reload);
		return;
	}
	ASC->AbilityInputTagPressed(GSGameplayTags::Ability_Fire);
	ASC->AbilityInputTagReleased(GSGameplayTags::Ability_Fire);
	++ShotFrames;
}

void FGSAutoPlay::Decide(AGSPlayerController& PC, UWorld& World, const APawn& Pawn, double Now)
{
	using namespace GSAutoPlayLocal;
	if (Now < NextDecideAt)
	{
		return;
	}
	NextDecideAt = Now + AutoPlayDecideInterval;
	AGSPlayerState* PS = PC.GetPlayerState<AGSPlayerState>();
	AGSGameMode* GameMode = World.GetAuthGameMode<AGSGameMode>();
	if (!PS || !GameMode || GSAutoPlay::GetMode() != 1)
	{
		Mode = EMode::Loop;
		return;
	}
	const FVector Here = Pawn.GetActorLocation();
	const bool bClear = !AutoPlayAnyEnemyWithin(World, Here, AutoPlaySlotClearRadius);
	if (Mode == EMode::Loop)
	{
		AGSSlotMachine* Machine = AGSSlotMachine::FindNearest(&World, Here);
		if (Machine && bClear && PS->GetRunCash() >= Machine->GetBetPrice(0))
		{
			Mode = EMode::ToSlot;
			SlotTarget = Machine;
			++TripsStarted;
			Repath(World, Here, Machine->GetActorLocation(), Now);
			UE_LOG(LogBanditBaller, Log, TEXT("[autoplay] to %s (low bet $%d, run cash $%d)"), *Machine->Describe(), Machine->GetBetPrice(0), PS->GetRunCash());
		}
		return;
	}
	// On the way to a machine.
	AGSSlotMachine* Machine = SlotTarget.Get();
	if (!Machine || PS->GetRunCash() < Machine->GetBetPrice(0) || !bClear)
	{
		++TripsAbandoned;
		UE_LOG(LogBanditBaller, Log, TEXT("[autoplay] slot trip called off (%s)"), !Machine ? TEXT("no machine") : !bClear ? TEXT("an enemy within 10 m") : TEXT("not enough run cash"));
		Mode = EMode::Loop;
		Repath(World, Here, GetLoopPoint(LoopIndex), Now);
		return;
	}
	if (Machine->IsInUseRange(&Pawn))
	{
		FGSSlotResult Result;
		const int32 Price = Machine->GetBetPrice(0);
		if (GameMode->OpenSlotMachine(PS, Machine))
		{
			const bool bSpun = GameMode->SpinSlotMachine(PS, 0, Result);
			GameMode->CloseSlotMachine(PS);
			Spins += bSpun ? 1 : 0;
			UE_LOG(LogBanditBaller, Log, TEXT("[autoplay] spun the low bet ($%d) at %s: %s; run cash $%d"), Price, *Machine->Describe(),
				bSpun ? TEXT("done") : TEXT("refused"), PS->GetRunCash());
		}
		Mode = EMode::Loop;
		Repath(World, Here, GetLoopPoint(LoopIndex), Now);
	}
}

FVector FGSAutoPlay::Steer(UWorld& World, const APawn& Pawn, double Now)
{
	using namespace GSAutoPlayLocal;
	const FVector Here = Pawn.GetActorLocation();
	FVector Goal;
	if (Mode == EMode::ToSlot && SlotTarget.IsValid())
	{
		Goal = SlotTarget->GetActorLocation();
	}
	else
	{
		if (FVector::Dist2D(Here, GetLoopPoint(LoopIndex)) < AutoPlayPointReach)
		{
			LoopIndex = (LoopIndex + LoopDir + AutoPlayLoopPoints) % AutoPlayLoopPoints;
			NextPathAt = 0.0;
		}
		Goal = GetLoopPoint(LoopIndex);
	}
	if (Now >= NextPathAt || !Goal.Equals(PathGoal, 1.f) || PathPoints.Num() < 2)
	{
		Repath(World, Here, Goal, Now);
	}
	while (PathIndex < PathPoints.Num() - 1 && FVector::Dist2D(Here, PathPoints[PathIndex]) < AutoPlayPathPointReach)
	{
		++PathIndex;
	}
	FVector Dir = AutoPlayFlat(PathPoints[FMath::Min(PathIndex, PathPoints.Num() - 1)] - Here).GetSafeNormal();

	// A thick group of guards near: away from its centre; in front and close: round the loop the other way.
	if (UGSCrowdSubsystem* Crowd = UGSCrowdSubsystem::Get(&World))
	{
		TArray<TPair<float, int32>> Near;
		Crowd->GatherInRange(Here, AutoPlayGroupRadius, Near);
		if (Near.Num() >= AutoPlayGroupCount)
		{
			FVector Sum = FVector::ZeroVector;
			float Weight = 0.f;
			for (const TPair<float, int32>& Cop : Near)
			{
				FVector Center;
				if (Crowd->GetCopCenter(Cop.Value, Center))
				{
					const float W = 1.f / FMath::Max(FMath::Sqrt(Cop.Key), 100.f);
					Sum += Center * W;
					Weight += W;
				}
			}
			if (Weight > 0.f)
			{
				const FVector Centre = Sum / Weight;
				const FVector ToGroup = AutoPlayFlat(Centre - Here);
				const float Distance = ToGroup.Size();
				const FVector Away = -ToGroup.GetSafeNormal();
				const float Push = FMath::Clamp(static_cast<float>(Near.Num()) / 20.f, 0.5f, 2.f) * FMath::Clamp(1.f - Distance / AutoPlayGroupRadius, 0.2f, 1.f);
				if (Mode == EMode::Loop && Distance < AutoPlayTurnDistance && FVector::DotProduct(Dir, ToGroup.GetSafeNormal()) > 0.5f
					&& Now - LastFlipAt > AutoPlayTurnCooldown)
				{
					LoopIndex = (LoopIndex - LoopDir + AutoPlayLoopPoints) % AutoPlayLoopPoints; // the point just passed
					LoopDir = -LoopDir;
					LastFlipAt = Now;
					NextPathAt = 0.0;
				}
				Dir = (Dir + Away * Push).GetSafeNormal();
			}
		}
	}

	// Stuck (against something): on to the next loop point (or call a slot trip off), with a fresh path.
	const float Speed = Pawn.GetVelocity().Size2D();
	if (Speed < AutoPlayStuckSpeed)
	{
		SlowSince = SlowSince < 0.0 ? Now : SlowSince;
		if (Now - SlowSince > AutoPlayStuckTime)
		{
			SlowSince = -1.0;
			if (Mode == EMode::ToSlot)
			{
				++TripsAbandoned;
				Mode = EMode::Loop;
				UE_LOG(LogBanditBaller, Log, TEXT("[autoplay] slot trip called off (stuck)"));
			}
			else
			{
				LoopIndex = (LoopIndex + LoopDir + AutoPlayLoopPoints) % AutoPlayLoopPoints;
			}
			NextPathAt = 0.0;
		}
	}
	else
	{
		SlowSince = -1.0;
	}
	return Dir;
}

void FGSAutoPlay::Tick(AGSPlayerController& PC, float DeltaSeconds)
{
	UWorld* World = PC.GetWorld();
	APawn* Pawn = PC.GetPawn();
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Pawn);
	if (!World || !Pawn || World->IsPaused() || (Health && Health->IsDead()) || !World->GetAuthGameMode<AGSGameMode>())
	{
		return; // only in a run, alive and while the game runs
	}
	const double Now = World->GetTimeSeconds();
	if (!bLoopReady)
	{
		SetUpLoop(*World, Pawn->GetActorLocation());
	}
	UpdateTarget(*World, PC, *Pawn, Now);
	AimAndFire(PC, *World);
	Decide(PC, *World, *Pawn, Now);
	const FVector Dir = Steer(*World, *Pawn, Now);
	if (!Dir.IsNearlyZero())
	{
		Pawn->AddMovementInput(Dir, 1.f);
	}
}
