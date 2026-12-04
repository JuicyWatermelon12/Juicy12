# BanditBaller — Progress archive

Everything docs/PROGRESS.md held up to Prompt 76, unchanged and in the order it was written, split by block (Prompt 67c).
docs/PROGRESS.md keeps the current state and the last three prompts' entries; when a prompt adds its entry there, the
oldest of the three moves to the end of the newest archive part below. Search these files (grep) rather than reading
them whole.

| File | What it holds |
|---|---|
| `docs/progress/archive.md` (this file) | the old file's header, **The game** as it read after Prompt 76, and the **step table** (every prompt, its commit) |
| `docs/progress/archive-m0-m2.md` | M0, M1, the early design changes, M2 (Prompts 1–28), the faster-tests workflow update |
| `docs/progress/archive-m2b-m2c.md` | the M2b design update and M2b (29–39), the M2c design update and M2c (40–48), the last four weapons (49–53) |
| `docs/progress/archive-m2d-1.md` | the M2d design update and M2d Prompts 54–61j |
| `docs/progress/archive-m2d-2.md` | M2d Prompts 62–74 (and every entry that later moves out of PROGRESS.md) |
| `docs/progress/archive-status-76.md` | Known issues, Next up (with its history), Decided (user) and "Later — thousands of enemies" as they stood after Prompt 76 |

The reference tables that were in the old file are in `docs/reference/` (commands, GAS, tests, tuning, environment
gotchas, co-op), unchanged and kept current.

**The step table** (below, under **The game**) is still kept: each prompt adds its row there.

---

# BanditBaller — Progress

Read this at the start of every session. After finishing a prompt, add a short entry at the end of the current
milestone section (what was built, new assets/commands, known issues) and update **Next up**.

## The game

Third-person roguelike shooter built around gambling, **the House** (UE 5.8, C++ + GAS; since Prompt 66e, see **Design
update — the House and the Strip**; before it cops and robbers, before that "bandits in a bandit town"): "The House always
wins". The player is the robber, out to get all the cash, and the enemies are the House's casino security. Gambling
events in the run (planned: slot machines, blackjack, bookies, a poker hand, the roulette plaza) are the highlight; they
pay mostly in items, and the hub's gambling is where money is made. **Single-player first**;
2–4 player listen-server co-op is planned for **M6** (see **Later — co-op (M6)**).
- **Hub:** the game starts in the safe **Market District** hub, the black market and casino (shop + casino), its own
  map. A "Start Run" portal takes the player to the run map (`OpenLevel`): since Prompt 67 the Strip, `L_Strip_Graybox`
  (a neon casino strip at night, 400 × 400 m with a 100 m ceiling, four quarters named after the card suits, a roulette
  plaza in the middle, 52 event spots; it replaces the planned 500 × 500 m city). The 300 × 300 m town `L_Town_Graybox`
  stays as the automation tests' map.
- **Run:** a 3 s countdown, then rounds that roll over into each other (since Prompt 59): the next round's cops start
  arriving when only 3 of the current round are left, in a steady stream, and each round's clear pays a small pop-up
  bonus while play goes on; after every 10th round a 10 s breather. Harder rounds, until the player dies. Cops drop cash
  and XP as pickups, collected during the run. Cash and XP per enemy are flat (the same every round); income grows
  through more enemies and faster kills.
- **Enemies:** eight casino-security types (cops until Prompt 66e) that unlock round by round (Beat Cop and Patrol Officer built, `BeatCop` /
  `PatrolOfficer` in code since Prompt 57; Rusher, Shield, Grenadier, Heavy, Sniper and Drone in M2d). Dodgeable
  projectile shots, at most 40% ranged per generated wave, up to 100 alive.
- **Top priority (user, Prompt 61f): 3,000 enemies on screen at once.** The crowd test (Prompt 61f) ran 3,000 light
  cops at 112–122 fps on this PC. Since Prompt 61g they can be fought (every weapon, kills, drops in piles). They aren't
  in the game yet: they don't come from rounds or waves (61h).
- **On-screen names** (Prompt 66e): Beat Cop = **Bouncer**, Rusher = **Runner**, Patrol Officer = **Armed Guard**, light cops =
  guards; code names are unchanged (table in CLAUDE.md). Entries from 66e on use the on-screen names.
- **Old enemy names:** entries before Prompt 57 use the old code names. MeleeBandit = Beat Cop (`BeatCop`),
  RangedBandit = Patrol Officer (`PatrolOfficer`), BanditCarbine = `PatrolCarbine`, and "bandit(s)" = cop(s).
- **Look:** low poly with high-quality shaders and lighting (reference: RevenBlade); placeholders made in Blender
  until the art pass (M5).
- **After death:** a run summary, then back to the hub to spend or gamble the cash.
- **Playthrough progression:** cash, owned items and the gear loadout (saved profile). Everything owned is active or
  usable from the start of the next run, depending on the item type (M3):
  - Usable items (consumables) can be bought again to restock and are used up when used in a run.
  - Gear is bought once and goes into a loadout slot in the hub (swapping out what was there). The loadout applies
    at the start of the next run.
  - Other types (abilities, powerups) are decided in M3.
  - The shop is a static, fixed catalogue (never random). Casino prizes are owned items too; bets risk cash only.
- **Prestige** (later milestone): an optional reset that wipes cash and everything bought or won, in exchange for
  bonuses for the next playthrough based on the total cash earned. Only prestige rewards survive it.
- **Per-run progression** (reset on death): XP, level, and level-up upgrades. Since M2c levels are endless: no
  level cap, and the XP needed per level grows by a fixed amount.
  - Each level-up adds 2 MaxHealth, heals 10% of MaxHealth (since Prompt 72; a full heal before) and offers 3 random
    upgrade cards.
  - Upgrades are Stat Boosts, Abilities (with Legendary abilities as a sub-group) or Weapons (automatic attacks; at
    most 3 per run). Each card rolls its own rarity (Common, Rare, Epic, Legendary), and a higher rarity gives a
    bigger pick. Nothing has a pick cap.
  - The upgrade pool grew from 4 to 15 in **M2b** (see **Design update — M2b upgrades**). **M2c** reworks it; see
    **Design update — upgrade rework (M2c)**.
  - The player must take one (no skip) but can reroll the choices a limited number of times per run (3 to start).
  - The game pauses while the player chooses.

