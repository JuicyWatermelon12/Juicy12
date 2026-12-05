// BanditBaller

#include "GSFloatingGun.h"
#include "GSFrameProfile.h"
#include "AbilitySystemComponent.h"
#include "BanditBaller.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameplayEffect.h"
#include "GSAttributeSet.h"
#include "GSCriticalHit.h"
#include "GSCharacter.h"
#include "GSEnemyCharacter.h"
#include "GSFloatingGunComponent.h"
#include "GSFloatingGunSettings.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"
#include "GSProjectileSubsystem.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** Snap instead of gliding when the gun is this far from where it should be (respawn, teleport). */
	constexpr float SnapDistance = 500.f;
	/** At most this many owed shots are fired in one frame (a runaway guard, like GA_Fire's). */
	constexpr int32 MaxShotsPerFrame = 16;
}

AGSFloatingGun::AGSFloatingGun()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics; // after the character moved this frame
	bReplicates = false; // TODO(co-op): replicate the gun (or spawn it on clients) in M6.

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	// Visual only: it never blocks or overlaps anything.
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
}

void AGSFloatingGun::InitGun(AGSCharacter* InOwner, const UGSFloatingGunSettings* InSettings, float InSide)
{
	OwnerCharacter = InOwner;
	Settings = InSettings;
	Side = InSide >= 0.f ? 1.f : -1.f;
	if (Settings)
	{
		if (Settings->GunMesh)
		{
			Mesh->SetStaticMesh(Settings->GunMesh);
		}
		if (Settings->GunMaterial)
		{
			Mesh->SetMaterial(0, Settings->GunMaterial);
		}
		SetActorScale3D(Settings->GunScale);
		if (UGSProjectileSubsystem* Projectiles = GetWorld()->GetSubsystem<UGSProjectileSubsystem>())
		{
			Projectiles->Prewarm(Settings->ProjectilePoolPrewarm);
		}
	}
	NextShotTime = GetWorld()->GetTimeSeconds();
	UpdatePlacement(0.f, /*bSnap*/ true);
}

FVector AGSFloatingGun::GetMuzzleLocation() const
{
	return GetActorLocation() + GetActorForwardVector() * (Settings ? Settings->MuzzleOffset : 0.f);
}

void AGSFloatingGun::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	GSFrameProfile::FScope ProfileScope(GSFrameProfile::EBucket::FloatingGun); // Prompt 61i: gs.Crowd.Stats
	if (!OwnerCharacter.IsValid() || !Settings)
	{
		return;
	}
	UpdateCrosshairClearance(DeltaSeconds);
	UpdatePlacement(DeltaSeconds, /*bSnap*/ false);
	UpdateShooting(DeltaSeconds);
}

// ---------------------------------------------------------------------------
// Placement and the crosshair
// ---------------------------------------------------------------------------

void AGSFloatingGun::UpdatePlacement(float DeltaSeconds, bool bSnap)
{
	const AGSCharacter* Character = OwnerCharacter.Get();
	if (!Character || !Settings)
	{
		return;
	}
	// The camera's yaw frame: over the right shoulder as the player sees it, however the character is turned.
	const AController* Controller = Character->GetController();
	const float Yaw = Controller ? Controller->GetControlRotation().Yaw : Character->GetActorRotation().Yaw;
	const FRotator YawFrame(0.f, Yaw, 0.f);
	const FVector Offset(Settings->ShoulderOffset.X, Settings->ShoulderOffset.Y * Side, Settings->ShoulderOffset.Z);
	RestLocation = Character->GetActorLocation() + YawFrame.RotateVector(Offset);

	const FVector Desired = RestLocation + AvoidOffset;
	const FVector Current = GetActorLocation();
	const FVector NewLocation = (bSnap || FVector::DistSquared(Current, Desired) > FMath::Square(SnapDistance))
		? Desired : FMath::VInterpTo(Current, Desired, DeltaSeconds, Settings->FollowSpeed);

	// Face the target, else where the camera looks (level).
	FVector AimAt;
	const FRotator DesiredRotation = GSTargets::GetCenter(GetWorld(), Target, AimAt) ? (AimAt - NewLocation).Rotation() : YawFrame;
	const FRotator NewRotation = bSnap ? DesiredRotation : FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaSeconds, Settings->TurnSpeed);
	SetActorLocationAndRotation(NewLocation, NewRotation);

	// Where it shows on the local player's screen (tests / debug).
	LastCrosshairDistance = -1.f;
	const APlayerController* PC = Cast<APlayerController>(Controller);
	int32 SizeX = 0, SizeY = 0;
	FVector2D Screen;
	if (PC && PC->IsLocalController() && (PC->GetViewportSize(SizeX, SizeY), SizeY > 0)
		&& UGameplayStatics::ProjectWorldToScreen(PC, NewLocation, Screen, /*bPlayerViewportRelative*/ true))
	{
		LastCrosshairDistance = static_cast<float>((Screen - FVector2D(SizeX, SizeY) * 0.5).Size() / SizeY);
	}
}

