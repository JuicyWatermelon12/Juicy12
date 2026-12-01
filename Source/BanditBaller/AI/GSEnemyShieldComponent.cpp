// BanditBaller

#include "GSEnemyShieldComponent.h"
#include "BanditBaller.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "GameplayEffect.h"
#include "GSAttributeSet.h"
#include "Engine/CollisionProfile.h"
#include "GSEffects.h"
#include "GSEnemyAIController.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyData.h"
#include "GSGameplayTags.h"
#include "GSHealthComponent.h"
#include "GSPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

UGSEnemyShieldComponent::UGSEnemyShieldComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // only while the shield is up (it turns the enemy)
}

AGSEnemyCharacter* UGSEnemyShieldComponent::GetEnemy() const
{
	return Cast<AGSEnemyCharacter>(GetOwner());
}

void UGSEnemyShieldComponent::InitShield(const UGSEnemyData* InData, float HealthScale)
{
	Data = InData;
	bUp = InData && InData->HasShield();
	bBroken = false;
	HitsBlocked = 0;
	MaxHealth = bUp ? InData->ShieldHealth * FMath::Max(HealthScale, 0.f) : 0.f;
	Health = MaxHealth;
	SetComponentTickEnabled(bUp);
}

bool UGSEnemyShieldComponent::IsBlockableSource(const FGameplayTagContainer& SpecTags)
{
	// Single-target hits only: the guns, the Floating Gun, Razor Cards, the Lucky Coin and the Tomahawk. Area damage
	// (Barbed Wire, Dynamite, the Molotov, Powder Keg) and anything untagged always reach the body.
	return SpecTags.HasTagExact(GSGameplayTags::Damage_Source_Gun)
		|| SpecTags.HasTagExact(GSGameplayTags::Damage_Source_FloatingGun)
		|| SpecTags.HasTagExact(GSGameplayTags::Damage_Source_RazorCards)
		|| SpecTags.HasTagExact(GSGameplayTags::Damage_Source_LuckyCoin)
		|| SpecTags.HasTagExact(GSGameplayTags::Damage_Source_Tomahawk);
}

bool UGSEnemyShieldComponent::WouldBlock(const FGameplayTagContainer& SpecTags, const FVector& ArrivalDirection) const
{
	const AActor* Owner = GetOwner();
	if (!bUp || !Data || !Owner || !IsBlockableSource(SpecTags) || SpecTags.HasTagExact(GSGameplayTags::Damage_PiercesTarget))
	{
		return false;
	}
	// Judged by where the hit comes from: the reverse of its flight, flat, within half the arc of the facing.
	const FVector From = (-ArrivalDirection).GetSafeNormal2D();
	if (From.IsNearlyZero())
	{
		return false;
	}
	const FVector Facing = Owner->GetActorForwardVector().GetSafeNormal2D();
	return FVector::DotProduct(From, Facing) >= FMath::Cos(FMath::DegreesToRadians(Data->ShieldArc * 0.5f)) - KINDA_SMALL_NUMBER;
}

bool UGSEnemyShieldComponent::TryBlockHit(const FGameplayEffectSpec& Spec, float Damage)
{
	const AActor* Owner = GetOwner();
	if (!bUp || !Owner || Damage <= 0.f)
	{
		return false;
	}
	const FGameplayEffectContextHandle& Context = Spec.GetEffectContext();
	const FHitResult* Hit = Context.GetHitResult();

	// The way the hit flies: its trace (a shot, a projectile's sweep, the Tomahawk's leg), else from the attacker.
	FVector Arrival = FVector::ZeroVector;
	if (Hit && FVector::DistSquared2D(Hit->TraceStart, Hit->TraceEnd) > 1.f)
	{
		Arrival = FVector(Hit->TraceEnd) - FVector(Hit->TraceStart);
	}
	else
	{
		const AActor* Source = Context.GetEffectCauser() ? Context.GetEffectCauser() : Context.GetOriginalInstigator();
		if (const APlayerState* PS = Cast<APlayerState>(Source))
		{
			Source = PS->GetPawn();
		}
		if (Source)
		{
			Arrival = Owner->GetActorLocation() - Source->GetActorLocation();
		}
	}
	if (!WouldBlock(Spec.GetDynamicAssetTags(), Arrival))
	{
		return false;
	}
	const FVector Where = Hit ? FVector(Hit->ImpactPoint) : Owner->GetActorLocation() + Owner->GetActorForwardVector() * 50.f;
	DamageShield(Damage, Where, UGSAttributeSet::FindAttackerController(Context));
	return true;
}

