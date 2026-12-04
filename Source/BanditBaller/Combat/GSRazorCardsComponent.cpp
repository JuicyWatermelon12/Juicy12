// BanditBaller

#include "GSRazorCardsComponent.h"
#include "GSFrameProfile.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GSAttributeSet.h"
#include "GSCriticalHit.h"
#include "GSCharacter.h"
#include "GSEnemyCharacter.h"
#include "GSGameMode.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"
#include "GSProjectileSubsystem.h"
#include "GSRazorCardsSettings.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** At most this many owed cards are thrown in one frame (a runaway guard, like the Floating Gun's). */
	constexpr int32 MaxCardsPerFrame = 16;
}

UGSRazorCardsComponent::UGSRazorCardsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics; // throw from where the character is after it moved this frame
}

AGSCharacter* UGSRazorCardsComponent::GetCharacter() const
{
	return Cast<AGSCharacter>(GetOwner());
}

const UGSRazorCardsSettings* UGSRazorCardsComponent::GetSettings() const
{
	const AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	return GameMode ? GameMode->GetRazorCardsSettings() : nullptr;
}

int32 UGSRazorCardsComponent::GetLevel() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(0, FMath::RoundToInt(ASC->GetNumericAttribute(UGSAttributeSet::GetRazorCardsLevelAttribute()))) : 0;
}

float UGSRazorCardsComponent::GetPower() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(0.f, ASC->GetNumericAttribute(UGSAttributeSet::GetRazorCardsPowerAttribute())) : 0.f;
}

double UGSRazorCardsComponent::GetThrowInterval() const
{
	const UGSRazorCardsSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	// Prompt 75: divided by the player's Fire Rate (a change re-times the burst like the power bonus does).
	return Settings ? Settings->GetThrowInterval(GetPower()) / GSCombat::GetFireRate(Character ? Character->GetAbilitySystemComponent() : nullptr) : 0.0;
}

float UGSRazorCardsComponent::GetDamageMultiplier() const
{
	const UGSRazorCardsSettings* Settings = GetSettings();
	return Settings ? Settings->GetDamageMultiplier(GetPower()) : 1.f;
}

FVector UGSRazorCardsComponent::GetThrowOrigin() const
{
	const AGSCharacter* Character = GetCharacter();
	const UGSRazorCardsSettings* Settings = GetSettings();
	if (!Character)
	{
		return FVector::ZeroVector;
	}
	const FVector Offset = Settings ? Settings->ThrowOffset : FVector::ZeroVector;
	return Character->GetActorLocation() + FRotator(0.f, Character->GetActorRotation().Yaw, 0.f).RotateVector(Offset);
}

bool UGSRazorCardsComponent::CanThrow() const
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

bool UGSRazorCardsComponent::HasClearLine(const FGSTarget& Candidate) const
{
	// World geometry blocks the line; other enemies and the player don't (pawns aren't queried).
	return GSTargets::HasClearLine(GetWorld(), GetThrowOrigin(), Candidate, GetOwner());
}

bool UGSRazorCardsComponent::IsValidTarget(const FGSTarget& Candidate) const
{
	const UGSRazorCardsSettings* Settings = GetSettings();
	FVector Center;
	return Settings && GSTargets::IsAlive(GetWorld(), Candidate) && GSTargets::GetCenter(GetWorld(), Candidate, Center)
		&& FVector::DistSquared(Center, GetThrowOrigin()) <= FMath::Square(Settings->Range)
		&& HasClearLine(Candidate);
}

