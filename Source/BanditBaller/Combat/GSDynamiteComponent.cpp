// BanditBaller

#include "GSDynamiteComponent.h"
#include "GSFrameProfile.h"
#include "GSEffects.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "BanditBaller.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "GSAttributeSet.h"
#include "GSCharacter.h"
#include "GSCriticalHit.h"
#include "GSDynamiteSettings.h"
#include "GSEnemyCharacter.h"
#include "GSGameMode.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"
#include "GSLobbedThrow.h"
#include "GSThrownSubsystem.h"
#include "GSWeaponDebug.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

namespace
{
	/** At most this many owed throws in one frame (a runaway guard). */
	constexpr int32 MaxDynamiteThrowsPerFrame = 8;
}

UGSDynamiteComponent::UGSDynamiteComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics; // throw from where the character is after it moved this frame
}

AGSCharacter* UGSDynamiteComponent::GetCharacter() const
{
	return Cast<AGSCharacter>(GetOwner());
}

const UGSDynamiteSettings* UGSDynamiteComponent::GetSettings() const
{
	const AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	return GameMode ? GameMode->GetDynamiteSettings() : nullptr;
}

int32 UGSDynamiteComponent::GetLevel() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(0, FMath::RoundToInt(ASC->GetNumericAttribute(UGSAttributeSet::GetDynamiteLevelAttribute()))) : 0;
}

float UGSDynamiteComponent::GetPower() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(0.f, ASC->GetNumericAttribute(UGSAttributeSet::GetDynamitePowerAttribute())) : 0.f;
}

float UGSDynamiteComponent::GetDamageMultiplier() const
{
	const UGSDynamiteSettings* Settings = GetSettings();
	return Settings ? Settings->GetDamageMultiplier(GetPower()) : 1.f;
}

float UGSDynamiteComponent::GetBlastRadius() const
{
	const UGSDynamiteSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	// Prompt 75: x the player's Size.
	return Settings ? Settings->GetBlastRadius(GetPower()) * GSCombat::GetSize(Character ? Character->GetAbilitySystemComponent() : nullptr) : 0.f;
}

float UGSDynamiteComponent::GetBlastDamage() const
{
	const UGSDynamiteSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return Settings && ASC ? Settings->Damage * GetDamageMultiplier() * ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()) : 0.f;
}

double UGSDynamiteComponent::GetThrowInterval() const
{
	const UGSDynamiteSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	// Prompt 75: divided by the player's Fire Rate.
	const double FireRate = GSCombat::GetFireRate(Character ? Character->GetAbilitySystemComponent() : nullptr);
	return Settings ? FMath::Max(static_cast<double>(Settings->ThrowInterval) / FireRate, 0.05) : 0.0;
}

FVector UGSDynamiteComponent::GetThrowOrigin() const
{
	const AGSCharacter* Character = GetCharacter();
	const UGSDynamiteSettings* Settings = GetSettings();
	if (!Character)
	{
		return FVector::ZeroVector;
	}
	const FVector Offset = Settings ? Settings->ThrowOffset : FVector::ZeroVector;
	return Character->GetActorLocation() + FRotator(0.f, Character->GetActorRotation().Yaw, 0.f).RotateVector(Offset);
}

bool UGSDynamiteComponent::CanThrow() const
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

bool UGSDynamiteComponent::HasAnyInRange() const
{
	const UGSDynamiteSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	if (!Settings || !Character)
	{
		return false;
	}
	TArray<TPair<float, FGSTarget>> InRange;
	GSTargets::GatherNearest(GetWorld(), Character->GetActorLocation(), Settings->Range, InRange);
	if (!Settings->bCanTargetFlyingEnemies)
	{
		GSTargets::RemoveFlying(InRange); // Prompt 66f (on for Dynamite: its blast reaches a Drone)
	}
	return InRange.Num() > 0;
}

int32 UGSDynamiteComponent::CountNeighboursOf(const FGSTarget& Target) const
{
	FVector Center;
	if (!GSTargets::IsAlive(GetWorld(), Target) || !GSTargets::GetCenter(GetWorld(), Target, Center))
	{
		return 0;
	}
	// Enemies and light cops (Prompt 61g) within the blast radius, not counting the target itself.
	TArray<FGSTarget> Near;
	GSTargets::GatherInSphere(GetWorld(), Center, GetBlastRadius(), Near);
	return FMath::Max(Near.Num() - (Near.Contains(Target) ? 1 : 0), 0);
}

