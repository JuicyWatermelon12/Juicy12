# BanditBaller

Read @docs/PROGRESS.md at the start of every session: the current state, Next up, the open issues and the last three
prompts' entries. After finishing any prompt, add its entry and update it as its first lines say (the oldest entry
moves to the archive, the prompt's row goes into the step table, and the reference files it touched are updated).

## Where to look
Read these on demand (open or grep them); never import them with @.
- `docs/reference/tuning.md`: the tuning values. Read before changing a tuned value; update it after.
- `docs/reference/tests.md`: every automation test and what it checks. Read before changing or adding a test; update its
  row after.
- `docs/reference/commands.md`: the console commands and cvars (`gs.*`, debug execs, MCP toolset tools). Update it when
  adding or changing one.
- `docs/reference/gas.md`: attributes, gameplay tags, gameplay effects and abilities. Update it when adding one.
- `docs/reference/environment.md`: how this machine, the editor, PIE and the MCP tools behave (frame timing, editor
  Python, screenshots, Smart App Control, the MSIX app). Read before measuring or scripting the editor.
- `docs/reference/coop.md`: the M6 co-op plan and today's co-op gaps.
- `docs/balance/`: the balance reports (`report-89.md`: today's numbers from the automatic player, Prompt 89).
- `docs/progress/archive.md` and its parts: every older prompt entry, the design updates and the step table. Search
  them (grep) to see how and why something was built.

## The game
Third-person roguelike shooter built around gambling: **the House** ("The House always wins"). The player is the
robber, out to get all the cash; the enemies are **the House's casino security**. It plays with rounds, a crowd of
light guards and automatic weapons; **gambling events in the run are the highlight**. The project and code names
(BanditBaller, `GS`) stay. **Single-player first**; 2–4 player listen-server co-op is **M6**.
- **Hub:** the game starts in the safe **Market District**, the Black Market (shop + casino), `L_Hub_Graybox`
  (`AGSHubGameMode`; the startup map). The "Start Run" portal (`AGSStartRunPortal`) opens the run map and the run starts
  when it loads. The hub's gambling is where money is made.
- **Run map: the Strip**, `L_Strip_Graybox`: a neon casino strip at night, 400 × 400 m, a 100 m ceiling, two boulevards
  crossing at a round plaza with a roulette wheel (the run starts beside it), four quarters with their own colour and
  suit (**Diamonds** NE, **Hearts** NW, **Clubs** SE, **Spades** SW), towers through the ceiling, low buildings with roof
  ramps, 52 event spots (`AGSEventSpot`). The 300 × 300 m `L_Town_Graybox` is only the automation tests' map.
- **Events in a run**: they pay mostly in items. Built: the **slot machines** (Prompt 79), the **blackjack tables** in Diamonds
  (Prompt 85), the **bookies** in Clubs (Prompt 86), the **poker hand** (Prompt 87: cards across the map, handed in at
  Hearts) and the **roulette plaza** (Prompt 88: a real-time spin on the plaza's wheel; see all five below). Every gambling game picks its prize items with `UGSItemPool::PickPrize` (the rules on
  `DA_ItemPool`), and the Use input (E, gamepad D-pad up; `IGSUsable`, `UGSUseSubsystem`, `AGSPlayerController::TryUse`)
  uses the nearest usable thing in reach; a game's prompt shows only while it is that nearest one.
- **Run:** PreRound (round 1's 3 s countdown) → Combat, where rounds roll over (a 10 s Breather after every 10th) … until
  the player dies (GameOver) → run summary → back to the hub. No hub visits during a run. The next round starts when the
  newest has 10% of its light guards left or 45 s after it started (`DA_RoundSettings`); a round's enemies arrive evenly
  over 20 s; a round clears when its last light guard is dead (its specials stay and fight): a bonus pop-up, its
  pickups fly in, the profile saves. Level-ups pause for the card pick.
- **Enemies:** eight types that unlock by round. **Light guards** (the crowd: Bouncers, and Runners from round 4 at
  20–30%): 50 in round 1, 500 in 10, 1,500 in 20, 3,000 from 30 (× Raise the Stakes), at most 3,000 alive. **Specials**
  are full enemy characters bought each round with the light guards ÷ 25: the Armed Guard (round 2), Shield (6),
  Grenadier (8), Heavy (10), Sniper (12), Drone (14, flies); at most 60 alive, at most half ranged, per-type limits.
  Ranged enemies fire visible, dodgeable projectiles (no hit-scan). Every House enemy carries the House's red and a
  glowing part. How each was built: the archive (Prompts 57–66e); numbers: `docs/reference/tuning.md`.
- **Top priority (user, Prompt 61f): 3,000 enemies on screen at once.** Done by the crowd (see **Crowd**); about 5,000 is
  this PC's limit in combat.
- **Playthrough progression** (the profile, kept across runs and deaths): cash, owned items and the gear loadout (M3).
  Owned things are active or usable from the start of the next run by item type: **usable items** are bought again to
  restock and used up in a run; **gear** is bought once and goes in a hub loadout slot. The **shop is static** (a fixed
  catalogue, never random). Casino prizes are owned items; casino bets risk **cash only**.
- **Prestige** (later milestone): an optional reset of cash and everything bought or won, for bonuses from the
  playthrough's total cash earned. Only prestige rewards survive it.
- **Per-run progression** (reset on death): XP (from pickups, not on the kill), level, level-up upgrades.
  - A run (and the hub) starts with the pistol only (slot 1; slot 2 empty, `StartingWeapons` on `BP_GSCharacter`;
    `gs.GiveWeapon Rifle` fills it; the M3 loadout will). The pistol is held, aimed, fired and reloaded with the mannequin
    pistol animations (`UGSWeaponAnimInstance`, a C++ anim instance playing `DA_PistolAnims`); a gun without an anim set
    keeps `ABP_Unarmed`.
  - Movement from the start: running, the slide, one jump, slide-hop chains (up to `MaxChainSpeed`) and ramp boost. The
    dash, air jumps, wall kicks and wall runs are earned (the Dash and Extra Jump items, Prompt 78; Wall Kick, Prompt
    80; Wall Run, Prompt 81).
  - Levels are endless: 10 XP for level 2, then +5 per level; each level +2 MaxHealth, a 10% heal and one card offer.
  - **The design of Prompt 70** (archive: **Design update — movement, fast levels and items (2026-12-02)**; where
    older text differs, it is right; built in Prompts 71–83): level-up cards are numbers that make the player
    stronger; moves and abilities become **items** won from slot machines (Dash, Extra Jump, Wall Kick, Wall Run,
    Momentum, Trample, Floating Shield, Piercing Rounds, Leech, Powder Keg, Second Wind, Spiked Jacket; limits per item;
    the first item of a run is Dash or Extra Jump). Run cash pays for the slot machines; what is left is banked (built in Prompt 77).
  - **Cards** (21 in `DA_UpgradePool`; since Prompt 78 no ability is a card):
    - **Stat Boosts:** Damage, Fire Rate (every automatic weapon too), Move Speed, Magnet, Loaded Dice, XP Gain, Max
      Health, Regen, Armor, Luck, Sticky Fingers, Projectile Count, Size, Raise the Stakes. Move Speed, Magnet and XP Gain
      get 2% less likely per pick (at least a fifth of the start). Reload Speed and Bigger Mags are assets out of the pool.
    - **Weapons** (automatic attacks): Floating Gun, Razor Cards, Barbed Wire, Dynamite, Lucky Coin, Molotov, Tomahawk;
      at most 3 per run; the rifle and pistol aren't part of this.
  - **Items** (Prompt 78; 12 in `DA_ItemPool`): won in a run from the slot machines (Prompt 79; `gs.Item.Grant` for
    debug), never on a card. Dash and Extra Jump (movement items, limit 12 each; the first Dash gives the dash; since Prompt 84 a
    dash ends at the larger of its exit speed and the speed it began with, up to the ramp cap, and an air dash keeps a
    slide-hop going: `AGSCharacter::GetDashExitSpeedFor`), Wall Kick
    (Prompt 80; a movement item, +1 kick per jump, limit 5), Wall Run (Prompt 81; a movement item, one run per jump per grant, each 1 s + 0.5 s per grant
    × rarity, no limit), Momentum (Prompt 82; a movement item, +2% damage per m/s over running speed per grant × rarity, no
    limit; the HUD icon lights while it works), Trample (Prompt 83; Legendary only, a movement item, +30 × Damage per
    grant, no limit; see **Crowd**), Floating Shield, Piercing Rounds, Leech, Powder Keg, Second
    Wind (Legendary only) and Spiked Jacket (15 × Damage to an enemy whose hit reaches the player, a guard's touch
    included; the kill is the player's).
    - **Wall Kick** (`AGSCharacter::TryWallKick`, first thing in `Jump()`; `DA_PlayerMovementSettings`, Wall Kick): in the
      air, a wall steeper than 70° within 60 cm of the capsule (world geometry; not pawns or the map boundary) and a kick
      left: away at running speed (the speed along the wall kept) and up at the jump's speed, before any air jump and
      without using one; 0.2 s between kicks, 0.4 s with no air braking after one; kicks reset on landing.
    - **Wall Run** (`AGSCharacter::TickWallRun`; `DA_PlayerMovementSettings`, Wall Run): in the air at 0.9 × running speed
      or more (the whole air speed), moving along a wall (at most 70° into it) steeper than 80° within 60 cm, with 3 m of
      wall around the character and the input within 70° of the run toward the wall (W+A with it on the left) or 30° away,
      it runs in the Flying mode (no gravity; the anim plays the run cycle) at that whole speed turned along the wall (slide-hop speed
      kept) and height, the body tilted 20° (feet toward the wall, head away). Ends at the time, the wall's end, below 0.6 × running, the
      input let go, a dash or the ground; input pointing away from the wall (over 30° off the run: W+A or A with the wall on the right) steps off with a sidestep away (half running speed, no lift); a jump pushes off away and up (both part of the run: no Wall Kick, no air jump). The
      jump count is kept across the mode change. Runs per jump: one per Wall Run grant (`WallRuns`), any wall, the same one included, refilled on landing; a run on the wall just left (a run's end or a kick) waits 0.3 s (Prompt 81d).
    - Item data reuses `UGSUpgradeData` (Category Item, `ItemLimit`, `bLegendaryOnly`, `bMovementItem`; the assets stay
      `DA_Upgrade_*`), its `GE_Upgrade_*` effect and DA_UpgradePool's multipliers (`GetItemValue`).
    - The run's items live in `UGSItemComponent` on the PlayerState (run state, reset by `StartRun`). `GrantItem(Item,
      Rarity, Source)` gives ×1 / ×1.5 / ×2 / ×3, or +1 / +1 / +2 / +3 for whole units; an item at its limit is refused
      and a grant past it gives up to it.
    - HUD: the item row (`ItemIconsBox`) in the top-left icon row.
  - **Slot machines** (Prompt 79; `Casino/`, numbers in `DA_SlotMachineSettings`): 5 per run on the Strip's event spots,
    one per suit quarter (`AGSGameMode::PlaceSlotMachines` at `StartRun`, run stream, same seed same five); each a
    `BP_GSSlotMachine` with a tall green neon beacon. Use (E, `IA_Use`) within 2.5 m opens its screen
    (`UGSSlotMachineWidget`, layout built in C++) and pauses the game (`ActiveSlotMachine` on the PlayerState).
    - Three bets, $150 / $400 / $1,000 from run cash (`TrySpendRunCash`); each spin raises that bet 20% on that machine.
    - A spin (`AGSSlotMachine::Spin`, on the run stream): cash back 18% (×1.25–2.5, 1 in 20 a ×5 jackpot, `AddRunCash`),
      nothing 2% / 1% / 0.25%, else an item at the bet's rarity weights (× Luck above Common). The item
      (`UGSItemPool::PickPrize`, shared since Prompt 85): any item `CanGrantItem` accepts, equally likely; a Legendary is
      a Legendary-only item 1 time in 4; the run's first item (from any game) is Dash or Extra Jump (`FirstItemChoices`).
      Run stats and the run summary count spins, cash bet and won, and list items.
  - **Blackjack tables** (Prompt 85; `Casino/`, numbers in `DA_BlackjackSettings`): 3 per run on Diamonds event spots no
    slot machine uses (`AGSGameMode::PlaceBlackjackTables` right after the machines, run stream); each a
    `BP_GSBlackjackTable` (a half-round table and a static dealer from Blender, an ice-white neon column with a turning
    diamond). Use within 2.5 m opens its screen (`UGSBlackjackWidget`, built in C++) and pauses the game
    (`ActiveBlackjackTable` on the PlayerState).
    - Three stakes, $150 / $400 / $1,000 from run cash; each deal raises that stake 20% at that table; a split or a double
      costs the stake again (no raise). A fresh 52-card deck shuffled on the run stream each deal (Luck never touches it).
    - A deal (`AGSBlackjackTable::StartDeal` / `MakeMove`; rules in `Casino/GSBlackjack.h`): two cards each, a natural on
      either side ends it at once; Hit, Stand, Double (first two cards, one card), Split (same rank, once; split aces one
      card each); a hand on 21 stands; the dealer stands on every 17. It can't be left half-played.
    - Each hand paid on its own: a win one item (a doubled win two), rarity a slot spin's at the same stake
      (`SlotBetForRarity`, Luck included) raised one step; a natural (not after a split) the item and twice the stake back;
      a push the stake back. Run stats and the run summary count deals, cash staked and won, items.
    - `gs.Blackjack.Show`; `gs.Blackjack.Deck <cards>` / `SetNextDeckForTest` set the next deal's cards.
  - **Bookies** (Prompt 86; `Casino/`, numbers in `DA_BookieSettings`): 2 per run on Clubs event spots no other event uses
    (`AGSGameMode::PlaceBookies` after the tables, run stream); each a `BP_GSBookie` (a booth and a static figure in a flat
    cap from Blender, a violet neon column with a turning club). Talking to him within 2.5 m opens his screen
    (`UGSBookieWidget`, built in C++) and pauses the game (`ActiveBookie` on the PlayerState).
    - Three bets at once, easy / medium / hard: a Rare / Epic / Legendary item (`PickPrize`, rolled when his screen first
      opens), $150 / $400 / $1,000 from run cash (+20% per bet at that bookie), three different challenges. Kept until one
      is taken; rolled again when that bet is over.
    - A bet (`UGSBookieBetComponent` on the PlayerState; one at a time in the whole run): taking it closes the screen; it
      runs in game time (stops while paused) with a HUD tracker, hears the bettor's kills (`HandleKill`), hits that reach
      Armor and Health (`HandleDamageApplied`) and gun shots (`NotifyGunFired`); met: the item at once with a pop-up;
      broken, out of time or dead: the stake is gone.
    - Challenges: a row in `DA_BookieSettings` (text, numbers per bet, `MinRound`, a class) plus a small
      `UGSBookieChallenge` subclass each (`Casino/GSBookieChallenge.h`): Body count, Untouchable, Headhunter (round 5+),
      Speed, Hands off. Run stats and the run summary count bets, wins and cash staked.
    - `gs.Bookie.Show`, `gs.Bookie.Take <easy|medium|hard>`, `gs.Bookie.Finish <win|lose>`.
  - **The poker hand** (Prompt 87; `Casino/`, numbers in `DA_PokerSettings`; no stake): 8 cards a deal, 2 per suit quarter,
    from one deck on the run stream, on event spots no other event uses (`AGSGameMode::DealPokerCards` after the hand-in
    places); each an `AGSPokerCard` (`BP_GSPokerCard`: a standing, turning 60 cm card from Blender, the rank as text, the suit
    as a mesh, a thin 6 m neon column). 2 hand-in places (`AGSPokerHandIn`, `BP_GSPokerHandIn`: a card table and the dealer,
    an orange column with a heart) on free Hearts spots.
    - Never picked up by touch or pull: E within 2.5 m takes a card ("[E] Pick up the 9 of hearts"); at most five
      (`UGSPokerHandComponent` on the PlayerState; HUD: five slots and the best hand so far). With five, E on another card
      opens the swap screen (paused): drop one (it stays where the new card was) or back out.
    - With five held, "[E] Hand in your cards" opens the hand-in screen (paused): the prize by hand (`GSPoker::EvaluateHand`,
      `Casino/GSPoker.h`; ace high or low) from one Common (high card) to two Legendaries (full house and up), items by
      `PickPrize`; then an empty hand and eight new cards. Run stats and the run summary count hands and the best.
    - `gs.Poker.Show`, `gs.Poker.Give <card>`, `gs.Poker.HandIn`. The four casino screens share
      `AGSPlayerState::IsAnyCasinoScreenOpen` (one at a time).
  - **The roulette plaza** (Prompt 88; `Casino/`, numbers in `DA_RouletteSettings`): the Strip's 40 m wheel (scenery,
    `SM_RouletteWheel`) carries an `AGSRouletteWheel` (`BP_GSRouletteWheel`, placed on that mesh's actor by
    `AGSGameMode::PlaceRouletteWheel` at `StartRun`; none on a map without it). It has a post with a glowing button
    (`SM_RoulettePost`) on the hub, under a red neon column with a circling ball. It is played in real time: no screen,
    no pause.
    - "[E] Spin the wheel: $1,000" (run cash, +20% a spin, one spin at a time). The winner is rolled on the run stream at
      once (every pocket equally likely, not shown).
    - A light (`SM_RoulettePocketLight` and a point light) runs round the pockets for 10 s of game time, slowing, then
      stops on the winner and flashes. A pause (a level-up, a casino screen) stops it. The HUD tracker shows the pocket
      under the player (`UGSRouletteWidget`).
    - The pocket under the player's feet (8–19.5 m out, at most 3 m up; `GetPocketUnder`) pays: on the winner five
      Legendaries (instead of the colour win); on its colour three items, Epic or better (the slot High bet's weights
      with Luck); anything else nothing (green pays only on green). Items come from `PickPrize`, with a result pop-up.
    - Run stats and the run summary count spins, cash staked and items. `gs.Roulette.Show`, `gs.Roulette.Spin [pocket]`.
  - **Offers:** three cards (the first offer of a run has a weapon card); 3 rerolls plus one every 10 levels; 3 banishes
    per run (an owned weapon can't be banished); no skip; the game pauses; level-ups earned together are picked back to
    back.
- **Current block: M2d** (Prompts 54–88 and on, before the market, M3): the House theme, Blender placeholders, the
  enemies, roll-over rounds, the crowd, the Strip, then Prompt 70's design (71–83), the other gambling games (84–88), the
  rebalance, the placeholder remake and the M2d checkpoint, whose income numbers set the M3 prices.

**Names in code and on screen.** Code, asset, log and test names stay; the docs use the on-screen names.

| In code and assets | On screen |
|---|---|
| `BeatCop` (`DA_Enemy_BeatCop`, `SM_CrowdBeatCop`, crowd type 0) | Bouncer |
| `Rusher` (`DA_Enemy_Rusher`, `SM_CrowdRusher`, crowd type 1) | Runner |
| `PatrolOfficer` (`DA_Enemy_PatrolOfficer`, `ST_PatrolOfficer`), `DA_PatrolCarbine` | Armed Guard, Guard Carbine |
| `Shield`, `Heavy`, `Grenadier`, `Sniper`, `Drone` | the same |
| light cop(s), `LightCop`, `…Cop…` functions (`DamageCop`, `GetNumCops`) | guard(s) of the crowd ("1,500 guards · 24 specials") |
| test names (`Enemies.CopLooks`, `Enemies.Rusher`, `Crowd.*`) | unchanged |

`gs.Spawn` takes the on-screen name without spaces (`Bouncer`, `Runner` = light; `ArmedGuard`, `Shield`, `Heavy`,
`Grenadier`, `Sniper`, `Drone` = full) or a full asset name (`DA_Enemy_BeatCop` = the full Bouncer, which is in no
round); the code names alone are refused. Code helpers (`UGSDebugLibrary::FindEnemyData`, crowd `FindType`, the MCP
`spawn_enemies`) keep the code names. Old archive entries also use MeleeBandit / RangedBandit (before Prompt 57) and Beat
Cop / Patrol Officer / Rusher (before 66e).

## Engine and build
- Unreal Engine **5.8.4** (launcher) at `C:\Program Files\Epic Games\UE_5.8`; `.uproject` `EngineAssociation` `5.8`.
- One runtime module `BanditBaller`; targets `BanditBaller` (game) and `BanditBallerEditor`.
- Close the editor before building (Live Coding blocks the build and new UCLASSes need a full build):

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" BanditBallerEditor Win64 Development -Project="C:\Users\bbehm\OneDrive\Documents\Unreal Projects\BanditBaller\BanditBaller.uproject" -WaitMutex
```

- Relaunch with `Start-Process` on `Engine\Binaries\Win64\UnrealEditor.exe` + the `.uproject`. MCP is ready once
  127.0.0.1:8000 accepts connections.
- The machine has no Python. Use PowerShell or the Edit tool; for long text in Bash, write it to the scratchpad and
  append it (heredocs with quotes fail). PowerShell scripts with non-ASCII text (en dashes) need a UTF-8 BOM.

## Layout
```
Source/BanditBaller/
  Core/       GameMode (round loop, run seed, map travel), hub GameMode, GameState, PlayerState, PlayerController,
              character, settings data classes, run random/stats, progression (XP/levels/rewards, upgrades),
              kill combo, floating shields, second wind, items (UGSItemComponent + UGSItemPool), debug library + cheat commands, profile subsystem + save,
              map boundary + collision channels, worn props (FGSMeshAttachment), the player's gun animations
              (UGSWeaponAnimInstance + UGSWeaponAnimSet), event spots (AGSEventSpot + EGSQuarter), usable things
              (IGSUsable + UGSUseSubsystem: the Use input's nearest target), the run log (GSRunLog) and the automatic
              player (GSAutoPlay)
  Abilities/  GAS: ASC, AttributeSet, tags, abilities, effects, ability sets
  Combat/     weapons, health/death component, target dummy, hit camera shake, critical hits, projectile + pool,
              the seven automatic weapons (character component + settings each), thrown weapon actors + pool,
              targets (`GSTarget.h`: a full enemy or a light guard, shared gathers and the damage path)
  AI/         enemies, AI controller, StateTree tasks/builder, spawn finder, wave director, spawn telegraph, ground
              marker; AI/Crowd/ the crowd (UGSCrowdSubsystem + settings)
  Economy/    enemy-drop pickups: cash, XP orbs, health orbs (actor, pool subsystem, settings)
  UI/         UMG C++ bases (HUD with the round-clear pop-up, run summary, ability icon, enemy health bar, upgrade
              choice screen + card, upgrade icon, the slot machine, blackjack, bookie and poker prompts and screens, the bet tracker, the HUD poker hand, the roulette prompt, tracker and pop-up)
  Tests/      GSGameplayTests.cpp (editor-only, PIE-based)
  Market/     hub actors (Start Run portal; shop later)
  Casino/     in-run gambling events: the slot machines (AGSSlotMachine + UGSSlotMachineSettings), the blackjack
              tables (AGSBlackjackTable + UGSBlackjackSettings, the rules in GSBlackjack.h), the bookies (AGSBookie +
              UGSBookieSettings, UGSBookieBetComponent, the challenges in GSBookieChallenge.h), the poker hand (AGSPokerCard,
              AGSPokerHandIn, UGSPokerHandComponent, UGSPokerSettings, the hands in GSPoker.h), the roulette plaza
              (AGSRouletteWheel + UGSRouletteSettings)
  Variant_*/  template sample code, reference only
Content/BanditBaller/
  Core (framework BPs), Abilities (GA_/GE_/ability sets), Data (DA_/DT_ tuning), Enemies, Weapons, Input,
  UI (WBP_), Materials, Maps (L_Hub_Graybox, L_Strip_Graybox the run map, L_Town_Graybox the tests' map), Characters,
  Hub (hub actors: BP_GSStartRunPortal), Casino (run events: BP_GSSlotMachine, BP_GSBlackjackTable, BP_GSBookie,
  BP_GSPokerCard, BP_GSPokerHandIn, BP_GSRouletteWheel)
Content/Art/Placeholders/  Blender placeholders: Characters, Props, Enemies, Weapons, City (the Strip's pieces),
                           Materials (M_LowPoly + MI_; Materials/Strip: the Strip's MI_Strip_* and M_StripNightSky)
Content/Python/   init_unreal.py + banditballer_toolset/ (project MCP toolset; restart the editor after edits)
Tools/Strip/      editor-Python scripts that build L_Strip_Graybox (hand edits to the map are lost if they run again)
Art/Blender/      Blender sources (.blend); Art/Export/<Kind>/ the FBX exports (both in git LFS)
docs/PROGRESS.md  the current state (imported above); docs/progress/ the archive; docs/reference/ the reference files
```

## Rules
- **Only do what the current prompt asks.** Don't start work from later steps, even if the plan mentions it — list it
  as a suggestion instead.
- **Gameplay logic in C++; tuning in data.** Numbers (damage, prices, odds, spawn waves) live in Data Assets /
  DataTables under `Content/BanditBaller/Data` (settings assets are set on `BP_GSGameMode`), never hard-coded.
- **Co-op-ready, single-player first.** Co-op comes in M6.
  - Build and test new work for single-player only. Don't add new RPCs, replication or network tests.
  - Don't remove existing replication code (replicated properties, RPCs, authority checks).
  - Keep game state in GameMode / GameState / PlayerState and permanent state in the profile subsystem.
  - Change state only through gameplay functions (e.g. `AddXP`, `AwardCash`, `SetPhase`), never by poking fields
    from widgets or other systems.
  - Pass the PlayerState / Controller explicitly instead of grabbing player 0 (`GetPlayerController(0)`,
    `GetFirstPlayerController`) deep in gameplay code.
  - Mark co-op gaps with `TODO(co-op)`.
- **Run state lives in GameState / PlayerState** and resets when the run ends: round, timers, run stats, team state,
  XP, level, level-up upgrades. It never lives in GameMode (server-only) or in widgets.
- **Permanent state lives in the profile subsystem** (`UGSProfileSubsystem`, a GameInstance subsystem saved to
  `Saved/SaveGames/GSProfile.sav` as `UGSProfileSaveGame`). It survives runs, deaths and map travel. Today that is the
  banked cash.
  - In M3 the save gets two layers: **playthrough data** (cash, owned items, loadout, total cash earned this
    playthrough), which prestige wipes, and **prestige data**, which survives it. Don't build prestige before its
    milestone.
  - **Banked cash changes go through it** (`AddCash` / `TrySpendCash`): spending in the shop, gambling in the hub, and
    banking a run's cash. The hub's HUD listens to its `OnCashChanged`.
  - **Run cash** (Prompt 77) is run state on the PlayerState: everything earned in a run (kills, round bonuses) goes
    there through `AGSPlayerState::AddRunCash` / `TrySpendRunCash` (slot machines), never into the profile directly.
    When the run ends (death, a restart, leaving for the hub, the world ending) `AGSGameMode::BankRunCash` adds what is
    left to the profile once and saves. The run's HUD shows run cash.
  - Casino bets only ever take cash; owned items are never at stake.
  - It saves at each round's clear (once its vacuum has landed), when a run's cash is banked and on quit, not on every
    change.
  - Automation tests use the `GSProfile_AutomationTest` slot, never the real profile.
- **All in-run randomness uses the run stream** via `UGSRunRandom` (waves, spawn positions, drops, upgrade choices,
  AI choices), never `FMath::Rand*` / `FRandRange` / `VRandCone`. Only exceptions: local cosmetics and the player's
  own predicted weapon spread/recoil. A round's wave comes from its own round stream (same seed, same picks, same wave).
  Hub randomness gets its own seeded stream; only the casino uses it (the shop is static).
- **Cash and XP per enemy are flat**: the same in every round, with no round scaling (the round clear bonus too).
  Income grows only through more enemies and faster kills.
- **Level-up upgrades** (design: archive, **Design update — upgrade rework (M2c)** and Prompt 70's update):
  - Every upgrade (card) is a Stat Boost or a Weapon. Since Prompt 78 the abilities are items (see **Items** above):
    never on a card, no Legendary ability roll.
  - Rarity is rolled for each card on the run stream. A pick's size is the upgrade's base value × the rarity
    multiplier: ×1 / ×1.5 / ×2 / ×3 for Common / Rare / Epic / Legendary. A whole-unit upgrade gives +1 / +2 / +3 and
    has no Rare version (a Rare roll counts as Common; a whole-unit item's Rare grant gives +1). Luck raises the weights
    above Common, never a win or lose chance.
  - Rarity weights per card: Stat Boosts and Weapons 100 / 20 / 6 / 1 (`AbilityRarityWeights` are kept, unused).
    Weights, multipliers and per-pick values live in data, never in code.
  - **No pick caps.** A stat that reaches a natural limit gets a secondary effect instead (Loaded Dice past 100%: a
    chance of a triple-damage hit; Powder Keg past 100%: a chance of a double-size blast).
  - **Weapons:** at most `MaxWeapons` (3, in data) different weapons per run; after that only the owned ones are
    offered, as upgrades. The first pick gives the weapon; every pick adds weapon power equal to its rarity multiplier
    (the first pick adds the multiplier − 1). Each point of power is one upgrade step, defined per weapon.
  - **Every weapon:** attacks on its own; its damage is × the player's Damage attribute and can crit (Loaded Dice);
    Piercing Rounds doesn't apply; its kills are the player's (cash, XP orb, combo, Leech, Powder Keg); it doesn't act
    while the player is dead, in a safe zone or while the game is paused; its timing follows an exact schedule (attacks
    due from the last scheduled time, not the frame); it has no collision; a new run removes it. The player's Fire Rate
    divides its time between attacks, Projectile Count gives it extra projectiles at the next targets (not Barbed Wire;
    `GSCombat::RollExtraProjectiles`, `GSTargets::PickForExtras`) and Size scales its blast, ring, patch or hit width
    (`GSCombat::GetFireRate` / `GetSize`); bullets keep their size.
- **Everything goes through GAS**: stats, buffs/debuffs, abilities and item effects are AttributeSets,
  GameplayEffects and GameplayAbilities with GameplayTags. Damage always goes through `GE_Damage`
  (SetByCaller `Data.Damage`).
  - **The one exception: the crowd's light guards** have no ability system. Full characters take GE_Damage; light
    guards take `UGSCrowdSubsystem::DamageCop`.
  - The two must give the same result for the same hit: the same amount (× the player's Damage and the crit multiplier, and × Momentum where the hit lands: Prompt 82),
    the same crit roll, the same `Damage.Source.*` tag, and the kill credited to the player.
  - Weapons send each hit through `GSTargets::DamageTarget`, which picks the path. Never compute a crowd hit differently.
  - Attacks on the player go through, in order: dash invulnerability, a Floating Shield, Armor, Health, Second Wind.
    A hit that reaches Health sets off Spiked Jacket (`AGSGameMode::TriggerSpikedJacket`).
- **Art and placeholders:**
  - **The target look is low poly** (faceted, flat shaded, clean blocks of colour, no texture detail) with
    high-quality shaders and lighting: coloured rim light, glowing emissives with bloom, coloured shadows, soft
    gradient skies. The reference is the game RevenBlade. The art pass is M5; until then placeholders follow this look.
  - **Placeholder models are made in Blender** (see **Placeholder models**), not from engine shapes: the player and
    every enemy, very basic low poly with props. Older engine-shape placeholders (weapons, pickups, the portal) are
    remade later.
  - No new animations yet: the models use the skeleton and the animations the game has today. The engine's mannequin sets
    on that skeleton (Pistol, Rifle) can be played: a gun's `UGSWeaponAnimSet` is the pattern. Animation blueprints
    can't be built by tool (no anim-graph editing from Python), so weapon animation is evaluated in C++.
- **Combat only in the run map.** Enemies spawn, path and fight only in `L_Strip_Graybox` (and in `L_Town_Graybox`,
  where the automation tests play). The hub is safe: no spawns, no NavMesh, no round loop, and players there have
  `State.SafeZone` (GE_SafeZone: no firing, no damage). Shop and casino actors live only in the hub.
- **Every map has a boundary**: invisible walls around the play area and a ceiling (`AGSMapBoundary`, object type
  `GSCollision::MapBoundary`). It blocks pawns only; shots, traces, pickups and the camera pass through. The ceiling is
  what limits jump height. Spawns stay inside it.
- **Hub and run are separate maps with separate GameModes**: `AGSHubGameMode` (`BP_GSHubGameMode`, set in
  `L_Hub_Graybox`'s World Settings) and `AGSGameMode` (`BP_GSGameMode`, the global default) for the round loop.
  - Single-player travels between them with `OpenLevel`; seamless / server travel for the party is M6.
  - Each run loads a fresh map, so run state resets by being rebuilt, not by hand-written cleanup.
  - Only what is chosen explicitly carries over a map change. Cash survives because the profile lives on the
    GameInstance; the only thing passed to a run is the seed chosen with `gs.Run.Seed` in the hub (`?GSSeed=N`).
  - Death → run summary → travel back to the hub. There is no travel to the hub during a run. `gs.Market.Teleport` /
    `gs.Market.Return` are debug shortcuts.
  - During an automation test the portal opens the town (`AGSHubGameMode::SetRunMapOverrideForTests`); the override
    clears itself when that test ends.
- **Tooling split**: Unreal MCP (`unreal-mcp`, http://127.0.0.1:8000/mcp, see `.mcp.json`) for editor and asset
  work; Blender MCP (`blender`, see **Blender**) for placeholder models; file edits for C++.
- **Make one MCP call at a time**; wait for each result before the next (batch with `ProgrammaticToolset` instead).
- **Build after every C++ change**; fix errors before moving on.
- **Testing is light:**
  - **Which tests:** only the tests of the area the prompt touches (for example `Enemies`, `Crowd`, `Movement`, `Round`,
    `Upgrades`, `Camera`, `Map`), while working and once before the commit, e.g.
    `RunTestsByFilter("StartsWith:BanditBaller.Round")`. Not the full suite.
  - **The full suite** (`StartsWith:BanditBaller`) runs only when a prompt says so: at the end of each block of prompts
    and at checkpoints. If a full run finds a test that an earlier prompt broke, fix what that prompt made untrue and
    say which prompt it was.
  - **New tests:** one new test per prompt, with at most five checks, on the rules most likely to break without anyone
    noticing. A rule that is easy to see in play doesn't need a check. Add its row to `docs/reference/tests.md`.
  - **Existing tests:** when a change makes a test in the touched area untrue, change only what is untrue, name the test
    and the reason in one line of the PROGRESS entry, and update its row in `docs/reference/tests.md`.
  - **Never weaken, skip or delete a test just to get a pass.**
  - **PIE:** one short check per prompt (start, look at it, a command or two, stop). No scripted playthroughs.
  - **Reports and measurements:** only what the prompt asks for.
  - Docs-only prompts don't run tests.
- **Commit after each working slice** (builds + works in editor). Never push without asking.

## New enemy types
All eight types are built. Any further enemy type follows these rules (the details of each built type are in the
archive, Prompts 61–66, and its numbers in `docs/reference/tuning.md`):
- A `UGSEnemyData` asset (`DA_Enemy_<Name>`) on `AGSEnemyCharacter`, with its display name, stats, MinRound, SpawnCost,
  cash and XP in data (the same in every round).
- `SK_LowPolyBody` with its own colours (`SlotMaterials`) and props made in Blender (`MeshAttachments`), today's
  animations, House red and a glowing part. Easy to tell from every other type at 25 m from the default camera
  (`MeshScale` / `CapsuleScale` can change its build; the capsule must cover the body, since a living enemy is hit on
  its capsule).
- A special: in the `DA_WaveSettings` pool, bought from its MinRound with the round's specials budget. `gs.Spawn <Name>`
  spawns it. Packs (`PackMin` / `PackMax`) are available to any type.
- Damaged, killed and paid like any enemy (guns, the seven weapons, Powder Keg, crits, the combo, cash, the XP orb, the
  health orb chance) with no special cases beyond its own prompt's. It never hurts another enemy.
- Its attacks on the player go through the usual damage order, and every attack has a warning the player can react to
  (a glow, a ground marker or a sound).
- `MaxAliveOfType` (0 = no limit; only that type's spawns wait, and a round buys no more than it) and `MaxWaveShare`
  (0 = no limit; its share of the round's specials; a pack is cut to fit). At most half of a round's specials are ranged
  while a non-ranged special is unlocked.
- The Prompt 60 performance switches on (the `UGSEnemyData` defaults); one-shot effects through `GSEffects::SpawnOneShot`.
- A new test, `Enemies.<Name>` (at most five checks), and a row in `docs/reference/tuning.md`'s enemy table.

## Crowd
The rounds' Bouncers and Runners ("light cops" in code): `UGSCrowdSubsystem` (`AI/Crowd/`), tuning in
`DA_CrowdSettings` on BP_GSGameMode. How it was built and measured: the archive, Prompts 61f–61i and 67b.
- **What it is:** plain arrays in one manager, no actor, AI or ASC per guard; a 1 m flow field toward the player (only
  within `FlowFieldRadius` 110 m of the player), spatial-hash separation, one instanced static mesh per type playing baked
  loops (AnimToTexture VAT: `SM_CrowdBeatCop`, `SM_CrowdRusher`, `M_CrowdVAT`; the attack loop within 1.5 m).
- **Rounds:** types in `DA_CrowdSettings.Types` (0 = Bouncer, 1 = Runner); health and touch × the round's
  `DA_DifficultyCurve` multipliers; count from `CopsByRound` × (1 + Raise the Stakes); the newest round's count caps
  the light guards alive, at most `MaxRoundCopsAlive` 3,000; they arrive 35–60 m out on cells the field reaches, off
  camera first; one more than 90 m away is moved. Every guard carries its round (0 for `gs.Spawn` / `gs.Crowd.Test`): its
  kills, cash, XP and "enemies left" are that round's. The grid is built a few rows a frame from the run's start; tests
  wait for it in `BeginPIE`.
- **Heights:** one walkable height per cell; cells connect within `MaxStepHeight` 80 cm, so guards take ramps onto low
  roofs and never walk off an edge or up a wall; touch, stopping and the attack loop only on the player's level.
- **A swarm, not lines** (user, 67b): straight at an aim point beside the player when the grid line is clear, a flank
  offset per guard (`FlankSpread`), a blended field direction, a sidestep round the one ahead. Keep these when changing
  the steering: the cheapest-cell field alone makes single-file lines.
- **Combat:** one damage function, `DamageCop` (the GE_Damage rule above); weapons target and hit full enemies and light
  guards alike through `Combat/GSTarget.h` (`FGSTarget`, `GSTargets::Gather*` / `HasClearLine` / `DamageTarget`; the
  crowd queries are `TraceCops` and `Gather*`). A crowd kill goes through `AGSGameMode::HandleCrowdKill` → the shared
  `HandleKill` (combo, cash and XP into piles via `AddToPile`, its own 2% health orb chance, Leech once per 10 crowd
  kills, Powder Keg, `OnCrowdKilled`). Every Powder Keg chain stops after 3 links. At most 60 crowd damage numbers; an
  area attack shows one total (`GSTargets::FAreaHitScope`). A dead guard tips over and dither-fades. Actor getters on
  weapons (`GetTarget`, `FindTarget`, …) return only full enemies; the `…Any…` versions include light guards.
- **Trample** (Prompt 83; `UpdateTrample`, first in the crowd's tick, before the step; `DA_CrowdSettings`, Trample): only
  with the Trample item at 1.5 × running speed (it returns at once below it). Guards within 1 m (the spatial hash, the
  player's level) are knocked down for 1 s (`KnockTimes`: no steering, no push, no touch; the instance tips over with the
  loop's play rate 0) and take Trample × Damage through `DamageTarget` (one number per frame), immune for 1 s; specials in
  reach take the damage only.
- **Commands:** `gs.Crowd.Test`, `gs.Crowd.Stats`, `gs.Crowd.Hold` and the measuring aids (`docs/reference/commands.md`).
- **Tests:** `Crowd.Test`, `Crowd.Combat`, `Crowd.Rounds`, `Crowd.Hold`, `Crowd.Strip`. `TODO(co-op)`: single-player
  only (local damage numbers, pile looks not replicated).
- **The look / re-baking:** `SK_CrowdBeatCop` (`Art/Blender/CrowdBeatCop.blend`) and `SK_CrowdRusher`
  (`CrowdRusher.blend`), each vertex on one bone → `ConvertSkeletalMeshToStaticMesh` → `DA_Crowd*_VAT` (bone mode, one
  influence; run frames 0–53, attack 54–84) → `M_CrowdVAT` and one `MI_Crowd*_*` per slot (+ masked `_Dying` copies),
  filled by `UpdateMaterialInstanceFromDataAsset`; in `/Game/Art/Placeholders/Enemies/Crowd/`. The steps: archive,
  Prompts 61f and 61g.

## Run log and the automatic player
Prompt 89, the first step of the rebalance; today's numbers: `docs/balance/report-89.md`.
- **The run log** (always on, every build): one text file per run in `Saved/RunLogs/`
  (`RunLog_<date>_<time>_seed<N>.txt`; automation tests write to `Saved/RunLogs/Tests/`), written by `AGSGameMode`
  (`WriteRunLog`, the text in `Core/GSRunLog.cpp`) at every round clear (with the save) and when the run ends (death, a
  frame later so the killing hit counts; a restart; leaving; quitting). Head (date, seed, map, who played, "CHEATS USED: …"
  or "none"), summary, the last 5 s, a block per round started, a row every 30 s and a round table. The counting is in
  `UGSRunStats` (kills and damage by source, damage taken by who dealt it, healing by source, shield blocks, cards,
  gambles and items per round, the 30 s rows). Damage taken, shield blocks and healing count for every round open at the
  time (as damage taken always has).
- **Cheats** in the log: every play-changing `gs.*` command (`GSRunLog::GetCheatName`; showing, listing, measuring
  windows, travel, `gs.Run.Seed` and the offer screen's own choices aren't), the debug statics tests and Python call
  (god mode, kill-all, spawn, grants, weapons, attributes), and states checked every 0.5 s (god mode, a held round timer,
  time dilation, a held crowd, ghost, `gs.Wave.MaxAlive`, `gs.Cash.Lifetime`, and `gs.Debug.AutoFire` /
  `gs.Debug.AutoPickUpgrades` without the automatic player). A test that wants a clean log uses no cheat and no
  `SpeedUpWorld`.
- **The automatic player** (`gs.Debug.AutoPlay 1`, cvar, off by default; `Core/GSAutoPlay.h`): plays a run by fixed rules,
  no god mode (the rules: `docs/reference/commands.md`); `2` plays without gambling and drops level-up offers (a fixed build).
  Its logs say "Played by: the automatic player" and aren't cheats. Measuring aids: `gs.Balance.StandardRound`,
  `gs.Balance.Window`.

## Conventions
- C++ classes use the `GS` prefix (`AGSGameMode`, `UGSWaveDirector`); asset prefixes `BP_`, `DA_`, `DT_`, `GA_`,
  `GE_`, `ST_`, `WBP_`, `M_`, `MI_`, `IA_`, `IMC_`.
- Enemy names: the code names in code, assets, logs and tests; the on-screen names in the docs (the table above). Only
  the project name (BanditBaller, the module, `LogBanditBaller`, the `BanditBaller.` test prefix) keeps "Bandit".
- An enemy's look lives in its `UGSEnemyData`: `Mesh` (`SK_LowPolyBody`), `SlotMaterials` (one `MI_` per body slot,
  instances of `M_LowPoly`, whose `TelegraphAmount` drives the wind-up glow) and `MeshAttachments` (props, the same
  `FGSMeshAttachment` the player uses). A ranged enemy's gun is `Weapon->Mesh`, not an attachment.
- Tuning lives in a `UPrimaryDataAsset` subclass (`UGS…Settings`, `Const`), with an asset in `Data/` assigned on
  `BP_GSGameMode` or the owning Blueprint.
- Native gameplay tags only, in `Abilities/GSGameplayTags.*`.
- File-local constants and helper functions (anonymous namespace, `static`) get names unique to their file, e.g.
  `MaxDynamiteThrowsPerFrame`. The unity build compiles several `.cpp` files as one, so two files with the same local
  name break the build. The same goes for helper types in test namespaces.
- Debug commands: `gs.` prefix, cheat-only, implemented in `UGSDebugLibrary` and registered in
  `GSCheatCommands.cpp`. Clients forward them through `ServerExecDebugCommand`. Debug toggles are `gs.Debug.*`
  cvars.
- Logs: `LogBanditBaller`, with bracketed prefixes for noisy systems (`[wave]`, `[cash]`, `[dmg]`, `[shot]`, `[xp]`,
  `[profile]`, `[upgrade]`, `[item]`, `[combo]`, `[blast]`, `[heal]`, `[shield]`, `[gun]`, `[cards]`, `[wire]`, `[dynamite]`,
  `[coin]`, `[molotov]`, `[tomahawk]`, `[crowd]`, `[slots]`, `[blackjack]`, `[bookie]`, `[poker]`, `[roulette]`, `[runlog]`, `[autoplay]`, `[balance]`, `[jump]`, `[round]` one line per finished round).
- Tests: PIE-based latent tests in `Tests/GSGameplayTests.cpp`, built from the `GSTests` helpers (`BeginPIE`,
  `WaitUntil`, `Step`, `EndPIE`, …). `BeginPIE` opens `L_Town_Graybox` first (pass `HubMap` for the hub) and points
  Start Run at the town for the test; only `Map.StartRunPortal` and `Map.Strip` clear that and go to the Strip.
  `EndPIE` only requests the end: before a second `BeginPIE` in the same test, wait for `GetPIEWorld() == nullptr`.
  When appending, keep the closing `#endif` last. Level-ups pause the game: a test that collects XP orbs and then waits
  on game time sets XPGain 0, takes the offers (`PickAllUpgradeOffers`) or uses `OverrideXPCurveForTest`.
- Keep tests fast without changing what they check:
  - Wait on conditions (`WaitUntil`), not fixed times.
  - For long game-time waits, use `SpeedUpWorld(D)` at the start and `RestoreWorldSpeed()` at the end (×4 for timers
    and spawns, ×3 for movement).
  - Shorten real-time widget durations on the test's own widget instance with `SetFloatProperty`; use settings copies
    set as the GameMode's override (`OverrideRoundSettings`, `MakeWeaponSettingsCopy`, …).
  - Never edit tuning assets or gameplay code to make a test faster.
- Commit messages: short imperative title, then a body listing what changed.

## Unreal MCP notes
More on the editor, PIE and measuring: `docs/reference/environment.md`.
- Tool-search mode: `list_toolsets`, `describe_toolset` (get schemas first), `call_tool` with the full
  `toolset_name` and the **bare** `tool_name`.
- Useful toolsets: `ObjectTools` (get/set properties; property names from `list_properties`), `AssetTools`
  (save_assets), `BlueprintTools`, `DataAssetTools`, `DataTableTools`, `MaterialInstanceTools`, `UMGToolSet`,
  `EditorToolset.EditorAppToolset` (StartPIE/StopPIE, CaptureEditorImage), `EditorToolset.LogsToolset`,
  `AutomationTestToolset`, `SlateInspectorToolset`, `ProgrammaticToolset`, project
  `banditballer_toolset.toolsets.BanditBallerTools` (`console_command`, `spawn_enemies`, `get_player_attributes`,
  `simulate_upgrade_offers`, `export_asset_fbx`, `import_mesh_file`, `describe_ref_pose`).
- After `ObjectTools.set_properties` on a Blueprint CDO (e.g. `BP_GSGameMode.Default__BP_GSGameMode_C`), run
  `BlueprintTools.compile_blueprint` before saving/PIE. Otherwise spawned instances keep the old value.
- Console commands: `BanditBallerTools.console_command` (runs in PIE when PIE is running, else in the editor world).
- Full editor Python (the `unreal` module: asset creation, `MaterialEditingLibrary`, `AnimToTextureBPLibrary`, …): write
  a script file and run `console_command("py \"<absolute path>\"")`; read its output from the `LogPython` lines in
  `Saved/Logs/BanditBaller.log` (the log flushes a few seconds late). Python property names drop the `b` of bools.
  A PIE check that needs several steps over time is a script that registers a slate post-tick callback.
- Screenshots in PIE: `console_command("shot")` (game view only) or `"shot showui"` (with the HUD) writes
  `Saved/Screenshots/WindowsEditor/ScreenShotNNNNN.png`; read it with the Read tool. `slomo 0.1` first catches a move
  mid-way. `CaptureViewport` shows the editor world, not PIE.
- Debug execs for camera and input checks: `GSAim 1|0`, `GSSwapShoulder`, `GSRun <s>`, `GSAimAt X Y Z` (solves on the
  camera boom), `GSJump`, `GSFire`, `GSPress <InputTag>`. Camera presets: `gs.Camera.Preset` (default 3), the aim view
  `gs.Camera.AimArm` / `AimFOV`, `gs.Camera.TiltShift`.
- PIE: `remove_from_scene` is refused (teleport below KillZ instead). Round 1 Combat starts 3 s in, so send
  `gs.God 1` / `gs.Round.Pause 1` right after starting PIE. With the editor in the background PIE runs at ~3 FPS:
  set `/Script/UnrealEd.Default__EditorPerformanceSettings` `bThrottleCPUWhenNotForeground` false in memory for
  timing work, then restore it. Uncapped frame timing: `docs/reference/environment.md`.
- Tests: stop PIE, then `AutomationTestToolset` → `DiscoverTests`, then `RunTests(["BanditBaller.Round.PhaseLoop", ...])`
  or `RunTestsByFilter("StartsWith:BanditBaller.Round")`. Full suite (only when a prompt asks):
  `RunTestsByFilter("StartsWith:BanditBaller")`, about 6.5 minutes. Tests that use the real dash input need a Dash item
  first (`GrantFirstDashCharge`); tests grant items with `GrantItemTimes`; tests that use the rifle give it first (`GiveWeaponTo`). Each result has a
  `duration`.
- Playing in PIE through MCP is too slow to fight. Read live round state with `ObjectTools.get_properties` on the PIE
  GameState (`RoundPhase`, `WaveEnemiesTotal/Remaining/Alive`); clear rounds with `gs.God 1` + `gs.KillAll`; read results
  from the `[round]` / `[upgrade]` log lines. Click run-summary buttons with `SlateInspectorToolset.Click`.

## Blender
- Blender **5.3** at `C:\Program Files\Blender Foundation\Blender 5.3`, driven through the **MCP for Blender** server
  (`mcp-for-blender`, started with `uvx`; entry `blender` in `.mcp.json`, with `BLENDER_MCP_SAFE_MODE=1` and
  `DISABLE_TELEMETRY=true`). Setup and versions: the archive, **Prompt 55**.
- **Before a prompt that makes models, Blender must be open with its MCP server started:** 3D viewport → `N` →
  **MCP for Blender** tab → **Start MCP Server** (localhost, port 9876). The add-on ("MCP for Blender") must be enabled
  under Edit → Preferences → Add-ons. If it isn't running, ask the user to start it; don't work around it.
- **Session start check:** confirm both `unreal-mcp` and `blender` are connected (the `blender` server's tools load
  only when Claude Code starts; Blender itself is needed only when a prompt uses it).
- **Save the open .blend file before running code in Blender** (`execute_blender_code` runs Python in the open
  scene, and nothing undoes it). Safe mode blocks file access, network, subprocesses and code that keeps running.
  It also blocks appending from another .blend (`bpy.data.libraries.load`).
  - To bring in a mesh from another file, import its FBX from `Art/Export/` (operators are allowed).
  - To start a new file from an existing one, open it and Save As before changing anything.
  - Safe mode allows no classes, lambdas, callbacks or stored scripts, so each call carries its own helper functions.
- **Only this project's Claude Code session uses Blender's MCP server.** Don't connect a second client to it, and keep
  it on localhost: the socket has no authentication.
- **The Claude desktop app runs as a Windows (MSIX) package**: anything it starts that *creates* files under
  `%APPDATA%` / `%LOCALAPPDATA%` gets a private copy in `%LOCALAPPDATA%\Packages\Claude_pzs8sxrjxfjjc\LocalCache`.
  So run uv installs and updates (`uvx mcp-for-blender install-addon`, `uvx mcp-for-blender@latest update`, new Python
  versions) in a normal PowerShell from the Start menu, not from this session or the app's terminal panel.

## Placeholder models
"Make it in Blender" means this section (set up in Prompt 56; the reasons: archive, **Prompt 56**).
- **Style:** very basic low poly that gives the idea of the theme (the robber against the House's casino security) and
  of the final look. Flat shaded (every face `use_smooth = False`, FBX smoothing "Face"), clean blocks of colour from a
  few plain materials, no textures, no UVs needed.
- **Budget:** props up to about 300 triangles; characters and vehicles up to about 2,000.
- **Size and axes:** real size. X forward, Z up after import: Blender +X = Unreal +X, Blender +Z = Unreal +Z, Blender
  +Y = Unreal −Y. Props point along +X (a barrel, a baton). Bodies face −Y in Blender (Unreal +Y, as the mannequins;
  the character's mesh component turns them to face +X).
- **Origin:** at the base (a cap, a crate) or the grip (a weapon). Props worn on a body sit on their bone's joint.
- **Names:** meshes `SM_<Name>` / `SK_<Name>`, materials `MI_<Name>` (instances of `M_LowPoly`). A Blender material's
  name becomes the Unreal slot name (`Rubber`, `Top`, …).
- **Folders:** Blender sources `Art/Blender/<Group>.blend`, one file per group (`Props.blend`, `LowPolyBody.blend`, the
  per-enemy files, `HouseSecurity.blend`, `Strip.blend`, `CrowdBeatCop.blend`, `Casino.blend` (the slot machine, the blackjack table and dealer, the bookie's booth and figure, the poker card, suits and table, the roulette post, ball and pocket light), …; a new group's file is made by opening
  an existing one and saving it as the new file); exports `Art/Export/<Kind>/<Asset>.fbx`; Unreal
  `/Game/Art/Placeholders/<Kind>/` with Kind = Characters, Props, Enemies, Weapons or City, and
  `/Game/Art/Placeholders/Materials/` for `M_LowPoly` and the `MI_` colours.
- **Units (important):**
  - Static props: the file's Unit Scale is 1.0 and a Blender unit is a metre.
  - Anything on the `SK_Mannequin` skeleton (`LowPolyBody.blend` and everything modelled around the body): Unit Scale
    0.01 and a Blender unit is a centimetre (lengths still display in metres). Otherwise the FBX puts a ×100 scale on the
    `root` bone and the animations shrink the body 100 times. The armature object must be named `root` (it becomes the
    root bone).
- **The routine** (FBX; glTF was tried and is not used):
  1. Blender open with its MCP server; save the .blend before running code.
  2. Build with `execute_blender_code`. Bodies: one block per part, each vertex weighted 1.0 to exactly one bone (no
     weight painting, nothing stretches).
  3. Check in Blender: `look` (angles, solid) and the triangle count (`calc_loop_triangles`); bodies also posed.
  4. Export with `bpy.ops.export_scene.fbx(use_selection=True, apply_unit_scale=True,
     apply_scale_options='FBX_SCALE_NONE', mesh_smooth_type='FACE', bake_anim=False)`, with the object moved to the
     world origin for the export (props) and `object_types={'MESH'}`. Skeletal: select `root` + the mesh,
     `object_types={'ARMATURE','MESH'}`, `add_leaf_bones=False`, `primary_bone_axis='Y'`, `secondary_bone_axis='X'`,
     `use_armature_deform_only=False`, `armature_nodetype='NULL'`, `use_mesh_modifiers=False`. Run the operator inside
     `bpy.context.temp_override(window=…, area=<the VIEW_3D area>, region=…)`.
  5. Import a **new** asset with `StaticMeshTools.import_file` / `SkeletalMeshTools.import_file` (FBX,
     `import_materials=False`; skeletal: `skeleton` = `SK_Mannequin`, then `assign_physics_asset` `PA_Mannequin`).
     **Update an existing** one with `BanditBallerTools.import_mesh_file` (Interchange reimport in place: keeps the
     skeleton, physics asset, materials and every reference). Never delete and re-import a mesh that is in use.
  6. Assign the `MI_` colours per slot (`set_material`), check Nanite is off, `save_assets`.
  7. Check in Unreal: `get_bounds` (size in cm) and `get_triangle_count`; skeletal: `BanditBallerTools.describe_ref_pose`
     must show `root` scale 1 and `pelvis` at (0, 2.38, 98.69) like `SKM_Quinn_Simple`; then look at it animated (PIE,
     or an editor actor playing `MM_Idle`).
- **Worn props** (a mask, a bag, a cap): model them around the body (in a copy of `LowPolyBody.blend`) with the origin on
  the bone's joint, export as static meshes, and list them in the character's `MeshAttachments` (`FGSMeshAttachment`,
  `bModeledInMeshSpace` on): they then sit exactly as modelled, with no hand-tuned offsets.

Enabled plugins of note: ModelContextProtocol + AllToolsets, GameplayAbilities, StateTree, GameplayStateTree,
EnhancedInput, CommonUI, ModelingToolsEditorMode, PCG, AnimToTexture (Experimental; the crowd's vertex animation
textures). No online subsystems yet.
