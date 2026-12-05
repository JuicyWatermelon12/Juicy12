// BanditBaller

#include "GSLuckyCoinComponent.h"
#include "GSFrameProfile.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GSAttributeSet.h"
#include "GSCriticalHit.h"
#include "GSCharacter.h"
#include "GSEnemyCharacter.h"
#include "GSGameMode.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"
#include "GSLuckyCoinSettings.h"
#include "GSCrowdSubsystem.h"
#include "GSProjectileSubsystem.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** At most this many owed flips in one frame (a runaway guard). */
	constexpr int32 MaxFlipsPerFrame = 16;
}

UGSLuckyCoinComponent::UGSLuckyCoinComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics; // flip from where the character is after it moved this frame
}

AGSCharacter* UGSLuckyCoinComponent::GetCharacter() const
{
	return Cast<AGSCharacter>(GetOwner());
}

const UGSLuckyCoinSettings* UGSLuckyCoinComponent::GetSettings() const
{
	const AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	return GameMode ? GameMode->GetLuckyCoinSettings() : nullptr;
}

int32 UGSLuckyCoinComponent::GetLevel() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(0, FMath::RoundToInt(ASC->GetNumericAttribute(UGSAttributeSet::GetLuckyCoinLevelAttribute()))) : 0;
}

float UGSLuckyCoinComponent::GetPower() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(0.f, ASC->GetNumericAttribute(UGSAttributeSet::GetLuckyCoinPowerAttribute())) : 0.f;
}

float UGSLuckyCoinComponent::GetDamageMultiplier() const
{
	const UGSLuckyCoinSettings* Settings = GetSettings();
	return Settings ? Settings->GetDamageMultiplier(GetPower()) : 1.f;
}

int32 UGSLuckyCoinComponent::GetBounces() const
{
	const UGSLuckyCoinSettings* Settings = GetSettings();
	return Settings ? Settings->GetBounces(GetPower()) : 0;
}

float UGSLuckyCoinComponent::GetHitDamage() const
{
	const UGSLuckyCoinSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return Settings && ASC ? Settings->Damage * GetDamageMultiplier() * ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()) : 0.f;
}

double UGSLuckyCoinComponent::GetFlipInterval() const
{
	const UGSLuckyCoinSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	// Prompt 75: divided by the player's Fire Rate.
	const double FireRate = GSCombat::GetFireRate(Character ? Character->GetAbilitySystemComponent() : nullptr);
	return Settings ? FMath::Max(static_cast<double>(Settings->FlipInterval) / FireRate, 0.05) : 0.0;
}

FVector UGSLuckyCoinComponent::GetThrowOrigin() const
{
	const AGSCharacter* Character = GetCharacter();
	const UGSLuckyCoinSettings* Settings = GetSettings();
	if (!Character)
	{
		return FVector::ZeroVector;
	}
	const FVector Offset = Settings ? Settings->ThrowOffset : FVector::ZeroVector;
	return Character->GetActorLocation() + FRotator(0.f, Character->GetActorRotation().Yaw, 0.f).RotateVector(Offset);
}

bool UGSLuckyCoinComponent::CanFlip() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	if (!ASC || !GetSettings() || GetLevel() <= 0 || !Character->HasAuthority())
	{
		return false;
	}
	const UGSHealthComponent* Health = Character->GetHealthComponent();
	return !(Health && Health->IsDead())
		&& !ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead)
		&& !ASC->HasMatchingGameplayTag(GSGameplayTags::State_SafeZone);
}

bool UGSLuckyCoinComponent::HasClearLine(const FVector& From, const FGSTarget& Candidate) const
{
	// World geometry blocks the line; other enemies and the player don't (pawns aren't queried).
	return GSTargets::HasClearLine(GetWorld(), From, Candidate, GetOwner());
}

bool UGSLuckyCoinComponent::IsValidTarget(const FGSTarget& Candidate) const
{
	const UGSLuckyCoinSettings* Settings = GetSettings();
	FVector Center;
	return Settings && GSTargets::IsAlive(GetWorld(), Candidate) && GSTargets::GetCenter(GetWorld(), Candidate, Center)
		&& FVector::DistSquared(Center, GetThrowOrigin()) <= FMath::Square(Settings->Range)
		&& HasClearLine(GetThrowOrigin(), Candidate);
}

