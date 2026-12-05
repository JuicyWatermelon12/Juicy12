// BanditBaller

#include "GSGameplayTags.h"

namespace GSGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dead, "State.Dead", "Character is dead.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Sliding, "State.Sliding", "Character is sliding.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Dashing, "State.Dashing", "Character is dashing.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Firing, "State.Firing", "Weapon is firing (between shots).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Reloading, "State.Reloading", "Weapon is reloading.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Invulnerable, "State.Invulnerable", "Damage effects are blocked (e.g. dash i-frames).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Attacking, "State.Attacking", "Enemy is performing an attack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_SafeZone, "State.SafeZone", "In the safe hub (GE_SafeZone): can't fire, damage effects are blocked.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Fire, "Ability.Fire", "Fire the equipped weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Reload, "Ability.Reload", "Reload the equipped weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Slide, "Ability.Slide", "Slide.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dash, "Ability.Dash", "Dash.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_SwapWeapon, "Ability.SwapWeapon", "Swap to the next weapon.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Melee, "Ability.Attack.Melee", "Enemy melee attack.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Attack_Ranged, "Ability.Attack.Ranged", "Enemy ranged attack (aimed burst).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Slide, "Cooldown.Slide", "Slide is on cooldown.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Dash, "Cooldown.Dash", "Dash is on cooldown.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Damage, "Data.Damage", "SetByCaller magnitude for damage.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Critical, "Data.Critical", "SetByCaller on a damage spec: 1 = a critical hit, 2 = a triple hit (damage numbers show it).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Heal, "Data.Heal", "SetByCaller magnitude for heals (health orbs).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_Gun, "Damage.Source.Gun", "Damage from the player's own guns (GA_Fire: rifle, pistol).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_FloatingGun, "Damage.Source.FloatingGun", "Damage from the Floating Gun's projectiles.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_RazorCards, "Damage.Source.RazorCards", "Damage from Razor Cards.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_BarbedWire, "Damage.Source.BarbedWire", "Damage from the Barbed Wire ring.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_PowderKeg, "Damage.Source.PowderKeg", "Damage from Powder Keg blasts.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_Dynamite, "Damage.Source.Dynamite", "Damage from Dynamite blasts.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_LuckyCoin, "Damage.Source.LuckyCoin", "Damage from the Lucky Coin.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_Molotov, "Damage.Source.Molotov", "Damage from Molotov fire patches.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_Tomahawk, "Damage.Source.Tomahawk", "Damage from Tomahawks.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_DroneBlast, "Damage.Source.DroneBlast", "Damage from a shot-down Drone's explosion (Prompt 66; the player's damage).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_SpikedJacket, "Damage.Source.SpikedJacket", "Damage the Spiked Jacket item returns to an enemy that hit the player (Prompt 78).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_Source_Trample, "Damage.Source.Trample", "The Trample item: enemies the fast player runs through (Prompt 83).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Damage_PiercesTarget, "Damage.PiercesTarget", "A player shot that still has Pierce left at this target: it passes through a riot shield (Prompt 62).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Duration, "Data.Duration", "SetByCaller duration for timed state effects (Second Wind invulnerability).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Cooldown, "Data.Cooldown", "SetByCaller duration for cooldown effects.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_HealthMultiplier, "Data.HealthMultiplier", "SetByCaller MaxHealth multiplier (enemy round scaling).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_DamageMultiplier, "Data.DamageMultiplier", "SetByCaller Damage multiplier (enemy round scaling).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_UpgradeValue, "Data.UpgradeValue", "SetByCaller on a level-up upgrade effect: the total value of every pick of it (additive modifiers).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_UpgradeMultiplier, "Data.UpgradeMultiplier", "SetByCaller on a level-up upgrade effect: 1 + the total value of every pick (Multiply (Additive) modifiers).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_UpgradePicks, "Data.UpgradePicks", "SetByCaller on a level-up upgrade effect: how many times it was picked (the Floating Gun's gun count).");
}
