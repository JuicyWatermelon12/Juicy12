// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GSTarget.h"

class AGSPlayerController;
class AGSSlotMachine;
class APawn;
class UWorld;

namespace GSAutoPlay
{
	/**
	 * gs.Debug.AutoPlay (a cvar, 0 by default): 0 off; 1 the automatic player plays the run (FGSAutoPlay); 2 the same without
	 * gambling, and level-up offers are dropped instead of picked (measuring a fixed build).
	 */
	BANDITBALLER_API int32 GetMode();
	BANDITBALLER_API bool IsEnabled();
}

/**
 * Prompt 89: the automatic player (gs.Debug.AutoPlay), a measuring aid that plays a run by fixed rules, with no god mode
 * and no randomness of its own (the same seed gives nearly the same run; frame timing makes the difference):
 * - It keeps moving round a wide loop: 12 points on a 26 m circle round the roulette wheel (the Strip's plaza; on a map
 *   without one, round where it started), walking the NavMesh path to the next point. A thick group of guards (6 or more
 *   within 15 m) pushes it away from their centre, and one in front of it (within 10 m) turns it round the loop the other
 *   way (at most every 3 s). No slides, hops, jumps or dashes. Stuck for 1.5 s: on to the next point.
 * - It aims at the nearest enemy (a light guard or a special, within the gun's range, at most 80 m) it has a clear line
 *   to, re-chosen every 0.1 s (its 16 nearest are checked), and fires every frame it has one; it presses reload when the
 *   magazine is empty.
 * - Level-up offers: AGSGameMode's auto-pick rule (UGSDebugLibrary::ChooseUpgradeForAutoPick: a new weapon while a slot is
 *   free, else an owned weapon, else the rarest card; an all-Common offer without a weapon is rerolled first while rerolls
 *   last). Mode 2 drops them.
 * - Mode 1 only: when it can pay the low bet at the nearest slot machine and no enemy is within 10 m, it walks there (the
 *   NavMesh path) and spins the low bet once; an enemy within 10 m on the way calls the trip off (it goes back to the loop
 *   and decides again). No other gambling game.
 * Runs on the server's local player only (single player). TODO(co-op): one per player.
 */
class BANDITBALLER_API FGSAutoPlay
{
public:
	void Tick(AGSPlayerController& PC, float DeltaSeconds);

	int32 GetSpins() const { return Spins; }
	int32 GetTripsStarted() const { return TripsStarted; }
	int32 GetTripsAbandoned() const { return TripsAbandoned; }
	/** Frames it pressed fire with a target. */
	int32 GetShotFrames() const { return ShotFrames; }
	bool IsGoingToSlotMachine() const { return Mode == EMode::ToSlot; }
	FString Describe() const;

private:
	enum class EMode : uint8 { Loop, ToSlot };

	void SetUpLoop(const UWorld& World, const FVector& PawnLocation);
	FVector GetLoopPoint(int32 Index) const;
	void UpdateTarget(UWorld& World, const AGSPlayerController& PC, const APawn& Pawn, double Now);
	void AimAndFire(AGSPlayerController& PC, UWorld& World);
	void Decide(AGSPlayerController& PC, UWorld& World, const APawn& Pawn, double Now);
	FVector Steer(UWorld& World, const APawn& Pawn, double Now);
	void Repath(UWorld& World, const FVector& From, const FVector& Goal, double Now);

	EMode Mode = EMode::Loop;
	bool bLoopReady = false;
	FVector LoopCenter = FVector::ZeroVector;
	int32 LoopIndex = 0;
	int32 LoopDir = 1;
	TArray<FVector> PathPoints;
	int32 PathIndex = 0;
	FVector PathGoal = FVector::ZeroVector;
	double NextPathAt = 0.0;
	TWeakObjectPtr<AGSSlotMachine> SlotTarget;
	FGSTarget Target;
	double NextTargetAt = 0.0;
	double NextDecideAt = 0.0;
	double LastFlipAt = -100.0;
	double SlowSince = -1.0;
	int32 Spins = 0;
	int32 TripsStarted = 0;
	int32 TripsAbandoned = 0;
	int32 ShotFrames = 0;
};
