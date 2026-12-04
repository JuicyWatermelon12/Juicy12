// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "GSCrowdSubsystem.generated.h"

class AActor;
class APlayerController;
class UAbilitySystemComponent;
class UGSCrowdSettings;
class UInstancedStaticMeshComponent;

/**
 * Prompt 61g: one hit on a light cop (UGSCrowdSubsystem::DamageCop). It carries the same numbers a GE_Damage spec carries
 * for a full enemy, so the same hit gives the same result on both.
 */
struct FGSCrowdHit
{
	/** The player whose hit this is (the kill is theirs). */
	TWeakObjectPtr<UAbilitySystemComponent> SourceASC;
	/** The spec's Data.Damage: already x the player's Damage attribute and the crit multiplier. */
	float Amount = 0.f;
	/** The spec's Data.Critical: 0 normal, 1 critical, 2 triple. */
	uint8 CritLevel = 0;
	/** The spec's Damage.Source.* tag (run stats by source). */
	FGameplayTag SourceTag;
	/** Where the damage number shows (unset = above the cop). */
	TOptional<FVector> Location;
};

/** Where a line or sphere first entered a light cop's capsule. */
struct FGSCrowdQueryHit
{
	int32 Id = INDEX_NONE;
	/** Distance along the line from its start. */
	float Distance = 0.f;
	FVector Location = FVector::ZeroVector;
};

/** Averages of one gs.Crowd.Stats window (all times in ms per frame). */
struct FGSCrowdStatsWindow
{
	int32 Frames = 0;
	double Seconds = 0.0;
	double FrameAvg = 0.0, FrameP95 = 0.0, FrameMax = 0.0;
	double GameAvg = 0.0, RenderAvg = 0.0, GPUAvg = 0.0;
	double GameP95 = 0.0, RenderP95 = 0.0, GPUP95 = 0.0;
	double FlowAvg = 0.0, FlowMax = 0.0, SeparationAvg = 0.0, MoveAvg = 0.0, InstancesAvg = 0.0, TotalAvg = 0.0;
	double FlowRebuildsPerSecond = 0.0;
	/** Prompt 67b: the average time of one flow-field rebuild in the window (ms). */
	double FlowPerRebuild = 0.0;
	double AliveAvg = 0.0, InViewAvg = 0.0;
	int64 MemoryBytes = 0;

	// Prompt 61i: combat.
	double KillsPerSecond = 0.0, HitsPerSecond = 0.0;
	double SpecialsAvg = 0.0, CashPilesAvg = 0.0, XPPilesAvg = 0.0, NumbersAvg = 0.0, EffectsAvg = 0.0;
	/** Per-bucket ms per frame (GSFrameProfile): the bucket's whole time and the crowd queries inside it. */
	TArray<double> BucketMs, BucketQueryMs;
	double QueryOtherMs = 0.0;
	int64 ProcessMemoryBytes = 0;
	/** Light cops and specials alive every 5 s of the window. */
	FString Timeline;
	/** Every frame over 33 ms, and the slowest frames, one line each. */
	int32 FramesOver33 = 0;
	FString SlowFrames;

	FString ToString() const;
	/** The Prompt 61i lines (combat, buckets, timeline, slow frames). */
	FString DescribeCombat() const;
};

