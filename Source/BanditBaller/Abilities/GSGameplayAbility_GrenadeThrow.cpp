// BanditBaller

#include "GSGameplayAbility_GrenadeThrow.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "AIController.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameplayEffect.h"
#include "Kismet/GameplayStatics.h"
#include "BanditBaller.h"
#include "GSAttributeSet.h"
#include "GSEffects.h"
#include "GSEnemyAIController.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyData.h"
#include "GSGameplayEffects.h"
#include "GSGameplayTags.h"
#include "GSGroundMarker.h"
#include "GSLobbedThrow.h"
#include "GSThrownSubsystem.h"
#include "GSWeaponDebug.h"

namespace
{
	// Counters for tests and debug (names unique to this file: the unity build).
	int32 GSGrenadeThrowCount = 0;
	int32 GSGrenadeBlastCount = 0;
	int32 GSGrenadeLastBlastHits = 0;
	int32 GSGrenadeLastBlastBlocked = 0;
	FVector GSGrenadeLastBlastLocation = FVector::ZeroVector;

	/** Where the grenade leaves the thrower: over its right shoulder. */
	FVector GrenadeThrowOrigin(const AGSEnemyCharacter& Thrower)
	{
		const FRotator Yaw(0.f, Thrower.GetActorRotation().Yaw, 0.f);
		return Thrower.GetActorLocation() + Yaw.RotateVector(FVector(30.f, 30.f, 60.f));
	}
}

UGSGameplayAbility_GrenadeThrow::UGSGameplayAbility_GrenadeThrow()
{
	SetAssetTags(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Ranged));
	ActivationOwnedTags.AddTag(GSGameplayTags::State_Attacking);
	ActivationBlockedTags.AddTag(GSGameplayTags::State_Dead);
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

bool UGSGameplayAbility_GrenadeThrow::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
	{
		return false;
	}
	const AGSEnemyCharacter* Enemy = ActorInfo ? Cast<AGSEnemyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	const UGSEnemyData* Data = Enemy ? Enemy->GetEnemyData() : nullptr;
	const UWorld* World = Enemy ? Enemy->GetWorld() : nullptr;
	if (!Data || !Data->HasGrenade() || !World)
	{
		return false;
	}
	// One throw per interval (the ranged tree tries again after it repositions).
	if (World->GetTimeSeconds() - LastThrowTime < Data->GrenadeInterval)
	{
		return false;
	}
	const AGSEnemyAIController* AIC = Cast<AGSEnemyAIController>(Enemy->GetController());
	const AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	return Target && FVector::DistSquared2D(Enemy->GetActorLocation(), Target->GetActorLocation()) <= FMath::Square(Data->GrenadeRange);
}

void UGSGameplayAbility_GrenadeThrow::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AGSEnemyCharacter* Enemy = ActorInfo ? Cast<AGSEnemyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	const UGSEnemyData* Data = Enemy ? Enemy->GetEnemyData() : nullptr;
	const AGSEnemyAIController* AIC = Enemy ? Cast<AGSEnemyAIController>(Enemy->GetController()) : nullptr;
	const AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	if (!Data || !Target || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (AAIController* Controller = Cast<AAIController>(Enemy->GetController()))
	{
		Controller->StopMovement();
	}
	const FVector ToTarget = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
	if (!ToTarget.IsNearlyZero())
	{
		Enemy->SetActorRotation(ToTarget.Rotation());
	}
	// At the spot where the target stands now (no lead); the circle is the warning.
	ThrowGrenade(*Enemy, Target->GetActorLocation(), DamageEffectClass);
	LastThrowTime = Enemy->GetWorld()->GetTimeSeconds();

	UAbilityTask_WaitDelay* Recovery = UAbilityTask_WaitDelay::WaitDelay(this, Data->GrenadeRecovery);
	Recovery->OnFinish.AddDynamic(this, &UGSGameplayAbility_GrenadeThrow::OnRecoveryFinished);
	Recovery->ReadyForActivation();
}

void UGSGameplayAbility_GrenadeThrow::OnRecoveryFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGSGameplayAbility_GrenadeThrow::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// A grenade already thrown is on its own: it still goes off.
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