void AGSFloatingGun::UpdateCrosshairClearance(float DeltaSeconds)
{
	const AGSCharacter* Character = OwnerCharacter.Get();
	const APlayerController* PC = Character ? Cast<APlayerController>(Character->GetController()) : nullptr;
	int32 SizeX = 0, SizeY = 0;
	if (PC && PC->IsLocalController())
	{
		PC->GetViewportSize(SizeX, SizeY);
	}
	const float Radius = Settings->CrosshairClearRadius;
	if (!PC || !PC->IsLocalController() || !PC->PlayerCameraManager || SizeY <= 0 || Radius <= 0.f)
	{
		AvoidOffset = FMath::VInterpConstantTo(AvoidOffset, FVector::ZeroVector, DeltaSeconds, Settings->CrosshairAvoidSpeed);
		return;
	}

	// Where it would show if it stood where it wants to be (rest + the current push).
	FVector2D Screen;
	const FVector Wanted = RestLocation + AvoidOffset;
	if (!UGameplayStatics::ProjectWorldToScreen(PC, Wanted, Screen, /*bPlayerViewportRelative*/ true))
	{
		AvoidOffset = FMath::VInterpConstantTo(AvoidOffset, FVector::ZeroVector, DeltaSeconds, Settings->CrosshairAvoidSpeed * 0.5f);
		return; // behind the camera: nowhere near the crosshair
	}
	const FVector2D Center = FVector2D(SizeX, SizeY) * 0.5;
	const FVector2D FromCenter = Screen - Center;
	const float Distance = static_cast<float>(FromCenter.Size() / SizeY);
	if (Distance < Radius)
	{
		// Slide away from the center in screen space (straight up if it sits right on it).
		const FVector2D Away = FromCenter.IsNearlyZero() ? FVector2D(0.f, -1.f) : FromCenter.GetSafeNormal();
		const FRotator CameraRotation = PC->PlayerCameraManager->GetCameraRotation();
		const FVector Push = FRotationMatrix(CameraRotation).GetUnitAxis(EAxis::Y) * Away.X - FRotationMatrix(CameraRotation).GetUnitAxis(EAxis::Z) * Away.Y;
		AvoidOffset = (AvoidOffset + Push * Settings->CrosshairAvoidSpeed * DeltaSeconds).GetClampedToMaxSize(Settings->CrosshairMaxAvoid);
	}
	else if (Distance > Radius * 1.5f)
	{
		// Well clear: ease back to the shoulder (the gap between 1x and 1.5x the radius stops it from jittering).
		AvoidOffset = FMath::VInterpConstantTo(AvoidOffset, FVector::ZeroVector, DeltaSeconds, Settings->CrosshairAvoidSpeed * 0.5f);
	}
}

// ---------------------------------------------------------------------------
// Targeting and shooting (server)
// ---------------------------------------------------------------------------

bool AGSFloatingGun::CanShoot() const
{
	const AGSCharacter* Character = OwnerCharacter.Get();
	const UAbilitySystemComponent* ASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	if (!ASC || !Settings)
	{
		return false;
	}
	const UGSHealthComponent* Health = Character->GetHealthComponent();
	return !(Health && Health->IsDead())
		&& !ASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead)
		&& !ASC->HasMatchingGameplayTag(GSGameplayTags::State_SafeZone);
}

bool AGSFloatingGun::HasClearLine(const FGSTarget& Candidate) const
{
	// World geometry blocks the line; other enemies and the player don't (pawns aren't queried).
	return GSTargets::HasClearLine(GetWorld(), GetActorLocation(), Candidate, this, OwnerCharacter.Get());
}

int32 AGSFloatingGun::GetLevel() const
{
	const AGSCharacter* Character = OwnerCharacter.Get();
	const UGSFloatingGunComponent* Guns = Character ? Character->GetFloatingGuns() : nullptr;
	return Guns ? Guns->GetLevel() : 0;
}