/**
 * The crowd: thousands of light cops in one manager (no actor, movement component, AI, ASC or skeletal mesh per cop).
 * Since Prompt 61h every Beat Cop and Rusher of a round is one of them (the wave director sends them, SpawnRoundCops).
 *
 * - Walkable grid (built once per map on first use): a cell is blocked if anything solid (WorldStatic / WorldDynamic, not
 *   pawns) is within AgentRadius of it between ObstacleCheckMin/MaxHeight, or it is outside the map boundary. Since Prompt
 *   67b every cell has one walkable height: its top surface up to MaxSurfaceHeight (a low roof, a ramp) if that joins the
 *   ground by steps of at most MaxStepHeight, else the ground under it; anything that doesn't join the ground is blocked.
 * - Flow field: a bucket-queue Dijkstra (costs 10 / 14, no corner cutting, steps of at most MaxStepHeight) from the
 *   player's cell, out to FlowFieldRadius (Prompt 67b), rebuilt when the player changes cell (at most every
 *   FlowRebuildMinInterval) and every FlowRebuildInterval. A cop steps toward its cheapest neighbour cell; a cop on a cell
 *   the field doesn't reach is left behind and moved near the player.
 * - Each frame (one loop each, single-threaded): a spatial hash on the same grid, steering (no velocity into a cop or the
 *   player in front, a stop near the player), separation (overlaps pushed apart), movement that never enters a blocked
 *   cell, ground height from the grid, facing from the velocity.
 * - Touch damage: one hit from the whole crowd at most every TouchInterval, the nearest touching cop's damage, with
 *   GE_Damage from the player's own ASC (god mode and the rest of the damage order apply as for any hit).
 * - Every cop has a type (DA_CrowdSettings Types) and a round (0 = none: gs.Spawn, gs.Crowd.Test). Its health and touch
 *   damage are its type's x its round's difficulty multipliers; its kills, cash, XP and damage count for its round.
 * - Drawing: one UInstancedStaticMeshComponent per type; its material plays the baked loops (run, attack) from
 *   per-instance custom data (TimeOffset, PlayRate, StartFrame, EndFrame: the AnimToTexture auto-play layout).
 *
 * TODO(co-op): single-player only (one target player, server world, nothing replicated).
 */
