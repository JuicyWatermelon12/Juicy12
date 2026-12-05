// BanditBaller

#include "GSGameplayAbility_MeleeAttack.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "GameplayEffect.h"
#include "GSAttributeSet.h"
#include "GSEnemyAIController.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyData.h"
#include "GSEnemyShieldComponent.h"
#include "GSGroundMarker.h"
#include "AIController.h"
#include "BanditBaller.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GSGameplayTags.h"
#include "GSWeaponDebug.h"

UGSGameplayAbility_MeleeAttack::UGSGameplayAbility_MeleeAttack()
{
	SetAssetTags(FGameplayTagContainer(GSGameplayTags::Ability_Attack_Melee));
	ActivationOwnedTags.AddTag(GSGameplayTags::State_Attacking);
	ActivationBlockedTags.AddTag(GSGameplayTags::State_Dead);
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

void UGSGameplayAbility_MeleeAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AGSEnemyCharacter* Enemy = ActorInfo ? Cast<AGSEnemyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	const UGSEnemyData* Data = Enemy ? Enemy->GetCombatData() : nullptr; // Prompt 62: the broken-shield data once a riot shield breaks
	if (!Data || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Snap to face the target, then telegraph. A raised riot shield doesn't snap: it turns at its own rate (Prompt 62), so
	// a player who gets round it stays behind it.
	const UGSEnemyShieldComponent* RiotShield = Enemy->GetShieldComponent();
	const AGSEnemyAIController* AIC = (RiotShield && RiotShield->IsShieldUp()) ? nullptr : Cast<AGSEnemyAIController>(Enemy->GetController());
	if (AIC)
	{
		if (const AActor* Target = AIC->GetTargetActor())
		{
			const FVector ToTarget = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
			if (!ToTarget.IsNearlyZero())
			{
				Enemy->SetActorRotation(ToTarget.Rotation());
			}
		}
	}
	Enemy->SetTelegraphing(true);

	// Prompt 63: a ground slam (the Heavy) stands still and marks where it will land.
	if (Data->HasGroundSlam())
	{
		const AGSEnemyAIController* SlamAIC = Cast<AGSEnemyAIController>(Enemy->GetController());
		StartSlam(*Enemy, *Data, SlamAIC ? SlamAIC->GetTargetActor() : nullptr);
	}

	UAbilityTask_WaitDelay* WindUp = UAbilityTask_WaitDelay::WaitDelay(this, Data->AttackWindUp);
	WindUp->OnFinish.AddDynamic(this, &UGSGameplayAbility_MeleeAttack::OnWindUpFinished);
	WindUp->ReadyForActivation();
}

void UGSGameplayAbility_MeleeAttack::OnWindUpFinished()
{
	AGSEnemyCharacter* Enemy = Cast<AGSEnemyCharacter>(GetAvatarActorFromActorInfo());
	if (Enemy)
	{
		Enemy->SetTelegraphing(false);
	}

	const UGSEnemyData* Data = Enemy ? Enemy->GetCombatData() : nullptr; // Prompt 62: the broken-shield data once a riot shield breaks
	if (Data && Data->HasGroundSlam())
	{
		PerformSlam(); // Prompt 63
	}
	else
	{
		PerformSweep();
	}

	UAbilityTask_WaitDelay* Recovery = UAbilityTask_WaitDelay::WaitDelay(this, Data ? Data->AttackRecovery : 0.5f);
	Recovery->OnFinish.AddDynamic(this, &UGSGameplayAbility_MeleeAttack::OnRecoveryFinished);
	Recovery->ReadyForActivation();
}

void UGSGameplayAbility_MeleeAttack::PerformSweep()
{
	AGSEnemyCharacter* Enemy = Cast<AGSEnemyCharacter>(GetAvatarActorFromActorInfo());
	const UGSEnemyData* Data = Enemy ? Enemy->GetCombatData() : nullptr; // Prompt 62: the broken-shield data once a riot shield breaks
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UWorld* World = Enemy ? Enemy->GetWorld() : nullptr;
	if (!Data || !SourceASC || !World)
	{
		return;
	}

	// Sphere overlap centered in front of the enemy (a short forward "sweep").
	const FVector Center = Enemy->GetActorLocation() + Enemy->GetActorForwardVector() * Data->AttackSweepDistance;
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSMeleeSweep), false, Enemy);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(Data->AttackSweepRadius), Params);

	const float Damage = Data->AttackDamage * SourceASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute());

	TSet<AActor*> HitActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		APawn* HitPawn = Cast<APawn>(Overlap.GetActor());
		// Players only (no friendly fire between enemies).
		if (!HitPawn || !HitPawn->IsPlayerControlled() || HitActors.Contains(HitPawn))
		{
			continue;
		}
		HitActors.Add(HitPawn);

		UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(HitPawn);
		if (!TargetASC || !DamageEffectClass)
		{
			continue;
		}

		FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(DamageEffectClass, GetAbilityLevel());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Damage);
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
		}
	}

	if (GSWeaponDebug::IsEnabled())
	{
		DrawDebugSphere(World, Center, Data->AttackSweepRadius, 12, HitActors.Num() > 0 ? FColor::Red : FColor::Orange, false, GSWeaponDebug::DrawDuration);
	}
}