float AGSFloatingGun::GetPower() const
{
	const AGSCharacter* Character = OwnerCharacter.Get();
	const UGSFloatingGunComponent* Guns = Character ? Character->GetFloatingGuns() : nullptr;
	return Guns ? Guns->GetPower() : 0.f;
}

double AGSFloatingGun::GetShotInterval() const
{
	const AGSCharacter* Character = OwnerCharacter.Get();
	// Prompt 75: divided by the player's Fire Rate (a change re-times the burst like a power pick).
	return Settings ? Settings->GetShotInterval(GetPower()) / GSCombat::GetFireRate(Character ? Character->GetAbilitySystemComponent() : nullptr) : 0.0;
}

float AGSFloatingGun::GetDamageMultiplier() const
{
	return Settings ? Settings->GetDamageMultiplier(GetPower()) : 1.f;
}

AGSFloatingGun* AGSFloatingGun::FindOtherGun() const
{
	const AGSCharacter* Character = OwnerCharacter.Get();
	const UGSFloatingGunComponent* Guns = Character ? Character->GetFloatingGuns() : nullptr;
	if (Guns)
	{
		for (AGSFloatingGun* Gun : Guns->GetGuns())
		{
			if (Gun && Gun != this)
			{
				return Gun;
			}
		}
	}
	return nullptr;
}

FGSTarget AGSFloatingGun::FindAnyTarget() const
{
	const AGSFloatingGun* Other = FindOtherGun();
	return FindAnyTargetAvoiding(Other ? Other->GetAnyTarget() : FGSTarget());
}

FGSTarget AGSFloatingGun::FindAnyTargetAvoiding(const FGSTarget& Avoid) const
{
	if (!Settings)
	{
		return FGSTarget();
	}
	// Enemies and light cops (Prompt 61g), nearest first.
	TArray<TPair<float, FGSTarget>> Candidates;
	GSTargets::GatherNearest(GetWorld(), GetActorLocation(), Settings->Range, Candidates);
	if (!Settings->bCanTargetFlyingEnemies)
	{
		GSTargets::RemoveFlying(Candidates); // Prompt 66f (on for the Floating Gun: it reaches a Drone)
	}
	// The nearest it can see that the other gun isn't shooting at; only that one if there is no other.
	FGSTarget Fallback;
	for (const TPair<float, FGSTarget>& Candidate : Candidates)
	{
		if (!HasClearLine(Candidate.Value))
		{
			continue;
		}
		if (!Avoid.IsSet() || Candidate.Value != Avoid)
		{
			return Candidate.Value;
		}
		Fallback = Candidate.Value;
	}
	return Fallback;
}

void AGSFloatingGun::UpdateShooting(float DeltaSeconds)
{
	if (!HasAuthority())
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const double Interval = GetShotInterval(); // the power's fire rate bonus included

	auto StopShooting = [this, Now]()
	{
		Target.Reset();
		bShooting = false;
		// Nothing is banked while idle: the next target is shot at once, but never sooner than one interval after the
		// last shot.
		NextShotTime = FMath::Max(NextShotTime, Now);
	};
	if (!CanShoot())
	{
		StopShooting();
		return;
	}

	auto IsValidTarget = [this](const FGSTarget& Candidate)
	{
		FVector Center;
		return GSTargets::IsAlive(GetWorld(), Candidate) && GSTargets::GetCenter(GetWorld(), Candidate, Center)
			&& FVector::DistSquared(Center, GetActorLocation()) <= FMath::Square(Settings->Range)
			&& HasClearLine(Candidate);
	};
	TargetRefreshRemaining -= DeltaSeconds;
	if (TargetRefreshRemaining <= 0.f || !IsValidTarget(Target))
	{
		Target = FindAnyTarget(); // the nearest one, preferring one the other gun isn't shooting at
		TargetRefreshRemaining = Settings->TargetRefreshInterval;
	}
	if (!Target.IsSet())
	{
		StopShooting();
		return;
	}

	if (!bShooting)
	{
		bShooting = true;
		NextShotTime = FMath::Max(NextShotTime, Now);
		BurstStartTime = NextShotTime;
		BurstShots = 0;
		BurstInterval = Interval;
	}
	else if (BurstShots > 0 && !FMath::IsNearlyEqual(Interval, BurstInterval))
	{
		// The fire rate changed mid-burst (a level pick): like GA_Fire, the next shot is due one new interval after the
		// last shot's scheduled time, and the schedule starts over from that shot.
		NextShotTime = LastShotTime + Interval;
		BurstStartTime = LastShotTime;
		BurstShots = 1;
		BurstInterval = Interval;
	}
	// Every shot due by now, each on its own scheduled time (a long frame fires all it owes).
	for (int32 Guard = 0; NextShotTime <= Now && Guard < MaxShotsPerFrame; ++Guard)
	{
		if (!IsValidTarget(Target))
		{
			Target = FindAnyTarget(); // the last shot killed it
			if (!Target.IsSet())
			{
				StopShooting();
				return;
			}
		}
		// Prompt 75 (Projectile Count): extra bullets at the next nearest targets (the same one if it is the only one).
		const AGSCharacter* Character = OwnerCharacter.Get();
		const int32 Extra = GSCombat::RollExtraProjectiles(Character ? Character->GetAbilitySystemComponent() : nullptr);
		for (const FGSTarget& Each : FindTargetsFor(Target, 1 + Extra))
		{
			FireAt(Each, static_cast<float>(Now - NextShotTime));
		}
		ExtraShots += Extra;
		LastShotTime = NextShotTime;
		NextShotTime += Interval;
		++BurstShots;
	}
}

