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
};