void UGSGameplayAbility_MeleeAttack::StartSlam(AGSEnemyCharacter& Enemy, const UGSEnemyData& Data, const AActor* Target)
{
	if (AAIController* AIC = Cast<AAIController>(Enemy.GetController()))
	{
		AIC->StopMovement();
	}
	// The circle: SlamForwardOffset toward the target (else straight ahead), on the ground under that point. It stays put.
	FVector Toward = Target ? (Target->GetActorLocation() - Enemy.GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
	if (Toward.IsNearlyZero())
	{
		Toward = Enemy.GetActorForwardVector().GetSafeNormal2D();
	}
	const FVector Above = Enemy.GetActorLocation() + Toward * Data.SlamForwardOffset;
	const float HalfHeight = Enemy.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	SlamCenter = Above - FVector(0.f, 0.f, HalfHeight); // the Heavy's feet level, if nothing is found below
	FHitResult Ground;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GSSlamGround), false, &Enemy);
	if (UWorld* World = Enemy.GetWorld())
	{
		if (World->LineTraceSingleByObjectType(Ground, Above, Above - FVector(0.f, 0.f, HalfHeight + 300.f), FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			SlamCenter = Ground.ImpactPoint;
		}
		if (AGSGroundMarker* Old = SlamMarker.Get())
		{
			Old->Finish();
		}
		SlamMarker = AGSGroundMarker::SpawnMarker(World, SlamCenter, Data.SlamRadius, Data.AttackWindUp);
	}
}

void UGSGameplayAbility_MeleeAttack::PerformSlam()
{
	AGSEnemyCharacter* Enemy = Cast<AGSEnemyCharacter>(GetAvatarActorFromActorInfo());
	const UGSEnemyData* Data = Enemy ? Enemy->GetCombatData() : nullptr;
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UWorld* World = Enemy ? Enemy->GetWorld() : nullptr;
	if (AGSGroundMarker* Marker = SlamMarker.Get())
	{
		Marker->Finish();
	}
	SlamMarker.Reset();
	if (!Data || !SourceASC || !World || !DamageEffectClass)
	{
		return;
	}

	// Players only (light cops and other enemies are never hit): a living player whose centre is inside the circle (flat)
	// and within SlamMaxHeightDifference up or down. GE_Damage, so dash i-frames, shields and Second Wind apply.
	const float Damage = Data->AttackDamage * SourceASC->GetNumericAttribute(UGSAttributeSet::GetDamageAttribute());
	int32 Hit = 0;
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
		if (FVector::DistSquared2D(Where, SlamCenter) > FMath::Square(Data->SlamRadius) || FMath::Abs(FeetZ - SlamCenter.Z) > Data->SlamMaxHeightDifference)
		{
			continue;
		}
		FGameplayEffectSpecHandle Spec = MakeOutgoingGameplayEffectSpec(DamageEffectClass, GetAbilityLevel());
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(GSGameplayTags::Data_Damage, Damage);
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetASC);
			++Hit;
		}
	}
	UE_LOG(LogBanditBaller, Verbose, TEXT("[slam] %s's slam landed at %s (radius %.0f): %d player(s) hit for %.1f"), *GetNameSafe(Enemy),
		*SlamCenter.ToCompactString(), Data->SlamRadius, Hit, Damage);
	if (GSWeaponDebug::IsEnabled())
	{
		DrawDebugCircle(World, SlamCenter + FVector(0.f, 0.f, 5.f), Data->SlamRadius, 32, Hit > 0 ? FColor::Red : FColor::Orange, false,
			GSWeaponDebug::DrawDuration, 0, 2.f, FVector::XAxisVector, FVector::YAxisVector, false);
	}
}

void UGSGameplayAbility_MeleeAttack::OnRecoveryFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGSGameplayAbility_MeleeAttack::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (AGSEnemyCharacter* Enemy = ActorInfo ? Cast<AGSEnemyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr)
	{
		Enemy->SetTelegraphing(false);
	}
	// Prompt 63: a slam cut short (the Heavy died during its wind-up) takes its marker with it.
	if (AGSGroundMarker* Marker = SlamMarker.Get())
	{
		Marker->Finish();
	}
	SlamMarker.Reset();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
