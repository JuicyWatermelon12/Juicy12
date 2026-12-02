// BanditBaller

#include "GSGameplayAbility_SniperShot.h"
#include "AbilitySystemComponent.h"
#include "AIController.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "BanditBaller.h"
#include "GSAttributeSet.h"
#include "GSEnemyAIController.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyData.h"
#include "GSGameplayEffects.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"
#include "GSProjectile.h"
#include "GSProjectileSubsystem.h"
#include "GSWeaponData.h"

namespace
{
	// Counters for tests and debug (names unique to this file: the unity build).
	int32 GSSniperShotCount = 0;
	double GSSniperLastLockTime = -1.0;
	double GSSniperLastShotTime = -1.0;

	AActor* GSSniperTargetOf(const AGSEnemyCharacter& Sniper)
	{
		const AGSEnemyAIController* AIC = Cast<AGSEnemyAIController>(Sniper.GetController());
		return AIC ? AIC->GetTargetActor() : nullptr;
	}

	void GSSniperFace(AGSEnemyCharacter& Sniper, const AActor& Target)
	{
		const FVector ToTarget = (Target.GetActorLocation() - Sniper.GetActorLocation()).GetSafeNormal2D();
		if (!ToTarget.IsNearlyZero())
		{
			Sniper.SetActorRotation(ToTarget.Rotation());
		}
	}
}

UGSGameplayAbility_SniperShot::UGSGameplayAbility_SniperShot()
{
	SetAssetTags(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Ranged));
	ActivationOwnedTags.AddTag(GSGameplayTags::State_Attacking);
	ActivationBlockedTags.AddTag(GSGameplayTags::State_Dead);
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

bool UGSGameplayAbility_SniperShot::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	const AGSEnemyCharacter* Sniper = ActorInfo ? Cast<AGSEnemyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	const UGSEnemyData* Data = Sniper ? Sniper->GetEnemyData() : nullptr;
	const UWorld* World = Sniper ? Sniper->GetWorld() : nullptr;
	if (!Data || !Data->HasSniperAim() || !Data->Weapon || !World)
	{
		return false;
	}
	// It waits SniperShotCooldown after a shot before it aims again.
	if (World->GetTimeSeconds() - LastShotTime < Data->SniperShotCooldown)
	{
		return false;
	}
	const AActor* Target = GSSniperTargetOf(*Sniper);
	return Target && Sniper->HasClearShotAt(*Target);
}

void UGSGameplayAbility_SniperShot::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AGSEnemyCharacter* Sniper = ActorInfo ? Cast<AGSEnemyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	AActor* Target = Sniper ? GSSniperTargetOf(*Sniper) : nullptr;
	if (!Sniper || !Target || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (AAIController* Controller = Cast<AAIController>(Sniper->GetController()))
	{
		Controller->StopMovement();
	}
	GSSniperFace(*Sniper, *Target);
	AimTarget = Target;
	Phase = EAimPhase::Follow;
	FollowElapsed = 0.f;
	LockElapsed = 0.f;
	LastTickTime = Sniper->GetWorld()->GetTimeSeconds();
	Sniper->SetAimLaserFollow(Target);
	ScheduleAimTick();
}

void UGSGameplayAbility_SniperShot::ScheduleAimTick()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UGSGameplayAbility_SniperShot::OnAimTick));
	}
}

void UGSGameplayAbility_SniperShot::OnAimTick()
{
	if (Phase == EAimPhase::None || !IsActive())
	{
		return;
	}
	AGSEnemyCharacter* Sniper = Cast<AGSEnemyCharacter>(GetAvatarActorFromActorInfo());
	const UGSEnemyData* Data = Sniper ? Sniper->GetEnemyData() : nullptr;
	AActor* Target = AimTarget.Get();
	const UGSHealthComponent* TargetHealth = UGSHealthComponent::FindHealthComponent(Target);
	if (!Sniper || !Data || !Target || (TargetHealth && TargetHealth->IsDead()))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}
	const double Now = Sniper->GetWorld()->GetTimeSeconds();
	const float DeltaTime = static_cast<float>(Now - LastTickTime);
	LastTickTime = Now;

	if (Phase == EAimPhase::Follow)
	{
		if (Sniper->HasClearShotAt(*Target))
		{
			// Following: the laser on the target's chest, the sniper turning with it.
			if (Sniper->GetAimLaserMode() != EGSAimLaserMode::Follow)
			{
				Sniper->SetAimLaserFollow(Target);
			}
			GSSniperFace(*Sniper, *Target);
			FollowElapsed += DeltaTime;
			if (FollowElapsed >= Data->SniperFollowTime)
			{
				Lock(*Sniper, *Target);
			}
		}
		else
		{
			// The line broke: the aim starts over (the attack task moves it once the line has been gone for long enough).
			FollowElapsed = 0.f;
			Sniper->ClearAimLaser();
		}
	}
	else
	{
		LockElapsed += DeltaTime;
		if (LockElapsed >= Data->SniperLockTime)
		{
			FireSniperShot(*Sniper, LockedStart, LockedDirection, DamageEffectClass);
			LastShotTime = Now;
			Phase = EAimPhase::None;
			EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
			return;
		}
	}
	ScheduleAimTick();
}

