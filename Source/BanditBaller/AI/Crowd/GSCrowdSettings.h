// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataAsset.h"
#include "GSCrowdSettings.generated.h"

class UGameplayEffect;
class UMaterialInterface;
class UStaticMesh;

/**
 * Prompt 61h: one kind of light cop (DA_CrowdSettings Types: 0 = Beat Cop, 1 = Rusher). Its health and touch damage are
 * the base here x the difficulty curve of the round it belongs to.
 */
USTRUCT(BlueprintType)
struct FGSCrowdCopType
{
	GENERATED_BODY()

	/** Its name in run stats and gs.Spawn ("BeatCop", "Rusher"). */
	UPROPERTY(EditDefaultsOnly, Category = "Type")
	FName Name;

	UPROPERTY(EditDefaultsOnly, Category = "Type")
	FText DisplayName;

	/** Base health (x the round's health multiplier when it spawns). */
	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (ClampMin = "1"))
	float Health = 30.f;

	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (Units = "cm/s"))
	float Speed = 520.f;

	/** Each cop's speed is Speed x (1 +- this), rolled when it spawns. */
	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (ClampMin = "0", ClampMax = "0.9"))
	float SpeedVariance = 0.15f;

	/** Base touch damage (x the round's damage multiplier). */
	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (ClampMin = "0"))
	float TouchDamage = 12.f;

	/** Cash and XP per kill (cash x the combo's multiplier), flat like every enemy's. */
	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (ClampMin = "0"))
	int32 CashPerKill = 1;

	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (ClampMin = "0"))
	int32 XPPerKill = 1;

	/** First round it appears in a round's crowd (type 0 fills what the others leave). */
	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (ClampMin = "1"))
	int32 MinRound = 1;

	/** Its share of a round's crowd, rolled between these on the round's stream (ignored for type 0). */
	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (ClampMin = "0", ClampMax = "1"))
	float RoundShareMin = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Type", meta = (ClampMin = "0", ClampMax = "1"))
	float RoundShareMax = 0.f;

	// --- Look ---

	/** Drawn at this share of today's full cop; the hit capsule's height follows the drawn body. */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (ClampMin = "0.1"))
	float DrawScale = 0.85f;

	/** Width and depth on top of DrawScale (a lean body: < 1; the full Rusher's MeshScale is 0.85, 0.85, 1). */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (ClampMin = "0.1"))
	float WidthScale = 1.f;

	/** The hit capsule's radius. */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (ClampMin = "5", Units = "cm"))
	float HitRadius = 29.f;

	/** The merged body converted to a static mesh with the VAT UVs (SM_CrowdBeatCop, SM_CrowdRusher). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TObjectPtr<UStaticMesh> Mesh;

	/** Per-section materials (instances of M_CrowdVAT); empty = the mesh's own. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TArray<TObjectPtr<UMaterialInterface>> Materials;

	/** Masked copies (same order) for the fade after death (custom float 4). Empty = Materials (no fade). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	TArray<TObjectPtr<UMaterialInterface>> DyingMaterials;

	/** The baked loops' frames: the run, and the attack played within reach of the player. */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	int32 RunStartFrame = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	int32 RunEndFrame = 53;

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	int32 AttackStartFrame = 54;

	UPROPERTY(EditDefaultsOnly, Category = "Look")
	int32 AttackEndFrame = 84;

	/** The ground speed the run loop was authored at: the play rate is the cop's speed / this. */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (Units = "cm/s"))
	float AnimAuthoredSpeed = 600.f;
};