FVector UGSGameplayAbility_GrenadeThrow::FindGroundBelow(const UWorld* World, const FVector& Location, const AActor* Ignore)
{
	if (!World)
	{
		return Location;
	}
	FHitResult Ground;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSGrenadeGround), false, Ignore);
	if (World->LineTraceSingleByObjectType(Ground, Location, Location - FVector(0.f, 0.f, 1000.f), FCollisionObjectQueryParams(ECC_WorldStatic), Params))
	{
		return Ground.ImpactPoint;
	}
	return Location;
}

AGSGroundMarker* UGSGameplayAbility_GrenadeThrow::ThrowGrenade(AGSEnemyCharacter& Thrower, const FVector& TargetLocation, TSubclassOf<UGameplayEffect> DamageEffect)
{
	UWorld* World = Thrower.GetWorld();
	const UGSEnemyData* Data = Thrower.GetEnemyData();
	UGSThrownSubsystem* Thrown = World ? World->GetSubsystem<UGSThrownSubsystem>() : nullptr;
	UAbilitySystemComponent* SourceASC = Thrower.GetAbilitySystemComponent();
	AGSLobbedThrow* Grenade = Thrown ? Thrown->Acquire<AGSLobbedThrow>() : nullptr;
	if (!Data || !Data->HasGrenade() || !Grenade || !SourceASC)
	{
		return nullptr;
	}

	const FVector Ground = FindGroundBelow(World, TargetLocation, &Thrower);
	const float FuseTime = FMath::Max(Data->GrenadeFuseTime, Data->GrenadeFlightTime);
	// The damage is set at the throw (the round's Damage multiplier), like every other enemy attack.
	const float Damage = Data->GrenadeDamage * SourceASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute());
	AGSGroundMarker* Marker = AGSGroundMarker::SpawnMarker(World, Ground, Data->GrenadeRadius, FuseTime);

	FGSLobLaunch Lob;
	Lob.Start = GrenadeThrowOrigin(Thrower);
	Lob.Landing = Ground;
	Lob.FlightTime = Data->GrenadeFlightTime;
	Lob.LieTime = FuseTime - Data->GrenadeFlightTime;
	Lob.ArcHeight = Data->GrenadeArcHeight;
	Lob.Mesh = Data->GrenadeMesh;
	Lob.Material = nullptr; // the grenade's own materials
	Lob.Scale = Data->GrenadeScale;
	Lob.SpinRate = Data->GrenadeSpinRate;
	TWeakObjectPtr<UWorld> WeakWorld(World);
	TWeakObjectPtr<UAbilitySystemComponent> WeakSource(SourceASC);
	TWeakObjectPtr<AGSGroundMarker> WeakMarker(Marker);
	TWeakObjectPtr<const UGSEnemyData> WeakData(Data);
	const TSubclassOf<UGameplayEffect> Effect = DamageEffect ? DamageEffect : TSubclassOf<UGameplayEffect>(UGSDamageEffect::StaticClass());
	Lob.OnLanded = [WeakWorld, WeakSource, WeakMarker, WeakData, Damage, Effect](const FVector& Where)
	{
		if (AGSGroundMarker* M = WeakMarker.Get())
		{
			M->Finish();
		}
		if (WeakWorld.IsValid() && WeakData.IsValid())
		{
			ExplodeGrenade(WeakWorld.Get(), Where, *WeakData.Get(), Damage, WeakSource.Get(), Effect);
		}
	};
	Grenade->Launch(MoveTemp(Lob));
	++GSGrenadeThrowCount;

	if (Data->GrenadeThrowSound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, Data->GrenadeThrowSound, GrenadeThrowOrigin(Thrower));
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[grenade] %s threw a grenade at %s (%.0f m away): %.1f damage in %.0f cm, %.2f s fuse"),
		*Thrower.GetActorNameOrLabel(), *Ground.ToCompactString(), FVector::Dist2D(Thrower.GetActorLocation(), Ground) / 100.f, Damage,
		Data->GrenadeRadius, FuseTime);
	return Marker;
}