FGSTarget UGSLuckyCoinComponent::FindAnyTarget() const
{
	const UGSLuckyCoinSettings* Settings = GetSettings();
	if (!Settings)
	{
		return FGSTarget();
	}
	// Enemies and light cops (Prompt 61g), nearest first; the first with a clear line.
	const FVector From = GetThrowOrigin();
	TArray<TPair<float, FGSTarget>> Candidates;
	GSTargets::GatherNearest(GetWorld(), From, Settings->Range, Candidates);
	if (!Settings->bCanTargetFlyingEnemies)
	{
		GSTargets::RemoveFlying(Candidates); // Prompt 66f (on for the Lucky Coin: it reaches a Drone)
	}
	for (const TPair<float, FGSTarget>& Candidate : Candidates)
	{
		if (HasClearLine(From, Candidate.Value))
		{
			return Candidate.Value;
		}
	}
	return FGSTarget();
}

FGSTarget UGSLuckyCoinComponent::FindAnyBounceTarget(const FVector& From, const TArray<TWeakObjectPtr<AActor>>& Exclude, const TArray<int32>& ExcludeCops) const
{
	const UGSLuckyCoinSettings* Settings = GetSettings();
	if (!Settings)
	{
		return FGSTarget();
	}
	TArray<TPair<float, FGSTarget>> Candidates;
	GSTargets::GatherNearest(GetWorld(), From, Settings->BounceRange, Candidates);
	if (!Settings->bCanTargetFlyingEnemies)
	{
		GSTargets::RemoveFlying(Candidates);
	}
	for (const TPair<float, FGSTarget>& Candidate : Candidates)
	{
		const bool bExcluded = Candidate.Value.IsCrowd() ? ExcludeCops.Contains(Candidate.Value.CrowdId)
			: Exclude.Contains(TWeakObjectPtr<AActor>(Candidate.Value.GetEnemy()));
		if (!bExcluded && HasClearLine(From, Candidate.Value))
		{
			return Candidate.Value;
		}
	}
	return FGSTarget();
}

void UGSLuckyCoinComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::LuckyCoin); // Prompt 61i: gs.Crowd.Stats
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const UGSLuckyCoinSettings* Settings = GetSettings();
	const int32 Level = GetLevel();
	const float Power = Level > 0 ? GetPower() : 0.f;
	if (Settings && (Level != LoggedLevel || !FMath::IsNearlyEqual(Power, LoggedPower)))
	{
		if (Level > 0)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[coin] %s: Lucky Coin %d pick(s), power %g -> x%.2f damage (%.1f per hit), %d bounce(s) (up to %d hits a flip), every %.2f s"),
				*GetNameSafe(GetOwner()), Level, Power, Settings->GetDamageMultiplier(Power), Settings->Damage * Settings->GetDamageMultiplier(Power),
				Settings->GetBounces(Power), 1 + Settings->GetBounces(Power), Settings->FlipInterval);
		}
		else if (LoggedLevel > 0)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[coin] %s: Lucky Coin removed"), *GetNameSafe(GetOwner()));
		}
		LoggedLevel = Level;
		LoggedPower = Power;
	}
	if (Level <= 0)
	{
		FlipsDone = Flips; // a new run released the coins in the air without a callback
	}
	if (Level > 0 && Settings && !bPrewarmed)
	{
		if (UGSProjectileSubsystem* Projectiles = GetWorld()->GetSubsystem<UGSProjectileSubsystem>())
		{
			Projectiles->Prewarm(Settings->PoolPrewarm);
			bPrewarmed = true;
		}
	}
	UpdateFlipping(DeltaTime);
}

void UGSLuckyCoinComponent::StopFlipping(double Now)
{
	Target.Reset();
	bFlipping = false;
	// Nothing is banked while idle: the next target gets a coin at once, but never sooner than one interval after the
	// last flip.
	NextFlipTime = FMath::Max(NextFlipTime, Now);
}

