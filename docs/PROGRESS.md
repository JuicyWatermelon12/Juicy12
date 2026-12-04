# BanditBaller — Progress

The current state only. Read it at the start of every session (CLAUDE.md imports it). After each prompt:
- add its entry at the end of **Recent entries**, and move the oldest of the three there to the end of
  `docs/progress/archive-m2d-2.md`;
- add its row to the step table in `docs/progress/archive.md`;
- update **Where it stands**, **Next up**, **Open issues** and **Decided (user)** here;
- update the reference file of anything it changes: `docs/reference/tests.md`, `tuning.md`, `commands.md`, `gas.md`.

Older entries, the step table and the full old status are in `docs/progress/` (index: `docs/progress/archive.md`).

## Where it stands

`main` after "Items" (Prompt 78), not pushed. Blocks M0–M2 (the run loop), M2b and M2c
(the level-up upgrades and the seven weapons) are done; **M2d** is under way. In M2d so far: the House theme (casino
security as the enemies, on-screen names Bouncer / Runner / Armed Guard), Blender placeholders, dodgeable enemy shots,
roll-over rounds with a breather every 10th, all eight enemy types (a crowd of up to 3,000 light guards plus up to 60
specials), the Strip as the run map, the pistol start with its animations, and from Prompt 70's design slide-hop chains
and ramp boost (71), fast levels (72), rerolls and Banish (73), the number cards (74), Fire Rate / Projectile Count /
Size on every weapon (75), Raise the Stakes (76), run cash with banking at the run's end (77) and items (78: the seven abilities moved off the cards onto items, plus Spiked Jacket; `gs.Item.Grant` until the slot machines). The game starts in the hub (`L_Hub_Graybox`); the Start Run portal
opens the Strip (`L_Strip_Graybox`); the automation tests play in `L_Town_Graybox`. Death shows the run summary, then
returns to the hub. The build is clean. Prompt 78 ran the Items, Upgrades and Abilities tests and the 13 other tests whose grants changed (all pass); the last full suite ran in Prompt 66e (89 of 90; tests outside the areas run since Prompt 72 may stall on the
level-up pause, see Open issues).

## Next up

Each step is its own prompt (CLAUDE.md: only do what the current prompt asks; these are suggestions until asked).
79. **Slot machines** on the Strip's event spots (the 2026-11-24 design; not written into these docs yet).
80. **Wall Kick.** 81. **Wall Run.** 82. **Momentum.** 83. **Trample.**
- **Then** the other gambling games (blackjack in Diamonds, bookies in Clubs, the poker hand handed in in Hearts, the
  roulette plaza), the rebalance (enemies retuned to the level pace; a balance report and damage rebalance), remaking the
  older engine-shape placeholders in Blender, and the M2d tests and checkpoint (its income numbers set the M3 prices).
- **Later, not in this block:** the Black Market sells starting movement items, a wider starting pull range, extra rerolls
  and banishes, and a grapple hook as a loadout gadget; Ground Slam maybe.
- **Then M3** (not planned in detail): the two-layer save (playthrough data: cash, owned items, loadout, total cash
  earned; prestige data), with an upgrade step from save version 1; usable items and gear; the static shop in the hub,
  owned items in the profile, the hub loadout, owned things applied at the start of the next run; prices from the M2d
  checkpoint. Co-op is M6 (`docs/reference/coop.md`).

## Open issues

The full list as it stood after Prompt 76 (with fixed and obsolete items) is in `docs/progress/archive-status-76.md`.
- **Tests and the level-up pause (since Prompt 72):** a full enemy's XP orb can level the player up, and a level-up
  pauses the game. Tests outside the areas run since then that collect XP orbs and wait on game time may stall; the next
  full suite will show which. Fix: XPGain 0 in a test that doesn't check XP, take the offers (`PickAllUpgradeOffers`),
  or `OverrideXPCurveForTest` (Prompt 76).
- **Flaky tests:** `Run.GameOver` failed once in a full suite (66e) and `Balance.TimeToKill` / `Upgrades.LoadedDice` once
  each on a missed first shot; all pass alone.