UCLASS()
class BANDITBALLER_API UGSCrowdSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGSCrowdSubsystem* Get(const UObject* WorldContextObject);

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override;
	virtual bool IsTickableWhenPaused() const override { return true; } // only to keep the stats window and the drawing alive; the simulation itself stops while paused
	virtual TStatId GetStatId() const override;

	/** gs.Crowd.Test: replace the round-less cops with Count new Beat Cops in the spawn ring around Player's pawn (0 removes them). Returns how many were placed. */
	int32 SpawnCrowd(APlayerController* Player, int32 Count);

	/** Tests: replace the round-less cops with cops of Type at these points (points on blocked cells are skipped). Returns how many were placed. */
	int32 SpawnCrowdAt(APlayerController* Player, const TArray<FVector>& Locations, int32 Type = 0);

	/** Remove every cop (and their instances). */
	void ClearCrowd();

	/** A new run: use Settings and build the walkable grid now if it isn't (so the first round doesn't pay for it). */
	void PrepareForRun(const UGSCrowdSettings* InSettings);

	// --- Rounds (Prompt 61h) ---

	/**
	 * The wave director: place cops of these types for Round on walkable cells the flow field reaches, RoundSpawnRingMin..Max
	 * from the player (off camera where there are enough cells), with Stream. Returns how many were placed, from the front
	 * of Types (the rest found no cell).
	 */
	int32 SpawnRoundCops(APlayerController* Player, int32 Round, TConstArrayView<uint8> Types, FRandomStream& Stream);

	/** gs.Spawn BeatCop / Rusher: Count cops of Type around the player by the round spawn rule, in no round. */
	int32 SpawnCopsOfType(APlayerController* Player, int32 Type, int32 Count);

	/** Remove (no kill, no pay) every living cop of Round; Round < 0 = of every round (not the round-less ones). */
	int32 RemoveCopsOfRound(int32 Round);

	/** Living cops of a round (round 0 = the round-less ones). */
	int32 GetAliveInRound(int32 Round) const { const int32* N = AliveByRound.Find(Round); return N ? *N : 0; }
	/** Living cops of every round (the round-less ones not counted): the director's cap. */
	int32 GetNumRoundCops() const { return NumRoundCops; }
	int32 GetCopRound(int32 Id) const;
	int32 GetCopType(int32 Id) const;
	float GetCopTouchDamage(int32 Id) const;
	/** Its own speed (its type's x its rolled variance). */
	float GetCopSpeed(int32 Id) const;
	/** 0 = running, 1 = the attack loop (within reach of the player). */
	int32 GetCopAnimState(int32 Id) const;
	/** Times a cop left behind was moved to a fresh spot. */
	int32 GetRelocations() const { return Relocations; }
	/** Tests: put a cop somewhere (it stays a living cop with its health and round). */
	bool SetCopLocationForTest(int32 Id, const FVector& Location);

	// --- gs.Crowd.Hold (Prompt 61i, measuring) ---

	/**
	 * Keep Count light cops alive around Player (HoldRusherShare Rushers, the rest Beat Cops), at the health and touch damage
	 * of Round. Every cop that dies is replaced by the round spawn rule. Held cops are round 0 (in no round's enemies left).
	 * A lower count removes the extra ones, another round replaces them all, 0 turns it off and removes them.
	 */
	void SetHold(APlayerController* Player, int32 Count, int32 Round = 1);
	bool IsHolding() const { return HoldCount > 0; }
	int32 GetHoldCount() const { return HoldCount; }
	int32 GetHoldRound() const { return HoldRound; }
	/** Held cops placed since the hold started (refills included). */
	int32 GetHoldPlaced() const { return HoldPlaced; }
	/** Hits light cops have taken (DamageCop calls that removed health). */
	int32 GetCrowdHits() const { return CrowdHits; }

	/** gs.Crowd.Stats Seconds: sample Seconds of real time, then log one line (and keep it for GetLastStatsWindow). 0 = log a snapshot now. */
	void StartStatsWindow(float Seconds);
	bool IsSampling() const { return bSampling; }
	const FGSCrowdStatsWindow& GetLastStatsWindow() const { return LastWindow; }
	FString DescribeSnapshot() const;

	/**
	 * gs.Crowd.RunRoute (Prompt 67b, measuring): hold Player's move input toward each point in turn (world, cm), looping, for
	 * Seconds (game time); the camera faces the way they run. Straight lines: the points must see each other.
	 */
	void StartRunRoute(APlayerController* Player, const TArray<FVector2D>& Points, float Seconds);
	bool IsRunningRoute() const { return RoutePlayer.IsValid(); }

	/** gs.Crowd.RunCircle: hold Player's move input along a circle of RadiusCm for Seconds (game time); the camera keeps looking at the crowd. */
	void StartRunCircle(APlayerController* Player, float Seconds, float RadiusCm);
	/** Turn Player's camera toward the crowd's centre (gs.Crowd.Look). */
	void LookAtCrowd(APlayerController* Player, float Pitch = -35.f);

	// --- Combat (Prompt 61g) ---

	/**
	 * The crowd's damage function, the light cops' GE_Damage: lowers the cop's Health by Hit.Amount, counts the health
	 * removed for the run's damage by source, shows the damage number and, at 0, kills the cop for the player through
	 * AGSGameMode::HandleCrowdKill. Returns the health removed (0 for a dead or unknown cop).
	 */
	float DamageCop(int32 Id, const FGSCrowdHit& Hit);

	/** Kill a cop outright for Killer (gs.KillAll). */
	bool KillCop(int32 Id, AActor* Killer);

	/** Kill every living cop for Killer (gs.KillAll). Returns how many. */
	int32 KillAllCops(AActor* Killer);

	/**
	 * Area attacks: between BeginAreaHit and EndAreaHit, non-critical crowd hits add up to one damage number at Center
	 * (critical hits still show their own). Nests; the outermost End shows the total.
	 */
	void BeginAreaHit(const FVector& Center);
	void EndAreaHit();

	// --- Trample (Prompt 83) ---

	/** The cop lies knocked down by a trample right now (doesn't move or touch the player). */
	bool IsCopKnockedDown(int32 Id) const;
	/** Trample frames that hit something this world, light guards and specials trampled in them (tests, gs.Crowd.Stats). */
	int32 GetTrampleCount() const { return TrampleCount; }
	int32 GetTrampledCops() const { return TrampledCops; }
	int32 GetTrampledSpecials() const { return TrampledSpecials; }

	bool IsCopAlive(int32 Id) const;
	/** The hit capsule's centre (half its height above the feet). */
	bool GetCopCenter(int32 Id, FVector& OutCenter) const;
	FVector GetCopVelocity(int32 Id) const;
	float GetCopHealth(int32 Id) const;
	int32 GetCopIndex(int32 Id) const { return IdToIndex.IsValidIndex(Id) ? IdToIndex[Id] : INDEX_NONE; }
	int32 GetCopId(int32 Index) const { return Ids.IsValidIndex(Index) ? Ids[Index] : INDEX_NONE; }
	/** The hit capsule of a type (default: the Beat Cop's). */
	float GetHitRadius(int32 Type = 0) const;
	float GetHitHalfHeight(int32 Type = 0) const;
	/** A cop's own hit capsule half height (its type's). */
	float GetCopHalfHeight(int32 Id) const;

	/**
	 * The nearest living cop whose capsule (inflated by Radius: 0 = a line) the segment Start -> End enters, skipping
	 * Ignore. False if none.
	 */
	bool TraceCops(const FVector& Start, const FVector& End, float Radius, const TArray<int32>* Ignore, FGSCrowdQueryHit& OutHit);

	/** Living cops whose capsule centre is within Radius (3D) of Center. */
	void GatherInSphere(const FVector& Center, float Radius, TArray<int32>& OutIds);

	/** Living cops whose capsule centre is within Radius of Center measured flat, and within MaxHeightDifference up or down. */
	void GatherInCylinder(const FVector& Center, float Radius, float MaxHeightDifference, TArray<int32>& OutIds);

	/** Living cops whose capsule centre is within Range (3D) of From, appended as (distance squared, id). Not sorted. */
	void GatherInRange(const FVector& From, float Range, TArray<TPair<float, int32>>& Out);

	/** Tests: stop the cops moving (touch damage, deaths and drawing go on). */
	void SetFrozenForTest(bool bFrozen) { bFrozenForTest = bFrozen; }

	/** Dead cops still falling over and fading. */
	int32 GetNumDying() const { return Dying.Num(); }
	int32 GetCopsKilled() const { return CopsKilled; }

	// --- Read access (tests, stats) ---
	/** Living cops (a cop killed this frame is no longer counted). */
	int32 GetNumCops() const { return Positions.Num() - NumDeadPending; }
	/** Living cops of a type. */
	int32 GetNumCopsOfType(int32 Type) const;
	TConstArrayView<FVector> GetPositions() const { return Positions; }
	/** Instances of every type (the living cops' drawing). */
	int32 GetNumInstances() const;
	bool IsGridBuilt() const { return GridW > 0 && GridBuildRow >= GridH; }
	bool IsWalkable(const FVector& Location) const;
	int32 GetFlowRebuilds() const { return FlowRebuilds; }
	/** Flow-field cost from Location's cell to the player's cell (10 per straight step), or -1 if unreachable / off the grid. */
	int32 GetFlowCost(const FVector& Location) const;
	int32 GetTouchHits() const { return TouchHits; }
	double GetLastTouchHitTime() const { return LastTouchTime; }
	float GetLastTouchDamage() const { return LastTouchDamage; }
	/** Prompt 78: while the crowd applies its touch hit, the id of the light cop that landed it (the nearest touching); else INDEX_NONE. */
	int32 GetTouchHitCopId() const { return TouchHitCopId; }
	const UGSCrowdSettings* GetSettings() const { return Settings; }

	// --- Heights and the bounded flow field (Prompt 67b) ---

	/** The walkable height of Location's cell (false if it is off the grid or blocked). */
	bool GetCellHeight(const FVector& Location, float& OutZ) const;
	/** Cells whose walkable height is above the ground (roofs and ramps). */
	int32 GetRaisedCells() const { return RaisedCells; }
	/** The live flow field's costs per cell (MAX_int32 = unreached). */
	TConstArrayView<int32> GetFlowCosts() const { return FlowCost; }
	/** Location's cell index, or INDEX_NONE. */
	int32 GetCellIndexAt(const FVector& Location) const { int32 X, Y; return CellOf(Location, X, Y) ? CellIndex(X, Y) : INDEX_NONE; }
	/** Time of the last flow-field rebuild (ms). */
	double GetLastFlowBuildMs() const { return LastFlowBuildMs; }
	/** Tests: build the walkable grid again now (geometry was added), and the flow field with it. */
	void RebuildGridForTest();
	/** Tests: the flow costs from Target's cell out to RadiusCm (0 = the whole grid) into OutCosts, without touching the live field. */
	void ComputeFlowCostsForTest(const FVector& Target, float RadiusCm, TArray<int32>& OutCosts);
	/** A type's living instances (default: the Beat Cop's). */
	UInstancedStaticMeshComponent* GetInstances(int32 Type = 0) const;
	int64 GetMemoryBytes() const;

