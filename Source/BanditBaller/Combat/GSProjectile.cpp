// BanditBaller

#include "GSProjectile.h"
#include "GSFrameProfile.h"
#include "GSEffects.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "BanditBaller.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "GSCriticalHit.h"
#include "GSCrowdSubsystem.h"
#include "GSTarget.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"
#include "GSProjectileSubsystem.h"
#include "GSWeaponDebug.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

AGSProjectile::AGSProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = false; // TODO(co-op): replicate or spawn on clients in M6.

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);

	SetActorHiddenInGame(true);
}

void AGSProjectile::Launch(const FGSProjectileLaunch& InLaunch)
{
	Params = InLaunch;
	Velocity = InLaunch.Direction.GetSafeNormal() * InLaunch.Speed;
	Age = 0.f;
	bActive = true;
	EndLocation = InLaunch.Start;
	LastHitActor.Reset();
	LastHitCrowdId = INDEX_NONE;

	if (InLaunch.Mesh)
	{
		Mesh->SetStaticMesh(InLaunch.Mesh);
	}
	if (InLaunch.Material)
	{
		Mesh->SetMaterial(0, InLaunch.Material);
	}
	SetActorScale3D(InLaunch.Scale);
	SetActorLocationAndRotation(InLaunch.Start, Velocity.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
}

void AGSProjectile::Deactivate()
{
	bActive = false;
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
	Params.SourceASC.Reset();
	Params.OnFinished = nullptr; // released by a new run: no callback
	Params.IgnoredTargets.Reset();
	Params.IgnoredCrowdIds.Reset();
	Params.HomingCrowdId = INDEX_NONE;
}

void AGSProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::Projectiles); // Prompt 61i: gs.Crowd.Stats
	if (!bActive)
	{
		return;
	}

	// Don't fly past the end of the lifetime this frame.
	const float Step = FMath::Min(DeltaSeconds, FMath::Max(Params.Lifetime - Age, 0.f));
	Age += DeltaSeconds;
	UpdateHoming(Step);
	const FVector From = GetActorLocation();
	const FVector To = From + Velocity * Step;

	// World geometry and pawns; the map boundary (its own object type), pickups (no collision) and ragdolls
	// (PhysicsBody) are not queried, so they are passed.
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GSProjectile), false, this);
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByObjectType(Hits, From, To, FQuat::Identity, Objects, FCollisionShape::MakeSphere(Params.Radius), QueryParams);
	Hits.Sort([](const FHitResult& A, const FHitResult& B) { return A.Time < B.Time; });

	// Prompt 61g: light cops have no collision; the crowd's capsules are swept here. Whatever comes first stops it.
	FGSCrowdQueryHit CopHit;
	UGSCrowdSubsystem* Crowd = Params.bEnemyShot ? nullptr : GSTargets::GetCrowd(GetWorld());
	const bool bCop = Crowd && Crowd->TraceCops(From, To, Params.Radius, &Params.IgnoredCrowdIds, CopHit);
	const float SegmentLength = FVector::Dist(From, To);
	for (const FHitResult& Hit : Hits)
	{
		if (bCop && Hit.Time * SegmentLength > CopHit.Distance)
		{
			break; // the cop is nearer
		}
		if (HandleHit(Hit))
		{
			return;
		}
	}
	if (bCop && HandleCrowdHit(CopHit.Id, CopHit.Location))
	{
		return;
	}

	// Face the direction of travel (homing turns it), plus the cosmetic spin around its own up axis.
	FQuat Facing = Velocity.Rotation().Quaternion();
	if (Params.SpinRate != 0.f)
	{
		Facing = Facing * FRotator(0.f, FMath::Fmod(Age * Params.SpinRate, 360.f), 0.f).Quaternion();
	}
	SetActorLocationAndRotation(To, Facing);
	if (GSWeaponDebug::IsEnabled())
	{
		DrawDebugLine(GetWorld(), From, To, FColor::Yellow, false, GSWeaponDebug::DrawDuration);
	}
	if (Age >= Params.Lifetime)
	{
		Finish(EGSProjectileEnd::Expired, To);
	}
}

