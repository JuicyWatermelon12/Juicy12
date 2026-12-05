// BanditBaller

#include "GSEnemyStateTreeTasks.h"
#include "AbilitySystemComponent.h"
#include "GSEnemyAIController.h"
#include "GSEnemyCharacter.h"
#include "GSEnemyData.h"
#include "GSGameplayTags.h"
#include "GSMapBoundary.h"
#include "GSRunRandom.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "StateTreeExecutionContext.h"

namespace GSEnemyTasks
{
	AGSEnemyAIController* GetController(const FStateTreeExecutionContext& Context)
	{
		UObject* Owner = Context.GetOwner();
		if (AGSEnemyAIController* AIC = Cast<AGSEnemyAIController>(Owner))
		{
			return AIC;
		}
		if (const APawn* Pawn = Cast<APawn>(Owner))
		{
			return Cast<AGSEnemyAIController>(Pawn->GetController());
		}
		return nullptr;
	}

	AGSEnemyCharacter* GetEnemy(const AGSEnemyAIController* AIC)
	{
		return AIC ? Cast<AGSEnemyCharacter>(AIC->GetPawn()) : nullptr;
	}

	bool IsInAttackRange(const AGSEnemyCharacter& Enemy, const AActor& Target)
	{
		const UGSEnemyData* Data = Enemy.GetCombatData(); // Prompt 62: the broken-shield data once a riot shield breaks
		const float Range = Data ? Data->AttackRange : 150.f;
		return FVector::DistSquared2D(Enemy.GetActorLocation(), Target.GetActorLocation()) <= FMath::Square(Range);
	}

	FGameplayAbilitySpec* FindAttackSpec(UAbilitySystemComponent& ASC, const FGameplayTag& AbilityTag)
	{
		for (FGameplayAbilitySpec& Spec : ASC.GetActivatableAbilities())
		{
			if (Spec.Ability && Spec.Ability->GetAssetTags().HasTagExact(AbilityTag))
			{
				return &Spec;
			}
		}
		return nullptr;
	}
}

// ---------------------------------------------------------------------------
// Wait For Target
// ---------------------------------------------------------------------------

EStateTreeRunStatus FGSStateTreeTask_WaitForTarget::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return Tick(Context, 0.f);
}

EStateTreeRunStatus FGSStateTreeTask_WaitForTarget::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	return AIC && AIC->GetTargetActor() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

// ---------------------------------------------------------------------------
// Chase
// ---------------------------------------------------------------------------

EStateTreeRunStatus FGSStateTreeTask_ChaseTarget::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.RepathTimer = 0.f;
	return Tick(Context, 0.f);
}

EStateTreeRunStatus FGSStateTreeTask_ChaseTarget::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	if (!Enemy || !Target)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (GSEnemyTasks::IsInAttackRange(*Enemy, *Target))
	{
		AIC->StopMovement();
		return EStateTreeRunStatus::Succeeded;
	}

	Data.RepathTimer -= DeltaTime;
	if (Data.RepathTimer <= 0.f || AIC->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		Data.RepathTimer = RepathInterval;

		const UGSEnemyData* EnemyData = Enemy->GetCombatData();
		const float Acceptance = EnemyData ? EnemyData->AttackRange * 0.5f : 60.f;

		const EPathFollowingRequestResult::Type Result = AIC->MoveToActor(Target, Acceptance, true, /*bUsePathfinding*/ true, /*bCanStrafe*/ false);
		if (Result == EPathFollowingRequestResult::Failed)
		{
			// No navmesh path (e.g. nav not built): walk straight at the target.
			AIC->MoveToActor(Target, Acceptance, true, /*bUsePathfinding*/ false, false);
		}
	}

	return EStateTreeRunStatus::Running;
}

void FGSStateTreeTask_ChaseTarget::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context))
	{
		AIC->StopMovement();
	}
}

// ---------------------------------------------------------------------------
// Melee attack
// ---------------------------------------------------------------------------

