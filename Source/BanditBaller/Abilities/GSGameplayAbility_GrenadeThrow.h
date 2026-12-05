// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GSGameplayAbility.h"
#include "GSGameplayAbility_GrenadeThrow.generated.h"

class AGSEnemyCharacter;
class AGSGroundMarker;
class UAbilitySystemComponent;
class UGameplayEffect;
class UGSEnemyData;

/**
 * Prompt 64: the Grenadier's attack (asset tag Ability.Attack.Ranged, so the ranged StateTree starts it like a burst).
 * At most once every GrenadeInterval, and only at a target within GrenadeRange: it faces the target and lobs a grenade
 * (AGSLobbedThrow, over cover) at the ground where the target stands at that moment (no lead). A warning circle
 * (AGSGroundMarker, GrenadeRadius) appears there at once and fills for GrenadeFuseTime; the grenade lands after
 * GrenadeFlightTime, lies there for the rest of the fuse and explodes: every living player inside the circle with nothing
 * solid (WorldStatic / WorldDynamic) between them and the grenade takes GrenadeDamage x the thrower's Damage through
 * DamageEffect (GE_Damage, so dash i-frames, shields and Second Wind apply). No enemy and no light cop is hurt. A grenade
 * already thrown still goes off if the thrower dies; a new run drops it (the thrown pool). Server-only. TODO(co-op): the
 * grenade and the circle are local.
 */
UCLASS()
class BANDITBALLER_API UGSGameplayAbility_GrenadeThrow : public UGSGameplayAbility
{
	GENERATED_BODY()

public:
	UGSGameplayAbility_GrenadeThrow();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/**
	 * Throw a grenade from Thrower at the ground under TargetLocation now (the ability's throw; tests call it directly,
	 * with no interval or range check). Returns the warning circle, or null if nothing could be thrown. DamageEffect null =
	 * the native UGSDamageEffect.
	 */
	static AGSGroundMarker* ThrowGrenade(AGSEnemyCharacter& Thrower, const FVector& TargetLocation, TSubclassOf<UGameplayEffect> DamageEffect);

	/** The blast at Ground: damages the players inside and in the open. Returns how many were hit. */
	static int32 ExplodeGrenade(UWorld* World, const FVector& Ground, const UGSEnemyData& Data, float Damage,
		UAbilitySystemComponent* SourceASC, TSubclassOf<UGameplayEffect> DamageEffect);

	/** The ground under Location (WorldStatic, up to 10 m down), or Location if there is none. */
	static FVector FindGroundBelow(const UWorld* World, const FVector& Location, const AActor* Ignore);

	// Tests and debug: every grenade in this process.
	static int32 GetGrenadesThrown();
	static int32 GetGrenadeBlasts();
	/** Players hit by the last blast, and players inside its circle whom cover shielded. */
	static int32 GetLastBlastHits();
	static int32 GetLastBlastBlocked();
	static FVector GetLastBlastLocation();

protected:
	/** GE_Damage (unset = the native UGSDamageEffect). */
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

private:
	UFUNCTION()
	void OnRecoveryFinished();

	/** World time of this thrower's last throw (the interval). */
	double LastThrowTime = -1.0e9;
};