void UGSLuckyCoinComponent::UpdateFlipping(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!CanFlip())
	{
		StopFlipping(Now);
		return;
	}
	const double Interval = GetFlipInterval();

	TargetRefreshRemaining -= DeltaSeconds;
	if (TargetRefreshRemaining <= 0.f || !IsValidTarget(Target))
	{
		Target = FindAnyTarget();
		TargetRefreshRemaining = GetSettings()->TargetRefreshInterval;
	}
	if (!Target.IsSet())
	{
		StopFlipping(Now);
		return;
	}

	if (!bFlipping)
	{
		bFlipping = true;
		NextFlipTime = FMath::Max(NextFlipTime, Now);
		BurstStartTime = NextFlipTime;
		BurstShots = 0;
	}
	// Every flip due by now, each on its own scheduled time (a long frame flips all it owes).
	for (int32 Guard = 0; NextFlipTime <= Now && Guard < MaxFlipsPerFrame; ++Guard)
	{
		if (!IsValidTarget(Target))
		{
			Target = FindAnyTarget();
			if (!Target.IsSet())
			{
				StopFlipping(Now);
				return;
			}
		}
		// Prompt 75 (Projectile Count): extra coins, each its own flip, at the next nearest targets (the same one if it is
		// the only one).
		const AGSCharacter* Character = GetCharacter();
		const int32 Extra = GSCombat::RollExtraProjectiles(Character ? Character->GetAbilitySystemComponent() : nullptr);
		for (const FGSTarget& Each : FindTargetsFor(Target, 1 + Extra))
		{
			FlipAt(Each, static_cast<float>(Now - NextFlipTime));
		}
		ExtraFlips += Extra;
		NextFlipTime += Interval;
		++BurstShots;
	}
}

void UGSLuckyCoinComponent::FlipAt(const FGSTarget& AtTarget, float Lateness)
{
	const UGSLuckyCoinSettings* Settings = GetSettings();
	if (!AtTarget.IsSet() || !Settings)
	{
		return;
	}
	TSharedRef<FFlip> Flip = MakeShared<FFlip>();
	Flip->BouncesLeft = GetBounces();
	Flip->Damage = GetHitDamage(); // set at the flip, like the projectiles
	++Flips;
	LaunchCoin(Flip, GetThrowOrigin(), AtTarget, Lateness);

	// Placeholder sound (local: single-player). TODO(co-op): play it on every machine.
	if (Settings->FlipSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Settings->FlipSound, GetThrowOrigin());
	}
}

void UGSLuckyCoinComponent::LaunchCoin(const TSharedRef<FFlip>& Flip, const FVector& Start, const FGSTarget& AtTarget, float Lateness)
{
	AGSCharacter* Character = GetCharacter();
	UAbilitySystemComponent* SourceASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	UGSProjectileSubsystem* Projectiles = GetWorld()->GetSubsystem<UGSProjectileSubsystem>();
	const UGSLuckyCoinSettings* Settings = GetSettings();
	FVector TargetCenter;
	if (!SourceASC || !Projectiles || !Settings || !GSTargets::GetCenter(GetWorld(), AtTarget, TargetCenter))
	{
		EndFlip(Flip);
		return;
	}

	FGSProjectileLaunch Launch;
	Launch.Direction = (TargetCenter - Start).GetSafeNormal(); // homing does the rest
	// A late coin (flipped in a frame after its scheduled time) starts as far along as it would be by now.
	const float Late = FMath::Clamp(Lateness, 0.f, Settings->CoinLifetime);
	Launch.Start = Start + Launch.Direction * Settings->CoinSpeed * Late;
	Launch.Speed = Settings->CoinSpeed;
	Launch.Lifetime = FMath::Max(Settings->CoinLifetime - Late, 0.01f);
	// Prompt 75: Size widens how the coin hits, and how it looks.
	const float Size = GSCombat::GetSize(SourceASC);
	Launch.Radius = Settings->CoinRadius * Size;
	Launch.Damage = Flip->Damage;
	Launch.SourceASC = SourceASC;
	Launch.DamageEffect = Settings->DamageEffect;
	Launch.DamageSource = GSGameplayTags::Damage_Source_LuckyCoin;
	Launch.Mesh = Settings->CoinMesh;
	Launch.Material = Settings->CoinMaterial;
	Launch.Scale = Settings->CoinScale * Size;
	Launch.ImpactEffect = Settings->ImpactEffect;
	Launch.ImpactEffectScale = Settings->ImpactEffectScale;
	Launch.HomingTarget = AtTarget.GetEnemy();
	Launch.HomingCrowdId = AtTarget.CrowdId;
	Launch.HomingTurnRate = Settings->HomingTurnRate;
	Launch.SpinRate = Settings->CoinSpinRate;
	Launch.IgnoredTargets = Flip->Hit; // never the same enemy twice in one flip
	Launch.IgnoredCrowdIds = Flip->HitCops; // nor the same light cop
	TWeakObjectPtr<UGSLuckyCoinComponent> WeakThis(this);
	Launch.OnFinished = [WeakThis, Flip](EGSProjectileEnd Reason, AActor* HitActor, int32 HitCrowdId, const FVector& Where)
	{
		if (UGSLuckyCoinComponent* Self = WeakThis.Get())
		{
			Self->HandleCoinFinished(Flip, Reason, HitActor, HitCrowdId, Where);
		}
	};
	if (!Projectiles->FireProjectile(Launch))
	{
		EndFlip(Flip);
	}
}