/**
 * The crowd's tuning (DA_CrowdSettings, set on BP_GSGameMode): light cops in UGSCrowdSubsystem.
 *
 * A light cop is not an actor: the subsystem keeps every cop in plain arrays, moves them along one flow field toward the
 * player, keeps them apart with a spatial grid and draws each type with one instanced static mesh whose material plays
 * baked loops (vertex animation textures). Since Prompt 61h every Beat Cop and Rusher in a round is a light cop.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSCrowdSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UGSCrowdSettings();

	/** Light cops a round sends (and the cap on light cops alive while it is the newest round). */
	int32 GetCopsForRound(int32 Round) const;

	/** Prompt 76: GetCopsForRound x (1 + StakesBonus), rounded (Raise the Stakes; 0 = the plain count). */
	int32 GetCopsForRound(int32 Round, float StakesBonus) const;

	const FGSCrowdCopType* GetType(int32 Index) const { return Types.IsValidIndex(Index) ? &Types[Index] : nullptr; }

	/** The type named Name (case-insensitive), or INDEX_NONE. Name is the code name ("BeatCop", "Rusher"). */
	int32 FindType(FName Name) const;

	/**
	 * Prompt 66e: the type whose on-screen name, without spaces, is SpawnName (case-insensitive; "Bouncer", "Runner"),
	 * or INDEX_NONE. gs.Spawn uses it.
	 */
	int32 FindTypeBySpawnName(const FString& SpawnName) const;

	// --- Types (Prompt 61h) ---

	/** 0 = Beat Cop (fills the rest of a round's crowd), 1 = Rusher. */
	UPROPERTY(EditDefaultsOnly, Category = "Types")
	TArray<FGSCrowdCopType> Types;

	// --- Rounds (Prompt 61h) ---

	/** Light cops per round (X = round, Y = cops): 50 in round 1, 500 in 10, 1,500 in 20, 3,000 from 30 on. */
	UPROPERTY(EditDefaultsOnly, Category = "Rounds")
	FRuntimeFloatCurve CopsByRound;

	/** A round's cops appear on walkable cells the flow field reaches this far from the player (off camera if possible). */
	UPROPERTY(EditDefaultsOnly, Category = "Rounds", meta = (Units = "cm"))
	float RoundSpawnRingMin = 3500.f;

	/**
	 * Prompt 76: at most this many of the rounds' light cops alive at once, whatever a round's count (Raise the Stakes can
	 * make a round bigger; the rest arrive as others die). The crowd cap is the newest round's count, up to this.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Rounds", meta = (ClampMin = "1"))
	int32 MaxRoundCopsAlive = 3000;

	UPROPERTY(EditDefaultsOnly, Category = "Rounds", meta = (Units = "cm"))
	float RoundSpawnRingMax = 6000.f;

	/** A cop farther than this from the player is moved to a fresh spot by the spawn rule (its health and round kept). */
	UPROPERTY(EditDefaultsOnly, Category = "Rounds", meta = (Units = "cm"))
	float LeftBehindDistance = 9000.f;

	/** How often the crowd looks for cops left behind. */
	UPROPERTY(EditDefaultsOnly, Category = "Rounds", meta = (ClampMin = "0.05", Units = "s"))
	float LeftBehindCheckInterval = 0.5f;

	// --- gs.Crowd.Hold (Prompt 61i, measuring) ---

	/** Share of Rushers among the cops gs.Crowd.Hold keeps alive (the rest are Beat Cops). */
	UPROPERTY(EditDefaultsOnly, Category = "Hold", meta = (ClampMin = "0", ClampMax = "1"))
	float HoldRusherShare = 0.3f;

	/** At most this many held cops placed in one frame (a refill after many kills spreads over a few frames). */
	UPROPERTY(EditDefaultsOnly, Category = "Hold", meta = (ClampMin = "1"))
	int32 HoldMaxPlacementsPerFrame = 400;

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

	/**
	 * Prompt 67b: the flow field reaches only this far (flat) from the player's cell; 0 = the whole grid. A cop on a cell
	 * it doesn't reach holds no direction and is left behind (moved near the player), like one past LeftBehindDistance.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "0", Units = "cm"))
	float FlowFieldRadius = 11000.f;

	/**
	 * Prompt 67b: the highest walkable surface looked for above the ground (low roofs and their ramps). One walkable height
	 * per cell: the top one, unless it can't be reached from the ground, then the ground under it.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "100", Units = "cm"))
	float MaxSurfaceHeight = 1300.f;

	/** Prompt 67b: the most a cop climbs or drops between neighbouring cells (a 28 degree ramp rises 53 cm a cell). */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "10", Units = "cm"))
	float MaxStepHeight = 80.f;

	/** Prompt 67b: a walkable surface may be at most this steep (degrees). */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "0", ClampMax = "80", Units = "deg"))
	float MaxSlopeAngle = 40.f;

	/**
	 * Prompt 67b: a cop and the player are on the same level when their feet are within this up or down. Only then does
	 * the cop touch the player, steer straight at them and stop by them (a cop under a roof edge takes the ramp instead).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Grid", meta = (ClampMin = "50", Units = "cm"))
	float SameLevelHeight = 220.f;

	// --- Steering ---

	/** Two cops' centres are kept at least this far apart. */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ClampMin = "10", Units = "cm"))
	float SeparationDistance = 70.f;

	/** Cops keep at least this far from the player's centre (the player walks through them; they don't block). */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (Units = "cm"))
	float PlayerKeepAway = 70.f;

	/** Inside this distance from the player a cop stops moving toward it. */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (Units = "cm"))
	float StopDistance = 90.f;

	/**
	 * Prompt 67b (spread): a cop within this of the player runs straight at its own aim point (beside the player, below)
	 * whenever nothing on the grid blocks the line, instead of following the flow field's cell chain. 0 = always the
	 * field. The flow field alone makes every cop from one area follow the same cells, so they come in single file.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ClampMin = "0", Units = "cm"))
	float DirectLineRange = 6000.f;

	/** How often each cop checks its straight line to the player (seconds; spread over the frames). */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ClampMin = "0.02", Units = "s"))
	float DirectLineCheckInterval = 0.2f;

	/**
	 * Prompt 67b (spread): each cop aims up to this far to one side of the player (its own fixed share, from its id), so
	 * the crowd arrives as a wide front and closes round the player instead of converging on one line. The offset shrinks
	 * to nothing over FlankFadeDistance as it closes in.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ClampMin = "0", Units = "cm"))
	float FlankSpread = 900.f;

	/** Within this of the player a cop's flank offset fades to nothing (it then runs at the player itself). */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ClampMin = "1", Units = "cm"))
	float FlankFadeDistance = 1500.f;

	/**
	 * Prompt 67b (spread): a cop about to walk into the one ahead steps to its own side (this share of the blocked speed)
	 * instead of only stopping, so a crowd flows round itself instead of queueing. 0 = the old behaviour.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ClampMin = "0", ClampMax = "2"))
	float SidestepStrength = 0.8f;

	/** How fast a cop's velocity turns toward the flow direction (cm/s per second). */
	UPROPERTY(EditDefaultsOnly, Category = "Steering")
	float Acceleration = 3000.f;

	/** How fast the drawn body turns to face where it goes. */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (ForceUnits = "deg"))
	float TurnRate = 720.f;

	/** A cop within this of the player (flat) and nearly still plays the attack loop instead of jogging on the spot. */
	UPROPERTY(EditDefaultsOnly, Category = "Steering", meta = (Units = "cm"))
	float AttackLoopDistance = 150.f;

	// --- gs.Crowd.Test ---

	UPROPERTY(EditDefaultsOnly, Category = "Spawning", meta = (Units = "cm"))
	float SpawnRingMin = 2000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Spawning", meta = (Units = "cm"))
	float SpawnRingMax = 6000.f;

	/** gs.Crowd.Test refuses more than this. */
	UPROPERTY(EditDefaultsOnly, Category = "Spawning", meta = (ClampMin = "1"))
	int32 MaxCops = 10000;

	// --- Trample (Prompt 83, the Trample item) ---

	/** The player tramples at this x their running speed (MoveSpeed) or more (a slide-hop chain, a ramp, a dash). */
	UPROPERTY(EditDefaultsOnly, Category = "Trample", meta = (ClampMin = "0"))
	float TrampleSpeedScale = 1.5f;

	/** Light guards whose centre is within this (flat) of the player's centre are trampled; a special within the same gap from its capsule's edge. */
	UPROPERTY(EditDefaultsOnly, Category = "Trample", meta = (ClampMin = "0", Units = "cm"))
	float TrampleRadius = 100.f;

	/** A trampled guard lies down this long: it doesn't move or touch the player. */
	UPROPERTY(EditDefaultsOnly, Category = "Trample", meta = (ClampMin = "0", Units = "s"))
	float KnockDownTime = 1.f;

	/** A trampled guard (or special) can't be trampled again for this long. */
	UPROPERTY(EditDefaultsOnly, Category = "Trample", meta = (ClampMin = "0", Units = "s"))
	float TrampleImmuneTime = 1.f;

	/** The knock-down look (no new bake): it tips over away from the player this far (deg) in KnockFallTime, lies, then stands up in the last KnockRiseTime. */
	UPROPERTY(EditDefaultsOnly, Category = "Trample", meta = (ClampMin = "0", ClampMax = "90", Units = "deg"))
	float KnockTipAngle = 80.f;

	UPROPERTY(EditDefaultsOnly, Category = "Trample", meta = (ClampMin = "0.01", Units = "s"))
	float KnockFallTime = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category = "Trample", meta = (ClampMin = "0.01", Units = "s"))
	float KnockRiseTime = 0.3f;

	// --- Touch damage ---

	/** A cop whose centre is within this (flat) of the player's centre touches the player. */
	UPROPERTY(EditDefaultsOnly, Category = "Touch", meta = (Units = "cm"))
	float TouchRange = 100.f;

	/** At most one hit from the whole crowd this often (the nearest touching cop's damage). */
	UPROPERTY(EditDefaultsOnly, Category = "Touch", meta = (Units = "s"))
	float TouchInterval = 0.5f;

	/** GE_Damage (SetByCaller Data.Damage), applied from the player's own ASC, so the usual damage order runs. */
	UPROPERTY(EditDefaultsOnly, Category = "Touch")
	TSubclassOf<UGameplayEffect> DamageEffect;

	// --- Look ---

	/** The body meshes face +Y; this turns them to face the way the cop moves (+X). */
	UPROPERTY(EditDefaultsOnly, Category = "Look", meta = (Units = "deg"))
	float MeshYawOffset = -90.f;

	/** gs.Crowd.Shadows overrides this (-1 = use this). */
	UPROPERTY(EditDefaultsOnly, Category = "Look")
	bool bCastShadows = true;

	// --- Combat (Prompt 61g) ---

	/** Chance that a crowd kill drops a health orb (full enemies use DA_CashSettings' own chance). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthOrbDropChance = 0.02f;

	/** Leech: every this many crowd kills heals the player's HealthOnKill once (a full enemy heals on every kill). */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "1"))
	int32 KillsPerLeechHeal = 10;

	/** A dead cop tips over in this time... */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.01", Units = "s"))
	float DeathFallTime = 0.35f;

	/** ...and has faded and is removed this long after it died. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat", meta = (ClampMin = "0.05", Units = "s"))
	float DeathFadeTime = 1.0f;

	// --- Drops in bulk (Prompt 61g) ---

	/** A crowd kill's cash / XP is added to a pile of its kind and round within this distance, else it starts a new pile. */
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