FGSTarget UGSDynamiteComponent::FindAnyTarget() const
{
	const AGSCharacter* Character = GetCharacter();
	const UGSDynamiteSettings* Settings = GetSettings();
	if (!Character || !Settings)
	{
		return FGSTarget();
	}
	// The one with the most neighbours; the nearest on a tie (candidates come nearest first).
	TArray<TPair<float, FGSTarget>> Candidates;
	GSTargets::GatherNearest(GetWorld(), Character->GetActorLocation(), Settings->Range, Candidates);
	if (!Settings->bCanTargetFlyingEnemies)
	{
		GSTargets::RemoveFlying(Candidates);
	}
	FGSTarget Best;
	int32 BestCount = -1;
	for (const TPair<float, FGSTarget>& Candidate : Candidates)
	{
		const int32 Count = CountNeighboursOf(Candidate.Value);
		if (Count > BestCount)
		{
			Best = Candidate.Value;
			BestCount = Count;
		}
	}
	return Best;
}

void UGSDynamiteComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::Dynamite); // Prompt 61i: gs.Crowd.Stats
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const UGSDynamiteSettings* Settings = GetSettings();
	const int32 Level = GetLevel();
	const float Power = Level > 0 ? GetPower() : 0.f;
	if (Settings && (Level != LoggedLevel || !FMath::IsNearlyEqual(Power, LoggedPower)))
	{
		if (Level > 0)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[dynamite] %s: Dynamite %d pick(s), power %g -> x%.2f damage (%.1f per blast), blast radius %.0f cm (x%.2f), every %.2f s"),
				*GetNameSafe(GetOwner()), Level, Power, Settings->GetDamageMultiplier(Power), Settings->Damage * Settings->GetDamageMultiplier(Power),
				Settings->GetBlastRadius(Power), Settings->GetRadiusMultiplier(Power), Settings->ThrowInterval);
		}
		else if (LoggedLevel > 0)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[dynamite] %s: Dynamite removed"), *GetNameSafe(GetOwner()));
		}
		LoggedLevel = Level;
		LoggedPower = Power;
	}
	UpdateThrowing(DeltaTime);
}

void UGSDynamiteComponent::StopThrowing(double Now)
{
	bThrowing = false;
	bTargetInRange = false;
	// Nothing is banked while idle: the next throw comes at once when an enemy is in range, but never sooner than one
	// interval after the last throw.
	NextThrowTime = FMath::Max(NextThrowTime, Now);
}

void UGSDynamiteComponent::UpdateThrowing(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!CanThrow())
	{
		StopThrowing(Now);
		return;
	}
	const double Interval = GetThrowInterval();

	// Idle check: is any enemy in range (refreshed every TargetRefreshInterval, the target is picked at the throw).
	TargetRefreshRemaining -= DeltaSeconds;
	if (TargetRefreshRemaining <= 0.f || !bTargetInRange)
	{
		bTargetInRange = HasAnyInRange();
		TargetRefreshRemaining = GetSettings()->TargetRefreshInterval;
	}
	if (!bTargetInRange)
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
	}
	// Every throw due by now, each on its own scheduled time (a long frame throws all it owes).
	for (int32 Guard = 0; NextThrowTime <= Now && Guard < MaxDynamiteThrowsPerFrame; ++Guard)
	{
		// Prompt 75 (Projectile Count): one throw at the biggest group, extra ones at the next groups.
		const AGSCharacter* Character = GetCharacter();
		const int32 Extra = GSCombat::RollExtraProjectiles(Character ? Character->GetAbilitySystemComponent() : nullptr);
		const TArray<FGSTarget> Targets = FindAnyTargets(1 + Extra);
		if (Targets.Num() == 0)
		{
			StopThrowing(Now);
			return;
		}
		for (const FGSTarget& Target : Targets)
		{
			ThrowAt(Target, static_cast<float>(Now - NextThrowTime));
		}
		ExtraThrows += Targets.Num() - 1;
		NextThrowTime += Interval;
		++BurstShots;
	}
}

