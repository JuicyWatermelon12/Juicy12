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
	double AliveAvg = 0.0, InViewAvg = 0.0;
	int64 MemoryBytes = 0;
	FString ToString() const;
};

/**
 * Prompt 61f crowd test: thousands of light cops in one manager (no actor, movement component, AI, ASC or skeletal mesh
 * per cop). Everything here is a test: today's enemies, rounds and weapons don't know about it.
 *
 * - Walkable grid (built once per map on first use): a cell is blocked if anything solid (WorldStatic / WorldDynamic, not
 *   pawns) is within AgentRadius of it between ObstacleCheckMin/MaxHeight, or it is outside the map boundary.
 * - Flow field: a bucket-queue Dijkstra (costs 10 / 14, no corner cutting) from the player's cell, rebuilt when the player
 *   changes cell (at most every FlowRebuildMinInterval) and every FlowRebuildInterval. A cop steps toward its cheapest
 *   neighbour cell.
 * - Each frame (one loop each, single-threaded): a spatial hash on the same grid, steering (no velocity into a cop or the
 *   player in front, a stop near the player), separation (overlaps pushed apart), movement that never enters a blocked
 *   cell, ground height from the grid, facing from the velocity.
 * - Touch damage: a cop within TouchRange hurts the player with GE_Damage from the player's own ASC, at most once per
 *   TouchInterval for the whole crowd (god mode and the rest of the damage order apply as for any hit).
 * - Drawing: one UInstancedStaticMeshComponent on a transient actor; its material plays the baked run loop from per-instance
 *   custom data (TimeOffset, PlayRate, StartFrame, EndFrame: the AnimToTexture auto-play layout).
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

	/** gs.Crowd.Test: replace the crowd with Count new cops in the spawn ring around Player's pawn (0 removes them all). Returns how many were placed. */
	int32 SpawnCrowd(APlayerController* Player, int32 Count);

	/** Tests: replace the crowd with cops at these points (points on blocked cells are skipped). Returns how many were placed. */
	int32 SpawnCrowdAt(APlayerController* Player, const TArray<FVector>& Locations);

	/** Remove every cop (and their instances). */
	void ClearCrowd();

	/** gs.Crowd.Stats Seconds: sample Seconds of real time, then log one line (and keep it for GetLastStatsWindow). 0 = log a snapshot now. */
	void StartStatsWindow(float Seconds);
	bool IsSampling() const { return bSampling; }
	const FGSCrowdStatsWindow& GetLastStatsWindow() const { return LastWindow; }
	FString DescribeSnapshot() const;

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

	bool IsCopAlive(int32 Id) const;
	/** The hit capsule's centre (half its height above the feet). */
	bool GetCopCenter(int32 Id, FVector& OutCenter) const;
	FVector GetCopVelocity(int32 Id) const;
	float GetCopHealth(int32 Id) const;
	int32 GetCopIndex(int32 Id) const { return IdToIndex.IsValidIndex(Id) ? IdToIndex[Id] : INDEX_NONE; }
	int32 GetCopId(int32 Index) const { return Ids.IsValidIndex(Index) ? Ids[Index] : INDEX_NONE; }
	float GetHitRadius() const;
	float GetHitHalfHeight() const { return HitHalfHeight; }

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
	TConstArrayView<FVector> GetPositions() const { return Positions; }
	int32 GetNumInstances() const;
	bool IsGridBuilt() const { return GridW > 0; }
	bool IsWalkable(const FVector& Location) const;
	int32 GetFlowRebuilds() const { return FlowRebuilds; }
	/** Flow-field cost from Location's cell to the player's cell (10 per straight step), or -1 if unreachable / off the grid. */
	int32 GetFlowCost(const FVector& Location) const;
	int32 GetTouchHits() const { return TouchHits; }
	double GetLastTouchHitTime() const { return LastTouchTime; }
	const UGSCrowdSettings* GetSettings() const { return Settings; }
	UInstancedStaticMeshComponent* GetInstances() const { return Instances; }
	int64 GetMemoryBytes() const;

private:
	bool Prepare(APlayerController* Player);
	bool BuildGrid();
	void EnsureDrawActor();
	void ResetCrowdArrays(int32 Reserve);
	void AddCop(const FVector& Location, FRandomStream& Stream);
	void RebuildInstances();

	void RebuildFlowField(int32 TargetCell);
	void BuildSpatialHash();
	void StepSimulation(float Dt, const FVector& PlayerLocation);
	void UpdateInstances();
	void ApplyTouchDamage(double Now);
	/** Dead cops leave the living arrays and instances (swap-removed) and start falling over. */
	void CompactDead(double Now);
	void UpdateDying(double Now);
	void EnsureDyingActor();
	void EnsureHash();
	float CopsCenterZ(int32 Index) const { return Positions[Index].Z + HitHalfHeight; }
	/** Calls Fn(Index) for every living cop in the cells covering the flat box Min..Max (plus a cell). */
	template <typename FuncType>
	void ForEachCopInBox(const FVector2D& Min, const FVector2D& Max, FuncType&& Fn);
	void KillCopAt(int32 Index, AActor* Killer);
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

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Instances;

	TWeakObjectPtr<APlayerController> TargetPlayer;

	// Grid (one per world, built on first use).
	float Cell = 100.f;
	FVector2D GridOrigin = FVector2D::ZeroVector;
	int32 GridW = 0, GridH = 0;
	TArray<uint8> Walkable;
	TArray<float> GroundZ;
	TArray<int32> FlowCost;          // INT32_MAX = unreachable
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
	TArray<uint8> Dead;              // killed, not yet compacted (skipped by the simulation and queries)
	TArray<int32> Ids;               // stable id per cop
	TArray<int32> IdToIndex;         // id -> index (INDEX_NONE once removed)
	int32 NumDeadPending = 0;
	int32 CopsKilled = 0;
	float HitHalfHeight = 77.f;
	bool bHashValid = false;
	bool bFrozenForTest = false;
	TArray<int32> QueryStamp;        // per cell, for deduplicating cells in line queries
	uint32 QueryStampValue = 0;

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
	};
	TArray<FDyingCop> Dying;

	UPROPERTY()
	TObjectPtr<AActor> DyingActor;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> DyingInstances;

	TArray<FVector2D> Corrections;   // scratch: desired velocities
	TArray<FVector2D> PushScratch;   // scratch: separation pushes
	TArray<FTransform> InstanceTransforms; // scratch

	// Touch damage.
	double LastTouchTime = -1000.0;
	int32 TouchHits = 0;
	bool bAnyTouching = false;

	// Look switches (gs.Crowd.Shadows / gs.Crowd.Draw), applied when they change.
	int32 AppliedShadows = -1;
	int32 AppliedDraw = -1;

	// gs.Crowd.RunCircle.
	TWeakObjectPtr<APlayerController> CirclePlayer;
	double CircleEndTime = 0.0;
	FVector CircleCenter = FVector::ZeroVector;
	float CircleRadius = 1500.f;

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
};
