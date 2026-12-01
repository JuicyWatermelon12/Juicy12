// BanditBaller

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GSEnemyShieldComponent.generated.h"

class AGSEnemyCharacter;
class AGSPlayerController;
class UGSEnemyData;
class UStaticMeshComponent;
struct FGameplayEffectSpec;
struct FGameplayTagContainer;

/**
 * Prompt 62: the riot shield of a full enemy (the Shield; UGSEnemyData ShieldHealth > 0). While it is up, single-target
 * hits that arrive inside the front arc (the rifle and pistol, the Floating Gun, Razor Cards, the Lucky Coin, the
 * Tomahawk) damage the shield instead of the body; area damage, a shot with Pierce left (Damage.PiercesTarget) and hits
 * from outside the arc get through. The enemy turns toward its target at a limited rate while the shield is up. At 0 the
 * shield breaks and drops off, and the enemy fights like UGSEnemyData::ShieldBrokenData (the full Beat Cop).
 * Server-side state; not replicated (TODO(co-op)).
 */
UCLASS(ClassGroup = (Enemy), meta = (BlueprintSpawnableComponent))
class BANDITBALLER_API UGSEnemyShieldComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGSEnemyShieldComponent();

	/** Server, after the enemy's stats: raise the shield if its data has one (ShieldHealth x HealthScale). */
	void InitShield(const UGSEnemyData* Data, float HealthScale);

	/** The shield is up (has health left). */
	bool IsShieldUp() const { return bUp; }
	bool IsBroken() const { return bBroken; }
	float GetShieldHealth() const { return Health; }
	float GetMaxShieldHealth() const { return MaxHealth; }
	int32 GetHitsBlocked() const { return HitsBlocked; }

	/** The damage path (UGSAttributeSet): true if the shield takes this hit instead of the body. */
	bool TryBlockHit(const FGameplayEffectSpec& Spec, float Damage);

	/** The rule on its own: would a hit with these spec tags, flying along ArrivalDirection, be stopped? */
	bool WouldBlock(const FGameplayTagContainer& SpecTags, const FVector& ArrivalDirection) const;

	/** The sources a riot shield stops: the guns and the single-target weapons (never area damage). */
	static bool IsBlockableSource(const FGameplayTagContainer& SpecTags);

	/** Take Damage off the shield (spark, grey number for Attacker), breaking it at 0. */
	void DamageShield(float Damage, const FVector& Where, AGSPlayerController* Attacker);

	/** Break now: effect and sound, the shield drops off, the enemy switches to its broken-shield data. */
	void BreakShield();

	/** The shield's mesh component (one of the enemy's MeshAttachments; null if none). */
	UStaticMeshComponent* GetShieldMeshComponent() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	AGSEnemyCharacter* GetEnemy() const;

	UPROPERTY(Transient)
	TObjectPtr<const UGSEnemyData> Data;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> DroppedShield;

	float Health = 0.f;
	float MaxHealth = 0.f;
	int32 HitsBlocked = 0;
	bool bUp = false;
	bool bBroken = false;
	FTimerHandle DropTimer;
};