void UGSLuckyCoinComponent::HandleCoinFinished(const TSharedRef<FFlip>& Flip, EGSProjectileEnd Reason, AActor* HitActor, int32 HitCrowdId, const FVector& Where)
{
	if (Reason != EGSProjectileEnd::HitTarget || (!HitActor && HitCrowdId == INDEX_NONE))
	{
		EndFlip(Flip); // a miss: the wall or the end of its flight
		return;
	}
	// Where the bounce is measured from: the enemy just hit (a light cop that died of the hit is still where it fell).
	FVector HitCenter = Where;
	if (HitActor)
	{
		Flip->Hit.Add(HitActor);
		HitCenter = HitActor->GetActorLocation();
	}
	else
	{
		Flip->HitCops.Add(HitCrowdId);
		if (const UGSCrowdSubsystem* Crowd = GSTargets::GetCrowd(GetWorld()))
		{
			Crowd->GetCopCenter(HitCrowdId, HitCenter);
		}
	}
	++HitsDealt;
	if (Flip->BouncesLeft <= 0 || !CanFlip())
	{
		EndFlip(Flip);
		return;
	}
	// Bounce: the nearest other living enemy or light cop within reach of the one just hit, not hit yet this flip.
	const FGSTarget Next = FindAnyBounceTarget(HitCenter, Flip->Hit, Flip->HitCops);
	if (!Next.IsSet())
	{
		EndFlip(Flip); // nobody else in bounce range
		return;
	}
	--Flip->BouncesLeft;
	LaunchCoin(Flip, Where, Next, 0.f);
}

void UGSLuckyCoinComponent::EndFlip(const TSharedRef<FFlip>& Flip)
{
	++FlipsDone;
	LastFlipHits = Flip->Hit;
	LastFlipCrowdHits = Flip->HitCops;
	LastFlipDamage = Flip->Damage;
	UE_LOG(LogBanditBaller, Verbose, TEXT("[coin] flip done: %d hit(s), %.1f damage each"), Flip->Hit.Num() + Flip->HitCops.Num(), Flip->Damage);
}

TArray<FGSTarget> UGSLuckyCoinComponent::FindTargetsFor(const FGSTarget& First, int32 Count) const
{
	TArray<FGSTarget> Ordered = { First };
	const UGSLuckyCoinSettings* Settings = GetSettings();
	if (Settings && Count > 1)
	{
		// Prompt 75: the next nearest with a clear line (at most a few line checks per extra coin).
		const FVector From = GetThrowOrigin();
		TArray<TPair<float, FGSTarget>> Candidates;
		GSTargets::GatherNearest(GetWorld(), From, Settings->Range, Candidates);
		if (!Settings->bCanTargetFlyingEnemies)
		{
			GSTargets::RemoveFlying(Candidates);
		}
		int32 Checks = 0;
		for (const TPair<float, FGSTarget>& Candidate : Candidates)
		{
			if (Ordered.Num() >= Count || Checks >= Count * 4)
			{
				break;
			}
			if (Candidate.Value != First)
			{
				++Checks;
				if (HasClearLine(From, Candidate.Value))
				{
					Ordered.Add(Candidate.Value);
				}
			}
		}
	}
	return GSTargets::PickForExtras(GetWorld(), Ordered, Count);
}