EStateTreeRunStatus FGSStateTreeTask_MeleeAttack::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.bStarted = false;

	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return EStateTreeRunStatus::Failed;
	}

	AIC->StopMovement();

	FGameplayAbilitySpec* Spec = GSEnemyTasks::FindAttackSpec(*ASC, GSGameplayTags::Ability_Attack_Melee);
	if (!Spec || !ASC->TryActivateAbility(Spec->Handle))
	{
		return EStateTreeRunStatus::Failed;
	}

	Data.bStarted = true;
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FGSStateTreeTask_MeleeAttack::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(GSEnemyTasks::GetController(Context));
	UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
	if (!ASC || !Data.bStarted)
	{
		return EStateTreeRunStatus::Failed;
	}

	const FGameplayAbilitySpec* Spec = GSEnemyTasks::FindAttackSpec(*ASC, GSGameplayTags::Ability_Attack_Melee);
	return Spec && Spec->IsActive() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
}

// ---------------------------------------------------------------------------
// Ranged helpers
// ---------------------------------------------------------------------------

namespace GSEnemyTasks
{
	/** Eye-to-target trace on Visibility. Other enemies in the way block line of sight. */
	bool HasLineOfSight(const AGSEnemyCharacter& Enemy, const AActor& Target)
	{
		const UWorld* World = Enemy.GetWorld();
		if (!World)
		{
			return false;
		}
		const FVector Eye = Enemy.GetActorLocation() + FVector(0.f, 0.f, 60.f);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSEnemyLOS), false, &Enemy);
		FHitResult Hit;
		if (!World->LineTraceSingleByObjectType(Hit, Eye, Target.GetActorLocation(), AGSEnemyCharacter::GetShotObjectQueryParams(), Params))
		{
			return true;
		}
		return Hit.GetActor() == &Target;
	}

	/** Face the target while moving (strafe / backpedal) instead of turning toward the move direction. */
	void SetStrafing(AGSEnemyAIController& AIC, AGSEnemyCharacter& Enemy, AActor* FocusTarget)
	{
		UCharacterMovementComponent* CMC = Enemy.GetCharacterMovement();
		if (FocusTarget)
		{
			AIC.SetFocus(FocusTarget);
			CMC->bOrientRotationToMovement = false;
			CMC->bUseControllerDesiredRotation = true;
		}
		else
		{
			AIC.ClearFocus(EAIFocusPriority::Gameplay);
			CMC->bOrientRotationToMovement = true;
			CMC->bUseControllerDesiredRotation = false;
		}
	}

	/** Point on the navmesh near Desired, or false if none. */
	bool ProjectToNav(const UWorld& World, const FVector& Desired, FVector& OutLocation)
	{
		const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
		FNavLocation NavLocation;
		if (NavSys && NavSys->ProjectPointToNavigation(Desired, NavLocation, FVector(300.f, 300.f, 500.f)))
		{
			OutLocation = NavLocation.Location;
			return true;
		}
		return false;
	}

	/** Point at Radius from Target's location, at YawDegrees around it. */
	FVector PointAroundTarget(const AActor& Target, float YawDegrees, float Radius)
	{
		const float Rad = FMath::DegreesToRadians(YawDegrees);
		return Target.GetActorLocation() + FVector(FMath::Cos(Rad), FMath::Sin(Rad), 0.f) * Radius;
	}

	bool MoveTo(AGSEnemyAIController& AIC, const FVector& Location)
	{
		EPathFollowingRequestResult::Type Result = AIC.MoveToLocation(Location, 50.f, false, /*bUsePathfinding*/ true, false, /*bCanStrafe*/ true);
		if (Result == EPathFollowingRequestResult::Failed)
		{
			Result = AIC.MoveToLocation(Location, 50.f, false, /*bUsePathfinding*/ false, false, true);
		}
		return Result != EPathFollowingRequestResult::Failed;
	}

	EStateTreeRunStatus StartAttackAbility(FStateTreeExecutionContext& Context, bool& bOutStarted, const FGameplayTag& AbilityTag)
	{
		bOutStarted = false;
		AGSEnemyAIController* AIC = GetController(Context);
		AGSEnemyCharacter* Enemy = GetEnemy(AIC);
		UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
		if (!ASC)
		{
			return EStateTreeRunStatus::Failed;
		}

		AIC->StopMovement();
		FGameplayAbilitySpec* Spec = FindAttackSpec(*ASC, AbilityTag);
		if (!Spec || !ASC->TryActivateAbility(Spec->Handle))
		{
			return EStateTreeRunStatus::Failed;
		}
		bOutStarted = true;
		return EStateTreeRunStatus::Running;
	}

	EStateTreeRunStatus TickAttackAbility(FStateTreeExecutionContext& Context, bool bStarted, const FGameplayTag& AbilityTag)
	{
		AGSEnemyCharacter* Enemy = GetEnemy(GetController(Context));
		UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
		if (!ASC || !bStarted)
		{
			return EStateTreeRunStatus::Failed;
		}
		const FGameplayAbilitySpec* Spec = FindAttackSpec(*ASC, AbilityTag);
		return Spec && Spec->IsActive() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Succeeded;
	}
}

