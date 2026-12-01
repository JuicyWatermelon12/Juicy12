// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "GSGameplayAbility.h"
#include "GSGameplayAbility_MeleeAttack.generated.h"

class UGameplayEffect;

/**
 * Enemy melee: face the target, telegraph for AttackWindUp, sphere-sweep in front and apply
 * DamageEffect (GE_Damage, SetByCaller Data.Damage) to players hit, then recover.
 * All numbers come from the avatar's UGSEnemyData. Server-only.
 */
UCLASS()
class BANDITBALLER_API UGSGameplayAbility_MeleeAttack : public UGSGameplayAbility
{
	GENERATED_BODY()

public:
	UGSGameplayAbility_MeleeAttack();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	/** GE_Damage. */
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

public:
	/** Prompt 63 (tests): the current ground slam's centre and marker (a slam enemy, UGSEnemyData::SlamRadius > 0). */
	FVector GetSlamCenter() const { return SlamCenter; }
	class AGSGroundMarker* GetSlamMarker() const { return SlamMarker.Get(); }

private:
	UFUNCTION()
	void OnWindUpFinished();

	UFUNCTION()
	void OnRecoveryFinished();

	void PerformSweep();

	/** Prompt 63: the ground slam (the Heavy): place the circle on the ground in front, toward the target. */
	void StartSlam(class AGSEnemyCharacter& Enemy, const class UGSEnemyData& Data, const AActor* Target);

	/** Prompt 63: the slam lands: every player inside the circle takes the hit (players only). */
	void PerformSlam();

	FVector SlamCenter = FVector::ZeroVector;
	TWeakObjectPtr<class AGSGroundMarker> SlamMarker;
};