void AGSProjectile::UpdateHoming(float DeltaSeconds)
{
	FVector TargetLocation;
	if (Params.HomingCrowdId != INDEX_NONE)
	{
		// A light cop (Prompt 61g): homes on its capsule centre until it dies.
		const UGSCrowdSubsystem* Crowd = GSTargets::GetCrowd(GetWorld());
		if (!Crowd || !Crowd->IsCopAlive(Params.HomingCrowdId) || !Crowd->GetCopCenter(Params.HomingCrowdId, TargetLocation))
		{
			Params.HomingCrowdId = INDEX_NONE; // the target died first: fly on straight
			return;
		}
	}
	else
	{
		AActor* HomingTarget = Params.HomingTarget.Get();
		if (!HomingTarget)
		{
			return;
		}
		const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(HomingTarget);
		if (!IsValid(HomingTarget) || (Health && Health->IsDead()))
		{
			Params.HomingTarget.Reset(); // the target died first: fly on straight
			return;
		}
		TargetLocation = HomingTarget->GetActorLocation();
	}
	const FVector ToTarget = TargetLocation - GetActorLocation();
	const FVector Current = Velocity.GetSafeNormal();
	if (ToTarget.IsNearlyZero() || Current.IsNearlyZero() || Params.HomingTurnRate <= 0.f || DeltaSeconds <= 0.f)
	{
		return;
	}
	// Turn toward the target by at most HomingTurnRate this frame; the speed stays the same.
	const FVector Desired = ToTarget.GetSafeNormal();
	const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Current, Desired), -1.f, 1.f));
	const float MaxAngle = FMath::DegreesToRadians(Params.HomingTurnRate * DeltaSeconds);
	FVector NewDirection = Desired;
	if (Angle > MaxAngle)
	{
		FVector Axis = FVector::CrossProduct(Current, Desired).GetSafeNormal();
		if (Axis.IsNearlyZero())
		{
			Axis = FVector::UpVector; // exactly away from it: turn sideways
		}
		NewDirection = Current.RotateAngleAxisRad(MaxAngle, Axis).GetSafeNormal();
	}
	Velocity = NewDirection * Params.Speed;
}

bool AGSProjectile::HandleHit(const FHitResult& Hit)
{
	AActor* Actor = Hit.GetActor();
	const FVector Where = Hit.bStartPenetrating ? FVector(Hit.TraceStart) : FVector(Hit.Location);
	if (Params.bEnemyShot)
	{
		return HandleEnemyShotHit(Hit, Actor, Where);
	}
	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		if (Pawn->IsPlayerControlled())
		{
			return false; // never hits a player (the shooter included)
		}
	}

	UAbilitySystemComponent* TargetASC = Actor ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor) : nullptr;
	if (!TargetASC)
	{
		if (Actor && Actor->IsA<APawn>())
		{
			return false; // a pawn with nothing to damage: fly on
		}
		Finish(EGSProjectileEnd::HitWorld, Where); // walls, floors, cover
		return true;
	}
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Actor);
	if (Health && Health->IsDead())
	{
		return false; // corpses don't stop it
	}
	if (Params.IgnoredTargets.Contains(Actor))
	{
		return false; // already hit by this throw (a Lucky Coin flip): fly through
	}

	// A living target: its own critical roll (Loaded Dice), GE_Damage from the shooter (kills are the player's).
	LastHitActor = Actor;
	LastHitCrowdId = INDEX_NONE;
	UAbilitySystemComponent* SourceASC = Params.SourceASC.Get();
	if (SourceASC && Params.DamageEffect && Params.Damage > 0.f)
	{
		const FGSCritRoll Crit = GSCombat::RollCriticalHit(SourceASC);
		FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(Params.DamageEffect, 1.f, SourceASC->MakeEffectContext());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Params.Damage * Crit.DamageMultiplier);
			if (Params.DamageSource.IsValid())
			{
				Spec.Data->AddDynamicAssetTag(Params.DamageSource); // run stats by source
			}
			if (Crit.bCritical)
			{
				Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Critical, Crit.GetLevel()); // 1 crit, 2 triple
			}
			FHitResult ContextHit = Hit;
			ContextHit.ImpactPoint = Where;
			Spec.Data->GetContext().AddHitResult(ContextHit);
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
		}
	}
	else if (!Params.DamageEffect)
	{
		UE_LOG(LogBanditBaller, Warning, TEXT("[gun] Projectile has no DamageEffect; the hit on %s did nothing."), *GetNameSafe(Actor));
	}
	Finish(EGSProjectileEnd::HitTarget, Where);
	return true;
}