- **Balance not done:** enemies aren't retuned to the fast levels; play so far used god mode and `gs.KillAll`; health
  orbs (20%, +15), the combo steps, the round bonus and the per-type numbers are first-pass. Late rounds are about half
  Shields (when the ranged share and the Heavy / Grenadier limits are full). A still player dies fast (a Runner pack:
  about 3 s). Raise the Stakes has no cap; a round can now reach the 150-special purchase cap.
- **Movement:** a ramp's speed carries into a long slide after it; chain slides re-apply the 1 s cooldown; at a very
  high Move Speed a dash or slide skids round turned cover for a long way (it never passes through).
- **Crowd:** the touch hit is one crowd hit every 0.5 s, not timed to the attack loop; guards bunch at a roof's 4 m ramp;
  a death is a tip-over and fade from the loop's first frame; no motion vectors on the instances; a breather round's
  queued guards arrive after it; Dynamite's neighbour count over a big crowd is the likely worst-frame cost; unexplained
  13–24 ms game-thread spikes and 23–28 ms GC frames (none over 33 ms); health orbs a full-health player ignores never
  expire and pile up; `gs.Crowd.Stats`' "in view" count can read low after `gs.Run.Seed`.
- **The Strip:** "[VSM] Non-Nanite Marking Job Queue overflow" at each PIE start (the towers, likely); the giant diamond
  reads as a white glow; box collision 6–14 cm proud of the walls; stretched small buildings; Hearts' orange reads amber
  far away; the NavMesh bounds must stay above the tallest tower; the map is built by `Tools/Strip/build_strip.py`, so
  hand edits are lost if it is run again; `BugItGo` leaves ghost mode on (send `Walk`); a first-visit hitch was seen
  once entering Hearts.
- **Enemies:** no attack, aim or throw animations (props and guns follow the `ABP_Unarmed` hand); the wind-up glow is
  very bright yellow on House black; the Bouncer's black is close to the robber's charcoal in a thick crowd; the Drone
  steers by looking 4 m ahead (it can scrape walls; no rotor spin); the Sniper's laser starts at a rifle pointing
  sideways; shots aim with no lead; the Armed Guard's carbine has no muzzle flash; bolts pass target dummies.
- **Weapons:** placeholder looks and editor sounds that may not cook (Floating Gun, Razor Cards, Barbed Wire, Dynamite,
  Lucky Coin, Molotov, Tomahawk, Powder Keg, shields, orbs, Second Wind); area hits ignore walls; Dynamite and the Molotov
  lead from the velocity at the throw only; cards and coins hit the first enemy they touch; Barbed Wire's hit effect is
  the biggest crowd cost (~1.9 ms with 40 inside); hand-typed card numbers (Powder Keg's 3%, the Floating Gun's +10%)
  must match their settings (tests fail otherwise).
