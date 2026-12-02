// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GSGameplayAbility.h"
#include "GSGameplayAbility_SniperShot.generated.h"

class AGSEnemyCharacter;
class AGSProjectile;
class UGameplayEffect;

/**
 * Prompt 65: the Sniper's attack (asset tag Ability.Attack.Ranged; ST_Sniper's attack task starts it). It starts only with
 * a clear line to the target (UGSEnemyData::HasSniperAim) and at least SniperShotCooldown after its last shot.
 *  1. Follow (SniperFollowTime): a thin laser from the muzzle to the target's chest, the sniper turning with it. A broken
 *     line starts the follow over (the laser goes out until the line is clear again).
 *  2. Lock (SniperLockTime): the laser stops following and holds the line from the muzzle through where the chest was,
 *     bright and flashing, with SniperLockSound and the body's wind-up glow. The sniper doesn't turn.
 *  3. One shot along the locked line: a pooled AGSProjectile (bEnemyShot: it hits a player or world geometry and passes
 *     through enemies and light cops) at Weapon->ProjectileSpeed for up to Weapon->Range, Weapon->Damage x the Damage
 *     attribute through DamageEffect (GE_Damage, so dash i-frames, shields and Second Wind apply). No spread.
 * Runs on a per-frame world timer (pauses with the game). Server-only. TODO(co-op): the laser and the shot are local.
 */
UCLASS()
class BANDITBALLER_API UGSGameplayAbility_SniperShot : public UGSGameplayAbility
{
	GENERATED_BODY()

public:
	UGSGameplayAbility_SniperShot();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** The sniper's shot from Start along Direction now (the ability's shot; no checks). */
	static AGSProjectile* FireSniperShot(AGSEnemyCharacter& Sniper, const FVector& Start, const FVector& Direction, TSubclassOf<UGameplayEffect> DamageEffect);

	// Tests and debug: every sniper shot in this process.
	static int32 GetShotsFired();
	/** World time of the last lock and the last shot. */
	static double GetLastLockTime();
	static double GetLastShotTime();

protected:
	/** GE_Damage (unset = the native UGSDamageEffect). */
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

private:
	enum class EAimPhase : uint8 { None, Follow, Locked };

	void ScheduleAimTick();
	void OnAimTick();
	void Lock(AGSEnemyCharacter& Sniper, const AActor& Target);

	EAimPhase Phase = EAimPhase::None;
	TWeakObjectPtr<AActor> AimTarget;
	double LastTickTime = 0.0;
	float FollowElapsed = 0.f;
	float LockElapsed = 0.f;
	FVector LockedStart = FVector::ZeroVector;
	FVector LockedDirection = FVector::ForwardVector;
	/** World time of this sniper's last shot (the cooldown). */
	double LastShotTime = -1.0e9;
};
