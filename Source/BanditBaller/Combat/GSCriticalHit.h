// BanditBaller

#pragma once

#include "CoreMinimal.h"

class UAbilitySystemComponent;

/** The outcome of one critical-hit roll. */
struct FGSCritRoll
{
	bool bCritical = false;

	/** A triple hit: a crit chance past 100% (Loaded Dice) made this crit deal TripleCritMultiplier. */
	bool bTriple = false;

	/** Multiply the hit's damage by this (CritMultiplier on a crit, TripleCritMultiplier on a triple, otherwise 1). */
	float DamageMultiplier = 1.f;

	/** 0 = a normal hit, 1 = critical, 2 = triple: the SetByCaller Data.Critical value and the damage number's look. */
	uint8 GetLevel() const { return bTriple ? 2 : (bCritical ? 1 : 0); }
};

namespace GSCombat
{
	/**
	 * Rolls whether one hit from Source (a player's ASC) is critical: chance = Source's CritChance attribute, on the run
	 * stream (UGSRunRandom). A crit multiplies damage by CritMultiplier (DA_CombatSettings on the GameMode, 2.0 by
	 * default). Past 100% every hit crits, and CritChance - 1 is the chance that it is a triple hit instead
	 * (TripleCritMultiplier, 3.0): 130% = every hit crits, 30% of them triple. Server only. Call it once per hit that
	 * lands on a target (GA_Fire, the Floating Gun's projectiles).
	 * A chance of exactly 0 or 1 (and a triple chance of 0 or 1) needs no dice, so it doesn't touch the run stream: runs
	 * without Loaded Dice replay as before. The caller sets SetByCaller Data.Critical = GetLevel() on a crit.
	 */
	BANDITBALLER_API FGSCritRoll RollCriticalHit(const UAbilitySystemComponent* Source);

	/** The chance (0..1) that a crit is triple at CritChance (130% -> 0.3). */
	BANDITBALLER_API float GetTripleCritChance(float CritChance);

	/**
	 * Clamp a chance to 0..1 and snap values within 0.0001 of 0 or 1 to them. Chances built from summed pick values
	 * (20 x 0.05) carry float noise (1.0000001); snapping keeps "exactly 100%" a sure thing that needs no dice.
	 */
	BANDITBALLER_API float SnapChance(float Chance);
}

/** Prompt 75: the stats that reach every weapon (Fire Rate, Projectile Count, Size). */
namespace GSCombat
{
	/** Source's FireRate (1 without one, at least 0.01): every automatic weapon's time between attacks is divided by it. */
	BANDITBALLER_API float GetFireRate(const UAbilitySystemComponent* Source);

	/** Source's Size (1 without one, at least 0.01): blast, ring and patch radii and how wide cards, coins and tomahawks hit. */
	BANDITBALLER_API float GetSize(const UAbilitySystemComponent* Source);

	/**
	 * Prompt 82, Momentum: the share of extra damage Source's hits deal right now: its Momentum attribute (0.02 per Common
	 * grant) x every 1 m/s its avatar moves (flat) faster than its MoveSpeed (running speed). 0 without the item, standing
	 * or running. Read at the moment of each hit.
	 */
	BANDITBALLER_API float GetMomentumBonus(const UAbilitySystemComponent* Source);

	/** 1 + GetMomentumBonus: what every hit from Source is multiplied by (with the Damage stat already in it). */
	BANDITBALLER_API float GetMomentumMultiplier(const UAbilitySystemComponent* Source);

	/**
	 * How many extra projectiles one attack from Source sends (Projectile Count): the whole part of the ProjectileCount
	 * attribute is certain, its fraction is rolled once on the run stream (no dice at a whole value, so a player without
	 * the card replays as before). 1.5 = one extra, and a 50% chance of a second. No cap. Server only.
	 */
	BANDITBALLER_API int32 RollExtraProjectiles(const UAbilitySystemComponent* Source);
}