void AGSFloatingGun::FireAt(const FGSTarget& AtTarget, float Lateness)
{
	AGSCharacter* Character = OwnerCharacter.Get();
	UAbilitySystemComponent* SourceASC = Character ? Character->GetAbilitySystemComponent() : nullptr;
	UGSProjectileSubsystem* Projectiles = GetWorld()->GetSubsystem<UGSProjectileSubsystem>();
	FVector AimPoint;
	if (!SourceASC || !Projectiles || !GSTargets::GetCenter(GetWorld(), AtTarget, AimPoint))
	{
		return;
	}

	const FVector Muzzle = GetMuzzleLocation();
	if (Settings->bLeadTargets)
	{
		// One step of lead: where the target will be when a shot fired now gets there.
		const float FlightTime = FVector::Dist(Muzzle, AimPoint) / Settings->ProjectileSpeed;
		AimPoint += GSTargets::GetVelocity(GetWorld(), AtTarget) * FlightTime;
	}

	FGSProjectileLaunch Launch;
	Launch.Direction = (AimPoint - Muzzle).GetSafeNormal();
	// A late shot (fired in a frame after its scheduled time) starts as far along as it would be by now.
	const float Late = FMath::Clamp(Lateness, 0.f, Settings->ProjectileLifetime);
	Launch.Start = Muzzle + Launch.Direction * Settings->ProjectileSpeed * Late;
	Launch.Speed = Settings->ProjectileSpeed;
	Launch.Lifetime = FMath::Max(Settings->ProjectileLifetime - Late, 0.01f);
	Launch.Radius = Settings->ProjectileRadius;
	Launch.Damage = Settings->Damage * GetDamageMultiplier() * SourceASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute());
	Launch.SourceASC = SourceASC;
	Launch.DamageEffect = Settings->DamageEffect;
	Launch.DamageSource = GSGameplayTags::Damage_Source_FloatingGun;
	Launch.Mesh = Settings->ProjectileMesh;
	Launch.Material = Settings->ProjectileMaterial;
	Launch.Scale = Settings->ProjectileScale;
	Launch.ImpactEffect = Settings->ImpactEffect;
	Launch.ImpactEffectScale = Settings->ImpactEffectScale;
	Projectiles->FireProjectile(Launch);
	++ShotsFired;

	// Placeholder sound (local: single-player). TODO(co-op): play it on every machine.
	if (Settings->FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Settings->FireSound, Muzzle);
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[gun] %s shot %d at %s (%.0f damage, %.3f s late)"), *GetNameSafe(this), ShotsFired,
		*GSTargets::Describe(AtTarget), Launch.Damage, Lateness);
}

TArray<FGSTarget> AGSFloatingGun::FindTargetsFor(const FGSTarget& First, int32 Count) const
{
	TArray<FGSTarget> Ordered = { First };
	if (Settings && Count > 1)
	{
		// Prompt 75: the next nearest it can see (at most a few line checks per extra bullet).
		TArray<TPair<float, FGSTarget>> Candidates;
		GSTargets::GatherNearest(GetWorld(), GetActorLocation(), Settings->Range, Candidates);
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