// ---------------------------------------------------------------------------
// Move To Firing Range
// ---------------------------------------------------------------------------

EStateTreeRunStatus FGSStateTreeTask_MoveToFiringRange::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	Context.GetInstanceData(*this).RepathTimer = 0.f;
	return Tick(Context, 0.f);
}

EStateTreeRunStatus FGSStateTreeTask_MoveToFiringRange::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Enemy ? Enemy->GetEnemyData() : nullptr;
	if (!Enemy || !Target || !EnemyData)
	{
		return EStateTreeRunStatus::Failed;
	}

	const float Dist = FVector::Dist2D(Enemy->GetActorLocation(), Target->GetActorLocation());
	// Prompt 64: an attack that goes over cover (the Grenadier) needs no clear line.
	const bool bLineOfSight = !EnemyData->bRangedNeedsLineOfSight || GSEnemyTasks::HasLineOfSight(*Enemy, *Target);
	if (Dist <= EnemyData->PreferredRangeMax && bLineOfSight)
	{
		AIC->StopMovement();
		return EStateTreeRunStatus::Succeeded;
	}

	Data.RepathTimer -= DeltaTime;
	if (Data.RepathTimer <= 0.f || AIC->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		Data.RepathTimer = RepathInterval;

		// With sight, stop inside the preferred band; without it, keep closing in.
		const float Acceptance = bLineOfSight ? EnemyData->PreferredRangeMax * 0.8f : 200.f;
		if (AIC->MoveToActor(Target, Acceptance, false, true, false) == EPathFollowingRequestResult::Failed)
		{
			AIC->MoveToActor(Target, Acceptance, false, false, false);
		}
	}
	return EStateTreeRunStatus::Running;
}

void FGSStateTreeTask_MoveToFiringRange::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context))
	{
		AIC->StopMovement();
	}
}

// ---------------------------------------------------------------------------
// Ranged attack
// ---------------------------------------------------------------------------

EStateTreeRunStatus FGSStateTreeTask_RangedAttack::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	return GSEnemyTasks::StartAttackAbility(Context, Data.bStarted, GSGameplayTags::Ability_Attack_Ranged);
}

EStateTreeRunStatus FGSStateTreeTask_RangedAttack::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	return GSEnemyTasks::TickAttackAbility(Context, Data.bStarted, GSGameplayTags::Ability_Attack_Ranged);
}

void FGSStateTreeTask_RangedAttack::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// Leaving early (e.g. tree stopped): cancel the burst.
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(GSEnemyTasks::GetController(Context));
	if (UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr)
	{
		const FGameplayTagContainer Tags(GSGameplayTags::Ability_Attack_Ranged);
		ASC->CancelAbilities(&Tags);
	}
}

// ---------------------------------------------------------------------------
// Reposition
// ---------------------------------------------------------------------------

EStateTreeRunStatus FGSStateTreeTask_Reposition::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.Elapsed = 0.f;

	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Enemy ? Enemy->GetEnemyData() : nullptr;
	const UWorld* World = Enemy ? Enemy->GetWorld() : nullptr;
	if (!Enemy || !Target || !EnemyData || !World)
	{
		return EStateTreeRunStatus::Failed;
	}

	// Current bearing from the target, then step around it by a random angle (random side first).
	const FVector FromTarget = Enemy->GetActorLocation() - Target->GetActorLocation();
	const float CurrentYaw = FMath::RadiansToDegrees(FMath::Atan2(FromTarget.Y, FromTarget.X));
	const float Step = UGSRunRandom::FRandRange(Enemy, EnemyData->RepositionAngleMin, EnemyData->RepositionAngleMax);
	const float Radius = UGSRunRandom::FRandRange(Enemy, EnemyData->PreferredRangeMin, FMath::Max(EnemyData->PreferredRangeMin, EnemyData->PreferredRangeMax * 0.9f));
	const float Side = UGSRunRandom::RandBool(Enemy) ? 1.f : -1.f;

	for (const float Sign : { Side, -Side })
	{
		FVector Goal;
		if (GSEnemyTasks::ProjectToNav(*World, GSEnemyTasks::PointAroundTarget(*Target, CurrentYaw + Sign * Step, Radius), Goal)
			&& GSEnemyTasks::MoveTo(*AIC, Goal))
		{
			GSEnemyTasks::SetStrafing(*AIC, *Enemy, Target);
			return EStateTreeRunStatus::Running;
		}
	}

	// Nowhere to go: just shoot again.
	return EStateTreeRunStatus::Succeeded;
}

