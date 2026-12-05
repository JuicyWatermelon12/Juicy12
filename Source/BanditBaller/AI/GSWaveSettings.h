// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GSWaveSettings.generated.h"

class AGSSpawnTelegraph;
class UGSEnemyData;
class UMaterialInterface;

/**
 * Wave tuning for UGSWaveDirector (DA_WaveSettings). Since Prompt 61h every round is a crowd of light cops (their count
 * is DA_CrowdSettings CopsByRound) plus special enemies, full AGSEnemyCharacters bought from EnemyPool with a budget of
 * the round's crowd count / CrowdPerBudgetPoint. Also the full enemies' alive cap and their spawn telegraph.
 */
UCLASS(BlueprintType, Const)
class BANDITBALLER_API UGSWaveSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The special enemies' budget for a round with this many light cops. */
	float GetSpecialsBudget(int32 CrowdCount) const
	{
		return CrowdPerBudgetPoint > 0.f ? FMath::Max(0.f, static_cast<float>(CrowdCount) / CrowdPerBudgetPoint) : 0.f;
	}

	// --- Special enemies ---

	/** Special enemies a round can buy (each needs SpawnCost and MinRound set in its UGSEnemyData). Since Prompt 61h: the Patrol Officer. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Budget")
	TArray<TObjectPtr<UGSEnemyData>> EnemyPool;

	/**
	 * A round's specials get one budget point per this many light cops (Prompt 61h: 50; Prompt 64b: 25, twice the specials;
	 * a Patrol Officer costs 2: about 1 per 50 light cops).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Budget", meta = (ClampMin = "1"))
	float CrowdPerBudgetPoint = 25.f;

	/**
	 * At most this share of a round's special enemies is ranged (UGSEnemyData::bRanged, all ranged types together), by
	 * count (Prompt 64b: 0.5, measured against the specials only; before, the whole wave with its light cops). It holds while
	 * a non-ranged type is unlocked; a ranged pick that would go over isn't bought and the budget goes to the other types.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Budget", meta = (ClampMin = "0", ClampMax = "1"))
	float MaxRangedShare = 0.5f;

	/** Safety cap on how many special enemies one round may contain (the budget buys at most 60 up to round 35). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Budget", meta = (ClampMin = "1"))
	int32 MaxGeneratedEnemies = 150;

	// --- All waves ---

	/** Max full enemies alive at once, every open round together (spawns showing their telegraph count too); extra spawns wait. 60 since Prompt 61h. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limits", meta = (ClampMin = "1"))
	int32 MaxAliveEnemies = 60;

	/** At most this many ragdoll corpses at a time; when another enemy dies the oldest corpse is removed (0 = no limit). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Limits", meta = (ClampMin = "0"))
	int32 MaxCorpses = 20;

	/** Ground marker shown at a spawn point this long before the enemy appears (0 = spawn instantly). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Telegraph", meta = (ClampMin = "0", Units = "s"))
	float SpawnTelegraphTime = 0.75f;

	/** Marker material (unlit emissive works best, e.g. M_EnemyLaser). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Telegraph")
	TObjectPtr<UMaterialInterface> TelegraphMaterial;
};
