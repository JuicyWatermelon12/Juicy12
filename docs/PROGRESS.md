# BanditBaller — Progress

The current state only. Read it at the start of every session (CLAUDE.md imports it). After each prompt:
- add its entry at the end of **Recent entries**, and move the oldest of the three there to the end of
  `docs/progress/archive-m2d-2.md`;
- add its row to the step table in `docs/progress/archive.md`;
- update **Where it stands**, **Next up**, **Open issues** and **Decided (user)** here;
- update the reference file of anything it changes: `docs/reference/tests.md`, `tuning.md`, `commands.md`, `gas.md`.

Older entries, the step table and the full old status are in `docs/progress/` (index: `docs/progress/archive.md`).

## Where it stands

`main` after "Run log, automatic player and today's numbers" (Prompt 89), not pushed. Blocks M0–M2 (the run loop), M2b and M2c
(the level-up upgrades and the seven weapons) are done; **M2d** is under way. In M2d so far: the House theme (casino
security as the enemies, on-screen names Bouncer / Runner / Armed Guard), Blender placeholders, dodgeable enemy shots,
roll-over rounds with a breather every 10th, all eight enemy types (a crowd of up to 3,000 light guards plus up to 60
specials), the Strip as the run map, the pistol start with its animations, and from Prompt 70's design slide-hop chains
and ramp boost (71), fast levels (72), rerolls and Banish (73), the number cards (74), Fire Rate / Projectile Count /
Size on every weapon (75), Raise the Stakes (76), run cash with banking at the run's end (77), items (78: the seven
abilities moved off the cards onto items, plus Spiked Jacket) and the slot machines (79: five a run on the Strip, the
first gambling event and the only source of items; they end the cards-and-items block), then the new movement items:
Wall Kick (80), Wall Run (81), Momentum (82) and Trample (83): Prompt 70's design (71–83) is built; since Prompt 84 a dash
keeps the speed it began with. Prompt 85 added the second gambling event, three blackjack tables a run in Diamonds (the
item pick is now shared on DA_ItemPool; the Use input takes the nearest usable thing and has a gamepad button), and Prompt
86 the third, two bookies a run in Clubs whose bets pay items for meeting a timed challenge, and Prompt 87 the fourth,
a poker hand: eight cards across the Strip, five collected and handed in at Hearts for items, and Prompt 88 the fifth and
last, the roulette plaza: a spin in real time on the plaza's wheel that pays the pocket the player stands on when it
stops. The gambling games are done. The rebalance has begun (Prompt 89): every run writes a run log
(`Saved/RunLogs/`), an automatic player (`gs.Debug.AutoPlay`) plays runs by fixed rules, and today's game is measured in
`docs/balance/report-89.md` (its runs end in round 4 on average, at 2:04). The game starts in the hub
(`L_Hub_Graybox`); the Start Run portal opens the Strip (`L_Strip_Graybox`); the automation tests play in
`L_Town_Graybox`. Death shows the run summary, then returns to the hub. The build is clean. The full suite ran in
Prompt 88 (the end of the gambling games): 111 of 111 pass (443 s), with no test broken by an earlier prompt.

## Next up

Each step is its own prompt (CLAUDE.md: only do what the current prompt asks; these are suggestions until asked).
- **Next:** the user plays three runs (their run logs land in `Saved/RunLogs/`), then the retune against
  `docs/balance/report-89.md` and those logs (the targets: an average run reaches rounds 12–20; the automatic weapons do
  half the work by rounds 3–4 and about 75% by round 5; the first spin affordable by the end of round 1 and gambling a
  regular part of a run), measured again with the automatic player.
- **After the rebalance:** remaking the older engine-shape placeholders in Blender, and the M2d tests and checkpoint (its
  income numbers set the M3 prices).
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
- **Balance not done** (measured in Prompt 89, `docs/balance/report-89.md`): runs end in round 3–5 (the crowd outgrows the
  kills from round 3; rounds stop clearing and stack); the automatic weapons reach half the damage at round 4 but not 75%
  by round 5; damage taken with a full-XP build climbs to ~56/s at round 20; XP waits on the ground once rounds stop
  clearing; the first spin comes right after round 1 but later trips are cut short by the crowd. Health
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
  hearts and clubs); the screen's layout is built in C++ (no WBP to restyle in the designer yet); the Use input's gamepad
  button (D-pad up, Prompt 85) isn't shown on the prompt; machines block pawns but are not in the NavMesh (full
  enemies bump round them; the crowd's grid is
  built after they stand, so guards walk round them); the prices and odds are the prompt's first pass (no balance yet);
  slot cash won is not counted as "cash earned" (it is listed apart on the run summary); in PIE, Esc may stop the session
  before the screen sees it (use E).