EStateTreeRunStatus FGSStateTreeTask_Reposition::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	const AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	const UGSEnemyData* EnemyData = Enemy ? Enemy->GetEnemyData() : nullptr;
	if (!EnemyData || !AIC->GetTargetActor())
	{
		return EStateTreeRunStatus::Failed;
	}

	Data.Elapsed += DeltaTime;
	if (Data.Elapsed >= EnemyData->RepositionMaxTime || AIC->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}

void FGSStateTreeTask_Reposition::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	if (AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC))
	{
		AIC->StopMovement();
		GSEnemyTasks::SetStrafing(*AIC, *Enemy, nullptr);
	}
}

// ---------------------------------------------------------------------------
// Back off
// ---------------------------------------------------------------------------

EStateTreeRunStatus FGSStateTreeTask_BackOff::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.Elapsed = 0.f;

	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Enemy ? Enemy->GetEnemyData() : nullptr;
	const UWorld* World = Enemy ? Enemy->GetWorld() : nullptr;
	if (!Enemy || !Target || !EnemyData || !World)
	{
		return EStateTreeRunStatus::Failed;
	}

	// Straight away from the target first, then angled escapes if that is blocked.
	const FVector FromTarget = Enemy->GetActorLocation() - Target->GetActorLocation();
	const float AwayYaw = FMath::RadiansToDegrees(FMath::Atan2(FromTarget.Y, FromTarget.X));
	for (const float Offset : { 0.f, 45.f, -45.f, 90.f, -90.f })
	{
		FVector Goal;
		if (GSEnemyTasks::ProjectToNav(*World, GSEnemyTasks::PointAroundTarget(*Target, AwayYaw + Offset, EnemyData->PreferredRangeMin), Goal)
			&& GSEnemyTasks::MoveTo(*AIC, Goal))
		{
			GSEnemyTasks::SetStrafing(*AIC, *Enemy, Target);
			return EStateTreeRunStatus::Running;
		}
	}
	return EStateTreeRunStatus::Succeeded;
}

EStateTreeRunStatus FGSStateTreeTask_BackOff::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	const AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	const AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Enemy ? Enemy->GetEnemyData() : nullptr;
	if (!EnemyData || !Target)
	{
		return EStateTreeRunStatus::Failed;
	}

	Data.Elapsed += DeltaTime;
	const float Dist = FVector::Dist2D(Enemy->GetActorLocation(), Target->GetActorLocation());
	if (Dist >= EnemyData->PreferredRangeMin * 0.9f || Data.Elapsed >= EnemyData->RetreatMaxTime
		|| AIC->GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}

void FGSStateTreeTask_BackOff::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	if (AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC))
	{
		AIC->StopMovement();
		GSEnemyTasks::SetStrafing(*AIC, *Enemy, nullptr);
	}
}

// ---------------------------------------------------------------------------
// Sniper (Prompt 65)
// ---------------------------------------------------------------------------

namespace GSSniperTasks
{
	/** How far inside the PreferredRangeMin..Max band a new spot is picked (so standing on it stays in the band). */
	constexpr float SniperSpotInset = 300.f;
	/** Tries near the current bearing first (within this many degrees either way), then anywhere around the target. */
	constexpr float SniperNearBearing = 60.f;
	constexpr int32 SniperNearTries = 16;
	constexpr int32 SniperAnyTries = 8;
	/** A spot's clear-line check starts this high above the ground (the sniper's shoulder). */
	constexpr float SniperSpotShoulderHeight = 160.f;

	bool IsInBand(const AGSEnemyCharacter& Enemy, const AActor& Target, const UGSEnemyData& Data)
	{
		const float Dist = FVector::Dist2D(Enemy.GetActorLocation(), Target.GetActorLocation());
		return Dist >= Data.PreferredRangeMin && Dist <= Data.PreferredRangeMax;
	}