void UGSDynamiteComponent::ThrowAt(const FGSTarget& AtTarget, float Lateness)
{
	const UGSDynamiteSettings* Settings = GetSettings();
	UGSThrownSubsystem* Thrown = GetWorld()->GetSubsystem<UGSThrownSubsystem>();
	if (!AtTarget.IsSet() || !Settings || !Thrown)
	{
		return;
	}
	AGSLobbedThrow* Stick = Thrown->Acquire<AGSLobbedThrow>();
	if (!Stick)
	{
		return;
	}

	// It lands where the target will be when it comes down (its flat velocity x the flight time left x LeadFactor, on the
	// ground there), at its feet; the blast is centered on the body over that point (where Powder Keg measures).
	const float AlreadyFlown = FMath::Clamp(Lateness, 0.f, Settings->FlightTime); // a late throw starts that far along its arc
	const FGSLobAim Aim = AGSLobbedThrow::AimAtTarget(GetWorld(), AtTarget, Settings->FlightTime - AlreadyFlown, Settings->LeadFactor);
	FVector TargetNow = Aim.BodyCenter;
	GSTargets::GetCenter(GetWorld(), AtTarget, TargetNow);
	const FVector Center = Aim.BodyCenter;
	const float Radius = GetBlastRadius();
	const float Damage = GetBlastDamage(); // set at the throw, like the projectiles
	LastTarget = AtTarget;
	LastLanding = Aim.Landing;
	bLastThrowLed = Aim.bLed;

	FGSLobLaunch Lob;
	Lob.Start = GetThrowOrigin();
	Lob.Landing = LastLanding;
	Lob.FlightTime = Settings->FlightTime;
	Lob.ArcHeight = Settings->ArcHeight;
	Lob.AlreadyFlown = AlreadyFlown;
	Lob.Mesh = Settings->StickMesh;
	Lob.Material = Settings->StickMaterial;
	Lob.Scale = Settings->StickScale;
	Lob.SpinRate = Settings->StickSpinRate;
	TWeakObjectPtr<UGSDynamiteComponent> WeakThis(this);
	const FGSTarget ThrownAt = AtTarget;
	Lob.OnLanded = [WeakThis, ThrownAt, Center, Radius, Damage](const FVector&)
	{
		if (UGSDynamiteComponent* Self = WeakThis.Get())
		{
			Self->ExplodeAt(Center, Radius, Damage, ThrownAt);
		}
	};
	Stick->Launch(MoveTemp(Lob));
	++Throws;

	// Placeholder sound (local: single-player). TODO(co-op): play it on every machine.
	if (Settings->ThrowSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Settings->ThrowSound, GetThrowOrigin());
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[dynamite] stick %d at %s (%d neighbour(s), moving %.0f cm/s), %.1f damage in %.0f cm, %.3f s late, %s"),
		Throws, *GSTargets::Describe(AtTarget), CountNeighboursOf(AtTarget), GSTargets::GetVelocity(GetWorld(), AtTarget).Size2D(), Damage, Radius, Lateness,
		Aim.bLed ? *FString::Printf(TEXT("led %.0f cm ahead"), FVector::Dist2D(Aim.Landing, TargetNow)) : TEXT("not led"));
}