The design changed after M2 Prompt 10; see **Design change — permanent cash, hub market, level-up upgrades**. The
scope then changed to single-player first; see **Scope change — single-player first**. Five more decisions came
before M3; see **Design update — decisions before M3**. The market, prestige and economy were settled after that;
see **Design update — market, prestige and economy**. After M2, eleven more level-up upgrades were planned as block
**M2b**, before M3; see **Design update — M2b upgrades**. Before the M2b checkpoint the upgrade design was reworked
as block **M2c**; see **Design update — upgrade rework (M2c)**. After the weapons checkpoint the theme, look, map and
round flow changed (cops and robbers in a city, roll-over rounds, more enemy types) as block **M2d**; see **Design
update — cops, city and round flow (M2d)**.
The in-run market is gone from the round loop (Prompt 14). The streamed district and its debug teleport stay until
the hub map replaces them.

**M2 — the run loop is complete** (rounds, waves, scaling, economy, progression; Prompts 1–28 and 26b; 11–13 and 17
were design / scope updates and permanent cash). See **M2 checkpoint** under Prompt 28. **M2b**, eleven more
level-up upgrades, is built (Prompts 29–39; 29 is the docs-only plan, then Dash Charge (30), Fire Rate + Magnet (31) and the
held-fire fix (31b), Bigger Mags + Leech (32), Loaded Dice (33), Piercing Rounds (34), Powder Keg (35), Floating Shield (36), Second Wind (37) and Floating Gun (38, 39)). Health orbs (35b) were added between 35 and 36; they aren't an upgrade. Powder Keg became a chance to explode in 35c.
**M2c**, the upgrade rework, is built (Prompts 40–48; 40 is the docs-only plan, then upgrade data (41), the offer roll
(42), weapon slots (43), overflow effects (44), the Move Speed fix for the slide and dash (44b), endless levels (45), Razor Cards (46), Barbed Wire (47) and the
M2b + M2c checkpoint (48), which replaced the old M2b checkpoint). See **M2b + M2c checkpoint** under Prompt 48.
**Weapons** after M2c: Dynamite (49), Lucky Coin (50), Molotov (51) and Tomahawk (52) are built: all seven weapons exist.
Dynamite and the Molotov lead a moving target since 52b. **The weapons checkpoint (53) is done:** see **Weapons checkpoint**
under Prompt 53. **The weapons block is complete.**
**M2d** (cops, city and round flow) is planned (Prompt 54, docs only), Blender is connected through MCP (55), and the
Blender placeholder pipeline, the low-poly body and the robber are built (56), and the enemies are the Beat Cop and the
Patrol Officer with cop models (57); enemy shots are dodgeable bolts and generated waves are at most 40% ranged (58);
rounds roll over with a breather every 10 rounds (59); up to 100 cops alive at 60 fps, bigger waves, at most 20 corpses
(60); the Patrol Officer lost its aim laser (59b, run after 60); the Rusher, the first new enemy type, comes in packs (61);
the camera is pulled back and up, with four presets to choose from and a tilt-shift setting that is off by default (61b);
preset 3 is the default camera (61e); Rushers are at most 30% of a generated wave (61c, run after 61e); the dash is earned
through Dash Charge, a run starts without it (61d); a crowd test (61f) ran 3,000 light cops (one manager, flow field,
VAT-animated instances) at 112–122 fps on this PC; the light cops can be fought (61g: health, hits from every weapon,
kills through the kill path, drops in piles); the rounds' Beat Cops and Rushers are light cops, 50 in round 1 to 3,000
from round 30, with full enemies as specials and roll-over at 10% left or 45 s (61h); 1,000 to 3,000 light cops in real
combat with three area weapons stay under 12 ms at p95 with no frame over 33 ms (61i); the Shield (62); the Heavy (63), and a type at its limit no longer holds up the other specials (63b); the Grenadier (64); twice as many specials, at most half of them ranged (64b); a round clears with its crowd (64c); the Sniper (65); the Drone, the first flying enemy and the last of the eight types (66); the Molotov and the Tomahawk don't aim at Drones (66f); a run starts with the pistol (66b); the player holds, aims, fires and reloads the pistol with the mannequin pistol animations (66g); the theme is the House: casino security named Bouncer, Runner and Armed Guard, recoloured in House black, grey and red (66e); the run map is the Strip, a 400 × 400 m neon casino strip at night with four suit quarters, a roulette plaza and 52 event spots (67); the crowd fits the Strip: a flow field near the player only, walkable roofs up their ramps, and a crowd that closes in as a swarm rather than in lines (67b); the design changed again (70, docs only): level-up cards are numbers, moves and abilities become items won from slot machines, and levels come about ten times as fast; slide-hop chains and the ramp boost are built (71); levels come about ten times as fast (72); the portal opens the Strip again after a test run (72b); a reroll every 10 levels and Banish (73); the number cards (74); Fire Rate, Projectile Count and Size reach every weapon (75); Raise the Stakes: more guards every round (76); **next is run cash and banked cash (77), then the items and slot machines (78–83)**. After M2d's
checkpoint (69): **M3** (shop, owned items, gear loadout, two-layer save); not planned in detail yet.

State at the time of writing: `main` after "Raise the Stakes" (Prompt 76), not pushed. The build is clean; the Round tests, `Crowd.Rounds`, `Upgrades.Offers`, `Upgrades.PickValues` and `Checkpoint.SevenWeapons` pass (Prompt 76); the Upgrades and Weapons tests and `Checkpoint.SevenWeapons` pass (Prompt 75); the Upgrades tests, `Economy.CashPickups` and `Checkpoint.SevenWeapons` pass (Prompt 74); the Upgrades tests and `UI.UpgradeChoice` pass (Prompt 73); the Map tests and `Player.ReturnToHubRestoresInput` pass (Prompt 72b); the Progression tests, `Upgrades.Offers`, `UI.UpgradeChoice`, the Economy tests and `Upgrades.FireRateAndMagnet` pass (Prompt 72); `Movement.SlideHop`, the Abilities tests and `Upgrades.MoveSpeedSlideDash` pass (Prompt 71); the Crowd tests pass (Prompt 67b); the last full suite ran in Prompt 66e: 89 of 90 (`Run.GameOver` failed once and passed alone; Known issues). Walking into the Start Run portal now opens the Strip (`L_Strip_Graybox`); the automation tests still play in `L_Town_Graybox`. The game and the editor start in the hub (`L_Hub_Graybox`). Walk into the Start Run portal to
play a run in `L_Town_Graybox` (300 × 300 m since Prompt 26b). Death ends the run (GameOver) and shows the run summary;
"Return to Market" (button, R, gamepad Start / Y) fades out and goes back to the hub.