private:
	/** Settings, grid and drawing ready (no flow field rebuild unless it is missing or stale). */
	bool EnsureReady(APlayerController* Player);
	/** EnsureReady plus a fresh flow field from the player's cell. */
	bool Prepare(APlayerController* Player);
	bool BuildGrid();
	/** Prompt 61h: the grid in parts (PrepareForRun starts it; the tick builds a few rows a frame during the countdown). */
	bool BeginGridBuild();
	void BuildGridRows(int32 MaxRows);
	void EnsureDrawActor();
	void ResetCrowdArrays(int32 Reserve);
	/** Health and touch for a cop of Type in Round (round 0 = the newest round's multipliers, or ScaleRound's if > 0). */
	void AddCop(const FVector& Location, FRandomStream& Stream, int32 Type, int32 Round, int32 ScaleRound = 0);
	/** gs.Crowd.Hold: top the round-less cops up to HoldCount (a frame's worth at most). */
	void UpdateHold();
	/** A free walkable spot by the round spawn rule (false if none was found). */
	bool FindRoundSpot(const FVector& Center, FRandomStream& Stream, FVector& OutLocation) const;
	void RebuildInstances();
	/** Remove the living cops whose Round matches (Round < 0: every round > 0; bRoundless: round 0 only). */
	int32 RemoveCopsWhere(TFunctionRef<bool(int32 Index)> Pred);
	void RelocateLeftBehind(const FVector& PlayerLocation, double Now);

	void RebuildFlowField(int32 TargetCell);
	/** Dijkstra from TargetCell into Cost (which must hold MAX_int32 everywhere), out to RadiusCells (<= 0: everywhere); appends every cell it sets to Touched. */
	void ComputeFlow(int32 TargetCell, int32 RadiusCells, int32* Cost, TArray<int32>& Touched);
	/** Prompt 67b: every row is traced; pick each cell's walkable height and block what doesn't join the ground. */
	void FinishGrid();
	/** Label the cells joined to each other by steps (Labels: component per cell, INDEX_NONE = blocked); returns the largest component's label. */
	int32 LabelComponents(TArray<int32>& Labels) const;
	/** A cop may step from cell A to its neighbour B (B free, the height change at most MaxStepHeight; A blocked = any height). */
	FORCEINLINE bool CanStep(int32 A, int32 B) const
	{
		return Walkable[B] != 0 && (Walkable[A] == 0 || FMath::Abs(GroundZ[A] - GroundZ[B]) <= StepHeight);
	}
	/** Feet height at P inside cell C, smoothed between the cell centres a cop can step between (ramps). */
	float SurfaceZAt(const FVector2D& P, int32 C) const;
	void UpdateRunRoute();
	void BuildSpatialHash();
	void StepSimulation(float Dt, const FVector& PlayerLocation);
	void UpdateInstances(const FVector& PlayerLocation);
	void ApplyTouchDamage(double Now);
	/** Dead cops leave the living arrays and instances (swap-removed) and start falling over (killed ones only). */
	void CompactDead(double Now);
	void UpdateDying(double Now);
	void EnsureDyingActor();
	void EnsureHash();
	float CopHalfHeightAt(int32 Index) const;
	float CopRadiusAt(int32 Index) const;
	float CopsCenterZ(int32 Index) const { return Positions[Index].Z + CopHalfHeightAt(Index); }
	/** Calls Fn(Index) for every living cop in the cells covering the flat box Min..Max (plus a cell). */
	template <typename FuncType>
	void ForEachCopInBox(const FVector2D& Min, const FVector2D& Max, FuncType&& Fn);
	void KillCopAt(int32 Index, AActor* Killer);
	/** One fewer living cop of Index's round (a kill or a removal). */
	void CountCopGone(int32 Index);
	void WriteInstanceAnim(int32 Index);
	void UpdateRunCircle(float DeltaTime);
	void SampleStatsFrame(double CrowdMs);
	void FinishStatsWindow();
	int32 CountInView() const;
	void ApplyLookSettings();

	FORCEINLINE int32 CellIndex(int32 X, int32 Y) const { return Y * GridW + X; }
	FORCEINLINE bool CellOf(const FVector& Location, int32& OutX, int32& OutY) const
	{
		OutX = FMath::FloorToInt32((Location.X - GridOrigin.X) / Cell);
		OutY = FMath::FloorToInt32((Location.Y - GridOrigin.Y) / Cell);
		return OutX >= 0 && OutY >= 0 && OutX < GridW && OutY < GridH;
	}
	FORCEINLINE bool IsCellFree(int32 X, int32 Y) const
	{
		return X >= 0 && Y >= 0 && X < GridW && Y < GridH && Walkable[CellIndex(X, Y)] != 0;
	}
	/** The flow direction (unit, flat) at Location's cell, or zero (target cell, unreachable, blocked). */
	FVector2D FlowDirection(int32 X, int32 Y) const;

	UPROPERTY()
	TObjectPtr<const UGSCrowdSettings> Settings;

	UPROPERTY()
	TObjectPtr<AActor> DrawActor;

	/** One per type: the living cops' instances. */
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> TypeInstances;

	/** One per type: the dying cops' instances. */
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> TypeDyingInstances;

	TWeakObjectPtr<APlayerController> TargetPlayer;

	// Per type: the hit capsule (from the mesh bounds x DrawScale) and which cop each living instance draws.
	TArray<float> TypeHalfHeight;
	TArray<float> TypeRadius;
	TArray<TArray<int32>> InstanceCop;

	// Grid (one per world, built on first use).
	float Cell = 100.f;
	FVector2D GridOrigin = FVector2D::ZeroVector;
	int32 GridW = 0, GridH = 0;
	int32 GridBuildRow = 0;          // rows done (GridH = complete)
	double GridBuildMs = 0.0;
	int32 GridWalkable = 0;
	FBox GridBounds = FBox(ForceInit);
	float GridGroundBase = 0.f;
	TArray<uint8> Walkable;
	TArray<float> GroundZ;
	TArray<int32> FlowCost;          // INT32_MAX = unreachable
	TArray<int32> FlowTouched;       // Prompt 67b: the cells the last rebuild set (reset next time instead of the whole grid)
	double LastFlowBuildMs = 0.0;
	float StepHeight = 80.f;         // DA_CrowdSettings MaxStepHeight
	int32 RaisedCells = 0;
	// Prompt 67b, while the grid is being built: per cell the top surface and the ground (heights, bit 1 = top free, 2 = ground free).
	TArray<float> TopZ, LowZ;
	TArray<uint8> SurfaceFree;
	/** The player's feet height this frame (same-level checks). */
	float PlayerFeetZ = 0.f;
	TArray<int32> BucketQueue[16];   // Dial's buckets (max edge cost 14 + 1), reused
	int32 FlowTargetCell = INDEX_NONE;
	double LastFlowBuildTime = -1000.0;
	int32 FlowRebuilds = 0;

	// Spatial hash on the grid (counting sort; no allocations per frame once sized).
	TArray<int32> HashStart;         // per cell + 1
	TArray<int32> HashCopOfSlot;
	TArray<int32> CopCell;

	// The cops (structure of arrays).
	TArray<FVector> Positions;
	TArray<FVector2D> Velocities;
	TArray<float> Speeds;
	TArray<float> Yaws;
	TArray<float> AnimOffsets;
	TArray<float> Healths;           // Prompt 61g
	TArray<uint8> Dead;              // 1 = killed, 2 = removed; not yet compacted (skipped by the simulation and queries)
	TArray<int32> Ids;               // stable id per cop
	TArray<int32> IdToIndex;         // id -> index (INDEX_NONE once removed)
	TArray<uint8> CopTypes;          // Prompt 61h
	TArray<int32> CopRounds;
	TArray<float> TouchDamages;
	TArray<uint8> AnimStates;        // 0 run, 1 attack
	TArray<int32> CopInstance;       // index in its type's instances
	TArray<double> KnockTimes;       // Prompt 83: when the cop was last trampled (-1000 = never)
	TArray<FVector2D> KnockDirs;     // Prompt 83: the way it tipped over (away from the player)
	TMap<int32, int32> AliveByRound;

	// --- Trample (Prompt 83) ---
	/**
	 * Inside the crowd's update, before the step (so the trampled cops neither move nor land a touch hit this frame): with
	 * the Trample item and the player at TrampleSpeedScale x running speed or more, every light guard within TrampleRadius
	 * (the spatial hash) is knocked down and takes Trample x Damage, and every special in reach takes it too. Costs a few
	 * checks a frame below the speed (or without the item).
	 */
	void UpdateTrample(double Now, const APawn* Pawn);
	/** The cop is down at Now (knocked within KnockDownTime). */
	bool IsKnockedAt(int32 Index, double Now) const;
	/** The time the simulation runs at this tick (the knock-down checks in the step). */
	double SimNow = 0.0;
	int32 TrampleCount = 0;
	int32 TrampledCops = 0;
	int32 TrampledSpecials = 0;
	/** Specials trampled lately and when (each can't be trampled again for TrampleImmuneTime). */
	TMap<TWeakObjectPtr<AActor>, double> TrampledEnemyTimes;
	TArray<int32> TrampleScratch;
	int32 NumRoundCops = 0;
	int32 NumDeadPending = 0;
	int32 CopsKilled = 0;
	bool bHashValid = false;
	bool bFrozenForTest = false;
	TArray<int32> QueryStamp;        // per cell, for deduplicating cells in line queries
	uint32 QueryStampValue = 0;

	// Left behind.
	double LastLeftBehindCheck = -1000.0;
	int32 Relocations = 0;
	FRandomStream RelocateStream;
	bool bRelocateStreamSeeded = false;

	// Area hits (BeginAreaHit / EndAreaHit).
	struct FAreaHit
	{
		FVector Center = FVector::ZeroVector;
		float Total = 0.f;
		TWeakObjectPtr<UAbilitySystemComponent> Source;
	};
	TArray<FAreaHit> AreaStack;      // a Powder Keg blast set off inside a Barbed Wire tick gets its own total

	// Dead cops falling over and fading.
	struct FDyingCop
	{
		FVector Location = FVector::ZeroVector;
		float Yaw = 0.f;
		float AnimOffset = 0.f;
		FVector2D FallDirection = FVector2D(1.f, 0.f);
		double DeathTime = 0.0;
		uint8 Type = 0;
	};
	TArray<FDyingCop> Dying;

	UPROPERTY()
	TObjectPtr<AActor> DyingActor;

	TArray<FVector2D> Corrections;   // scratch: desired velocities
	TArray<FVector2D> PushScratch;   // scratch: separation pushes
	/** Prompt 67b (spread): per cop, whether its straight line to its aim point was clear at its last check (refreshed in
	 * turns; after a swap-remove a slot may hold another cop's answer for a few frames, which only steers). */
	TArray<uint8> ClearLine;
	uint32 LineCheckFrame = 0;
	/** True if every grid cell on the straight line from A to B is free and each step stays within a step's height. */
	bool IsGridLineClear(const FVector& From, const FVector2D& To) const;
	TArray<FTransform> InstanceTransforms; // scratch

	// Touch damage.
	double LastTouchTime = -1000.0;
	int32 TouchHits = 0;
	float LastTouchDamage = 0.f;
	bool bAnyTouching = false;
	float NearestTouchDistSq = 0.f;
	float NearestTouchDamage = 0.f;
	int32 NearestTouchIndex = INDEX_NONE;
	int32 TouchHitCopId = INDEX_NONE;

	// Look switches (gs.Crowd.Shadows / gs.Crowd.Draw), applied when they change.
	int32 AppliedShadows = -1;
	int32 AppliedDraw = -1;

	// gs.Crowd.RunCircle.
	TWeakObjectPtr<APlayerController> CirclePlayer;
	double CircleEndTime = 0.0;
	FVector CircleCenter = FVector::ZeroVector;
	float CircleRadius = 1500.f;

	// gs.Crowd.RunRoute (Prompt 67b).
	TWeakObjectPtr<APlayerController> RoutePlayer;
	TArray<FVector2D> RoutePoints;
	int32 RouteIndex = 0;
	double RouteEndTime = 0.0;

	// Per-frame section times (ms) of the last simulated frame.
	double LastFlowMs = 0.0, LastSeparationMs = 0.0, LastMoveMs = 0.0, LastInstancesMs = 0.0;
	bool bFlowRebuiltThisFrame = false;

	// gs.Crowd.Stats window.
	bool bSampling = false;
	double SampleEnd = 0.0;
	double SampleStart = 0.0;
	int32 SampleRebuildsAtStart = 0;
	TArray<double> SampleFrame, SampleGame, SampleRender, SampleGPU;
	double SumFlow = 0.0, MaxFlow = 0.0, SumSeparation = 0.0, SumMove = 0.0, SumInstances = 0.0, SumTotal = 0.0;
	double SumAlive = 0.0, SumInView = 0.0;
	int32 InViewCounter = 0;
	int32 LastInView = 0;
	FGSCrowdStatsWindow LastWindow;

	// gs.Crowd.Hold (Prompt 61i).
	int32 HoldCount = 0;
	int32 HoldRound = 1;
	int32 HoldPlaced = 0;
	int32 HoldRushers = 0;           // living held Rushers (kept by AddCop / CountCopGone for round-0 cops)
	int32 PlacedThisFrame = 0;
	TWeakObjectPtr<APlayerController> HoldPlayer;
	FRandomStream HoldStream;
	int32 CrowdHits = 0;

	// Prompt 61i: the combat part of a stats window.
	int32 SampleKillsAtStart = 0, SampleHitsAtStart = 0;
	int32 KillsAtLastFrame = 0;
	double SumSpecials = 0.0, SumCashPiles = 0.0, SumXPPiles = 0.0, SumNumbers = 0.0, SumEffects = 0.0;
	int32 LastEffects = 0;
	TArray<double> SumBucket, SumBucketQuery;
	double SumQueryOther = 0.0;
	double NextTimelineAt = 0.0;
	FString TimelineText;
	struct FSlowFrame
	{
		double At = 0.0, Frame = 0.0, Game = 0.0, Render = 0.0, GPU = 0.0, Crowd = 0.0, Flow = 0.0;
		bool bFlowRebuilt = false, bGC = false;
		int32 Kills = 0, Placed = 0, Alive = 0;
		FString Buckets;
	};
	TArray<FSlowFrame> SlowFrames;   // the frames over 33 ms and the slowest others (kept small)
	bool bGCSinceLastFrame = false;
	FDelegateHandle PostGCHandle;
	void HandlePostGarbageCollect() { bGCSinceLastFrame = true; }
};
