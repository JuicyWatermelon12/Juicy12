// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"

class AActor;
class AGSEnemyCharacter;
class UAbilitySystemComponent;
class UGameplayEffect;
class UGSCrowdSubsystem;
class UWorld;
struct FHitResult;

/**
 * Prompt 61g: something the player's weapons can hit. Either a full enemy (an actor with GAS) or a light cop of the crowd
 * (UGSCrowdSubsystem, an id in its arrays).
 */
struct BANDITBALLER_API FGSTarget
{
	TWeakObjectPtr<AGSEnemyCharacter> Enemy;
	int32 CrowdId = INDEX_NONE;

	static FGSTarget FromEnemy(const AGSEnemyCharacter* InEnemy);
	static FGSTarget FromCrowd(int32 Id) { FGSTarget T; T.CrowdId = Id; return T; }

	bool IsCrowd() const { return CrowdId != INDEX_NONE; }
	bool IsSet() const;
	/** The full enemy (null for a light cop). */
	AGSEnemyCharacter* GetEnemy() const;
	void Reset() { Enemy.Reset(); CrowdId = INDEX_NONE; }

	bool operator==(const FGSTarget& Other) const { return CrowdId == Other.CrowdId && Enemy == Other.Enemy; }
	bool operator!=(const FGSTarget& Other) const { return !(*this == Other); }
};

/** One hit from the player's weapon on a target: what a GE_Damage spec gets for a full enemy, or DamageCop for a light cop. */
struct BANDITBALLER_API FGSTargetHit
{
	UAbilitySystemComponent* SourceASC = nullptr;
	TSubclassOf<UGameplayEffect> DamageEffect;
	/** Data.Damage: already x the player's Damage attribute and the crit multiplier. */
	float Amount = 0.f;
	/** Data.Critical: 0 normal, 1 critical, 2 triple (FGSCritRoll::GetLevel). */
	uint8 CritLevel = 0;
	/** Damage.Source.* (run stats by source). */
	FGameplayTag SourceTag;
	/** Optional hit result for the effect context (the damage number's spot); its impact point is used for a light cop. */
	const FHitResult* HitResult = nullptr;
};

namespace GSTargets
{
	BANDITBALLER_API UGSCrowdSubsystem* GetCrowd(const UWorld* World);

	BANDITBALLER_API bool IsAlive(const UWorld* World, const FGSTarget& Target);

	/** The target's centre: an enemy's actor location, a light cop's capsule centre. */
	BANDITBALLER_API bool GetCenter(const UWorld* World, const FGSTarget& Target, FVector& OutCenter);

	BANDITBALLER_API FVector GetVelocity(const UWorld* World, const FGSTarget& Target);

	/** A display name for logs. */
	BANDITBALLER_API FString Describe(const FGSTarget& Target);

	/** Every living enemy and light cop within Range (3D, centres) of From, nearest first, as (distance squared, target). */
	BANDITBALLER_API void GatherNearest(UWorld* World, const FVector& From, float Range, TArray<TPair<float, FGSTarget>>& Out);

	/** Prompt 66f: a flying full enemy (the Drone, UGSEnemyData::bFlying). Light cops never fly. */
	BANDITBALLER_API bool IsFlying(const FGSTarget& Target);

	/** Prompt 66f: drop the flying enemies from a candidate list (a weapon that can't reach them: the Molotov, the Tomahawk). */
	BANDITBALLER_API void RemoveFlying(TArray<TPair<float, FGSTarget>>& Candidates);

	/** Every living enemy and light cop whose centre is within Radius (3D) of Center. */
	BANDITBALLER_API void GatherInSphere(UWorld* World, const FVector& Center, float Radius, TArray<FGSTarget>& Out);

	/** Every living enemy and light cop whose centre is within Radius of Center flat, and within MaxHeightDifference up or down. */
	BANDITBALLER_API void GatherInCylinder(UWorld* World, const FVector& Center, float Radius, float MaxHeightDifference, TArray<FGSTarget>& Out);

	/** No world geometry (WorldStatic / WorldDynamic) between From and the target's centre (pawns don't block). */
	BANDITBALLER_API bool HasClearLine(const UWorld* World, const FVector& From, const FGSTarget& Target, const AActor* IgnoreA = nullptr, const AActor* IgnoreB = nullptr);

	/**
	 * Damage a target: a full enemy through Hit.DamageEffect (GE_Damage: SetByCaller Data.Damage and Data.Critical, the
	 * source tag and the hit result, from Hit.SourceASC), a light cop through UGSCrowdSubsystem::DamageCop with the same
	 * numbers, so the same hit gives the same result on both.
	 */
	BANDITBALLER_API void DamageTarget(UWorld* World, const FGSTarget& Target, const FGSTargetHit& Hit);

	/**
	 * Prompt 75 (Projectile Count): Count targets for one attack from Ordered (best first): the first, then the next ones
	 * whose centers are more than Spread from every one already picked (Spread 0: just different ones); when none is left,
	 * the first again. Empty only if Ordered is.
	 */
	BANDITBALLER_API TArray<FGSTarget> PickForExtras(const UWorld* World, const TArray<FGSTarget>& Ordered, int32 Count, float Spread = 0.f);

	/** While alive, the light cops an area attack hits show one damage number at Center (UGSCrowdSubsystem::BeginAreaHit). */
	struct BANDITBALLER_API FAreaHitScope
	{
		FAreaHitScope(const UWorld* World, const FVector& Center);
		~FAreaHitScope();
		FAreaHitScope(const FAreaHitScope&) = delete;
		FAreaHitScope& operator=(const FAreaHitScope&) = delete;
	private:
		TWeakObjectPtr<UGSCrowdSubsystem> Crowd;
	};
}
