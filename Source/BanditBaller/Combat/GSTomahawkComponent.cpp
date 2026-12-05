// BanditBaller

#include "GSTomahawkComponent.h"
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
#include "GSThrownSubsystem.h"
#include "GSTomahawk.h"
#include "GSTomahawkSettings.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** At most this many owed throws in one frame (a runaway guard). */
	constexpr int32 MaxTomahawkThrowsPerFrame = 8;
}

UGSTomahawkComponent::UGSTomahawkComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics; // throw from where the character is after it moved this frame
}

AGSCharacter* UGSTomahawkComponent::GetCharacter() const
{
	return Cast<AGSCharacter>(GetOwner());
}

const UGSTomahawkSettings* UGSTomahawkComponent::GetSettings() const
{
	const AGSGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AGSGameMode>() : nullptr;
	return GameMode ? GameMode->GetTomahawkSettings() : nullptr;
}

int32 UGSTomahawkComponent::GetLevel() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(0, FMath::RoundToInt(ASC->GetNumericAttribute(UGSAttributeSet::GetTomahawkLevelAttribute()))) : 0;
}

float UGSTomahawkComponent::GetPower() const
{
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return ASC ? FMath::Max(0.f, ASC->GetNumericAttribute(UGSAttributeSet::GetTomahawkPowerAttribute())) : 0.f;
}

float UGSTomahawkComponent::GetDamageMultiplier() const
{
	const UGSTomahawkSettings* Settings = GetSettings();
	return Settings ? Settings->GetDamageMultiplier(GetPower()) : 1.f;
}

int32 UGSTomahawkComponent::GetTomahawksPerThrow() const
{
	const UGSTomahawkSettings* Settings = GetSettings();
	return Settings ? Settings->GetTomahawks(GetPower()) : 0;
}

float UGSTomahawkComponent::GetHitDamage() const
{
	const UGSTomahawkSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	return Settings && ASC ? Settings->Damage * GetDamageMultiplier() * ASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute()) : 0.f;
}

double UGSTomahawkComponent::GetThrowInterval() const
{
	const UGSTomahawkSettings* Settings = GetSettings();
	const AGSCharacter* Character = GetCharacter();
	// Prompt 75: divided by the player's Fire Rate.
	const double FireRate = GSCombat::GetFireRate(Character ? Character->GetAbilitySystemComponent() : nullptr);
	return Settings ? FMath::Max(static_cast<double>(Settings->ThrowInterval) / FireRate, 0.05) : 0.0;
}

FVector UGSTomahawkComponent::GetThrowOrigin() const
{
	const AGSCharacter* Character = GetCharacter();
	const UGSTomahawkSettings* Settings = GetSettings();
	if (!Character)
	{
		return FVector::ZeroVector;
	}
	const FVector Offset = Settings ? Settings->ThrowOffset : FVector::ZeroVector;
	return Character->GetActorLocation() + FRotator(0.f, Character->GetActorRotation().Yaw, 0.f).RotateVector(Offset);
}

bool UGSTomahawkComponent::CanThrow() const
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

bool UGSTomahawkComponent::HasClearLine(const FGSTarget& Candidate) const
{
	// World geometry blocks the line; other enemies and the player don't (pawns aren't queried).
	return GSTargets::HasClearLine(GetWorld(), GetThrowOrigin(), Candidate, GetOwner());
}

TArray<FGSTarget> UGSTomahawkComponent::FindAnyTargets(int32 MaxCount) const
{
	TArray<FGSTarget> Targets;
	const UGSTomahawkSettings* Settings = GetSettings();
	if (!Settings || MaxCount <= 0)
	{
		return Targets;
	}
	// Enemies and light cops (Prompt 61g) in range with a clear line, nearest first; only as many as are needed (a crowd
	// would otherwise mean a line check per cop).
	TArray<TPair<float, FGSTarget>> Candidates;
	GSTargets::GatherNearest(GetWorld(), GetThrowOrigin(), Settings->Range, Candidates);
	if (!Settings->bCanTargetFlyingEnemies)
	{
		GSTargets::RemoveFlying(Candidates); // Prompt 66f: it flies level at 1.4 m, under a Drone 3 m up
	}
	for (const TPair<float, FGSTarget>& Candidate : Candidates)
	{
		if (HasClearLine(Candidate.Value))
		{
			Targets.Add(Candidate.Value);
			if (Targets.Num() >= MaxCount)
			{
				break;
			}
		}
	}
	return Targets;
}

TArray<AGSEnemyCharacter*> UGSTomahawkComponent::FindTargets() const
{
	TArray<AGSEnemyCharacter*> Enemies;
	for (const FGSTarget& Target : FindAnyTargets(MAX_int32))
	{
		if (AGSEnemyCharacter* Enemy = Target.GetEnemy())
		{
			Enemies.Add(Enemy);
		}
	}
	return Enemies;
}


TArray<AGSTomahawk*> UGSTomahawkComponent::GetActiveTomahawks() const
{
	TArray<AGSTomahawk*> Tomahawks;
	if (const UGSThrownSubsystem* Thrown = GetWorld() ? GetWorld()->GetSubsystem<UGSThrownSubsystem>() : nullptr)
	{
		for (AGSThrownActor* Actor : Thrown->GetActive())
		{
			if (AGSTomahawk* Tomahawk = Cast<AGSTomahawk>(Actor))
			{
				Tomahawks.Add(Tomahawk);
			}
		}
	}
	return Tomahawks;
}

void UGSTomahawkComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::Tomahawk); // Prompt 61i: gs.Crowd.Stats
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const UGSTomahawkSettings* Settings = GetSettings();
	const int32 Level = GetLevel();
	const float Power = Level > 0 ? GetPower() : 0.f;
	if (Settings && (Level != LoggedLevel || !FMath::IsNearlyEqual(Power, LoggedPower)))
	{
		if (Level > 0)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[tomahawk] %s: Tomahawk %d pick(s), power %g -> x%.2f damage (%.1f per hit), %d tomahawk(s) a throw, every %.2f s"),
				*GetNameSafe(GetOwner()), Level, Power, Settings->GetDamageMultiplier(Power), Settings->Damage * Settings->GetDamageMultiplier(Power),
				Settings->GetTomahawks(Power), Settings->ThrowInterval);
		}
		else if (LoggedLevel > 0)
		{
			UE_LOG(LogBanditBaller, Log, TEXT("[tomahawk] %s: Tomahawk removed"), *GetNameSafe(GetOwner()));
		}
		LoggedLevel = Level;
		LoggedPower = Power;
	}
	UpdateThrowing(DeltaTime);
}

void UGSTomahawkComponent::StopThrowing(double Now)
{
	bThrowing = false;
	bTargetInRange = false;
	// Nothing is banked while idle: the next target gets a throw at once, but never sooner than one interval after the
	// last throw.
	NextThrowTime = FMath::Max(NextThrowTime, Now);
}

void UGSTomahawkComponent::UpdateThrowing(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!CanThrow())
	{
		StopThrowing(Now);
		return;
	}
	const double Interval = GetThrowInterval();

	TargetRefreshRemaining -= DeltaSeconds;
	if (TargetRefreshRemaining <= 0.f || !bTargetInRange)
	{
		bTargetInRange = FindAnyTargets(1).Num() > 0;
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
	for (int32 Guard = 0; NextThrowTime <= Now && Guard < MaxTomahawkThrowsPerFrame; ++Guard)
	{
		// Prompt 75 (Projectile Count): extra tomahawks in the volley, at the next nearest targets (round again if few).
		const AGSCharacter* Character = GetCharacter();
		const int32 Extra = GSCombat::RollExtraProjectiles(Character ? Character->GetAbilitySystemComponent() : nullptr);
		const int32 Count = GetTomahawksPerThrow() + Extra;
		const TArray<FGSTarget> Targets = FindAnyTargets(Count);
		if (Targets.Num() == 0)
		{
			StopThrowing(Now);
			return;
		}
		ThrowVolley(Targets, static_cast<float>(Now - NextThrowTime), Count);
		ExtraTomahawks += Extra;
		NextThrowTime += Interval;
		++BurstShots;
	}
}

void UGSTomahawkComponent::ThrowVolley(const TArray<FGSTarget>& Targets, float Lateness, int32 InCount)
{
	const UGSTomahawkSettings* Settings = GetSettings();
	AGSCharacter* Character = GetCharacter();
	UGSThrownSubsystem* Thrown = GetWorld()->GetSubsystem<UGSThrownSubsystem>();
	if (!Settings || !Character || !Thrown || Targets.Num() == 0)
	{
		return;
	}
	const FVector Origin = GetThrowOrigin();
	const int32 Count = InCount > 0 ? InCount : GetTomahawksPerThrow();
	const float Damage = GetHitDamage(); // set at the throw
	const float Size = GSCombat::GetSize(Character->GetAbilitySystemComponent()); // Prompt 75: how wide it hits, and looks
	LastTargets.Reset();
	LastAnyTargets.Reset();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// The nearest first, then the next nearest; with fewer targets than tomahawks they go round the targets again.
		const FGSTarget& Target = Targets[Index % Targets.Num()];
		FVector TargetCenter;
		if (!GSTargets::GetCenter(GetWorld(), Target, TargetCenter))
		{
			continue;
		}
		AGSTomahawk* Tomahawk = Thrown->Acquire<AGSTomahawk>();
		if (!Tomahawk)
		{
			continue;
		}
		FGSTomahawkLaunch Launch;
		Launch.Start = Origin;
		Launch.Direction = TargetCenter - Origin; // flattened by the tomahawk: it flies level
		Launch.Distance = Settings->Distance;
		Launch.Speed = Settings->Speed;
		Launch.SweepRadius = Settings->SweepRadius * Size;
		Launch.CatchDistance = Settings->CatchDistance;
		Launch.MaxFlightTime = Settings->MaxFlightTime;
		Launch.AlreadyFlown = FMath::Max(Lateness, 0.f);
		Launch.Damage = Damage;
		Launch.SourceASC = Character->GetAbilitySystemComponent();
		Launch.DamageEffect = Settings->DamageEffect;
		Launch.DamageSource = GSGameplayTags::Damage_Source_Tomahawk;
		Launch.ReturnTo = Character;
		Launch.Owner = this;
		Launch.Mesh = Settings->TomahawkMesh;
		Launch.Material = Settings->TomahawkMaterial;
		Launch.Scale = Settings->TomahawkScale * Size;
		Launch.SpinRate = Settings->SpinRate;
		Launch.HitEffect = Settings->HitEffect;
		Launch.HitEffectScale = Settings->HitEffectScale;
		Tomahawk->Launch(Launch);
		if (AGSEnemyCharacter* Enemy = Target.GetEnemy())
		{
			LastTargets.Add(Enemy);
		}
		LastAnyTargets.Add(Target);
		++TomahawksThrown;
	}
	++Throws;

	// Placeholder sound (local: single-player). TODO(co-op): play it on every machine.
	if (Settings->ThrowSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Settings->ThrowSound, Origin);
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[tomahawk] throw %d: %d tomahawk(s), %.1f per hit, %.3f s late"), Throws, Count, Damage, Lateness);
}
