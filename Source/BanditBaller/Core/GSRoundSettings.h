// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSRoundSettings.generated.h"

/**
 * Round loop timing (DA_RoundSettings), read by AGSGameMode and UGSWaveDirector.
 *
 * Since Prompt 59 rounds roll over, with no countdown (only round 1 has one). Since Prompt 61h the next round starts when
 * the newest has RollOverShare of its enemies or fewer left, or RoundTimeLimit after it started. After every
 * BreatherEveryRounds-th round nothing rolls over: at that point a breather of BreatherDuration seconds begins instead.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSRoundSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Gap between a round's spawns: RoundSpawnWindow / wave size, kept between MinSpawnGap and MaxSpawnGap. */
	float GetSpawnGap(int32 WaveSize) const
	{
		const float Gap = WaveSize > 0 ? RoundSpawnWindow / static_cast<float>(WaveSize) : MaxSpawnGap;
		return FMath::Clamp(Gap, FMath::Max(MinSpawnGap, 0.01f), FMath::Max(MaxSpawnGap, MinSpawnGap));
	}

	/** Prompt 61h: the light cops arrive evenly over RoundSpawnWindow (no gap limits): the window / their count. */
	float GetCrowdGap(int32 CrowdCount) const
	{
		return CrowdCount > 0 ? FMath::Max(RoundSpawnWindow, 0.f) / static_cast<float>(CrowdCount) : 0.f;
	}

	/** A round of Total enemies with Remaining left, Age seconds after it started, lets the next one start (or the breather). */
	bool IsRollOverReady(int32 Total, int32 Remaining, double Age) const
	{
		return static_cast<float>(Remaining) <= RollOverShare * static_cast<float>(Total) + KINDA_SMALL_NUMBER || Age >= RoundTimeLimit;
	}

	/** Round after which a breather comes (and into which nothing rolls over): 10, 20, 30, ... */
	bool IsBreatherRound(int32 Round) const
	{
		return BreatherEveryRounds > 0 && Round > 0 && Round % BreatherEveryRounds == 0;
	}

	/** Countdown before round 1 (the only countdown: later rounds roll over). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Round", meta = (ClampMin = "0", Units = "s"))
	float PreRoundDuration = 3.f;

	/**
	 * Prompt 61h: the next round starts (or, after a breather round, the breather) when the newest round has this share of
	 * its enemies or fewer left (light cops and specials, alive or still to arrive)...
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll-over", meta = (ClampMin = "0", ClampMax = "1"))
	float RollOverShare = 0.1f;

	/** ...or this long after it started, whatever is left. Also the fast-clear limit: a round cleared within it pays the bonus. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll-over", meta = (ClampMin = "1", Units = "s"))
	float RoundTimeLimit = 45.f;

	/** A round's light cops arrive evenly over this window; its specials one at a time over it... */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll-over", meta = (ClampMin = "0", Units = "s"))
	float RoundSpawnWindow = 20.f;

	/** ...with the gap between two of them kept within these limits. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll-over", meta = (ClampMin = "0.01", Units = "s"))
	float MinSpawnGap = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll-over", meta = (ClampMin = "0.01", Units = "s"))
	float MaxSpawnGap = 2.f;

	/** After every this many rounds nothing rolls over: the breather begins instead, by the same rule (0 = never). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Breather", meta = (ClampMin = "0"))
	int32 BreatherEveryRounds = 10;

	/** Length of the breather (nothing spawns; leftovers stay and chase; a placeholder for a boss later). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Breather", meta = (ClampMin = "0", Units = "s"))
	float BreatherDuration = 10.f;

	/** After a round's clear the profile is saved once its vacuum has landed, waiting at most this long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Round", meta = (ClampMin = "0", Units = "s"))
	float ClearSaveMaxWait = 3.f;
};
