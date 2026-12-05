# BanditBaller — Progress archive: M2b, M2c and the last four weapons

Unchanged from docs/PROGRESS.md (moved in Prompt 67c). Index: `docs/progress/archive.md`.

## Design update — M2b upgrades

(Partly replaced by **Design update — upgrade rework (M2c)**: rarity is rolled per card instead of fixed per
upgrade, there are no MaxStacks, and Floating Gun is a weapon. The checkpoint planned here as Prompt 40 is now
Prompt 48.)

Prompt 29. Docs only; no code changed. **M2b** is a block of eleven level-up upgrades after M2 (complete) and before
the market (M3). It grows DA_UpgradePool from 4 to 15 upgrades.

**The upgrades (user).** All of them stack with no cap unless noted. Every number is a starting value and lives in
data.

| Upgrade | Rarity | Per pick | MaxStacks | Attribute | Prompt |
|---|---|---|---|---|---|
| Fire Rate | Common | +8% FireRate | none | `FireRate` (exists) | 31 |
| Magnet | Common | +15% PickupRadius (cash and XP orbs) | none | `PickupRadius` (exists) | 31 |
| Bigger Mags | Common | +15% magazine size | none | new | 32 |
| Dash Charge | Rare | +1 dash charge. The player now starts with 1 charge instead of 2 | none | new | 30 |
| Floating Shield | Rare | +1 shield | none | new | 36 |
| Loaded Dice | Rare | +5% chance for a shot to deal double damage | 20 (= 100%) | new | 33 |
| Leech | Rare | Heal 1 health per kill | none | new | 32 |
| Floating Gun | Epic | 1st pick: a gun over the right shoulder; 2nd: a gun over the left; 3rd and later: +10% damage and +10% fire rate for the guns | none | new | 38, 39 |
| Piercing Rounds | Epic | Shots pass through 1 more enemy | none | new | 34 |
| Powder Keg | Epic | +3% chance that an enemy the player kills explodes and damages enemies nearby (fixed blast; changed in 35c, was "every kill explodes, the blast grows") | 34 (= 100%) | new | 35, 35c |
| Second Wind | Legendary | Survive one killing blow and come back at 30% health | none | new | 37 |

- After M2b the pool holds Common 6 (Reload Speed, Damage, Move Speed + 3), Rare 5 (Extra Jump + 4), Epic 3 and
  Legendary 1. The Epic and Legendary tiers are no longer empty, so all four rarity weights (100 / 20 / 6 / 1, still
  placeholders) start to matter.
- **Floating Shield:** the shields float around the player. Any attack that would damage the player uses up one
  shield instead, and that shield comes back after 10 s.
- **Floating Gun:** the first gun floats above the player's right shoulder, slightly higher than the head, and fires
  projectiles at enemies on its own. The second floats above the left shoulder at the same height. From the 3rd pick
  on, each pick gives the guns +10% damage and +10% fire rate.
- **Second Wind:** one killing blow survived per pick, so each pick is used up when it saves the player.

**Rules for every M2b upgrade (user)**
1. **The Extra Jump pattern:**
   - an attribute changed by an infinite, stacking upgrade effect (`GE_Upgrade_<Name>`, a `UGSUpgradeEffect`
     subclass);
   - a `DA_Upgrade_<Name>` asset with the name, a description with the per-pick value, the rarity and MaxStacks;
   - an entry in DA_UpgradePool;
   - a short name for `gs.Upgrade.Grant` (the asset suffix, e.g. `gs.Upgrade.Grant PowderKeg`; the lookup already
     accepts it);
   - a line in `gs.Upgrade.List`.
2. **The order when the player is attacked:**
   1. dash invulnerability (`State.Invulnerable`) blocks the hit;
   2. otherwise a Floating Shield takes it;
   3. otherwise it comes off Health;
   4. if the hit would kill, Second Wind saves the player.
3. **Kills by the Floating Gun and Powder Keg count as the player's kills:** cash drop, XP orb, combo and Leech.
4. **Randomness and damage:** new random rolls use the run stream (`UGSRunRandom`), e.g. the Loaded Dice roll. All
   damage goes through GE_Damage, including the Floating Gun's projectiles and Powder Keg blasts.
5. **Single-player only, co-op-ready as usual:** no new RPCs or replication. New attributes are not replicated, like
   ReloadSpeed and ExtraJumps, and the gaps get `TODO(co-op)`.

**Changes to existing values and tests**
- Dash: the player starts with 1 charge instead of 2 (`MaxCharges` 2 in DA_DashSettings today; Prompt 30).
  - With one charge the dash icon shows no "N/M" count, since `UGSAbilityIconWidget` only shows it above 1.
  - Tests that dash more than once within the 3 s recharge need checking in Prompt 30.
- Tests and the simulator that assume the 4-upgrade pool (`Upgrades.Offers`: 4 upgrades, Rare in ~42% of offers,
  no Epic / Legendary) change in the prompt that adds each upgrade.

**Already in the code** (checked for this plan)
- `FireRate` already scales the player's refire interval (`UGSWeaponData::GetRefireInterval`, GA_Fire).
- `PickupRadius` drives the magnet that cash and XP orbs share.
- The magazine size is `UGSWeaponData::MagazineSize`. `UGSWeaponComponent` (new weapon, reload, "mag full") and the
  HUD's ammo counter read it directly; no attribute scales it yet.
- Dash charges come from `UGSDashSettings::MaxCharges`; GA_Dash allows a dash while its GE_Cooldown_Dash stacks are
  below that.
- (Built in Prompt 33: `Data.Critical` now marks critical hits.) Crits were stubbed. `UGSAttributeSet` passed `bCritical = false` to the damage numbers (`TODO(crits)`), and the HUD
  already draws critical damage numbers. Loaded Dice's double damage can use that path.
- Player shots are hitscan and stop at the first hit. Piercing and the Floating Gun's projectile are new. (Piercing:
  built in Prompt 34, `UGSGameplayAbility_Fire::TraceShot`.)

**Open questions** (settled in each upgrade's prompt; not decided)
- ~~Bigger Mags: how the size rounds (rifle 30 × 1.15 = 34.5, pistol 12 × 1.15 = 13.8). Does a pick fill the extra
  rounds at once?~~ Decided in Prompt 32: rounded up; a pick doesn't refill.
- ~~Floating Shield:~~ Settled in Prompt 36 and confirmed by the user:
  - ~~Does a hit that a shield takes end the kill combo or cost the no-damage round bonus?~~ No: a blocked hit is no
    health lost, so the combo goes on and the no-damage bonus is kept.
  - ~~Does the 10 s recharge pause with the game, like the combo window?~~ Yes: a world timer.
- ~~Loaded Dice and Piercing Rounds: do they also apply to the Floating Gun's projectiles? Is a piercing shot one dice
  roll for every enemy it hits?~~ Decided in Prompts 33 and 38: every hit rolls (so a piercing shot rolls per enemy
  hit), the Floating Gun's projectiles roll too (`GSCombat::RollCriticalHit`), and Piercing Rounds doesn't apply to
  them.
- ~~Powder Keg: does an enemy killed by a blast explode too (a chain)? Does "bigger" mean the radius only, or the
  damage too?~~ Decided in Prompt 35: yes, chains, each link 0.1 s after the last; both radius and damage grow.
  Changed in Prompt 35c: stacks raise the chance to explode (3% each), the blast stays the same, and each chain kill
  rolls the chance too.
- Floating Gun: ~~does the player's Damage upgrade scale the guns? Which enemy does a gun target?~~ Decided in Prompt
  38: the gun's damage is × the player's Damage attribute, and it targets the nearest living enemy in range with a
  clear line. Still open: does the player's Fire Rate also speed up the guns? (Today it doesn't.)
- ~~Second Wind: is there a short invulnerability after coming back?~~ Decided in Prompt 37 (user): yes, 2 s.

**Docs changed**
- CLAUDE.md: the game summary says the upgrade pool grows to 15 in M2b.
- This file:
  - the game summary, the intro and the step table;
  - this entry;
  - **Decided (user)** and **Next up** (the M2b block, Prompts 29–40, before M3);
  - the known issue about empty Epic and Legendary tiers.

## M2b — More level-up upgrades (Prompts 29–39; checkpoint in Prompt 48)

Prompt 29 is the design update above.

### Prompt 30 — Dash Charge
- **New attribute `ExtraDashCharges`** (`UGSAttributeSet`, constructor default 0, clamped to ≥ 0; not replicated,
  `TODO(co-op)`, like ExtraJumps).
- **GA_Dash** (`UGSGameplayAbility_Dash`): max charges = `DA_DashSettings.MaxCharges` + ExtraDashCharges (rounded).
  - `GetMaxCharges` reads the attribute live on every check (`CheckCooldown`, `GetCooldownDisplayInfo`), with no
    cached value. So a pick counts from the next press, and a charge added while every charge is recharging is ready
    at once.
  - New `GetAvailableCharges` and the static `FindGrantedDash(ASC)` (debug and tests).
  - Recharge unchanged: GE_Cooldown_Dash stacks, one per spent charge, come back one after another, 3 s each.
- **DA_DashSettings `MaxCharges` 2 → 1** (asset value; the class default stays 2): the player starts a run with one
  dash.
- **Assets:**
  - `Abilities/GE_Upgrade_DashCharge` (`UGSUpgradeEffect_DashCharge`, Additive +1 ExtraDashCharges per stack).
  - `Data/Upgrades/DA_Upgrade_DashCharge`: Rare, MaxStacks 0 (no cap), "+{PerStack} dash charge per stack."
  - Added to DA_UpgradePool, which now holds 5 upgrades.
- **Dash icon** (WBP_AbilityIcon): display logic unchanged. With one charge it shows READY or the countdown; from two
  charges up, the count ("3/4  3.0s"). It reads the ability every frame, so it follows a pick on the next frame.
  New test hooks `GetAbilityTag()` / `GetStatusString()`.
- **Debug:**
  - `gs.Upgrade.Grant DashCharge [N]` (short name from the asset).
  - `gs.Upgrade.List` adds ExtraJumps to its Stats line and a new line `Dash charges: 4 (base 1 + ExtraDashCharges
    3), 4 ready`.
  - `get_player_attributes` and `gs.SetAttr` pick up the new attribute on their own.
- **Offer odds:** the Rare tier is still in ~42% of offers, but Extra Jump and Dash Charge now share it (each ~24.5%;
  Extra Jump was 41.7%).
- **Tests:**
  - New `Upgrades.DashCharge`.
  - `Upgrades.Offers` expects 5 upgrades. Its Rare check (~42% of offers) still holds: with 3 Commons and 2 Rares
    neither tier runs out within one offer.
  - No other test needed a change: only `Abilities.DashInvulnerabilityBlocksDamage` uses GA_Dash, and it dashes
    once. `Upgrades.ExtraJump` and `Map.Boundary` call `StartDash` directly (no charges).
- **PIE check** (town, god mode, round paused):
  - Before: the dash icon showed READY.
  - `gs.Upgrade.Grant DashCharge 3` → three `[upgrade]` lines and "x3 granted". The icon showed "4/4" and the
    "x3 Dash Charge" icon appeared under the XP bar.
  - `gs.Upgrade.List`: "DA_Upgrade_DashCharge [Rare] x3/inf: +1 dash charge per stack" and "Dash charges: 4 (base 1
    + ExtraDashCharges 3), 4 ready".
  - `GSPress Ability.Dash` → the icon showed "3/4  3.0s".
- **Full suite:** 36 tests, all passing, in 82.5 s.

### Prompt 31 — Fire Rate + Magnet
Two Common upgrades on attributes that already existed, so no new attribute and no gameplay code beyond the effects.
- **Effects** (`Abilities/GSGameplayEffects.h`, the `UGSUpgradeEffect` pattern: Multiply (Additive) 1 + bonus, so N
  stacks give base × (1 + bonus × N)):
  - `UGSUpgradeEffect_FireRate` → `Abilities/GE_Upgrade_FireRate`: ×1.08 on `FireRate`. GA_Fire already divides the
    refire interval by FireRate (`UGSWeaponData::GetRefireInterval`), for every player weapon.
  - `UGSUpgradeEffect_Magnet` → `Abilities/GE_Upgrade_Magnet`: ×1.15 on `PickupRadius`. Cash pieces and XP orbs
    share the magnet (`AGSCashPickup::FindPlayerInRange`), so both reach further.
- **Assets** (Common, MaxStacks 0 = no cap, placeholder icon):
  - `Data/Upgrades/DA_Upgrade_FireRate`: "+{PerStack}% fire rate per stack."
  - `Data/Upgrades/DA_Upgrade_Magnet`: "+{PerStack}% pickup radius per stack (cash and XP orbs)."
  - Both added to DA_UpgradePool (7 upgrades).
- **`gs.Upgrade.List`:** the Stats line now prints ReloadSpeed, Damage, FireRate, MoveSpeed, PickupRadius and
  ExtraJumps. Short names `gs.Upgrade.Grant FireRate` / `gs.Upgrade.Grant Magnet`.
- **Offer odds** (simulator, 10,000 offers, seed 1): each Common is in ~50% of offers, down from ~84%. That includes
  Damage, which now competes with four other Commons. The Rare tier is unchanged at 41.7% (Dash Charge 24.6%, Extra
  Jump 24.5%).
- **Tests:**
  - New `Upgrades.FireRateAndMagnet`.
  - `Upgrades.Offers` expects 7 upgrades; its Rare check still holds (5 Commons and 2 Rares: neither tier runs out
    within one offer).
- **Measured in the test** (held rifle fire, normal game speed, editor throttling off): 0.111 s between shots at
  FireRate 1 (refire 0.100 s) and 0.067 s at FireRate 1.8 (refire 0.056 s). Every re-fire comes about one frame
  (~11 ms) after its refire interval. Fixed in Prompt 31b (now exactly 0.100 s and 0.0556 s).
- **PIE check** (town, god mode, round paused):
  - `gs.Upgrade.Grant FireRate 5` → FireRate 1.40. `gs.Upgrade.Grant Magnet 4` → PickupRadius 480
    (`get_player_attributes` before: 1 and 300).
  - `gs.Upgrade.List`: "DA_Upgrade_FireRate [Common] x5/inf: +8% fire rate per stack.", "DA_Upgrade_Magnet [Common]
    x4/inf: +15% pickup radius per stack (cash and XP orbs).", "Stats: ReloadSpeed 1.00, Damage 1.00, FireRate 1.40,
    MoveSpeed 900, PickupRadius 480, ExtraJumps 0".
  - The HUD showed the "x5 Fire Rate" and "x4 Magnet" icons under the XP bar.
- **Full suite:** 37 tests, all passing, in 84.9 s.