void UGSGameplayAbility_SniperShot::Lock(AGSEnemyCharacter& Sniper, const AActor& Target)
{
	const UGSEnemyData* Data = Sniper.GetEnemyData();
	UWorld* World = Sniper.GetWorld();
	const float Range = (Data && Data->Weapon) ? Data->Weapon->Range : 8000.f;

	// The locked line: from the muzzle through where the chest is now, up to the first solid thing or the range.
	LockedStart = Sniper.GetMuzzleLocation();
	LockedDirection = (Sniper.GetAimPoint(Target) - LockedStart).GetSafeNormal();
	if (LockedDirection.IsNearlyZero())
	{
		LockedDirection = Sniper.GetActorForwardVector();
	}
	FVector End = LockedStart + LockedDirection * Range;
	FCollisionObjectQueryParams Solid;
	Solid.AddObjectTypesToQuery(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSSniperLockedLine), false, &Sniper);
	FHitResult Hit;
	if (World && World->LineTraceSingleByObjectType(Hit, LockedStart, End, Solid, Params))
	{
		End = Hit.ImpactPoint;
	}

	Phase = EAimPhase::Locked;
	LockElapsed = 0.f;
	Sniper.SetAimLaserLocked(LockedStart, End);
	Sniper.SetTelegraphing(true);
	GSSniperLastLockTime = World ? World->GetTimeSeconds() : 0.0;
	if (Data && Data->SniperLockSound && World)
	{
		UGameplayStatics::PlaySoundAtLocation(World, Data->SniperLockSound, LockedStart);
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[sniper] %s locked on %s (%.0f m away)"), *Sniper.GetActorNameOrLabel(), *Target.GetActorNameOrLabel(),
		FVector::Dist(LockedStart, Target.GetActorLocation()) / 100.f);
}

AGSProjectile* UGSGameplayAbility_SniperShot::FireSniperShot(AGSEnemyCharacter& Sniper, const FVector& Start, const FVector& Direction,
	TSubclassOf<UGameplayEffect> DamageEffect)
{
	const UGSEnemyData* Data = Sniper.GetEnemyData();
	const UGSWeaponData* Weapon = Data ? Data->Weapon.Get() : nullptr;
	UAbilitySystemComponent* SourceASC = Sniper.GetAbilitySystemComponent();
	UWorld* World = Sniper.GetWorld();
	UGSProjectileSubsystem* Projectiles = World ? World->GetSubsystem<UGSProjectileSubsystem>() : nullptr;
	if (!Weapon || !SourceASC || !Projectiles)
	{
		return nullptr;
	}

	// A visible projectile, never a hit-scan; it hits the player or world geometry and passes through enemies and light cops.
	const float Speed = FMath::Max(Weapon->ProjectileSpeed, 100.f);
	FGSProjectileLaunch Launch;
	Launch.Start = Start;
	Launch.Direction = Direction.GetSafeNormal();
	Launch.Speed = Speed;
	Launch.Lifetime = Weapon->Range / Speed;
	Launch.Radius = Weapon->ProjectileRadius;
	Launch.Damage = Weapon->Damage * SourceASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute());
	Launch.SourceASC = SourceASC;
	Launch.DamageEffect = DamageEffect ? DamageEffect : TSubclassOf<UGameplayEffect>(UGSDamageEffect::StaticClass());
	Launch.bEnemyShot = true;
	Launch.Mesh = Weapon->ProjectileMesh;
	Launch.Material = Weapon->ProjectileMaterial;
	Launch.Scale = Weapon->ProjectileScale;
	Launch.ImpactEffect = Weapon->ProjectileImpactEffect;
	Launch.ImpactEffectScale = Weapon->ProjectileImpactEffectScale;
	Launch.ImpactSound = Weapon->ProjectileImpactSound;
	AGSProjectile* Shot = Projectiles->FireProjectile(Launch);

	++GSSniperShotCount;
	GSSniperLastShotTime = World->GetTimeSeconds();
	Sniper.ClearAimLaser();
	Sniper.SetTelegraphing(false);
	Sniper.MulticastShotFired(Start, Start + Launch.Direction * Weapon->Range, false); // the fire sound
	UE_LOG(LogBanditBaller, Verbose, TEXT("[sniper] %s fired: %.1f damage at %.0f cm/s"), *Sniper.GetActorNameOrLabel(), Launch.Damage, Speed);
	return Shot;
}

void UGSGameplayAbility_SniperShot::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	Phase = EAimPhase::None;
	AimTarget.Reset();
	if (AGSEnemyCharacter* Sniper = ActorInfo ? Cast<AGSEnemyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr)
	{
		Sniper->ClearAimLaser();
		Sniper->SetTelegraphing(false);
	}
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

int32 UGSGameplayAbility_SniperShot::GetShotsFired() { return GSSniperShotCount; }
double UGSGameplayAbility_SniperShot::GetLastLockTime() { return GSSniperLastLockTime; }
double UGSGameplayAbility_SniperShot::GetLastShotTime() { return GSSniperLastShotTime; }