- **Player and camera:** no hand IK on the pistol; the head hides the gun while aiming from behind; no turn-in-place,
  slide or dash animations; the rifle has no animations; in preset 3 the player is close to the crosshair (suggested
  shoulder Y 80 / 90 cm); the camera snaps in up to ~1.2 m when it swings behind a wall edge; shots can clear cover up to
  ~2 m tall right in front (they fly along the crosshair's ray); health bars and damage numbers are a fixed pixel size;
  `M_LevelUpGlow` lacks the skeletal-mesh usage flag (the glow falls back to the default material).
- **UI and feedback:** placeholder icons; no sound or animation on the choice screen, round banners, run summary, combo
  or crits; damage by source and health orbs aren't in the run summary; the Second Wind banner can overlap LEVEL UP!; the
  `[round] … died` line misses the killing blow's damage; the PreRound countdown reaches 0 under `gs.Round.Pause`.
- **Items (Prompt 78):** only `gs.Item.Grant` gives them until the slot machines (79); "the first item of a run is Dash or
  Extra Jump" is for the slot machines to do; the run summary lists no items; item icons are the placeholder like the
  cards'; Spiked Jacket answers a ranged hit at any distance and has no hit effect of its own.
- **Other:** a crash mid-run loses that run's cash (it is banked only when the run ends; profile version 1 only); XP totals are
  int32 (about level 11,960); `gs.Round.Set` / `gs.Run.Seed` still work in GameOver; Dash charges spent before a
  `gs.Run.Seed` restart keep recharging; unused assets kept (`GE_FullHeal`, DT_Waves, `SM_PoliceCap`, `SM_PoliceBaton`,
  `M_Enemy_PatrolOfficer`); log lines say "light cops" and use code names; the Blender add-on is protocol 16 against the
  server's 17; the `C4701` warning in `GSSpawnLocationFinder.cpp`; template code (`Content/ThirdPerson`, `Variant_*`,
  `ABanditBallerPlayerController` as `AGSPlayerController`'s parent) is left in.
- **Co-op gaps** (single-player only, `TODO(co-op)`): `docs/reference/coop.md`.

## Decided (user)

The full list, with the decisions later replaced, is in `docs/progress/archive-status-76.md`.
- **Single-player first;** 2–4 player listen-server co-op is M6.
- **The House** (66e): a roguelike built around gambling; the enemies are casino security, the player the robber, the
  hub the Black Market; the run map is the Strip (400 × 400 m, four suit quarters, a roulette plaza). Events in a run pay
  mostly in items; the hub's gambling is where money is made. On screen: Bouncer, Runner, Armed Guard; code names stay.
- **Movement, fast levels and items** (Prompt 70, 2026-12-02): level-up cards are numbers; moves and abilities are items
  won from slot machines; slide-hop and ramp boost from the start; no dash or air jump at the start.
- **Hub and run** are separate maps and GameModes (`OpenLevel`); the game starts in the hub; no hub visits in a run.
- **Upgrade picks:** the game pauses while choosing; no skip; rerolls (3, plus one every 10 levels) and 3 banishes per
  run; rarity rolled per card; no pick caps (overflow effects past 100%); at most 3 weapons per run; endless levels.
- **Economy:** cash and XP per enemy are flat (no round scaling), the round bonus too; XP comes from pickups. A run has
  its own cash (pays for the slot machines); what is left is banked in the profile when the run ends (Prompt 77).
- **Owned items** (M3): bought or won items are kept in the profile and apply from the next run by type (usable items are
  used up; gear goes in a hub loadout slot); the shop is a static catalogue; casino bets risk cash only.
- **Prestige** (later): an optional reset of cash and items for bonuses from the playthrough's total cash.
- **Top priority** (61f): 3,000 enemies on screen at once (the crowd: done; about 5,000 is this PC's limit in combat).
- **Look:** low poly with high-quality shaders and lighting (reference RevenBlade); Blender placeholders until the art
  pass (M5); every map has a boundary that blocks pawns only.
- **Floating Shield** blocks aren't damage taken; **Second Wind**'s saving hit is.
- **Items** (Prompt 78): the seven abilities are items, never on a card (no Legendary ability roll); items reuse the
  upgrade data and effects; limits on the total (Dash and Extra Jump 12); Second Wind only as Legendary; Spiked Jacket.
- **Still open:** more `DA_LevelRewards` entries; the slot-machine design (2026-11-24) is to be written into the docs.

## Recent entries

The last three prompts' entries. Older ones: `docs/progress/` (search them).

### Prompt 67c — Slim what every session loads
Docs only; no code changed and no tests run. CLAUDE.md imports docs/PROGRESS.md, and it had grown to 794 KB and 8,193
lines, all of it loaded into every session before any work.
- **docs/PROGRESS.md** keeps only the current state: where it stands, Next up, the open issues (the fixed and obsolete
  ones left out, the rest shortened), Decided (user) in short, and the last three prompts' entries (75, 76 and this one).
  Its first lines say what each prompt updates.
- **docs/progress/** takes everything older, unchanged and in order. One file would be 700 KB, so it is split by block:
  `archive.md` (an index, the old header, **The game** as it read after Prompt 76 and the step table, which prompts keep
  adding to), `archive-m0-m2.md`, `archive-m2b-m2c.md` (with the last four weapons), `archive-m2d-1.md` (54–61j),
  `archive-m2d-2.md` (62–74; entries leaving PROGRESS.md go to its end) and `archive-status-76.md` (Known issues, Next up
  with its history, Decided (user) and "Later — thousands of enemies" as they stood after Prompt 76).
- **docs/reference/** takes the reference tables, unchanged: `tests.md`, `tuning.md`, `commands.md`, and also `gas.md`
  (the GAS reference), `environment.md` (the environment gotchas from Known issues) and `coop.md` (Later — co-op (M6)).
  A prompt that changes one updates it.
- **CLAUDE.md** imports only the short PROGRESS.md and has a "Where to look" list (read on demand, never with @). It was
  shortened from 640 to 449 lines (59.8 → 41.0 KB): the game summary without the per-prompt history and the per-enemy
  details (they are in the archive and tuning.md), the police and city names, the old M2b / M2c story, the crowd's build
  notes and the measuring how-to (now `docs/reference/environment.md`). Every rule that still applies is kept; the
  testing rules now name `docs/reference/tests.md`.
- **Nothing lost:** every non-blank line of the old file (7,786, counted with repeats, headings compared without their
  `#`) is in the new PROGRESS.md, the archive or a reference file (checked by sorting and comparing the lines).

  | File | Lines | Size |
  |---|---|---|
  | old docs/PROGRESS.md | 8,193 | 794 KB |
  | docs/PROGRESS.md (new) | 289 | 25 KB |
  | docs/progress/archive.md | 233 | 41 KB |
  | docs/progress/archive-m0-m2.md | 1,267 | 95 KB |
  | docs/progress/archive-m2b-m2c.md | 2,045 | 170 KB |
  | docs/progress/archive-m2d-1.md | 1,786 | 150 KB |
  | docs/progress/archive-m2d-2.md | 1,347 | 122 KB |
  | docs/progress/archive-status-76.md | 826 | 69 KB |
  | docs/reference/tests.md | 117 | 77 KB |
  | docs/reference/tuning.md | 236 | 24 KB |
  | docs/reference/commands.md | 77 | 14 KB |
  | docs/reference/gas.md | 109 | 18 KB |
  | docs/reference/environment.md | 59 | 5 KB |
  | docs/reference/coop.md | 41 | 3 KB |

- **What a new session loads:** CLAUDE.md (41 KB) and the docs/PROGRESS.md it imports (25 KB), plus the user's
  memory index (under 1 KB): about 66 KB, against about 855 KB before (CLAUDE.md 60 KB + PROGRESS.md 794 KB).
- **Decided here, to confirm:**
  - The archive is split by block (five parts and an index) rather than one 700 KB file.
  - The GAS reference, the environment gotchas and the co-op plan got reference files of their own (the prompt named
    three reference files; these three were reference tables in the old file too).
  - The step table stays in the archive index (`docs/progress/archive.md`), where each prompt adds its row.
  - "The last three prompts" counts this one: 75, 76 and 67c; Prompt 74 moved to the archive.

### Prompt 77 — Run cash and banked cash
Cash is split in two: a run has its own cash, and what is left goes to the bank when the run ends.
- **Run cash** (`AGSPlayerState`, run state, not replicated, `TODO(co-op)`):
  - `AddRunCash` (refused once the run is banked) and `TrySpendRunCash` (refused below zero; counted as CashSpent in run
    stats); `GetRunCash`, `OnRunCashChanged` (native).
  - Kills' cash pickups (`AGSGameMode::AwardCash`, the combo and Sticky Fingers already in each drop's value) and the
    round-clear bonus (every player's run cash) go there. Run stats CashEarned counts both, as before.
  - A new run starts at 0 (`ResetRunCash` in `StartRun`).
- **Banked cash** is the profile, as before; the hub uses it.
- **Banking** (`AGSGameMode::BankRunCash(PS, Why)` / `BankAllRunCash`):
  - The run cash left goes to the profile once (`UGSProfileSubsystem::AddCash`, reason RunBank), then the profile saves.
    `AGSPlayerState::TakeRunCashForBank` hands it over once; a second call banks nothing.
  - Run stats record it (`UGSRunStats::GetCashBanked`).
  - Called at death (`RunEnd`, always saves), when a run restarts in place (`gs.Run.Seed`, `RunRestart`), when leaving
    for the hub any other way (`OpenHubMap`, e.g. `gs.Market.Teleport`, `LeftRun`) and in the GameMode's `EndPlay`
    (quitting, PIE ending, `LeftRun`).
  - Only the local player's run cash reaches this machine's profile (`TODO(co-op)`).
- **HUD** (`UGSHUDWidget`): in a run the cash counter shows run cash, in the hub the bank (by the world's GameState area).
  - A new `CashIcon` image beside `CashText` (`WBP_HUD`: `CashText` wrapped in a HorizontalBox with the icon):
    `RunCashIcon` / `BankCashIcon` with their tints on WBP_HUD's defaults (placeholders: the engine's
    `SphereRenderMask`, a gold disc, for run cash; `WhiteSquareTexture`, a green square, for the bank).
  - Test hooks `IsShowingRunCash`, `GetShownCashIcon`.
- **Run summary** (`WBP_RunSummary`): "Cash earned this run", new "Cash spent" (`CashSpentValue`) and "Banked"
  (`CashBankedValue`) rows, and "Total in the bank" (was "Total cash").
- **Debug:** `gs.Run.AddCash <N>` (run cash, not counted as cash earned); `gs.Profile.AddCash` stays for the bank;
  `get_player_attributes` adds RunCash.
- **Test** `Economy.RunCash` (four checks, see `docs/reference/tests.md`).
- **Tests changed** (one line each):
  - The tests' `GetPlayerCash()` helper is now "the cash the player has": run cash in a run, the bank in the hub (it was
    always the profile). `Economy.CashPickups`, `Economy.KillCombo` and the other tests that use it pass unchanged.
  - `Profile.PermanentCash`: pickups and the round bonus went into the profile and the run's HUD showed it. Now they go to
    run cash (the bank is untouched until the run ends), a restart in place and the death bank it, and the run's HUD
    shows run cash.
  - `Run.NewRunResets`: its cash went straight into the profile. Now the run cash is 77 with the bank at 0 until death,
    and the new run's HUD shows run cash $0. Its "MaxHealth stacks" check expected +20, untrue since Prompt 72 (+2 per
    level) and 74 (a level-up pick can be Max Health); it now checks +4 at least.
- **Tests run:** the Economy (7), Profile and Run (4) tests and `UI.RoundHUD`: all pass.
- **Found while testing:** right after a map load the HUD's first tick bound the counter before it knew the GameState,
  so a new run showed the bank for a frame. The counter now reads the world's GameState directly.
- **PIE check** (hub → `gs.Market.Return` → the Strip, god mode): the hub showed the bank, $104,013, with the green
  square. In the run, `gs.KillAll` and a skip of round 1 brought $43 of kills and the $50 bonus, plus `gs.Run.AddCash 25`;
  the HUD showed $118 with the gold disc while the bank stayed put. Death: "banked $118 of run cash (RunEnd) -> bank
  $104,131", and the summary read earned $93, spent $0, banked $118, total in the bank $104,131. Back in the hub
  (`gs.Market.Teleport`), the counter showed $104,131 and nothing more was banked.
- **Decided here, to confirm:**
  - The round-clear bonus goes to every player's run cash (single player: the one); the profile still saves at each
    clear, but run cash is not in it until the run ends, so a crash mid-run loses that run's cash.
  - Cash collected or added after the run is banked is refused (logged), not lost silently or banked twice.
  - `gs.Run.AddCash` doesn't count as cash earned in run stats (like `gs.Profile.AddCash`), so "Banked" can be more
    than "Cash earned" after debug cash.
  - A run restarted in place with `gs.Run.Seed` banks the old run's cash first; leaving the world any way banks what is
    left.
  - The placeholder icons are engine textures (a disc and a square); the summary's last row reads "Total in the bank".

### Prompt 78 — Items
The seven abilities become items, and one new item. An item is won during a run (until the slot machines of Prompt 79, only
with `gs.Item.Grant`) and never appears on a level-up card.
- **The system** (reused, not copied):
  - Item data is the upgrade data: `UGSUpgradeData` with the new Category **Item** and three new fields, `ItemLimit` (on
    the total, 0 = none), `bLegendaryOnly` and `bMovementItem`. The effects are the `GE_Upgrade_*` effects, and a grant's
    value uses DA_UpgradePool's rarity multipliers (`UGSUpgradePool::GetItemValue`: ×1 / ×1.5 / ×2 / ×3, whole units
    +1 / +1 / +2 / +3, a Legendary-only item only as Legendary). The seven assets keep their `DA_Upgrade_*` names.
  - **`DA_ItemPool`** (`UGSItemPool`, on BP_GSGameMode as `ItemPool`) lists the eight items; `FindItem` takes the display
    name without spaces, the asset name or the asset name without `DA_Upgrade_`.
  - **`UGSItemComponent`** (on the PlayerState, run state; `TODO(co-op)`): `GrantItem(Item, Rarity, Source)` returns the
    value added. An item at its limit is refused, and a grant that would pass the limit gives up to it. It also has
    `CanGrantItem`, the total and grants per item, and `OnItemChanged`. `AGSGameMode::StartRun` resets it. The effect code
    is shared with the upgrades (`UGSUpgradeComponent::ApplyStackEffect` / `CombinePicks`, now static).
  - A used Second Wind takes one item grant back (`RemoveStackByEffect`).
  - **HUD:** `ItemIconsBox` (WBP_HUD, in the top-left icon row after the upgrade icons, where the ability icons were) shows
    one icon per item with its count (the total for whole units, else the grants) and the frame of its best rarity.
- **The abilities are items now:** Dash (the old Dash Charge; display name "Dash"; a movement item, limit 12 charges, the
  first grant gives the dash), Extra Jump (a movement item, limit 12), Floating Shield, Piercing Rounds, Leech, Powder Keg
  and Second Wind (Legendary only, +1 charge). Their effects and numbers are unchanged.
  - All seven left DA_UpgradePool, which holds 21 upgrades (14 Stat Boosts, 7 weapons). No card offers them.
  - The 0.8% Legendary ability roll is gone (`LegendaryAbilityChance`, `bLegendaryAbility` removed).
  - `gs.Upgrade.Grant` refuses an item, and `gs.Upgrade.List` lists Stat Boosts and Weapons only.
- **Spiked Jacket** (new; `DA_Upgrade_SpikedJacket`, `GE_Upgrade_SpikedJacket` / `UGSUpgradeEffect_SpikedJacket`, new
  attribute `SpikedJacket`, tag `Damage.Source.SpikedJacket`, run-stats source "Spiked Jacket"):
  - Effect: an enemy whose hit reaches the player's Health takes 15 × the rarity multiplier × the player's Damage, with no
    crit. It goes through `GSTargets::DamageTarget` with GE_Damage from the player, so its kills are the player's.
  - Who is hurt: the guard whose touch landed (`UGSCrowdSubsystem::GetTouchHitCopId`), or the full enemy that hit (the
    instigator, or the owner of the shot or grenade).
  - What sets it off: only hits that reach `AGSGameMode::HandleDamageApplied`. Dash invulnerability and a Floating Shield
    stop the hit before that, so they don't.
- **Debug:** `gs.Item.Grant <Name> [Rarity]` (a Legendary-only item defaults to Legendary) and `gs.Item.List` (the items,
  their limits, this run's grants and Spiked Jacket's hits).
- **Test** `Items.Grant` (five checks, see `docs/reference/tests.md`). Measured: one Dash 0 → 1 charge, an Epic Dash → 3;
  Legendary, Legendary, Epic, Legendary added 3, 3, 2, 1 (12, at the limit), a thirteenth refused; a guard's touch cost it
  15 (30 → 15), its second touch killed it and paid $1; 500 real offers (1,500 cards), no item card.
- **Tests changed** (one line each; the tests of the seven now grant items, `GrantItemTimes`):
  - `Upgrades.Offers`: 21 upgrades and no item in the pool. 30,000 offers come up evenly over the 21 with no item card;
    the Legendary ability checks are gone. An item put in a card pool is never offered, and the simulator counts Stat
    Boost and Weapon only.
  - `Upgrades.PickValues`: the seven are items in DA_ItemPool (Second Wind Legendary only), granted once per rarity as
    items. A whole-unit Rare grant gives +1, so 7 shields and 1 + 7 jumps. `gs.Upgrade.Grant ExtraJump` is refused.
    Second Wind's Common and Rare grants are refused.
  - `Upgrades.ExtraJump`: "no cap, 25 more stacks" became the limit: 25 more grants stop at 12.
  - `Upgrades.DashCharge`, `FloatingShield`, `PiercingRounds`, `PowderKeg`, `SecondWind`, `BiggerMagsAndLeech`: an item
    in DA_ItemPool, not in DA_UpgradePool. Second Wind's HUD icon is in the item row.
  - `Upgrades.NumberCards`: check 3 compares every offer; the Legendary ability chance check is gone (the field was
    removed).
  - `Checkpoint.SevenWeapons`: 21 upgrades; every upgrade asset but Reload Speed, Bigger Mags and the items is in the pool.
  - `Checkpoint.WeaponPicksAndNewRun`: it also grants every item before the new run, which has no items or item icons.
  - `Run.GameOver`: Extra Jump is an item, so the second hand-granted upgrade is Luck. The run summary's upgrades line
    lists level-up upgrades only.
  - `Run.NewRunResets`: "6 upgrade picks" became 4 upgrade picks and 2 Extra Jump items.
  - `Crowd.Combat`: its upgrade-clearing helper clears items too (a Powder Keg left from an earlier check doubled the
    chain).
  - `Map.Boundary`, `Abilities.DashInvulnerabilityBlocksDamage`, `Economy.HealthOrbs`, `Economy.HealthOrbsAllSources`,
    `Enemies.DodgeableShots`, `Enemies.Rusher`, `Crowd.Strip`, `Profile.PermanentCash`: only the grant call changed.
- **Tests run:** Items (1), Upgrades (27) and Abilities (1), while working and once before the commit, and the 13 tests
  outside those areas whose grants changed: all pass.
- **PIE check** (the Strip, god mode): granted all eight items once. The row showed eight icons, x1 each, Second Wind in
  the Legendary frame and an Epic Spiked Jacket in purple, and the DASH icon read READY. The attributes followed: ExtraJumps,
  ExtraDashCharges, Shields, Pierce, HealthOnKill, PowderKeg and SecondWinds at 1, SpikedJacket 30. Then 12 s without god
  mode among the guards:
  - the Floating Shield blocked the first touch, and Spiked Jacket didn't answer it;
  - Spiked Jacket answered 10 touches, and the guards it killed paid $10 run cash and 10 XP (level 2);
  - Second Wind saved the player (back at 30%, none left).
- **Decided here, to confirm:**
  - Items reuse the upgrade data, effects and multipliers (Category Item and three fields), not a parallel copy. A separate
    component holds them, so a card pick and an item grant never mix. The asset names stay `DA_Upgrade_*`
    (`DA_Upgrade_DashCharge` is the Dash item).
  - Second Wind at another rarity is refused, not turned into a Legendary; only the console command defaults it to
    Legendary.
  - The item icons share the top-left row with the weapon slots and the upgrade icons.
  - Spiked Jacket cannot crit. It also answers ranged hits (the shooter is hurt wherever it is), and a hit that Armor
    shrinks still sets it off for the full amount. It uses `DA_CombatSettings.BlastDamageEffect` (GE_Damage).
  - The run summary lists no items yet (not asked).
  - `AbilityRarityWeights` stay in DA_UpgradePool and the Ability category stays in the enum, both unused.