### Prompt 31b — Fix: exact fire rate for held fire
Fixes the known issue found in Prompt 31: every held full-auto shot came about a frame late, because GA_Fire ended
after each refire interval and the character's next tick re-activated it.
- **GA_Fire (`UGSGameplayAbility_Fire`) keeps a held burst going inside one activation:**
  - The press fires the first shot. Each later shot is scheduled one refire interval after the previous shot's
    *scheduled* time (`LastShotTime`), on a world timer. It is never timed from the frame the timer happened to fire
    on, so the rate doesn't drift and doesn't depend on the frame rate.
  - **Catch-up:** if one frame spans more than one interval, that frame fires every shot it owes, so the average rate
    stays exact (capped at 256 per update as a runaway guard).
  - **The interval** (weapon RPM × FireRate) is read again for every shot. A FireRate attribute change also re-times the
    pending shot, so a change in the middle of a burst applies from the next shot. This covers a Fire Rate pick on
    the upgrade screen.
  - **Before every shot** it checks what an activation checks (`CanActivateAbility`: not dead, not reloading, no safe
    zone, a weapon equipped), then that the weapon is full auto, the input is still held
    (`UGSAbilitySystemComponent::IsAbilityInputHeld`, new) and there is ammo.
    - Released, semi-auto or empty: it ends normally, and an empty magazine still starts the auto-reload.
    - Dead, safe zone, reloading or no weapon: it ends as cancelled.
    - Either way it ends at the time the next shot would have been due. So State.Firing still lasts one refire
      interval past the last shot: reload and weapon swap stay blocked until then and work right after.
  - Unchanged: semi-auto fires once per press; a press while active does nothing (tapping can't beat the interval);
    the game pause stops the world timer, so it pauses a burst; spread, recoil, damage, ammo per shot and
    GA_EnemyFire.
  - `ShouldRetriggerWhileInputHeld` still starts a new burst while fire stays held after one ended (after the
    auto-reload, or after leaving a safe zone).
  - `TODO(co-op)`: per-shot server sync for a held burst (the loop runs where the input is held).
- **The rifle's held rate is now exactly 600 rounds a minute** (0.100 s between shots); it was ~540 at ~90 fps. Fire
  Rate ×1.8 now gives exactly 0.0556 s (it gave ×1.66 before).
- **Tests:**
  - New `Weapons.HeldFire`. Its burst helpers (`FHeldBurst`, `PollBurst`, `CheckBurst`) check every frame that the
    shot count equals 1 + floor(elapsed / interval), which holds at any frame rate and time dilation.
  - `Upgrades.FireRateAndMagnet` now checks the exact schedule and averages: 0.1007 s over 12 rifle shots (one 0.11 s
    hitch in that run) and 0.0556 s over 16 shots at FireRate 1.8.
  - No other test allowed for the lost frame. `Balance.TimeToKill` counts shots, and its measured times now equal the
    ideal ones (e.g. round 10 melee: 6 rifle shots in 0.50 s).
- **Measured in `Weapons.HeldFire`** (game time ×4):
  - A whole 30-round magazine held: 0.1000 s apart. The auto-reload started 0.4 ms after the 31st shot would have
    been due (the first frame after it).
  - After a mid-burst change to FireRate 1.8: 0.0556 s.
  - Game time ×16 (frames up to 0.13 s, longer than the 0.0556 s interval): up to 3 shots in one frame, and the count
    matched the schedule in every frame.
- **PIE check** (town, god mode, round paused):
  - Fire was held with the engine's console input injection (`Input.+key LeftMouseButton` / `Input.-key
    LeftMouseButton`).
  - Held: the rifle emptied its magazine, auto-reloaded to 30, and ammo kept dropping (30 → 29 → 28) while held.
    After the release it stayed at 28.
  - No warnings from the fire code.
- **Full suite:** 38 tests, all passing, in 91.4 s.

### Prompt 32 — Bigger Mags + Leech
- **Bigger Mags (Common, no cap):**
  - New attribute `MagazineSizeMultiplier` (default 1, clamped to ≥ 0.1; not replicated, `TODO(co-op)`).
  - `UGSWeaponComponent::GetMagazineSize(Data)` = ceil(`MagazineSize` × multiplier), read live from the owner's ASC.
    Owners without the attribute get the plain MagazineSize. A small margin (−0.001) keeps float noise on an exact
    product from adding a round (30 × 1.6 = 48, not 49).
  - It is used for a new weapon's first magazine, reload refills (`RefillCurrentMagazine`), "magazine full" (so a
    reload is offered again after a pick) and the HUD's "ammo / magazine" (read every frame, so it follows a pick at
    once). New `GetCurrentMagazineSize()`. It applies to both weapons.
  - **A pick doesn't refill:** the rounds in the magazine stay; the next reload fills to the new size.
  - `UGSUpgradeEffect_BiggerMags` → `Abilities/GE_Upgrade_BiggerMags` (×1.15 per stack, additive like the other %
    upgrades). `Data/Upgrades/DA_Upgrade_BiggerMags`: "+{PerStack}% magazine size per stack (all weapons, rounded up)."
  - Sizes: rifle 30 → 35 / 39 / 44 / 48 for 1–4 stacks; pistol 12 → 14 / 16 / 18 / 20.
- **Leech (Rare, no cap):**
  - New attribute `HealthOnKill` (default 0, clamped to ≥ 0; not replicated, `TODO(co-op)`).
  - `AGSGameMode::HandleEnemyKilled`: for an enemy kill credited to a player (the same killer the combo uses; target
    dummies don't count), applies `HealthOnKillEffect` to the killer.
    - The effect is `UGSHealthOnKillEffect`, a native instant GE: Health + the target's own HealthOnKill, captured live.
      It is set on AGSGameMode in C++ and can be overridden on BP_GSGameMode.
    - Health's existing clamp keeps it at or below MaxHealth. It is skipped with HealthOnKill 0 or a dead killer.
    - Log: `[upgrade] <PS>: Leech +N on kill -> Health A -> B`.
  - Kills by the Floating Gun and Powder Keg will heal too, once they go through this kill path (M2b rule).
  - `UGSUpgradeEffect_Leech` → `Abilities/GE_Upgrade_Leech` (+1 HealthOnKill per stack). `Data/Upgrades/DA_Upgrade_Leech`:
    "Heal +{PerStack} health per kill, per stack."
- **Pool:** both added to DA_UpgradePool (9 upgrades: 6 Common, 3 Rare).
- **Debug:**
  - `gs.Upgrade.Grant BiggerMags` / `Leech`.
  - `gs.Upgrade.List` adds MagazineSizeMultiplier and HealthOnKill to its Stats line, and a "Magazine: ammo / size" line.
  - HUD test hook `GetAmmoText()`.
- **Offer odds** (10,000 offers, seed 1): each Common ~42% of offers, each Rare ~16.5%. The Rare tier is still 41.7%.
- **Tests:**
  - New `Upgrades.BiggerMagsAndLeech`.
  - `Upgrades.Offers` expects 9 upgrades; its Rare check still holds (6 Commons, 3 Rares).
  - The held-fire helper's magazine size reads the weapon component.
  - First run note: holding fire "for 2 shots" right after PIE started fired 10, because a long first frame at ×4 made
    the burst catch up (correct behaviour). The test now taps twice instead.
- **PIE check** (town, round paused):
  - `gs.Upgrade.Grant BiggerMags 2`, `gs.Upgrade.Grant Leech 3`, `gs.Damage.Self 20` (god off), `gs.Spawn MeleeBandit 1`
    + `gs.KillAll`.
  - Log: "Leech +3 on kill -> Health 80 -> 83", "MagazineSizeMultiplier 1.30, HealthOnKill 3", "Magazine: 30 / 39".
  - The HUD showed "83 / 100" and the rifle at "30 / 39" (not refilled).
- **Full suite:** 39 tests, all passing, in 92.0 s.

### Prompt 33 — Loaded Dice (critical hits)
- **New attribute `CritChance`** (default 0, clamped to 0..1; not replicated, `TODO(co-op)`).
- **The roll, one function for every player damage source:** `GSCombat::RollCriticalHit(SourceASC)` in
  `Combat/GSCriticalHit.*` returns `FGSCritRoll { bCritical, DamageMultiplier }`. GA_Fire calls it; the Floating Gun
  will too (Prompt 38).
  - Chance = the source's CritChance, rolled with `UGSRunRandom::RollChance` on the run stream.
  - At 0 (no Loaded Dice) and at 1 (20 stacks) it needs no dice and leaves the run stream untouched, so runs without
    the upgrade replay exactly as before.
  - A crit multiplies the hit's damage by `CritMultiplier`.
- **`Combat/GSCombatSettings.h` (`UGSCombatSettings`) → `Data/DA_CombatSettings`**, set as `CombatSettings` on
  BP_GSGameMode: `CritMultiplier` 2.0. Without the asset the class defaults apply.
- **GA_Fire:** one roll per hit that lands on a target with an ASC (misses don't roll). Damage = weapon damage × the
  Damage attribute × the crit multiplier. A critical spec carries the new SetByCaller **`Data.Critical`** = 1.
  Spread, recoil, ammo and enemy fire are unchanged.
- **Damage numbers:** `UGSAttributeSet` reads `Data.Critical` from the damage spec, which replaces the
  `TODO(crits)` stub. The HUD already drew critical numbers differently, and now they appear: size 28 instead of 20,
  gold (1, 0.8, 0.1) instead of white, with a "!" ("40!").
  - Test hooks: `GetDamageNumbersAdded`, `GetCriticalDamageNumbersAdded`, `GetLastDamageNumber`,
    `WasLastDamageNumberCritical`, and the crit / normal font sizes and colours.
- **Upgrade:**
  - `UGSUpgradeEffect_LoadedDice` → `Abilities/GE_Upgrade_LoadedDice` (Additive +0.05 CritChance per stack).
  - `Data/Upgrades/DA_Upgrade_LoadedDice`: Rare, MaxStacks 20 (= 100%), "+{PerStackPercent}% chance per stack for a hit
    to be critical (double damage)."
  - Added to DA_UpgradePool (10 upgrades: 6 Common, 4 Rare).
- **Descriptions:** new `{PerStackPercent}` placeholder (the per-stack value × 100), for chances stored as fractions.
- **Debug:** `gs.Upgrade.Grant LoadedDice [N]`. `gs.Upgrade.List` adds CritChance to its Stats line. `gs.SetAttr CritChance`
  works (it reads any attribute).
- **Offer odds** (10,000 offers, seed 1): each Common ~42%, each Rare ~12.4%. The Rare tier is still 41.7%.
- **Tests:**
  - New `Upgrades.LoadedDice`. Its 50% case gave 1013 crits in 2000 rolls.
  - `Upgrades.Offers` expects 10 upgrades.
  - `Run.SameSeedSameRun` and `Balance.TimeToKill` are unchanged and pass: no dice at CritChance 0.
- **PIE check** (town, god mode, round paused):
  - `gs.Upgrade.Grant LoadedDice 10` → "CritChance 0.50" in `gs.Upgrade.List`.
  - With `gs.Debug.DamageLog 1`, held rifle fire at the center target dummy logged 4 hits: 20, 20, 20 and one crit
    of 40. Recoil then lifted the aim over the dummies.
  - A critical number wasn't caught on screen: the numbers last 0.9 s and the follow-up aimed shot missed. The test
    checks the HUD's critical flag, size and colour instead.
- **Full suite:** 40 tests, all passing, in 92.5 s.

### Prompt 34 — Piercing Rounds
- **New attribute `Pierce`** (default 0, clamped to ≥ 0, rounded when read; not replicated, `TODO(co-op)`).
- **`UGSGameplayAbility_Fire::TraceShot(World, Start, End, Pierce, Params)` → `FGSShotTrace { TargetHits,
  BlockingHit, End }`:** one Visibility trace, repeated.
  - A target is anything with an ASC (enemies, target dummies). Each one hit is added to `TargetHits` and ignored, so
    the trace goes on behind it. **Every target at most once per shot.**
  - It stops after 1 + Pierce live targets, or at the first thing without an ASC (**walls and world geometry stop
    it**). Dead targets are passed without using up the pierce.
  - `End` is the last thing hit (the trace end if nothing was hit).
- **FireShot** (GA_Fire):
  - With Pierce > 0 the muzzle trace runs to the weapon's range. With Pierce 0 it still ends just past the aim point,
    exactly as before.
  - Ammo is spent once per shot. **Every target hit takes full damage**, each with **its own crit roll**
    (`GSCombat::RollCriticalHit`) and its own damage spec carrying its own hit result, so **each enemy gets its own
    damage number** at its own impact point.
  - **An impact effect plays at every target and at the wall that stopped the shot.** The shot's line runs to the
    last thing hit. There is no tracer effect yet; the line is the `gs.Debug.Weapons` debug line.
- **Upgrade:** `UGSUpgradeEffect_PiercingRounds` → `Abilities/GE_Upgrade_PiercingRounds` (+1 Pierce per stack).
  `Data/Upgrades/DA_Upgrade_PiercingRounds`: **Epic**, no cap, "Shots pass through +{PerStack} more enemy per stack, at
  full damage (walls still stop them)." Added to DA_UpgradePool (11: 6 Common, 4 Rare, 1 Epic).
- **The Epic tier is no longer empty.** Piercing Rounds is in 13.5% of offers (simulator, seed 1). The Rare tier
  drops to 40.8% of offers (40.6% expected) and each Common to ~40%.
- **Debug:** `gs.Upgrade.Grant PiercingRounds [N]`. `gs.Upgrade.List` adds Pierce to its Stats line.
- **Tests:**
  - New `Upgrades.PiercingRounds`.
  - `Upgrades.Offers` expects 11 upgrades and Rare in ~40.6% of offers (exact for weights 100 / 20 / 6 with one Epic),
    and its simulator check now expects Epic choices.
  - First run: the test expected a shot with pierce left to end at the trace end. The spec says the line ends at the
    last thing hit, so the test was fixed (the code was right).
  - Test run: the trace hit 1 / 3 / 4 bandits for Pierce 0 / 2 / 10, and 2 with a wall between bandits 2 and 3. The
    real shot dealt 40, 20 and 40 (two crits) to bandits 1–3, and 0 to bandit 4.
- **PIE check** (town, god mode, round paused, editor throttling off; restored after):
  - `gs.Upgrade.Grant PiercingRounds 2`, `gs.Debug.DamageLog 1`, `gs.Debug.Weapons 1`, `gs.Spawn MeleeBandit 3`.
  - The bandits were moved into a line (ActorTools; the objects are named `GSEnemyCharacter_N`, the list shows labels)
    and ran up into a single file next to the player (y −167 / −235 / −303).
  - `GSAimAt 0 -200 120` (three times, so the camera settles after a big turn), then `GSFire`.
  - **One shot: `[dmg]` 20 to each of the three bandits at the same time, and three "20" numbers on screen along the
    line.**
  - The first two tries missed. A single `GSAimAt` aims from where the camera is before it swings.
- **Full suite:** 41 tests, all passing, in 92.7 s.

### Prompt 35 — Powder Keg
- **New attribute `PowderKeg`** (stacks; default 0, clamped to ≥ 0, rounded when read; not replicated, `TODO(co-op)`).
- **Tuning in `DA_CombatSettings`** (`UGSCombatSettings`):
  - `BlastDamage` 30 and `BlastDamagePerExtraStack` 10; `BlastRadius` 300 cm and `BlastRadiusPerExtraStack` 50 cm.
    `GetBlastDamage(N)` / `GetBlastRadius(N)` give 1 stack → 30 / 3 m, 3 stacks → 50 / 4 m.
  - `ChainDelay` 0.1 s.
  - `BlastDamageEffect` = GE_Damage.
  - Placeholders: `BlastEffect` = the Niagara template `SimpleExplosion` (scaled with the radius), `BlastSound` =
    `/Engine/VREditor/Sounds/VR_negative_Cue` (editor content).
- **`AGSGameMode`:**
  - `HandleEnemyKilled` → `TriggerPowderKeg` for an **enemy killed by a player** with PowderKeg > 0. It runs after the
    kill is fully counted (drops, combo, Leech, the broadcast).
  - **`ExplodePowderKeg(Location, Player)`** finds every living `AGSEnemyCharacter` within the radius (3D distance from
    where the enemy died, **no line of sight**; players are never targets, so **the player is never hurt**).
  - It applies GE_Damage with damage = blast damage × the player's **Damage** attribute. Blasts don't roll crits.
  - The spec uses the player's own effect context, so **blast kills are the player's**: cash drop with the combo
    multiplier, XP orb, combo count, Leech, run-stats kills. Blast hits show damage numbers.
  - **Chains:** while a blast applies its damage (`bApplyingPowderKeg`), the enemies it kills don't explode at once.
    Each schedules its own blast `ChainDelay` later on a world timer, so chains ripple and the game pause pauses
    them. A new run clears pending chain blasts.
  - Log: `[blast] Powder Keg xN at <loc>: radius R, damage D, H enemies hit, K killed (blast B this run)`.
    `gs.Debug.Weapons 1` draws the blast sphere.
  - `TODO(co-op)`: multicast the effect and sound.
- **Upgrade:** `UGSUpgradeEffect_PowderKeg` → `Abilities/GE_Upgrade_PowderKeg` (+1 PowderKeg per stack).
  `Data/Upgrades/DA_Upgrade_PowderKeg`: **Epic**, no cap, "Enemies you kill explode and hurt enemies nearby. Each stack
  makes the blast bigger and stronger." The numbers stay in DA_CombatSettings only. Added to DA_UpgradePool (12: 6
  Common, 4 Rare, 2 Epic).
- **Debug:** `gs.Upgrade.Grant PowderKeg [N]`. `gs.Upgrade.List` adds PowderKeg to its Stats line.
- **Offer odds** (10,000 offers, seed 1): Piercing Rounds 7.1% and Powder Keg 7.0% of offers; the Epic tier 13.5%, the
  Rare tier 40.8%, each Common ~39–40%.
- **Tests:**
  - New `Upgrades.PowderKeg`.
  - `Upgrades.Offers` expects 12 upgrades and Rare in ~40.5% of offers.
- **PIE check** (town, god mode, round paused, editor throttling off; restored after):
  - `gs.Upgrade.Grant PowderKeg 3` (4 m, 50 damage) and `gs.Upgrade.Grant Damage 20` (×3: a rifle shot kills, a
    blast deals 150). `gs.Spawn MeleeBandit 25`; the bandits crowded the player within 1.7–2.8 m.
  - One aimed `GSFire` with `gs.Perf 3` running started **a chain of 25 blasts**: the shot's kill exploded and killed
    23; their 23 chain blasts went off 0.1 s later and one killed the last bandit, whose blast followed.
  - The screen showed the shot's "60", a field of "150" blast numbers, the placeholder explosions and "25 COMBO / x2
    CASH". The player stayed at 100/100.
  - **Frame time during the chain** (`gs.Perf 3`, 120 fps cap):

    | Chain | Frame avg | p95 | Max | Game max | Render max | GPU max |
    |---|---|---|---|---|---|---|
    | First (cold: effect and sound loaded for the first time) | 9.43 ms (106 fps) | 8.34 | 139.75 | 89.53 | 64.27 | 5.65 |
    | Second (warm, 25 blasts, 22 + 2 kills) | 8.47 ms (118 fps) | 8.33 | 28.88 | 30.32 | 9.34 | 6.38 |

    The 140 ms spike is the first use of the Niagara system and sound. The warm chain's worst frame is 29 ms.
  - The first chain's 25 XP orbs leveled the player up twice, so the upgrade screen paused the game (and the next
    bandits) until the offers were taken: normal game behaviour.
- **Full suite:** 42 tests, all passing, in 93.0 s.

### Prompt 35b — Health orbs
Not an upgrade: a third kind of enemy drop. Added between Prompts 35 and 36; the other numbers stay.
- **Drops** (`AGSGameMode::HandleEnemyKilled` → `RollHealthOrbDrop`): every enemy **killed by the player** (the same
  killer the combo and Leech use: shots, `gs.KillAll`, Powder Keg blasts; the Floating Gun later) rolls
  `HealthOrbDropChance` on the run stream after its cash and XP drops. At 0 there is no roll; at 1 it always drops
  without a roll. Kills that aren't the player's never drop one.
- **Pickup system:** `EGSPickupKind::Health` on `AGSCashPickup`, in the same pool, with the same toss, magnet
  (PickupRadius), RoundClear vacuum and new-run clear as cash and XP. `UGSCashPickupSubsystem::SpawnHealthDrop`
  tosses one orb worth `HealthOrbHealAmount`. New counters: `GetNumHealthOrbsDropped / Collected / Expired`,
  `GetLastHealthCollectLocation`. `IsHealthOrb()` / `IsOrb()`.
- **Full health:**
  - A player at full health doesn't attract health orbs (`AGSCashPickup::IsAtFullHealth`), so they wait on the ground
    until the player is hurt.
  - An orb already flying to a player who reaches full health on the way (another orb healed them) drops back to the
    ground.
  - The RoundClear vacuum **forces** them in (`StartMagnet(Target, bForced)`, and `ForceMagnet()` for orbs already
    flying). They heal then; anything over MaxHealth is lost.
- **Heal** (`AGSGameMode::AwardHealthPickup`):
  - New native instant GE `UGSHealEffect`: Additive on Health from SetByCaller `Data.Heal` (new native tag). It is
    overridable with `HealthOrbHealEffect` in DA_CashSettings; there is no asset.
  - Health's existing clamp keeps it at or below MaxHealth. A dead player gets nothing, and dead players don't
    attract orbs.
  - It records run stats, plays the placeholder sound at the pickup, and shows the popup.
  - Log: `[heal] <PS>: health orb +15 -> Health A -> B (healed N)`.
  - `TODO(co-op)`: an orb heals whoever collects it; the popup and sound are local.
- **Tuning** (DA_CashSettings, new "Health Orb" section):
  - `HealthOrbDropChance` 0.2, `HealthOrbHealAmount` 15, `HealthOrbLifetime` 0 (never expires).
  - `HealthOrbLook`: the engine sphere at ×0.42 (the XP orb is ×0.32) with `Materials/M_HealthOrb` (a copy of M_XPOrb,
    Color (0.05, 1, 0.12)).
  - `HealthOrbPulseAmount` 0.12 and `HealthOrbPulseSpeed` 1. The orb pulses like the XP orb.
  - `HealthOrbSound` = `/Engine/VREditor/Sounds/VR_confirm_Cue` (editor content, placeholder).
- **Popup:** a green "+N" (`UGSHUDWidget::AddHealthPopup`) through `AGSPlayerController::NotifyHealthCollected` (not
  an RPC). N is the health actually healed, so a vacuumed orb at full health shows nothing.
  - Style: `HealthPopupColor` (0.15, 1, 0.45), size 22, 95 cm up. That is brighter than the cash popup and reads "+15",
    not "+$15".
  - Test hook `GetActiveHealthPopupTotal()`.
- **Run stats:** `GetHealthOrbsCollected()` and `GetHealthHealedByOrbs()` (overheal not counted), reset with the run,
  with a "Health orbs" line in `gs.Run.Stats`. Not replicated (`TODO(co-op)`), like BestCombo.
- **Magnet card:** "+{PerStack}% pickup radius per stack (cash, XP and health orbs)."
- **Debug:**
  - `gs.HealthOrb.Spawn [Count=1]` drops orbs around the player with no roll (`AGSGameMode::SpawnHealthOrbsForDebug`).
  - Tests use `AGSGameMode::SetHealthOrbDropChanceOverride(Chance)`; a negative value clears it.
- **Tests:**
  - New `Economy.HealthOrbs`.
  - `Economy.FlatDropsPerRound` and `Economy.CashPickups` now count cash pieces only: a health orb isn't part of the
    flat cash drop, and like XP orbs it doesn't expire. What they check is unchanged.
  - No other test changed. The Leech and Powder Keg tests pass with their seeds.
- **PIE check** (town, round paused, editor throttling off; restored after):
  - `gs.HealthOrb.Spawn 3` at 100/100: three green orbs, clearly larger than an XP orb, stayed beside the player.
  - `gs.Damage.Self 30`: two flew in. Log: "Health 70 -> 85 (healed 15)" and "85 -> 100 (healed 15)". The third
    stayed on the ground.
- **Full suite:** 43 tests, all passing, in 94.8 s.

### Prompt 35c — Powder Keg: chance to explode
Changes Prompt 35. Stacks no longer grow the blast; they raise the chance that a kill explodes.
- **Chance:** `DA_CombatSettings.ChancePerStack` 0.03 (new). Chance = PowderKeg stacks × ChancePerStack, clamped to
  100% (`UGSCombatSettings::GetExplodeChance`, `AGSGameMode::GetPowderKegChance`).
  - `AGSGameMode::RollPowderKegChance(Player)` rolls once per enemy the player kills, at the moment it dies, on the run
    stream.
  - At 0 stacks there is no roll. At 100% (34 stacks) there are no dice either, like crits and health orbs.
  - Kills that aren't the player's never roll.
- **Fixed blast:** always `BlastDamage` 30 × the player's Damage in `BlastRadius` 3 m. **`BlastDamagePerExtraStack`
  and `BlastRadiusPerExtraStack` were removed** (with `GetBlastDamage` / `GetBlastRadius`). DA_CombatSettings needed
  no change: it uses the class defaults for these (ChancePerStack 0.03 included), so it never stored them. The
  explosion effect plays at scale 1.
- **Unchanged:** no line of sight; never hurts the player; no crits; blast kills are the player's (cash, XP orb, health
  orb chance, combo, Leech, run-stats kills).
- **Chains:** an enemy killed by a blast rolls the same chance when it dies. On a hit it explodes `ChainDelay` 0.1 s
  later (world timer; pauses with the game).
- **DA_Upgrade_PowderKeg:** still Epic. MaxStacks 34 (the first stack count at 100%; 33 = 99%). Card: "+3% chance per
  stack that an enemy you kill explodes and hurts enemies nearby."
  - The "3" is typed in the card text. `{PerStack}` would read the GE's +1 stack, not the chance.
  - `Upgrades.PowderKeg` checks that the card matches ChancePerStack, so a retune without the text fails the test.
- **Log:** `[blast] Powder Keg x10 (30% chance per kill) at <loc>: radius 300, damage 30, H enemies hit, K killed (blast B
  this run)`.
- **`gs.Upgrade.List`:** a new line, "Powder Keg: 10 stack(s), 30% chance per kill (3% per stack), blast 30 damage x
  Damage 1.00 in 3.0 m".
- **Tests:**
  - `Upgrades.PowderKeg` was rewritten (see the test table).
  - Health orbs are off in it (override 0), so the exact Leech health check can't be thrown off by an orb.
  - The chain check now waits for the pending blast instead of a fixed 0.2 s. On a long first frame at ×4 the fixed wait
    ended before the timer ticked.
  - The blast-size check centers the blast at the bandits' height. The radius is measured in 3D, and at floor height
    the "2.9 m" bandit was 3.03 m away.
  - `Economy.HealthOrbs` grants 34 stacks instead of 1 for its blast-kill drop.
- **PIE check** (town, god mode, round paused, editor throttling off; restored after):
  - `gs.Upgrade.Grant PowderKeg 34`, `gs.Spawn MeleeBandit 12`, `gs.KillAll`: 12 blasts. 8 came from the KillAll kills
    at once, and 4 were chain blasts of bandits the blasts killed. Every log line read "x34 (100% chance per kill)".
  - `gs.Run.Seed 3535`, `gs.Upgrade.Grant PowderKeg 10`, `gs.Spawn MeleeBandit 20`, `gs.KillAll`: 7 blasts in about 20
    kills.
  - `gs.Upgrade.List` showed "x10/34" and the chance line above.
- **Full suite:** 43 tests, all passing, in 94.4 s.

### Prompt 36 — Floating Shield
- **New attribute `Shields`** (default 0, clamped to ≥ 0, rounded when read; not replicated, `TODO(co-op)`).
- **`Core/GSShieldComponent.*` (`UGSShieldComponent`, on `AGSPlayerState`, `GetShieldComponent()`)** holds the shields.
  It is run state.
  - One slot per shield, kept in sync with the attribute through its change delegate. A new shield is ready at once,
    even while the others recharge. Removed shields drop their recharge.
  - `TryAbsorbHit(Amount, Instigator)`: the first ready shield cancels the **whole** hit, then recharges for
    `DA_CombatSettings.ShieldCooldown` (10 s, new) on its own world timer. Each shield has its own cooldown, and the
    timers pause with the game.
  - Read access: `GetNumShields`, `GetNumReady`, `IsShieldReady`, `GetCooldownRemaining`, `GetHitsBlocked`.
  - Events (native): `OnShieldBlocked(Index)`, `OnShieldReturned(Index)`, `OnShieldCountChanged`.
  - `AGSGameMode::StartRun` calls `ResetShields()` after the upgrades reset.
  - Log prefix `[shield]`: one line per block ("shield 1 blocked 12 damage from …, back in 10.0 s"), per return and
    per count change.
- **In the damage path, not collision:** `UGSAttributeSet::PostGameplayEffectExecute` asks the player's shield
  component before IncomingDamage turns into Health loss. A block returns early, so no Health changes,
  `HandleDamageApplied` isn't called and no damage numbers appear. Melee swings, enemy shots, Powder Keg (never the
  player), `gs.Damage.Self` and anything else through GE_Damage all count.
- **Damage order:**
  1. Dash invulnerability (`State.Invulnerable`; god mode too) keeps GE_Damage from applying at all, so no shield is
     used.
  2. A ready shield.
  3. Health.
  4. (Second Wind on a killing blow comes in Prompt 37.)
- **Decided here and confirmed by the user** (the design left them open): a blocked hit is not damage taken. The kill combo goes on, the
  no-damage round bonus is kept and run-stats damage taken doesn't change. The recharge pauses with the game.
- **Visuals** (`Core/GSFloatingShieldsComponent.*`, `UGSFloatingShieldsComponent` on `AGSCharacter`,
  `GetFloatingShields()`):
  - One flat disc per shield circles the player, 85 cm out, 40 cm above the capsule center (chest height), evenly spaced
    and facing out, turning at 120°/s.
  - The discs are runtime static mesh components with **no collision**, no overlaps, no navigation effect and no
    shadow.
  - It reads the PlayerState's shield component every frame and binds to its events.
  - **Block:** the shield grows to ×1.8 over 0.15 s and disappears. `BlockEffect` (the Niagara `RadialBurst` template,
    ×0.5) and `BlockSound` (`Object_Snaps_To_Another_Actor`, editor content) play there.
  - **Return:** it pops back in from nothing over 0.35 s with `ReturnSound` (`VR_open_Cue`).
  - Everything is set on BP_GSCharacter's `FloatingShields`. The mesh is the engine Cylinder at (0.45, 0.45, 0.06), with
    the new `Materials/M_FloatingShield` (a copy of M_XPOrb, light blue (0.35, 0.8, 1), intensity 2).
  - Test hooks: `GetNumShieldMeshes`, `GetShieldMesh`, `IsShieldShown`, `GetBlocksShown`, `GetReturnsShown`.
  - `TODO(co-op)`: the shield states aren't replicated.
- **Upgrade:** `UGSUpgradeEffect_FloatingShield` → `Abilities/GE_Upgrade_FloatingShield` (+1 Shields per stack).
  `Data/Upgrades/DA_Upgrade_FloatingShield`: **Rare**, no cap, "+{PerStack} floating shield per stack. A shield blocks
  one whole hit, then comes back after a cooldown." Added to DA_UpgradePool (13: 6 Common, 5 Rare, 2 Epic).
- **Debug:**
  - `gs.Upgrade.Grant FloatingShield [N]`.
  - `gs.Upgrade.List` adds Shields to its Stats line and a new line, "Floating shields: 2 (1 ready: ready, 7.5 s), 1
    hit(s) blocked this run".
- **Offer odds** (10,000 offers, seed 1): Floating Shield in 9.5% of offers. Each Rare is now ~9.7% (was ~12%); the
  Rare tier is still 40.8%.
- **Tests:**
  - New `Upgrades.FloatingShield`. Shield 1 came back 10.03 s after its block. A real melee swing (12) and all 4 shots
    of a ranged bandit's burst were blocked.
  - `Upgrades.Offers` expects 13 upgrades. Its Rare rate is unchanged: with 5 Rares the tier can't run out within an
    offer.
  - Also fixed: a stale comment on the PowderKeg attribute (it still described the Prompt 35 blast).
- **PIE check** (town, editor throttling off; restored after):
  - `gs.Round.Pause 1`, `gs.Upgrade.Grant FloatingShield 2`: two light-blue discs circled the player at chest height on
    opposite sides, and the HUD showed "x2 Floating Shield".
  - `gs.Round.Pause 0` with god mode off, standing still in round 1: "shield 1 blocked 12 damage from
    GSEnemyCharacter_0" and "shield 2 blocked 12 damage from GSEnemyCharacter_1". After that the melee bandits killed
    the player, and both shields came back 10 s after their blocks.
- **Full suite:** 44 tests, all passing, in 98.5 s.

### Prompt 37 — Second Wind
- **New attribute `SecondWinds`** (default 0, clamped to ≥ 0, rounded when read; not replicated, `TODO(co-op)`).
- **In the damage path** (`UGSAttributeSet::PostGameplayEffectExecute`). The order is complete now:
  1. Dash invulnerability (GE_Damage isn't applied).
  2. A ready Floating Shield.
  3. Health.
  4. Second Wind, only when the hit would take Health to 0.
  - On a killing blow with a Second Wind, Health goes straight to the restored value and never touches 0, so nothing
    dies. `UGSSecondWindComponent::UseSecondWind` then handles the rest (below).
- **`Core/GSSecondWindComponent.*` (`UGSSecondWindComponent`, on `AGSPlayerState`, `GetSecondWindComponent()`)**, run
  state:
  - `CanSave()`, `GetRestoredHealth(MaxHealth)` (`SecondWindHealthFraction` × MaxHealth, rounded to whole points: in
    float, 100 × 0.3 is a hair above 30, and the HUD showed "31").
  - `UseSecondWind`:
    1. Applies the new native `UGSTimedInvulnerabilityEffect` (has a duration from SetByCaller `Data.Duration`, a new
       tag; grants `State.Invulnerable`) for `SecondWindInvulnerableTime`.
    2. Removes one stack of the upgrade with the new `UGSUpgradeComponent::RemoveStackByEffect`, which also drops the
       attribute and fires `OnUpgradeStacksChanged`. So the card's "Owned", the HUD icon and `gs.Upgrade.List` show
       what's left, and picking it again adds one. Without an upgrade stack (e.g. `gs.SetAttr SecondWinds`) it lowers
       the base value instead.
    3. Fires `OnSecondWindUsed(Left)`.
  - `ResetSecondWind()` from `AGSGameMode::StartRun` clears the uses and any invulnerability left.
  - Log: `[secondwind] <PS>: Second Wind! A killing blow from X at 100 Health -> Health 30, invulnerable 2.0 s, 0
    left`, plus the `[upgrade] … used up (Second Wind), N left` line.
- **Decided here and confirmed by the user** (the prompt didn't say): the saving hit still counts as damage taken, up to the Health it removed
  (e.g. 100), so it ends the kill combo and costs the no-damage round bonus. The player was hit; only the death is
  prevented.
- **Tuning** in DA_CombatSettings (new "Second Wind" section, class defaults): `SecondWindHealthFraction` 0.3,
  `SecondWindInvulnerableTime` 2 s, `SecondWindInvulnerableEffect` (unset = the native effect).
- **Feedback** (`UGSHUDWidget`, bound to `OnSecondWindUsed`; tuning under HUD|Second Wind on WBP_HUD):
  - A strong full-screen gold flash: (1, 0.85, 0.4) from 0.85 alpha, fading over 0.7 s real time.
  - `SecondWindSound`: 2D, the placeholder `Teleport_Committed`.
  - A "SECOND WIND" banner (gold-orange) with "N left", or "THAT WAS YOUR LAST", in the round banner's spot.
    - It shows at once. A showing round banner goes back to the front of the queue.
    - The banner code now has one `ShowBanner(Request)` for every kind, and `GetRoundBannerSubtitle()`.
  - Test hooks: `IsSecondWindFlashShowing`, `GetSecondWindFlashAlpha`, `GetSecondWindSoundsPlayed`,
    `GetSecondWindBannersShown`, `IsSecondWindBannerShowing`.
- **Upgrade:** `UGSUpgradeEffect_SecondWind` → `Abilities/GE_Upgrade_SecondWind` (+1 SecondWinds per stack).
  `Data/Upgrades/DA_Upgrade_SecondWind`: **Legendary**, no cap, "+{PerStack} Second Wind per stack. Survive a killing
  blow: come back with part of your health and a moment of invulnerability. Each one is used up when it saves you."
  Added to DA_UpgradePool (14: 6 Common, 5 Rare, 2 Epic, 1 Legendary). **Every tier has upgrades now.**
- **Debug:**
  - `gs.Upgrade.Grant SecondWind [N]`.
  - `gs.Upgrade.List` adds SecondWinds to its Stats line and a new line, "Second Wind: 0 left, 1 used this run".
- **Offer odds** (10,000 offers, seed 1): Second Wind in 2.3% of offers (about one in 44). The Rare tier dips to 40.6%
  (40.2% expected).
- **Tests:**
  - New `Upgrades.SecondWind`.
  - `Upgrades.Offers` expects 14 upgrades, Rare in ~40.2%, and Legendary choices in the simulator.
  - Two fixes in the new test while building it (not the game):
    - The HUD flash fades in real time while the test runs ×4, so the test shortens its own HUD's flash
      (`SetFloatProperty`).
    - The 2 s invulnerability is checked on the active effect's duration. The frame-sampled wait only checks that it
      doesn't end early: a long first frame at ×4 once overshot to 3.03 s.
- **PIE check** (town, round paused, editor throttling off; restored after):
  - `gs.Upgrade.Grant SecondWind`, `gs.Damage.Self 9999`: the screen flashed gold under "SECOND WIND / THAT WAS YOUR
    LAST", and the player stood at 30 Health ("31" before the rounding fix).
  - `gs.Upgrade.List`: "x0/inf" and "Second Wind: 0 left, 1 used this run".
  - A second `gs.Damage.Self 9999` after the invulnerability killed the player (GameOver).
- **Full suite:** 45 tests, all passing, in 99.9 s.

### Prompt 38 — Floating Gun, part 1
Level 1 only: one gun over the right shoulder. The second gun and the +10% picks are Prompt 39.
- **New attribute `FloatingGunLevel`** (default 0, clamped to ≥ 0; not replicated, `TODO(co-op)`). Each pick adds 1.
- **`Combat/GSFloatingGunSettings.h` (`UGSFloatingGunSettings`) → `Data/DA_FloatingGunSettings`**, set as
  `FloatingGunSettings` on BP_GSGameMode (`AGSGameMode::GetFloatingGunSettings()`):
  - Shooting: `Damage` 8, `ShotsPerSecond` 1.5, `Range` 2000 cm, `TargetRefreshInterval` 0.1 s, `bLeadTargets`,
    `DamageEffect` = GE_Damage.
  - Projectile: `ProjectileSpeed` 6000 cm/s (60 m/s), `ProjectileLifetime` 0.75 s (45 m), `ProjectileRadius` 8 cm,
    `ProjectilePoolPrewarm` 16, the engine sphere ×0.12 with `Materials/M_FloatingGunProjectile`.
  - Placement: `ShoulderOffset` (−15, 45, 115) from the capsule center in the camera's yaw frame, `FollowSpeed` 14,
    `TurnSpeed` 12, and the crosshair clearance below.
  - Look (placeholders): the engine cube at (0.4, 0.1, 0.12) with `Materials/M_FloatingGun` (a copy of M_XPOrb, gold),
    `MuzzleOffset` 25 cm, `FireSound` = `VR_click1_Cue` (editor content), `ImpactEffect` = the Niagara `RadialBurst`
    template at ×0.25.
- **The game's first projectile: `Combat/GSProjectile.*` (`AGSProjectile`) and `Combat/GSProjectileSubsystem.*`
  (`UGSProjectileSubsystem`, a world subsystem pool).**
  - Launched with an `FGSProjectileLaunch` (start, direction, speed, lifetime, radius, damage, source ASC, damage
    effect, look). It flies straight and sweeps each tick against WorldStatic, WorldDynamic and Pawn.
  - **It ignores the player** (player pawns are skipped), pickups (no collision) and the map boundary (its own object
    type, not in the sweep). Dead enemies are passed through.
  - **The first living target with an ASC** takes GE_Damage from the source's ASC: SetByCaller `Data.Damage`, its own
    crit roll (`GSCombat::RollCriticalHit`, so Loaded Dice applies; a crit sets `Data.Critical`), and the hit result.
    World geometry stops it. Either way it plays the impact effect and goes back to the pool. It also goes back
    when its lifetime runs out.
  - Damage is set when it is fired (Damage attribute at that moment); the crit is rolled when it hits.
  - Counters for tests and debug: active, pooled, created, fired, hit targets, hit world, expired. A new run
    (`AGSGameMode::StartRun`) releases every projectile.
  - Not replicated (`TODO(co-op)`).
- **`Combat/GSFloatingGun.*` (`AGSFloatingGun`)**: the gun actor, owned by the character. No collision, not
  replicated (`TODO(co-op)`), ticks after physics so it follows the moved character.
  - **Placement:** its rest point is the capsule center + `ShoulderOffset` turned by the camera's yaw (Y mirrored for
    a left gun later). So it stays over the right shoulder *as the player sees it*, whichever way the character
    faces. That is 19 cm above the top of the head, 45 cm to the right. It follows with `VInterpTo` (it snaps if more
    than 5 m behind, e.g. after a teleport), faces its target or the camera's direction otherwise.
  - **Off the crosshair** (local player only): the rest point is projected on screen. Within `CrosshairClearRadius`
    (10% of the screen height) of the screen center, it slides away from the center (camera right / up) at
    `CrosshairAvoidSpeed` 600 cm/s, up to `CrosshairMaxAvoid` 150 cm. Beyond 1.5 × the radius it eases back.
  - **Targeting:** every `TargetRefreshInterval`, and before each shot, the nearest living `AGSEnemyCharacter` within
    `Range` of the gun with a clear line (WorldStatic / WorldDynamic trace; walls block it, enemies don't).
  - **Shot schedule (like Prompt 31b):** each shot is due one interval after the previous shot's *scheduled* time,
    never timed from the frame it happened to fire on. A frame that spans more than one interval fires each shot it
    owes; a late shot starts as far along its path as it would have flown. With no target (or no shooting allowed)
    the schedule doesn't bank shots: the next shot is due at once when a target appears, then on the schedule.
  - **Aim:** at the target's center, leading a moving target by the flight time.
  - **No shooting** while the player is dead (`State.Dead`), in a safe zone (`State.SafeZone`, the hub) or with no
    ASC. The game pause stops it (no ticks).
  - **Damage:** `Damage` × the player's **Damage** attribute. Piercing Rounds doesn't apply (one target per
    projectile).
  - **Its kills are the player's:** the damage comes from the player's ASC, so `HandleEnemyKilled` credits the player
    like a shot: cash with the combo multiplier, XP orb, health orb chance, combo, Leech, Powder Keg and run-stats
    kills.
  - Test hooks: `GetTarget`, `GetShotsFired`, `GetBurstStartTime`, `GetBurstShots`, `GetRestLocation`,
    `GetCrosshairAvoidOffset`, `GetCrosshairDistance`, `GetSide`, `GetMesh`, `FindTarget`, `CanShoot`,
    `GetMuzzleLocation`.
- **`Combat/GSFloatingGunComponent.*` (`UGSFloatingGunComponent`, on `AGSCharacter`, `GetFloatingGuns()`)** keeps the
  guns in step with FloatingGunLevel (server): level 1 or more → one gun on the right. It destroys them at 0 (a new
  run) and when the character ends. Log: `[gun] <Character>: Floating Gun level 1 -> gun 1 over the right shoulder`.
- **Character debug hooks** (tests): `SetAimingForDebug(bool)`, `SwapShoulderForDebug()`, `GetShoulderSide()`.
- **Upgrade:** `UGSUpgradeEffect_FloatingGun` → `Abilities/GE_Upgrade_FloatingGun` (+1 FloatingGunLevel per stack).
  `Data/Upgrades/DA_Upgrade_FloatingGun`: **Epic**, no cap, "+{PerStack} Floating Gun level per stack. Level 1: a gun
  floats over your right shoulder and shoots the nearest enemy on its own." Added to DA_UpgradePool (15: 6 Common,
  5 Rare, 3 Epic, 1 Legendary). **The M2b pool is complete.** A second pick raises the level but changes nothing yet
  (Prompt 39).
- **Debug:** `gs.Upgrade.Grant FloatingGun [N]`. `gs.Upgrade.List` adds FloatingGunLevel to its Stats line and a new
  line, "Floating Gun: level 1, 1 gun(s): right shoulder: 12 shot(s), target GSEnemyCharacter_3".
- **Offer odds** (10,000 offers, seed 1): Floating Gun in 4.6% of offers. The three Epics share the tier (13.4%):
  Powder Keg 5.0%, Piercing Rounds 4.5%. The Rare tier stays 40.6%.
- **Tests:**
  - New `Upgrades.FloatingGun`.
  - `Upgrades.Offers` expects 15 upgrades. Its Rare rate is unchanged (40.2%): the Rare tier can't run out within an
    offer.
  - First run: the Damage × crit check read 16 instead of 24. A shot fired before the Damage grant landed after Loaded
    Dice was granted (damage is set at launch, the crit is rolled at the hit). The test now grants with no projectile
    in flight. The code was right.
- **Crosshair check** (the test logs each view's distance from the gun to the crosshair, as a fraction of the screen
  height; the clear radius is 0.10):

  | Camera | Pitch −70 | −50 | −30 | 0 | +25 | +50 |
  |---|---|---|---|---|---|---|
  | Right shoulder, hip | 0.142 | 0.124 (pushed 20 cm) | 0.133 (pushed 10 cm) | 0.151 | 0.140 | 0.283 |
  | Right shoulder, ADS | 0.791 | 0.258 | 0.451 | 0.482 | 0.342 | 0.203 |
  | Left shoulder, hip | 0.415 | 0.370 | 0.349 | 0.315 | 0.285 | 0.391 |
  | Left shoulder, ADS | 2.310 | 1.781 | 1.399 | 1.002 | 0.756 | 0.610 |

  - The closest in any view is 0.124 (right shoulder, hip fire, looking down at −50°). Values above 0.5 are off
    screen (left-shoulder ADS at level or lower pitch).
  - Only right-shoulder hip fire looking down needs the push, and it stays small (10–20 cm).
- **PIE check** (town, god mode, round paused, editor throttling off; restored after):
  - `gs.Upgrade.Grant FloatingGun`, `gs.Spawn MeleeBandit 3`: the gold gun appeared above the right shoulder and shot
    the bandits standing at the player, 8 per hit ("[dmg]" and the bandits' health: 60 → 20 / 12). It killed every
    bandit spawned in the session (XP orbs and cash dropped, "2 COMBO").
  - Level aim (`GSAimAt`), screenshots:
    - **Right shoulder, hip:** the player is left of the crosshair; the gun floats above and right of the head, about
      80 px up and left of the crosshair (1280 × 720 editor capture). Clear.
    - **Left shoulder, hip:** the player is right of the crosshair; the gun is above their right shoulder, about 150 px
      right and 75 px up from it. Clear.
    - **Right shoulder, ADS:** the gun is about 140 px up and left of the crosshair. Clear, and it looks bigger.
    - **Left shoulder, ADS:** the gun is large, in the top-right corner, partly off screen. Clear.
  - An earlier capture right after a shoulder swap caught the camera mid-blend with motion blur. One with the camera
    pitched far up (looking at the sky, the player very close) showed the player's body over the crosshair, not the
    gun.
- **Full suite:** 46 tests, all passing, in 109.4 s.

### Prompt 39 — Floating Gun, part 2
- **Levels** (`UGSFloatingGunSettings`, rules as static helpers, bonuses in data):
  - `GetGunCount(Level)`: level 1 → one gun (right shoulder), level 2 and up → two (the second over the left
    shoulder). `MaxGuns` 2 is a rule, not tuning: there are never more than two.
  - `GetBonusLevels(Level)` = levels past 2. From level 3 on, each level adds `DamageBonusPerLevel` 0.1 and
    `FireRateBonusPerLevel` 0.1 (new, DA_FloatingGunSettings; the asset uses the class defaults), added up, not
    compounded: level 5 = ×1.3 damage and ×1.3 fire rate (1.95 shots a second per gun).
  - `GetDamageMultiplier(Level)`, `GetFireRateMultiplier(Level)`, `GetShotInterval(Level)`.
- **`UGSFloatingGunComponent`** keeps `GetGunCount(Level)` guns: the second spawns with Side −1, so it mirrors the
  first (−45 cm in the camera's yaw frame, the same 115 cm height). Level 0 (a new run) destroys both. A level with a
  bonus logs `[gun] … Floating Gun level 5 -> both guns x1.30 damage, x1.30 fire rate (1.95 shots/s each)`.
- **`AGSFloatingGun`:**
  - Reads its level from the owner's component every shot: `GetLevel`, `GetShotInterval`, `GetDamageMultiplier`.
    Damage = `Damage` × the level multiplier × the player's Damage.
  - **A fire rate change mid-burst** (a level pick) re-times like GA_Fire: the next shot is due one new interval after
    the last shot's scheduled time, and the burst's schedule starts over from that shot (`GetBurstInterval`).
  - **Targets:** each gun picks on its own, the nearest from where it floats, but skips the other gun's target
    (`FindOtherGun`, `FindTargetAvoiding`). It takes the other gun's target only when nothing else is in range with a
    clear line. Both re-pick every 0.1 s, so when a second enemy comes into range they split up, and when one dies
    both go to the one left.
- **Card text by level** (`UGSUpgradeData::DescriptionsByOwnedStacks`, new and optional): entry N is the card for
  the next pick when N stacks are owned; past the end the last entry repeats. `GetFormattedDescription(OwnedStacks)`
  picks it; the choice card, the `[upgrade]` grant line, `gs.Upgrade.List` and `gs.Upgrade.Offer` pass the stacks.
  DA_Upgrade_FloatingGun:
  - none owned: "Adds a floating gun over your right shoulder that shoots the nearest enemy on its own."
  - one owned: "Adds a second floating gun, over your left shoulder."
  - two or more: "+10% floating gun damage and fire rate."
  - Its `Description` (used where there is no stack count) sums up all three levels.
  - The "10" is typed in the card text, like Powder Keg's "3%". `Upgrades.FloatingGunLevels` fails if it doesn't
    match DA_FloatingGunSettings, or if the damage and fire rate bonuses differ (the card has one number).
- **Debug:** `gs.Upgrade.List`'s Floating Gun line adds the multiplier and the rate: "Floating Gun: level 5, 2
  gun(s), x1.30 damage, 1.95 shots/s each: right shoulder: 34 shot(s), target …; left shoulder: 16 shot(s), target
  …". UGSUpgradeCardWidget test hook `GetDescriptionText()`.
- **Damage per second** (Damage 1, no crits; from the settings and measured in the test):

  | Source | DPS |
  |---|---|
  | One gun, level 1 or 2 | 12.0 (8 × 1.5 shots/s; measured 12.0 per gun at level 2) |
  | Both guns, level 2 | 24.0 |
  | One gun, level 5 | 20.3 (10.4 × 1.95; measured 20.8 over 4 s) |
  | Both guns, level 5 | 40.6 |
  | Rifle, while firing | 200 (20 × 10 shots/s) |
  | Rifle, with reloads | 125 (30 rounds in 3.0 s, then a 1.8 s reload) |

  One gun at level 1 is 6% of the rifle's held-fire damage (10% with reloads). Both guns at level 5 are about 20%
  (32% with reloads), and they keep shooting while the player reloads, moves or aims elsewhere.
- **Tests:**
  - New `Upgrades.FloatingGunLevels`. Measured: right gun rest (−15, 45, 115), left (−15, −45, 115); 182
    gun-frames on schedule through the level 5 pick; 16 hits of exactly 10.4 at level 5.
  - `Upgrades.FloatingGun` (Prompt 38) is unchanged and passes: level 1 behaves as before.
  - `UI.UpgradeChoice` and `Upgrades.Offers` pass with the card change.
- **PIE check** (town, god mode, round paused, editor throttling off; restored after):
  - `gs.Upgrade.Grant FloatingGun 1`: one gun; `[dmg]` 8 per hit on the nearest bandit, about every 0.6 s (the
    bandit walking in shortens the flight).
  - `gs.Upgrade.Grant FloatingGun 1` (level 2): a second gold gun appeared over the left shoulder, level with the
    first. Both aimed at the bandit next to the player (two "8" numbers on it). With a level aim, the right gun stayed
    about 80 px up and left of the crosshair; the left gun is further left. The upgrade log read "Adds a second
    floating gun, over your left shoulder."
  - `gs.Upgrade.Grant FloatingGun 3` (level 5): the log printed the three "+10% floating gun damage and fire rate"
    picks and the x1.30 line. `[dmg]` showed 10.4 per hit, the two guns on two different bandits
    (GSEnemyCharacter6 and 9), each about 0.5 s apart. The guns' kills then dropped enough XP to level the player up,
    and the choice screen opened over the two guns and a 7-kill combo (normal game behaviour).
- **Full suite:** 47 tests, all passing, in 112.6 s.

## Design update — upgrade rework (M2c)

Prompt 40. Docs only; no code changed. **M2c** reworks the level-up upgrades after M2b is built and before its
checkpoint. The old Prompt 40 (M2b tests + checkpoint) becomes Prompt 48 and covers M2b and M2c together. Until
Prompts 41–45 change it, the code still follows the M2b design: one rarity and a MaxStacks per upgrade, MaxLevel 50
and +25% XP per level.

**1. Categories (user).** Every upgrade is in exactly one:

| Category | Upgrades |
|---|---|
| Stat Boosts | Damage, Fire Rate, Reload Speed, Move Speed, Magnet, Bigger Mags, Loaded Dice |
| Abilities | Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech, Powder Keg |
| Legendary abilities (a sub-group of Abilities) | Second Wind today; more later |
| Weapons (automatic attacks) | Floating Gun today; Razor Cards (46) and Barbed Wire (47) next; Dynamite, Lucky Coin, Molotov and Tomahawk after the checkpoint (49–52) |

What each new weapon does is designed in its own prompt.

**2. Rarity is rolled for each card, not fixed per upgrade.** Any stat boost, ability or weapon can come up Common,
Rare, Epic or Legendary. A higher rarity gives a bigger increase for that pick:

| Rarity | Multiplier | Whole-unit upgrades |
|---|---|---|
| Common | ×1 | +1 |
| Rare | ×1.5 | no Rare version |
| Epic | ×2 | +2 |
| Legendary | ×3 | +3 |

- Whole-unit upgrades: Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech.
- With today's per-pick values as the Common value (all of them stay in data):

  | Upgrade | Common | Rare | Epic | Legendary |
  |---|---|---|---|---|
  | Damage, Reload Speed | +10% | +15% | +20% | +30% |
  | Fire Rate, Move Speed | +8% | +12% | +16% | +24% |
  | Magnet, Bigger Mags | +15% | +22.5% | +30% | +45% |
  | Loaded Dice (crit chance) | +5% | +7.5% | +10% | +15% |
  | Powder Keg (chance to explode) | +3% | +4.5% | +6% | +9% |
  | Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech | +1 | — | +2 | +3 |

- Weapons use the multiplier as weapon power (6 below).

**3. Rarity weights per card** (placeholders, in data):

| Category | Common | Rare | Epic | Legendary |
|---|---|---|---|---|
| Stat Boosts and Weapons | 100 (78.7%) | 20 (15.7%) | 6 (4.7%) | 1 (0.79%) |
| Abilities | 100 (88.1%) | 10 (8.8%) | 3 (2.6%) | 0.5 (0.44%) |

- Strong ability picks are rarer than strong stat boosts.
- For the whole-unit abilities this doc assumes Rare is left out of the roll: 96.6% Common, 2.9% Epic, 0.48%
  Legendary (an open question, below).

**4. Legendary abilities** have no rarities.
- Each card has a small fixed chance, 0.8% (about the Legendary rate, 1 / 127), to be a Legendary ability instead of
  a normal card. The chance is in data.
- A pick adds one charge.
- Second Wind charges are used one at a time: the next one can save the player once the invulnerability from the
  last has ended. Today's code already works this way: the 2 s `State.Invulnerable` keeps GE_Damage from applying,
  so a killing blow inside it uses no charge (`Upgrades.SecondWind` checks this).

**5. Weapons in a run.**
- A run holds at most `MaxWeapons` 3 different weapons (in data).
- Until the player owns 3, any weapon can be offered: owned ones as upgrades, the others as new weapons. After that
  only the owned weapons are offered, as upgrades.
- The rifle and pistol (GA_Fire and UGSWeaponComponent's two slots) are not part of this. They don't count toward
  MaxWeapons and are never offered.
- The first level-up of a run always includes one weapon card.

**6. Weapon picks and power.**
- The first pick of a weapon gives the weapon.
- Every pick adds weapon power equal to its rarity multiplier. The first pick adds the multiplier − 1, so a Common
  first pick is the plain weapon:

  | Pick | Common | Rare | Epic | Legendary |
  |---|---|---|---|---|
  | First (gives the weapon) | +0 | +0.5 | +1 | +2 |
  | Later | +1 | +1.5 | +2 | +3 |

- Each point of power is one upgrade step, defined per weapon (in its data).
- Floating Gun today (Prompt 39): level 1 = one gun, level 2 = the second gun, level 3+ = +10% damage and fire rate
  each. As power steps that would be step 1 = the second gun and each later step +10% (to confirm in Prompt 41). A
  Legendary first pick would then give both guns and +10%.

**7. No limits.** Nothing has a pick cap: the MaxStacks of Loaded Dice (20) and Powder Keg (34) go; the other
upgrades had none. Where a stat reaches a natural limit it gets a secondary effect:
- **Loaded Dice past 100%:** every hit crits, and the chance above 100% is the chance of a triple-damage hit instead
  (e.g. 130% → 30% of hits deal triple damage).
- **Powder Keg past 100%:** every player kill explodes, and the chance above 100% is the chance of a double-size
  blast.
- Extra Jump is still limited only by the map boundary's ceiling.

**8. Endless levels.** There is no level cap (MaxLevel 50 goes). The XP needed per level grows by a fixed amount
each level instead of 25% (today: 100 for level 2, then ×1.25). The amounts are placeholders in DA_XPCurve, picked in
Prompt 45.

**9. HUD.** Three weapon slots in the top left, shown like the upgrade icons and filled in pick order as weapons are
picked. Icon only.

**Rules for every weapon (user)**
- It attacks on its own.
- Its damage is multiplied by the player's Damage attribute, and it can crit (Loaded Dice).
- Piercing Rounds doesn't apply to it.
- Its kills are the player's: cash drop with the combo multiplier, XP orb, health orb chance, combo, Leech, Powder Keg
  and run-stats kills.
- It doesn't act while the player is dead, in a safe zone (`State.SafeZone`) or while the game is paused.
- Its timing follows an exact schedule, as in Prompt 31b (and the Floating Gun since Prompt 38).
- It has no collision.
- A new run removes it.
- The M2b rules still hold for every upgrade: an attribute + infinite stacking GE where it fits, a DA_Upgrade_* asset,
  an entry in DA_UpgradePool, a `gs.Upgrade.Grant` short name and a `gs.Upgrade.List` line; the damage order (dash
  invulnerability → Floating Shield → Health → Second Wind); new rolls on the run stream; all damage through GE_Damage;
  single-player only, co-op-ready.

**What changes in the code and tests** (checked for this plan; built in Prompts 41–45)
- `UGSUpgradeData`: `Rarity` and `MaxStacks` go. A category, the per-pick base value, the whole-unit flag and (for
  weapons) the power steps come in (41). How a pick's size reaches its GE (a SetByCaller magnitude, or one stack per
  unit) is decided in 41.
- `UGSUpgradeComponent` counts one stack per pick today. With rarity a pick is no longer one stack, so the card's
  "Owned: N", the HUD icon's "xN", `gs.Upgrade.List` and the run summary need another measure (41).
- `UGSUpgradePool` / `RollOffer`: weights per category, the Legendary ability chance, the weapon rules and the first
  level-up's weapon card (42). The simulator (`simulate_upgrade_offers`) reports rarities per category.
- The cards show the rolled rarity's colour and the pick's value (42). Hand-typed card numbers (Powder Keg's "3%",
  the Floating Gun's "+10%") need a value per rarity; DA_Upgrade_FloatingGun's `DescriptionsByOwnedStacks` becomes
  per power step.
- `FloatingGunLevel` becomes weapon power (41); the weapon slots are a new HUD element (43).
- `CritChance` is clamped to 0..1 and `UGSCombatSettings::GetExplodeChance` to 100% today (44).
- DA_XPCurve MaxLevel 50, the `gs.XP.SetLevel` clamp and the XP bar's "MAX" (45).
- Tests that assume the old design: `Upgrades.Offers` (rarity per tier, Rare in ~40.2%), `Upgrades.StatUpgrades`
  (MaxStacks 1 refuses a second pick), `Upgrades.LoadedDice` (MaxStacks 20, the clamp), `Upgrades.PowderKeg`
  (MaxStacks 34, the 100% clamp, the card text), `Upgrades.FloatingGun` and `Upgrades.FloatingGunLevels` (levels,
  card texts), `Upgrades.SecondWind` (stacks), `Progression.XPAndLevels` (level 3 = 125, the cap at 50, 40 offers
  to the cap), `UI.UpgradeChoice` (rarity colour from the upgrade), `UI.RoundHUD` and `Run.NewRunResets` (icons and
  stacks).

**Open questions** (settled in each prompt; not decided)
- ~~How a card is rolled~~ Decided in Prompt 42 (user): the Legendary ability chance first, else an upgrade by
  AppearanceWeight across all three categories, then its rarity from its category's weights.
- ~~Whole-unit upgrades: is Rare left out of their roll, or does a Rare roll become Common?~~ Decided in Prompt 42
  (user): a Rare roll counts as Common.
- Can an offer show the same upgrade twice at different rarities? Today an offer never repeats an upgrade. (42)
- With fewer than 3 weapons owned, can an offer hold several weapon cards? Does a reroll of the first level-up's offer
  keep a weapon card? (42)
- Weapon power from Rare picks has halves (+0.5, +1.5): does a half point carry over to the next step, or count as
  half a step? (41)
- The Floating Gun's steps: step 1 = the second gun, then +10% each (assumed above)? (41)
- Powder Keg's double-size blast: double radius only, or double damage too? Loaded Dice's triple damage: ×3 in place of
  CritMultiplier ×2 (assumed above)? (44)
- ~~The fixed XP amount per level.~~ Decided in Prompt 45 (user): 100 XP for level 2, then +30 for each level after
  that.
- Does the player's Fire Rate speed up weapons? (Still open from Prompt 38; today it doesn't.)
- Do owned weapons also show in the upgrade icon row, or only in the weapon slots? (43)
- With more Legendary abilities later: which one a Legendary card shows.

**Docs changed**
- CLAUDE.md: the game summary (categories, rarity per card, at most 3 weapons, no pick caps, endless levels) and a new
  **Level-up upgrades** rule (rarities, weights, Legendary abilities, no caps, weapons and the rules for every weapon).
- This file: the game summary, the intro and the step table, this entry, a note on **Design update — M2b upgrades**,
  the M2b heading, a known issue, **Next up** (Prompts 40–53) and **Decided (user)**.

## M2c — Upgrade rework (Prompts 40–48)

Prompt 40 is the design update above.

### Prompt 41 — Upgrade data and per-pick values
How a pick is stored and applied. The offer roll and the cards are unchanged until Prompt 42, so **every offered pick
is still granted as Common**, and a Common pick gives exactly what a pick gave before.
- **`UGSUpgradeData`** (new fields, set on all 15 `DA_Upgrade_*` with MCP):
  - `Category` (`EGSUpgradeCategory`: StatBoost, Ability, Weapon), `bLegendaryAbility`, `AppearanceWeight` (1, used
    from Prompt 42), `BaseValue` (the value of one Common pick, in the effect's units) and `bWholeUnits`.
  - `WeaponGivingPicks` (weapons only): how many first picks give the weapon itself. Floating Gun 2 (its two guns),
    default 1.
  - The fixed `Rarity` and `MaxStacks` stay for now: the offer roll still uses the rarity (42), and MaxStacks still
    caps picks (44).
  - `IsPercentUpgrade()`, `ToDisplayValue`, `FormatValue` ("+25%", "+3"), `GetCategoryName`, `ParseRarity`.
    `GetPerStackValue()` now shows BaseValue (×100 for percent upgrades), so every card text is unchanged.

  | Category | Upgrades | BaseValue |
  |---|---|---|
  | Stat Boost | Damage, Reload Speed (0.10); Fire Rate, Move Speed (0.08); Magnet, Bigger Mags (0.15) — all percent; Loaded Dice (0.05 crit chance) | as listed |
  | Ability, whole units | Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech | 1 |
  | Ability | Powder Keg (1 stack = 3%; not whole units, so a Rare pick is 1.5 stacks = 4.5%) | 1 |
  | Legendary ability | Second Wind | 1 (one charge per pick, whatever the rarity) |
  | Weapon | Floating Gun | 1 point of power |
- **Pick values** (`UGSUpgradePool`, DA_UpgradePool; class defaults, so the asset didn't change):
  `RarityValueMultipliers` 1 / 1.5 / 2 / 3 and `WholeUnitValues` Common 1, Epic 2, Legendary 3 (no Rare).
  `GetPickValue(Upgrade, Rarity, PicksBefore)`:
  - Legendary ability: BaseValue; whole units: BaseValue × WholeUnitValues (a Rare pick is refused, `HasRarity`);
  - weapon: BaseValue × (multiplier − 1) for the first `WeaponGivingPicks` picks, then BaseValue × multiplier;
  - otherwise BaseValue × multiplier.
- **`UGSUpgradeComponent`:**
  - `GrantUpgrade(Upgrade, Rarity, Source)`; the old `GrantUpgrade(Upgrade, Source)` is a Common pick. Offered picks
    (`ChooseUpgrade`) use it.
  - Each entry (`FGSUpgradeStack`) keeps `Stacks` (= picks), `TotalValue` and every pick (`FGSUpgradePick`: rarity,
    value). New `GetTotalValue`, `GetPicks`, `FindEntry`.
  - **One active effect per upgrade:** the first pick applies the upgrade's GE, later picks update its SetByCaller
    values in place (`UpdateActiveGameplayEffectSetByCallerMagnitudes`). The attribute goes straight to the new
    total and never dips, so shield cooldowns, dash charges and the guns keep their state.
  - `RemoveStackByEffect` (a used Second Wind) takes back the last pick: its value comes off the total, and at 0 picks
    the effect and the entry go.
  - Log: `[upgrade] <PS>: DA_Upgrade_Damage x2 (Debug, Epic +20%, total +40%) -> <card text>`.
- **Upgrade effects** (`UGSUpgradeEffect`): no static magnitudes and no stacking any more. New SetByCaller tags:
  - `Data.UpgradeMultiplier` = 1 + total (the Multiply (Additive) modifier of percent upgrades: base × (1 + total));
  - `Data.UpgradeValue` = total (Additive modifiers);
  - `Data.UpgradePicks` = the number of picks.
  - The `GE_Upgrade_*` Blueprints inherit the new modifiers (checked on GE_Upgrade_Damage); no asset change.
- **Floating Gun:**
  - `FloatingGunLevel` is now the number of picks (Data.UpgradePicks): picks 1 and 2 give the two guns.
  - New attribute **`FloatingGunPower`** (total value; not replicated, `TODO(co-op)`) gives the +damage / +fire rate
    steps: picks 1 and 2 add multiplier − 1, later picks the multiplier. Fractions count (power 1.5 = +15%).
  - `DA_FloatingGunSettings`: `DamageBonusPerLevel` / `FireRateBonusPerLevel` renamed to `DamageBonusPerPower` /
    `FireRateBonusPerPower` (the asset used the class defaults). `GetDamageMultiplier(Power)`,
    `GetFireRateMultiplier(Power)`, `GetShotInterval(Power)`; `GetBonusLevels` is gone. Common picks give the same
    numbers as before (5 picks = power 3 = ×1.3, 1.95 shots a second).
  - `UGSFloatingGunComponent::GetPower`, `AGSFloatingGun::GetPower`; the `[gun]` line logs each power change.
- **Powder Keg:** the stacks aren't rounded any more (`GetExplodeChance(float)`), so a Rare pick (1.5) adds 4.5%.
  The `[blast]` line prints fractional stacks.
- **Console:**
  - `gs.Upgrade.Grant <Name> [Count] [Rarity]` (both optional, any order: `Damage 2 Epic`, `Damage Epic`, `L` for
    Legendary). A whole-unit upgrade at Rare is refused with a warning.
  - `gs.Upgrade.List` groups the upgrades by category (Stat Boosts, Abilities, Legendary abilities, Weapons). Each line
    shows the picks by rarity, the total value, the Common pick's value, "whole units" and a cap when there is one.
    The Stats line adds FloatingGunPower, the Floating Gun line shows picks and power.
- **Tests:**
  - New `Upgrades.PickValues` (all 15 upgrades).
  - `Upgrades.StatUpgrades`: one active GE per upgrade instead of N stacks; total value; the capped test upgrade
    gets a BaseValue.
  - `Upgrades.FloatingGunLevels`: power instead of levels (power 0 / 1 / 1.5 / 3), and power 0 after two Common picks,
    3 after five.
  - `Upgrades.Offers`' test upgrades get a BaseValue. Every other test passed unchanged (Common = the old pick).
- **PIE check** (town, god mode, round paused): `gs.Upgrade.Grant Damage 2 Epic` → Damage 1.40;
  `ExtraJump Legendary` → ExtraJumps 3; `DashCharge Rare` → refused ("has no Rare version"); `FloatingGun 1 Rare` then
  `FloatingGun Legendary` → two guns, power 2.5, ×1.25 damage, 1.88 shots a second; `Magnet` (Common) → PickupRadius
  345. `gs.Upgrade.List` showed the four groups and the per-rarity picks.
- **Known issue (cosmetic):** after a refused grant, `gs.Upgrade.Grant` also prints "x0 Rare granted (now 0 pick(s))".
- **Full suite:** 48 tests, all passing, in 113.0 s.

### Prompt 42 — Offer roll and cards
- **The roll** (`UGSUpgradePool::RollOffer` → `TArray<FGSUpgradeChoice>`, each card an upgrade and its rolled rarity;
  run stream as before). For each of the `ChoicesPerOffer` 3 cards:
  1. Roll `LegendaryAbilityChance` (0.008). On a hit the card is a Legendary ability not yet in the offer, picked by
     `AppearanceWeight`, at rarity Legendary.
  2. Otherwise a stat boost, ability or weapon not yet in the offer, by `AppearanceWeight`, then its rarity from its
     category's weights: `StatBoostRarityWeights` and `WeaponRarityWeights` 100 / 20 / 6 / 1, `AbilityRarityWeights`
     100 / 10 / 3 / 0.5 (placeholders, DA_UpgradePool class defaults).
  - **A whole-unit upgrade has no Rare: a Rare roll counts as Common** (`ResolveRarity`). Decided (user).
  - A hit with no Legendary ability left falls back to step 2, and step 2 with nothing left falls back to a Legendary
    ability. Upgrades at MaxStacks are still never offered (until Prompt 44).
  - The old single `RarityWeights` map and the fixed `UGSUpgradeData::Rarity` are gone.
- **Offers** (`UGSUpgradeComponent`): the open offer is `TArray<FGSUpgradeChoice>` (`GetCurrentOffer()`;
  `GetCurrentChoices()` still returns just the upgrades). `GetChoiceValue(Choice)` is what taking a card would add.
  **`ChooseUpgrade` grants the card's rolled rarity.** Rerolls, the queue and events are unchanged. The `[upgrade]
  offer opened` line lists each card as "DA_Upgrade_Damage (Common Stat Boost: +10% damage, now +15% damage, x1)".
- **Card text in data** (`UGSUpgradeData`, set on all 15 assets with MCP):
  - `ValueText`: what a value means, with plurals ("+{Value}% damage", "+{Value} {Value}|plural(one=dash
    charge,other=dash charges)"). `FormatValueText(Value)` fills it; `FormatValue` (logs, console) uses it too.
  - `DisplayScale` (0 = automatic: 100 for percent upgrades, 1 otherwise): Loaded Dice 100, Powder Keg 3 (= ChancePerStack
    in percent), Floating Gun 10 (= DamageBonusPerPower in percent). Values are shown rounded to 0.1 ("+22.5%").
  - **Descriptions rewritten without numbers** (they never contradict the pick line): e.g. Damage "Every hit from your
    weapons does more damage.", Floating Shield "A shield circles you and blocks one whole hit, then comes back after a
    cooldown." Floating Gun's three step texts are "Adds a floating gun over your right shoulder…", "Adds a second
    floating gun, over your left shoulder." and "Makes both floating guns stronger."
- **WBP_UpgradeCard** (MCP; `UGSUpgradeCardWidget::SetChoice(Upgrade, Rarity, PickValue, OwnedPicks, OwnedTotal, Index)`):
  - Top to bottom: key hint, **category** ("STAT BOOST", grey, 12, new `CategoryText`), icon (now 64 px), name,
    **rarity** (the card's rolled rarity, in its color; the frame too), **pick line** (new `PickText`, gold 22: "+15%
    damage", "+2 dash charges"; hidden for a Common pick that only gives a weapon or one of its guns), description (15),
    **"Now: +20% damage"** or "Now: none" (`OwnedText` renamed `NowText`). The card is 480 px tall (was 440).
  - Test hooks: `GetRarity`, `GetCategoryText`, `GetPickText`, `GetNowText`.
- **HUD and run summary icons:** still "xN" = picks; the frame takes the rarest pick so far
  (`FGSUpgradeStack::GetBestRarity`).
- **Simulator:** `UGSDebugLibrary::SimulateUpgradeOffers` and `simulate_upgrade_offers` add cards per upgrade, cards and
  offers per category ("Stat Boost", "Ability", "Legendary ability", "Weapon") and each category's rarity split.
- **Simulation, 10,000 offers, seed 1** (30,000 cards, no short offers):

  | Category | Cards | Offers with one | Common | Rare | Epic | Legendary |
  |---|---|---|---|---|---|---|
  | Stat Boost (7) | 49.8% | 90.3% | 78.6% | 15.9% | 4.7% | 0.78% |
  | Ability (6) | 42.4% | 84.4% | 95.4% | 1.5% (Powder Keg only) | 2.7% | 0.44% |
  | Legendary ability (Second Wind) | 0.77% | 2.3% | | | | 100% |
  | Weapon (Floating Gun) | 7.0% | 21.1% | 79.5% | 15.5% | 4.5% | 0.57% |

  - Each of the 14 other upgrades is on 6.9–7.3% of cards (20.7–21.9% of offers); Second Wind on 0.77%.
  - By rarity: Common 85.2% of cards, Rare 9.6%, Epic 3.8%, Legendary 1.4% (Second Wind included). An offer has a Rare
    card in 26.2% of offers, an Epic in 10.9%, a Legendary in 4.1%.
- **Not built here** (Next up's Prompt 42 text listed them; the prompt didn't): `MaxWeapons` and the first level-up's
  weapon card. With one weapon in the pool they change nothing yet; they move to Prompt 43.
- **Tests:**
  - `Upgrades.Offers` rewritten for the per-card roll: category weights and the 0.8% chance; 30,000 offers checked
    for 3 different cards, Legendary ability cards at 0.8% (always Legendary), even AppearanceWeight spread, each
    category's rarity split and no Rare whole-unit card; forced Legendary (chance 1 / 0); Rare-only weights giving
    Rare vs Common to whole units; per-category weights; AppearanceWeight 0; a pick gets the card's rarity and value; the
    same seed gives the same offer with rarities; simulator categories.
  - `UI.UpgradeChoice`: every card's category, rarity, pick and Now lines, frame color and description; the pick has the
    card's rarity.
  - `Upgrades.PickValues`: every upgrade's Common and Legendary card line (plurals) and number-free descriptions.
  - Upgrade tests check the category and the Common card line instead of the fixed rarity and the old description;
    `Upgrades.PowderKeg` and `Upgrades.FloatingGunLevels` check DisplayScale against their settings.
  - `Run.NewRunResets` picks a card that can't stop its killing blow (it had picked a Floating Shield, which blocked it,
    as designed).
- **PIE check** (town, round paused): a Rare Damage pick, then `gs.XP.Add 100` opened Floating Shield / Damage / Dash
  Charge (all Common). The cards showed "ABILITY · Floating Shield · COMMON · +1 floating shield · … · Now: none",
  "STAT BOOST · Damage · COMMON · +10% damage · … · Now: +15% damage" and "+1 dash charge". `gs.Upgrade.Choose 1` took
  Damage to +25%.
- **Environment:** Windows Smart App Control (switched to On) blocked the freshly built game DLL ("Bad Image",
  0xc0e90002). The user turned it off; see Environment gotchas.
- **Full suite:** 48 tests, all passing, in 114.1 s.

### Prompt 43 — Weapon slots
- **`DA_UpgradePool.MaxWeapons` 3** (class default). `UGSUpgradePool::CountOwnedWeapons` / `CanOfferWeapon`: a weapon the
  player doesn't own is a candidate only while they own fewer than MaxWeapons different weapons; owned weapons always
  stay candidates (as upgrades). The rule is inside `RollOffer`, so offers and rerolls both follow it. The rifle and
  pistol aren't upgrades and don't count.
- **The first offer of a run has a weapon card:** `RollOffer(…, bWeaponCard)` rolls one weapon first (by
  AppearanceWeight, its rarity from the Weapon weights as usual), fills the other cards as usual (they may hold
  another weapon) and puts the weapon at a random position. `UGSUpgradeComponent::IsFirstOfferPending()` is set on a
  new run and cleared by the first pick, so **rerolls of the first offer keep a weapon card** (a reroll can't skip it).
  With no weapon allowed (e.g. MaxWeapons 0) the offer is normal.
- **Card label** (`UGSUpgradeCardWidget::GetCategoryLabel`): a weapon card's category line reads "NEW WEAPON" when the
  player doesn't own it and "WEAPON UPGRADE" when they do.
- **HUD weapon slots** (WBP_HUD, MCP): a new HorizontalBox `TopLeftIconsRow` at the old spot (40, 128) holds
  `WeaponSlotsBox` (new binding) and then `UpgradeIconsBox`, 14 px apart.
  - MaxWeapons slots, built from WBP_UpgradeIcon in a weapon-slot mode (`UGSUpgradeIconWidget::SetWeaponSlot`): icon
    only (no count, no name), a neutral frame (`WeaponSlotColor` with a weapon, a dim `EmptyWeaponSlotColor` when
    empty), no rarity colors. The weapons fill the slots in the order they were first picked
    (`UGSUpgradeComponent::GetOwnedWeapons`).
  - **Weapons no longer appear in the upgrade icon row.** The slots are hidden in the hub with the other combat
    elements and empty again on a new run.
  - Test hooks: `GetWeaponSlotCount`, `GetWeaponInSlot`, `GetWeaponSlot`; icon `IsWeaponSlot`, `IsIconShown`.
- **Run summary** (WBP_RunSummary, MCP): a "Weapons" row after the seed (`WeaponsValue`: "Floating Gun", or "None");
  weapons leave the summary's upgrade icons and "Upgrades picked" text (`GetWeaponsText`).
- **Debug:** `gs.Upgrade.List` adds "Weapon slots (MaxWeapons 3): Floating Gun, -, -; first offer's weapon card done".
- **Tests** (`AGSGameMode::SetUpgradePoolOverride(Pool)`, new, lets a test use a copy of DA_UpgradePool):
  - New `Upgrades.WeaponSlots`.
  - `UI.RoundHUD` picks a non-weapon card from the first offer (it checks the upgrade icon row); `Run.GameOver` expects
    weapons in the summary's weapons line, not its icons; `UI.UpgradeChoice` and `Upgrades.FloatingGunLevels` expect the
    new weapon labels.
- **PIE check** (town, round paused): a Damage pick, then `gs.XP.Add 100`. The first offer showed Leech (Common),
  Loaded Dice (Epic, "+10% critical hit chance") and "NEW WEAPON · Floating Gun · COMMON". The HUD showed three empty
  slots before the Damage icon. After `gs.Upgrade.Choose 2` the first slot showed the weapon icon in a light frame,
  slots 2 and 3 stayed empty, and Damage stayed in the upgrade row.
- **Full suite:** 49 tests, all passing, in 114.3 s.

### Prompt 44 — Overflow effects and no pick caps
- **No pick caps.** `UGSUpgradeData::MaxStacks` and `CanAddStack` are removed, along with their checks in the roll and in
  `GrantUpgrade`. Loaded Dice (was 20) and Powder Keg (was 34) were the only capped upgrades; their assets were
  re-saved.
- **Loaded Dice past 100%** (`GSCombat::RollCriticalHit`; `CritChance` is now only clamped to >= 0):
  - From 100% every hit crits. `CritChance − 1` is the chance that the crit is a **triple hit**
    (`DA_CombatSettings.TripleCritMultiplier` 3, new) instead of double: 130% = every hit crits, 30% of them triple.
    From 200% every hit is triple.
  - The triple roll is a second roll on the run stream, only when a crit chance is past 100%, and none from 200%. Runs
    below 100% use the stream exactly as before.
  - `FGSCritRoll::bTriple` / `GetLevel()` (0 / 1 / 2). Damage specs carry `Data.Critical` = 1 (crit) or 2 (triple).
    The attacker's damage-dealt client call now passes that level instead of a bool (`ClientNotifyDamageDealt(…,
    uint8 CritLevel, …)`: a changed parameter on an existing call, no new RPC).
  - **Triple damage numbers:** "60!!", size 36 (crit 28, normal 20), orange-red (1, 0.35, 0.08) (`TripleCritFontSize`
    / `TripleCritColor` on WBP_HUD). Test hooks: `GetTripleDamageNumbersAdded`, `GetLastDamageNumberCritLevel`.
- **Powder Keg past 100%:** every kill explodes, and the chance past 100% is rolled per blast
  (`AGSGameMode::RollPowderKegDoubleSize`, run stream; no roll below 100% or from 200%) for a **double-size blast**:
  `BlastRadius × DoubleBlastRadiusMultiplier` (2, new; 6 m), the same damage, the explosion effect at scale 2.
  - `UGSCombatSettings::GetRawExplodeChance` / `GetDoubleBlastChance`.
  - The `[blast]` line says "DOUBLE SIZE, radius 600".
  - `GetDoublePowderKegBlasts` / `GetLastPowderKegRadius` (reset on a new run).
  - Note: 34 stacks is 102% (34 × 3%), so the old "MaxStacks 34" already had a 2% double-size chance.
- **Chances snap to 0 and 1** within 0.0001 (`GSCombat::SnapChance`): 20 × 0.05 sums to 1.0000001 in float, which would
  otherwise roll a 0.00001% triple. Exactly 100% (and 200%) stay sure things that need no dice.
- **Cards and `gs.Upgrade.List` show the overflow** (`UGSUpgradeData::OverflowText` + `FormatNowText`, data):
  - Loaded Dice: "Now: +130% critical hit chance (30% of crits deal triple damage)".
  - Powder Keg: "Now: +120% chance that a kill explodes (20% of blasts are double size)".
  - `gs.Upgrade.List` prints the same totals, and new lines: "Loaded Dice: 130.0% crit chance (x2.0); past 100%:
    every hit crits, 30.0% of them triple (x3.0)" and "Powder Keg: … past 100%: every kill explodes, 20.0% of blasts
    double size (6.0 m), N so far".
  - Their descriptions mention it without numbers ("Once every hit is critical, crits can deal triple damage.").
- **WBP_UpgradeCard:** the Now line wraps (it ran across the next cards in the PIE check), description 14 and pick line
  20 pt, the card 540 px tall.
- **`AGSGameMode::SetCombatSettingsOverride`** (tests; new). The GameMode's own reads go through `GetCombatSettings()`.
- **Very high stat values** (no limits added). Checked in code and in PIE (`gs.SetAttr`, god mode):

  | Stat | Value tried | Result |
  |---|---|---|
  | Fire Rate | ×100 (rifle 60,000 rounds a minute) | Works: 85 shots in 6 frames (0.094 s), about 900 a second, frame avg 8.9 ms at 112 fps (one 51 ms spike). The burst fires several shots per frame on the exact schedule (`Weapons.HeldFire` covers that). Limits: at most 256 shots per frame (`MaxShotsPerUpdate`), so the rate tops out at 256 × fps (rifle FireRate ~2,500 at 60 fps); recoil is applied per shot, so at high rates the view climbs fast; every shot traces and plays its impact effect and sound, so the cost grows with the rate. A 30-round magazine is gone in 0.03 s. |
  | Reload Speed | ×1000 | Works: the reload ends the next frame (1.8 ms). Only the attribute's minimum (0.1) is clamped. |
  | Move Speed | ×33 (30,000 cm/s) | MaxWalkSpeed follows. A 300 m/s launch into the east wall stopped at x = 14,956.75 (wall face minus the capsule radius): no tunnelling through the boundary. **Design snags** (the slide and dash part is fixed in Prompt 44b: both scale with Move Speed now): the slide starts at most at `DA_SlideSettings.MaxSpeed` 1,600 cm/s, so once walking is faster (after about 11 Common Move Speed picks: 900 × 1.88 = 1,692) a slide slows the player down; the dash (fixed 4,000 cm/s, then `ExitSpeed`) does too, past about 44 picks. Acceleration stays 6,000 cm/s², so top speed takes v / 6,000 s to reach (5 s at 30,000). |
  | Magnet | 100,000 cm (1 km) | Works: a 10-kill wave's drops all came in within about 2 s; the check is one distance test per pickup per tick. **Quirk:** a pickup more than `MaxMagnetDistance` 100 m from its target is paid at once (a rule for teleports), so with a radius over 100 m, far drops pay out instantly instead of flying. |
  | Bigger Mags | ×1000 | Works: a 30,000-round magazine, the reload filled it, the HUD read "29,705 / 30,000". The int magazine size would only overflow past a ×70,000,000 multiplier (hundreds of millions of picks). |

  - Also seen: MCP's `Input.+key` releases itself after a few frames, so held-input checks from MCP read short bursts.
- **Tests:**
  - `Upgrades.LoadedDice`: 100% every hit crits, never triple, no dice; 21+ picks granted; 150%: every hit crits,
    ~50% triple (×3, level 2), replayable from the stream; 200%: every hit triple, no dice; the overflow text; a real
    rifle hit at 200% deals 60 with a triple number.
  - `Upgrades.PowderKeg`: raw and double-size chances; overflow text; the chain part runs on a settings copy with a
    same-size double blast (34 stacks = 102%); 67 stacks → a 6 m blast with the same damage, no dice; 40 stacks →
    ~20% of 1,000 size rolls double, replayable.
  - `Upgrades.StatUpgrades`: 50 more Damage picks are all granted (Damage 6.3). `Upgrades.Offers`: an upgrade with
    1,000 picks is still offered. Every "has no cap" check is gone, and the card test reads the Now line with overflow.
  - First run: `Upgrades.LoadedDice` missed its first rifle shot right after an editor start (passed on the next runs;
    like the known first-shot flake in `Balance.TimeToKill`).
- **PIE check** (town, god mode): Loaded Dice ×26 and Powder Keg ×40 → `gs.Upgrade.List` printed both overflow lines.
  Two `gs.KillAll` waves: 14 blasts with no double one (P ≈ 4%), then 3 DOUBLE SIZE blasts of 6 m in the next 20. A
  rerolled offer showed the Powder Keg card's wrapped Now line (above), next to a Legendary Second Wind.
- **Full suite:** 49 tests, all passing, in 114.0 s.

### Prompt 44b — Fix: slide and dash scale with Move Speed
Fixes the Move Speed snag found in Prompt 44: the slide and the dash used fixed speeds, so once Move Speed picks made
running faster than them, sliding and dashing slowed the player down.
- **Speed ratio** (`AGSCharacter::GetMoveSpeedRatio`): the MoveSpeed attribute ÷ `DA_PlayerMovementSettings.MaxWalkSpeed`,
  never below 1 (also 1 without an ASC or settings). It is read when a slide or a dash starts and kept for that slide or
  dash (`GetSlideSpeedRatio` / `GetDashSpeedRatio`), so a pick in the middle of one doesn't change it.
- **Slide:** SpeedBoost, MaxSpeed and EndSpeed × the ratio (`UGSSlideSettings::GetSpeedBoost / GetMaxSpeed / GetEndSpeed`).
  MinStartSpeed, Duration, the decay curve, steering, the slide-hop multiplier and the cooldown are unchanged.
- **Dash:** Distance and ExitSpeed × the ratio (`UGSDashSettings::GetDistance / GetExitSpeed`; `GetDashSpeed(Ratio)` =
  scaled distance ÷ Duration). Duration, the invulnerability, the charges and the recharge are unchanged, so a dash still
  takes 0.15 s, covers more ground at a higher Move Speed and ends at the running speed (ExitSpeed 900 = the base walk
  speed, × the ratio).
- DA_SlideSettings and DA_DashSettings keep their values as the base; the scaling is done where they are read. At the
  base Move Speed the ratio is exactly 1 and every number is as before.
- **`gs.Upgrade.List`:** the Stats line ends with "speed ratio x2.20, slide cap 3520 cm/s, dash distance 1320 cm"
  (new `UGSGameplayAbility_Slide::FindGrantedSlide` / `GetSettings`, like the dash's).
- **Measured** (`Upgrades.MoveSpeedSlideDash`, real slide and dash from a full run on the ring road):

  | Move Speed | Slide (run → start → end) | Dash |
  |---|---|---|
  | ×1 (900) | 900 → 1,500 → 600 cm/s | 600 cm in 0.158 s, exit 900 cm/s |
  | ×2 (1,800) | 1,800 → 3,000 → 1,200 cm/s | 1,200 cm in 0.158 s, exit 1,800 cm/s |
  | ×33 (29,700) | start 49,500 cm/s into the east wall: stopped at x = 14,956.6 | 19,800 cm (198 m) into the east wall: stopped at x = 14,956.8 (wall at 15,000) |

- **×33 against town cover** (`Upgrades.MoveSpeedCover`: a dash from 6 m out and a slide from a full run into a crate,
  a low wall, a shack, a tower and the silo, at ×1, ×5 and ×33, sampling every frame in the piece's own frame):
  - **Nothing passes through.** No frame had the capsule inside a piece, the player never left the ground (top Z 98–100),
    and wherever it ended up behind a piece it had gone round it first.
  - **Head-on, flat faces stop it dead** (the silo at yaw 0: the ×33 dash stopped at 557 cm, its face at 558).
  - **Turned cover deflects it.** Most cover is turned a few degrees (jitter), so the dash or slide slides along the
    face, round the corner and keeps going: the ×33 dash into the shack (yaw −18°) ended 184 m further on and 67 m to the
    side; the ×33 slide past the tower went 127 m. At ×1 the same hits stop at the face or slide off by under 70 cm. Not
    limited (as asked); see Known issues.
- **Tests:** new `Upgrades.MoveSpeedSlideDash` and `Upgrades.MoveSpeedCover`. Every existing test passed unchanged.
  - Two test-only fixes while building: the slide test started a slide in the frame the player landed from the teleport
    (it ended at once); both tests now wait until the player stands. The cover test's first "through" check used
    axis-aligned bounds, which flagged skidding round turned cover; it now works in each piece's own frame.
- **PIE check** (town, god mode, round paused): `gs.Upgrade.Grant MoveSpeed 15` → MoveSpeed 1980, MaxWalkSpeed 1980,
  `gs.Upgrade.List` "speed ratio x2.20, slide cap 3520 cm/s, dash distance 1320 cm". `GSPress Ability.Dash` from the
  PlayerStart moved the player 13.8 m (the 13.2 m dash plus a short coast at the 1,980 cm/s exit speed).
- **Full suite:** 51 tests, all passing, in 122.6 s.

### Prompt 45 — Endless levels
- **No level cap.** `UGSXPCurve::MaxLevel` and the curve keys (`XPToReachLevel`) are gone. `DA_XPCurve` now has two
  numbers: **`BaseXP` 100** (level 1 → 2) and **`XPIncreasePerLevel` 30** (each later level needs that much more than
  the one before). `GetXPToReachLevel(L)` = 100 + 30 × (L − 2); `GetTotalXPToReachLevel(L)` is the series in closed form,
  so it is cheap at any level. The asset was re-saved with the two values (the old keys dropped out).
- **`UGSProgressionComponent`:** `FGSProgressionState::MaxLevel`, `GetMaxLevel` and `IsMaxLevel` are removed. There is
  always a next level when there is a curve (`XPForNextLevel` is 0 only without one, e.g. the hub), XP past a level
  always carries over, and a big gain levels up as many times as it covers. `GetLevelProgress` is 0 without a curve
  (was 1 at max level).
- **`gs.XP.SetLevel N`:** any N ≥ 1. XP amounts are int32, so above about level 11,960 (2.1 billion total XP) it uses
  the highest level that fits, with a warning.
- **Rewards and offers at any level:** unchanged code, now unbounded. Every level gained applies `DA_LevelRewards`
  (+10 MaxHealth) and one full heal follows, and every level queues an offer. Level 100: MaxHealth 1,090, 99 offers.
- **HUD:** the "MAX" XP text is gone; it is always "x / y XP" (with thousands separators). The level label is "LV N"
  ("LV 1,000" from four digits). New test hooks `GetLevelLabelText()` / `GetXPLabelText()`.
- **XP needed** (from the previous level / total from level 1): L2 100 / 100, L3 130 / 230, L4 160 / 390, L5 190 / 580,
  L6 220 / 800, L7 250 / 1,050, L8 280 / 1,330, L9 310 / 1,640, L10 340 / 1,980, L25 790 / 10,680, L50 1,540 / 40,180,
  L100 3,070 / 155,430.
- **Levels per cleared round** (every enemy killed and orb collected, XPGain 1, every round cleared from round 1;
  rounds 10 and 20 measured with seeds 2701 / 2702, the other generated rounds at the measured ~8.3 XP per budget point):

  | Round | Wave | XP | Level during the round | XP that level needs | Levels |
  |---|---|---|---|---|---|
  | 1 | 4 melee | 40 | 1 | 100 | 0.4 |
  | 5 | 9 melee, 4 ranged | 150 | 3.5 → 4.4 | 160–190 | ~0.9 |
  | 10 | 8 melee, 11 ranged (19) | 245 | 7.6 → 8.5 | 280–310 | ~0.8 |
  | 20 | 17–19 melee, 18–19 ranged (36–37) | 455–460 | 16.0 → 16.8 | 550 | ~0.85 |

  XP per round and XP per level both grow linearly, so a cleared round stays worth a little under a level. A run
  reaches level ~8.5 after round 10 and ~16.8 after round 20 (the old +25% curve: ~7.9 and ~12.7, and falling
  further behind every round).
- **Tests:** `Progression.XPAndLevels` reworked for the new curve (see the table; the old "cap at 50 / 40 offers" part
  is now "level 10 → 60 in one gain, 50 offers, the remainder carries over"). New `Progression.EndlessLevels`.
  `Upgrades.Offers`, `UI.UpgradeChoice` and `Run.NewRunResets` had hard-coded XP for the old curve (125 + 156, 1000,
  225); they now read the amounts from the curve and check the same things.
- **PIE check** (town, god mode, round paused, real profile): `gs.XP.SetLevel 100`, the 99 offers taken with
  `gs.Upgrade.Choose`, `gs.XP.Add 1535`. The HUD read "LV 100" over a half-full bar and "1,535 / 3,070 XP", and
  "1,090 / 1,090" health; the three-digit label fits with room to spare.
- **Full suite:** 52 tests, all passing, in 122.8 s.

### Prompt 46 — Razor Cards
The second weapon (M2c weapon rules). It throws playing cards from the player, one at a time, at the nearest living
enemy in range with a clear line; each card homes in on the enemy it was thrown at.
- **Homing on `AGSProjectile`** (`FGSProjectileLaunch::HomingTarget` / `HomingTurnRate`): each tick, before the sweep,
  the velocity turns toward the target's center by at most the turn rate, at the same speed. If the target dies or goes
  away first, the projectile drops it (`GetHomingTarget()` is null) and flies on straight until it hits something or its
  lifetime ends. Without a target nothing changes (the Floating Gun's bullets). Projectiles now also face their direction
  of travel every tick, and `SpinRate` spins them around their own up axis (cosmetic). New `GetLastHitActor()`.
- **`Combat/GSRazorCardsSettings.h` (`UGSRazorCardsSettings`) → `Data/DA_RazorCardsSettings`**, set as
  `RazorCardsSettings` on BP_GSGameMode (`AGSGameMode::GetRazorCardsSettings()`): Damage 6, CardsPerSecond 2, Range
  2,500 cm, TargetRefreshInterval 0.1 s, DamageBonusPerPower / FireRateBonusPerPower 0.1, DamageEffect GE_Damage,
  ThrowOffset (30, 0, 40); CardSpeed 3,000 cm/s, HomingTurnRate 720°/s, CardLifetime 1.25 s, CardRadius 10, PoolPrewarm 8;
  look: the engine cube at (0.25, 0.18, 0.01) with the new `Materials/MI_RazorCard` (an instance of M_XPOrb: white,
  intensity 1.5), CardSpinRate 1,080°/s, ThrowSound `VR_click3_Cue` (editor content), RadialBurst ×0.2 on impact.
- **`Combat/GSRazorCardsComponent.*` (`UGSRazorCardsComponent`, on `AGSCharacter`, `GetRazorCards()`)**: throws while
  the new attribute **`RazorCardsLevel`** (picks) is 1 or more; **`RazorCardsPower`** gives the +10% damage / fire rate
  per point (both not replicated, `TODO(co-op)`). No actor of its own: cards leave from 30 cm in front of and 40 cm above
  the capsule center.
  - Targeting: the nearest living `AGSEnemyCharacter` within Range of the throw point with a clear line (WorldStatic /
    WorldDynamic trace), every 0.1 s and before each card.
  - The exact schedule of the Floating Gun (Prompt 31b rules): a card is due one interval after the previous card's
    scheduled time, a long frame throws all it owes (a late card starts further along), nothing is banked without a
    target, a fire rate change re-times from the last card.
  - Every weapon rule: damage = Damage × the power bonus × the player's Damage, a crit roll per card, Piercing Rounds
    doesn't apply (a card stops at the first target), GE_Damage from the player's ASC (its kills are the player's), no
    cards while dead, in a safe zone or paused, no collision, a new run (level 0) stops it.
  - Log prefix `[cards]`: one line when the picks or power change ("Razor Cards 3 pick(s), power 3 -> x1.30 damage
    (7.8 per card), 2.60 cards/s").
- **Upgrade:** `UGSUpgradeEffect_RazorCards` → `Abilities/GE_Upgrade_RazorCards` (picks on RazorCardsLevel, total on
  RazorCardsPower). `Data/Upgrades/DA_Upgrade_RazorCards`: Weapon, BaseValue 1, WeaponGivingPicks 1, DisplayScale 10,
  ValueText "+{Value}% Razor Cards damage and fire rate"; card texts "New weapon: throws homing cards at the nearest
  enemy." (none owned) and "Makes Razor Cards stronger." (the pick line shows the "+10% Razor Cards damage and fire
  rate"). Added to DA_UpgradePool (16 upgrades; two weapons). It shows in the HUD's weapon slots and the run summary's
  weapons line like the Floating Gun.
- **Debug:** `gs.Upgrade.Grant RazorCards [N] [Rarity]`; `gs.Upgrade.List` adds RazorCardsLevel / RazorCardsPower to
  its Stats line and a line "Razor Cards: 1 pick(s), power 0, x1.00 damage (6.0 per card), 2.00 cards/s, 71 card(s)
  thrown, target GSEnemyCharacter_8".
- **Damage per second** (see Tuning values): one pick of either weapon is 12 DPS (Razor Cards 6 × 2; one Floating Gun
  8 × 1.5). The gun's second pick doubles it with the second gun (24), Razor Cards' second pick adds 10% (13.2); at
  power 3 Razor Cards does 20.3 and two guns 40.6. Razor Cards trades damage for never missing.
- **Tests:** new `Upgrades.RazorCards`. Measured: 4 cards in 2 s at power 0 (50 frames on schedule), 6.0 / 6.6 / 7.8
  per card at power 0 / 1 / 3, 5 cards in 2 s at power 3 (19.5 damage a second against one bandit), and 8 of 8 cards
  hit a bandit running past at 584 cm/s. `Upgrades.Offers` (16 upgrades, 15 even), `Upgrades.PickValues` (Razor Cards'
  values and card lines) and `Upgrades.WeaponSlots` (the first offer's weapon card can be either weapon; the slot-limit
  step leaves Razor Cards out of its pool copy so it has exactly two weapons) were updated.
- **PIE check** (town, god mode, round paused): `gs.Upgrade.Grant RazorCards`, `gs.Spawn MeleeBandit 3`: the cards killed
  all three before the next capture (the first capture caught the cards as white streaks next to the camera, the
  bandits behind the player). Four more bandits: two were at 12 HP (8 cards each) a few seconds later and the HUD read
  "2 COMBO" with their XP collected; the weapon slot showed the Razor Cards icon. `gs.Upgrade.List`: 71 cards thrown.
- **Full suite:** 53 tests, all passing, in 127.1 s.

### Prompt 47 — Barbed Wire
The third weapon (M2c weapon rules): a ring on the ground around the player that damages every living enemy inside it
every 0.5 s.
- **`Combat/GSBarbedWireSettings.h` (`UGSBarbedWireSettings`) → `Data/DA_BarbedWireSettings`**, set as
  `BarbedWireSettings` on BP_GSGameMode (`AGSGameMode::GetBarbedWireSettings()`): Radius 350 cm, MaxHeightDifference
  200 cm, Damage 5, TickInterval 0.5 s, DamageBonusPerPower 0.1, RadiusBonusPerPower 0.05, DamageEffect GE_Damage; look:
  RingSegments 48 of SegmentMesh (the engine cube) with the new `Materials/MI_BarbedWire` (an instance of M_XPOrb, grey,
  intensity 0.8), WireThickness 4 cm, HeightAboveFloor 3 cm, HitEffect RadialBurst at HitEffectScale ×0.06.
- **`Combat/GSBarbedWireComponent.*` (`UGSBarbedWireComponent`, on `AGSCharacter`, `GetBarbedWire()`)**: active while the
  new attribute **`BarbedWireLevel`** (picks) is 1 or more; **`BarbedWirePower`** gives +10% damage and +5% radius per
  point (both not replicated, `TODO(co-op)`).
  - **Inside:** an enemy's center within the radius of the player's center, measured flat, and no more than 2 m above or
    below. Walls don't matter.
  - **Ticks** on an exact schedule: the first one as soon as it is owned, then one every 0.5 s from it; a long frame runs
    every tick it owes; while dead or in a safe zone nothing is banked; a paused game doesn't tick it.
  - **Each tick**: everyone inside is collected first, then each takes GE_Damage from the player's ASC (Damage × the
    power bonus × the player's Damage, its own crit roll, a hit result at the enemy for the damage number) and gets the
    hit effect. Its kills are the player's.
  - **The ring**: a runtime `UInstancedStaticMeshComponent` (no collision, overlaps, navigation or shadow), placed at the
    feet every frame in world space (it doesn't turn with the player), rebuilt when the radius changes, hidden when not
    owned or dead. A new run (level 0) hides it and stops the ticks.
  - Log prefix `[wire]`: one line when the picks or power change ("Barbed Wire 11 pick(s), power 30 -> x4.00 damage
    (20.00 per tick), radius 875 cm (x2.50), every 0.50 s").
- **Card text with two numbers:** new `UGSUpgradeData::SecondaryDisplayScale` and a `{Value2}` placeholder in ValueText.
  `Data/Upgrades/DA_Upgrade_BarbedWire`: Weapon, BaseValue 1, WeaponGivingPicks 1, DisplayScale 10, SecondaryDisplayScale
  5, ValueText "+{Value}% Barbed Wire damage, +{Value2}% size" ("+10% Barbed Wire damage, +5% size" for a Common pick,
  "+15%, +7.5%" for a Rare one); card texts "New weapon: a ring around you that hurts every enemy inside it." and "Makes
  Barbed Wire stronger and bigger.". `UGSUpgradeEffect_BarbedWire` → `Abilities/GE_Upgrade_BarbedWire`. Added to
  DA_UpgradePool (17 upgrades, three weapons).
- **`M_XPOrb`** now has the "Used with Instanced Static Meshes" usage flag; the ring's material instance needs it (the
  first test run logged that the default material would be used).
- **Debug:** `gs.Upgrade.Grant BarbedWire [N] [Rarity]`; `gs.Upgrade.List` adds BarbedWireLevel / BarbedWirePower and a line
  "Barbed Wire: 11 pick(s), power 30, radius 875 cm, x4.00 damage (20.00 per tick x Damage), every 0.50 s, 18 tick(s),
  372 hit(s), 30 inside last tick".
- **Tests:** new `Upgrades.BarbedWire` (see the test table). `Upgrades.Offers` (17 upgrades, 16 even), `Upgrades.PickValues`
  (Barbed Wire's values and card lines) and `Upgrades.WeaponSlots` (any of three weapons in the first offer; the slot-limit
  step leaves Razor Cards and Barbed Wire out of its pool copy) were updated.
- **PIE check and frame time with 30 enemies inside** (town, god mode, round paused, editor throttling off, 120 fps
  cap): Barbed Wire with 10 Legendary picks (power 30, radius 8.75 m, so the whole crowd fits), the player's Damage set to
  0.01 so nobody died (each tick still hits all 30 and plays 30 hit effects), `gs.Spawn MeleeBandit 30`; once all 30 were
  within 2.7 m, `gs.Perf 5` twice, then a new run with the same 30 bandits and no ring as a control:

  | | Frame avg | p95 | Max | Game avg | Render avg | GPU avg |
  |---|---|---|---|---|---|---|
  | Ring, 30 inside (1st) | 8.95 ms (112 fps) | 10.08 | 115.66 | 8.54 | 4.46 | 4.82 |
  | Ring, 30 inside (2nd) | 8.53 ms (117 fps) | 9.36 | 34.12 | 7.97 | 4.57 | 4.86 |
  | No ring, same 30 (control) | 8.44 ms (119 fps) | 8.33 | 28.86 | 5.44 | 3.13 | 4.49 |

  The ring with 30 inside costs about 2.5 ms of game thread and 1.4 ms of render on average (30 damage specs, 30 damage
  numbers and 30 particle bursts every 0.5 s), and the frame stays at about 117 fps. The first sample's 116 ms spike
  didn't repeat (likely the first use of the hit effect at that scale). `gs.Upgrade.List`: 372 hits in 18 ticks, "30
  inside last tick". The screenshot showed the crowd inside the grey ring and the hit bursts on every bandit; the bursts
  filled the screen, so the hit effect scale was halved to ×0.06 afterwards.
- **Full suite:** 54 tests, all passing, in 129.5 s.

### Prompt 48 — Tests + M2b and M2c checkpoint
- **Test audit:** every rule in the prompt's list was checked against the suite. The rule → test map:

  | Rule | Tests |
  |---|---|
  | Every upgrade at Common / Rare / Epic / Legendary changes its stat by the right amount; whole units give 1 / 2 / 3 and never roll Rare; a new run resets everything | `Upgrades.PickValues`, `Upgrades.Offers` (no Rare whole-unit card in 30,000 offers), new `Checkpoint.WeaponPicksAndNewRun`, `Run.NewRunResets` |
  | Offers: three different cards, weights per category, the Legendary ability chance (always Legendary), the same seed gives the same offers and rerolls | `Upgrades.Offers`, `Run.SameSeedSameRun` |
  | Weapons: the first offer's weapon card, no unowned weapon with MaxWeapons owned (rerolls too), owned weapons still offered, HUD slots | `Upgrades.WeaponSlots`, new `Checkpoint.WeaponLimitAllThree` |
  | A new run has 1 dash charge; Bigger Mags rounds up; Leech never heals above MaxHealth | `Upgrades.DashCharge`, `Checkpoint.WeaponPicksAndNewRun`, `Upgrades.BiggerMagsAndLeech` |
  | Loaded Dice and Powder Keg at 0%, 100% and past 100%; the blast hurts enemies, never the player; a chain ends | `Upgrades.LoadedDice`, `Upgrades.PowderKeg`, new `Upgrades.PowderKegChainEnds` |
  | Piercing Rounds: up to N + 1 enemies in a line, each once, walls stop it | `Upgrades.PiercingRounds` |
  | Attack order: dash i-frames use no shield; a shield cancels a hit and comes back after its cooldown; Second Wind only on a killing hit, one charge each | `Abilities.DashInvulnerabilityBlocksDamage`, `Upgrades.FloatingShield`, `Upgrades.SecondWind` |
  | The three weapons: valid targets only, power scaling, kills are the player's | `Upgrades.FloatingGun`, `Upgrades.FloatingGunLevels`, `Upgrades.RazorCards`, `Upgrades.BarbedWire` |
  | Health orbs from weapon and Powder Keg kills at the same chance as own kills | new `Economy.HealthOrbsAllSources` |
  | Levels: no cap, a fixed step per level | `Progression.XPAndLevels`, `Progression.EndlessLevels` |

- **New tests (4):** `Checkpoint.WeaponPicksAndNewRun`, `Checkpoint.WeaponLimitAllThree`, `Upgrades.PowderKegChainEnds`
  and `Economy.HealthOrbsAllSources` (see the test table).
- **Damage dealt by source** (`UGSRunStats`; run state, reset with the run, not replicated, `TODO(co-op)`):
  - `EGSDamageSource`: Gun (rifle / pistol), FloatingGun, RazorCards, BarbedWire, PowderKeg, Other (`gs.KillAll`,
    `gs.Damage`, anything untagged).
  - Each damage spec carries a native tag `Damage.Source.Gun / FloatingGun / RazorCards / BarbedWire / PowderKeg`
    (dynamic asset tags; GA_Fire, the projectile through `FGSProjectileLaunch::DamageSource`, Barbed Wire and the Powder
    Keg blast set it). `UGSAttributeSet` reads it, and `AGSGameMode::HandleDamageApplied` passes it to
    `AddDamageDealt(Amount, Source)`.
  - Read access: `GetDamageDealtBy(Source)`, and per round in `FGSRoundStats::GetDamageBy`.
- **Health orbs per round:** `FGSRoundStats` counts the orbs dropped and collected and the health they healed;
  `UGSRunStats::GetHealthOrbsDropped()` gives the run total.
- **Log lines:**
  - `[round]` now ends with ", health orbs D dropped / C collected / H healed, damage dealt: rifle/pistol N, Floating
    Gun N, …".
  - "Run over in round N …" adds the damage dealt by source and the orbs.
  - `gs.Run.Stats` adds a "Damage by source" line and the orbs dropped.
- **`gs.Debug.AutoPickUpgrades 1`** (new cheat cvar, `UGSDebugLibrary::ScheduleAutoPickUpgrades` /
  `ChooseUpgradeForAutoPick`): with offers open, a frame later every open offer is taken by a fixed policy. That lets a
  playtest run from the console without stopping at the choice screen. The policy: an unowned weapon while a slot is
  free, else an owned weapon, else the rarest card. An offer with only Common cards and no weapon is rerolled first
  while rerolls last. `AGSGameMode::UpdateUpgradeChoicePause` schedules it; it does nothing at 0.
- **Simulation** (`simulate_upgrade_offers(10000, 1)`, the 17-upgrade pool; 30,000 cards, no short offers):

  | Upgrade | Cards | Offers | | Upgrade | Cards | Offers |
  |---|---|---|---|---|---|---|
  | Move Speed | 6.41% | 19.2% | | Damage | 6.19% | 18.6% |
  | Extra Jump | 6.41% | 19.2% | | Bigger Mags | 6.17% | 18.5% |
  | Powder Keg | 6.39% | 19.2% | | Leech | 6.16% | 18.5% |
  | Fire Rate | 6.33% | 19.0% | | Dash Charge | 6.14% | 18.4% |
  | Piercing Rounds | 6.25% | 18.8% | | Reload Speed | 6.13% | 18.4% |
  | Magnet | 6.24% | 18.7% | | Razor Cards | 6.08% | 18.2% |
  | Barbed Wire | 6.22% | 18.7% | | Loaded Dice | 5.96% | 17.9% |
  | Floating Shield | 6.21% | 18.6% | | Floating Gun | 5.94% | 17.8% |
  | Second Wind | 0.77% | 2.3% | | | | |

  | Category | Cards | Offers with one | Common | Rare | Epic | Legendary |
  |---|---|---|---|---|---|---|
  | Stat Boost (7) | 43.4% | 84.6% | 78.5% | 15.9% | 4.6% | 0.90% |
  | Ability (6) | 37.6% | 78.3% | 95.3% | 1.5% (Powder Keg only) | 2.7% | 0.48% |
  | Legendary ability (Second Wind) | 0.77% | 2.3% | | | | 100% |
  | Weapon (3) | 18.2% | 48.1% | 79.3% | 16.0% | 4.2% | 0.53% |

  - The weights work out as planned: Stat Boosts and Weapons at 78.7 / 15.7 / 4.7 / 0.79% (100 / 20 / 6 / 1), Abilities at
    95.3% Common because a whole unit's Rare counts as Common.
  - By rarity: Common 84.4% of cards (in 99.6% of offers), Rare 10.4% (28.1% of offers), Epic 3.8% (10.9%), Legendary
    1.44% (4.3%, Second Wind included).

#### M2b + M2c checkpoint — two full loops in PIE
Hub → run → death → hub, twice, and then a third Start Run to see it start fresh. The seeds were set in the hub
(`gs.Run.Seed 4801` / `4802`) and each run started with `gs.Market.Return` (the portal's path). Editor throttling was
off; the real profile slot was used.
- **How it was played** (as in Prompt 28, MCP can't react in real time):
  - Cleared rounds: god mode on. The weapons acted on their own. Each script pass aimed a rifle burst at the nearest
    enemy, and every second pass sent `gs.KillAll` once the whole wave had spawned. Some rounds the weapons cleared
    alone before a KillAll pass came.
  - The death round: god mode off, standing still, no KillAll.
  - Upgrades: `gs.Debug.AutoPickUpgrades 1` (policy above), so the picks went to weapons whenever one was offered.
  - Read the numbers with that in mind:
    - "Combat" is spawn time plus command delay, not kill speed.
    - `gs.KillAll` damage is "other".
    - Health stayed full, so the orbs healed nothing.
    - The rifle numbers are low because `Input.+key` releases fire after a few frames.

**Loop 1 (seed 4801): died in round 5, 1:38 run time**

| Round | Wave | Combat | Cash collected + bonus | XP | Level after | Health orbs (dropped / collected / healed) | Damage dealt | Offer → pick |
|---|---|---|---|---|---|---|---|---|
| 1 | 4 melee | 28.1 s | $46 + $35 (missed fast clear) | 40 | 1 | 0 / 0 / 0 | rifle 120, KillAll 240 | — |
| 2 | 5 melee, 1 ranged | 12.8 s | $79 + $50 | 65 | 2 | 0 / 0 / 0 | KillAll 380 | Damage (Rare) / Barbed Wire (Common) / Loaded Dice (Common) → **Barbed Wire, Common** |
| 3 | 6 melee, 2 ranged | 8.9 s | $117 + $50 | 90 | 2 | 1 / 1 / 0 | Barbed Wire 155, KillAll 385 | — |
| 4 | 7 melee, 3 ranged | 11.4 s | $145 + $50 | 115 | 3 | 3 / 3 / 0 | rifle 146, Barbed Wire 240, KillAll 336 | Floating Gun (Common) / Extra Jump (Common) / Move Speed (Epic) → **Floating Gun, Common** |
| 5 | 9 melee, 4 ranged | died after 6.4 s (120 damage) | — | — | 3 | 0 / 0 / 0 | Floating Gun 72, Barbed Wire 75 | — |

Totals: 4 rounds cleared, level 3, 29 kills, best combo 8, $572 earned (balance $7,309 → $7,881), 0 rerolls used, 0
fallback spawns. Weapons held: Barbed Wire (power 0), Floating Gun (one gun, power 0). Damage over the run: rifle 266,
Barbed Wire 470, Floating Gun 72, `gs.KillAll` 1,340 (2,148 in total). Health orbs: 4 dropped, 4 collected, 0 healed.
The summary showed these numbers ("Weapons: Barbed Wire, Floating Gun"; "Upgrades picked: None", since only weapons
were taken).

**Loop 2 (seed 4802): died in round 8, 3:13 run time**

| Round | Wave | Combat | Cash collected + bonus | XP | Level after | Health orbs (dropped / collected / healed) | Damage dealt | Offer → pick |
|---|---|---|---|---|---|---|---|---|
| 1 | 4 melee | 16.9 s | $43 + $35 (missed fast clear) | 40 | 1 | 0 / 0 / 0 | rifle 60, KillAll 180 | — |
| 2 | 5 melee, 1 ranged | 13.4 s | $79 + $50 | 65 | 2 | 1 / 1 / 0 | KillAll 380 | Magnet (Common) / Piercing Rounds (Common) / Floating Gun (Common) → **Floating Gun, Common** |
| 3 | 6 melee, 2 ranged | 7.2 s | $117 + $50 | 90 | 2 | 2 / 2 / 0 | Floating Gun 80, KillAll 460 | — |
| 4 | 7 melee, 3 ranged | 13.2 s | $165 + $50 | 115 | 3 | 2 / 2 / 0 | Floating Gun 150, KillAll 572 | Leech (Common) / Move Speed (Common) / Floating Gun (Rare) → **Floating Gun, Rare** (second gun, power 0.5) |
| 5 | 9 melee, 4 ranged | 39.2 s (the guns alone) | $150 + $35 (missed fast clear) | 150 | 4 | 1 / 1 / 0 | Floating Gun 1,045 | Piercing Rounds (Common) / Move Speed (Common) / Floating Gun (Rare) → **Floating Gun, Rare** (power 2: ×1.2, 1.8 shots/s each) |
| 6 | generated, 12 | 32.2 s (the guns alone) | $168 + $35 (missed fast clear) | 160 | 5 | 2 / 2 / 0 | Floating Gun 922 | Extra Jump / Razor Cards / Floating Shield (all Common) → **Razor Cards, Common** |
| 7 | generated, 15 | 11.2 s | $259 + $50 | 185 | 6 | 2 / 2 / 0 | Floating Gun 360, Razor Cards 119, KillAll 825 | Floating Shield / Damage / Razor Cards (all Common) → **Razor Cards, Common** (power 1) |
| 8 | generated, 17 | died after 8.0 s (147 damage) | $20 | 20 | 6 | 0 / 0 / 0 | Floating Gun 265, Razor Cards 101 | — |

Totals: 7 rounds cleared, level 6, 70 kills, best combo 12, $1,306 earned (balance $7,881 → $9,187), 0 rerolls used, 0
fallback spawns. Weapons held: Floating Gun (two guns, power 2), Razor Cards (power 1). Damage over the run: Floating Gun
2,821, Razor Cards 220, rifle 60, `gs.KillAll` 2,416 (5,518 in total). Health orbs: 10 dropped, 10 collected, 0 healed.
The summary matched ("Weapons: Floating Gun, Razor Cards").

- **After loop 2:** "Return to Market" (a Slate button click) opened the hub with $9,187, level 1, 100 / 100 health and
  no weapons. `gs.Market.Return` then started a third run (random seed) at round 1, level 1, with no weapons, shields or
  dash charges past the base, and the cash kept.
- **Spawns:** 0 fallbacks in all 13 waves. In the 11 cleared waves the closest spawn was 12.3–18.5 m (ring 12–25 m),
  and none was on-screen.
- **Frame time** (`gs.Perf 5` right after each death, the enemies still alive and running their AI, the weapons idle
  because the player was dead; 120 fps cap):

  | Loop | Enemies alive | Frame avg | p95 | Max | Game | Render | GPU |
  |---|---|---|---|---|---|---|---|
  | 1 (round 5) | 12 | 8.43 ms (119 fps) | 8.33 | 52.28 | 3.49 | 2.77 | 3.42 |
  | 2 (round 8) | 13 | 8.36 ms (120 fps) | 8.33 | 21.82 | 3.51 | 2.79 | 3.88 |

  The weapons' own cost was measured in their prompts (Barbed Wire with 30 inside: about +2.5 ms game thread).
- **Observations** (suggestions only, nothing changed):
  - **The Floating Gun carries a run.** Two guns at power 2 cleared rounds 5 and 6 on their own while the player stood
    in god mode, and dealt 51% of loop 2's damage (87% of what wasn't `gs.KillAll`). Barbed Wire at power 0 (470 over
    loop 1) and Razor Cards at power 0–1 (220 over two rounds) did far less. The Floating Gun's second pick doubles it
    (the second gun) where the others gain 10%. A balance pass should look at that.
  - **Weapons alone don't keep a still player alive.** Loop 1 died in round 5 in 6.4 s (two weapons at power 0) and
    loop 2 in round 8 in 8.0 s (four weapon picks), each to 120–147 damage while standing still.
  - **Levels:** loop 1 levels 1, 2, 2, 3 after rounds 1–4; loop 2 levels 1, 2, 2, 3, 4, 5, 6 after rounds 1–7, about one
    a round from round 4 (Prompt 45's estimate: a little under one per cleared round).
  - **Offers:** 7 offers, all with a weapon card (the first is guaranteed; the other six came at the normal 48%, about a
    1.2% streak). 5 of the 21 cards were not Common: Damage Rare, Move Speed Epic and Floating Gun Rare ×3.
  - **Health orbs:** 14 dropped from 99 kills (14%; the chance is 20%), all collected, 0 healed, because god mode kept
    health full and the vacuum at full health heals nothing. The death rounds had too few player kills to drop one.
    How much they heal in a real fight is still untested.
  - **Fast clear** was missed in round 1 of both loops (17–28 s against 14 s) and in loop 2's rounds 5–6 (the guns alone
    took 32–39 s against 26–27.5 s).
  - **Round 1 of loop 1 counted 5 kills for a wave of 4.** It may have been a target dummy hit by the rifle; not looked
    into.
- **Full suite:** 58 tests, all passing, in 131.7 s.

## Weapons — the last four (Prompts 49–53)

The four remaining weapons of the M2c design, each its own prompt, then a weapons checkpoint (53). Every one follows
**Rules for every weapon** (M2c design update) and is built like Razor Cards and Barbed Wire.

### Prompt 49 — Dynamite
Every 4 s it lobs a stick of dynamite at the enemy in range with the most other enemies around it; the stick explodes
where it lands.
- **New: thrown weapon actors** (shared with the Molotov and later weapons):
  - `Combat/GSThrownActor.*` (`AGSThrownActor`): a pooled, abstract actor with a mesh and no collision, hidden and not
    ticking while pooled. It ticks with the world, so it pauses with the game. Not replicated (`TODO(co-op)`).
  - `Combat/GSThrownSubsystem.*` (`UGSThrownSubsystem`, world subsystem): the pool. `Acquire<T>()`, `Release`,
    `ReleaseAll`, `GetActive`, `GetNumActive(Class)`. `AGSGameMode::StartRun` calls `ReleaseAll()` next to the projectile
    pool's, so a new run drops everything in the air.
  - `Combat/GSLobbedThrow.*` (`AGSLobbedThrow`): flies a fixed arc from a start to a landing point over a flight time
    (apex `ArcHeight` above the straight line), tumbling, with no collision (it goes over cover). When it lands it goes
    back to the pool and then calls its `OnLanded` callback. A late throw starts that far along the arc. Dropped by a new
    run, it never lands.
  - **Chosen over `AGSProjectile`**, which sweeps and stops at the first target or wall: a lob has to pass over cover and
    land at a set point at a set time.
- **`Combat/GSDynamiteSettings.h` (`UGSDynamiteSettings`) → `Data/DA_DynamiteSettings`**, set as `DynamiteSettings` on
  BP_GSGameMode (`AGSGameMode::GetDynamiteSettings()`): Damage 40, BlastRadius 300 cm, ThrowInterval 4 s, Range 2,000 cm,
  TargetRefreshInterval 0.1 s, DamageBonusPerPower 0.1, RadiusBonusPerPower 0.05, DamageEffect GE_Damage, ThrowOffset
  (20, 0, 60); FlightTime 0.6 s, ArcHeight 300 cm; look: the engine cylinder at (0.08, 0.08, 0.3) with the new
  `Materials/MI_Dynamite` (an instance of M_XPOrb, red), tumbling 720°/s, ThrowSound `VR_click3_Cue`, BlastEffect
  `SimpleExplosion` scaled to radius / `BlastEffectRadius` 300, BlastSound `VR_negative_Cue` (the Powder Keg's; editor
  content).
- **`Combat/GSDynamiteComponent.*` (`UGSDynamiteComponent`, on `AGSCharacter`, `GetDynamite()`)**: active while the new
  attribute **`DynamiteLevel`** (picks) is 1 or more; **`DynamitePower`** gives +10% damage and +5% blast radius per point
  (both not replicated, `TODO(co-op)`).
  - **Target** (picked at the throw): among living enemies within 20 m of the player, the one with the most other living
    enemies within the current blast radius of it (`CountNeighbours`); the nearest one on a tie. No clear line is needed.
  - **Schedule** like the other weapons: a throw is due one interval after the last throw's scheduled time; a long frame
    throws all it owes; while no enemy is in range (checked every 0.1 s), dead or in a safe zone nothing is banked, and the
    first throw comes at once when an enemy is in range again (0.03 s in the test). Power doesn't change the interval.
  - **The stick** lands at the target's feet where it stood when thrown, 0.6 s later. **The blast** is centered on the
    target's body (its position at the throw) and hits every living enemy within the blast radius, 3D distance, no line
    of sight, like Powder Keg. Players are never hit. Each enemy hit gets GE_Damage from the player's ASC with its own
    crit roll (Loaded Dice), a hit result for its damage number and the new `Damage.Source.Dynamite` tag. The damage and
    the radius are set at the throw.
  - Its kills are the player's (cash, XP orb, health orb chance, combo, Leech, Powder Keg, run-stats kills).
  - Test hooks: `GetThrows`, `GetBlasts`, `GetLastBlastHits`, `GetHitsDealt`, `GetLastBlastCenter/Radius`, `GetLastLanding`,
    `GetLastTarget`, `GetBurstStartTime`, `GetBurstShots`, `Explode`, `FindTarget`, `CanThrow`.
  - Log prefix `[dynamite]`: one line when the picks or power change, one per blast ("blast 3 at …: radius 300, damage
    40.0, 3 enemies hit").
- **Run stats:** `EGSDamageSource::Dynamite` ("Dynamite" in the `[round]` line, "Run over" and `gs.Run.Stats`).
- **Upgrade:** `UGSUpgradeEffect_Dynamite` → `Abilities/GE_Upgrade_Dynamite`. `Data/Upgrades/DA_Upgrade_Dynamite`: Weapon,
  BaseValue 1, WeaponGivingPicks 1, DisplayScale 10, SecondaryDisplayScale 5, ValueText "+{Value}% Dynamite damage,
  +{Value2}% blast size"; card texts "New weapon: lobs dynamite at the biggest group of enemies nearby." and "Makes
  Dynamite stronger and its blast bigger.". Added to DA_UpgradePool (18 upgrades, four weapons).
- **Debug:** `gs.Upgrade.Grant Dynamite [N] [Rarity]`; `gs.Upgrade.List` adds DynamiteLevel / DynamitePower and a line
  "Dynamite: 1 pick(s), power 0, x1.00 damage (40.0 per blast x Damage), blast radius 300 cm, every 4.00 s, 3 thrown, 3
  blast(s), 7 hit(s), 3 hit by the last blast".
- **Damage per second** (Damage 1, no crits; measured in the test): **10 against one enemy** (40 every 4 s; 120 in 3
  blasts), **50 against a group of five** within 3 m (600 in 3 blasts). Next to the others at power 0: Floating Gun 12 on
  one target (24 with both guns), Razor Cards 12 on one target, Barbed Wire 10 on every enemy inside (50 for five).
- **Tests:** new `Upgrades.Dynamite` (see the test table). Changed, because a fourth weapon made them untrue:
  - `Upgrades.Offers`: 18 upgrades instead of 17, and "the 17 other upgrades come up evenly" instead of 16.
  - `Upgrades.PickValues`: Dynamite's expectation and its card lines; "all 18 upgrades checked".
  - `Upgrades.WeaponSlots`: its two-weapon pool copy also leaves Dynamite out. Its "later offers are rolled as usual"
    check was `Without > 5` of 20 offers with a comment of "about 79% have none"; with four weapons that share is about
    42%, and with seven it is about 27%, where a fixed 5 of 20 would start failing. It now rolls 200 later offers and checks
    that the share without a weapon card is within 10 points of the share the pool gives (42.1% expected, 40.0% measured).
  - `Checkpoint.WeaponPicksAndNewRun`: Dynamite's power after each rarity (0 / 1.5 / 3.5 / 6.5); before the new run
    Dynamite is owned, after it it is gone and nothing thrown is left in play.
  - `Checkpoint.WeaponLimitAllThree`: a new first step with the **real** pool. Three of its weapons owned, 60 offers and
    their rerolls never offer the unowned real weapon (Dynamite), and the owned ones are still offered (31 cards). The
    test-weapon steps are unchanged.
- **Decided here, to confirm:**
  - The blast is centered on the target's body where it stood at the throw (Powder Keg also measures from the body), and
    the stick lands at its feet. A bandit that keeps walking can leave the blast: a melee bandit covers about 3 m in the
    0.6 s flight.
  - A stick already in the air when the player dies still explodes (like the Floating Gun's bullets in flight). A new run
    drops it without exploding.
  - The neighbour count uses the current blast radius (it grows with power).
  - The damage and radius are set at the throw; the target is picked at the throw.
- **PIE check** (town, god mode, round paused, editor throttling off; restored after): `gs.Upgrade.Grant Dynamite`,
  `gs.Spawn MeleeBandit 5`. The weapon slot showed the Dynamite icon. Blasts came 4.0 s apart: 2, 2, 3 and 3 enemies hit.
  `gs.Upgrade.List` printed the Dynamite line above. (A first try sent the commands too late: round 1 killed the player,
  and the dead player threw nothing, as designed.)
- **Full suite:** 59 tests, all passing, in 154.4 s.

### Prompt 50 — Lucky Coin
Every 1.5 s it flips a coin at the nearest enemy; the coin bounces from enemy to enemy, never hitting one twice in a
flip.
- **`AGSProjectile`, two optional launch fields** (the Floating Gun and Razor Cards don't set them; their tests pass
  unchanged):
  - `IgnoredTargets`: living targets the projectile flies through, like corpses.
  - `OnFinished(Reason, HitActor, Where)`: called once when the flight ends by a hit, a wall or the end of its lifetime,
    after the damage and after the projectile went back to the pool (so it can launch the next one). A new run's
    `ReleaseAll` doesn't call it. `EGSProjectileEnd` moved above `FGSProjectileLaunch` in `GSProjectile.h`.
- **`Combat/GSLuckyCoinSettings.h` (`UGSLuckyCoinSettings`) → `Data/DA_LuckyCoinSettings`**, set as `LuckyCoinSettings` on
  BP_GSGameMode (`AGSGameMode::GetLuckyCoinSettings()`): Damage 10, FlipInterval 1.5 s, Range 2,000 cm, BounceRange 800 cm,
  BaseBounces 3, PowerPerBounce 2, DamageBonusPerPower 0.1, TargetRefreshInterval 0.1 s, DamageEffect GE_Damage,
  ThrowOffset (30, 0, 40); CoinSpeed 2,500 cm/s, HomingTurnRate 1,440°/s, CoinLifetime 1 s, CoinRadius 12 cm, PoolPrewarm 6;
  look: the engine cylinder at (0.12, 0.12, 0.02) with the new `Materials/MI_LuckyCoin` (an instance of M_XPOrb, gold),
  spinning 1,440°/s, FlipSound `VR_click1_Cue` (editor content), RadialBurst ×0.15 on impact. `GetBounces(Power)` =
  BaseBounces + floor(power / PowerPerBounce).
- **`Combat/GSLuckyCoinComponent.*` (`UGSLuckyCoinComponent`, on `AGSCharacter`, `GetLuckyCoin()`)**: active while the new
  attribute **`LuckyCoinLevel`** (picks) is 1 or more; **`LuckyCoinPower`** gives +10% damage per point and a bounce per 2
  full points (both not replicated, `TODO(co-op)`).
  - **Target**: the nearest living enemy within 20 m of the throw point with a clear line (Razor Cards' rule). Exact
    schedule like the other weapons; no target, dead or a safe zone: nothing banked. Power doesn't change the interval.
  - **A flip**: a homing coin (`AGSProjectile`, `Damage.Source.LuckyCoin`) at the target. When it hits, the flip
    records the enemy and, while bounces are left, launches the next coin from the hit point at the nearest other living
    enemy within 8 m of the one just hit, with a clear line, that this flip hasn't hit (`FindBounceTarget`). Every coin of
    the flip flies through the enemies already hit, so no enemy is hit twice. The flip ends when the bounces run out,
    nobody is in reach, a coin misses (wall or lifetime), or the player can't act any more.
  - Every hit: GE_Damage from the player's ASC with its own crit roll; the damage is set at the flip. Its kills are the
    player's.
  - Test hooks: `GetFlips`, `GetFlipsDone`, `GetFlipsInAir`, `GetHitsDealt`, `GetLastFlipHits` (in order),
    `GetLastFlipDamage`, `GetBurstStartTime`, `GetBurstShots`, `FindTarget`, `FindBounceTarget`, `CanFlip`.
  - Log prefix `[coin]`: one line when the picks or power change ("Lucky Coin 3 pick(s), power 2 -> x1.20 damage (12.0
    per hit), 4 bounce(s) (up to 5 hits a flip), every 1.50 s").
- **Run stats:** `EGSDamageSource::LuckyCoin` ("Lucky Coin").
- **Upgrade:** `UGSUpgradeEffect_LuckyCoin` → `Abilities/GE_Upgrade_LuckyCoin`. `Data/Upgrades/DA_Upgrade_LuckyCoin`: Weapon,
  BaseValue 1, WeaponGivingPicks 1, DisplayScale 10, ValueText "+{Value}% Lucky Coin damage"; card texts "New weapon:
  flips a coin that bounces from enemy to enemy." and "Makes the Lucky Coin stronger and, in time, adds bounces.". Added
  to DA_UpgradePool (19 upgrades, five weapons).
- **Debug:** `gs.Upgrade.Grant LuckyCoin [N] [Rarity]`; `gs.Upgrade.List` adds LuckyCoinLevel / LuckyCoinPower and a line
  "Lucky Coin: 1 pick(s), power 0, x1.00 damage (10.0 per hit x Damage), 3 bounce(s) (up to 4 hits a flip), every 1.50 s,
  7 flip(s), 22 hit(s), 4 hit by the last flip, target GSEnemyCharacter_3".
- **Damage per second** (Damage 1, no crits; measured in the test): **6.7 against one enemy** (10 every 1.5 s; 30 in 3
  flips), **26.7 against five** standing 4 m apart in a row (four hit each flip; 120 in 3 flips). It needs a group within
  8 m of each other to bounce; at power 2 a flip hits all five (40 DPS at 12 per hit).
- **Tests:** new `Upgrades.LuckyCoin` (see the test table). Changed, because a fifth weapon made them untrue:
  - `Upgrades.Offers`: 19 upgrades, "the 18 other upgrades come up evenly".
  - `Upgrades.PickValues`: Lucky Coin's expectation and card lines; "all 19 upgrades checked".
  - `Upgrades.WeaponSlots`: its two-weapon pool copy also leaves Lucky Coin out.
  - `Checkpoint.WeaponPicksAndNewRun`: Lucky Coin's power after each rarity; owned before the new run, gone after it.
- **Decided here, to confirm:**
  - A bounce needs a clear line from the enemy just hit, like the first flip.
  - A coin hits the first living enemy it touches (like the other projectiles), which can be an enemy in front of its
    target; the chain goes on from that one.
  - A bounce's distance is measured from the enemy just hit; the next coin starts at the hit point.
  - The flip's damage is set when it is flipped; bounces use it too.
  - "Every 2 full points": power 3.5 gives 4 bounces (floor), as the prompt says.
- **PIE check** (town, god mode, round paused, editor throttling off; restored after): `gs.Upgrade.Grant LuckyCoin`,
  `gs.Spawn MeleeBandit 5`. In about 10 s: 7 flips, 22 hits, the last flip hit 4; two bandits died ("2 COMBO", "+$20",
  "+10 XP" twice) and the weapon slot showed the Lucky Coin icon.
- **Full suite:** 60 tests, all passing, in 161.6 s.

### Prompt 51 — Molotov
Every 5 s it throws a bottle at the nearest enemy; where it lands it leaves a patch of fire that burns for 4 s.
- **Throw:** the Dynamite's `AGSLobbedThrow` (0.6 s arc, no collision, over cover) at the nearest living enemy within
  15 m, no clear line needed. It lands at the target's feet where it stood when thrown. Exact schedule like the other
  weapons; nothing banked with no enemy in range, dead or in a safe zone (the throw came 0.03 s after the bandit walked
  into range in the test).
- **New: `Combat/GSFirePatch.*` (`AGSFirePatch`)**, an `AGSThrownActor` in the `UGSThrownSubsystem` pool (so a new run
  removes every patch): a flat disc of the engine cylinder scaled to the radius with the new `MI_MolotovFire` (orange,
  glowing), no collision.
  - It burns on an exact schedule of its own age: the first burn when it lands, then every 0.5 s while its age is below
    4 s, so 8 burns; then it goes back to the pool. It ages with the world tick, so it pauses with the game.
  - Each burn hits every living enemy whose center is within the radius of the patch center (flat) and no more than 2 m
    above or below, like Barbed Wire's "inside": GE_Damage from the player's ASC with its own crit roll, a hit result
    for the damage number and the new `Damage.Source.Molotov` tag. Players are never hit (the player stood in the fire
    with god mode off in the test).
  - A burn is skipped while the player is dead or in a safe zone (`UGSMolotovComponent::CanBurn`); the slot is used, not
    banked.
  - The damage and radius are set at the throw (`FGSFirePatchParams`).
- **`Combat/GSMolotovSettings.h` (`UGSMolotovSettings`) → `Data/DA_MolotovSettings`**, set as `MolotovSettings` on
  BP_GSGameMode (`AGSGameMode::GetMolotovSettings()`): ThrowInterval 5 s, Range 1,500 cm, TargetRefreshInterval 0.1 s,
  FlightTime 0.6 s, ArcHeight 300 cm, ThrowOffset (20, 0, 60); BurnDamage 4, BurnInterval 0.5 s, PatchDuration 4 s,
  PatchRadius 250 cm, MaxHeightDifference 200 cm, DamageBonusPerPower 0.1, RadiusBonusPerPower 0.05, DamageEffect GE_Damage;
  look: the bottle is the engine cylinder at (0.08, 0.08, 0.22) with `MI_MolotovBottle` (dark green), tumbling 540°/s;
  the patch is the engine cylinder, 2 cm thick, 2 cm above the floor, with `MI_MolotovFire`; ThrowSound `VR_click3_Cue`,
  LandSound `VR_negative_Cue` (editor content).
- **`Combat/GSMolotovComponent.*` (`UGSMolotovComponent`, on `AGSCharacter`, `GetMolotov()`)**: active while the new
  attribute **`MolotovLevel`** (picks) is 1 or more; **`MolotovPower`** gives +10% burn damage and +5% patch radius per
  point (both not replicated, `TODO(co-op)`). `IgnitePatch` lights a patch (a landing; the debug command). Test hooks:
  `GetThrows`, `GetPatchesLit`, `GetBurns`, `GetHitsDealt`, `GetActivePatches`, `GetLastLanding`, `GetLastTarget`,
  `GetBurstStartTime`, `GetBurstShots`, `FindTarget`, `CanThrow`, `CanBurn`. Log prefix `[molotov]`: one line when the
  picks or power change, one per patch lit ("patch 5 at …: radius 612, 0.16 per burn every 0.50 s for 4.0 s, 26
  enemies in it").
- **Run stats:** `EGSDamageSource::Molotov` ("Molotov").
- **Upgrade:** `UGSUpgradeEffect_Molotov` → `Abilities/GE_Upgrade_Molotov`. `Data/Upgrades/DA_Upgrade_Molotov`: Weapon,
  BaseValue 1, WeaponGivingPicks 1, DisplayScale 10, SecondaryDisplayScale 5, ValueText "+{Value}% Molotov burn damage,
  +{Value2}% patch size"; card texts "New weapon: throws a bottle that leaves a patch of fire on the ground." and "Makes
  the Molotov's fire stronger and its patch bigger.". Added to DA_UpgradePool (20 upgrades, six weapons).
- **Debug:** `gs.Upgrade.Grant Molotov [N] [Rarity]`; **`gs.Molotov.Patches [Count=4]`** (new; lights patches 4 m around
  the player at the current power, for the frame-time check); `gs.Upgrade.List` adds MolotovLevel / MolotovPower and a
  line "Molotov: … patch radius …, every 5.00 s, N thrown, N patch(es) lit, N burning now, N burn(s), N hit(s)".
- **Damage per second** (Damage 1, no crits; measured in the test): at power 0 each enemy that stays in the patch takes
  32 per patch (8 burns of 4), so **6.4 against one enemy** (8 while it burns) and **32 against five** in the patch. At
  power 3 the test measured 41.6 per patch: 8.3 against one, 41.6 against five.
- **Frame time, 4 patches and 30 enemies** (PIE, town, god mode, round paused, editor throttling off, 120 fps cap): 30
  melee bandits around the player, Molotov at power 29 (10 Legendary picks: a 6.1 m patch, so every patch covers the
  crowd) with the player's Damage at 0.01 so nobody died, `gs.Molotov.Patches 4` (plus the Molotov's own patch every 5 s:
  4–5 patches burning, 25–30 enemies in each), `gs.Perf 3`, twice; then a new run (`gs.Run.Seed`) with the same 30
  bandits and no Molotov:

  | | Frame avg | p95 | Max | Game avg | Render avg | GPU avg |
  |---|---|---|---|---|---|---|
  | 4–5 patches, 30 enemies (1st) | 8.90 ms (112 fps) | 8.33 | 107.44 | 5.62 | 3.02 | 4.34 |
  | 4–5 patches, 30 enemies (2nd) | 8.39 ms (119 fps) | 8.33 | 26.65 | 4.91 | 2.99 | 4.38 |
  | No Molotov, same 30 (control) | 8.38 ms (119 fps) | 8.33 | 25.76 | 4.73 | 2.93 | 4.43 |

  About 0.2–0.9 ms more game thread on average (every patch damages up to 30 enemies every 0.5 s: about 240 damage specs
  and damage numbers a second with 4 patches). The first sample's 107 ms spike didn't repeat (the first damage numbers
  and patches of that size).
- **Tests:** new `Upgrades.Molotov` (see the test table). Changed, because a sixth weapon made them untrue:
  - `Upgrades.Offers`: 20 upgrades, "the 19 other upgrades come up evenly".
  - `Upgrades.PickValues`: Molotov's expectation and card lines; "all 20 upgrades checked".
  - `Upgrades.WeaponSlots`: its two-weapon pool copy also leaves Molotov out.
  - `Checkpoint.WeaponPicksAndNewRun`: Molotov's power after each rarity; owned before the new run, gone after it.
  - First run of the new test: four checks missed by 0.01–0.03, which is float rounding on 100,000 HP test bandits
    (eight burns of 4.4 / 5.2); their tolerance is 0.1 (0.5 for the sum of five). The burns themselves were right.
- **Decided here, to confirm:**
  - The first burn is when the bottle lands, then every 0.5 s: 8 burns in 4 s.
  - "Standing in the patch" = the enemy's center within the radius, flat, and within 2 m up or down (like Barbed Wire).
  - A burning patch skips its burns while the player is dead or in a safe zone (the weapon doesn't act then); a bottle
    already in the air still lands and lights its patch.
  - Damage and radius are set when the bottle is thrown.
  - Added `gs.Molotov.Patches` to measure the 4-patch frame time.
- **PIE check:** the frame-time run above. The patches showed as flat orange discs under the crowd, a damage number on
  every bandit each burn; the `[molotov]` lines showed a patch every 5.0 s with all 30 enemies in it.
- **Full suite:** 61 tests, all passing, in 173.7 s.

### Prompt 52 — Tomahawk
Every 3 s it throws a tomahawk at the nearest enemy; it cuts through every enemy on its line, out and back.
- **New: `Combat/GSTomahawk.*` (`AGSTomahawk`)**, an `AGSThrownActor` in the `UGSThrownSubsystem` pool (a new run removes
  the tomahawks in the air):
  - **Out:** it flies level (horizontally, at the throw height) toward where its target was, at `Speed` 20 m/s for
    `Distance` 18 m, sweeping a 30 cm sphere against world geometry and pawns. Every living enemy it touches is hit once
    on the way out. The first wall (world geometry) turns it back on the spot.
  - **Back:** it homes on the player's current position, sweeping pawns only, so it flies through walls and always comes
    home; every living enemy it touches is hit once on the way back. It is caught within 1 m of the player (and gone after
    `MaxFlightTime` 4 s whatever happens).
  - Every hit: GE_Damage from the player's ASC with its own crit roll, a hit result for its damage number, the new
    `Damage.Source.Tomahawk` tag and the hit effect. Players are never hit. It ticks with the world, so it pauses with the
    game.
- **`Combat/GSTomahawkSettings.h` (`UGSTomahawkSettings`) → `Data/DA_TomahawkSettings`**, set as `TomahawkSettings` on
  BP_GSGameMode (`AGSGameMode::GetTomahawkSettings()`): Damage 12, ThrowInterval 3 s, Range 1,800 cm,
  TargetRefreshInterval 0.1 s, BaseTomahawks 1, PowerPerTomahawk 3, DamageBonusPerPower 0.1, DamageEffect GE_Damage,
  ThrowOffset (30, 0, 40); Distance 1,800 cm, Speed 2,000 cm/s, SweepRadius 30 cm, CatchDistance 100 cm, MaxFlightTime
  4 s; look: the engine cone at (0.3, 0.05, 0.3) with the new `Materials/MI_Tomahawk` (an instance of M_XPOrb, grey),
  spinning end over end 900°/s, ThrowSound `VR_click3_Cue` (editor content), RadialBurst ×0.1 on every hit.
  `GetTomahawks(Power)` = BaseTomahawks + floor(power / PowerPerTomahawk).
- **`Combat/GSTomahawkComponent.*` (`UGSTomahawkComponent`, on `AGSCharacter`, `GetTomahawk()`)**: active while the new
  attribute **`TomahawkLevel`** (picks) is 1 or more; **`TomahawkPower`** gives +10% damage per point and a tomahawk per 3
  full points (both not replicated, `TODO(co-op)`).
  - **Targets**: living enemies within 18 m of the throw point with a clear line, nearest first (`FindTargets`). Each
    tomahawk of a throw goes at the next one; with fewer targets than tomahawks they go round the targets again.
  - Exact schedule like the other weapons; no target, dead or a safe zone: nothing banked. Power doesn't change the
    interval. The damage is set at the throw.
  - Test hooks: `GetThrows`, `GetTomahawksThrown`, `GetHitsDealt`, `GetLastTargets`, `GetActiveTomahawks`,
    `GetBurstStartTime`, `GetBurstShots`, `FindTargets`, `CanThrow`. Log prefix `[tomahawk]`: one line when the picks or
    power change ("Tomahawk 3 pick(s), power 3 -> x1.30 damage (15.6 per hit), 2 tomahawk(s) a throw, every 3.00 s").
- **Run stats:** `EGSDamageSource::Tomahawk` ("Tomahawk").
- **Upgrade:** `UGSUpgradeEffect_Tomahawk` → `Abilities/GE_Upgrade_Tomahawk`. `Data/Upgrades/DA_Upgrade_Tomahawk`: Weapon,
  BaseValue 1, WeaponGivingPicks 1, DisplayScale 10, ValueText "+{Value}% Tomahawk damage"; card texts "New weapon: throws
  a tomahawk that cuts through enemies and comes back." and "Makes the Tomahawk stronger and, in time, adds tomahawks.".
  Added to DA_UpgradePool (21 upgrades, all seven weapons).
- **Debug:** `gs.Upgrade.Grant Tomahawk [N] [Rarity]`; `gs.Upgrade.List` adds TomahawkLevel / TomahawkPower and a line
  "Tomahawk: 1 pick(s), power 0, x1.00 damage (12.0 per hit x Damage), 1 tomahawk(s) a throw, every 3.00 s, 4 throw(s), 4
  tomahawk(s) thrown, 1 in the air, 7 hit(s)".
- **Damage per second** (Damage 1, no crits; measured in the test): **8 against one enemy** (12 out + 12 back every 3 s;
  48 in 2 throws), **40 against a line of five** 3 m apart (240 in 2 throws). Off the line it does nothing: a crowd
  around the player is hit only where the tomahawk's line crosses it.
- **Unity-build fix:** the Dynamite and Molotov components (and this one) each had an anonymous-namespace constant named
  `MaxThrowsPerFrame`; with the new files the unity build put them in one translation unit, so they are now
  `MaxDynamiteThrowsPerFrame`, `MaxMolotovThrowsPerFrame` and `MaxTomahawkThrowsPerFrame` (no behaviour change).
- **Tests:** new `Upgrades.Tomahawk` (see the test table). Changed, because a seventh weapon made them untrue:
  - `Upgrades.Offers`: 21 upgrades, "the 20 other upgrades come up evenly".
  - `Upgrades.PickValues`: Tomahawk's expectation and card lines; "all 21 upgrades checked".
  - `Upgrades.WeaponSlots`: its two-weapon pool copy also leaves Tomahawk out. Its "later offers" share check (Prompt 49)
    failed with seven weapons: 37.0% weapon-free against 25.1% expected. The expected share assumed no weapons owned, but
    an offer of three weapons makes the "first non-weapon card" pick a weapon, and with three owned only those three are
    offered. The expected share is now worked out per offer from the weapons that can be offered at that moment (36.0%
    expected, 37.0% measured). The ±10-point tolerance is unchanged.
  - `Checkpoint.WeaponPicksAndNewRun`: Tomahawk's power after each rarity; owned before the new run, gone after it.
- **Decided here, to confirm:**
  - The tomahawk flies level at the throw height (the target's height is ignored), so it doesn't dive into the ground at
    a target standing lower or rise over one standing higher.
  - On the way back it flies through walls and homes on where the player is now, so it always comes home.
  - With fewer targets than tomahawks, the extra ones go at the same targets again.
  - "An enemy is hit at most once on the way out and once on the way back" is per tomahawk: two tomahawks on the same line
    hit an enemy four times.
  - The damage is set at the throw.
- **PIE check** (town, god mode, round paused, editor throttling off; restored after): `gs.Upgrade.Grant Tomahawk`,
  `gs.Spawn MeleeBandit 5`. In about 10 s: 4 throws, 7 hits, a "12" damage number on a bandit; the weapon slot showed the
  Tomahawk icon.
- **Full suite:** 62 tests, all passing, in 181.9 s.

### Prompt 52b — Fix: Dynamite and Molotov lead their target
Between 52 and 53. Both lobbed weapons used to land where the target stood at the throw, so a running bandit was out of the
blast or the patch by the time it came down. They now aim where it will be.
- **The aim** (`AGSLobbedThrow::AimAt(Target, FlightTime, LeadFactor)` → `FGSLobAim { Landing, BodyCenter, bLed }`, shared by
  both): the target's position plus its flat velocity (Z dropped) × the flight time left × `LeadFactor`, then a WorldStatic
  trace down from body height to the ground under that point. The landing is that ground point; `BodyCenter` is the body
  over it (half the capsule up), which is where Dynamite's blast is centred. With `LeadFactor` 0, a target standing still
  or no ground there (off the map) it returns exactly the old point: the target's feet where it stands.
  - "Flight time left": the flight time minus the part a late throw has already flown (at most a frame).
  - Dynamite's blast is still centred at body height over the landing (Powder Keg measures the same way); the Molotov's
    patch is centred on the landing. Nothing else changed: target choice (Dynamite's neighbour count still uses current
    positions), flight time, schedule, damage, radius.
- **`LeadFactor`** (new, default 1.0; 0 = the old landing point) on `UGSDynamiteSettings` ("Stick") and
  `UGSMolotovSettings` ("Throwing"). The assets use the class default.
- **Counters and logs:**
  - Dynamite: `WasLastThrowLed`, `GetTargetHits` / `DidLastBlastHitTarget` (blasts that caught the enemy the stick was
    thrown at; `Explode` takes the target as an optional last argument).
  - Molotov: `WasLastThrowLed`, `GetFirstBurnTargetHits` / `DidLastPatchHitTarget` (patches whose first burn caught the
    target; checked before that burn, in case it kills it; `IgnitePatch` takes the target as an optional last argument).
  - The throw lines are now `Log` (were `Verbose`) and add the target's speed and the lead: "[dynamite] stick 44 at
    GSEnemyCharacter_0 (2 neighbour(s), moving 452 cm/s), 0.4 damage in 300 cm, 0.000 s late, led 271 cm ahead". The
    blast and patch lines end with "target hit" / "target missed" / "target in it".
  - `gs.Upgrade.List`: "lead x1.00" and "(N caught their target)" on the Dynamite and Molotov lines.
- **Test hooks:** `AGSGameMode::SetDynamiteSettingsOverride`, `SetLuckyCoinSettingsOverride`, `SetMolotovSettingsOverride`
  and `SetTomahawkSettingsOverride` (like `SetCombatSettingsOverride`); the `Get…Settings()` getters return the override when
  one is set.
- **Tests** (see the test table):
  - `Upgrades.Dynamite`: `AimAt` on its own (800 cm/s × 0.6 s = 480 cm ahead, flat, on the ground; LeadFactor 0.5 = 240 cm;
    0 = the old point; vertical speed only = no lead; running off the edge of the town's ground = where it stands now); a
    standing target at LeadFactor 1 lands exactly where LeadFactor 0 does and the blast is as before; a bandit running
    straight down the lane at a steady 800 cm/s is inside the blast with LeadFactor 1 (27 cm from its centre) and outside
    with 0 (453 cm).
  - `Upgrades.Molotov`: a standing target's first burn catches it; the same runner is in the patch at its first burn with
    LeadFactor 1 (27 cm from the centre) and outside it with 0 (453 cm).
  - The existing checks are unchanged.
- **PIE check** (town, god mode, round paused, editor throttling off; restored after): Dynamite and Molotov at power 0,
  the player's Damage at 0.01 (nobody dies, nobody levels up), 3 melee bandits. The player teleported (`BugItGo`) back and
  forth between two spots 50 m apart on the ring road every 5–7 s. That kept the bandits running at the player when they
  came into range (Dynamite 20 m, Molotov 15 m). `LeadFactor` was set on the two assets in memory, 0 then 1, and set back to
  1 afterwards. Counted from the throw and blast / patch log lines, the first 10 throws at a bandit moving 300 cm/s or more:

  | | LeadFactor 0 | LeadFactor 1 |
  |---|---|---|
  | Dynamite: blasts that caught their target | 7 of 10 | 9 of 10 |
  | Molotov: first burns that caught their target | 0 of 10 | 10 of 10 |

  - Dynamite's 3 m blast (3D, from body height) still catches a melee bandit at LeadFactor 0 most of the time: at 452–556
    cm/s it covers 2.7–3.3 m in the 0.6 s flight. All three misses were the bandit running at 530 cm/s, and the 452 cm/s
    one was always caught. The one miss at LeadFactor 1 was the 556 cm/s bandit (likely turning or stopping at the
    player after the throw).
  - The Molotov's 2.5 m patch (flat) missed every running bandit without the lead and caught every one with it.
  - Throws at bandits that had already reached the player (standing): all hit with either setting (29 Dynamite, 21 Molotov).
- **Faster weapon tests.** Each of the four tests now runs on a copy of its settings asset with shorter times, set as the
  GameMode override (`MakeWeaponSettingsCopy`). The asset's own values are still checked first. Every fixed wait shrinks by
  the same factor, so it still covers the same number of intervals ("no throws in 2.25 intervals" was "in 9 s"). The DPS info
  lines are worked out at the asset's intervals. No check was removed or loosened.

  | Test | Test copy | Before | After |
  |---|---|---|---|
  | `Upgrades.Dynamite` | a throw every 1 s (4 s) | 22.7 s | 7.2 s (lead checks included) |
  | `Upgrades.LuckyCoin` | a flip every 1.25 s (1.5 s; a five-enemy flip takes 0.9–1.1 s and needs a gap before the next) | 7.0 s | 6.0 s |
  | `Upgrades.Molotov` | a throw every 2.75 s (5 s), a burn every 0.25 s (0.5 s) for 2 s (4 s): still 8 burns a patch | 12.1 s | 8.8 s (lead checks included) |
  | `Upgrades.Tomahawk` | a throw every 2.25 s (3 s; out and back takes about 1.8 s) | 8.0 s | 6.3 s |

  The four together went from 49.9 s to 28.7 s (run on their own), and the full suite from 181.9 s to 160.1 s.
- **How `Upgrades.WeaponSlots` works out its expected share** of later offers with no weapon card (changed in Prompts 49
  and 52). Checked: it doesn't call the offer roll it tests, so nothing needed changing.
  - From the pool's contents: it counts the pool's non-weapon upgrades (Legendary abilities left out) and lists its weapons.
  - For each of the 200 offers, it counts the weapons that can be offered at that moment, using the pool's weapon-slot
    rule `CanOfferWeapon` with the owned picks.
  - It takes the chance that three cards drawn without repeats from those upgrades are all non-weapons:
    ∏ (N − k) / (N + W − k) for k = 0..2. It averages that over the 200 offers.
  - Only then does it roll each offer (`QueueUpgradeOfferForDebug`) and count the ones with no weapon card. The roll's
    result never feeds the expected share.
  - The formula counts upgrades, so it assumes equal `AppearanceWeight` (all 1 today). A pool with uneven weights would
    need weights in the formula.
- **CLAUDE.md:** a new convention: file-local constants and helper functions (anonymous namespace, `static`) get names
  unique to their file, because the unity build compiles several files as one (it broke the build in Prompt 52). The
  test-run note now says 160 s.
- **docs/PROGRESS.md repaired:** the Prompt 52 entry had been written into the middle of the intro sentence at the top of
  the file. It was moved here after Prompt 51, and the intro sentence was restored. Prompt 51's last line ran into the
  separator ("173.7 s.---"); fixed. Nothing else changed: the text was compared character by character apart from the
  line breaks.
- **Decided here, to confirm:**
  - The lead uses the flight time left (a late throw has already flown part of it), not the full flight time.
  - Dynamite's blast stays centred at body height over the new landing point, as before over the old one. "Centred on the
    landing point" is read as "over it", so the 3D radius measures the same way.
  - The ground trace is world geometry only (WorldStatic), from body height down 5 m past the feet. A point ahead over a
    crate lands on the crate; one with nothing under it falls back to the old point.

### Prompt 53 — Weapons checkpoint
All seven weapons together: the weapon-slot rules with the full pool, the offer rates, every weapon's damage per second,
and two full loops in PIE. **The weapons block (Prompts 49–53) is complete.**
- **New test `Checkpoint.SevenWeapons`** (see the test table), on the real DA_UpgradePool:
  - **Pool contents:** 21 upgrades, each once and in its category. Stat Boosts: Damage, Fire Rate, Reload Speed, Move Speed,
    Magnet, Bigger Mags, Loaded Dice. Abilities: Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech, Powder
    Keg, and Second Wind (the only Legendary ability). Weapons: Floating Gun, Razor Cards, Barbed Wire, Dynamite, Lucky
    Coin, Molotov, Tomahawk. Every DA_Upgrade_* asset in the project is in the pool. MaxWeapons 3, three HUD slots.
  - **The roll, for each of the 35 sets of three owned weapons** (200 offers each, every other one a first offer with its
    weapon card; 7,000 offers): none of the other four weapons is ever rolled, and each owned one still is.
  - **8 real runs** (seeds 5310–5317, 40 offers each), taking a weapon card whenever there is one. Each run's three
    rerolls are kept for after the slots are full. Every run filled its three slots and never held more. In the 293
    offers and 24 rerolls after that, no unowned weapon came up. Weapons picked, in order: Barbed Wire / Lucky Coin /
    Dynamite; Molotov / Razor Cards / Floating Gun; Barbed Wire / Tomahawk / Molotov; Floating Gun / Molotov / Razor Cards;
    Razor Cards / Barbed Wire / Dynamite; Razor Cards / Lucky Coin / Dynamite; Dynamite / Molotov / Barbed Wire; Razor
    Cards / Tomahawk / Molotov.
  - **First offers:** 48 new runs (seeds 5400–5447), each first offer rerolled 3 times: all 192 had a weapon card. Each of
    the seven weapons came up: Molotov 49, Floating Gun 48, Dynamite 47, Tomahawk 42, Razor Cards 42, Lucky Coin 41,
    Barbed Wire 41 cards.
  - It takes 0.3 s.
- **Simulator with owned upgrades:** new `UGSDebugLibrary::SimulateUpgradeOffersOwning(Count, Seed, OwnedUpgrades)`
  (`SimulateUpgradeOffers` calls it with none; `FGSUpgradeOfferSimulation::Owned` lists them). The MCP tool
  `simulate_upgrade_offers(count, seed, owned)` takes a comma-separated `owned` list, each counted as one pick.
- **Weapon offers** (`simulate_upgrade_offers(10000, 1)`; later offers, not the first one with its guaranteed weapon card):

  | Weapon | Nothing owned (slots free): offers with it | Floating Gun, Dynamite and Molotov owned (slots full) |
  |---|---|---|
  | Floating Gun | 14.9% | 17.8% |
  | Razor Cards | 15.5% | 0 |
  | Barbed Wire | 14.9% | 0 |
  | Dynamite | 15.0% | 18.2% |
  | Lucky Coin | 14.5% | 0 |
  | Molotov | 14.2% | 18.7% |
  | Tomahawk | 14.9% | 0 |
  | Any weapon card | 74.2% of offers (34.6% of cards) | 48.1% of offers (18.2% of cards) |

  - With the slots free each weapon is on about 5% of cards. Once they are full the three owned weapons share the Weapon
    category's AppearanceWeight between them, so each comes up a little more often than before (about 6% of cards).
  - The share of offers with a weapon drops from 74% to 48%; Stat Boosts go from 35% of cards to 43% and Abilities from
    30% to 38%.
  - No short offers. The weapon cards' rarity split stays at 79 / 16 / 4.5 / 0.6% either way.
- **Damage per second** (Damage 1, no crits; from the settings, per weapon rules; the power-0 and power-3 numbers match
  what the weapon tests measured):

  | Weapon | Power 0: one enemy | Power 0: five | Power 5: one enemy | Power 5: five |
  |---|---|---|---|---|
  | Floating Gun, one gun | 12 | 12 | 27 | 27 |
  | Floating Gun, two guns | 24 | 24 | 54 | 54 |
  | Razor Cards | 12 | 12 | 27 | 27 |
  | Barbed Wire | 10 | 50 | 15 | 75 |
  | Dynamite | 10 | 50 | 15 | 75 |
  | Lucky Coin | 6.7 | 26.7 | 10 | 50 |
  | Molotov | 6.4 | 32 | 9.6 | 48 |
  | Tomahawk | 8 | 40 | 24 | 120 |

  - "Five" = five enemies close together, as in each weapon's test: within 1.2 m of each other (inside Barbed Wire's
    ring, Dynamite's blast and the Molotov's patch). Lucky Coin needs them within 8 m of each other for its bounces.
    Tomahawk needs them on its line (a row 3 m apart). A clump only partly on the line takes less.
  - Power 5: +50% damage for every weapon. Floating Gun and Razor Cards also get +50% fire rate (27 = 8 × 1.5 × 1.5 × 1.5
    and 6 × 1.5 × 2 × 1.5). Barbed Wire's radius is 4.375 m, Dynamite's blast 3.75 m and the Molotov's patch 3.125 m. Lucky
    Coin bounces 5 times (six hits a flip, so all five are hit). Tomahawk throws 2 tomahawks; with one enemy both go at it
    (4 hits a throw).
  - A Floating Gun at power 5 always has both guns (power 5 needs at least three picks, and two picks give the second
    gun); the one-gun row is per gun.
  - Single-target weapons (Floating Gun, Razor Cards) don't gain from a group. Area weapons (Barbed Wire, Dynamite,
    Molotov, Lucky Coin, Tomahawk) do five times as much against five.

#### Weapons checkpoint — two full loops in PIE
Hub → run → death → hub, twice. The seeds were set in the hub (`gs.Run.Seed 5301` / `5302`) and each run started with
`gs.Market.Return`. `gs.Debug.AutoPickUpgrades 1` took every offer. Editor throttling was off, and the real profile slot
was used.
- **How it was played**, as in Prompt 48:
  - Cleared rounds: god mode on, weapons acting on their own, and one aimed rifle tap per script pass. Every second pass
    sent `gs.KillAll` once the whole wave had spawned.
  - The death round: god mode off, standing still.
  - "Combat" times are spawn time plus command delay. `gs.KillAll` damage counts as "other". Health stayed full, so the
    orbs healed nothing. The rifle's numbers are small (one tap a pass).

**Loop 1 (seed 5301): died in round 5, 1:45 run time**

| Round | Wave | Combat | Damage dealt | Level after | Offer → pick |
|---|---|---|---|---|---|
| 1 | 4 | 37.3 s | rifle 40, KillAll 200 | 1 | — |
| 2 | 6 | 7.6 s | KillAll 380 | 2 | Lucky Coin / Floating Shield / Molotov (all Common) → **Lucky Coin** |
| 3 | 8 | 13.9 s | Lucky Coin 222, KillAll 318 | 2 | — |
| 4 | 10 | 8.6 s | Lucky Coin 170, KillAll 552 | 3 | Bigger Mags / Damage / Lucky Coin (all Common) → **Lucky Coin** (power 1) |
| 5 | 13 | died after 6.7 s (113 damage) | Lucky Coin 99 | 3 | — |

Totals: 4 rounds cleared, level 3, 28 kills, best combo 10, $583 earned. Damage: Lucky Coin 491, rifle 40, `gs.KillAll`
1,449 (1,980 in total). Health orbs: 4 dropped, all collected. One weapon (Lucky Coin) in two offers.

**Loop 2 (seed 5302): died in round 10, 3:25 run time**

| Round | Wave | Combat | Damage dealt | Level after | Offer → pick |
|---|---|---|---|---|---|
| 1 | 4 | 20.0 s | rifle 40, KillAll 200 | 1 | — |
| 2 | 6 | 14.2 s | rifle 20, KillAll 360 | 2 | Extra Jump / Dynamite / Bigger Mags → **Dynamite** |
| 3 | 8 | 12.9 s | Dynamite 184, KillAll 356 | 2 | — |
| 4 | 10 | 13.4 s | Dynamite 470, KillAll 252 | 3 | Barbed Wire / Lucky Coin / Reload Speed → **Barbed Wire** |
| 5 | 13 | 13.9 s | Barbed Wire 377, Dynamite 419, KillAll 212 | 4 | Dash Charge / Molotov / Floating Gun → **Molotov** (slots full) |
| 6 | 14 | 14.5 s | rifle 20, Barbed Wire 282, Dynamite 378, Molotov 129, KillAll 331 | 5 | Fire Rate / Loaded Dice / Bigger Mags (Legendary) → **Bigger Mags, Legendary** |
| 7 | 15 | 17.1 s | Barbed Wire 371, Dynamite 359, Molotov 97, KillAll 477 | 6 | Reload Speed (Rare) / Fire Rate / Damage → **Reload Speed, Rare** |
| 8 | 17 | 13.9 s | Barbed Wire 371, Dynamite 374, Molotov 174, KillAll 665 | 6 | — |
| 9 | 18 | 13.8 s | Barbed Wire 455, Dynamite 428, Molotov 184, KillAll 709 | 7 | Magnet / Floating Shield / Dynamite → **Dynamite** (power 1) |
| 10 | 19 | died after 5.1 s (158 damage) | Barbed Wire 10, Dynamite 44, Molotov 4 | 7 | — |

Totals: 9 rounds cleared, level 7, 105 kills, best combo 16, $2,238 earned (balance $12,846). Damage: Dynamite 2,656,
Barbed Wire 1,867, Molotov 587, rifle 80, `gs.KillAll` 3,561 (8,751 in total). Health orbs: 17 dropped, all collected,
0 healed. The summary showed the same numbers, "Return to Market" (a Slate click) opened the hub both times, and the cash
was kept.

- **Weapons offered:** loop 1 Lucky Coin ×2 and Molotov; loop 2 Dynamite ×2, Barbed Wire, Lucky Coin, Molotov and
  Floating Gun. Not offered in either loop: Razor Cards, Tomahawk. Once loop 2's three slots were full (after round 5),
  its three later offers had only one weapon card: its own Dynamite.
- **Frame time with all three weapon slots active and 30 enemies:** a third run (seed 5302 again) with loop 2's weapons
  at its final picks (Dynamite ×2, Barbed Wire, Molotov), god mode, the round paused. `gs.Spawn MeleeBandit 30` gave 34
  alive with round 1's 4, all within 4.2 m of the player. The player's Damage was set to 0.01, so nobody died and every
  hit still ran. Then `gs.Perf 5` twice. The control was a new run (`gs.Run.Seed 5399`) with no weapons and the same 30
  spawned bandits (the restart removed the wave's 4). 120 fps cap:

  | | Enemies | Frame avg | p95 | Max | Game avg | Render avg | GPU avg |
  |---|---|---|---|---|---|---|---|
  | Three weapons (1st) | 34 | 8.59 ms (116 fps) | 9.79 | 28.88 | 8.27 | 4.73 | 4.15 |
  | Three weapons (2nd) | 34 | 8.58 ms (117 fps) | 9.57 | 28.72 | 8.23 | 4.63 | 4.16 |
  | No weapons (control) | 30 | 8.42 ms (119 fps) | 8.33 | 31.30 | 5.30 | 3.10 | 3.87 |

  The three weapons cost about 3 ms of game thread and 1.5 ms of render with a crowd in all of them (a ring tick, a
  blast and a patch hitting 30+ enemies, each with a damage number), and the frame stays at about 116 fps.
- **Observations** (suggestions only, nothing changed):
  - **Area weapons carry a crowd.** In loop 2 Dynamite and Barbed Wire did 56% of all damage (86% of what wasn't
    `gs.KillAll`) from round 5 on, at power 0–1. Against a group they are the strongest weapons at power 0 (50 DPS each),
    where Floating Gun and Razor Cards stay at 12 / 24.
  - **Molotov did least** of the three (587), as its table numbers predict (32 per patch every 5 s on a crowd).
  - **Lucky Coin alone** (loop 1) did 491 over three rounds: one weapon at power 1 doesn't clear rounds.
  - **The Tomahawk is the strongest at power 5** against a line (120), but only against enemies on its line.
  - **Weapon cards are common:** 6 of the 8 offers in the two loops had at least one (the simulator gives 74% with free
    slots and 48% once they are full).
  - Fast clear was missed in round 1 of both loops (37 s and 20 s against 14 s), as in Prompt 48.
- **Full suite:** 63 tests, all passing, in 160.4 s.