- **Blackjack tables (Prompt 85):** no sound, no dealing animation (cards appear at once) and the dealer is a static mesh
  (he doesn't move or deal); the screen's layout is built in C++; the cards' suits are the font's symbols (hearts and
  diamonds draw as colour emoji); the prompt says "[E]" on a gamepad too; tables block pawns but are not in the NavMesh
  (as the machines: full enemies bump round them, the crowd's grid walks round); the prices and the one-step rarity raise
  are the prompt's first pass (no balance yet; a natural pays its item and twice the stake); a deal dropped by a new run
  loses its stakes; blackjack cash won isn't "cash earned" (listed apart on the run summary).
- **Bookies (Prompt 86):** no sound or animation (the figure is a static mesh); the item icons are the shared placeholder,
  so the offers read by name; the screen's layout is built in C++; the tracker and pop-up are this widget's own (not
  WBP_HUD); the challenges' numbers and stakes are the prompt's first pass (no balance; Body count's 10 kills is easy in a
  crowd, Headhunter waits for specials); Hands off and Body count count kills by any source of the player's; the prompt
  says "[E]" on a gamepad too; booths block pawns but are not in the NavMesh (as the machines and tables).
- **The poker hand (Prompt 87):** the card's rank is the default lit text (darker than the glowing face at night) and at the
  default camera distance a 60 cm card reads small (clear from about 3 m, in the aim view); no sound or animation for a
  pick-up, a swap or a hand-in; the screens' layouts are built in C++; the hand-in dealer is the blackjack dealer's mesh;
  a card can lie behind a car or a planter (spots are open ground, but the Strip's props were not checked against them);
  the prize numbers are the prompt's first pass; the prompt says "[E]" on a gamepad too.
- **The roulette plaza (Prompt 88):**
  - No sound and no ball on the wheel: the light is a frame and a point light that jump pocket to pocket.
  - The wheel's pockets are flat, so standing on a fret between two pockets counts as the nearer pocket by angle.
  - The light's pool is bright up close and can wash out the pocket's colour under it.
  - The tracker and pop-up are this widget's own (not WBP_HUD). The pop-up can overlap the bookie's if both end at once.
  - The price and the prizes are the prompt's first pass (no balance). The jackpot is 1 in 37 for a player who guesses
    the pocket, so standing on a colour is the usual play.
  - The crowd keeps attacking during the spin (by design), but the plaza has no cover.
  - The prompt says "[E]" on a gamepad too. The post is not in the NavMesh (as the other events).
- **Run log and the automatic player (Prompt 89):**
  - The automatic player never steers for drops (only the magnet and the clears' vacuum bring them), so its levels run
    behind a player who walks into the piles.
  - Its slot trips start and stop every 0.5 s while guards come and go within 10 m (a `[autoplay]` line each).
  - The same seed gives a similar run but different cards: the card offers share the run stream with kills and drops.
  - It runs on the server's local player only (`TODO(co-op)`).
  - The run log's cost wasn't profiled: it builds a few KB of text at each round clear and samples every 0.5 s.
  - Automation tests write their logs to `Saved/RunLogs/Tests/`, which is never cleaned.
  - A death's log is written a frame after the death, so a crash in that frame loses the death (the last clear's log stays).
  - Engine cheats show only by their state: time dilation, ghost (no collision). The engine's own `god` does nothing
    here (GAS ignores it).
  - `Balance.RunLog` reads `gs.Debug.AutoPlay` as "off by default", so it fails if the editor session left the cvar on.
- **Other:** a crash mid-run loses that run's cash (it is banked only when the run ends; profile version 1 only); XP totals are
  int32 (about level 11,960); `gs.Round.Set` / `gs.Run.Seed` still work in GameOver; Dash charges spent before a
  `gs.Run.Seed` restart keep recharging; unused assets kept (`GE_FullHeal`, DT_Waves, `SM_PoliceCap`, `SM_PoliceBaton`,
  `M_Enemy_PatrolOfficer`); log lines say "light cops" and use code names; the Blender add-on is protocol 17 against the
  server's 18; the `C4701` warning in `GSSpawnLocationFinder.cpp`; template code (`Content/ThirdPerson`, `Variant_*`,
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
- **Blackjack tables** (Prompt 85): three a run on Diamonds event spots no slot machine uses; three stakes from run cash
  ($150 / $400 / $1,000, +20% a deal of that stake at that table; a split or a double costs the stake again, no raise); a
  fresh fair deck each deal (Luck never touches the cards); the dealer stands on every 17; a win one item (a doubled win
  two), its rarity a slot spin's at the same stake raised one step; a natural the item and the stake back doubled; a push
  the stake back; a deal can't be left half-played. The item pick is shared by every gambling game; E (or gamepad D-pad
  up) uses the nearest usable thing.
- **Bookies** (Prompt 86): two a run on Clubs event spots no other event uses; three bets at once (easy / medium / hard:
  a Rare, an Epic, a Legendary item from the shared pick; $150 / $400 / $1,000 from run cash, +20% per bet at that bookie),
  three different challenges (Body count, Untouchable, Headhunter from round 5, Speed, Hands off; numbers in data), kept
  until one is taken and rolled again when it is over; one bet at a time in the whole run; a won bet gives the item at
  once, a lost one (time out, the condition broken, death) loses the stake; the bet's timer stops while the game is paused.
- **The poker hand** (Prompt 87): eight cards a deal, two per suit quarter, from one deck on the run stream, on spots no other
  event uses; picked up only with E (never by touch or pull); at most five held, a sixth swaps one out (the dropped card
  stays there); two hand-in places in Hearts; prizes from high card (one Common) to a straight flush (two Legendaries),
  an ace high or low in a straight; after a hand-in, an empty hand and a new deal; no stake.
- **The roulette plaza** (Prompt 88): the plaza's 40 m wheel, played in real time (no pause, the fight goes on); "[E] Spin
  the wheel: $1,000" at its centre, +20% per spin, one spin at a time; the winner rolled on the run stream, every pocket
  equally likely, not shown; a light runs round the pockets for about 10 s, slowing, and stops on it (the wheel doesn't
  turn); the pocket under the player (up to 3 m up) pays: the winner itself five Legendaries (instead of the colour win),
  another pocket of its colour three items of Epic or better (the slot High bet's weights with Luck), anything else
  nothing (green pays only on green); a pause stops the spin.
- **The rebalance** (Prompt 89): it starts with measuring (a run log in every build, an automatic player, a report);
  the targets are an average run reaching rounds 12–20, the automatic weapons doing half the work by rounds 3–4 and
  about 75% by round 5, the first spin affordable by the end of round 1 and gambling a regular part of a run. The retune
  follows the report and three runs the user plays.
- **Still open:** more `DA_LevelRewards` entries.

## Recent entries

The last three prompts' entries. Older ones: `docs/progress/` (search them).

### Prompt 87 — The poker hand
The fourth gambling event in a run: playing cards lie across the Strip, the player collects five and hands them in at
Hearts for a prize. No stake. It follows the other events (event spots, the run stream, E, the shared item pick).
- **The cards** (`AGSGameMode::DealPokerCards`, at `StartRun` after the hand-in places and after every hand-in): two cards
  in each suit quarter (8), the top of one fresh 52-card deck shuffled on the run stream, on event spots no other event uses
  (`PickFreeInQuarter`); the same seed, the same deal. A card (`AGSPokerCard`, `BP_GSPokerCard`): a Blender placeholder
  `SM_PokerCard` (42 × 60 cm, white with a red frame) standing face up 80 cm off the ground and turning 30°/s; each face
  shows the rank as text and the suit (`SM_PokerPipHearts` / `Diamonds` / `Clubs` / `Spades`), red or black; a thin, 6 m
  warm-white neon column above it (the other events': 50 cm, 16 m) and a small light.
- **Picking up:** never by touching (no collision, no pickup, no pull): a card is an `IGSUsable`; within 2.5 m the prompt
  names it ("[E] Pick up the 9 of hearts") and E takes it (`AGSPlayerController::UsePokerCard` → `PickUpPokerCard`). At
  most five (`HandSize`). With five held, E on another card ("[E] Swap in ...") opens the swap screen (paused): the new card,
  the five held and under each what the hand becomes without it; a card (1–5) drops it and the dropped card lies where the
  new one was (`SwapPokerCard`); E or Esc backs out, nothing changes. The hand (`UGSPokerHandComponent` on the
  PlayerState) shows on the HUD as five card slots with the best hand so far (bottom left, in a run with the poker hand).
- **Handing in:** two hand-in places (`AGSPokerHandIn`, `BP_GSPokerHandIn`) on Hearts spots no other event uses: a small card
  table (`SM_PokerTable`) with a static dealer (`SM_BlackjackDealer` reused), under a tall orange neon column with a turning
  heart. "[E] Hand in your cards" shows only with five held (`IsInUseRange`); the screen (paused) shows the hand, its name
  and the prize; Confirm (Enter, Space, gamepad A) gives it (`HandInPokerHand`): items by `PickPrize` at the prize's rarity
  (`DA_PokerSettings` Prizes: high card one Common, a pair one Rare, two pair or trips one Epic, a straight or a flush one
  Legendary, a full house, quads or a straight flush two Legendaries), then the hand is empty, every card on the map goes
  and eight new ones are dealt. An ace is high or low in a straight (`GSPoker::EvaluateHand`, `Casino/GSPoker.h`).
- **Run state:** the cards, the hand and the deals belong to the run: `StartRun` empties the hand and deals anew. Death closes
  a poker screen. All four casino screens share one check (`AGSPlayerState::IsAnyCasinoScreenOpen`): one at a time.
- **Run stats and summary:** hands handed in and the best hand (`RecordPokerHandIn`, `gs.Run.Stats`); WBP_RunSummary has a
  **Poker** row (`PokerValue`: "1 hand, best: Two pair") after Bookie.
- **Debug:** `gs.Poker.Show`, `gs.Poker.Give <card>`, `gs.Poker.HandIn`.
- **Test** `Casino.PokerHand` (five checks, see `docs/reference/tests.md`). Measured: seed 8701 dealt 6♣ 4♠ (Clubs), K♦ 6♦
  (Spades), 8♥ 3♣ (Hearts), A♦ 8♣ (Diamonds), the same again for 8701, two hand-ins on free Hearts spots; standing on the
  6♣ 0.4 s left it there, Use took it; the swap screen opened (paused) for the K♦, backing out changed nothing, dropping the
  2♠ left it on the ground in the K♦'s place; the eleven sample hands named and priced right (A-2-3-4-5 and 10-J-Q-K-A
  straights); a full house gave two Legendaries (Dash, Floating Shield), an empty hand and eight new cards.
- **Tests run:** the Casino tests (3), the Items tests (4) and `Economy.CashPickups`, while working and once before the
  commit: all pass. No test changed.
- **PIE check** (the Strip, seed 1155264957, god mode, round held): the deal put two cards in each quarter and the
  hand-ins at (2500, −8500) and (6100, −19000). At the 9♥ the prompt read "[E] Pick up the 9 of hearts" and the card's 9
  and heart were readable from about 3 m (aim view); E picked up the 9♥, 4♦, 4♥, 9♣ and 8♠ (the HUD: one pair, then
  two pair). E on the J♠ with five held opened the swap screen (paused) showing each drop's result; key 5 dropped the
  8♠, which then lay where the J♠ had been (unpaused). At Hand-in 1, "[E] Hand in your cards" opened the screen: "TWO
  PAIR, Prize: one Epic item"; Enter gave an Epic Extra Jump, emptied the hand and dealt eight new cards; E left
  (unpaused). The hand-in screen first greyed the cards (disabled buttons) and wrapped the prize line narrowly: fixed.
  Screenshots: `Saved/Screenshots/Prompt87/PokerCard.png` and `PokerSwap.png`.
- **Decided here, to confirm:**
  - The cards are dealt after the other events' places (machines, tables, bookies, then the hand-ins), so they never share
    a spot; a new deal may use the spots the last deal's cards stood on.
  - With five held the prompt says "[E] Swap in the …" instead of "Pick up".
  - The HUD hand shows only in a run with the poker hand (the Strip) or while cards are held, bottom left above health.
  - The hand-in screen stays open after Confirm to show what was won, until E or Esc.
  - A prize item that can't be given (every item at its limit) pays $300 run cash instead.
  - The hand-in dealer is the blackjack dealer's mesh reused; the hand-in heart is the hearts pip scaled ×10.
  - A card's rank is a text component (not a mesh), and it is the default lit text material, so it reads darker than the
    glowing card face at night.

### Prompt 88 — The roulette plaza
The fifth and last gambling event in a run: the Strip's 40 m roulette wheel (scenery since Prompt 67) becomes a game
played in real time. The game never pauses for it and the fight goes on. It follows the other events (E, run cash, the
run stream, the shared item pick).
- **Where** (`AGSGameMode::PlaceRouletteWheel`, at `StartRun` after the poker deal): the bet (`AGSRouletteWheel`,
  `BP_GSRouletteWheel`; `DA_RouletteSettings` on BP_GSGameMode) goes on the map's static mesh actor showing the settings'
  `WheelMesh` (`SM_RouletteWheel`), at its place and yaw. A map without the wheel has no roulette (the town; tests place one
  with `PlaceRouletteWheelAt`). Placing rolls nothing, so the other events' seeds are unchanged.
- **The post** (Blender, `Casino.blend`): `SM_RoulettePost` (a black octagonal post with gold trim and a red glowing dome
  button, 1.2 m, 126 triangles) on the wheel's hub. A red neon column (`SM_SlotBeacon` with `MI_Roulette_Neon`) rises from it,
  with an ivory ball (`SM_RouletteBall`, 80 triangles) circling its top, and a red light. New materials `MI_Roulette_Post`,
  `_Button`, `_Neon`, `_Ball` and `_PocketLight`.
- **A spin** (`AGSGameMode::StartRouletteSpin` → `AGSRouletteWheel::StartSpin`):
  - "[E] Spin the wheel: $1,000" shows within 2.5 m of the post; it is greyed with "not enough run cash" when you can't pay.
  - The price comes from run cash and rises 20% per spin. One spin at a time; the post isn't usable while one runs.
  - The winning pocket is rolled on the run stream at once (every pocket equally likely) and isn't shown.
  - A light runs round the pockets for `SpinDuration` 10 s of game time, fast at first and slowing (position
    1 − (1 − t)³ over 4 laps plus the way to the winner), and stops on the winner. The light is `SM_RoulettePocketLight`, a
    glowing frame round one pocket, plus a point light, turned to the lit pocket. The winner flashes for 4 s.
  - The wheel itself doesn't turn. A level-up or another event's screen pauses the spin with the rest of the game (the
    actor ticks in game time).
  - The HUD shows a tracker at the top middle: "ROULETTE / Stand on red or black", the pocket under the player
    ("You: 32 RED" or "You: off the wheel") and the time left.
- **The pockets** (`DA_RouletteSettings`):
  - The 37 numbers in the European order, the first centred on the wheel's +X, each next one 360/37° further at a
    smaller yaw (as `SM_RouletteWheel` was modelled).
  - The ring runs 8 to 19.5 m from the centre. The player's pocket is the one under their feet, at most 3 m above the
    wheel. The hub, the wooden cone, beyond the rim or higher is no pocket.
- **Payouts** (`FinishSpin`, items by `UGSItemPool::PickPrize` and `GrantItem`, source "Roulette"):
  - On the winning pocket: five Legendary items (the jackpot), in place of the colour win.
  - On another pocket of the winning colour: three items, each rolled at DA_SlotMachineSettings' High bet weights with
    Luck (Epic 80 / Legendary 20), never below Epic.
  - Anywhere else: nothing. When green wins, only standing on green wins.
  - A pop-up (6 s, real time) shows the winning pocket and what it gave, or "NOTHING (you were on 4 red / off the wheel)".
- **Run stats and summary:** spins, cash staked and items won (`RecordRouletteSpin` / `RecordRouletteResult`, `gs.Run.Stats`).
  WBP_RunSummary has a **Roulette** row (`RouletteValue`) after Poker.
- **Debug:**
  - `gs.Roulette.Show` names the pocket under the player, the next price and a running spin (the lit pocket and the winner).
  - `gs.Roulette.Spin [pocket]` starts a spin from anywhere, paid as at the post; the pocket is the number on the wheel and
    sets the winner.
- **Test** `Casino.Roulette` (four checks, see `docs/reference/tests.md`), on a wheel it places at the player's feet in the
  town with 1 s spins. Measured:
  - A spin took $1,000 (run cash $20,000 → $19,000), the next cost $1,200, and a second spin while one ran was refused.
  - 32 red won with the player on 21 red: an Epic Dash, an Epic Powder Keg and an Epic Piercing Rounds.
  - 17 black won with the player on 17: five Legendaries (Second Wind, Trample ×2, Piercing Rounds ×2), no colour win.
  - Each of these gave nothing: 32 red winning with the player on 15 black, 19 red with the player on 0 green, 32 red
    with the player 3 m beyond the rim.
  - 4 m over 5 red is no pocket; 2 m over it is 5 red.
  - Stats: 5 spins, $7,442 staked, 8 items.
- **Tests run:** `Casino.Roulette` while working. Before the commit the **full suite** (this prompt ends the gambling games)
  ran: **111 of 111 pass** (443 s). No test changed: none was broken by an earlier prompt.
- **PIE check** (the Strip, god mode, round held):
  - The bet stood on the plaza wheel at (0, 0). Standing where the code puts 17, the printed 17 black was under the player
    (seen from above), so the pocket order and direction match the model.
  - At the post: "[E] Spin the wheel: $1,000". E took $1,000; on 32 red the tracker read "You: 32 RED, 8.5 s left" while
    the light ran round.
  - It stopped on 8 black: "8 BLACK — NOTHING (you were on 32 red)".
  - E again ($1,200) and off the wheel at 25 m: 0 green won, "NOTHING (you were off the wheel)", and the green pocket
    flashed.
  - `gs.Roulette.Spin 32` with the player on 21 red: "32 RED — RED WINS! EPIC DASH, EPIC LEECH, EPIC LEECH".
  - An earlier random spin on 32 red stopped on 36 red and gave three Epics.
  - Run stats counted the spins and the cash. The light's pool was first too dim from across the wheel; the point light
    was raised to 200,000 (radius 15 m).
  - Screenshot: `Saved/Screenshots/Prompt88/RouletteLight.png`.
- **Decided here, to confirm:**
  - The bet sits on whatever static mesh actor shows `SM_RouletteWheel` and takes its place and yaw, so the scenery and
    `Tools/Strip/build_strip.py` are unchanged.
  - The post stands on the hub dome. The spin is started within 2.5 m of the wheel's centre; the post blocks pawns; the
    column rises from the back of the post's top (the button glows at its front).
  - The light jumps pocket to pocket (a chase light): 4 laps plus the way to the winner over 10 s, slowing as
    1 − (1 − t)³.
  - The light is a glowing frame round the pocket (the pocket's colour stays visible) and a point light above it. It shows
    only during a spin and the 4 s of flashing, then goes out until the next spin.
  - A new spin may start while the last winner still flashes.
  - "On a pocket" means the feet (capsule bottom) between 8 and 19.5 m from the centre and up to 3 m above the wheel.
    Jumping counts if under 3 m.
  - Only the player who paid is paid (single player; `TODO(co-op)`). A dead bettor gets nothing; a new run removes the
    wheel and drops its spin (the stake is lost).
  - The colour win's items roll the slot High bet's weights (Epic 80 / Legendary 20, Luck on both), clamped to at least
    Epic in case those weights change.
  - A prize item that can't be given (every item at its limit) pays the spin's price in run cash per item.
  - Starting a spin is refused while a casino screen or a level-up offer is open, or after death.
  - The HUD tracker sits at the top middle under the round banner, with a live "You: 17 BLACK" line. The result pop-up
    sits in the upper middle, below the bookie's.

### Prompt 89 — Run log, automatic player and today's numbers
The first step of the rebalance: measuring. No tuning value and no rule changed.
- **The run log** (always on, every build; `AGSGameMode::WriteRunLog`, the text in `Core/GSRunLog.cpp`):
  - One file per run: `Saved/RunLogs/RunLog_<date>_<time>_seed<N>.txt` (automation tests: `Saved/RunLogs/Tests/`).
  - It is rewritten at every round clear (with the profile save), and written for good when the run ends: a death
    (a frame later, so the killing hit is counted), a restart in place (`gs.Run.Seed`), leaving for the hub, the end of
    PIE or quitting.
  - Head: date, seed, map, "Played by" (the player, the automatic player, or both with its share of the time), "CHEATS
    USED: …" or "none", how it ended.
  - Summary: round reached, rounds cleared, time, level, kills (guards and specials), cash earned / spent / banked,
    weapons with power and picks, every card with its picks by rarity, items held, each gambling game (uses, stakes,
    cash back, items), damage dealt by source with the gun's and the automatic weapons' shares, kills by source, damage
    taken by who dealt it, shield blocks, healing by source.
  - The end: damage taken in the last 5 s by source, Health across them, guards and specials within 5 m at death, the
    rounds open.
  - A block per round started:
    - start and clear (or open);
    - the crowd and the specials by type (as bought: `FGSRoundWave::SpecialsByType`);
    - kills of guards and specials, and kills by source;
    - damage dealt by source with the shares;
    - damage taken by source and shield blocks;
    - the lowest Health and the Health at its end, healing by source (orbs, level-ups, Regen, Leech);
    - the level at its end and the cards picked (name, rarity);
    - cash collected and the bonus, run cash at its end;
    - the gambles (game, stake, result) and the items won (name, rarity, game).
  - A row every 30 s (round, guards and specials alive, kills, damage dealt and taken, Health, level, run cash), and a
    round table (one line per round) for comparing runs.
- **The counting** (in `UGSRunStats` beside the old): kills by the killing blow's source (`FGSKillSourceScope`, set by
  `UGSAttributeSet` around the Health change and by `UGSCrowdSubsystem::DamageCop` around a guard's death); damage taken by
  who dealt it ("crowd touch", a special's on-screen name, "other": `AGSGameMode::DescribeDamageTakenSource`); healing by
  source; shield blocks; cards (`UGSUpgradeComponent::ChooseUpgrade`), items (`UGSItemComponent::GrantItem`) and gambles
  (inside the casino `Record*` calls) per round; the 30 s rows and the last seconds' hits and Health (sampled every 0.5 s
  of game time).
- **Cheats:** every play-changing `gs.*` command (`GSRunLog::GetCheatName`, called in `ExecuteDebugCommand`), the debug
  statics tests and Python use (god mode on, kill-all, spawn, grants, weapons, attributes), and states checked every 0.5 s
  (god mode, `gs.Round.Pause`, time dilation, `gs.Crowd.Hold`, ghost, `gs.Wave.MaxAlive`, `gs.Cash.Lifetime`, and
  `gs.Debug.AutoFire` / `gs.Debug.AutoPickUpgrades` without the automatic player).
- **The automatic player** (`gs.Debug.AutoPlay`, a cvar, 0 by default; `FGSAutoPlay` in `Core/GSAutoPlay.h`, ticked by
  `AGSPlayerController::PlayerTick`). What it does, exactly:
  - **Moving:** it loops through 12 points on a 26 m circle round the roulette wheel (on a map without one, round where
    it started), walking the NavMesh path to the next point.
    - 6 or more guards within 15 m push it away from their (distance-weighted) centre.
    - When that centre is in front of it within 10 m, it turns round the loop the other way (at most every 3 s).
    - Stuck for 1.5 s, it goes on to the next point.
    - It never slides, hops, jumps or dashes, and never steers for drops.
  - **Shooting:** every 0.1 s it re-chooses the nearest enemy, a guard or a special, within the gun's range (at most
    80 m). It checks its 16 nearest for a clear line from the camera and aims at that target's centre. It presses fire
    every frame it has a target, and reload when the magazine is empty.
  - **Cards:** offers by the existing auto-pick rule: a new weapon while a slot is free, else an owned weapon, else the
    rarest card. An all-Common offer with no weapon is rerolled first while rerolls last.
  - **Slot machines (mode 1):** every 0.5 s, if it can pay the low bet at the nearest machine and no enemy is within
    10 m, it walks there. On the way an enemy within 10 m (or 1.5 s stuck) calls the trip off. In use range it opens the
    machine, spins the low bet once and closes it (the game is paused only within that frame). No other game.
  - **Mode 2:** no gambling, and level-up offers are dropped (a fixed build, for Part B).
  - It uses no randomness of its own. The same seed gives a similar run (seed 8911 twice: round 4 both times, 2:11 and
    1:55), but different cards, since the card offers share the run stream with kills and drops.
  - Its logs say "Played by: the automatic player (gs.Debug.AutoPlay)", with no cheat.
- **Measuring aids:** `gs.Balance.StandardRound <N> [S]` (the standard build, MaxHealth 10,000,000 as god mode that still
  counts damage, round N, a window) and `gs.Balance.Window [S]` (a `[balance]` line: kills and arrivals a second, alive
  at the end, damage taken by source, damage dealt and shares).
- **Today's numbers** (`docs/balance/report-89.md`; the Strip, real time, the editor's throttling off):
  - **Part A**, five automatic runs (seeds 8911–8915), no cheats:
    - rounds 4, 5, 3, 3, 5 (mean 4.0), 2:11 / 2:41 / 1:30 / 1:20 / 2:38 (mean 2:04);
    - levels 8–15, 198–526 kills;
    - deaths with 5–13 guards within 5 m, crowd touch most of the last 5 s's damage in 4 of 5.
  - **Part A per round:**
    - rounds 1–3 clear in 30 / 53 / 63 s on average (rounds 4 and 5 never cleared);
    - kills 1.7 / 2.0 / 2.7 / 2.8 / 1.9 a second;
    - the gun's share 100 / 79 / 53 / 48 / 44%;
    - damage taken 0 / 1.0 / 3.8 / 5.1 / 14.5 a second, 60–90% crowd touch, the rest Armed Guards.
  - **Part A, gambling:** every run spun first right after round 1's clear; 1–6 spins a run; 21 of 35 slot trips were
    called off by a guard within 10 m.
  - **Part B**, the standard build with god mode, 60 s from rounds 5 / 10 / 15 / 20 / 30 (the build has levels
    13 / 29 / 47 / 68 / 115):
    - kills 4.9 / 9.0 / 15.6 / 31.1 / 70.5 a second, against guards arriving at 7.9 / 11.9 / 36.5 / 41.5 / 93.9;
    - guards alive at the end 187 / 183 / 1,266 / 653 / 1,492;
    - damage it would have taken 2.4 / 5.5 / 13.0 / 55.9 / 89.8 a second (specials two thirds of it from round 20);
    - the gun's share 47 / 20 / 9 / 3 / 2%, with Dynamite most of the rest.
  - **Part C**, the money: guards flat at $1 pay $50 in round 1, and with the base bonus $70 by its end (no low spin).
    - The combo (×2) and a perfect clear make it about $143, which is what Part A measured.
    - By the end of round 5: $850 flat (5 low spins), about $1,600 with the combo (9 spins).
    - By the end of round 10: $2,950 flat (15 spins), about $5,700 with the combo (25).
  - **Read in plain words** (the report's last section):
    - The automatic player is a fair stand-in for today's run, a little weaker than the user.
    - The crowd outgrows the killing from round 3.
    - The automatic weapons reach half the damage at round 4, not 75% at round 5.
    - The later rounds' damage is a wall.
    - Levels stall once rounds stop clearing.
    - The first spin is nearly on target, but the crowd keeps the player from the machines after that.
- **Test** `Balance.RunLog` (four checks, `docs/reference/tests.md`).
- **Tests run:** the Balance tests (2), the Run tests (4) and `Round.CrowdClear`, while working and once before the commit:
  all pass. No existing test changed.
  - In the last run `Balance.RunLog` first failed because Part B had left `gs.Debug.AutoPlay` at 2 in the editor. With it
    back at 0 it passes.
- **PIE check:** the automatic player on the Strip (seed 1146694118):
  - it looped the plaza, shot and made combos of 100+;
  - it took the first card offers by the rule and made slot trips (called off with guards near, four spins);
  - it died in round 5 at 2:47;
  - the log read as above.
  - Its first round block listed one Armed Guard of two (the queue was read after the first spawn). Fixed: the specials
    are counted as bought.
  - The `[balance]` line's label printed garbled because clearing its timer freed the lambda mid-call. Fixed, and Part B
    measured again after the fix.
- **Decided here, to confirm:**
  - Light guards and specials are told apart in kills; "guards" in the per-round crowd size are the light guards only.
  - Damage taken, shield blocks and healing count for every round open at the time (as damage taken always did), so
    overlapping rounds share them. Orb healing in the log is counted that way too, not by the orb's round.
  - Specials are named by their on-screen names in the log ("Armed Guard"); kills and damage by the code's source names
    ("rifle/pistol").
  - The run log is written by the run's GameMode only, so the hub has none. Logs from automation tests go to
    `Saved/RunLogs/Tests/`.
  - "Cash spent" is all run cash spent (every casino stake). Slot cash won back is listed apart, not as cash earned.
  - The automatic player's loop is round the plaza (26 m), the open ground at the run's start. Its constants are in code
    (a measuring aid, not tuning).
  - `gs.Debug.AutoPickUpgrades` and `gs.Debug.AutoFire` count as cheats when a person plays, not with the automatic
    player. `gs.Run.Seed`, travel, showing / listing commands and `gs.Balance.Window` aren't cheats. `gs.God` counts
    only when it turns on.
  - Part B:
    - "Every guard up to that round" is the guards of rounds 1 to N − 1 (the level when round N starts), at the types'
      middle shares, with no XP Gain, and without the specials' XP.
    - The weapons get a third of the picks, rounded, at least one each.
    - The number cards are all 14 Stat Boosts in the pool, Raise the Stakes included.
    - All picks are Common.
    - God mode is a 10,000,000 health pool so the damage is counted.
    - The round rolls over as usual during the 60 s.
    - The automatic player plays it without gambling.
  - Part A and B ran in real time (no time dilation), so no speed-up check was needed. The five runs and the two passes
    of Part B took about 25 minutes.