FGSTarget UGSRazorCardsComponent::FindAnyTarget() const
{
	const UGSRazorCardsSettings* Settings = GetSettings();
	if (!Settings)
	{
		return FGSTarget();
	}
	// Enemies and light cops (Prompt 61g), nearest first; the first with a clear line.
	TArray<TPair<float, FGSTarget>> Candidates;
	GSTargets::GatherNearest(GetWorld(), GetThrowOrigin(), Settings->Range, Candidates);
	if (!Settings->bCanTargetFlyingEnemies)
	{
		GSTargets::RemoveFlying(Candidates); // Prompt 66f (on for Razor Cards: they reach a Drone)
	}
	for (const TPair<float, FGSTarget>& Candidate : Candidates)
	{
		if (HasClearLine(Candidate.Value))
		{
			return Candidate.Value;
		}
	}
	return FGSTarget();
}

void UGSRazorCardsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::RazorCards); // Prompt 61i: gs.Crowd.Stats
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const UGSRazorCardsSettings* Settings = GetSettings();
	const int32 Level = GetLevel();
	const float Power = Level > 0 ? GetPower() : 0.f;
	if (Settings && (Level != LoggedLevel || !FMath::IsNearlyEqual(Power, LoggedPower)))
	{
		if (Level > 0)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[cards] %s: Razor Cards %d pick(s), power %g -> x%.2f damage (%.1f per card), %.2f cards/s"),
				*GetNameSafe(GetOwner()), Level, Power, Settings->GetDamageMultiplier(Power), Settings->Damage * Settings->GetDamageMultiplier(Power),
				1.0 / Settings->GetThrowInterval(Power));
		}
		else if (LoggedLevel > 0)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[cards] %s: Razor Cards removed"), *GetNameSafe(GetOwner()));
		}
		LoggedLevel = Level;
		LoggedPower = Power;
	}
	if (Level > 0 && Settings && !bPrewarmed)
	{
		if (UGSProjectileSubsystem* Projectiles = GetWorld()->GetSubsystem<UGSProjectileSubsystem>())
		{
			Projectiles->Prewarm(Settings->PoolPrewarm);
			bPrewarmed = true;
		}
	}
	UpdateThrowing(DeltaTime);
}

void UGSRazorCardsComponent::StopThrowing(double Now)
{
	Target.Reset();
	bThrowing = false;
	// Nothing is banked while idle: the next target gets a card at once, but never sooner than one interval after the
	// last card.
	NextThrowTime = FMath::Max(NextThrowTime, Now);
}

void UGSRazorCardsComponent::UpdateThrowing(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!CanThrow())
	{
		StopThrowing(Now);
		return;
	}
	const UGSRazorCardsSettings* Settings = GetSettings();
	const double Interval = Settings->GetThrowInterval(GetPower()); // the power's fire rate bonus included

	TargetRefreshRemaining -= DeltaSeconds;
	if (TargetRefreshRemaining <= 0.f || !IsValidTarget(Target))
	{
		Target = FindAnyTarget();
		TargetRefreshRemaining = Settings->TargetRefreshInterval;
	}
	if (!Target.IsSet())
	{
		StopThrowing(Now);
		return;
	}

	if (!bThrowing)
	{
		bThrowing = true;
		NextThrowTime = FMath::Max(NextThrowTime, Now);
		BurstStartTime = NextThrowTime;
		BurstShots = 0;
		BurstInterval = Interval;
	}
	else if (BurstShots > 0 && !FMath::IsNearlyEqual(Interval, BurstInterval))
	{
		// The fire rate changed mid-burst (a pick): the next card is due one new interval after the last card's scheduled
		// time, and the schedule starts over from that card.
		NextThrowTime = LastThrowTime + Interval;
		BurstStartTime = LastThrowTime;
		BurstShots = 1;
		BurstInterval = Interval;
	}
	// Every card due by now, each on its own scheduled time (a long frame throws all it owes).
	for (int32 Guard = 0; NextThrowTime <= Now && Guard < MaxCardsPerFrame; ++Guard)
	{
		if (!IsValidTarget(Target))
		{
			Target = FindAnyTarget();
			if (!Target.IsSet())
			{
				StopThrowing(Now);
				return;
			}
		}
		// Prompt 75 (Projectile Count): extra cards at the next nearest targets (the same one if it is the only one).
		const AGSCharacter* Character = GetCharacter();
		const int32 Extra = GSCombat::RollExtraProjectiles(Character ? Character->GetAbilitySystemComponent() : nullptr);
		for (const FGSTarget& Each : FindTargetsFor(Target, 1 + Extra))
		{
			ThrowAt(Each, static_cast<float>(Now - NextThrowTime));
		}
		ExtraCards += Extra;
		LastThrowTime = NextThrowTime;
		NextThrowTime += Interval;
		++BurstShots;
	}
}