int32 UGSGameplayAbility_GrenadeThrow::ExplodeGrenade(UWorld* World, const FVector& Ground, const UGSEnemyData& Data, float Damage,
	UAbilitySystemComponent* SourceASC, TSubclassOf<UGameplayEffect> DamageEffect)
{
	if (!World)
	{
		return 0;
	}
	++GSGrenadeBlastCount;
	GSGrenadeLastBlastHits = 0;
	GSGrenadeLastBlastBlocked = 0;
	GSGrenadeLastBlastLocation = Ground;

	// The grenade sits on the ground; its line to a player starts a little above it so the floor doesn't block it.
	const FVector From = Ground + FVector(0.f, 0.f, 30.f);
	FCollisionObjectQueryParams Solid;
	Solid.AddObjectTypesToQuery(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);

	// Players only: light cops and other enemies are never hurt.
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Pawn = It->Get() ? It->Get()->GetPawn() : nullptr;
		UAbilitySystemComponent* TargetASC = Pawn ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn) : nullptr;
		if (!TargetASC || TargetASC->HasMatchingGameplayTag(GSGameplayTags::State_Dead))
		{
			continue;
		}
		const FVector Where = Pawn->GetActorLocation();
		const float FeetZ = Where.Z - Pawn->GetSimpleCollisionHalfHeight();
		if (FVector::DistSquared2D(Where, Ground) > FMath::Square(Data.GrenadeRadius) || FMath::Abs(FeetZ - Ground.Z) > Data.GrenadeMaxHeightDifference)
		{
			continue;
		}
		// Cover: anything solid on the line from the grenade to the player's body.
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSGrenadeCover), false, Pawn);
		FHitResult Block;
		if (World->LineTraceSingleByObjectType(Block, From, Where, Solid, Params))
		{
			++GSGrenadeLastBlastBlocked;
			continue;
		}
		// The thrower may be gone by now: then the blast is applied as the player's own (damage only).
		UAbilitySystemComponent* Source = SourceASC ? SourceASC : TargetASC;
		FGameplayEffectContextHandle Context = Source->MakeEffectContext();
		const FGameplayEffectSpecHandle Spec = Source->MakeOutgoingSpec(DamageEffect, 1.f, Context);
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Damage);
			Source->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
			++GSGrenadeLastBlastHits;
		}
	}

	if (Data.GrenadeBlastEffect)
	{
		GSEffects::SpawnOneShot(World, Data.GrenadeBlastEffect, Ground, FRotator::ZeroRotator, FVector(Data.GrenadeBlastEffectScale));
	}
	if (Data.GrenadeBlastSound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, Data.GrenadeBlastSound, Ground);
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[grenade] blast at %s: radius %.0f, %d player(s) hit for %.1f, %d behind cover"), *Ground.ToCompactString(),
		Data.GrenadeRadius, GSGrenadeLastBlastHits, Damage, GSGrenadeLastBlastBlocked);
	if (GSWeaponDebug::IsEnabled())
	{
		DrawDebugCircle(World, Ground + FVector(0.f, 0.f, 5.f), Data.GrenadeRadius, 32, GSGrenadeLastBlastHits > 0 ? FColor::Red : FColor::Orange, false,
			GSWeaponDebug::DrawDuration, 0, 2.f, FVector::XAxisVector, FVector::YAxisVector, false);
	}
	return GSGrenadeLastBlastHits;
}

int32 UGSGameplayAbility_GrenadeThrow::GetGrenadesThrown() { return GSGrenadeThrowCount; }
int32 UGSGameplayAbility_GrenadeThrow::GetGrenadeBlasts() { return GSGrenadeBlastCount; }
int32 UGSGameplayAbility_GrenadeThrow::GetLastBlastHits() { return GSGrenadeLastBlastHits; }
int32 UGSGameplayAbility_GrenadeThrow::GetLastBlastBlocked() { return GSGrenadeLastBlastBlocked; }
FVector UGSGameplayAbility_GrenadeThrow::GetLastBlastLocation() { return GSGrenadeLastBlastLocation; }
