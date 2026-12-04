# BanditBaller — Progress

The current state only. Read it at the start of every session (CLAUDE.md imports it). After each prompt:
- add its entry at the end of **Recent entries**, and move the oldest of the three there to the end of
  `docs/progress/archive-m2d-2.md`;
- add its row to the step table in `docs/progress/archive.md`;
- update **Where it stands**, **Next up**, **Open issues** and **Decided (user)** here;
- update the reference file of anything it changes: `docs/reference/tests.md`, `tuning.md`, `commands.md`, `gas.md`.

Older entries, the step table and the full old status are in `docs/progress/` (index: `docs/progress/archive.md`).

## Where it stands

`main` after "A dash keeps your speed" (Prompt 84), not pushed. Blocks M0–M2 (the run loop), M2b and M2c
(the level-up upgrades and the seven weapons) are done; **M2d** is under way. In M2d so far: the House theme (casino
security as the enemies, on-screen names Bouncer / Runner / Armed Guard), Blender placeholders, dodgeable enemy shots,
roll-over rounds with a breather every 10th, all eight enemy types (a crowd of up to 3,000 light guards plus up to 60
specials), the Strip as the run map, the pistol start with its animations, and from Prompt 70's design slide-hop chains
and ramp boost (71), fast levels (72), rerolls and Banish (73), the number cards (74), Fire Rate / Projectile Count /
Size on every weapon (75), Raise the Stakes (76), run cash with banking at the run's end (77), items (78: the seven
abilities moved off the cards onto items, plus Spiked Jacket) and the slot machines (79: five a run on the Strip, the
first gambling event and the only source of items; they end the cards-and-items block), then the new movement items:
Wall Kick (80), Wall Run (81), Momentum (82) and Trample (83): Prompt 70's design (71–83) is built; since Prompt 84 a dash
keeps the speed it began with. The game starts in the hub
(`L_Hub_Graybox`); the Start Run portal opens the Strip (`L_Strip_Graybox`); the automation tests play in
`L_Town_Graybox`. Death shows the run summary, then returns to the hub. The build is clean. The full suite ran in
Prompt 79: 101 of 101 pass (405 s), after fixing `Camera.Presets` (Prompt 72's level-up pause) and `Map.StartRunPortal`
(Prompt 77's run cash). Prompt 84 ran the Movement and Abilities tests, `Upgrades.DashCharge` and
`Upgrades.MoveSpeedSlideDash` (all pass).

## Next up

Each step is its own prompt (CLAUDE.md: only do what the current prompt asks; these are suggestions until asked).
- **Next** (Prompt 70's design is built): the other gambling games (blackjack in Diamonds, bookies in Clubs, the poker hand handed in in Hearts, the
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
  pauses the game. The full suite of Prompt 79 found one test that stalled on it (`Camera.Presets`, fixed); a new test that
  collects XP orbs and waits on game time needs the same fix: XPGain 0 in a test that doesn't check XP, take the offers (`PickAllUpgradeOffers`),
  or `OverrideXPCurveForTest` (Prompt 76).
- **Flaky tests:** `Run.GameOver` failed once in a full suite (66e) and `Balance.TimeToKill` / `Upgrades.LoadedDice` once
  each on a missed first shot; all pass alone.
- **Balance not done:** enemies aren't retuned to the fast levels; play so far used god mode and `gs.KillAll`; health
  orbs (20%, +15), the combo steps, the round bonus and the per-type numbers are first-pass. Late rounds are about half
  Shields (when the ranged share and the Heavy / Grenadier limits are full). A still player dies fast (a Runner pack:
  about 3 s). Raise the Stakes has no cap; a round can now reach the 150-special purchase cap.
- **Movement:** a ramp's speed carries into a long slide after it; chain slides re-apply the 1 s cooldown; at a very
  high Move Speed a dash or slide skids round turned cover for a long way (it never passes through); since Prompt 84 a
  dash on the ground at hop or ramp speed is braked back to running speed by the ground as a slide's end is (only an air
  dash during a hop keeps it to the landing); a plain air dash (no hop) keeps its speed but the air brakes it as usual.
- **Wall Kick (Prompt 80):** the kick uses the air jump's puff and sound (no own assets, no kick animation); with no stick
  input a kick carries about 3–4 m (the 0.4 s with no air braking), so a gap much wider than that needs steering; the
  wall check is 48 rays (16 directions × 3 heights), so a thin pole can be missed; a kick off a guard or enemy isn't
  possible (pawns don't count); the kick is set locally (`TODO(co-op)`: not predicted for clients).
- **Wall Run (Prompt 81):** it runs in the Flying movement mode, so the pistol's anim instance plays the ground run cycle (not
  checked with the rifle's `ABP_Unarmed`) and the body tilts by turning the mesh about the capsule's centre (no animation of its own);
  the first frame can lose a little speed to air braking before the run starts (895 against 900 in the test); with the
  camera close to the wall it can sit tight against it (the camera wasn't changed); a run along a wall that curves away
  or has gaps ends there; enemies under the run don't stop it; the run is set locally (`TODO(co-op)`: not predicted);
  the start check runs 48 rays a frame while airborne with the item.
- **Trample (Prompt 83):** the knock-down is the instance tipped over about its feet with the run pose frozen (no fall
  or get-up animation, no dust or sound); a guard knocked down mid-crowd still blocks the others (they walk round it); the
  player passes through the crowd as before (only specials block a slide-hop chain); several frames of a chain each show
  their own number, so a pass through a crowd shows a string of them; the specials check walks every full enemy each frame
  while trampling (60 at most).
- **Momentum (Prompt 82):** the bonus has no cap (a dash or a long slide-hop chain at 18 m/s: +18% per Common); a
  projectile's or a thrown stick's hit reads the speed when it lands, not when it left; the item's HUD icon is lit by a
  tint and frame color only (no animation or sound); no run-summary line for the extra damage.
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
- **Items (Prompt 78):** item icons are the placeholder like the cards'; Spiked Jacket answers a ranged hit at any
  distance and has no hit effect of its own.
- **Slot machines (Prompt 79):** no sound or animation beyond the text reels (the reels' suits are the font's emoji
  hearts and clubs); the screen's layout is built in C++ (no WBP to restyle in the designer yet); the Use input has no
  gamepad button; machines block pawns but are not in the NavMesh (full enemies bump round them; the crowd's grid is
  built after they stand, so guards walk round them); the prices and odds are the prompt's first pass (no balance yet);
  slot cash won is not counted as "cash earned" (it is listed apart on the run summary); in PIE, Esc may stop the session
  before the screen sees it (use E).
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
- **Slot machines** (Prompt 79): five a run on the Strip's event spots (one per suit quarter); three bets from run cash ($150 /
  $400 / $1,000, +20% a spin on that machine); 18% cash back, a little nothing, the rest an item (rarity by bet, Luck on
  the rarer weights only); the first item of a run is Dash or Extra Jump; the game pauses on the machine's screen.
- **Wall Kick** (Prompt 80): an item (+1 kick per jump, limit 5, a movement item); in the air, jump beside a wall steeper
  than 70° within 60 cm to kick away and up; before any air jump, never using one; kicks reset on landing; not off the
  map boundary.
- **Wall Run** (Prompt 81): an item (1.5 s, +0.5 s a grant × rarity, no limit, a movement item); in the air at running
  speed moving along a tall wall (straight or diagonally into it, W+A with it on the left: 81e) with the input along it
  or into it, the character runs along it at its height and whole speed; a jump pushes
  off (no Wall Kick, no air jump); input away from the wall (W+A or A with it on the right) steps off with a sidestep
  (81c); one run per Wall Run grant per jump, the same wall included (0.3 s after leaving it), refilled on landing (81d); the run cycle with a tilt (feet toward the wall, 81b).
- **Momentum** (Prompt 82): an item (+2% damage per m/s over running speed per Common, × rarity, adding up; no limit; a
  movement item); on every source of the player's damage, × the Damage stat, read at each hit; its HUD icon lights up.
- **Trample** (Prompt 83): a Legendary-only item (+30 damage × Damage per grant, no limit, a movement item); at 1.5 ×
  running speed every light guard within 1 m is knocked down for 1 s (no move, no touch) and hurt, not again for 1 s;
  specials in reach are hurt, not knocked down; it runs in the crowd's update and costs nothing below the speed.
- **A dash keeps your speed** (Prompt 84): a dash ends at the larger of its own exit speed and the speed it began with
  (along the dash, up to the ramp cap, 2.5 × running speed); an air dash during a slide-hop keeps the hop going.
- **Still open:** more `DA_LevelRewards` entries.

## Recent entries

The last three prompts' entries. Older ones: `docs/progress/` (search them).

### Prompt 82 — Momentum
A new movement item, built like the items of Prompt 78 and in DA_ItemPool, so the slot machines give it.
- **The item** (`DA_Upgrade_Momentum`, a copy of Wall Run's data): "Momentum", "+{Value}% damage per m/s over running
  speed" (`BaseValue` 0.02, `DisplayScale` 100: "+2%"), × the rarity multiplier, grants add up, no limit, a movement item.
  Effect `GE_Upgrade_Momentum` (`UGSUpgradeEffect_Momentum`: additive on the new attribute `Momentum`). DA_ItemPool holds
  11 items.
- **The bonus** (`GSCombat::GetMomentumBonus` / `GetMomentumMultiplier`, `Combat/GSCriticalHit`): Momentum × every 1 m/s
  the player's avatar moves (flat) faster than their current MoveSpeed attribute, so plain running gives nothing (the Move
  Speed card raises the bar too); slides, hops, ramps, the dash and wall runs give it.
- **Where it applies:** where every hit lands, at that moment, so the speed is read when the hit lands (a bullet, a card or
  a stick in flight uses the speed at impact): `UGSAttributeSet::PostGameplayEffectExecute` multiplies the incoming damage
  by the attacker's multiplier (from the effect's instigator ASC; never for damage to oneself) before the shields and
  Armor, and `UGSCrowdSubsystem::DamageCop` does the same for a light guard. So every source of the player's damage gets
  it (the gun, the seven weapons, Powder Keg, Spiked Jacket), × the Damage stat already in the amount; crits multiply as
  before. Enemies have no Momentum (×1). The damage numbers and run stats show the boosted amount.
- **HUD:** `UGSUpgradeIconWidget::SetLit` (a bright frame and icon tint, `LitFrameColor`, `LitIconTint`); the HUD lights
  the Momentum item's icon every frame while the bonus is above zero.
- **Debug:** `gs.Item.Grant Momentum [Rarity]`.
- **Test** `Items.Momentum` (three checks, see `docs/reference/tests.md`). Measured: pistol 45 and Dynamite 40 without the
  item, standing; the same standing and at running speed with one Momentum; at 9 m/s over running speed 53.10 (×1.180) and
  47.20 (×1.180); with two, 61.20 and 54.40 (×1.360).
- **Tests run:** Items (3), `Balance.TimeToKill` and `Upgrades.StatUpgrades`, while working and once before the commit: all
  pass. No test changed.
- **PIE check** (L_Town_Graybox, its centre target dummy, one Common Momentum, an editor script holding the input, the
  slide key and jumping on each landing): a pistol hit standing 35 m away dealt 45; then a slide-hop chain toward it reached
  1,800 cm/s (9 m/s over running), and a hit 25 m away dealt 53.1 (×1.18). The first tries on the Strip had no target
  (neither Python nor `summon` could place a dummy there), so the check moved to the town, which has dummies.
- **Decided here, to confirm:**
  - The multiplier is applied where the hit lands (the attribute set and `DamageCop`), not where each weapon computes its
    damage, so the speed is the one at impact, and every source, the Spiked Jacket and Powder Keg included, gets it
    without changes to each weapon.
  - It multiplies the hit before a riot shield or Armor (on an enemy: none; Armor is the player's only).
  - The bar is the current MoveSpeed (the Move Speed card included), as the prompt says.
  - The icon lights by color only; no "Momentum +X%" readout on the HUD.

### Prompt 83 — Trample
A new Legendary-only movement item, built like the items of Prompt 78 and in DA_ItemPool, so the slot machines give it
(on a Legendary result, 1 time in 4 a Legendary-only item: Second Wind or Trample).
- **The item** (`DA_Upgrade_Trample`, a copy of Momentum's data): "Trample", "+{Value} damage to every enemy you run
  through at speed" (`BaseValue` 30, Legendary only, no limit, a movement item). Effect `GE_Upgrade_Trample`
  (`UGSUpgradeEffect_Trample`: additive on the new attribute `Trample`); each grant adds 30. DA_ItemPool holds 12 items.
  New tag `Damage.Source.Trample` and run-stats source "Trample".
- **The trample** (`UGSCrowdSubsystem::UpdateTrample`, in the crowd's tick before the step; `DA_CrowdSettings`, Trample):
  it returns at once unless the player has Trample and moves (flat) at `TrampleSpeedScale` 1.5 × the current MoveSpeed or
  more. Then every light guard within `TrampleRadius` 100 cm (spatial hash, the player's level) not immune is knocked
  down for `KnockDownTime` 1 s and takes Trample × Damage through `DamageCop` (one total number per frame,
  `FAreaHitScope`), immune for `TrampleImmuneTime` 1 s. Specials within 1 m of their capsule's edge take the same
  damage through GE_Damage (their own 1 s per enemy), not knocked down. Kills are the player's (`HandleCrowdKill`).
- **Knocked down:** no move (not steered, not pushed apart), no touch hit (and the trample runs before the step, so no
  touch that frame), in the frozen loop too. The look: the instance tips over about its feet away from the player
  (`KnockTipAngle` 80°, falling in `KnockFallTime` 0.15 s, rising in the last `KnockRiseTime` 0.3 s) with the run loop's
  play rate 0; no new bake, no ragdoll.
- **Debug:** `gs.Item.Grant Trample` (always Legendary).
- **Test** `Items.Trample` (four checks, see `docs/reference/tests.md`): no trample at 1.4 ×; at 1.6 × the two near
  guards take exactly 30 × Damage and stay down (no move, no touch) for the second, the far one untouched; no second
  trample 0.5 s later, one at 1.1 s; a Heavy takes 30 × Damage and still walks.
- **Tests run:** Items (4) and Crowd (5), while working and once before the commit: all pass. No test changed.
- **PIE check** (the Strip, `gs.Round.Set 20`: 1,500 guards, about 2,100 alive as round 21 opened, and 23 specials;
  `gs.Item.Grant Trample`, an editor script holding the input, the slide key and jumping on each landing through the
  crowd): 10 s of `gs.Perf` while trampling: 1,201 frames, 8.33 ms average (120 fps, the editor's cap), p95 8.33 ms,
  worst 8.48 ms; game thread 4.15 ms average (6.19 worst), render 2.98, GPU 3.17. Trample dealt 4,012 damage (about 134
  hits) and killed 1 Runner (round 20's guards have far more health than 30). Before the chain, standing in the crowd:
  113 fps average.
- **Decided here, to confirm:**
  - The trample damage can't crit (it is a body hit, not a weapon); Momentum applies (it is the player's damage).
  - The 1 s immunity counts from the trample, so a guard can be trampled again as it gets up.
  - Specials' reach is 1 m from their capsule's edge (a Heavy's wide capsule is reached as soon as it is touched), with
    their own 1 s per enemy; they are hurt only.
  - A knocked-down guard still takes room (the others walk round it, it isn't pushed).
  - One damage number per frame of trampling (all guards hit that frame), not one per pass.

### Prompt 84 — A dash keeps your speed
Before, a dash always ended at its own exit speed (running speed), so a dash in a slide-hop chain or after a ramp threw
the speed away and a dash during a hop ended the hop's carry.
- **The exit speed** (`AGSCharacter::GetDashExitSpeedFor`, fixed in `StartDash`): the larger of today's (min(ExitSpeed,
  the dash speed) × the Move Speed ratio, 900) and the horizontal speed the dash began with (read before a slide ends,
  and after a dash it interrupts), pointed along the dash, the kept part never past the ramp cap (GA_Slide's
  `MaxRampSpeed` 2,250 × the ratio). `StopDash` sets it. Getters `GetDashEntrySpeed` / `GetDashExitSpeed`.
- **In the air during a slide-hop** the dash no longer ends the hop (`DidDashKeepHop`): its friction override stays (the
  dash adds and gives back its own), so there is no air braking above running speed until the landing, and a held or
  just-pressed slide chains on at the landing. On the ground a dash still ends the hop.
- **The chain slide after a late air dash:** GA_Dash keeps `State.Dashing` until its i-frames end (0.25 s, 0.1 s after
  the move), which blocked a chain slide on a landing just after a dash. `UGSGameplayAbility_Slide::
  DoesAbilitySatisfyTagRequirements` now lets a chain slide start through that tag once the dash's move is over (the other
  blocks still apply). An ordinary slide press is blocked as before.
- Unchanged: the distance, 0.15 s, the i-frames, charges and recharge, a dash ending a slide or a wall run; the dash
  moves with the character's sweep, so walls and the map boundary still stop it.
- **Test** `Movement.DashKeepsSpeed` (three checks, see `docs/reference/tests.md`). Measured: from a standstill 900; an air
  dash during a hop at 1,800: exit 1,800.0 along the dash, the hop kept, landed at 1,800.0 and slid on; begun at the cap
  2,250: exit 2,250.0 (and 2,250 from 3,250).
- **Tests run:** Movement (5), Abilities (1), `Upgrades.DashCharge`, `Upgrades.MoveSpeedSlideDash`, while working and
  once before the commit: all pass. No test changed.
- **PIE check** (the Strip, `gs.Item.Grant Dash Legendary`, an editor script holding the input, the slide key and jumping
  on each landing along the boulevard): an air dash at the top of a hop at 1,705 cm/s left the dash at 1,705, landed at
  1,705 and slid on (crouched from the next frame); a second at 1,800 left at 1,800 and the chain went on at 1,800.
  Before this change both would have ended at 900.
- **Decided here, to confirm:**
  - Only a dash in the air keeps a hop; a dash before the hop has left the ground ends it (a slide ends as the prompt
    says). A plain air dash (no hop: a fall, a jump, a wall run) keeps its speed at the exit but the air brakes
    it as before.
  - The entry speed is the whole horizontal speed in any direction, turned along the dash (a dash backwards from 1,800
    goes back at 1,800).
  - The cap is read from GA_Slide's settings (`MaxRampSpeed` × the ratio), not a new dash setting, so the two can't drift;
    without a slide ability the dash keeps nothing.
  - A chain slide on a landing during the dash's last 0.1 s of i-frames is allowed (the change in GA_Slide above).
