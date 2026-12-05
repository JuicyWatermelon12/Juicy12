# GAS reference

Attributes, gameplay tags, gameplay effects and abilities. Kept current: a prompt that adds one updates this file. (Moved
from docs/PROGRESS.md in Prompt 67c.)


**Attributes** (`UGSAttributeSet`, on the player's PlayerState and on each enemy):

| Attribute | Notes |
|---|---|
| Health / MaxHealth | Clamped 0..MaxHealth; 0 → `State.Dead` via `UGSHealthComponent`. |
| MoveSpeed | Drives MaxWalkSpeed. Player value comes from DA_PlayerMovementSettings (900); enemies from UGSEnemyData ± variance. |
| Damage | Outgoing damage multiplier (player 1.0). Enemies: scales melee AttackDamage / weapon Damage; round-scaled. |
| FireRate | Refire multiplier (1.0): GA_Fire's refire interval divides by it. Raised by the Fire Rate upgrade. |
| PickupRadius | Magnet radius in cm for cash pieces and XP orbs (player 600 since Prompt 72; 300 before). Raised by the Magnet upgrade. |
| XPGain | XP multiplier on kill XP (player 1.0; constructor default 1.0). |
| ReloadSpeed | Reload time divisor for GA_Reload (constructor default 1.0, min 0.1). Not replicated yet. |
| ExtraJumps | Air jumps; AGSCharacter keeps JumpMaxCount = 1 + ExtraJumps (constructor default 0, min 0). Not replicated yet. |
| ExtraDashCharges | Dash charges on top of DA_DashSettings MaxCharges; GA_Dash reads it live (constructor default 0, min 0). Not replicated yet. |
| MagazineSizeMultiplier | Magazine = ceil(weapon MagazineSize × it) for every player weapon, read live by UGSWeaponComponent (constructor default 1, min 0.1). Raised by Bigger Mags. Not replicated yet. |
| HealthOnKill | Health healed per enemy kill credited to the player (UGSHealthOnKillEffect, never above MaxHealth; constructor default 0, min 0). Raised by Leech. Not replicated yet. |
| CritChance | Chance that a hit from the player's weapons is critical; past 1 every hit crits and the rest is the triple-hit chance (TripleCritMultiplier 3) (GSCombat::RollCriticalHit, run stream; damage × DA_CombatSettings CritMultiplier 2). Constructor default 0, clamped to >= 0 (no upper clamp since Prompt 44). Raised by Loaded Dice. Not replicated yet. |
| Pierce | Targets a player shot passes through (UGSGameplayAbility_Fire::TraceShot): up to 1 + Pierce targets, each once, full damage; walls stop it. Constructor default 0, min 0, rounded. Raised by Piercing Rounds. Not replicated yet. |
| SecondWinds | Second Winds left: a hit that would take Health to 0 uses one instead (UGSSecondWindComponent on the PlayerState): Health goes to 30% of MaxHealth (whole points), 2 s of State.Invulnerable, one stack of the upgrade removed. Constructor default 0, min 0, rounded. Raised by Second Wind. Not replicated yet. |
| Shields | Floating shields: each blocks one whole hit in the damage path, then recharges for DA_CombatSettings ShieldCooldown (UGSShieldComponent on the PlayerState; drawn by AGSCharacter's UGSFloatingShieldsComponent). Constructor default 0, min 0, rounded. Raised by Floating Shield. Not replicated yet. |
| PowderKeg | Powder Keg stacks: each of the player's enemy kills explodes with chance stacks × DA_CombatSettings ChancePerStack (3%; past 100% the rest is the chance of a double-size blast, 6 m; run stream; AGSGameMode::RollPowderKegChance / ExplodePowderKeg). The blast is fixed: BlastDamage × Damage in BlastRadius. Constructor default 0, min 0, rounded. Not replicated yet. |
| FloatingGunLevel | Floating Gun picks: 1 = a gun over the right shoulder, 2+ = a second over the left (never more than two), each shooting the nearest enemy (preferring different ones) with pooled projectiles (UGSFloatingGunComponent on the character, AGSFloatingGun, DA_FloatingGunSettings). Constructor default 0, min 0. Raised by Floating Gun. Not replicated yet. |
| FloatingGunPower | Floating Gun weapon power (the total value of the Floating Gun picks: picks 1 and 2 add the rarity multiplier − 1, later picks the multiplier): each point adds DA_FloatingGunSettings DamageBonusPerPower / FireRateBonusPerPower (+10%) to both guns; fractions count. Constructor default 0, min 0. Not replicated yet. |
| RazorCardsLevel | Razor Cards picks: 1 or more = the player throws homing cards at the nearest enemy (UGSRazorCardsComponent on the character, DA_RazorCardsSettings). Constructor default 0, min 0, rounded. Not replicated yet. |
| RazorCardsPower | Razor Cards weapon power (the first pick adds the rarity multiplier − 1, later picks the multiplier): each point adds DA_RazorCardsSettings DamageBonusPerPower / FireRateBonusPerPower (+10%); fractions count. Constructor default 0, min 0. Not replicated yet. |
| BarbedWireLevel | Barbed Wire picks: 1 or more = a ring on the ground around the player hurts every enemy inside it every 0.5 s (UGSBarbedWireComponent on the character, DA_BarbedWireSettings). Constructor default 0, min 0, rounded. Not replicated yet. |
| BarbedWirePower | Barbed Wire weapon power (the first pick adds the rarity multiplier − 1, later picks the multiplier): each point adds DA_BarbedWireSettings DamageBonusPerPower (+10%) and RadiusBonusPerPower (+5%); fractions count. Constructor default 0, min 0. Not replicated yet. |
| DynamiteLevel | Dynamite picks: 1 or more = every 4 s a stick is lobbed at the enemy in range with the most neighbours and explodes where it lands (UGSDynamiteComponent on the character, DA_DynamiteSettings). Constructor default 0, min 0, rounded. Not replicated yet. |
| DynamitePower | Dynamite weapon power (the first pick adds the rarity multiplier − 1, later picks the multiplier): each point adds DA_DynamiteSettings DamageBonusPerPower (+10%) and RadiusBonusPerPower (+5%); fractions count. Constructor default 0, min 0. Not replicated yet. |
| LuckyCoinLevel | Lucky Coin picks: 1 or more = every 1.5 s a coin at the nearest enemy that bounces from enemy to enemy (UGSLuckyCoinComponent on the character, DA_LuckyCoinSettings). Constructor default 0, min 0, rounded. Not replicated yet. |
| LuckyCoinPower | Lucky Coin weapon power (the first pick adds the rarity multiplier − 1, later picks the multiplier): each point adds DA_LuckyCoinSettings DamageBonusPerPower (+10%; fractions count), and every PowerPerBounce (2) full points add a bounce. Constructor default 0, min 0. Not replicated yet. |
| MolotovLevel | Molotov picks: 1 or more = every 5 s a bottle at the nearest enemy that leaves a fire patch on the ground (UGSMolotovComponent on the character, DA_MolotovSettings). Constructor default 0, min 0, rounded. Not replicated yet. |
| MolotovPower | Molotov weapon power (the first pick adds the rarity multiplier − 1, later picks the multiplier): each point adds DA_MolotovSettings DamageBonusPerPower (+10% burn damage) and RadiusBonusPerPower (+5% patch radius); fractions count. Constructor default 0, min 0. Not replicated yet. |
| TomahawkLevel | Tomahawk picks: 1 or more = every 3 s a tomahawk at the nearest enemy that flies out 18 m and back (UGSTomahawkComponent on the character, DA_TomahawkSettings). Constructor default 0, min 0, rounded. Not replicated yet. |
| TomahawkPower | Tomahawk weapon power (the first pick adds the rarity multiplier − 1, later picks the multiplier): each point adds DA_TomahawkSettings DamageBonusPerPower (+10%; fractions count), and every PowerPerTomahawk (3) full points add a tomahawk. Constructor default 0, min 0. Not replicated yet. |
| HealthRegen | Prompt 74 (Regen): health a second during a run (AGSGameMode::TickRegen every DA_CombatSettings RegenInterval 0.5 s; not while dead or at full health). Default 0, min 0. Not replicated yet. |
| Armor | Prompt 74 (Armor): the share of a hit removed after a Floating Shield and before Health / Second Wind, 0..0.99. Its picks multiply: two 5% picks = 0.0975. Default 0. Not replicated yet. |
| Luck | Prompt 74 (Luck): card rarity weights above Common x (1 + Luck) (the Legendary ability chance went with Prompt 78). Default 0, min 0. Not replicated yet. |
| KillCashMultiplier | Prompt 74 (Sticky Fingers): cash from kills x this, the fraction carried to the next kill (AGSPlayerState::TakeKillCashBonus); not the round bonus. Default 1, min 0. Not replicated yet. |
| ProjectileCount | Prompt 75: extra projectiles per attack, the whole part certain and the fraction a chance (GSCombat::RollExtraProjectiles, run stream); the gun, Floating Gun, Razor Cards, Lucky Coin, Tomahawk, Dynamite, Molotov. Default 0, min 0. Not replicated yet. |
| Size | Prompt 75: x the radius of Dynamite and Powder Keg blasts, the Barbed Wire ring and the Molotov patch, and the sweep radius and look of cards, coins and tomahawks. Default 1, min 0.01. Not replicated yet. |
| RaiseTheStakes | Prompt 76: extra guards as a share of a round's crowd: a round that starts gets `CopsByRound` x (1 + it) light guards (UGSWaveDirector, kept per round). Default 0, min 0. Not replicated yet. |
| SpikedJacket | Prompt 78 (the Spiked Jacket item): damage returned to an enemy whose hit reaches the player's Health (after dash invulnerability, a Floating Shield and Armor), x the player's Damage, no crit, through GE_Damage (a crowd guard's touch: DamageCop) with `Damage.Source.SpikedJacket`; the kill is the player's. AGSGameMode::TriggerSpikedJacket. Default 0, min 0. Not replicated yet. |
| WallKicks | Prompt 80 (the Wall Kick item): wall kicks per jump. In the air, the jump input with a steep wall in reach kicks off it before any air jump (`AGSCharacter::TryWallKick`); kicks reset on landing. Default 0, min 0. Not replicated. |
| WallRunTime | Prompt 81 (the Wall Run item): seconds of wall run on top of `DA_PlayerMovementSettings.WallRunBaseTime` (1 s), +0.5 per Common grant, so one grant runs 1.5 s; 0 = no wall run (`AGSCharacter::GetWallRunDuration`). Default 0, min 0. Not replicated. |
| WallRuns | Prompt 81d (the Wall Run item): wall runs per jump, +1 per grant (`GE_Upgrade_WallRun`'s picks modifier); runs started since landing are counted by `AGSCharacter` and reset on landing. Default 0, min 0. Not replicated. |
| Momentum | Prompt 82 (the Momentum item): extra damage per 1 m/s the player moves (flat) faster than their MoveSpeed, +0.02 (2%) per Common grant × rarity. Read at each hit by `GSCombat::GetMomentumMultiplier` (1 + Momentum × m/s over running speed) where damage lands: `UGSAttributeSet` for GE_Damage on a full enemy, `UGSCrowdSubsystem::DamageCop` for a light guard. Default 0, min 0. Not replicated. |
| Trample | Prompt 83 (the Trample item, Legendary only): damage (× the player's Damage, no crit) every enemy takes when the player runs through it at `DA_CrowdSettings.TrampleSpeedScale` 1.5 × running speed or more; light guards are also knocked down (`UGSCrowdSubsystem::UpdateTrample`). +30 per grant. Source tag `Damage.Source.Trample` (run stats "Trample"). Default 0, min 0. Not replicated. |
| IncomingDamage | Meta attribute: GE_Damage writes it, the set converts it to Health loss and records the instigator. |

**Gameplay tags** (native, `Abilities/GSGameplayTags.*`; none in config):
- State: `State.Dead`, `State.Sliding`, `State.Dashing`, `State.Firing`, `State.Reloading`,
  `State.Invulnerable`, `State.Attacking`, `State.SafeZone` (hub: blocks GA_Fire, GE_Damage ignores the target)
- Ability: `Ability.Fire`, `Ability.Reload`, `Ability.Slide`, `Ability.Dash`, `Ability.SwapWeapon`,
  `Ability.Attack.Melee`, `Ability.Attack.Ranged`
- Cooldown: `Cooldown.Slide`, `Cooldown.Dash`
- Damage source (run stats, damage numbers): `Damage.Source.*`, one per weapon and attack; Prompt 78 adds `Damage.Source.SpikedJacket`, Prompt 83 `Damage.Source.Trample`
- SetByCaller data: `Data.UpgradeValue` / `Data.UpgradeMultiplier` / `Data.UpgradePicks` (level-up upgrade effects: total value, 1 + total, picks), `Data.Damage`, `Data.Critical` (1 on a critical hit's damage spec, 2 on a triple hit), `Data.Heal` (health orbs), `Data.Duration` (timed state effects: Second Wind invulnerability), `Data.Cooldown`,
  `Data.HealthMultiplier`, `Data.DamageMultiplier`

**Gameplay Effects** (`Content/BanditBaller/Abilities/`):

| GE | Class | What it does |
|---|---|---|
| `GE_InitPlayerStats` | UGameplayEffect | Instant overrides: MaxHealth 100, Health 100, Damage 1, FireRate 1, PickupRadius 600 (300 before Prompt 72), XPGain 1. Granted through DA_PlayerAbilitySet. |
| `GE_Damage` | `UGSDamageEffect` | SetByCaller `Data.Damage` → IncomingDamage. Blocked by `State.Invulnerable` / `State.Dead` / `State.SafeZone`. All damage uses it. |
| `GE_SafeZone` | `UGSSafeZoneEffect` | Infinite; grants `State.SafeZone`. AGSHubGameMode applies it to every player in the hub. |
| `GE_Cooldown_Slide` | `UGSCooldownEffect_Slide` | Duration from `Data.Cooldown`; grants `Cooldown.Slide`. |
| `GE_Cooldown_Dash` | `UGSCooldownEffect_Dash` | One stack per spent charge; grants `Cooldown.Dash`. |
| `GE_EnemyRoundScaling` | `UGSEnemyRoundScalingEffect` | Infinite; MultiplyCompound MaxHealth / Damage from `Data.HealthMultiplier` / `Data.DamageMultiplier`. |
| `GE_LevelUp_MaxHealth` | `UGSLevelUpMaxHealthEffect` | Infinite, stacking (no limit); +2 MaxHealth per stack (+10 before Prompt 72), one stack per level-up (DA_LevelRewards). |
| `GE_FullHeal` | `UGSFullHealEffect` | Instant; Health = target's current MaxHealth (attribute-based). Unused since Prompt 72 (level-ups heal 10% per level through `UGSHealEffect`). |
| `GE_Upgrade_ReloadSpeed` | `UGSUpgradeEffect_ReloadSpeed` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Multiply (Additive) 1 + total on ReloadSpeed (Data.UpgradeMultiplier) → +10% of base per Common pick (BaseValue on the DA_Upgrade_*). |
| `GE_Upgrade_Damage` | `UGSUpgradeEffect_Damage` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Multiply (Additive) 1 + total on Damage (Data.UpgradeMultiplier) → +10% of base per Common pick (BaseValue on the DA_Upgrade_*). |
| `GE_Upgrade_MoveSpeed` | `UGSUpgradeEffect_MoveSpeed` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Multiply (Additive) 1 + total on MoveSpeed (Data.UpgradeMultiplier) → +8% of base per Common pick (BaseValue on the DA_Upgrade_*). |
| `GE_Upgrade_ExtraJump` | `UGSUpgradeEffect_ExtraJump` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive total on ExtraJumps (Data.UpgradeValue; +1 per Common pick). |
| `GE_Upgrade_DashCharge` | `UGSUpgradeEffect_DashCharge` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive total on ExtraDashCharges (Data.UpgradeValue; +1 per Common pick). |
| `GE_Upgrade_FireRate` | `UGSUpgradeEffect_FireRate` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Multiply (Additive) 1 + total on FireRate (Data.UpgradeMultiplier) → +8% of base per Common pick (BaseValue on the DA_Upgrade_*). |
| `GE_Upgrade_Magnet` | `UGSUpgradeEffect_Magnet` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Multiply (Additive) 1 + total on PickupRadius (Data.UpgradeMultiplier) → +15% of base per Common pick (BaseValue on the DA_Upgrade_*). |
| `GE_Upgrade_BiggerMags` | `UGSUpgradeEffect_BiggerMags` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Multiply (Additive) 1 + total on MagazineSizeMultiplier → +15% per Common pick. |
| `GE_Upgrade_Leech` | `UGSUpgradeEffect_Leech` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive total on HealthOnKill (Data.UpgradeValue; +1 per Common pick). |
| `GE_Upgrade_PiercingRounds` | `UGSUpgradeEffect_PiercingRounds` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive total on Pierce (Data.UpgradeValue; +1 per Common pick). |
| `GE_Upgrade_PowderKeg` | `UGSUpgradeEffect_PowderKeg` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive total on PowderKeg (Data.UpgradeValue; +1 per Common pick). |
| `GE_Upgrade_FloatingShield` | `UGSUpgradeEffect_FloatingShield` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive total on Shields (Data.UpgradeValue; +1 per Common pick). |
| `GE_Upgrade_SecondWind` | `UGSUpgradeEffect_SecondWind` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive total on SecondWinds (Data.UpgradeValue; +1 per Common pick). A used Second Wind takes one pick back. |
| `GE_Upgrade_FloatingGun` | `UGSUpgradeEffect_FloatingGun` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive picks on FloatingGunLevel (Data.UpgradePicks) and total on FloatingGunPower (Data.UpgradeValue). |
| `GE_Upgrade_RazorCards` | `UGSUpgradeEffect_RazorCards` | Infinite, one per upgrade; Additive picks on RazorCardsLevel (Data.UpgradePicks) and total on RazorCardsPower (Data.UpgradeValue). |
| `GE_Upgrade_BarbedWire` | `UGSUpgradeEffect_BarbedWire` | Infinite, one per upgrade; Additive picks on BarbedWireLevel (Data.UpgradePicks) and total on BarbedWirePower (Data.UpgradeValue). |
| `GE_Upgrade_Dynamite` | `UGSUpgradeEffect_Dynamite` | Infinite, one per upgrade; Additive picks on DynamiteLevel (Data.UpgradePicks) and total on DynamitePower (Data.UpgradeValue). |
| `GE_Upgrade_LuckyCoin` | `UGSUpgradeEffect_LuckyCoin` | Infinite, one per upgrade; Additive picks on LuckyCoinLevel (Data.UpgradePicks) and total on LuckyCoinPower (Data.UpgradeValue). |
| `GE_Upgrade_Molotov` | `UGSUpgradeEffect_Molotov` | Infinite, one per upgrade; Additive picks on MolotovLevel (Data.UpgradePicks) and total on MolotovPower (Data.UpgradeValue). |
| `GE_Upgrade_Tomahawk` | `UGSUpgradeEffect_Tomahawk` | Infinite, one per upgrade; Additive picks on TomahawkLevel (Data.UpgradePicks) and total on TomahawkPower (Data.UpgradeValue). |
| (native, no asset) | `UGSTimedInvulnerabilityEffect` | Has duration (SetByCaller `Data.Duration`); grants `State.Invulnerable`. Second Wind applies it for 2 s (DA_CombatSettings `SecondWindInvulnerableEffect` can replace it). |
| `GE_Upgrade_LoadedDice` | `UGSUpgradeEffect_LoadedDice` | Infinite, one per upgrade (SetByCaller totals, Prompt 41); Additive total on CritChance (Data.UpgradeValue; +0.05 per Common pick) (MaxStacks 20 on the upgrade). |
| `GE_Upgrade_XPGain` | `UGSUpgradeEffect_XPGain` | Prompt 74: Multiply (Additive) 1 + total on XPGain (+7% per Common pick). |
| `GE_Upgrade_MaxHealth` | `UGSUpgradeEffect_MaxHealth` | Prompt 74: Additive total on MaxHealth (+15 per Common pick); `bHealsByPickValue`: each pick heals what it added. |
| `GE_Upgrade_Regen` | `UGSUpgradeEffect_Regen` | Prompt 74: Additive total on HealthRegen (+0.3 per Common pick). |
| `GE_Upgrade_Armor` | `UGSUpgradeEffect_Armor` | Prompt 74: Additive total on Armor; the total is 1 - the product of (1 - each pick) (DA_Upgrade_Armor bPicksMultiply). |
| `GE_Upgrade_Luck` | `UGSUpgradeEffect_Luck` | Prompt 74: Additive total on Luck (+0.05 per Common pick). |
| `GE_Upgrade_StickyFingers` | `UGSUpgradeEffect_StickyFingers` | Prompt 74: Multiply (Additive) 1 + total on KillCashMultiplier (+10% per Common pick). |
| `GE_Upgrade_ProjectileCount` | `UGSUpgradeEffect_ProjectileCount` | Prompt 75: Additive total on ProjectileCount (+0.1 per Common pick). |
| `GE_Upgrade_Size` | `UGSUpgradeEffect_Size` | Prompt 75: Multiply (Additive) 1 + total on Size (+8% per Common pick). |
| `GE_Upgrade_RaiseTheStakes` | `UGSUpgradeEffect_RaiseTheStakes` | Prompt 76: Additive total on RaiseTheStakes (+0.1 per Common pick). |
| `GE_Upgrade_SpikedJacket` | `UGSUpgradeEffect_SpikedJacket` | Prompt 78 (an item): Additive total on SpikedJacket (+15 per Common grant). |
| `GE_Upgrade_WallKick` | `UGSUpgradeEffect_WallKick` | Prompt 80 (an item): Additive total on WallKicks (+1 per Common grant; whole units). |
| `GE_Upgrade_WallRun` | `UGSUpgradeEffect_WallRun` | Prompt 81 (an item): Additive total on WallRunTime (+0.5 s per Common grant, × the rarity multiplier); since Prompt 81d also +1 WallRuns per grant (Data.UpgradePicks). |
| `GE_Upgrade_Momentum` | `UGSUpgradeEffect_Momentum` | Prompt 82 (an item): Additive total on Momentum (+0.02 per Common grant, × the rarity multiplier). |
| `GE_Upgrade_Trample` | `UGSUpgradeEffect_Trample` | Prompt 83 (a Legendary-only item): Additive total on Trample (+30 per grant). |

Since Prompt 78 `GE_Upgrade_DashCharge`, `_ExtraJump`, `_FloatingShield`, `_PiercingRounds`, `_Leech`, `_PowderKeg`, `_SecondWind` and `_SpikedJacket` (and since Prompts 80–81 `_WallKick` and `_WallRun`) are item effects: UGSItemComponent (on the PlayerState) applies them with the same SetByCaller totals as the upgrades (`UGSUpgradeComponent::ApplyStackEffect`).
| (native, no asset) | `UGSHealEffect` | Instant; Health + SetByCaller `Data.Heal`, clamped to MaxHealth. AGSGameMode::AwardHealthPickup applies it when a health orb is collected (DA_CashSettings `HealthOrbHealEffect` can replace it). |
| (native, no asset) | `UGSHealthOnKillEffect` | Instant; Health + the target's HealthOnKill (captured live). AGSGameMode applies it to the killer per enemy kill (`HealthOnKillEffect`). |

**Abilities:**
- Player (`DA_PlayerAbilitySet`): `GA_Fire`, `GA_Reload`, `GA_SwapWeapon`, `GA_Slide`, `GA_Dash`.
- Enemies (`DA_EnemyAbilities_*`): `GA_MeleeAttack`, `GA_EnemyFire`, `GA_GrenadeThrow` (Prompt 64, the Grenadier),
  `GA_SniperShot` (Prompt 65, the Sniper). The Drone (Prompt 66) uses `GA_EnemyFire` (`DA_EnemyAbilities_Drone`).

