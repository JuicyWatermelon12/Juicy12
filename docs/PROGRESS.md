# BanditBaller — Progress

The current state only. Read it at the start of every session (CLAUDE.md imports it). After each prompt:
- add its entry at the end of **Recent entries**, and move the oldest of the three there to the end of
  `docs/progress/archive-m2d-2.md`;
- add its row to the step table in `docs/progress/archive.md`;
- update **Where it stands**, **Next up**, **Open issues** and **Decided (user)** here;
- update the reference file of anything it changes: `docs/reference/tests.md`, `tuning.md`, `commands.md`, `gas.md`.

Older entries, the step table and the full old status are in `docs/progress/` (index: `docs/progress/archive.md`).

## Where it stands

`main` after "Wall Run" (Prompt 81), not pushed. Blocks M0–M2 (the run loop), M2b and M2c
(the level-up upgrades and the seven weapons) are done; **M2d** is under way. In M2d so far: the House theme (casino
security as the enemies, on-screen names Bouncer / Runner / Armed Guard), Blender placeholders, dodgeable enemy shots,
roll-over rounds with a breather every 10th, all eight enemy types (a crowd of up to 3,000 light guards plus up to 60
specials), the Strip as the run map, the pistol start with its animations, and from Prompt 70's design slide-hop chains
and ramp boost (71), fast levels (72), rerolls and Banish (73), the number cards (74), Fire Rate / Projectile Count /
Size on every weapon (75), Raise the Stakes (76), run cash with banking at the run's end (77), items (78: the seven
abilities moved off the cards onto items, plus Spiked Jacket) and the slot machines (79: five a run on the Strip, the
first gambling event and the only source of items; they end the cards-and-items block), then the new movement items:
Wall Kick (80) and Wall Run (81). The game starts in the hub
(`L_Hub_Graybox`); the Start Run portal opens the Strip (`L_Strip_Graybox`); the automation tests play in
`L_Town_Graybox`. Death shows the run summary, then returns to the hub. The build is clean. The full suite ran in
Prompt 79: 101 of 101 pass (405 s), after fixing `Camera.Presets` (Prompt 72's level-up pause) and `Map.StartRunPortal`
(Prompt 77's run cash). Prompt 81 ran the Movement and Items tests (all pass).

## Next up

Each step is its own prompt (CLAUDE.md: only do what the current prompt asks; these are suggestions until asked).
82. **Momentum.** 83. **Trample.**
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
  high Move Speed a dash or slide skids round turned cover for a long way (it never passes through).
- **Wall Kick (Prompt 80):** the kick uses the air jump's puff and sound (no own assets, no kick animation); with no stick
  input a kick carries about 3–4 m (the 0.4 s with no air braking), so a gap much wider than that needs steering; the
  wall check is 48 rays (16 directions × 3 heights), so a thin pole can be missed; a kick off a guard or enemy isn't
  possible (pawns don't count); the kick is set locally (`TODO(co-op)`: not predicted for clients).
- **Wall Run (Prompt 81):** it runs in the Flying movement mode, so the pistol's anim instance plays the ground run cycle (not
  checked with the rifle's `ABP_Unarmed`) and the body leans by tilting the mesh at the feet (no animation of its own);
  the first frame can lose a little speed to air braking before the run starts (895 against 900 in the test); with the
  camera close to the wall it can sit tight against it (the camera wasn't changed); a run along a wall that curves away
  or has gaps ends there; enemies under the run don't stop it; the run is set locally (`TODO(co-op)`: not predicted);
  the start check runs 48 rays a frame while airborne with the item.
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
  speed along a tall wall with the input along it, the character runs along it at its height and speed; a jump pushes
  off (no Wall Kick, no air jump); the same wall again only after landing or another wall; the run cycle with a lean.
- **Still open:** more `DA_LevelRewards` entries.

## Recent entries

The last three prompts' entries. Older ones: `docs/progress/` (search them).

### Prompt 79 — Slot machines
The first gambling event in a run and, for now, the only source of items. The full suite ran (it ends the cards-and-items
block).
- **Where** (`AGSGameMode::PlaceSlotMachines`, called by `StartRun` right after the run stream is seeded, before the crowd's
  grid): `MachineCount` 5 machines on the map's `AGSEventSpot` markers, picked by `AGSSlotMachine::PickSpots` on the run
  stream. One in each suit quarter first (Diamonds, Hearts, Clubs, Spades), the fifth anywhere (the plaza too). Each is
  random among the spots at least `MinSpacing` 80 m from those already picked, or the farthest spot if none is. The spots
  are sorted by position first, so the same seed gives the same five. A new run (or `gs.Run.Seed`) removes the old ones.
  A machine stands on the ground under its spot and faces the plaza. The town has no event spots, so tests get no machines
  unless they place spots.
- **The machine** (`AGSSlotMachine`, `Casino/`; `BP_GSSlotMachine` in `/Game/BanditBaller/Casino/`): a Blender placeholder
  `SM_SlotMachine` (`Art/Blender/Casino.blend`, a new group file; 0.61 × 0.68 × 1.74 m, 276 triangles: House-red cabinet,
  gold trim, three glowing reels, a glowing panel and buttons, a lever, a green neon topper), a 16 m green neon column
  `SM_SlotBeacon` (20 triangles, scaled to 50 cm wide) with a turning gold coin `SM_SlotCoin` on top (140 triangles), a
  green point light, and box collision that blocks pawns. Materials `MI_Slot_Cabinet`, `_Trim`, `_Dark`, `_Screen`, `_Reel`,
  `_Neon` (instances of `M_LowPoly`). Each machine keeps its own three bet prices.
- **Using one:** within `UseRadius` 2.5 m (and 2 m in height) "[E] Play the slot machine" shows low on the screen. The Use input
  (`IA_Use`, E in `IMC_Default`, `AGSCharacter::UseAction` → `AGSPlayerController::TryUseSlotMachine`) opens it:
  `AGSGameMode::OpenSlotMachine` records the machine on the PlayerState (`ActiveSlotMachine`) and pauses the game (the
  level-up pause, `UpdateUpgradeChoicePause`, now also holds while a machine is open). E or Esc closes it; during a spin the
  first press stops the reels at the result. It stays open for any number of spins. Death or a new run closes it.
- **The screen** (`UGSSlotMachineWidget`, `UI/`, on screen from the start at Z 5, between the HUD and the choice screen; its
  layout is built in C++): the machine, run cash, three reels, the last result and three bet buttons (price, odds: item /
  cash / nothing and the rarity shares with the player's Luck). A bet the player can't afford is greyed out. A spin (a
  button or 1 / 2 / 3) is paid and rolled at once; the reels spin `SpinDuration` 1.5 s in real time (stopping one by one)
  and then show the result: $ $ $ cash, 7 7 7 a jackpot, a suit by the item's rarity (♣ ♦ ♥ ♠), a mix for nothing.
- **A spin** (`AGSSlotMachine::Spin`; numbers in `DA_SlotMachineSettings` on BP_GSGameMode as `SlotMachineSettings`):
  - The price comes from run cash (`TrySpendRunCash`; refused, nothing changes, if it can't); that bet's price on that
    machine rises 20%, rounded to whole dollars (150 → 180 → 216).
  - One roll for the outcome: cash back 18% (the bet × a random 1.25–2.5; one cash win in 20 a jackpot of ×5; paid with
    `AddRunCash`), nothing 2% / 1% / 0.25% (low / mid / high), an item the rest.
  - An item's rarity from the bet's weights (low 70 / 22 / 7 / 1, mid 35 / 40 / 20 / 5, high 0 / 0 / 80 / 20); Luck
    multiplies Rare, Epic and Legendary by (1 + Luck), as on cards. Luck never changes the three chances above.
  - The item (`AGSSlotMachine::PickItem`): every item of DA_ItemPool that `CanGrantItem` accepts at that rarity, equally
    likely; on a Legendary, one time in four (`LegendaryOnlyChance`) a Legendary-only item (Second Wind). The run's first
    item (`UGSItemComponent::GetRunGrants` 0) is a movement item (Dash or Extra Jump), even odds, at the rolled rarity.
    Given with `GrantItem` (source "SlotMachine").
  - Every roll is on the run stream. Logged as `[slots]` lines.
- **Run stats and summary:** `UGSRunStats` counts slot spins, the cash they took, the cash they paid back and the items
  (`RecordSlotSpin`; not replicated, `TODO(co-op)`), also in `gs.Run.Stats`. WBP_RunSummary has two new rows: **Items**
  (`ItemsValue`: the items held at the end, "Dash x3, Leech x1", the total for whole units, else the grants) after
  Weapons, and **Slot machines** (`SlotsValue`: "6 spins, $2,400 bet, $560 won", or "None") after Cash spent.
- **Debug:** `gs.Slots.Show [0|1]` (a tall cylinder in the quarter's colour over each machine with its number, quarter and
  prices; lists them with their distance) and `gs.Slots.Spin <low|mid|high> [N]` (spins at the nearest machine, any
  distance, without the screen).
- **Test** `Items.SlotMachine` (five checks, see `docs/reference/tests.md`). Measured: 5 machines on the test's 10 spots,
  every quarter, the closest two 100 m apart, seed 7901 twice the same five (7902 different); run cash −$150 for the spin,
  the low bet 150 → 180 → 216 with mid, high and the other machine unchanged; 4,000 spins per bet: low item 80.4% / cash
  17.7% / nothing 1.90%, rarities 69.5 / 22.8 / 6.4 / 1.3; mid 81.8 / 17.2 / 0.93, 34.7 / 40.1 / 19.9 / 5.3; high 81.8 /
  18.0 / 0.17, 0 / 0 / 81.5 / 18.5; five runs' first items all Dash or Extra Jump; Dash and Extra Jump at 12: 3,000 picks
  and 40 real spins never gave them.
- **Full suite** (`StartsWith:BanditBaller`): first run 99 of 101. Fixed, then 101 of 101 (405 s):
  - `Camera.Presets`: since Prompt 72 an XP orb it picks up levels the player up and the pause stalled its game-time waits
    (311 s of time-outs). It now sets XPGain 0 (it checks no XP).
  - `Map.StartRunPortal`: since Prompt 77 the tests' `GetPlayerCash()` is run cash in a run (0 on arrival), so "cash kept
    across the map change" compared run cash with the bank. It now reads the profile, as its label says.
- **PIE check** (the Strip, god mode, seed 79079): `gs.Slots.Show` listed the five (Diamonds, Hearts, Clubs, Spades, the
  plaza). From the plaza the green beacon showed over the roofs 109 m off; walking to Machine 2 (Hearts) showed the prompt;
  E opened the screen and paused the game. With $6,000: the low bet gave the run's first item, Extra Jump (Common); the
  middle an Epic Floating Shield (+2); the high an Epic Spiked Jacket; the prices became $180 / $480 / $1,200 and run cash
  $4,450. E closed it (unpaused). The two shields then blocked a `gs.Damage.Self`; after death the summary read "Items:
  Extra Jump x1, Floating Shield x2, Spiked Jacket x1" and "Slot machines: 3 spins, $1,550 bet, $0 won". Screenshots:
  `Saved/Screenshots/Prompt79/SlotMachine.png` (the machine) and `SlotScreen.png` (its screen).
- **Decided here, to confirm:**
  - A spin is paid, rolled and given at once; the reels are only a show (closing mid-spin keeps the win). The game stays
    paused while the screen is open, like a level-up; a machine can't be opened while a level-up offer is open.
  - If no item can be given (every item at its limit), the spin pays a cash win instead (bet × 1.25–2.5).
  - "The first item of a run" is the first item granted in the run from any source (`GetRunGrants`), so after a
    `gs.Item.Grant` the slots roll normally.
  - Slot cash won goes to run cash but not to "Cash earned" (kills and round bonuses only); the summary lists it apart.
  - The machines face the plaza; the fifth may share a quarter with another (the plaza is not required); in the town
    (no event spots) there are none.
  - The screen's layout is built in C++ (no WBP_SlotMachine); the Use input is E only (no gamepad button yet).
  - The beacon is a green neon column 16 m tall with a turning gold coin (green is no quarter's colour); the machine is
    1.74 m tall with its topper.

### Prompt 80 — Wall Kick
A new movement item, built like the items of Prompt 78 and in DA_ItemPool, so the slot machines give it.
- **The item** (`DA_Upgrade_WallKick`, a copy of Extra Jump's data): "Wall Kick", "+1 wall kick per jump" ("+{Value} wall
  kick(s)"), whole units (+1 / +1 / +2 / +3 by rarity), `ItemLimit` 5, a movement item. Effect `GE_Upgrade_WallKick`
  (`UGSUpgradeEffect_WallKick`: additive on the new attribute `WallKicks`, clamped ≥ 0). DA_ItemPool holds 9 items.
- **The kick** (`AGSCharacter::TryWallKick`, called first in `Jump()`; numbers in `DA_PlayerMovementSettings`, Wall Kick):
  - When: in the air, a kick left this jump (`WallKicks`, rounded), at least `WallKickCooldown` 0.2 s since the last kick,
    not in the coyote window of a ground jump still to come, and a wall in reach.
  - The wall (`FindWallKickWall`): rays from the capsule in 16 directions at three heights, `WallKickReach` 60 cm past the
    capsule's side; the nearest hit whose surface is steeper than `WallKickMinSteepness` 70°. World geometry only
    (WorldStatic and WorldDynamic: towers, buildings, props); pawns and the map boundary (its own object type) don't count.
  - The push: away from the wall at the running speed (`WallKickAwaySpeedScale` 1 × MaxWalkSpeed), the speed along the
    wall kept (so it leaves at running speed or more), the speed into the wall replaced; up at the normal jump's speed
    (`WallKickZVelocity` 0 = JumpZVelocity, 800), the same height as a jump from the ground.
  - The kick doesn't call the engine's jump, so it uses no air jump; an air jump still works on a later press. Kicks
    reset on landing; the same wall can be kicked again.
  - No air braking for `WallKickCarryTime` 0.4 s after a kick (landing ends it), so a kick carries across a gap.
  - The air jump's puff at the wall, facing out, and its sound (`WallKickEffect` / `WallKickSound` on BP_GSCharacter, unset
    = the air jump's). A `[jump] wall kick N of M` log line.
- **Slot machines:** the first item of a run was "a movement item"; Wall Kick is one too, so `DA_SlotMachineSettings`
  has `FirstItemChoices` (Dash, Extra Jump); empty = every movement item.
- **Debug:** `gs.Item.Grant WallKick [Rarity]`.
- **Test** `Movement.WallKick` (four checks, see `docs/reference/tests.md`). Measured (capsule radius 42, the wall's face
  35 cm away): with no Wall Kick the press did nothing (Z 143 → 100, no kick, no air jump); with one, the kick set
  (−900, 0, 800) against a running speed of 900 and a jump of 800, and the second press changed nothing; after landing it
  kicked again; with an Extra Jump the kick left the jump count at 1 and the air jumps at 0, and the next press was the
  air jump (1 of 1).
- **Test changed:** `Items.SlotMachine` check 4 names Dash and Extra Jump instead of "a movement item" (Wall Kick is one
  now and is never the first item).
- **Tests run:** Movement (2), Items (2) and `Upgrades.ExtraJump`, while working and once before the commit: all pass.
- **PIE check** (the Strip, god mode): `gs.Item.Grant WallKick` three times (1, 2, 3 of 5 kicks), then an alley in Hearts
  (x 14,000, y −11,205 to −11,789: walls 5.8 m apart), jump pressed every 4 frames with no stick input (slomo 0.5, an
  editor script). The first try showed two problems: the three kicks went off one wall in 4 frames, and with no input the
  air braking (1,500 cm/s²) stopped each kick after about 3 m. With the 0.2 s gap and the 0.4 s carry: kicks 1, 2 and 3
  went off alternate walls about 1 s apart, the capsule's centre rose 5.4 m (1.3 to 6.7 m) and the player landed on the south building's roof.
- **Decided here, to confirm:**
  - "Within about 60 cm" is measured from the capsule's side; "steeper than 70°" from the ground.
  - Added to the prompt's rules: 0.2 s between kicks (a mashed button spent every kick on one wall at once) and 0.4 s with
    no air braking after a kick (with no stick input the air braking stopped a kick halfway across a 6 m alley). Both are
    in data.
  - The kick sets the jump's upward speed (not added to the current one), like the air jump.
  - The coyote window's ground jump comes before a kick.
  - Wall Kick is not one of the slot machines' first items (`FirstItemChoices` Dash and Extra Jump, as Prompt 79 said).
  - No assets of its own yet: the air jump's puff and sound.

### Prompt 81 — Wall Run
A new movement item, built like the items of Prompt 78 and in DA_ItemPool, so the slot machines give it.
- **The item** (`DA_Upgrade_WallRun`, a copy of Wall Kick's data): "Wall Run", "+{Value} s of wall run", `BaseValue` 0.5
  (× the rarity multiplier: Common 0.5, Rare 0.75, Epic 1, Legendary 1.5), not whole units, no limit, a movement item.
  Effect `GE_Upgrade_WallRun` (`UGSUpgradeEffect_WallRun`: additive on the new attribute `WallRunTime`). A run lasts
  `WallRunBaseTime` 1 s + WallRunTime when that is above 0: one Common grant 1.5 s, two 2.0 s. DA_ItemPool holds 10 items.
- **Starting a run** (`AGSCharacter::TickWallRun` → `TryStartWallRun`, every frame in the air while the item is held;
  numbers in `DA_PlayerMovementSettings`, Wall Run):
  - in the air (rising or falling; not dashing or sliding), the move input held within `WallRunMaxInputAngle` 50° of the
    run direction;
  - a wall steeper than `WallRunMinSteepness` 80° within `WallRunReach` 60 cm of the capsule's side (the same ray search as
    the wall kick, now `FindNearbyWall`: world geometry, not pawns or the map boundary);
  - "taller than 3 m": wall at every probe from 1.5 m below the capsule's centre to 1.5 m above (`WallRunMinWallHeight`);
  - a speed along the wall of at least `WallRunStartSpeedScale` 0.9 × the running speed;
  - not the wall the last run ended on (same component and instance, facing within 30°) until the player lands or kicks
    off another wall.
- **During the run:** the movement mode is Flying (no gravity; the anim instance plays the ground run cycle because the
  character isn't falling) and the flying speed cap is the kept speed. Each frame the velocity is set to the speed along
  the wall at the start (slide-hop speed included), a pull back to the starting distance from the wall and to the
  starting height. It follows a gently turning wall. The jump count is kept across the mode changes (the engine resets it
  when leaving Falling). The mesh leans `WallRunLeanAngle` 20° toward the wall from the feet (`WallRunLeanSpeed`
  120°/s in and out). The camera is unchanged. A `[jump] wall run N` log line.
- **It ends** (`EndWallRun`, back to Falling; Z speed at most 0) at the time, when the wall ends (a corner, a gap), when the
  last move's speed along the wall fell below `WallRunEndSpeedScale` 0.6 × running (something in the way), when the input
  is let go or turns back past 80°, on a dash, on the ground, or if something else changes the mode (death). The wall is
  then blocked as above.
- **Push-off** (`TryWallRunPushOff`, first in `Jump()`): away from the wall at the running speed
  (`WallRunPushAwaySpeedScale` 1) and up at the jump's speed (`WallRunPushZVelocity` 0 = JumpZVelocity), the speed along
  the wall kept; it ends the run and uses no Wall Kick and no air jump. The wall kick's puff and sound.
- **Debug:** `gs.Item.Grant WallRun [Rarity]`.
- **Test** `Movement.WallRun` (four checks, see `docs/reference/tests.md`). Measured: no item, no run (it fell 202 cm in
  0.5 s); one grant: 1.50 s ending on time, the height held exactly (0.0 cm), 895 cm/s along the wall against a running
  speed of 900; two: 2.00 s; the push-off set (900, −900, 800) and left the Wall Kicks, air jumps and jump count at 0.
  The first try measured 944 cm/s (+5%): Flying added the stick's acceleration up to its speed cap, which was 1.1 × the
  kept speed; the cap is now the kept speed.
- **Tests run:** Movement (3) and Items (2), while working and once before the commit: all pass. No test changed.
- **PIE check** (the Strip, god mode): `gs.Item.Grant WallRun` (1.5 s), 250 Bouncers spawned round the Diamonds corner
  tower (Tower C), then a start 4.5 m up beside its plaza face (x 3,785) moving along it at running speed with the input
  held. The run held 4.5 m along the face for 1.50 s ("Time"), about 13 m, then the player fell into the crowd.
  Screenshot: `Saved/Screenshots/Prompt81/WallRunTower.png` (the robber on the tower wall, leaning in, above the crowd).
- **Decided here, to confirm:**
  - The time: 1 s base + 0.5 s × the rarity multiplier per grant, so the first Common gives 1.5 s and a first Epic 2.0 s
    (as a weapon's first pick counts its multiplier − 1).
  - "Running speed or more" has 10% slack (0.9 × running along the wall), and the input may be up to 50° off the wall; once
    running, only letting go or turning back past 80° ends it on input.
  - "Taller than 3 m" is 3 m of wall around the character (1.5 m below and above its centre), so the run works high up a
    tower; walls steeper than 80° (the kick allows 70°).
  - The run starts on the way up too (any time in the air), and holds the height it started at.
  - "The same wall" is the same mesh (and instance) facing the same way, so the other face of a building is another wall.
  - Flying mode for the run, so the existing anim instances play the run cycle without an animation change; the lean
    tilts the whole mesh at the feet.
  - The push-off uses the wall kick's puff and sound.