	bool SpotHasClearLine(const UWorld& World, const FVector& Spot, const AGSEnemyCharacter& Enemy, const AActor& Target)
	{
		FCollisionObjectQueryParams Solid;
		Solid.AddObjectTypesToQuery(ECC_WorldStatic);
		Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GSSniperSpotLine), false, &Enemy);
		Params.AddIgnoredActor(&Target);
		return !World.LineTraceTestByObjectType(Spot + FVector(0.f, 0.f, SniperSpotShoulderHeight), Enemy.GetAimPoint(Target), Solid, Params);
	}
}

EStateTreeRunStatus FGSStateTreeTask_SniperPosition::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	using namespace GSSniperTasks;
	Context.GetInstanceData(*this).Elapsed = 0.f;

	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* Data = Enemy ? Enemy->GetEnemyData() : nullptr;
	const UWorld* World = Enemy ? Enemy->GetWorld() : nullptr;
	if (!Enemy || !Target || !Data || !World)
	{
		return EStateTreeRunStatus::Failed;
	}
	if (IsInBand(*Enemy, *Target, *Data) && Enemy->HasClearShotAt(*Target))
	{
		return EStateTreeRunStatus::Succeeded;
	}

	// A spot PreferredRangeMin..Max from the target (a little inside), near the current bearing first, with a clear line.
	const float RadiusMin = Data->PreferredRangeMin + SniperSpotInset;
	const float RadiusMax = FMath::Max(RadiusMin, Data->PreferredRangeMax - SniperSpotInset);
	const FVector FromTarget = Enemy->GetActorLocation() - Target->GetActorLocation();
	const float CurrentYaw = FMath::RadiansToDegrees(FMath::Atan2(FromTarget.Y, FromTarget.X));
	bool bHaveFallback = false;
	FVector Fallback = FVector::ZeroVector;
	for (int32 Try = 0; Try < SniperNearTries + SniperAnyTries; ++Try)
	{
		const float Yaw = Try < SniperNearTries ? CurrentYaw + UGSRunRandom::FRandRange(Enemy, -SniperNearBearing, SniperNearBearing)
			: UGSRunRandom::FRandRange(Enemy, -180.f, 180.f);
		const float Radius = UGSRunRandom::FRandRange(Enemy, RadiusMin, RadiusMax);
		FVector Spot;
		if (!GSEnemyTasks::ProjectToNav(*World, GSEnemyTasks::PointAroundTarget(*Target, Yaw, Radius), Spot))
		{
			continue;
		}
		const float Dist = FVector::Dist2D(Spot, Target->GetActorLocation());
		if (Dist < Data->PreferredRangeMin || Dist > Data->PreferredRangeMax)
		{
			continue;
		}
		if (SpotHasClearLine(*World, Spot, *Enemy, *Target))
		{
			if (GSEnemyTasks::MoveTo(*AIC, Spot))
			{
				return EStateTreeRunStatus::Running;
			}
			continue;
		}
		if (!bHaveFallback)
		{
			bHaveFallback = true;
			Fallback = Spot;
		}
	}
	// No spot with a clear line: at least get into the band; else stay and let the attack try.
	if (bHaveFallback && !IsInBand(*Enemy, *Target, *Data) && GSEnemyTasks::MoveTo(*AIC, Fallback))
	{
		return EStateTreeRunStatus::Running;
	}
	return EStateTreeRunStatus::Succeeded;
}

EStateTreeRunStatus FGSStateTreeTask_SniperPosition::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	const AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	const AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Enemy ? Enemy->GetEnemyData() : nullptr;
	if (!EnemyData || !Target)
	{
		return EStateTreeRunStatus::Failed;
	}
	Data.Elapsed += DeltaTime;
	if (AIC->GetMoveStatus() == EPathFollowingStatus::Idle || Data.Elapsed >= EnemyData->RepositionMaxTime)
	{
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}

void FGSStateTreeTask_SniperPosition::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	if (AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context))
	{
		AIC->StopMovement();
	}
}

EStateTreeRunStatus FGSStateTreeTask_SniperAttack::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.Elapsed = 0.f;
	Data.NoLineTime = 0.f;
	if (AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context))
	{
		AIC->StopMovement();
	}
	return Tick(Context, 0.f);
}

