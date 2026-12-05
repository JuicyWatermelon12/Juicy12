// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "GSProjectile.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;
class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

/** Why a projectile went back to the pool. */
enum class EGSProjectileEnd : uint8
{
	HitTarget,
	HitWorld,
	Expired,
	Released
};

/** Everything one shot needs (UGSProjectileSubsystem::FireProjectile). */
struct FGSProjectileLaunch
{
	FVector Start = FVector::ZeroVector;
	/** Unit direction of travel. */
	FVector Direction = FVector::ForwardVector;
	float Speed = 6000.f;
	float Lifetime = 0.75f;
	float Radius = 8.f;
	/** Damage per hit, already x the shooter's Damage attribute (a critical hit is rolled when it lands). */
	float Damage = 0.f;
	/** The player whose damage this is (crit chance, effect context: kills are theirs). */
	TWeakObjectPtr<UAbilitySystemComponent> SourceASC;
	TSubclassOf<UGameplayEffect> DamageEffect;
	/** Damage.Source.* tag added to the damage spec (run stats by source). */
	FGameplayTag DamageSource;
	/** Look and impact effect. */
	TObjectPtr<UStaticMesh> Mesh;
	TObjectPtr<UMaterialInterface> Material;
	FVector Scale = FVector(0.12f);
	TObjectPtr<UNiagaraSystem> ImpactEffect;
	FVector ImpactEffectScale = FVector(0.25f);

	/**
	 * Homing (optional): the projectile turns toward this actor's center by at most HomingTurnRate degrees a second,
	 * keeping its speed. If the target dies or goes away first, it flies on straight. No target = straight from the start.
	 */
	TWeakObjectPtr<AActor> HomingTarget;
	/** Prompt 61g: or a light cop (UGSCrowdSubsystem id; INDEX_NONE = none). Dropped when it dies. */
	int32 HomingCrowdId = INDEX_NONE;
	float HomingTurnRate = 0.f;

	/** Cosmetic spin around the projectile's own up axis (degrees a second; a thrown card). */
	float SpinRate = 0.f;

	/**
	 * An enemy's shot (GA_EnemyFire): it hits only living players (and world geometry, which stops it), passes through
	 * every other pawn and target (enemies, target dummies), and never rolls a critical hit. SourceASC is the enemy's.
	 */
	bool bEnemyShot = false;

	/** Played where it hits the player or the world (optional). */
	TObjectPtr<USoundBase> ImpactSound;

	/** Living targets it passes through without hitting (the Lucky Coin: enemies a flip already hit). Optional. */
	TArray<TWeakObjectPtr<AActor>> IgnoredTargets;
	/** Light cops it passes through (Prompt 61g; the Lucky Coin). */
	TArray<int32> IgnoredCrowdIds;

	/**
	 * Optional: called once when the flight ends by hitting a target, hitting the world or expiring (not when a new run
	 * releases it), after the damage and after it went back to the pool. HitActor is the target hit (null otherwise), HitCrowdId the light cop hit (INDEX_NONE otherwise).
	 * The Lucky Coin bounces from here.
	 */
	TFunction<void(EGSProjectileEnd Reason, AActor* HitActor, int32 HitCrowdId, const FVector& Where)> OnFinished;
};

/**
 * A pooled projectile (the Floating Gun's bullets, Razor Cards' cards). Owned by UGSProjectileSubsystem; never placed.
 *
 * Flies straight at a fixed speed (or homes in on a target, turning at a limited rate, then straight once the target is
 * dead), sweeping a small sphere each tick against world geometry (WorldStatic /
 * WorldDynamic) and pawns. It passes through player pawns, dead targets, pickups (no collision) and the map boundary
 * (its own object type isn't queried). The first living target with an ability system takes the damage (GE_Damage from
 * the shooter's ASC, with its own critical-hit roll), then the projectile goes back to the pool; world geometry also
 * stops it, and it expires after its lifetime. Pauses with the game (world tick).
 *
 * Server only. TODO(co-op): not replicated (single-player first); clients need to see projectiles in M6.
 */
UCLASS(NotPlaceable)
class BANDITBALLER_API AGSProjectile : public AActor
{
	GENERATED_BODY()

public:
	AGSProjectile();

	virtual void Tick(float DeltaSeconds) override;

	/** Take it out of the pool and fly. */
	void Launch(const FGSProjectileLaunch& InLaunch);

	/** Back to the pool (hidden, no tick). */
	void Deactivate();

	bool IsActiveProjectile() const { return bActive; }
	/** An enemy's shot in flight (FGSProjectileLaunch::bEnemyShot). */
	bool IsEnemyShot() const { return bActive && Params.bEnemyShot; }
	FVector GetVelocity() const { return Velocity; }
	UStaticMeshComponent* GetMesh() const { return Mesh; }

	/** Where the last flight ended (tests). */
	FVector GetEndLocation() const { return EndLocation; }

	/** The actor it is homing in on (null when it flies straight: no homing, or the target died). */
	AActor* GetHomingTarget() const { return Params.HomingTarget.Get(); }
	/** The actor the current / last flight hit (null if it hit nothing living). */
	AActor* GetLastHitActor() const { return LastHitActor.Get(); }
	/** The light cop the current / last flight hit (INDEX_NONE if none; Prompt 61g). */
	int32 GetLastHitCrowdId() const { return LastHitCrowdId; }
	/** The light cop it is homing in on (INDEX_NONE if none). */
	int32 GetHomingCrowdId() const { return Params.HomingCrowdId; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:
	/** A hit worth stopping on: a living, non-player target with an ability system, or world geometry. */
	bool HandleHit(const FHitResult& Hit);
	/** bEnemyShot: a living player takes the damage, world geometry stops it, every other pawn / target is passed. */
	bool HandleEnemyShotHit(const FHitResult& Hit, AActor* Actor, const FVector& Where);
	void Finish(EGSProjectileEnd Reason, const FVector& Where);
	/** Turn the velocity toward the homing target (or drop the target if it is dead / gone). */
	void UpdateHoming(float DeltaSeconds);

	TWeakObjectPtr<AActor> LastHitActor;
	int32 LastHitCrowdId = INDEX_NONE;
	/** Prompt 61g: a light cop entered this tick (it has no collision: the crowd's capsules). */
	bool HandleCrowdHit(int32 CopId, const FVector& Where);

	FGSProjectileLaunch Params;
	FVector Velocity = FVector::ZeroVector;
	float Age = 0.f;
	bool bActive = false;
	FVector EndLocation = FVector::ZeroVector;
};