bool AGSProjectile::HandleEnemyShotHit(const FHitResult& Hit, AActor* Actor, const FVector& Where)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	UAbilitySystemComponent* TargetASC = Actor ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor) : nullptr;
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		if (Pawn || TargetASC)
		{
			return false; // other enemies, target dummies: an enemy's shot flies through them
		}
		Finish(EGSProjectileEnd::HitWorld, Where); // walls, floors, cover
		return true;
	}
	const UGSHealthComponent* Health = UGSHealthComponent::FindHealthComponent(Actor);
	if (!TargetASC || (Health && Health->IsDead()))
	{
		return false; // a dead player doesn't stop it
	}

	// The player: GE_Damage from the enemy's ASC, no critical roll. The damage path decides the rest, in its usual
	// order: dash invulnerability (GE_Damage is blocked), a Floating Shield (one per shot), Health, Second Wind.
	LastHitActor = Actor;
	UAbilitySystemComponent* SourceASC = Params.SourceASC.Get();
	if (SourceASC && Params.DamageEffect && Params.Damage > 0.f)
	{
		FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(Params.DamageEffect, 1.f, SourceASC->MakeEffectContext());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Params.Damage);
			FHitResult ContextHit = Hit;
			ContextHit.ImpactPoint = Where;
			Spec.Data->GetContext().AddHitResult(ContextHit);
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
		}
	}
	if (GSWeaponDebug::IsEnabled())
	{
		UE_LOG(LogBanditBaller, Log, TEXT("[shot] %s's shot hit %s after %.2f s (%.0f damage)"), *GetNameSafe(SourceASC ? SourceASC->GetAvatarActor() : nullptr),
			*Actor->GetActorNameOrLabel(), Age, Params.Damage);
	}
	Finish(EGSProjectileEnd::HitTarget, Where);
	return true;
}

bool AGSProjectile::HandleCrowdHit(int32 CopId, const FVector& Where)
{
	// A light cop: its own critical roll, the same numbers through the crowd's damage function (kills are the player's).
	LastHitCrowdId = CopId;
	LastHitActor.Reset();
	UAbilitySystemComponent* SourceASC = Params.SourceASC.Get();
	if (SourceASC && Params.Damage > 0.f)
	{
		const FGSCritRoll Crit = GSCombat::RollCriticalHit(SourceASC);
		FGSTargetHit Hit;
		Hit.SourceASC = SourceASC;
		Hit.DamageEffect = Params.DamageEffect;
		Hit.Amount = Params.Damage * Crit.DamageMultiplier;
		Hit.CritLevel = Crit.GetLevel();
		Hit.SourceTag = Params.DamageSource;
		FHitResult ContextHit;
		ContextHit.ImpactPoint = Where;
		Hit.HitResult = &ContextHit;
		GSTargets::DamageTarget(GetWorld(), FGSTarget::FromCrowd(CopId), Hit);
	}
	Finish(EGSProjectileEnd::HitTarget, Where);
	return true;
}

void AGSProjectile::Finish(EGSProjectileEnd Reason, const FVector& Where)
{
	EndLocation = Where;
	if (Reason != EGSProjectileEnd::Expired && Params.ImpactEffect)
	{
		GSEffects::SpawnOneShot(GetWorld(), Params.ImpactEffect, Where, FRotator::ZeroRotator, Params.ImpactEffectScale);
	}
	if (Reason != EGSProjectileEnd::Expired && Reason != EGSProjectileEnd::Released && Params.ImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(GetWorld(), Params.ImpactSound, Where);
	}
	// Back to the pool first, then the owner's callback (it may launch another projectile from the pool: a bounce).
	TFunction<void(EGSProjectileEnd, AActor*, int32, const FVector&)> OnFinished = MoveTemp(Params.OnFinished);
	Params.OnFinished = nullptr;
	AActor* HitActor = Reason == EGSProjectileEnd::HitTarget ? LastHitActor.Get() : nullptr;
	const int32 HitCrowdId = Reason == EGSProjectileEnd::HitTarget ? LastHitCrowdId : INDEX_NONE;
	if (UGSProjectileSubsystem* Projectiles = GetWorld()->GetSubsystem<UGSProjectileSubsystem>())
	{
		Projectiles->ReleaseProjectile(this, Reason);
	}
	else
	{
		Deactivate();
	}
	if (OnFinished && Reason != EGSProjectileEnd::Released)
	{
		OnFinished(Reason, HitActor, HitCrowdId, Where);
	}
}
