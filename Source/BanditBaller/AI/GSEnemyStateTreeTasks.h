// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "StateTreeConditionBase.h"
#include "StateTreeTaskBase.h"
#include "GSEnemyStateTreeTasks.generated.h"

/*
 * Enemy StateTree tasks. They need no property bindings: each finds the AGSEnemyAIController
 * (the StateTree owner) and its pawn itself, so trees stay trivial to author.
 *
 *   Idle   (Wait For Target) --succeeded--> Chase
 *   Chase  (Chase Target)    --succeeded (in range)--> Attack, --failed--> Idle
 *   Attack (Melee Attack)    --completed--> Chase
 */

USTRUCT()
struct FGSStateTreeEmptyInstanceData
{
	GENERATED_BODY()
};

/** Running until the controller has a target, then Succeeded. */
USTRUCT(meta = (DisplayName = "GS Wait For Target", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_WaitForTarget : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeEmptyInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

USTRUCT()
struct FGSStateTreeChaseInstanceData
{
	GENERATED_BODY()

	/** Seconds until the move request is refreshed (target keeps moving). */
	UPROPERTY()
	float RepathTimer = 0.f;
};

/**
 * Moves to the target until within the enemy's AttackRange (Succeeded). Fails if the target is lost.
 * Falls back to direct movement if there is no navmesh path.
 */
USTRUCT(meta = (DisplayName = "GS Chase Target", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_ChaseTarget : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeChaseInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** How often the move target is refreshed while chasing. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	float RepathInterval = 0.4f;
};

USTRUCT()
struct FGSStateTreeAttackInstanceData
{
	GENERATED_BODY()

	UPROPERTY()
	bool bStarted = false;
};

/** Activates the enemy's Ability.Attack.Melee and stays Running until it ends (Succeeded). */
USTRUCT(meta = (DisplayName = "GS Melee Attack", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_MeleeAttack : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeAttackInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
};

// ---------------------------------------------------------------------------
// Ranged enemy
//
//   Idle  --succeeded--> Chase (Move To Firing Range) --succeeded--> Attack (Ranged Attack)
//   Attack --completed--> Reposition --completed--> Chase
//   Chase / Reposition --tick, Target Too Close--> Back Off --completed--> Attack
// ---------------------------------------------------------------------------

/**
 * Moves toward the target until within PreferredRangeMax with line of sight (Succeeded).
 * Without line of sight it keeps closing in. Fails if the target is lost.
 */
USTRUCT(meta = (DisplayName = "GS Move To Firing Range", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_MoveToFiringRange : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeChaseInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float RepathInterval = 0.4f;
};

/** Activates the enemy's Ability.Attack.Ranged (GA_EnemyFire) and stays Running until it ends. */
USTRUCT(meta = (DisplayName = "GS Ranged Attack", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_RangedAttack : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeAttackInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT()
struct FGSStateTreeMoveTimerInstanceData
{
	GENERATED_BODY()

	UPROPERTY()
	float Elapsed = 0.f;
};

/**
 * Strafes to a random reachable point around the target (RepositionAngleMin..Max around it, at
 * PreferredRangeMin..Max), facing the target. Succeeded on arrival or after RepositionMaxTime.
 */
USTRUCT(meta = (DisplayName = "GS Reposition Around Target", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_Reposition : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeMoveTimerInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

/**
 * Backpedals away from the target (facing it) toward PreferredRangeMin.
 * Succeeded once far enough, on arrival, or after RetreatMaxTime.
 */
USTRUCT(meta = (DisplayName = "GS Back Off From Target", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_BackOff : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeMoveTimerInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------
// Sniper (Prompt 65, ST_Sniper)
//
//   Idle --succeeded--> Position --succeeded--> Attack --completed--> Position
//   Position / Attack --tick, Target Too Close (RetreatRange)--> Back Off --completed--> Position
// ---------------------------------------------------------------------------

USTRUCT()
struct FGSStateTreeSniperPositionInstanceData
{
	GENERATED_BODY()

	UPROPERTY()
	float Elapsed = 0.f;
};

/**
 * Succeeded at once when the sniper is PreferredRangeMin..Max from the target with a clear line. Otherwise it walks to a
 * new spot in that band (a little inside it), near its current bearing from the target, with a clear line to the
 * target if one can be found (run stream); Succeeded on arrival, once in the band with a line, or after
 * RepositionMaxTime. Fails if the target is lost.
 */
USTRUCT(meta = (DisplayName = "GS Sniper Position", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_SniperPosition : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeSniperPositionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

USTRUCT()
struct FGSStateTreeSniperAttackInstanceData
{
	GENERATED_BODY()

	UPROPERTY()
	float Elapsed = 0.f;

	/** Seconds in a row with no clear line to the target. */
	UPROPERTY()
	float NoLineTime = 0.f;
};

/**
 * Stands and aims: starts the sniper's Ability.Attack.Ranged (GA_SniperShot) whenever it can (a clear line, the 3 s after
 * a shot over) and turns toward the target in between. Succeeded (to find a new spot) after SniperRelocateTime with no
 * clear line, or, between shots, once the target is outside PreferredRangeMin..Max. Fails if the target is lost.
 */
USTRUCT(meta = (DisplayName = "GS Sniper Attack", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_SniperAttack : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeSniperAttackInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** It checks the range band only after this long in the state (no state ping-pong). */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	float MinTimeBeforeMoving = 1.f;

	/** Turning toward the target between shots. */
	UPROPERTY(EditAnywhere, Category = "Parameter")
	float TurnRate = 360.f;
};

// ---------------------------------------------------------------------------
// Drone (Prompt 66, ST_Drone)
//
//   Idle --succeeded--> Fly --failed (target lost)--> Idle
// ---------------------------------------------------------------------------

USTRUCT()
struct FGSStateTreeDroneFlyInstanceData
{
	GENERATED_BODY()

	/** Where round the target it wants to be (degrees, from the target). */
	UPROPERTY()
	float OrbitAngle = 0.f;

	/** How far from the target it holds (PreferredRangeMin..Max, rolled on the run stream). */
	UPROPERTY()
	float OrbitRadius = 1250.f;

	/** +1 / -1: which way it drifts round the target. */
	UPROPERTY()
	float DriftSign = 1.f;

	/** Seconds until the drift may turn round (run stream). */
	UPROPERTY()
	float DriftFlipTimer = 5.f;

	/** Seconds until the next steering plan. */
	UPROPERTY()
	float PlanTimer = 0.f;

	/** Seconds since the last plan (the drift moves by this much). */
	UPROPERTY()
	float SincePlan = 0.f;

	/** The planned velocity (cm/s), fed to the movement every frame. */
	UPROPERTY()
	FVector DesiredVelocity = FVector::ZeroVector;
};

/**
 * The Drone's whole behaviour: it flies (CharacterMovement's flying mode, no NavMesh) to PreferredRangeMin..Max from the
 * target and drifts round it at DriftSpeed, its capsule centre HoverHeight above whatever is under it and under a point
 * LookAhead ahead (so it rises over low cover before it gets there). Anything it would have to climb above MaxFlyHeight to
 * clear, it steers round. It stays inside the map boundary and under its ceiling, turns to face the target, and starts its
 * Ability.Attack.Ranged (GA_EnemyFire: the beep and flashing light, then the burst) whenever it has a clear line and isn't
 * attacking already. Plans every PlanInterval. Fails if the target is lost.
 */
USTRUCT(meta = (DisplayName = "GS Drone Fly", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeTask_DroneFly : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeDroneFlyInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float PlanInterval = 0.1f;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float TurnRate = 360.f;
};

/** True when the target is closer than the enemy's RetreatRange. */
USTRUCT(meta = (DisplayName = "GS Target Too Close", Category = "BanditBaller|Enemy"))
struct BANDITBALLER_API FGSStateTreeCondition_TargetTooClose : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FGSStateTreeEmptyInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};