void UGSRazorCardsComponent::ThrowAt(const FGSTarget& AtTarget, float Lateness)
{
	AGSCharacter* Character = GetCharacter();
	UAbilitySystemComponent* SourceASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	UGSProjectileSubsystem* Projectiles = GetWorld()->GetSubsystem<UGSProjectileSubsystem>();
	const UGSRazorCardsSettings* Settings = GetSettings();
	FVector TargetCenter;
	if (!SourceASC || !Projectiles || !Settings || !GSTargets::GetCenter(GetWorld(), AtTarget, TargetCenter))
	{
		return;
	}

	const FVector Origin = GetThrowOrigin();
	FGSProjectileLaunch Launch;
	Launch.Direction = (TargetCenter - Origin).GetSafeNormal(); // homing does the rest
	// A late card (thrown in a frame after its scheduled time) starts as far along as it would be by now.
	const float Late = FMath::Clamp(Lateness, 0.f, Settings->CardLifetime);
	Launch.Start = Origin + Launch.Direction * Settings->CardSpeed * Late;
	Launch.Speed = Settings->CardSpeed;
	Launch.Lifetime = FMath::Max(Settings->CardLifetime - Late, 0.01f);
	// Prompt 75: Size widens how the card hits, and how it looks.
	const float Size = GSCombat::GetSize(SourceASC);
	Launch.Radius = Settings->CardRadius * Size;
	Launch.Damage = Settings->Damage * Settings->GetDamageMultiplier(GetPower()) * SourceASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute());
	Launch.SourceASC = SourceASC;
	Launch.DamageEffect = Settings->DamageEffect;
	Launch.DamageSource = GSGameplayTags::Damage_Source_RazorCards;
	Launch.Mesh = Settings->CardMesh;
	Launch.Material = Settings->CardMaterial;
	Launch.Scale = Settings->CardScale * Size;
	Launch.ImpactEffect = Settings->ImpactEffect;
	Launch.ImpactEffectScale = Settings->ImpactEffectScale;
	Launch.HomingTarget = AtTarget.GetEnemy();
	Launch.HomingCrowdId = AtTarget.CrowdId;
	Launch.HomingTurnRate = Settings->HomingTurnRate;
	Launch.SpinRate = Settings->CardSpinRate;
	Projectiles->FireProjectile(Launch);
	++CardsThrown;

	// Placeholder sound (local: single-player). TODO(co-op): play it on every machine.
	if (Settings->ThrowSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Settings->ThrowSound, Origin);
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[cards] card %d at %s (%.1f damage, %.3f s late)"), CardsThrown, *GSTargets::Describe(AtTarget), Launch.Damage, Lateness);
}

TArray<FGSTarget> UGSRazorCardsComponent::FindTargetsFor(const FGSTarget& First, int32 Count) const
{
	TArray<FGSTarget> Ordered = { First };
	const UGSRazorCardsSettings* Settings = GetSettings();
	if (Settings && Count > 1)
	{
		// Prompt 75: the next nearest with a clear line (at most a few line checks per extra card).
		TArray<TPair<float, FGSTarget>> Candidates;
		GSTargets::GatherNearest(GetWorld(), GetThrowOrigin(), Settings->Range, Candidates);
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
				if (HasClearLine(Candidate.Value))
				{
					Ordered.Add(Candidate.Value);
				}
			}
		}
	}
	return GSTargets::PickForExtras(GetWorld(), Ordered, Count);
}