EStateTreeRunStatus FGSStateTreeTask_SniperAttack::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Enemy ? Enemy->GetEnemyData() : nullptr;
	UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr;
	if (!Target || !EnemyData || !ASC)
	{
		return EStateTreeRunStatus::Failed;
	}
	Data.Elapsed += DeltaTime;

	// No clear line for SniperRelocateTime: a new spot.
	Data.NoLineTime = Enemy->HasClearShotAt(*Target) ? 0.f : Data.NoLineTime + DeltaTime;
	if (Data.NoLineTime >= EnemyData->SniperRelocateTime)
	{
		return EStateTreeRunStatus::Succeeded; // ExitState cancels an aim in progress
	}

	FGameplayAbilitySpec* Spec = GSEnemyTasks::FindAttackSpec(*ASC, GSGameplayTags::Ability_Attack_Ranged);
	if (!Spec)
	{
		return EStateTreeRunStatus::Failed;
	}
	if (Spec->IsActive())
	{
		return EStateTreeRunStatus::Running; // aiming: the ability turns it
	}

	// Between shots: out of the range band -> a new spot; else face the target and aim again as soon as it may.
	if (Data.Elapsed >= MinTimeBeforeMoving && !GSSniperTasks::IsInBand(*Enemy, *Target, *EnemyData))
	{
		return EStateTreeRunStatus::Succeeded;
	}
	const FVector ToTarget = (Target->GetActorLocation() - Enemy->GetActorLocation()).GetSafeNormal2D();
	if (!ToTarget.IsNearlyZero())
	{
		Enemy->SetActorRotation(FMath::RInterpConstantTo(Enemy->GetActorRotation(), ToTarget.Rotation(), DeltaTime, TurnRate));
	}
	ASC->TryActivateAbility(Spec->Handle);
	return EStateTreeRunStatus::Running;
}

void FGSStateTreeTask_SniperAttack::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// Leaving (a new spot, backing off, the tree stopped): an aim in progress is dropped.
	AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(GSEnemyTasks::GetController(Context));
	if (UAbilitySystemComponent* ASC = Enemy ? Enemy->GetAbilitySystemComponent() : nullptr)
	{
		const FGameplayTagContainer Tags(GSGameplayTags::Ability_Attack_Ranged);
		ASC->CancelAbilities(&Tags);
	}
}

// ---------------------------------------------------------------------------
// Drone (Prompt 66)
// ---------------------------------------------------------------------------

namespace GSDroneTasks
{
	/** Directions tried, in degrees from the way it wants to go, when that way is blocked by something too tall. */
	constexpr float DroneTryOffsets[] = { 0.f, 40.f, -40.f, 80.f, -80.f, 120.f, -120.f };
	/** It keeps this far inside the map boundary's walls and below its ceiling. */
	constexpr float DroneBoundaryMargin = 400.f;
	constexpr float DroneCeilingMargin = 150.f;
	/** Vertical speed per cm off its height (it eases onto it). */
	constexpr float DroneClimbGain = 3.f;
	/** Horizontal speed per cm off its spot (it slows down as it arrives). */
	constexpr float DroneArriveGain = 1.5f;
	/** How often the drift may turn round, seconds (run stream). */
	constexpr float DroneFlipMin = 4.f;
	constexpr float DroneFlipMax = 9.f;
	/** Farther than this beyond its range it heads straight in (no drift). */
	constexpr float DroneApproachSlack = 300.f;
	/** It starts a burst only within PreferredRangeMax plus this. */
	constexpr float DroneAttackSlack = 500.f;

	/** The height its capsule centre wants over Point: the top of whatever is under it plus HoverHeight. */
	float NeededZ(const UWorld& World, const AGSEnemyCharacter& Drone, const UGSEnemyData& Data, const FVector& Point, float SearchTopZ)
	{
		float GroundZ = 0.f;
		if (AGSEnemyCharacter::FindGroundBelow(&World, FVector(Point.X, Point.Y, SearchTopZ), 0.f, GroundZ, &Drone))
		{
			return GroundZ + Data.HoverHeight;
		}
		return Point.Z; // nothing under it (off the map): keep the height it has
	}
}