int32 UGSDynamiteComponent::ExplodeAt(const FVector& Center, float Radius, float Damage, const FGSTarget& Target)
{
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::Dynamite); // Prompt 61i: gs.Crowd.Stats
	AGSCharacter* Character = GetCharacter();
	UAbilitySystemComponent* SourceASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	const UGSDynamiteSettings* Settings = GetSettings();
	if (!SourceASC || !Settings)
	{
		return 0;
	}
	++Blasts;
	LastBlastCenter = Center;
	LastBlastRadius = Radius;

	// Everyone in the blast first, then the damage (a kill can spawn pickups or set off Powder Keg mid-loop). Only
	// enemies: the player is never hit.
	TArray<FGSTarget> Targets;
	GSTargets::GatherInSphere(GetWorld(), Center, Radius, Targets); // enemies and light cops (Prompt 61g)
	bLastBlastHitTarget = Target.IsSet() && Targets.Contains(Target);
	TargetHits += bLastBlastHitTarget ? 1 : 0;
	LastBlastHits = 0;
	if (Settings->DamageEffect && Damage > 0.f)
	{
		GSTargets::FAreaHitScope Area(GetWorld(), Center); // one damage number for the light cops it hits
		for (const FGSTarget& Victim : Targets)
		{
			FVector Where;
			if (!GSTargets::IsAlive(GetWorld(), Victim) || !GSTargets::GetCenter(GetWorld(), Victim, Where))
			{
				continue; // died in this blast already (a Powder Keg blast)
			}
			// Its own critical roll per enemy (Loaded Dice); GE_Damage from the player (kills are the player's), or the
			// crowd's damage function with the same numbers.
			const FGSCritRoll Crit = GSCombat::RollCriticalHit(SourceASC);
			FHitResult Hit(Victim.GetEnemy(), nullptr, Where, (Where - Center).GetSafeNormal());
			Hit.ImpactPoint = Where;
			FGSTargetHit TargetHit;
			TargetHit.SourceASC = SourceASC;
			TargetHit.DamageEffect = Settings->DamageEffect;
			TargetHit.Amount = Damage * Crit.DamageMultiplier;
			TargetHit.CritLevel = Crit.GetLevel();
			TargetHit.SourceTag = GSGameplayTags::Damage_Source_Dynamite; // run stats by source
			TargetHit.HitResult = &Hit;
			GSTargets::DamageTarget(GetWorld(), Victim, TargetHit);
			++LastBlastHits;
			++HitsDealt;
		}
	}
	else if (!Settings->DamageEffect)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[dynamite] DA_DynamiteSettings has no DamageEffect; the blast did no damage."));
	}

	// Placeholder explosion and sound (local: single-player). TODO(co-op): multicast them.
	if (Settings->BlastEffect)
	{
		GSEffects::SpawnOneShot(GetWorld(), Settings->BlastEffect, Center, FRotator::ZeroRotator,
			FVector(Radius / FMath::Max(Settings->BlastEffectRadius, 1.f)));
	}
	if (Settings->BlastSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), Settings->BlastSound, Center);
	}
	if (GSWeaponDebug::IsEnabled())
	{
		DrawDebugSphere(GetWorld(), Center, Radius, 16, FColor::Red, false, GSWeaponDebug::DrawDuration);
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[dynamite] blast %d at %s: radius %.0f, damage %.1f, %d enemies hit%s"),
		Blasts, *Center.ToCompactString(), Radius, Damage, LastBlastHits,
		Target.IsSet() ? (bLastBlastHitTarget ? TEXT(", target hit") : TEXT(", target missed")) : TEXT(""));
	return LastBlastHits;
}

TArray<FGSTarget> UGSDynamiteComponent::FindAnyTargets(int32 Count) const
{
	TArray<FGSTarget> Result;
	const AGSCharacter* Character = GetCharacter();
	const UGSDynamiteSettings* Settings = GetSettings();
	if (!Character || !Settings || Count <= 0)
	{
		return Result;
	}
	// Candidates by group size (most neighbours first), nearest first on a tie: the first is FindAnyTarget's pick.
	TArray<TPair<float, FGSTarget>> Candidates;
	GSTargets::GatherNearest(GetWorld(), Character->GetActorLocation(), Settings->Range, Candidates);
	if (!Settings->bCanTargetFlyingEnemies)
	{
		GSTargets::RemoveFlying(Candidates);
	}
	struct FRanked { FGSTarget Target; int32 Neighbours; float Distance; FVector Center; };
	TArray<FRanked> Ranked;
	for (const TPair<float, FGSTarget>& Candidate : Candidates)
	{
		FVector Center;
		if (GSTargets::GetCenter(GetWorld(), Candidate.Value, Center))
		{
			Ranked.Add({ Candidate.Value, CountNeighboursOf(Candidate.Value), Candidate.Key, Center });
		}
	}
	Ranked.StableSort([](const FRanked& A, const FRanked& B) { return A.Neighbours > B.Neighbours; });
	if (Ranked.Num() == 0)
	{
		return Result;
	}
	// Prompt 75: each extra throw goes at the next group (a target outside every chosen blast); with none left, at the
	// biggest group again.
	const float Radius = GetBlastRadius();
	TArray<FVector> Chosen;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FRanked* Pick = Ranked.FindByPredicate([&Chosen, Radius](const FRanked& R)
		{
			return !Chosen.ContainsByPredicate([&R, Radius](const FVector& C) { return FVector::Dist(C, R.Center) <= Radius; });
		});
		if (!Pick)
		{
			Pick = &Ranked[0];
		}
		Result.Add(Pick->Target);
		Chosen.Add(Pick->Center);
	}
	return Result;
}
