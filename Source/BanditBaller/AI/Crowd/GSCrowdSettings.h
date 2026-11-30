// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSCrowdSettings.generated.h"

class UGameplayEffect;
class UGSEnemyData;
class UMaterialInterface;
class UStaticMesh;

/**
 * Prompt 61f crowd test: tuning for the light cops of UGSCrowdSubsystem (DA_CrowdSettings, set on BP_GSGameMode).
 *
 * A light cop is not an actor: the subsystem keeps every cop in plain arrays, moves them along one flow field toward the
 * player, keeps them apart with a spatial grid and draws them all with one instanced static mesh whose material plays a
 * baked run loop (a vertex animation texture). This is a test of how many this PC can run; it isn't the game's enemy.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSCrowdSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// --- Grid and flow field ---

	/** Flow-field / walkable grid cell size. The town (300 x 300 m) at 1 m is 90,000 cells. */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "25", Units = "cm"))
	float CellSize = 100.f;

	/** A cop's radius: a cell is blocked if anything solid is within this of any point of the cell. */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "5", Units = "cm"))
	float AgentRadius = 35.f;

	/** Height band above the ground checked for obstacles (curbs and slabs below it don't block). */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (Units = "cm"))
	float ObstacleCheckMinHeight = 30.f;

	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (Units = "cm"))
	float ObstacleCheckMaxHeight = 170.f;

	/** The flow field is rebuilt when the player moves into another cell, at most this often... */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "0", Units = "s"))
	float FlowRebuildMinInterval = 0.1f;

	/** ...and at least this often anyway. */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "0.05", Units = "s"))
	float FlowRebuildInterval = 0.5f;

	// --- Steering ---

	/** Speed source: the Beat Cop's MoveSpeed and MoveSpeedVariance (520 cm/s +-15%). */
	UPROPERTY(EditDefaultsOnly, Category = "Steering")
	TObjectPtr<UGSEnemyData> SpeedFrom;

	/** Used if SpeedFrom is unset. */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (Units = "cm/s"))
	float FallbackSpeed = 520.f;

	/** Two cops' centres are kept at least this far apart. */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ClampMin = "10", Units = "cm"))
	float SeparationDistance = 70.f;

	/** Cops keep at least this far from the player's centre (the player walks through them; they don't block). */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (Units = "cm"))
	float PlayerKeepAway = 70.f;

	/** Inside this distance from the player a cop stops moving toward it. */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (Units = "cm"))
	float StopDistance = 90.f;

	/** How fast a cop's velocity turns toward the flow direction (cm/s per second). */
	UPROPERTY(EditDefaultsOnly, Category = "Steering")
	float Acceleration = 3000.f;

	/** How fast the drawn body turns to face where it goes. */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ForceUnits = "deg"))
	float TurnRate = 720.f;

	// --- Spawning ---

	UPROPERTY(EditDefaultsOnly, Category = "Spawning", meta = (Units = "cm"))
	float SpawnRingMin = 2000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Spawning", meta = (Units = "cm"))
	float SpawnRingMax = 6000.f;

	/** gs.Crowd.Test refuses more than this. */
	UPROPERTY(EditDefaultsOnly, Category = "Spawning", meta = (ClampMin = "1"))
	int32 MaxCops = 10000;

	// --- Touch damage (the only combat in the test) ---

	/** A cop whose centre is within this (flat) of the player's centre touches the player. */
	UPROPERTY(EditDefaultsOnly, Category = "Touch", meta = (Units = "cm"))
	float TouchRange = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Touch")
	float TouchDamage = 12.f;

	/** At most one hit from the whole crowd this often. */
	UPROPERTY(EditDefaultsOnly, Category = "Touch", meta = (Units = "s"))
	float TouchInterval = 0.5f;

	/** GE_Damage (SetByCaller Data.Damage), applied from the player's own ASC, so the usual damage order runs. */
	UPROPERTY(EditDefaultsOnly, Category = "Touch")
	TSubclassOf<UGameplayEffect> DamageEffect;

	// --- Look ---

	/** The merged Beat Cop (body, cap and baton) converted to a static mesh with the VAT UVs (SM_CrowdBeatCop). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UStaticMesh> Mesh;

	/** Per-section materials (instances of M_CrowdVAT); empty = the mesh's own. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TArray<TObjectPtr<UMaterialInterface>> Materials;

	/** The baked run loop's frames in the VAT (from DA_CrowdBeatCop_VAT's Animations[0]). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	int32 AnimStartFrame = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	int32 AnimEndFrame = 0;

	/** The ground speed the run loop was authored at: a cop's play rate is its speed / this. */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (Units = "cm/s"))
	float AnimAuthoredSpeed = 600.f;

	/** The body mesh faces +Y; this turns it to face the way the cop moves (+X). */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (Units = "deg"))
	float MeshYawOffset = -90.f;

	/** gs.Crowd.Shadows overrides this (-1 = use this). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	bool bCastShadows = true;

	/** Prompt 61g: a light cop is drawn at this share of today's cop (the hit capsule follows the drawn body). */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (ClampMin = "0.1"))
	float DrawScale = 0.85f;

	/** Masked copies of Materials (same order) used while a dead cop falls over and fades (custom float 4 = fade 0..1). Empty = Materials (no fade). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TArray<TObjectPtr<UMaterialInterface>> DyingMaterials;

	// --- Combat (Prompt 61g) ---

	/** Health per light cop (in the crowd's arrays; a light cop has no ability system). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "1"))
	float Health = 30.f;

	/** The hit capsule's radius; its half height is the drawn body's (mesh bounds x DrawScale). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "5", Units = "cm"))
	float HitRadius = 29.f;

	/** Cash per kill (x the kill combo's multiplier, rounded), flat like every enemy's. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0"))
	int32 CashPerKill = 1;

	/** XP per kill (gained when the XP is picked up). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0"))
	int32 XPPerKill = 1;

	/** Chance that a crowd kill drops a health orb (full enemies use DA_CashSettings' own chance). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthOrbDropChance = 0.02f;

	/** Leech: every this many crowd kills heals the player's HealthOnKill once (a full enemy heals on every kill). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "1"))
	int32 KillsPerLeechHeal = 10;

	/** The kill's type name in the run stats. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	FName KillTypeName = TEXT("LightCop");

	/** A dead cop tips over in this time... */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.01", Units = "s"))
	float DeathFallTime = 0.35f;

	/** ...and has faded and is removed this long after it died. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.05", Units = "s"))
	float DeathFadeTime = 1.0f;

	// --- Drops in bulk (Prompt 61g) ---

	/** A crowd kill's cash / XP is added to a pile of its kind within this distance, else it starts a new pile. */
	UPROPERTY(EditDefaultsOnly, Category = "Drops", meta = (Units = "cm"))
	float PileMergeRadius = 200.f;

	/** At most this many cash piles on the ground; past it a drop goes to the nearest pile. */
	UPROPERTY(EditDefaultsOnly, Category = "Drops", meta = (ClampMin = "1"))
	int32 MaxCashPiles = 300;

	/** At most this many XP piles on the ground; past it a drop goes to the nearest pile. */
	UPROPERTY(EditDefaultsOnly, Category = "Drops", meta = (ClampMin = "1"))
	int32 MaxXPPiles = 300;

	/** A pile is drawn at its look's scale x the cube root of its value, at most this. */
	UPROPERTY(EditDefaultsOnly, Category = "Drops", meta = (ClampMin = "1"))
	float MaxPileScale = 3.f;

	// --- Damage numbers (Prompt 61g) ---

	/** At most this many crowd damage numbers on screen (the oldest goes first). */
	UPROPERTY(EditDefaultsOnly, Category = "Numbers", meta = (ClampMin = "1"))
	int32 MaxDamageNumbers = 60;
};