void UGSEnemyShieldComponent::DamageShield(float Damage, const FVector& Where, AGSPlayerController* Attacker)
{
	if (!bUp || Damage <= 0.f)
	{
		return;
	}
	Health = FMath::Max(Health - Damage, 0.f);
	++HitsBlocked;
	UWorld* World = GetWorld();
	if (Data && World)
	{
		// Placeholder spark and sound (local: single-player). TODO(co-op): play them on every machine.
		if (Data->ShieldHitEffect)
		{
			GSEffects::SpawnOneShot(World, Data->ShieldHitEffect, Where, FRotator::ZeroRotator, FVector(Data->ShieldHitEffectScale));
		}
		if (Data->ShieldHitSound)
		{
			UGameplayStatics::PlaySoundAtLocation(World, Data->ShieldHitSound, Where);
		}
	}
	if (Attacker)
	{
		Attacker->NotifyShieldHit(Where, Damage);
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[shield] %s's shield stopped %.1f (%.1f / %.1f left)"), *GetNameSafe(GetOwner()), Damage, Health, MaxHealth);
	if (Health <= 0.f)
	{
		BreakShield();
	}
}

UStaticMeshComponent* UGSEnemyShieldComponent::GetShieldMeshComponent() const
{
	const AGSEnemyCharacter* Enemy = GetEnemy();
	if (!Enemy || !Data || !Data->ShieldMesh)
	{
		return nullptr;
	}
	for (UStaticMeshComponent* Component : Enemy->GetMeshAttachmentComponents())
	{
		if (Component && Component->GetStaticMesh() == Data->ShieldMesh)
		{
			return Component;
		}
	}
	return nullptr;
}

void UGSEnemyShieldComponent::BreakShield()
{
	if (!bUp)
	{
		return;
	}
	bUp = false;
	bBroken = true;
	Health = 0.f;
	SetComponentTickEnabled(false);

	AGSEnemyCharacter* Enemy = GetEnemy();
	UWorld* World = GetWorld();
	UStaticMeshComponent* ShieldMesh = GetShieldMeshComponent();
	const FVector Where = ShieldMesh ? ShieldMesh->Bounds.Origin : (Enemy ? Enemy->GetActorLocation() : FVector::ZeroVector);
	if (Data && World)
	{
		if (Data->ShieldBreakEffect)
		{
			GSEffects::SpawnOneShot(World, Data->ShieldBreakEffect, Where, FRotator::ZeroRotator, FVector(Data->ShieldBreakEffectScale));
		}
		if (Data->ShieldBreakSound)
		{
			UGameplayStatics::PlaySoundAtLocation(World, Data->ShieldBreakSound, Where);
		}
	}

	// The shield drops off: it falls with physics and collides with the world only (no pawns, no shots), then goes.
	if (ShieldMesh && World)
	{
		ShieldMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		ShieldMesh->SetCollisionProfileName(UCollisionProfile::CustomCollisionProfileName);
		ShieldMesh->SetCollisionObjectType(ECC_PhysicsBody);
		ShieldMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		ShieldMesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		ShieldMesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
		if (ShieldMesh->GetBodySetup())
		{
			ShieldMesh->SetSimulatePhysics(true);
			ShieldMesh->AddImpulse((Enemy ? Enemy->GetActorForwardVector() : FVector::ForwardVector) * 150.f, NAME_None, /*bVelChange*/ true);
		}
		DroppedShield = ShieldMesh;
		const float Lifetime = Data ? Data->ShieldDropLifetime : 5.f;
		TWeakObjectPtr<UStaticMeshComponent> WeakShield = ShieldMesh;
		World->GetTimerManager().SetTimer(DropTimer, FTimerDelegate::CreateWeakLambda(this, [WeakShield]()
		{
			if (UStaticMeshComponent* Dropped = WeakShield.Get())
			{
				Dropped->DestroyComponent();
			}
		}), FMath::Max(Lifetime, 0.01f), false);
	}

	if (Enemy)
	{
		Enemy->HandleShieldBroken();
	}
	UE_LOG(LogBanditBaller, Log, TEXT("[shield] %s's shield broke after %d hit(s); it now fights like %s"), *GetNameSafe(Enemy), HitsBlocked,
		*GetNameSafe(Data ? Data->ShieldBrokenData.Get() : nullptr));
}

void UGSEnemyShieldComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AGSEnemyCharacter* Enemy = GetEnemy();
	const UGSHealthComponent* EnemyHealth = Enemy ? Enemy->GetHealthComponent() : nullptr;
	if (!bUp || !Data || !Enemy || (EnemyHealth && EnemyHealth->IsDead()))
	{
		return;
	}
	// Turn toward the target at most ShieldTurnRate (the movement doesn't turn a shielded enemy), so the player can get
	// round it.
	const AGSEnemyAIController* AIC = Cast<AGSEnemyAIController>(Enemy->GetController());
	const AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	if (!Target)
	{
		return;
	}
	const FVector ToTarget = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
	if (ToTarget.IsNearlyZero())
	{
		return;
	}
	const float Current = Enemy->GetActorRotation().Yaw;
	const float Wanted = ToTarget.Rotation().Yaw;
	const float Delta = FMath::FindDeltaAngleDegrees(Current, Wanted);
	const float MaxStep = Data->ShieldTurnRate * DeltaTime;
	Enemy->SetActorRotation(FRotator(0.f, Current + FMath::Clamp(Delta, -MaxStep, MaxStep), 0.f));
}