EStateTreeRunStatus FGSStateTreeTask_DroneFly::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Drone = GSEnemyTasks::GetEnemy(AIC);
	const AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Drone ? Drone->GetEnemyData() : nullptr;
	if (!Drone || !Target || !EnemyData)
	{
		return EStateTreeRunStatus::Failed;
	}
	const FVector FromTarget = Drone->GetActorLocation() - Target->GetActorLocation();
	Data.OrbitAngle = FMath::RadiansToDegrees(FMath::Atan2(FromTarget.Y, FromTarget.X));
	Data.OrbitRadius = UGSRunRandom::FRandRange(Drone, EnemyData->PreferredRangeMin, FMath::Max(EnemyData->PreferredRangeMin, EnemyData->PreferredRangeMax));
	Data.DriftSign = UGSRunRandom::RollChance(Drone, 0.5f) ? 1.f : -1.f;
	Data.DriftFlipTimer = UGSRunRandom::FRandRange(Drone, GSDroneTasks::DroneFlipMin, GSDroneTasks::DroneFlipMax);
	Data.PlanTimer = 0.f;
	Data.SincePlan = 0.f;
	Data.DesiredVelocity = FVector::ZeroVector;
	return Tick(Context, 0.f);
}

EStateTreeRunStatus FGSStateTreeTask_DroneFly::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	using namespace GSDroneTasks;
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	AGSEnemyCharacter* Drone = GSEnemyTasks::GetEnemy(AIC);
	AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Drone ? Drone->GetEnemyData() : nullptr;
	UWorld* World = Drone ? Drone->GetWorld() : nullptr;
	UCharacterMovementComponent* Movement = Drone ? Drone->GetCharacterMovement() : nullptr;
	if (!Target || !EnemyData || !World || !Movement)
	{
		return EStateTreeRunStatus::Failed;
	}

	Data.SincePlan += DeltaTime;
	Data.PlanTimer -= DeltaTime;
	Data.DriftFlipTimer -= DeltaTime;
	if (Data.DriftFlipTimer <= 0.f)
	{
		Data.DriftSign = UGSRunRandom::RollChance(Drone, 0.5f) ? -Data.DriftSign : Data.DriftSign;
		Data.DriftFlipTimer = UGSRunRandom::FRandRange(Drone, DroneFlipMin, DroneFlipMax);
	}

	if (Data.PlanTimer <= 0.f)
	{
		Data.PlanTimer = PlanInterval;
		const float Elapsed = Data.SincePlan;
		Data.SincePlan = 0.f;

		const FVector Pos = Drone->GetActorLocation();
		const FVector TargetPos = Target->GetActorLocation();
		const float Radius = FMath::Max(Data.OrbitRadius, 100.f);
		const FVector FromTarget = Pos - TargetPos;
		const float Dist = FromTarget.Size2D();

		// Where it wants to be: on its circle round the target. Far out it heads straight in; on the circle it drifts round.
		if (Dist > Radius + DroneApproachSlack)
		{
			Data.OrbitAngle = FMath::RadiansToDegrees(FMath::Atan2(FromTarget.Y, FromTarget.X));
		}
		else
		{
			Data.OrbitAngle += Data.DriftSign * FMath::RadiansToDegrees(EnemyData->DriftSpeed / Radius) * Elapsed;
		}
		const float AngleRad = FMath::DegreesToRadians(Data.OrbitAngle);
		FVector Goal = TargetPos + FVector(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.f) * Radius;

		// Inside the map boundary's walls, under its ceiling, and no higher than MaxFlyHeight over the target's ground.
		float MaxZ = Pos.Z + 100000.f;
		float TargetGroundZ = TargetPos.Z;
		if (AGSEnemyCharacter::FindGroundBelow(World, TargetPos, 0.f, TargetGroundZ, Target))
		{
			MaxZ = TargetGroundZ + EnemyData->MaxFlyHeight;
		}
		if (const AGSMapBoundary* Boundary = AGSMapBoundary::Find(World))
		{
			const FBox Bounds = Boundary->GetPlayBounds();
			Goal.X = FMath::Clamp(Goal.X, Bounds.Min.X + DroneBoundaryMargin, Bounds.Max.X - DroneBoundaryMargin);
			Goal.Y = FMath::Clamp(Goal.Y, Bounds.Min.Y + DroneBoundaryMargin, Bounds.Max.Y - DroneBoundaryMargin);
			MaxZ = FMath::Min(MaxZ, Boundary->GetCeilingZ() - Drone->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - DroneCeilingMargin);
		}

		FVector ToGoal = Goal - Pos;
		ToGoal.Z = 0.f;
		const float HorizontalSpeed = FMath::Min(Movement->MaxFlySpeed, static_cast<float>(ToGoal.Size()) * DroneArriveGain);
		const FVector WantDir = ToGoal.GetSafeNormal();

		// Over low cover, round anything taller than it may climb: the height it needs here and a little ahead, along the
		// way it wants to go, else the nearest way round (drift side first).
		const float SearchTop = MaxZ + 200.f;
		const float HereZ = NeededZ(*World, *Drone, *EnemyData, Pos, SearchTop);
		float NeedZ = HereZ;
		FVector Dir = FVector::ZeroVector;
		if (WantDir.IsNearlyZero())
		{
			Dir = FVector::ZeroVector; // holding its spot
		}
		else
		{
			bool bFound = false;
			for (float Offset : DroneTryOffsets)
			{
				const FVector TryDir = WantDir.RotateAngleAxis(Offset * Data.DriftSign, FVector::UpVector);
				const FVector Ahead = Pos + TryDir * EnemyData->LookAhead;
				const float AheadZ = FMath::Max(HereZ, NeededZ(*World, *Drone, *EnemyData, Ahead, SearchTop));
				if (AheadZ <= MaxZ)
				{
					Dir = TryDir;
					NeedZ = AheadZ;
					bFound = true;
					break;
				}
			}
			if (!bFound)
			{
				Data.DriftSign = -Data.DriftSign; // boxed in this way: try the other way round next
			}
		}
		const float TargetZ = FMath::Min(NeedZ, MaxZ);
		const float ClimbSpeed = FMath::Max(EnemyData->ClimbSpeed, 1.f);
		const float VerticalSpeed = FMath::Clamp((TargetZ - static_cast<float>(Pos.Z)) * DroneClimbGain, -ClimbSpeed, ClimbSpeed);
		Data.DesiredVelocity = Dir * HorizontalSpeed + FVector(0.f, 0.f, VerticalSpeed);
	}

	// Fly: the planned velocity as movement input (flying mode: speed = input x MaxFlySpeed).
	const float MaxSpeed = FMath::Max(Movement->MaxFlySpeed, 1.f);
	const float Speed = Data.DesiredVelocity.Size();
	if (Speed > 1.f)
	{
		Drone->AddMovementInput(Data.DesiredVelocity / Speed, FMath::Min(Speed / MaxSpeed, 1.f));
	}

	// Face the target.
	const FVector ToTarget = (Target->GetActorLocation() - Drone->GetActorLocation()).GetSafeNormal2D();
	if (!ToTarget.IsNearlyZero())
	{
		Drone->SetActorRotation(FMath::RInterpConstantTo(Drone->GetActorRotation(), ToTarget.Rotation(), DeltaTime, TurnRate));
	}

	// Attack whenever it can: a clear line, in range, not attacking already (the burst ends with its 2.5 s wait).
	UAbilitySystemComponent* ASC = Drone->GetAbilitySystemComponent();
	FGameplayAbilitySpec* Spec = ASC ? GSEnemyTasks::FindAttackSpec(*ASC, GSGameplayTags::Ability_Attack_Ranged) : nullptr;
	if (Spec && !Spec->IsActive()
		&& FVector::DistSquared2D(Drone->GetActorLocation(), Target->GetActorLocation()) <= FMath::Square(EnemyData->PreferredRangeMax + DroneAttackSlack)
		&& Drone->HasClearShotAt(*Target))
	{
		ASC->TryActivateAbility(Spec->Handle);
	}
	return EStateTreeRunStatus::Running;
}

void FGSStateTreeTask_DroneFly::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	Context.GetInstanceData(*this).DesiredVelocity = FVector::ZeroVector;
}

// ---------------------------------------------------------------------------
// Target too close
// ---------------------------------------------------------------------------

bool FGSStateTreeCondition_TargetTooClose::TestCondition(FStateTreeExecutionContext& Context) const
{
	const AGSEnemyAIController* AIC = GSEnemyTasks::GetController(Context);
	const AGSEnemyCharacter* Enemy = GSEnemyTasks::GetEnemy(AIC);
	const AActor* Target = AIC ? AIC->GetTargetActor() : nullptr;
	const UGSEnemyData* EnemyData = Enemy ? Enemy->GetEnemyData() : nullptr;
	if (!EnemyData || !Target)
	{
		return false;
	}
	return FVector::DistSquared2D(Enemy->GetActorLocation(), Target->GetActorLocation()) < FMath::Square(EnemyData->RetreatRange);
}