| Step | What | Commit |
|---|---|---|
| M0 | Tooling, framework classes, greybox town | 73e0e8f … a4a857b |
| M1 1–8 | GAS, input/camera, weapons, health/death, slide/dash, melee + ranged bandits, debug tools/tests | 0edf843 … 693adde |
| Design change | Market District becomes a separate streamed area | 470b78c |
| M2 1 | Round phase state machine | 8572a84 |
| M2 2 | Run seed + run stats (+ respawn input fix) | 0ef5ae5, 4227abc |
| M2 3 | Spawn ring around the player | c571f74 |
| M2 4 | Wave table | 2dc5201 |
| M2 5 | Endless (budget) waves, alive cap, spawn telegraph | 515cf59 |
| M2 6 | Enemy scaling per round | 263bd94, fabf651 |
| M2 7 | Cash pickups and magnet | 64e9ac2 |
| M2 8 | XP on kill and player levels, HUD level + XP bar | b3dda13, 4ba1b32 |
| M2 9 | Level-up rewards (MaxHealth stack + full heal) | 371cb6e |
| M2 10 | Progression feedback (XP popups, level-up banner, pulses, glow, sound) | 72534d1 |
| M2 11 | Design change: permanent cash (profile), Market District as hub between runs, level-up upgrades (docs only) | 0b2b6f5 |
| M2 12 | Permanent cash: profile subsystem + save; cash moved off PlayerState | a2dc3b7 |
| M2 13 | Scope change: single-player first; co-op moves to M6 (docs only) | f1db8b5 |
| M2 14 | Run loop cleanup: in-run market phases removed (RoundClear → PreRound) | 58f29b7 |
| M2 15 | Upgrade data + stat upgrades (ReloadSpeed, Damage, MoveSpeed) | 9dbccbf |
| M2 16 | Extra Jump upgrade (ExtraJumps → JumpMaxCount, consistent air jumps, dash jump queue) | 42a874e |
| M2 17 | Design update: decisions before M3 (docs only) | 14da7c0 |
| Design update | Market, prestige and economy decisions (docs only; not a numbered step) | bb1ded0 |
| M2 18 | Upgrade offers: 4 rarity tiers, DA_UpgradePool, offer queue, choose / reroll, simulator (log only) | bd0e14c |
| M2 19 | Level-up choice screen: pause, cards, input lock, keys / gamepad / mouse, reroll button | 9bd1d3b |
| M2 20 | XP orbs: XP dropped as a pickup and granted at collection | 864d029 |
| M2 21 | Map boundary: invisible walls + 75 m ceiling around the town (pawns only) | 92a7bf0 |
| M2 22 | Kill combo: window, cash multiplier steps, ends on damage, pauses with the game, HUD, best combo | cfcf0fc |
| M2 23 | Round-clear bonus (base + no damage + fast clear, flat) and the RoundClear summary | b04209d |
| M2 24 | Round HUD: round / phase / countdown / enemies left, upgrade icons, queued round banners | 6be7fe1 |
| M2 25 | Hub map L_Hub_Graybox + AGSHubGameMode (safe zone, no round loop); startup map | 815b5db |
| M2 26 | Start Run portal (hub → town, run starts on load, seed hand-off); town cleanup (district sublevel, market travel removed) | 142a81e |
| Fix | Death screen R returns to the hub instead of restarting the town | 7b10eb2 |
| M2 26b | Bigger town: 300 × 300 m, streets, outskirts cover, a landmark per side, NavMesh without islands | 97d2045 |
| M2 27 | Run end: GameOver on death (wave stopped), run summary, Return to Market → hub | d2891c4 |
| M2 28 | Tests for the M2 rules, two PIE loops, M2 checkpoint ("M2 complete") | b3dbae2 |
| Workflow | Faster test runs: area tests while working, full suite once per prompt, short PIE checks; five slowest tests sped up (suite 118 → 80 s) | 84bc97f |
| M2b 29 | Design update: the M2b upgrade list (11 upgrades, pool 4 → 15) and its rules; Prompts 30–40 planned (docs only) | 691d54e |
| M2b 30 | Dash Charge upgrade (ExtraDashCharges → GA_Dash max charges, live); the player starts with 1 dash charge | 252bd0b |
| M2b 31 | Fire Rate (+8% FireRate) and Magnet (+15% PickupRadius) upgrades, both Common | 6a78abe |
| M2b 31b | Fix: exact fire rate for held fire (the burst stays inside GA_Fire on an exact shot schedule) | 0e245f6 |
| M2b 32 | Bigger Mags (magazine × MagazineSizeMultiplier, rounded up) and Leech (heal HealthOnKill per kill) | c3d721e |
| M2b 33 | Loaded Dice: CritChance, one crit roll on the run stream, double damage, critical damage numbers | 0133f66 |
| M2b 34 | Piercing Rounds: Pierce, shots pass through targets (once each, full damage, own crit and number), walls stop them | 2ee3f68 |
| M2b 35 | Powder Keg: the player's kills explode (radius / damage per stack × Damage), chains 0.1 s apart, blast kills are the player's | a650a64 |
| M2b 35b | Health orbs: a 20% chance per player kill (run stream), heal 15 at pickup, ignored at full health, vacuumed at RoundClear | 5a7086a |
| M2b 35c | Powder Keg: a 3% chance per stack that a player kill explodes (run stream), fixed blast (30 × Damage, 3 m), MaxStacks 34 | 07a8341 |
| M2b 36 | Floating Shield: +1 shield per pick; a ready shield cancels a whole hit in the damage path and recharges 10 s on its own; dash i-frames first | 2bbe7d4, ae5d083 |
| M2b 37 | Second Wind: a killing blow uses one instead (30% Health, 2 s invulnerable, one stack gone); flash, sound, banner | 5adacd1, aa887b5 |
| M2b 38 | Floating Gun part 1: level 1 = a gun over the right shoulder that shoots the nearest enemy with pooled projectiles (8 × Damage, crits, 1.5 / s on an exact schedule, 20 m); kept off the crosshair | c7f3d6f |
| M2b 39 | Floating Gun part 2: level 2 = a second gun over the left shoulder (never more than two), the guns prefer different targets, level 3+ = +10% damage and fire rate each; card text per next level | 062273f |
| M2c 40 | Design update: upgrade rework (categories, rarity per card, weapons with 3 slots, no pick caps, endless levels); Prompts 41–53 planned (docs only) | fc5bcd2 |
| M2c 41 | Upgrade picks: category, BaseValue, rarity multipliers in DA_UpgradePool, one GE per upgrade with the total (SetByCaller), FloatingGunPower, `gs.Upgrade.Grant <Name> [Count] [Rarity]`; offered picks still Common | f1dbf24 |
| M2c 42 | Per-card roll: Legendary ability chance 0.8%, then an upgrade by AppearanceWeight and a rarity from its category's weights (whole units: Rare → Common); cards show category, rolled rarity, pick line and "Now:"; simulator by category | 8602397 |
| M2c 43 | Weapon slots: MaxWeapons 3 in DA_UpgradePool, a weapon card in the first offer (kept by its rerolls), "NEW WEAPON" / "WEAPON UPGRADE" cards, three HUD weapon slots (icon only), weapons line in the run summary | e20b92f |
| M2c 44 | No pick caps (MaxStacks removed); Loaded Dice past 100% = triple-hit chance (x3, own damage number), Powder Keg past 100% = double-size blast chance (6 m); overflow on cards and gs.Upgrade.List; high-value stat check | 7247435 |
| M2c 44b | Fix: slide and dash scale with Move Speed (speed ratio = MoveSpeed / base walk speed, at least 1, kept per slide / dash); x33 checked against the boundary and town cover | aaac26b |
| M2c 45 | Endless levels: no cap; DA_XPCurve BaseXP 100 for level 2, +30 per level after that (replaces +25%); rewards, offers and HUD at any level | a3671e6 |
| M2c 46 | Razor Cards (weapon): homing cards at the nearest enemy (6 damage, 2 a second, 25 m, 30 m/s); homing on AGSProjectile; DA_RazorCardsSettings, DA_Upgrade_RazorCards, pool of 16 | b2af04e |
| M2c 47 | Barbed Wire (weapon): a ring on the ground (3.5 m) that hurts every enemy inside every 0.5 s (5 damage); +10% damage, +5% radius per power; `{Value2}` in card text; pool of 17 | 96adb88 |
| M2c 48 | Tests for the M2b + M2c rules (4 new), damage dealt by source and health orbs per round in run stats, auto-pick cvar, two PIE loops, M2b + M2c checkpoint | 4b08d56 |
| W 49 | Dynamite (weapon): every 4 s a stick lobbed at the enemy in range with the most neighbours, a 3 m blast where it lands (40 damage, crit per enemy); `AGSLobbedThrow` + `UGSThrownSubsystem`; Dynamite damage source; pool of 18 | f5d3d83 |
| W 50 | Lucky Coin (weapon): every 1.5 s a coin at the nearest enemy, bouncing to the nearest other enemy within 8 m (3 bounces, +1 per 2 power), each enemy once per flip; `AGSProjectile` ignore list + finish callback; pool of 19 | bceb293 |
| W 51 | Molotov (weapon): every 5 s a bottle lobbed at the nearest enemy within 15 m; a 2.5 m fire patch where it lands burns every enemy in it every 0.5 s for 4 s (4 per burn); `AGSFirePatch`; `gs.Molotov.Patches`; pool of 20 | e4746d4 |
| W 52 | Tomahawk (weapon): every 3 s a tomahawk at the nearest enemy flies 18 m out and back, hitting every enemy on its line once each way (12 per hit); a wall turns it back; +1 tomahawk per 3 power; `AGSTomahawk`; pool of 21 | bae9432 |
| W 52b | Fix: Dynamite and Molotov lead a moving target (LeadFactor 1, in data); PROGRESS.md repair; the four new weapon tests run on faster settings copies (suite 182 → 160 s); unity-build naming rule | 4878371 |
| W 53 | Weapons checkpoint: `Checkpoint.SevenWeapons` (pool contents, the slot limit for all 35 sets of three, real runs with rerolls, first offers), the simulator with owned upgrades, a DPS table for all seven weapons, two PIE loops with auto-pick, frame time with three weapons and 30+ enemies | 412063a |
| M2d 54 | Design update: cops and robbers, the city map, the low-poly look, Blender placeholders, enemy names, dodgeable shots, the 40% ranged cap, eight enemy types by round, 100 alive, roll-over rounds and the breather; Prompts 55–69 planned (docs only) | 23a6880 |
| M2d 55 | Blender MCP setup: uv 0.13.9, mcp-for-blender 2.3.1 and its Blender 5.3 add-on, the `blender` server in `.mcp.json` (safe mode, no telemetry), CLAUDE.md **Blender** section (tooling only) | fd5d46d, e0c39e6 |
| M2d 56 | Blender placeholder pipeline (FBX; `M_LowPoly`; CLAUDE.md **Placeholder models**), baton / cap / carbine, `SK_LowPolyBody` (1,524 triangles) on `SK_Mannequin`, the robber on the player (ski mask and loot bag as worn props, `FGSMeshAttachment`), `Art.PlayerMesh`, MCP tools `export_asset_fbx` / `import_mesh_file` / `describe_ref_pose` / `console_command` | 927ee52 |
| M2d 57 | Rename the enemies: MeleeBandit → Beat Cop (`BeatCop`), RangedBandit → Patrol Officer (`PatrolOfficer`), BanditCarbine → `PatrolCarbine` (assets, code, commands, tests); cop models on `SK_LowPolyBody` (`SlotMaterials`, `MeshAttachments` on `UGSEnemyData`; police cap placed on the head, baton, carbine); `TelegraphAmount` in `M_LowPoly`; `Enemies.CopLooks` | 8ece272 |
| M2d 58 | Dodgeable enemy shots: `GA_EnemyFire` fires a pooled `AGSProjectile` bolt per shot (`bEnemyShot`: hits the player or world only, passes other enemies), 2,800 cm/s at the chest with no lead, `SM_EnemyBolt` (Blender) with `MI_EnemyBolt_*`, no tracer; ranged cap `MaxRangedShare` 0.4 (`UGSEnemyData::bRanged`); `Enemies.DodgeableShots`, `Round.RangedCap` | 995328a |
| M2d 59 | Roll-over rounds: phases PreRound (round 1 only) / Combat / Breather / GameOver, no RoundClear; the next round starts at `RollOverRemaining` 3 left; several open rounds in `UGSWaveDirector`, one enemy at a time (20 s window, 0.25–2 s gap), waves from a per-round stream; per-round stats, bonus, vacuum and save at each round's clear; HUD "N enemies left · N alive", ROUND N banner, round-clear pop-up (`WBP_RoundSummary` removed); a 10 s breather after every 10th round; `Round.RollOver`, `Round.Breather`, `Round.RollOverPace` | abce280 |
| M2d 60 | One hundred enemies: `MaxAliveEnemies` 100, generated budget 5 + 5 × round, `MaxCorpses` 20 (oldest corpse removed first); performance switches on `UGSEnemyData` (no body-mesh collision while alive, no off-screen pose, animation rate optimization, no capsule overlap events), pooled one-shot effects (`GSEffects`, `gs.Debug.NoFXPool`); 100 cops with three area weapons 15.5 → 12.0 ms; the four slowest tests sped up (suite 251 → 214 s); `Round.AliveCap100`, `Round.BiggerWaves`, `Enemies.CorpseLimit` | f9831a1 |
| M2d 59b | Fix (run after 60): no aim laser on the Patrol Officer (`DA_Enemy_PatrolOfficer.AimLaserMaterial` cleared; the 0.4 s body glow is its warning); the laser code and `M_EnemyLaser` kept for the Sniper and the spawn markers; `Enemies.CopLooks` checks no laser through the aim and burst | 8ff588c |
| M2d 61 | Rusher (round 4): 30 HP, 780 cm/s, a 5-damage hit after a 0.25 s wind-up, $5 / 5 XP, packs of 4–6 at 0.5 budget each; packs (`PackMin` / `PackMax` / `PackSpread`) and a per-type limit (`MaxAliveOfType`) on `UGSEnemyData`, a pack is one arrival in the wave director (`ArrivalSizes`); DT_Waves rounds 4 and 5 get a pack; lime hi-vis vest and navy headband (Blender), lean body (`MeshScale`); CLAUDE.md "New enemy types"; `Enemies.Rusher` | a6a9c65 |
| M2d 61b | Pulled-back camera: four presets in `DA_PlayerMovementSettings` (0 = the old camera; 1–3 = 1.5 / 2 / 2.5x the distance, 50 / 100 / 150 cm higher pivot; default 2), one aim view for 1–3 (arm 300, FOV 80, half height), `gs.Camera.Preset` / `AimArm` / `AimFOV`; soft camera collision (30 cm probe, eases in and out, takes the boom's snaps into account); cops and corpses ignore the camera channel; a shot whose gun line is blocked by something the crosshair clears flies along the crosshair's ray; the spread cone starts at the old arm behind the player; tilt-shift post-process `M_TiltShift` (`gs.Camera.TiltShift`, 0 = off, no pass); `Camera.Presets`, `Camera.ShotsHitCrosshair`, `Camera.TiltShift` | 9dda161 |
| M2d 61e | Camera preset 3 is the default (`DefaultCameraPreset` 3); the hub checked in preset 3 (a walk along every wall and round the portal, turns at a corner, a wall and the portal, in `Camera.Presets`); `Camera.Presets` 54 → 38 s, `Camera.ShotsHitCrosshair` 29 → 14 s, `Upgrades.FloatingGun` 28 → 14 s (suite 324 → 279 s); Next up gets 61c, 61d, 66b, 66c, 66d | a6c9667 |
| M2d 61c | Fix (run after 61e): `UGSEnemyData::MaxWaveShare` (0 = no limit), a per-type share of a generated wave by count, with the ranged cap (a pack cut to fit, none below PackMin); the Rusher 0.3; round 10 is 44–46 cops instead of 65–78; `[wave]` line shows the share; `Round.TypeShareCap` | a086201 |
| M2d 61d | The dash is earned: `DA_DashSettings.MaxCharges` 1 → 0, Dash Charge's first pick gives the first charge (+1 / +2 / +3); with no charge the dash input does nothing (refused before the cooldown check) and the HUD dash icon is hidden; Dash Charge card "Unlocks the dash…" until owned (`DescriptionsByOwnedStacks`); no dash in the hub; `Upgrades.DashCharge` rewritten, a charge granted first in the tests that dash | c82ad00 |
| M2d 61f | Crowd test: light cops (`UGSCrowdSubsystem`, AI/Crowd): plain arrays in one manager, a 1 m flow field, spatial-hash separation, touch damage, one instanced static mesh with a baked run loop (AnimToTexture VAT, `SK_CrowdBeatCop` from Blender); `gs.Crowd.Test` / `gs.Crowd.Stats`; `Crowd.Test`; 500 / 2,000 / 3,000 cops measured (1,000 skipped at the user's request): 3,000 at 112–122 fps, p95 under 10 ms | d6a7cef, 5266a3d |
| M2d 61g | Crowd combat: light cops have 30 health and an 85% hit capsule; one damage function (`DamageCop`, the same numbers as GE_Damage); guns, projectiles, the Tomahawk, area weapons, Powder Keg and every weapon's targeting reach them (`FGSTarget`, `GSTargets::`); kills through the shared kill path at a position (combo, cash and XP in piles, 2% health orbs, Leech per 10 crowd kills, Powder Keg); every Powder Keg chain stops after 3 links; piles (2 m, 300 of a kind, nothing lost); 60 crowd damage numbers, one per area attack; tip-over and dithered fade; `Crowd.Combat` | 63ff9a8 |
| M2d 61h | Crowd in rounds: every round's Beat Cops and Rushers are light cops (two crowd types, `CopsByRound` 50 / 500 / 1,500 / 3,000 at rounds 1 / 10 / 20 / 30, Rushers 20–30% from round 4, health and touch × the round's multipliers, 35–60 m off camera, left-behind cops moved, an attack loop near the player, the Rusher baked from Blender); specials bought with crowd ÷ 50 (Patrol Officer only, drawn at 110%, at most 60); roll-over at 10% left or 45 s, fast clear within 45 s, breather at 10% / 45 s; DT_Waves unused; HUD "cops · specials"; `Crowd.Rounds` | 16c3024 |
| M2d 61i | 3,000 in real combat, measured in four parts: `gs.Crowd.Hold <N> [Round]` (holds N light cops alive, 30% Rushers, at a round's health; round 0), `gs.Debug.AutoFire`, `gs.Crowd.KeepLook`, per-weapon / kill-path / pickup times in `gs.Crowd.Stats` (`Core/GSFrameProfile`), every frame over 33 ms; 1,000 / 2,000 / 3,000 held with three area weapons at power 5 and a real round 30: p95 8.2–11.5 ms, no frame over 33 ms, no saving needed; `Crowd.Hold`; three round tests faster (suite 387 → 344 s) | 5bf4652, 2a659b9 |
| M2d 61j | Lighter testing (docs only): only the touched area's tests per prompt, the full suite only when a prompt asks (end of a block, checkpoints), one new test per prompt with at most five checks, untrue tests named in one line, reports and measurements only when asked | 4675190 |
| M2d 62 | Shield (round 6, a special): body 60, riot shield 150 that stops the guns, Floating Gun, Razor Cards, Lucky Coin and Tomahawk inside its front 120° (area damage, Pierce and hits from outside get through), turns at 120°/s, a 15-damage bash; at 0 the shield drops off and it fights like the full Beat Cop; helmet and shield from Blender (`ShieldCop.blend`), drawn at 125%; `UGSEnemyShieldComponent`, `Damage.PiercesTarget`, grey shield numbers; `Enemies.Shield` | 96403cf |
| M2d 63 | Heavy (round 10, a special): 480 health, half the Beat Cop's speed, a ground slam (a 3 m circle 2 m in front, 1.0 s wind-up, 30 to a player inside it, 1.2 s recovery), at most 3 alive, $40 / 40 XP, always a health orb; drawn at 160%; armour from Blender (`HeavyCop.blend`); the shared ground marker `AGSGroundMarker`; spawn height uses `CapsuleScale`; `Enemies.Heavy` | 6cddf02 |
| M2d 63b | Fix: a type at its `MaxAliveOfType` limit no longer holds up the round's other specials (the nearest arrival whose type has room comes first, `BringForwardArrivalWithRoom`); `Enemies.Heavy` check 1b | c548525 |
| M2d 64 | Grenadier (round 8, a special): 45 health, keeps 12–20 m (ranged AI, no clear line needed), every 4 s within 22 m a grenade lobbed over cover at the player's spot, a 3 m circle that fills for 1.5 s, 25 to a player inside with no cover between (players only); drawn at 115%; chest rig of grenades and the thrown grenade from Blender (`GrenadierCop.blend`); `GA_GrenadeThrow`, `bRangedNeedsLineOfSight`, `FGSLobLaunch::LieTime`; `Enemies.Grenadier` | 72c80db |
| M2d 64b | Special enemies: twice as many (`CrowdPerBudgetPoint` 25), at most half ranged (`MaxRangedShare` 0.5 counted against the specials only, while a non-ranged type is unlocked), `MaxWaveShare` against the specials, a round buys at most `MaxAliveOfType` of a type, the Grenadier at most 4; `Round.RangedCap` and `Crowd.Rounds` true again | ca65125 |
| M2d 64c | A round clears with its crowd: cleared (bonus, pop-up, vacuum, save) when its last light cop is dead, its specials stay, fight and still arrive, a late kill pays into its own round; roll-over and breather count the crowd only; "enemies left" = light cops; `Round.CrowdClear` | 3c47d14 |
| M2d 65 | Sniper (round 12, a special): 40 health, at most 2 alive, spawns and stays 30–45 m out with a clear line, backs off inside 15 m, moves after 3 s with no line; a red laser follows the player 1.5 s, locks bright and flashing for 0.4 s, then one visible 200 m/s shot along the locked line (40, 80 m, passes enemies and light cops), 3 s between shots; the aim laser now runs muzzle → player (Follow / Locked); per-type spawn ring (`SpawnRingMin/Max`); `GA_SniperShot`, `ST_Sniper`; rifle, tracer and boonie from Blender (`SniperCop.blend`); `Enemies.Sniper` | 6dddf95 |
| M2d 66 | Drone (round 14, a special, the first flying enemy): 20 health, at most 4 alive, a flying movement mode on `AGSEnemyCharacter` (no NavMesh), 3 m over the ground, 10–15 m from the player and drifting round, over low cover and round tall buildings; a 0.7 s beep with its red light flashing, then 3 dodgeable shots 0.2 s apart (5 each), then 2.5 s; shot down it explodes (20 to every enemy and light cop within 2.5 m, the player's kills); `ST_Drone` (`GS Drone Fly`), `DA_DroneGun`, quadcopter from Blender (`Drone.blend`); `Damage.Source.DroneBlast`; `Enemies.Drone`; full suite 88 of 88 (`UI.RoundHUD`, `Round.BiggerWaves` fixed) | a8f184b |
| M2d 66f | Fix: the Molotov and the Tomahawk don't aim at Drones (`bCanTargetFlyingEnemies` on every targeting weapon's settings, off for those two; they pick among the enemies that don't fly and don't throw with only flyers in range); `Enemies.Drone` check 5 | 1656a30 |
| M2d 66b | Start with the pistol: `StartingWeapons` on `BP_GSCharacter` = the pistol only (slot 2 empty), the hub too; `gs.GiveWeapon Rifle` fills slot 2; a placeholder pistol from Blender (`SM_Pistol`, 160 triangles) seated in the right hand, muzzle at the barrel's end; `Weapons.PistolStart`; five tests give the rifle first | 41d76e7 |
| M2d 66g | Pistol animations: `UGSWeaponAnimInstance` (C++, evaluates the pose in code, no anim graph) plays `DA_PistolAnims` (`UGSWeaponAnimSet`, on `DA_Pistol.AnimSet`) while the pistol is active, in a run and the hub: idle, walk and jog in eight directions, jump / fall / land, the steady aim pose while aiming or firing, a fire kick per shot, the reload fitted to its 1.2 s, the pitch aim offset and a small chest turn to the crosshair; the pistol re-seated for the pose; the rifle keeps `ABP_Unarmed`; `Art.PlayerPistolAnims` | 8902f69 |
| M2d 66e | The House: the theme is gambling and casino security (design update: the Strip, 400 × 400 m, four suit quarters and a roulette plaza, replaces the city; events pay in items). On screen Beat Cop → Bouncer, Rusher → Runner, Patrol Officer → Armed Guard, "cops" → "guards" (HUD, `gs.Debug.Round`); `gs.Spawn` by on-screen name (`FindTypeBySpawnName`, `FindEnemyDataBySpawnName`), old short names refused; every enemy recoloured in House black, grey and glowing red; Bouncer shirt and tie, Armed Guard security cap and armband from Blender (`HouseSecurity.blend`); crowd Bouncer without cap and baton, re-baked; Grenadier without its cap; the Sniper's boonie gets its materials; four tests' strings updated | a45c665 |
| M2d 67 | The Strip: the run map `L_Strip_Graybox`, 400 × 400 m with a 100 m ceiling, night with neon; two 24 m boulevards crossing at a 70 m round plaza with a 40 m roulette wheel (37 numbered wedges) set into its floor; four quarters with their own sign colour and suit (Diamonds ice white, Hearts orange, Clubs violet, Spades cyan); casino towers through the ceiling, 37 low buildings with 4 m ramps to their roofs; landmarks (a giant diamond, an observation wheel, a pair of dice, an old motel sign) and THE HOUSE ALWAYS WINS on the tallest tower; 39 pieces from Blender (`Strip.blend`), instanced street props; moon, fill light, night sky dome; `AGSEventSpot` (52 spots) and `gs.Map.ShowEventSpots`; the portal opens the Strip, tests stay in the town (`SetRunMapOverrideForTests`); `Map.Strip`; `Map.StartRunPortal` now checks the Strip | 8fa83f6 |
| M2d 67b | The crowd on the Strip: the flow field only within 110 m of the player (`FlowFieldRadius`; a rebuild 1.75 → 0.73 ms), a cop on a cell it doesn't reach is moved; one walkable height per cell, ramps and low roofs walkable, 80 cm steps, cops drawn and hit at their cell's height, touch and the attack loop on the player's level only, piles merge within 2.2 m up or down; the crowd closes in as a swarm (straight lines when clear, a flank offset per cop, a blended field direction, a sidestep round the cop ahead); `gs.Crowd.RunRoute`; round 30 on the Strip p95 9.8 ms standing, 11.6 ms running; `Crowd.Strip` | 804097a |
| Fix | `gs.Crowd.KeepLook` switches itself off when the play session ends (the camera pitch stayed locked after measuring) | 370b837 |
| M2d 70 | Design update: movement, fast levels and items (docs only): level-up cards are numbers (9 new cards; Reload Speed and Bigger Mags out; Dash Charge, Extra Jump, Floating Shield, Piercing Rounds, Leech, Powder Keg and Second Wind become items), slide-hop and ramp boost from the start, 10 XP for level 2 and +5 per level, +2 max health and a 10% heal per level, a 6 m pull range, rerolls every 10 levels and Banish, items from slot machines, run cash and banked cash; Prompts 71–83 planned | d41f610 |
| M2d 71 | Slide-hop chains and ramp boost: a hop out of a slide keeps its speed in the air (×1.1 per hop up to `MaxChainSpeed` 1,800 × the Move Speed ratio; a ramp speed above it kept); landing with the slide held or pressed up to 0.15 s before slides on at once despite the cooldown and holds its speed 0.25 s; a slide down a slope over 5° doesn't slow or time out and gains 1,700 × sin(slope) cm/s a second up to `MaxRampSpeed` 2,250 × the ratio; `GetLastInputPressTime` on the ASC; `Movement.SlideHop` | 5e480dd |
| M2d 72 | Faster levels: `DA_XPCurve` 10 XP for level 2, +5 per level (6,370 to level 50); +2 MaxHealth and a heal of 10% of MaxHealth per level (`DA_LevelRewards.LevelUpHealFraction`, replaces the full heal); starting pull range 6 m (`GE_InitPlayerStats`); the choice screen's "+N more" follows the queue (`OnQueuedOffersChangedNative`); `Progression.FastLevels`; 13 tests updated for the new numbers | eb5f2ee |
| Fix 72b | The portal opens the Strip after tests: the tests' run-map override clears itself when the test that set it ends (`OnTestEndEvent`), and the hub no longer reads `GIsAutomationTesting`; `Map.StartRunPortal` checks that the hub would open the Strip | fbf3af1 |
| M2d 73 | Rerolls every 10 levels and Banish: one more reroll at level 10, 20, 30, … (`DA_UpgradePool.RerollEveryLevels`); 3 banishes per run (`BanishesPerRun`): a BANISH button under each card removes its upgrade from the run's offers and replaces the card at once (no reroll used; owned weapons can't be; the first offer keeps a weapon card); "Banish (N left)" on the choice screen; `gs.Upgrade.Banish`; `Upgrades.Banish`; `Upgrades.Dynamite` and `Upgrades.PowderKegChainEnds` set XPGain 0 (untrue since 72) | 7f02fd5 |
| M2d 74 | The number cards: XP Gain (+7%), Max Health (+15, healed at once), Regen (+0.3 a second), Armor (5% less damage taken, picks multiply), Luck (+5%: rarer card rolls), Sticky Fingers (+10% cash from kills, fractions carried); Reload Speed and Bigger Mags out of the pool (25 upgrades); the falling chance (`ChanceFalloffPerPick`, `MinChanceShare`: Move Speed, Magnet, XP Gain 2% a pick, a fifth at least); shown values to 0.01; `Upgrades.NumberCards`; 5 tests updated | dff8007 |
| M2d 75 | Fire Rate, Projectile Count and Size on every weapon: Fire Rate divides every automatic weapon's time between attacks (and Barbed Wire's between hits); Projectile Count (+10%: extra bullets, cards, coins, tomahawks, sticks and bottles at the next targets; not Barbed Wire); Size (+8%: blasts, ring, patch, and how wide cards, coins and tomahawks hit); 27 upgrades; `Upgrades.EveryWeaponStats`; 3 tests updated | ad020dc |
| M2d 76 | Raise the Stakes: a stat boost (+10% guards per Common pick, attribute `RaiseTheStakes`); a round that starts after a pick has `CopsByRound` x (1 + the total) light guards and keeps it, its specials budget rising in step; at most 3,000 light guards alive (`DA_CrowdSettings.MaxRoundCopsAlive`), the rest come as others die; 28 upgrades; `Round.RaiseTheStakes`; 5 tests updated (2 untrue since Prompt 72) | 2937fbf |
| Docs 67c | Slim what every session loads: docs/PROGRESS.md keeps the current state and the last three entries (241 lines); the older entries, the step table and the old status go to `docs/progress/` (an index and five parts), the reference tables to `docs/reference/` (tests, tuning, commands, GAS, environment, co-op); CLAUDE.md 640 → 449 lines with a "Where to look" list (docs only) | 8d10d80 |
| M2d 77 | Run cash and banked cash: kills' cash and round bonuses go to run cash on the PlayerState (`AddRunCash` / `TrySpendRunCash`), banked once into the profile when the run ends (`AGSGameMode::BankRunCash`: death, a restart, leaving for the hub, `EndPlay`) and saved; the HUD shows run cash in a run and the bank in the hub, each with a placeholder icon; the run summary shows earned, spent and banked; `gs.Run.AddCash`; `Economy.RunCash`; 2 tests updated | 08143a4 |
| M2d 78 | Items: the seven abilities (Dash, Extra Jump, Floating Shield, Piercing Rounds, Leech, Powder Keg, Second Wind) become items, off the level-up cards (no Legendary ability roll; DA_UpgradePool 21 upgrades); item data reuses UGSUpgradeData (Category Item, ItemLimit, bLegendaryOnly, bMovementItem), the GE_Upgrade_* effects and the rarity multipliers; DA_ItemPool, UGSItemComponent on the PlayerState (limits: Dash and Extra Jump 12; Second Wind Legendary only), the HUD item row; Spiked Jacket (15 x Damage to an enemy whose hit reaches the player, crowd touches included, the kill the player's); `gs.Item.Grant` / `gs.Item.List`; `Items.Grant`; the ability tests grant items | 596feb3 |
| M2d 79 | Slot machines: 5 a run on the Strip's event spots (one per suit quarter, the fifth anywhere, 80 m apart where possible; run stream, `AGSGameMode::PlaceSlotMachines`), a Blender placeholder (`SM_SlotMachine`) with a 16 m green neon beacon and a turning coin; Use (E, `IA_Use`) within 2.5 m opens the machine's screen (`UGSSlotMachineWidget`, built in C++) and pauses the game; three bets ($150 / $400 / $1,000, +20% a spin on that machine) from run cash; 18% cash back (×1.25–2.5, 1 in 20 a ×5 jackpot), 2 / 1 / 0.25% nothing, the rest an item at the bet's rarity weights (× Luck), the run's first item Dash or Extra Jump; `DA_SlotMachineSettings`; slot stats and the items held on the run summary; `gs.Slots.Show` / `gs.Slots.Spin`; `Items.SlotMachine`; full suite 101 of 101 (`Camera.Presets` and `Map.StartRunPortal` fixed: Prompts 72 and 77) | b2e4bf9 |
| M2d 80 | Wall Kick: an item (+1 wall kick per jump, whole units, limit 5, a movement item; `DA_Upgrade_WallKick`, `GE_Upgrade_WallKick`, attribute `WallKicks`, in DA_ItemPool); in the air with a wall steeper than 70° within 60 cm the jump input kicks off it (away at running speed, the speed along the wall kept, up at the jump's speed; no air braking for 0.4 s; 0.2 s between kicks), before any air jump and without using one; kicks reset on landing; any WorldStatic / WorldDynamic wall, not the map boundary; the air jump's puff and sound at the wall; the slot machines' first item is now a list (`FirstItemChoices`: Dash, Extra Jump); `Movement.WallKick`; `Items.SlotMachine` check 4 by name | c29f696 |
| M2d 81 | Wall Run: an item (+0.5 s per Common grant on top of a 1 s base, so one runs 1.5 s; no limit; a movement item; `DA_Upgrade_WallRun`, `GE_Upgrade_WallRun`, attribute `WallRunTime`, in DA_ItemPool); in the air at running speed along a wall steeper than 80° within 60 cm with 3 m of wall around the character and the input along it, the character runs along it (Flying mode: no gravity, the run cycle plays; the speed along the wall and the height kept, slide-hop speed too); ends at the time, the wall's end, below 60% of running speed, the input let go, a dash or the ground; a jump pushes off away and up (no Wall Kick, no air jump); the same wall only again after landing or another wall; the body leans 20° toward the wall; `Movement.WallRun` | b77e51f |
| Fix 81b | Wall run tilt: the body tilted the wrong way (head into the wall, feet away); it now tilts about the capsule's centre with the feet toward the wall and the head away (`AGSCharacter::TickWallRunLean` moves and turns the mesh from ACharacter's base offset) | e41684f |
| Fix 81c | Wall run sidestep: move input pointing away from the wall (over 30° off the run direction: W+A or A alone with the wall on the right) steps off it with a sidestep away (half running speed, no lift, the speed along the wall kept); `WallRunLeaveAngle`, `WallRunLeaveSpeedScale`; `Movement.WallRun` check 5 | abb4752 |
| Fix 81d | Wall run per item: one wall run per Wall Run grant per jump (new attribute `WallRuns` from `GE_Upgrade_WallRun`'s picks), on any wall, the same one included, refilled on landing; the old "same wall only after landing or another wall" rule replaced by a 0.3 s wait on the wall just left (a run's end or a kick; `WallRunReattachDelay`); `Movement.WallRunRepeat` | 7ceb4ee |
| Fix 81e | Wall run diagonal start: a run starts from a diagonal approach into the wall (W+A with it on the left, W+D on the right): the start checks the whole air speed (0.9 × running) with the approach at most 70° into the wall (`WallRunMaxApproachAngle`), runs at that whole speed turned along the wall, and takes input up to 70° into the wall (`WallRunMaxInputAngle`, was 50°; 30° away as before); `Movement.WallRunRepeat` check 4 | 26732ff |
| M2d 82 | Momentum: an item (+2% damage per 1 m/s over the current MoveSpeed per Common grant, × rarity, adding up; no limit; a movement item; `DA_Upgrade_Momentum`, `GE_Upgrade_Momentum`, attribute `Momentum`, in DA_ItemPool); applied where every hit lands (`UGSAttributeSet` for GE_Damage, `UGSCrowdSubsystem::DamageCop` for light guards: `GSCombat::GetMomentumMultiplier`), read from the player's horizontal speed at the hit, on every source of the player's damage; the HUD item icon lights up while the bonus is above zero (`UGSUpgradeIconWidget::SetLit`); `Items.Momentum` | fc8f569 |
| M2d 83 | Trample: a Legendary-only item (+30 damage per grant × Damage, no limit, a movement item; `DA_Upgrade_Trample`, `GE_Upgrade_Trample`, attribute `Trample`, tag `Damage.Source.Trample`, in DA_ItemPool); at 1.5 × running speed or more, inside the crowd's update (`UGSCrowdSubsystem::UpdateTrample`, its spatial hash, before the step), every light guard within 1 m is knocked down for 1 s (no move, no touch; tipped over and stood up again in the instance transform, the pose frozen; no bake) and hurt, not again for 1 s; specials in reach are hurt, not knocked down; one damage number per trample (area hit); a few checks a frame below the speed; `Items.Trample`; PIE at round 20 (1,500+ guards): 120 fps (the editor's cap) while trampling | 74a4767 |
| M2d 84 | A dash keeps your speed: its exit speed is the larger of its own (900 × the Move Speed ratio) and the horizontal speed it began with, pointed along the dash, never past the ramp cap (the slide's `MaxRampSpeed` 2,250 × the ratio; `AGSCharacter::GetDashExitSpeedFor`); a dash in the air during a slide-hop keeps the hop going (no air braking above running speed, a held slide chains on at the landing; GA_Slide's chain slide isn't blocked by the dash's i-frames after its move); new test `Movement.DashKeepsSpeed`; PIE on the Strip: air dashes at 1,705 and 1,800 cm/s kept their speed through the landing and chained on | 7ad6a43 |
| M2d 85 | Blackjack tables: the item pick moved to `UGSItemPool::PickPrize` with its rules on DA_ItemPool (shared by every gambling game; the slots unchanged); the Use input takes the nearest usable thing (`IGSUsable`, `UGSUseSubsystem`, `AGSPlayerController::TryUse`) and has a gamepad button (D-pad up); 3 tables a run on Diamonds spots no machine uses (run stream, after the machines; `AGSGameMode::PlaceBlackjackTables`), Blender placeholders (`SM_BlackjackTable`, a static dealer `SM_BlackjackDealer`, `SM_BlackjackDiamond` on an ice-white neon column); `UGSBlackjackWidget` (built in C++) pauses the game; three stakes ($150 / $400 / $1,000, +20% a deal at that table), a fresh deck on the run stream per deal, hit / stand / double / split (once, split aces one card), the dealer stands on all 17s; each hand paid alone: a win one item (doubled two) at the slot bet's rarity raised a step, a natural the item and the stake back doubled, a push the stake back; `DA_BlackjackSettings`; blackjack stats and a Blackjack row on the run summary; `gs.Blackjack.Show` / `gs.Blackjack.Deck`; `Casino.Blackjack`; `Items.SlotMachine` calls the moved pick | (this commit) |

Paths below: C++ under `Source/BanditBaller/`, assets under `Content/BanditBaller/` (`/Game/BanditBaller/`).

---

