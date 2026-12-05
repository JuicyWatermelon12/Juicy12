// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSMeshAttachment.h"
#include "GSEnemyData.generated.h"

class UAnimInstance;
class UGameplayEffect;
class UGSAbilitySet;
class UGSWeaponData;
class UMaterialInterface;
class UNiagaraSystem;
class USkeletalMesh;
class USoundBase;
class UStateTree;
class UStaticMesh;
class UUserWidget;

/**
 * Everything that defines one enemy type (DA_Enemy_*): stats, look, abilities, AI and reward.
 * AGSEnemyCharacter applies it on spawn.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSEnemyData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy")
	FText DisplayName;

	// --- Stats (written to UGSAttributeSet on spawn) ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "1"))
	float MaxHealth = 60.f;

	/** Base walk speed (cm/s). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0", Units = "cm/s"))
	float MoveSpeed = 520.f;

	/** +/- fraction applied randomly per spawn so groups spread out (0.15 = +/-15%). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0", ClampMax = "0.9"))
	float MoveSpeedVariance = 0.15f;

	/** Damage attribute (multiplier on attack damage). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stats", meta = (ClampMin = "0"))
	float DamageMultiplier = 1.f;

	// --- Look ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TSubclassOf<UAnimInstance> AnimClass;

	/**
	 * Material per body slot, by the mesh's slot name (SK_LowPolyBody: Skin, Top, Trousers, Shoes, Gloves, Headwear).
	 * Each needs a "TelegraphAmount" scalar parameter (M_LowPoly has one) for the attack wind-up glow.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TMap<FName, TObjectPtr<UMaterialInterface>> SlotMaterials;

	/** Fallback for slots with no SlotMaterials entry (unset = the mesh's own material). Needs "TelegraphAmount" too. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UMaterialInterface> BodyMaterial;

	/**
	 * Props worn or held on the body (a cap, a baton), the same struct the player uses (FGSMeshAttachment). A ranged
	 * enemy's gun comes from Weapon->Mesh instead, so it isn't listed here.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TArray<FGSMeshAttachment> MeshAttachments;

	/**
	 * Prompt 66: a static mesh body instead of the skeletal Mesh (the Drone), centred on the capsule and facing +X. Its
	 * material slots get SlotMaterials like the skeletal body's (TelegraphAmount on every slot).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UStaticMesh> StaticBodyMesh;

	/**
	 * Prompt 66: the wind-up glow flashes this many times a second instead of holding steady (0 = steady, every walking
	 * type). The Drone's red light.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0", Units = "Hz"))
	float TelegraphFlashRate = 0.f;

	/** Scale of the body mesh (and its props): e.g. (0.85, 0.85, 1) for a lean build. The capsule doesn't change. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	FVector MeshScale = FVector(1.f);

	/**
	 * Prompt 61h: scale of the capsule (radius and half height), with the body kept standing on its bottom. A bigger body
	 * (MeshScale 1.1) needs a matching capsule, since a living enemy is hit on its capsule (Prompt 60). 1 = the class's.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.1"))
	float CapsuleScale = 1.f;

	/** Health bar shown above the head after taking damage (WBP_EnemyHealthBar). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Look")
	TSubclassOf<UUserWidget> HealthBarWidgetClass;

	// --- Abilities / AI ---

	/** Abilities (e.g. GA_MeleeAttack) granted on spawn. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UGSAbilitySet> AbilitySet;

	/** Behavior run by AGSEnemyAIController (ST_BeatCop). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UStateTree> StateTree;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0", Units = "cm"))
	float SightRadius = 2500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0", Units = "cm"))
	float LoseSightRadius = 3000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AI", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float PeripheralVisionAngle = 70.f;

	// --- Melee attack (GA_MeleeAttack) ---

	/** Start attacking when the target is within this distance (center to center). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0", Units = "cm"))
	float AttackRange = 170.f;

	/** Damage per hit, before the Damage multiplier. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0"))
	float AttackDamage = 12.f;

	/** Telegraph time before the hit lands. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0", Units = "s"))
	float AttackWindUp = 0.55f;

	/** Pause after the hit before the enemy acts again. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0", Units = "s"))
	float AttackRecovery = 0.6f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "1", Units = "cm"))
	float AttackSweepRadius = 70.f;

	/** How far in front of the enemy the sweep reaches. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0", Units = "cm"))
	float AttackSweepDistance = 130.f;

	/**
	 * Prompt 63 (the Heavy): a ground slam instead of the forward sweep. > 0 = the slam's radius: when the wind-up starts a
	 * ground marker (AGSGroundMarker) appears SlamForwardOffset in front toward the target and stays put; when it ends
	 * every player inside takes AttackDamage. 0 = the normal sweep (every other type).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0", Units = "cm"))
	float SlamRadius = 0.f;

	/** How far in front of the enemy (toward its target) the slam's circle is centred. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0", Units = "cm"))
	float SlamForwardOffset = 200.f;

	/** A player counts as inside the circle within this height of its centre (up or down). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee", meta = (ClampMin = "0", Units = "cm"))
	float SlamMaxHeightDifference = 200.f;

	bool HasGroundSlam() const { return SlamRadius > 0.f; }

	// --- Riot shield (Prompt 62: the Shield; UGSEnemyShieldComponent) ---

	/**
	 * The shield's health (x the round's health multiplier, like the body). 0 = no shield (every other type). While it is
	 * up, the rifle and pistol, the Floating Gun, Razor Cards, the Lucky Coin and the Tomahawk that arrive inside the
	 * front arc hit the shield instead of the body; area damage, Piercing Rounds and hits from outside the arc get through.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "0"))
	float ShieldHealth = 0.f;

	/** The arc the shield covers, centred on where the enemy faces (120 = 60 degrees each side). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "0", ClampMax = "360", Units = "Degrees"))
	float ShieldArc = 120.f;

	/** While the shield is up the enemy turns toward its target at most this fast (so the player can get round it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "1", Units = "DegreesPerSecond"))
	float ShieldTurnRate = 120.f;

	/** Which of MeshAttachments is the shield (it drops off when the shield breaks). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield")
	TObjectPtr<UStaticMesh> ShieldMesh;

	/** Once the shield breaks the enemy fights like this type (its speed and its melee values): the full Beat Cop. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield")
	TObjectPtr<UGSEnemyData> ShieldBrokenData;

	/** A spark where a stopped hit lands on the shield (pooled one-shot, GSEffects). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield")
	TObjectPtr<UNiagaraSystem> ShieldHitEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "0"))
	float ShieldHitEffectScale = 0.15f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield")
	TObjectPtr<USoundBase> ShieldHitSound;

	/** Plays where the shield breaks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield")
	TObjectPtr<UNiagaraSystem> ShieldBreakEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "0"))
	float ShieldBreakEffectScale = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield")
	TObjectPtr<USoundBase> ShieldBreakSound;

	/** The dropped shield lies on the ground this long, then it is removed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shield", meta = (ClampMin = "0", Units = "s"))
	float ShieldDropLifetime = 5.f;

	bool HasShield() const { return ShieldHealth > 0.f; }

	// --- Ranged attack (GA_EnemyFire) + ranged AI ---

	/**
	 * A ranged type: counts toward a generated wave's ranged share (DA_WaveSettings MaxRangedShare). Set it on every
	 * type that attacks from range (the Patrol Officer; later the Grenadier, Sniper and Drone).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged")
	bool bRanged = false;

	/**
	 * Gun (same data type as player weapons): Damage, FireRateRPM (within a burst), HipSpread, Range, mesh, effects, and
	 * the projectile each shot fires (ProjectileSpeed, look).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged")
	TObjectPtr<UGSWeaponData> Weapon;

	/** Shots aim this far above the target's capsule centre (its chest), where it is when the shot is fired. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (Units = "cm"))
	float AimHeightOffset = 35.f;

	/** Closest distance the enemy likes to fight from. Reposition points are picked between Min and Max. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", Units = "cm"))
	float PreferredRangeMin = 1500.f;

	/** Starts shooting once within this distance and with line of sight. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", Units = "cm"))
	float PreferredRangeMax = 2500.f;

	/** Backs off when the target gets closer than this. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", Units = "cm"))
	float RetreatRange = 800.f;

	/** Max time spent backing off before shooting anyway. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", Units = "s"))
	float RetreatMaxTime = 1.5f;

	/** Aim telegraph (laser + body glow) before the burst. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", Units = "s"))
	float AimTelegraphTime = 0.4f;

	/** Prompt 66: plays at the enemy when the aim telegraph starts (the Drone's beep). Unset = silent (the Patrol Officer). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged")
	TObjectPtr<USoundBase> AimTelegraphSound;

	/** Shots per burst; spacing comes from Weapon->FireRateRPM. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "1"))
	int32 BurstCount = 4;

	/** Pause after a burst before the enemy repositions. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", Units = "s"))
	float BurstRecovery = 0.5f;

	/** Reposition: angle (around the target) moved per reposition, min..max. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float RepositionAngleMin = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float RepositionAngleMax = 60.f;

	/** Give up on a reposition move after this long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged", meta = (ClampMin = "0", Units = "s"))
	float RepositionMaxTime = 2.5f;

	/**
	 * Material for the aim laser (unlit, emissive, with an "Intensity" scalar). Since Prompt 65 the laser shows only during
	 * a sniper aim (it follows the target, then holds the locked line); unset = no laser.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged")
	TObjectPtr<UMaterialInterface> AimLaserMaterial;

	/**
	 * Prompt 64: the ranged AI (ST_PatrolOfficer) attacks only with a clear line to the target. Off for an attack that goes
	 * over cover (the Grenadier's lob): it attacks once inside PreferredRangeMax, line or not.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ranged")
	bool bRangedNeedsLineOfSight = true;

	// --- Grenade (Prompt 64: the Grenadier; GA_GrenadeThrow) ---

	/**
	 * The blast's radius, and the warning circle's (AGSGroundMarker). 0 = no grenade (every other type). The grenade is
	 * lobbed at the ground where the target stands at the throw (no lead), the circle appears there at once and fills for
	 * GrenadeFuseTime; the grenade lands after GrenadeFlightTime and explodes when the fuse is up. Players only.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0", Units = "cm"))
	float GrenadeRadius = 0.f;

	/** Damage to a player inside the circle with nothing solid between them and the grenade (x the Damage attribute). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0"))
	float GrenadeDamage = 25.f;

	/** At most one throw this often. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0.1", Units = "s"))
	float GrenadeInterval = 4.f;

	/** It throws only at a target within this distance (flat). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0", Units = "cm"))
	float GrenadeRange = 2200.f;

	/** Seconds in the air (AGSLobbedThrow). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0.05", Units = "s"))
	float GrenadeFlightTime = 1.f;

	/** Seconds from the throw to the blast: the circle's fill time. At least the flight time (it lies there for the rest). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0.05", Units = "s"))
	float GrenadeFuseTime = 1.5f;

	/** The arc's apex above the straight line from the hand to the landing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0", Units = "cm"))
	float GrenadeArcHeight = 350.f;

	/** A player counts as inside the circle within this height of its centre (up or down), like the Heavy's slam. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0", Units = "cm"))
	float GrenadeMaxHeightDifference = 200.f;

	/** The thrower stands still this long after a throw. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0", Units = "s"))
	float GrenadeRecovery = 0.6f;

	/** The thrown grenade (its own materials). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade")
	TObjectPtr<UStaticMesh> GrenadeMesh;

	/** Drawn bigger than life so it can be followed in the air. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade")
	FVector GrenadeScale = FVector(2.5f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (Units = "DegreesPerSecond"))
	float GrenadeSpinRate = 540.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade")
	TObjectPtr<USoundBase> GrenadeThrowSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade")
	TObjectPtr<UNiagaraSystem> GrenadeBlastEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade", meta = (ClampMin = "0"))
	float GrenadeBlastEffectScale = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Grenade")
	TObjectPtr<USoundBase> GrenadeBlastSound;

	bool HasGrenade() const { return GrenadeRadius > 0.f; }

	// --- Sniper aim (Prompt 65: the Sniper; GA_SniperShot, ST_Sniper) ---

	/**
	 * Seconds the laser follows the target, with a clear line, before it locks. 0 = no sniper aim (every other type). A
	 * broken line while following starts the aim over. Then the laser locks (stops following, turns bright and flashes,
	 * with SniperLockSound) for SniperLockTime, then one shot (Weapon: its projectile, damage and range) flies along the
	 * locked line. Players only; the shot passes through enemies and light cops.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0", Units = "s"))
	float SniperFollowTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0", Units = "s"))
	float SniperLockTime = 0.4f;

	/** After a shot it waits this long before it aims again. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0", Units = "s"))
	float SniperShotCooldown = 3.f;

	/** With no clear line to the target this long it moves to a new spot (PreferredRangeMin..Max from the target). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0", Units = "s"))
	float SniperRelocateTime = 3.f;

	/** The laser's thickness while it follows, and once it has locked. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0.1", Units = "cm"))
	float SniperLaserThickness = 6.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0.1", Units = "cm"))
	float SniperLockedLaserThickness = 10.f;

	/** The laser material's "Intensity" while it follows, and at the peak of the locked flash. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0"))
	float SniperLaserIntensity = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0"))
	float SniperLockedLaserIntensity = 80.f;

	/** Flashes a second while locked. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper", meta = (ClampMin = "0", Units = "Hz"))
	float SniperFlashRate = 10.f;

	/** Plays at the sniper when the laser locks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sniper")
	TObjectPtr<USoundBase> SniperLockSound;

	bool HasSniperAim() const { return SniperFollowTime > 0.f; }

	// --- Flying (Prompt 66: the Drone; ST_Drone's GS Drone Fly task) ---

	/**
	 * A flying enemy: CharacterMovement's flying mode, no NavMesh. It keeps its capsule centre HoverHeight above whatever is
	 * under it (and under a point ahead, so it rises over low cover in time), holds PreferredRangeMin..Max from the target
	 * and drifts round it at DriftSpeed. Its capsule ignores pawns (it never bumps the player or other enemies); walls, the
	 * map boundary and its ceiling still stop it. It starts its Ability.Attack.Ranged whenever it has a clear line.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flying")
	bool bFlying = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flying", meta = (ClampMin = "0", Units = "cm"))
	float HoverHeight = 300.f;

	/** The flying body's capsule (round: radius = half height for a ball). Replaces the class's capsule and CapsuleScale. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flying", meta = (ClampMin = "1", Units = "cm"))
	float FlyingCapsuleRadius = 35.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flying", meta = (ClampMin = "1", Units = "cm"))
	float FlyingCapsuleHalfHeight = 35.f;

	/** How fast it drifts round the target once it holds its range. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flying", meta = (ClampMin = "0", Units = "cm/s"))
	float DriftSpeed = 150.f;

	/** Up and down speed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flying", meta = (ClampMin = "1", Units = "cm/s"))
	float ClimbSpeed = 400.f;

	/**
	 * The highest it climbs, above the ground under the target. Something it would need to climb higher than this to clear
	 * (a tower, a landmark) it flies round instead. Never above the map ceiling either.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flying", meta = (ClampMin = "0", Units = "cm"))
	float MaxFlyHeight = 1200.f;

	/** How far ahead it looks for cover to rise over or go round. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Flying", meta = (ClampMin = "0", Units = "cm"))
	float LookAhead = 400.f;

	bool IsFlying() const { return bFlying; }

	// --- Death blast (Prompt 66: the Drone explodes when it is shot down) ---

	/**
	 * > 0: when it dies it explodes at once: every enemy and light cop within this radius (flat) and DeathBlastMaxHeight up
	 * or down takes DeathBlastDamage, from the killer's ASC (a player's kill: the blast's kills are the player's too). The
	 * player is never hurt. Its body is hidden (no ragdoll). 0 = no blast (every walking type).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DeathBlast", meta = (ClampMin = "0", Units = "cm"))
	float DeathBlastRadius = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DeathBlast", meta = (ClampMin = "0"))
	float DeathBlastDamage = 20.f;

	/** GE_Damage (SetByCaller Data.Damage), the full enemies' damage path; light cops take DamageCop with the same numbers. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DeathBlast")
	TSubclassOf<UGameplayEffect> DeathBlastDamageEffect;

	/** Reach up or down from the body (it flies 3 m up: enough to reach the ground under it). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DeathBlast", meta = (ClampMin = "0", Units = "cm"))
	float DeathBlastMaxHeight = 400.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DeathBlast")
	TObjectPtr<UNiagaraSystem> DeathBlastEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DeathBlast", meta = (ClampMin = "0"))
	float DeathBlastEffectScale = 0.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DeathBlast")
	TObjectPtr<USoundBase> DeathBlastSound;

	bool HasDeathBlast() const { return DeathBlastRadius > 0.f; }

	// --- Wave budget (generated waves past the last DT_Waves row) ---

	/** Budget points this enemy costs when the wave director buys a generated wave. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0.1"))
	float SpawnCost = 1.f;

	/** First round this enemy may appear in a generated wave. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "1"))
	int32 MinRound = 1;

	/**
	 * Pack size (Prompt 61): a wave buys this type PackMin..PackMax at a time (SpawnCost each; the size is rolled on the
	 * round's own wave stream). A pack spawns together around one spawn-ring point and is one arrival in the round's
	 * steady spawn stream. 1 / 1 = a single enemy.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "1"))
	int32 PackMin = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "1"))
	int32 PackMax = 1;

	/** A pack's members are placed this far around its spawn point (on the NavMesh). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0", Units = "cm"))
	float PackSpread = 160.f;

	/**
	 * At most this many of this type alive at once (spawns showing their telegraph count too), every open round
	 * together; 0 = no limit. A wave whose next arrival is this type waits for room, like the alive cap.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0"))
	int32 MaxAliveOfType = 0;

	/**
	 * Prompt 61c: a generated wave never has more than this share of this type, by count (0 = no limit). It works like
	 * the ranged cap and together with it: a pick (or a pack) that would go over the share isn't bought and the budget
	 * goes to the other types; a pack is cut to fit, and if the share leaves room for fewer than PackMin, no pack is
	 * bought. DT_Waves rows are not limited.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxWaveShare = 0.f;

	bool HasWaveShareLimit() const { return MaxWaveShare > 0.f && MaxWaveShare < 1.f; }

	/**
	 * Prompt 65: this type's own spawn ring around the player (the Sniper: 30-45 m), for wave arrivals and gs.Spawn.
	 * 0 / 0 = DA_SpawnSettings' ring (every other type).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0", Units = "cm"))
	float SpawnRingMin = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spawning", meta = (ClampMin = "0", Units = "cm"))
	float SpawnRingMax = 0.f;

	int32 GetPackMin() const { return FMath::Max(1, PackMin); }
	int32 GetPackMax() const { return FMath::Max(GetPackMin(), PackMax); }
	bool IsPackType() const { return GetPackMax() > 1; }
	/** The least a wave can spend on one arrival of this type (a pack of PackMin). */
	float GetMinArrivalCost() const { return SpawnCost * GetPackMin(); }

	// --- Reward / death ---

	/** Cash awarded on kill (read by the cash system via OnEnemyKilled). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0"))
	int32 CashValue = 10;

	/** XP granted to the killing player right away (x their XPGain attribute). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0"))
	int32 XPValue = 10;

	/** Prompt 63: health orbs dropped on every death, on top of the usual health orb chance (the Heavy: 1). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0"))
	int32 GuaranteedHealthOrbs = 0;

	/** Seconds the ragdoll stays before the actor is destroyed (DA_WaveSettings MaxCorpses can remove it sooner). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reward", meta = (ClampMin = "0", Units = "s"))
	float CorpseLifetime = 5.f;

	// --- Performance (Prompt 60: 100 alive). None of these changes how the enemy behaves or looks up close. ---

	/**
	 * While alive, the body mesh has no collision and its physics bodies don't follow the animation. The capsule takes
	 * every hit already (player shots trace Visibility, which the CharacterMesh profile ignores); the ragdoll gets its
	 * bodies from the current pose at death.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Performance")
	bool bMeshCollisionOnlyWhenDead = true;

	/** Off screen, skip the pose update (nothing is drawn; gameplay doesn't read the body's bones). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Performance")
	bool bSkipPoseWhenOffScreen = true;

	/** Unreal's animation update rate optimization: bodies that are small on screen (far away) update less often. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Performance")
	bool bAnimUpdateRateOptimizations = true;

	/** The capsule sends no overlap events (nothing listens to an enemy's overlaps; melee hits use a query). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Performance")
	bool bNoCapsuleOverlapEvents = true;
};
