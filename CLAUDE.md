# BanditBaller

Read @docs/PROGRESS.md at the start of every session. After finishing any prompt, add a short entry to docs/PROGRESS.md (what was built, new assets/commands, known issues) and update 'Next up'.

Third-person roguelike shooter built around gambling: **the House** (since Prompt 66e; it replaced "cops and robbers",
which had replaced "bandits in a bandit town"). The motto is **"The House always wins"**. The player is the robber, out to
get all the cash; the enemies are **the House: casino security** (there are no police any more). It still plays as built
(rounds, the crowd, automatic weapons); **gambling events in the run are the highlight**. The project and code names
(BanditBaller, `GS`) stay. **Single-player first**; 2–4 player listen-server co-op is planned for **M6**, after
single-player is finished or nearly finished.
- **Hub:** the game starts in the safe **Market District**, the Black Market (shop + casino), its own
  map `L_Hub_Graybox` (`AGSHubGameMode`; the startup map). The "Start Run" portal (`AGSStartRunPortal`) opens the run
  map, and the run starts when it loads. The hub's gambling is where money is made.
- **Run map:** **the Strip**, `L_Strip_Graybox` (since Prompt 67): a neon casino strip at night, **400 × 400 m**, a
  **100 m ceiling**. Two 24 m boulevards cross at a 70 m round plaza with a 40 m roulette wheel set into its floor (the
  run starts beside it). They split the map into four quarters, each with its own sign colour and suit symbol:
  **Diamonds** (north-east, ice white: luxury resorts), **Hearts** (north-west, orange: show hotels, wedding chapels),
  **Clubs** (south-east, violet: bars, arcades, small casinos), **Spades** (south-west, cyan: pawn shops, motels, a big
  car park). Casino towers go through the ceiling; small buildings have flat roofs with a 4 m ramp. 52 **event spots**
  (`AGSEventSpot`: 12 per quarter, 4 round the plaza) are where events will go. It replaces the 300 × 300 m town
  `L_Town_Graybox`, which stays only as the automation tests' map (the game no longer opens it). Details:
  `docs/PROGRESS.md`, **Prompt 67**.
- **Events in a run** (planned, none built): they pay mostly in items. Slot machines everywhere; blackjack tables in
  Diamonds; bookies (side bets on yourself) in Clubs; a poker hand collected across the map and handed in in Hearts; the
  roulette plaza.

**Names in code and on screen** (Prompt 66e). Code, asset, log and test names stay; the docs use the on-screen names from
Prompt 66e on (entries before it keep the names of their time).

| In code and assets | On screen |
|---|---|
| `BeatCop` (`DA_Enemy_BeatCop`, `SM_CrowdBeatCop`, crowd type 0) | Bouncer |
| `Rusher` (`DA_Enemy_Rusher`, `SM_CrowdRusher`, crowd type 1) | Runner |
| `PatrolOfficer` (`DA_Enemy_PatrolOfficer`, `ST_PatrolOfficer`), `DA_PatrolCarbine` | Armed Guard, Guard Carbine |
| `Shield`, `Heavy`, `Grenadier`, `Sniper`, `Drone` | the same |
| light cop(s), `LightCop`, `…Cop…` functions (`DamageCop`, `GetNumCops`) | guard(s) of the crowd ("1,500 guards · 24 specials") |
| test names (`Enemies.CopLooks`, `Enemies.Rusher`, `Crowd.*`) | unchanged |

`gs.Spawn` takes the on-screen name without spaces (`Bouncer`, `Runner` = light; `ArmedGuard`, `Shield`, `Heavy`,
`Grenadier`, `Sniper`, `Drone` = full) or a full asset name (`DA_Enemy_BeatCop` = the full Bouncer); the code names alone
(`BeatCop`, `PatrolOfficer`, `Rusher`) are refused. Code helpers (`UGSDebugLibrary::FindEnemyData`, crowd `FindType`, the
MCP `spawn_enemies`) keep the code names.
- **Run:** PreRound (round 1's 3 s countdown) → Combat, where rounds roll over (Breather after every 10th) … until the
  player dies (GameOver). There is no RoundClear phase since Prompt 59. There are no market visits during a
  run. Enemies drop cash and XP as pickups: a **flat amount per enemy type, the same in every round**. Income grows
  because later rounds spawn more enemies and the player kills faster.
  - **Roll-over rounds** (M2d, Prompts 59, 61h and 64c): play stays split into rounds but feels continuous. The next
    round starts when the newest has 10% or fewer of its light cops left or 45 s after it started (`DA_RoundSettings`
    `RollOverShare` / `RoundTimeLimit`), with no countdown. A round's enemies arrive evenly over 20 s. A round clears when
    its last light cop is dead (all arrived, none alive; since Prompt 64c its special enemies don't count, and a round
    with no crowd clears with its last enemy): its bonus (fast clear = within the 45 s) is a small pop-up while play goes
    on, its pickups fly in and the profile saves. Its specials stay and fight, ones still in line still arrive, and one
    killed later pays and counts for its own round (its drops come in at the next clear). After every 10th round there is
    no roll-over: at 10% or 45 s a 10-second breather starts (nothing spawns, leftover light cops and specials keep
    chasing; a boss goes there later). Level-ups still pause for the card pick.
- **Enemies** (the House's casino security): eight types that unlock as the rounds go on (no wanted level, no agency
  tiers). **Looks** (Prompt 66e; placeholders): every type carries the House's red and a bright (glowing) part that shows
  at night: the Bouncer a black suit, white shirt and glowing red tie, empty hands; the Runner a white shirt and red
  waistcoat with a glowing band; the Armed Guard dark grey with a security cap (red badge) and a glowing red armband, the
  carbine; Shield, Heavy, Grenadier and Sniper keep their shapes in House black / dark grey with glowing red trim (the
  Grenadier lost its police cap); the Drone black with its red light. Details: `docs/PROGRESS.md`, **Prompt 66e**.
  - **Light guards** (the crowd; "light cops" in code; since Prompt 61h): every round's Bouncers and Runners are the
    crowd's (see **Crowd**): 50 in round 1, 500 in round 10, 1,500 in 20, 3,000 from 30 (more with Raise the Stakes, Prompt 76); Runners (from round 4) are 20–30%.
  - **Specials** are full enemy characters, bought each round with a budget of the round's light cops ÷ 25 (÷ 50 before
    Prompt 64b): the Armed Guard (carbine; drawn at 110%), since Prompt 62 the Shield (round 6; drawn at 125%) and since
    Prompt 63 the Heavy (round 10; drawn at 160%, at most 3 alive), since Prompt 64 the Grenadier (round 8; drawn at 115%,
    at most 4 alive), since Prompt 65 the Sniper (round 12; drawn at 115%, at most 2 alive), since Prompt 66 the Drone
    (round 14; flies; drawn at 150%, at most 4 alive). At most 60 alive. At most half of a round's specials are ranged
    (Prompt 64b). Rules for each: **New enemy types** below.
  - **The Drone** (`DA_Enemy_Drone`, `ST_Drone`'s `GS Drone Fly`, `UGSEnemyData` "Flying" and "DeathBlast" fields): a flying
    movement mode on `AGSEnemyCharacter` (no NavMesh; a static body, `StaticBodyMesh`), 3 m over whatever is under it,
    10–15 m from the player, drifting round; over low cover, round anything over 12 m. With a clear line `GA_EnemyFire`:
    a 0.7 s beep (`AimTelegraphSound`) with its red light flashing (`TelegraphFlashRate`), 3 bolts 0.2 s apart, 2.5 s.
    Shot down it explodes (`ExplodeOnDeath`): 20 to every enemy and light cop within 2.5 m flat, the player's kills.
  - **The Sniper's shot** (`GA_SniperShot`, `UGSEnemyData` "Sniper" fields, `ST_Sniper`): spawns in its own 30–45 m ring
    (`SpawnRingMin / Max`) and holds a spot 30–45 m away with a clear line (world geometry only; a new spot after 3 s
    without one), backs off inside 15 m. A red laser follows the player 1.5 s (a broken line starts it over), locks bright
    and flashing for 0.4 s (`AGSEnemyCharacter::SetAimLaserFollow / Locked`), then one visible 20,000 cm/s shot along the
    locked line (40, 80 m, `bEnemyShot`: passes enemies and light cops); 3 s before the next aim.
  - **The Grenadier's grenade** (`GA_GrenadeThrow`, `UGSEnemyData` "Grenade" fields; ranged AI with
    `bRangedNeedsLineOfSight` off): at most every 4 s, within 22 m, a lob (`AGSLobbedThrow`, `LieTime`) over cover at the
    ground under the player; a 3 m `AGSGroundMarker` fills for 1.5 s, then 25 to a player inside with no world geometry
    between them and the grenade (players only).
  - **The Heavy's ground slam** (`UGSEnemyData` "Slam" fields, a mode of `GA_MeleeAttack`): within 4 m it stops, a 3 m
    circle appears 2 m in front toward the player and stays put; after the 1.0 s wind-up a player inside takes 30 (players
    only). The circle is `AGSGroundMarker` (`AI/GSGroundMarker.*`), a shared ground marker the Grenadier also uses. Every
    Heavy drops one health orb on top of the roll (`GuaranteedHealthOrbs`).
  - **The Shield's riot shield** (`UGSEnemyShieldComponent`, `UGSEnemyData` "Shield" fields): inside its front 120° it
    stops the rifle and pistol, the Floating Gun, Razor Cards, the Lucky Coin and the Tomahawk (they damage the shield,
    grey numbers); area damage, a shot with Pierce left (`Damage.PiercesTarget`) and hits from outside the arc reach the
    body. At 0 it drops off and the enemy fights like `ShieldBrokenData` (the full Bouncer; `GetCombatData`).
  - The full Bouncer and Runner (`DA_Enemy_BeatCop`, `DA_Enemy_Rusher`) are in no round; `gs.Spawn Bouncer|Runner`
    places light ones, `gs.Spawn DA_Enemy_BeatCop` the full one.
  - Ranged enemies fire visible, dodgeable projectiles (no hit-scan). `MaxRangedShare` 0.5 counts a round's specials only
    (Prompt 64b), while a non-ranged special is unlocked (rounds 2–5 have only the Armed Guard).
  - Code names: `BeatCop` / `PatrolOfficer` / `Rusher` (renamed from MeleeBandit / RangedBandit in Prompt 57; on screen
    Bouncer / Armed Guard / Runner since Prompt 66e, see the table above).
- **Top priority (user, Prompt 61f): 3,000 enemies on screen at once.**
  - A full enemy character can't get there: 100 cost about 8.4 ms.
  - The crowd (Prompt 61f; see **Crowd** below) ran 3,000 light cops at 112–122 fps on this PC (p95 under 10 ms).
    They are one manager with a flow field and instanced, VAT-animated meshes.
  - Since Prompt 61g they can be fought; since Prompt 61h they are the rounds' Beat Cops and Rushers.
  - In real combat (Prompt 61i, three area weapons at power 5, the pistol firing) 1,000 / 2,000 / 3,000 held light cops
    and a real round 30 stayed at p95 8.2–11.5 ms with no frame over 33 ms. The estimated limit on this PC is about
    5,000 in combat (the game thread, standing in the crowd). Next: 62.
- **After death:** a run summary, then back to the hub to spend or gamble cash.
- **Playthrough progression:** cash, owned items and the gear loadout, saved to a player profile and kept across
  runs and deaths. Everything the player owns is active or usable from the start of the next run; how depends on the
  item type (M3):
  - **Usable items** (consumables) can be bought again and again to restock. Using one in a run uses it up.
  - **Gear** is bought once. In the hub the player puts it in a loadout slot, swapping out the gear in that slot. The
    loadout applies at the start of the next run.
  - Other types (abilities, powerups) are decided in M3.
  - The **shop is static**: a fixed catalogue the player works through. Its stock is never random or rerolled.
  - Casino prizes are owned items like shop purchases. Casino bets risk **cash only**, never owned items.
- **Prestige** (later milestone): the player can choose to prestige. It wipes cash and everything bought or won,
  and gives bonuses for the next playthrough based on the total cash earned in the playthrough. Only prestige
  rewards survive it.
- **Per-run progression** (reset on death): XP, level, and level-up upgrades. XP comes from pickups enemies drop,
  not instantly on the kill. A run starts with running, the slide and one normal jump; the dash is earned through the
  Dash Charge upgrade (0 charges to start, its first pick gives the first; Prompt 61d), as air jumps are through Extra
  Jump. Since Prompt 66b a run (and the hub) starts with the pistol only: slot 1 the pistol, slot 2 empty
  (`StartingWeapons` on `BP_GSCharacter`'s weapon component; the M3 loadout of up to two guns will fill it). The rifle stays
  as `DA_Rifle`; `gs.GiveWeapon Rifle` puts it in slot 2. With one gun the swap input does nothing.
  Since Prompt 66g the player holds, aims, fires and reloads the pistol with the mannequin pistol animations
  (`UGSWeaponAnimInstance`, a C++ anim instance with no anim graph, playing `DA_PistolAnims` from `DA_Pistol.AnimSet`); a
  gun without an anim set (the rifle) keeps `ABP_Unarmed`.
  Levels are endless (M2c): there is no level cap, and the XP needed per level grows by
  a fixed amount.
  - **The design changed in Prompt 70** (`docs/PROGRESS.md`, **Design update — movement, fast levels and items
    (2026-12-02)**; where older text differs, it is right). Built in Prompts 71–83 (71–76 done); until each is built the code follows the
    lines after this list.
    - **The rule:** level-up cards are numbers that make the player stronger; moves and abilities are **items**, won from
      slot machines (and later the other gambling games).
    - **Movement from the start:** running, the slide, one jump, slide-hop (a jump out of a slide keeps its speed;
      chained, up to about twice running speed) and ramp boost (sliding down a ramp builds speed). No dash and no air
      jump at the start. **Built in Prompt 71** (in the run and the hub): a hop keeps its speed in the air (×1.1 per hop
      up to `DA_SlideSettings.MaxChainSpeed` 1,800 × the Move Speed ratio); landing with the slide held, or pressed up
      to 0.15 s before, slides on at once despite the cooldown and holds its speed 0.25 s; a slide down a slope over 5°
      doesn't slow or time out and speeds up to `MaxRampSpeed` 2,250 × the ratio. Test `Movement.SlideHop`.
    - **Cards** (one Common pick; rarity multiplies as today): the seven weapons, Damage +10%, Fire Rate +8% (it speeds
      the automatic weapons too), Loaded Dice +5%, Move Speed +8%, Magnet +15%, and new: XP Gain +7%, Max Health +15,
      Regen +0.3 health a second, Armor 5% less damage taken (less each pick, never zero), Luck +5% (better rarities from
      cards and gambling, never win or lose chances), Sticky Fingers +10% cash from kills, Projectile Count +10% chance of
      one extra projectile per attack, Size +8%, Raise the Stakes +10% guards each round. Reload Speed and Bigger Mags
      are out; Dash Charge, Extra Jump, Floating Shield, Piercing Rounds, Leech, Powder Keg and Second Wind become items.
      **Built in Prompt 74:** XP Gain, Max Health, Regen, Armor, Luck and Sticky Fingers; Reload Speed and Bigger Mags out;
      the falling chance. **Built in Prompt 75:** Fire Rate on every automatic weapon, Projectile Count and Size. **Built in
      Prompt 76:** Raise the Stakes (a round that starts after a pick has `CopsByRound` x (1 + the total) light guards,
      kept for that round; its specials budget follows; at most 3,000 light guards alive, the rest come as others die)
      (the items: 78).
      Each pick of Move Speed, Magnet or XP Gain makes that card 2% less likely, never below a fifth of its start.
    - **Offers:** three cards, only the first offer's weapon card guaranteed; 3 rerolls plus one every 10 levels; 3
      banishes per run; no skip; the game pauses, and level-ups earned together are picked back to back. **Built in
      Prompt 73** (rerolls, Banish): `DA_UpgradePool.RerollEveryLevels` 10 and `BanishesPerRun` 3; a BANISH button under each
      card (`UGSUpgradeComponent::BanishCard`, through `AGSGameMode::BanishUpgradeCard`) removes the upgrade from the
      run's offers and replaces the card at once (no reroll used; owned weapons can't be; refused if too few upgrades
      would be left); `gs.Upgrade.Banish <card>`.
    - **Levels** (built in Prompt 72): 10 XP for level 2, then +5 per level; a standard run ends at level 50–200. Each level +2 MaxHealth and a
      10% heal. Starting pull range 6 m. Enemies are retuned to this pace in the rebalance, not before.
    - **Items:** Dash (+1 charge, limit 12), Extra Jump (+1, limit 12), Wall Kick (limit 5), Wall Run, Momentum, Trample
      (Legendary only), Floating Shield, Piercing Rounds, Leech, Powder Keg, Second Wind (Legendary only), Spiked Jacket.
      An item at its limit stops dropping; the first item of a run is Dash or Extra Jump; about 15–20 items by round 15.
    - **Run cash** pays for the slot machines (on the Strip's event spots); what is left is banked.
  - Today: each level-up adds 2 MaxHealth, heals 10% of MaxHealth and offers 3 random upgrade cards (Prompt 72; 10 XP for
    level 2, +5 per level; starting pull range 6 m).
  - Today every upgrade is in one of three categories:
    - **Stat Boosts:** Damage, Fire Rate, Move Speed, Magnet, Loaded Dice, and since Prompt 74 XP Gain, Max Health,
      Regen, Armor, Luck and Sticky Fingers, since Prompt 75 Projectile Count and Size, since Prompt 76 Raise the Stakes (`DA_Upgrade_*`; Reload Speed and
      Bigger Mags are kept as assets but out of the pool). Move Speed, Magnet and XP Gain get 2% less likely per pick, at least a fifth of the start
      (`UGSUpgradeData::ChanceFalloffPerPick` / `MinChanceShare`).
    - **Abilities:** Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech, Powder Keg. **Legendary
      abilities** are a sub-group: Second Wind today, more later.
    - **Weapons:** automatic attacks: Floating Gun, Razor Cards, Barbed Wire, Dynamite, Lucky Coin, Molotov and
      Tomahawk (all seven built; Prompts 38–39, 46–47, 49–52). A run holds at most 3 weapons; the rifle and pistol
      aren't part of this.
  - Each card rolls its own rarity (Common, Rare, Epic, Legendary), and a higher rarity gives a bigger pick. Nothing
    has a pick cap.
  - The 15 upgrades were built in **M2b** (after M2, before the market, M3). **M2c** reworked them (17 upgrades
    with Razor Cards and Barbed Wire); the M2b + M2c checkpoint is Prompt 48. Prompts 49–52 added the last four
    weapons (21 upgrades); the weapons checkpoint (Prompt 53) is done. The design and its rules are in
    `docs/PROGRESS.md` (**Design update — upgrade rework (M2c)**; the original list is under **Design update — M2b
    upgrades**).
  - The player must take one (no skip), but can reroll the 3 choices a limited number of times per run (3 to start, one
    more at every 10th level) and banish a card 3 times per run (Prompt 73).
  - The game pauses while the player chooses (the co-op party pause is M6).
- **Current block: M2d** (Prompts 54–83 and on, after the weapons checkpoint and before the market, M3): the theme (cops,
  then the House since 66e), Blender placeholders, dodgeable shots, roll-over rounds, 100 enemies, six new enemy types and
  the run map (the Strip, built in Prompt 67; 67b fits the crowd to it); then (Prompt 70's design) slide-hop, faster
  levels, the number cards, items and slot machines (71–83), the other gambling games, the rebalance, the placeholder
  remake and the checkpoint, whose income numbers set the M3 prices. The design is in `docs/PROGRESS.md` (**Design
  update — cops, city and round flow (M2d)**, **Design update — the House and the Strip** and **Design update —
  movement, fast levels and items (2026-12-02)**).

Systems, commands, GAS reference, tuning and known issues live in `docs/PROGRESS.md`.

## Engine and build
- Unreal Engine **5.8.4** (launcher) at `C:\Program Files\Epic Games\UE_5.8`; `.uproject` `EngineAssociation` `5.8`.
- One runtime module `BanditBaller`; targets `BanditBaller` (game) and `BanditBallerEditor`.
- Close the editor before building (ask the user; Live Coding blocks the build and new UCLASSes need a full build):

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" BanditBallerEditor Win64 Development -Project="C:\Users\bbehm\OneDrive\Documents\Unreal Projects\BanditBaller\BanditBaller.uproject" -WaitMutex
```

- Relaunch with `Start-Process` on `Engine\Binaries\Win64\UnrealEditor.exe` + the `.uproject`. MCP is ready once
  127.0.0.1:8000 accepts connections.
- The machine has no Python. Use PowerShell or the Edit tool; for long text in Bash, write it to the scratchpad and
  append it (heredocs with quotes fail).

## Layout
```
Source/BanditBaller/
  Core/       GameMode (round loop, run seed, map travel), hub GameMode, GameState, PlayerState, PlayerController,
              character, settings data classes, run random/stats, progression (XP/levels/rewards, upgrades),
              kill combo, floating shields (state on the PlayerState, visuals on the character), second wind,
              debug library + cheat commands, profile subsystem + save (permanent cash),
              map boundary (AGSMapBoundary) + collision channels, worn props (FGSMeshAttachment),
              the player's gun animations (UGSWeaponAnimInstance + UGSWeaponAnimSet; Prompt 66g),
              event spots (AGSEventSpot + EGSQuarter; Prompt 67)
  Abilities/  GAS: ASC, AttributeSet, tags, abilities, effects, ability sets
  Combat/     weapons, health/death component, target dummy, hit camera shake, critical hits, projectile + pool
              (optional homing, ignore list, finish callback), floating gun (gun actor + character component +
              settings), razor cards, barbed wire, dynamite, lucky coin, molotov and tomahawk (character component +
              settings each), thrown weapon actors + pool (lobbed throw, fire patch, tomahawk), targets
              (`GSTarget.h`: a full enemy or a light cop, shared gathers and the damage path; Prompt 61g)
  AI/         enemies, AI controller, StateTree tasks/builder, spawn finder, wave director, spawn telegraph;
              AI/Crowd/ the crowd (light cops, UGSCrowdSubsystem + settings; Prompts 61f–61g)
  Economy/    enemy-drop pickups: cash pieces, XP orbs and health orbs (actor, pool subsystem, settings)
  UI/         UMG C++ bases (HUD, run summary, ability icon, enemy health bar, upgrade choice screen + card,
              upgrade icon; the round-clear pop-up is part of the HUD since Prompt 59)
  Tests/      GSGameplayTests.cpp (editor-only, PIE-based)
  Market/     hub actors (Start Run portal; shop later)
  Casino/     planned (not created yet)
  Variant_*/  template sample code, reference only
Content/BanditBaller/
  Core (framework BPs), Abilities (GA_/GE_/ability sets), Data (DA_/DT_ tuning), Enemies, Weapons, Input,
  UI (WBP_), Materials, Maps (L_Hub_Graybox, L_Strip_Graybox the run map, L_Town_Graybox the tests' map), Characters,
  Hub (hub actors: BP_GSStartRunPortal)
Content/Art/Placeholders/  Blender placeholders: Characters, Props, Enemies, Weapons, City (the Strip's pieces),
                           Materials (M_LowPoly + MI_; Materials/Strip: the Strip's MI_Strip_* and M_StripNightSky)
Content/Python/   init_unreal.py + banditballer_toolset/ (project MCP toolset; restart the editor after edits)
Art/Blender/      Blender sources (.blend); Art/Export/<Kind>/ the FBX exports (both in git LFS)
docs/PROGRESS.md  progress log and reference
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
  `Saved/SaveGames/GSProfile.sav` as `UGSProfileSaveGame`). It survives runs, deaths and map travel. Today that is
  cash.
  - In M3 the save layout changes to two layers: **playthrough data** (cash, owned items, loadout, total cash earned
    this playthrough), which prestige wipes, and **prestige data**, which survives it. Don't build prestige before
    its milestone.
  - Owned items become active or usable at the start of the next run, by item type (usable items are used up, gear
    applies through the loadout).
  - **All cash changes go through it** (`AddCash` / `TrySpendCash`): earning in a run, spending in the shop, gambling.
    Nothing else stores cash (PlayerState has none); the HUD listens to its `OnCashChanged`.
  - Casino bets only ever take cash; owned items are never at stake.
  - It saves at each round's clear (once its vacuum has landed), at run end (death) and on quit, not on every change.
  - Automation tests use the `GSProfile_AutomationTest` slot, never the real profile.
- **All in-run randomness uses the run stream** via `UGSRunRandom` (waves, spawn positions, drops, upgrade choices,
  AI choices), never `FMath::Rand*` / `FRandRange` / `VRandCone`. Only exceptions: local cosmetics and the player's
  own predicted weapon spread/recoil. Hub randomness gets its own seeded stream, not the run stream; only the casino
  uses it (the shop is static).
- **Cash and XP per enemy are flat**: the same in every round, with no round scaling (the round clear bonus is a flat
  amount too). Income grows only through more enemies and faster kills.
- **Level-up upgrades** (M2c; full design in `docs/PROGRESS.md`, **Design update — upgrade rework (M2c)**):
  - Since Prompt 70 the cards are being changed (see **Per-run progression** and **Design update — movement, fast levels
    and items (2026-12-02)**): abilities leave the cards and become items, nine number cards join. The rules below
    (rarity, weights, weapons, no caps) still hold for the cards; the Ability category goes as Prompts 74 and 78 land.
  - Every upgrade is a Stat Boost, an Ability (Legendary abilities are a sub-group) or a Weapon.
  - Rarity is rolled for each card on the run stream, not fixed per upgrade. A pick's size is the upgrade's base
    value × the rarity multiplier: ×1 / ×1.5 / ×2 / ×3 for Common / Rare / Epic / Legendary. Whole-unit upgrades
    (Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech) give +1 / +2 / +3 and have no Rare version (a Rare roll counts as Common).
  - Rarity weights per card: Stat Boosts and Weapons 100 / 20 / 6 / 1, Abilities 100 / 10 / 3 / 0.5. Weights,
    multipliers and per-pick values live in data, never in code.
  - Legendary abilities have no rarity: each card has a fixed chance (0.8%) to be one, and a pick adds one charge.
    Second Wind charges are used one at a time.
  - **No pick caps.** A stat that reaches a natural limit gets a secondary effect instead (Loaded Dice past 100%: a
    chance of a triple-damage hit; Powder Keg past 100%: a chance of a double-size blast).
  - **Weapons:** at most `MaxWeapons` (3, in data) different weapons per run; after that only the owned ones are
    offered, as upgrades. The first level-up of a run always includes one weapon card. The first pick gives the
    weapon; every pick adds weapon power equal to its rarity multiplier (the first pick adds the multiplier − 1). Each
    point of power is one upgrade step, defined per weapon. The rifle and pistol are not weapons in this sense.
  - **Every weapon:** attacks on its own; its damage is × the player's Damage attribute and can crit (Loaded Dice);
    Piercing Rounds doesn't apply; its kills are the player's (cash, XP orb, combo, Leech, Powder Keg); it doesn't act
    while the player is dead, in a safe zone or while the game is paused; its timing follows an exact schedule (as
    GA_Fire's held fire, Prompt 31b); it has no collision; a new run removes it. Since Prompt 75 the player's Fire Rate
    divides its time between attacks, Projectile Count gives it extra projectiles at the next targets (not Barbed Wire;
    `GSCombat::RollExtraProjectiles`, `GSTargets::PickForExtras`) and Size scales its blast, ring, patch or hit width
    (`GSCombat::GetFireRate` / `GetSize`); bullets keep their size.
- **Everything goes through GAS**: stats, buffs/debuffs, abilities and item effects are AttributeSets,
  GameplayEffects and GameplayAbilities with GameplayTags. Damage always goes through `GE_Damage`
  (SetByCaller `Data.Damage`).
  - **The one exception: the crowd's light cops** have no ability system. Full characters take GE_Damage; light cops take
    `UGSCrowdSubsystem::DamageCop` (Prompt 61g).
  - The two must give the same result for the same hit: the same amount (× the player's Damage and the crit multiplier),
    the same crit roll, the same `Damage.Source.*` tag, and the kill credited to the player.
  - Weapons send each hit through `GSTargets::DamageTarget`, which picks the path. Never compute a crowd hit differently.
- **Art and placeholders** (M2d):
  - **The target look is low poly** (faceted, flat shaded, clean blocks of colour, no texture detail) with
    high-quality shaders and lighting: coloured rim light, glowing emissives with bloom, coloured shadows, soft
    gradient skies. The reference is the game RevenBlade. The art pass is M5; until then placeholders follow this
    look.
  - **Placeholder models are made in Blender** (from Prompts 55–56 on), not from engine cubes, cones and cylinders.
    That includes the player (the robber) and every enemy: very basic low poly that gives the idea of the theme and
    the final look, with props such as a security cap, a tie, a carbine and a shield. Older engine-shape placeholders are
    remade in Blender in Prompt 68.
  - No new animations yet: the models use the skeleton and the animations the game has today. The engine's mannequin sets
    on that skeleton (Pistol, Rifle) can be played: a gun's `UGSWeaponAnimSet` (Prompt 66g) is the pattern. Animation
    blueprints can't be built by tool (no anim-graph editing from Python), so weapon animation is evaluated in C++.
- **Combat only in the run map.** Enemies spawn, path and fight only in the run map, `L_Strip_Graybox` (and in
  `L_Town_Graybox`, where the automation tests play). The Market District hub map is safe: no spawns, no NavMesh, no round loop, and players there have
  `State.SafeZone` (GE_SafeZone: no firing, no damage). Shop and casino actors live only in the hub.
- **Every map has a boundary**: invisible walls around the play area and a ceiling (`AGSMapBoundary`, object type
  `GSCollision::MapBoundary`). It blocks pawns only (players and enemies); shots, traces, pickups and the camera pass
  through. The ceiling is what limits Extra Jump height (Extra Jump has no cap). Spawns stay inside it.
- **Hub and run are separate maps with separate GameModes**: `AGSHubGameMode` (`BP_GSHubGameMode`, set in
  `L_Hub_Graybox`'s World Settings) for the shop, casino and portal; `AGSGameMode` (`BP_GSGameMode`, the global default)
  for the town's round loop.
  - Single-player travels between them with `OpenLevel`. Seamless / server travel and "the whole party travels
    together" are M6.
  - Each run loads a fresh town, so run state resets by being rebuilt, not by hand-written cleanup.
  - Only what is chosen explicitly carries over a map change. Cash survives because the profile subsystem lives on
    the GameInstance.
- **Area travel** (single-player: `OpenLevel`; co-op server travel is M6).
  - The game starts in the hub.
  - The "Start Run" portal starts a run and travels the player to the Strip (`AGSHubGameMode::StartRun`,
    `BP_GSHubGameMode.RunMap`; during an automation test, `SetRunMapOverrideForTests` sends it to the town; since Prompt
    72b the override clears itself when that test ends, so the portal opens the Strip again in the same editor session). The only
    thing passed along is the seed chosen with `gs.Run.Seed` in the hub (`?GSSeed=N`).
  - Death → run summary → travel back to the hub.
  - There is no travel to the hub during a run. `gs.Market.Teleport` (open the hub) / `gs.Market.Return` (start a
    run) are debug shortcuts.
- **Tooling split**: Unreal MCP (`unreal-mcp`, http://127.0.0.1:8000/mcp, see `.mcp.json`) for editor and asset
  work; Blender MCP (`blender`, see **Blender** below) for placeholder models; file edits for C++.
- **Make one MCP call at a time**; wait for each result before the next (batch with `ProgrammaticToolset` instead).
- **Build after every C++ change**; fix errors before moving on.
- **Testing is light** (since Prompt 61j; the goal is at least half the time spent on testing before it):
  - **Which tests:** only the tests of the area the prompt touches (for example `Enemies`, `Crowd`, `Movement`, `Round`,
    `Upgrades`, `Camera`, `Map`), while working and once before the commit, e.g.
    `RunTestsByFilter("StartsWith:BanditBaller.Round")`. Not the full suite.
  - **The full suite** (`StartsWith:BanditBaller`) runs only when a prompt says so: the user asks for it at the end of
    each block of prompts and at checkpoints. If a full run finds a test that an earlier prompt broke, fix what that
    prompt made untrue and say which prompt it was.
  - **New tests:** one new test per prompt, with at most five checks, on the rules most likely to break without anyone
    noticing. Not one check per line of the prompt. A rule that is easy to see in play doesn't need a check.
  - **Existing tests:** when a change makes a test in the touched area untrue, change only what is untrue, and name the
    test and the reason in one line of the PROGRESS entry. No table.
  - **Never weaken, skip or delete a test just to get a pass.**
  - **PIE:** one short check per prompt (start, look at it, a command or two, stop). No scripted playthroughs.
  - **Reports and measurements:** only what the prompt asks for. No frame-time readings, no tables of rounds or seeds
    and no test speed passes unless the prompt asks.
  - Docs-only prompts don't run tests.
- **Commit after each working slice** (builds + works in editor). Never push without asking.

## New enemy types
The rules for every new enemy type in M2d (Prompts 61–66: Rusher, Shield, Heavy, Grenadier, Sniper and Drone, all built).
Each type's own prompt adds what is special about it; details in `docs/PROGRESS.md` (Prompt 61).
- It is a `UGSEnemyData` asset (`DA_Enemy_<Name>`) on `AGSEnemyCharacter`, with its display name, stats, MinRound,
  SpawnCost, cash and XP in data. Cash and XP are the same in every round.
- It uses `SK_LowPolyBody` with its own colours (`SlotMaterials`) and its own props made in Blender (`MeshAttachments`),
  set in `UGSEnemyData` as the other cops do, and today's animations. It must be easy to tell from every other type at
  25 m from the default camera. (`MeshScale` can change its build; the Rusher is 85% wide.)
- It is a special: in the `DA_WaveSettings` pool, bought from its MinRound with the round's specials budget (light cops
  ÷ 25 since Prompt 64b). `gs.Spawn <Name>` spawns it. Packs (`PackMin` / `PackMax`, one arrival in the spawn stream) are
  available to any type. (The Rusher of Prompt 61 is now a light cop; its full asset is in no round.)
- It is damaged, killed and paid for like any enemy: the rifle and pistol, all seven weapons, Powder Keg, crits, the
  combo, cash, the XP orb and the health orb chance work on it with no special cases beyond what its own prompt says.
- It never hurts another enemy.
- Its attacks on the player go through the usual order: dash invulnerability, a Floating Shield, Armor (since Prompt 74),
  Health, Second Wind.
- Every attack has a warning the player can react to (a glow, a ground marker or a sound).
- A per-type limit on how many can be alive at once (`MaxAliveOfType` in `UGSEnemyData`, 0 = no limit). Only that type's
  spawns wait for room; the round's other specials come past it (since Prompt 63b). The alive cap still holds every
  special back. Since Prompt 64b a round also buys no more of the type than this limit; the budget it can't spend there
  buys the other types.
- A per-type share of a generated wave (`MaxWaveShare` in `UGSEnemyData`, 0 = no limit; since Prompt 61c): the round's
  specials never have more than that share of the type by count. It works with the 50% ranged cap: a pick or pack that
  would go over isn't bought and the budget goes to the other types; a pack is cut to fit, and below PackMin none is
  bought. Since Prompt 64b the ranged cap and the shares count the round's special enemies only (not its light cops); the
  ranged cap holds while a non-ranged special is unlocked. A pack type should usually get a share, since one pick buys a
  whole pack.
- It keeps the Prompt 60 performance switches on (the `UGSEnemyData` defaults), and its one-shot effects use
  `GSEffects::SpawnOneShot`. Since Prompt 60 a living enemy is hit on its capsule, not its body mesh, so the capsule has
  to cover the body.
- It gets a new test, `Enemies.<Name>` (at most five checks, see **Testing is light**), and a row in the enemy table in
  `docs/PROGRESS.md` (Tuning values).

## Crowd
Built as a test (Prompt 61f), made fightable in Prompt 61g, and since Prompt 61h the rounds' Bouncers and Runners (code: Beat Cops and Rushers, "light cops").
Details and results are in `docs/PROGRESS.md` (**Prompt 61f**, **Prompt 61g**, **Prompt 61h**, **Prompt 67b**).
- **Rounds (61h):**
  - **Types** in `DA_CrowdSettings.Types` (0 = Beat Cop: 30 health, touch 12, 85%; 1 = Rusher: 15, touch 5, 780 cm/s,
    80% and lean, from round 4, 20–30% of a round). Health and touch × the round's `DA_DifficultyCurve` multipliers.
  - **Count:** `CopsByRound` (50 / 500 / 1,500 / 3,000 at rounds 1 / 10 / 20 / 30, flat after), x (1 + Raise the Stakes)
    for a round that starts after a pick (Prompt 76; kept per round). The newest round's count also caps the light cops
    alive, at most `DA_CrowdSettings.MaxRoundCopsAlive` 3,000.
  - **Arrival:** evenly over 20 s, 35–60 m out on cells the flow field reaches, off camera first, no markers; a cop more
    than 90 m away is moved to a new spot.
  - **Its round:** every cop carries one (0 for `gs.Spawn` / `gs.Crowd.Test`); its kills, cash, XP, damage, piles and
    "enemies left" are that round's. Run stats count kills as `BeatCop` / `Rusher`.
  - **Looks:** one instanced mesh per type; a cop within 1.5 m of the player plays the attack loop (`MM_Attack_01`,
    frames 54–84) instead of the run loop.
  - The grid is built a few rows a frame from the start of the run; tests wait for it in `BeginPIE`.
- **On the Strip (67b):**
  - **Flow field near the player only:** `FlowFieldRadius` 110 m (a rebuild about 0.4–0.75 ms, on the game thread). A cop
    on a cell the field doesn't reach is left behind and moved by the placement rule.
  - **Heights:** one walkable height per cell (`MaxSurfaceHeight`, `MaxSlopeAngle`); cells connect within `MaxStepHeight`
    80 cm, so cops take ramps onto low roofs and never walk off an edge or up a wall. Only raised areas joined to the ground
    by a ramp are walkable (cars, planters and crate tops are blocked); towers are blocked. Cops are drawn and hit at their
    cell's height. Touch, stopping and the attack loop only on the player's level (`SameLevelHeight` 2.2 m); piles merge
    within 2.2 m up or down.
  - **A swarm, not lines** (user, 67b): within `DirectLineRange` 60 m a cop runs straight at its aim point when the grid
    line is clear (`IsGridLineClear`); the aim point is beside the player by its own share of `FlankSpread` 9 m (from its
    id); the field direction blends the lower neighbours (within 45° of the best step); a cop sidesteps round the one
    ahead (`SidestepStrength`). Keep these when changing the steering: the cheapest-cell field alone makes single-file lines.
- **Combat (61g):**
  - **A light cop:** health in the crowd's arrays, drawn at its type's scale with a matching capsule, stable ids
    (`GetCopIndex` / `GetCopId`).
  - **Damage:** one damage function, `DamageCop` (see the GE_Damage rule).
  - **Weapons:** they target and hit enemies and light cops alike through `Combat/GSTarget.h` (`FGSTarget`,
    `GSTargets::GatherNearest` / `GatherInSphere` / `GatherInCylinder` / `HasClearLine` / `DamageTarget`). The crowd
    queries are `TraceCops` and `Gather*`.
  - **Kills:** a crowd kill goes through `AGSGameMode::HandleCrowdKill` → the shared `HandleKill`:
    - combo, cash and XP into piles (`AddToPile`);
    - its own 2% health orb chance;
    - Leech once per 10 crowd kills;
    - Powder Keg;
    - `OnCrowdKilled`.
  - **Powder Keg:** every chain stops after 3 links (`MaxChainLinks`).
  - **Damage numbers:** at most 60 crowd numbers; an area attack shows one total (`GSTargets::FAreaHitScope`).
  - **Death:** a dead cop stops at once, tips over and dither-fades (masked `_Dying` MIs, custom float 4), and is gone
    after 1 s.
  - Existing actor getters on weapons (`GetTarget`, `FindTarget`, …) return only full enemies; the `…Any…` versions
    include light cops.
- **What it is:** thousands of "light cops" in one manager, `UGSCrowdSubsystem` (`AI/Crowd/`).
  - No actor, AI or ASC per cop: plain arrays, a 1 m flow field toward the player, spatial-hash separation and touch
    damage (one hit every 0.5 s for the whole crowd, the nearest cop's damage, GE_Damage).
  - Drawn with one instanced static mesh per type that plays baked loops (AnimToTexture VAT: `SM_CrowdBeatCop`,
    `SM_CrowdRusher`, `M_CrowdVAT`).
  - Tuning is in `DA_CrowdSettings` on BP_GSGameMode.
  - 3,000 ran at 112–122 fps on this PC.
- **Commands:** `gs.Crowd.Test <N>` (0 removes them all) and `gs.Crowd.Stats [Seconds]`.
  - `gs.Crowd.Hold <N> [Round]` (Prompt 61i, measuring): keeps N light cops alive (30% Rushers) at that round's health and
    touch, refilled 35-60 m out; round-0 cops (in no round's enemies left). 0 turns it off and removes them; a new run
    turns it off. `gs.Crowd.Stats` also reports kills / hits a second, piles, damage numbers, effects, per-weapon and
    kill-path times (`Core/GSFrameProfile`, only while sampling), every frame over 33 ms and the cops alive every 5 s.
    `gs.Debug.AutoFire 1` presses fire every frame (the weapon fires at its own rate).
  - Measuring aids: `gs.Crowd.RunCircle <S> [R]`, `gs.Crowd.RunRoute <S> X1 Y1 X2 Y2 ...` (metres, looped; 67b), `gs.Crowd.Look [Pitch]`, and the cvars `gs.Crowd.KeepLook <Pitch>` (holds the
    camera's pitch every frame, against the pistol's recoil; 0 = off), `gs.Crowd.Shadows` and
    `gs.Crowd.Draw`.
- Tests `Crowd.Test`, `Crowd.Combat`, `Crowd.Rounds`, `Crowd.Hold` and `Crowd.Strip`. `TODO(co-op)`: single-player only (damage numbers through a local, non-RPC notify; pile looks not replicated).
- **The look:** `SK_CrowdBeatCop` (`Art/Blender/CrowdBeatCop.blend`: the Bouncer, the body with the white shirt front and
  tie merged (no cap or baton since Prompt 66e), each vertex on one bone) → AnimToTexture.
  - `ConvertSkeletalMeshToStaticMesh` gives `SM_CrowdBeatCop`.
  - `DA_CrowdBeatCop_VAT` holds the bake: bone mode, one influence, `MF_Unarmed_Jog_Fwd`, frames 0–53.
  - `M_CrowdVAT` and one `MI_CrowdBeatCop_*` per colour (`UpdateMaterialInstanceFromDataAsset` fills their VAT
    parameters).
  - It all lives in `/Game/Art/Placeholders/Enemies/Crowd/`. To re-bake, see **Prompt 61f** in `docs/PROGRESS.md`; the fade material and `_Dying` MIs: **Prompt 61g**.

## Conventions
- C++ classes use the `GS` prefix (`AGSGameMode`, `UGSWaveDirector`); asset prefixes `BP_`, `DA_`, `DT_`, `GA_`,
  `GE_`, `ST_`, `WBP_`, `M_`, `MI_`, `IA_`, `IMC_`.
- Enemy names: `BeatCop`, `PatrolOfficer` and `Rusher` in code, assets, logs and tests (on screen and in `gs.Spawn`:
  Bouncer, Armed Guard, Runner; the table under the game summary) (`DA_Enemy_BeatCop`, `ST_PatrolOfficer`, `DA_PatrolCarbine`, `DA_Enemy_Rusher`, …). Before Prompt 57 they were MeleeBandit /
  RangedBandit / BanditCarbine; older PROGRESS.md entries keep those names. Only the project name (BanditBaller, the
  module, `LogBanditBaller`, the `BanditBaller.` test prefix) keeps "Bandit".
- An enemy's look lives in its `UGSEnemyData`: `Mesh` (`SK_LowPolyBody`), `SlotMaterials` (one `MI_` per body slot,
  instances of `M_LowPoly`, whose `TelegraphAmount` drives the wind-up glow) and `MeshAttachments` (props, the same
  `FGSMeshAttachment` the player uses). A ranged enemy's gun is `Weapon->Mesh`, not an attachment.
- Tuning lives in a `UPrimaryDataAsset` subclass (`UGS…Settings`, `Const`), with an asset in `Data/` assigned on
  `BP_GSGameMode` or the owning Blueprint.
- Native gameplay tags only, in `Abilities/GSGameplayTags.*`.
- File-local constants and helper functions (anonymous namespace, `static`) get names unique to their file, e.g.
  `MaxDynamiteThrowsPerFrame`, not `MaxThrowsPerFrame`. The unity build compiles several `.cpp` files as one, so two
  files with the same local name break the build (it did in Prompt 52).
- Debug commands: `gs.` prefix, cheat-only, implemented in `UGSDebugLibrary` and registered in
  `GSCheatCommands.cpp`. Clients forward them through `ServerExecDebugCommand`. Debug toggles are `gs.Debug.*`
  cvars.
- Logs: `LogBanditBaller`, with bracketed prefixes for noisy systems (`[wave]`, `[cash]`, `[dmg]`, `[shot]`, `[ttk]`, `[xp]`, `[profile]`, `[upgrade]`, `[combo]`, `[blast]`, `[heal]`, `[shield]`, `[secondwind]`, `[gun]`, `[cards]`, `[wire]`, `[dynamite]`, `[coin]`, `[molotov]`, `[tomahawk]`, `[round]` one line per finished round, with health orbs and damage dealt by source).
- Tests: PIE-based latent tests in `Tests/GSGameplayTests.cpp`, built from the `GSTests` helpers (`BeginPIE`,
  `WaitUntil`, `Step`, `EndPIE`, …). `BeginPIE` opens `L_Town_Graybox` first (pass `HubMap` for the hub), since the
  editor starts in the hub. The tests still play their runs in the town: `BeginPIE` points Start Run there
  (`AGSHubGameMode::SetRunMapOverrideForTests`; it lasts until the test ends, pass, fail or abort); only
  `Map.StartRunPortal` and `Map.Strip` clear it early and go to the Strip. `EndPIE` only requests the end: before a second `BeginPIE` in the same test, wait for
  `GetPIEWorld() == nullptr`. When appending, keep the closing `#endif` last.
- Keep tests fast without changing what they check:
  - Wait on conditions (`WaitUntil`), not fixed times.
  - For long game-time waits (phase timers, spawns, the vacuum, jumps and falls), use `SpeedUpWorld(D)` at the start
    and `RestoreWorldSpeed()` at the end. That is the PIE world's time dilation plus no editor throttling. Use ×4 for
    timers and spawns, ×3 for movement.
  - Shorten real-time widget durations on the test's own widget instance with `SetFloatProperty` (e.g. the HUD's
    banner lengths).
  - Never edit tuning assets or gameplay code to make a test faster.
- Commit messages: short imperative title, then a body listing what changed.

## Unreal MCP notes
- Tool-search mode: `list_toolsets`, `describe_toolset` (get schemas first), `call_tool` with the full
  `toolset_name` and the **bare** `tool_name`.
- Useful toolsets: `ObjectTools` (get/set properties; property names from `list_properties`), `AssetTools`
  (save_assets), `BlueprintTools`, `DataAssetTools`, `DataTableTools`, `MaterialInstanceTools`, `UMGToolSet`,
  `EditorToolset.EditorAppToolset` (StartPIE/StopPIE, CaptureEditorImage), `EditorToolset.LogsToolset`,
  `AutomationTestToolset`, `SlateInspectorToolset`, `ProgrammaticToolset`, project
  `banditballer_toolset.toolsets.BanditBallerTools`.
- After `ObjectTools.set_properties` on a Blueprint CDO (e.g. `BP_GSGameMode.Default__BP_GSGameMode_C`), run
  `BlueprintTools.compile_blueprint` before saving/PIE. Otherwise spawned instances keep the old value.
- Console commands: `BanditBallerTools.console_command` (runs in PIE when PIE is running, else in the editor world;
  since Prompt 56). The old way still works: `SlateInspectorToolset` → `Observe(ref "")`, `Snapshot` to find the
  textbox right after the "Cmd" combobox, then `Click` + `Type <ref> "<command>" submit=true`.
- Screenshots in PIE: `console_command("shot")` (game view only) or `"shot showui"` (with the HUD and the editor
  frame) writes `Saved/Screenshots/WindowsEditor/ScreenShotNNNNN.png`; read it with the Read tool. `slomo 0.1` first
  catches a jump or dash mid-move. MCP calls arrive within a frame or two now, so wait with PowerShell `Start-Sleep`
  between a command and the screenshot (camera blends take ~1 s).
- Debug execs for camera checks: `GSAim 1|0` (aim down sights), `GSSwapShoulder`, `GSRun <s>` (hold forward input),
  besides `GSAimAt`, `GSJump`, `GSFire`, `GSPress <InputTag>`. `GSAimAt` solves on the camera boom (since Prompt 61b),
  so one call puts the crosshair on the point from any camera preset.
- Camera (Prompt 61b): presets in `DA_PlayerMovementSettings.CameraPresets` (0 = the camera before 61b; default 3
  since Prompt 61e: 2.5x the distance and 1.5 m higher), picked with the cvar `gs.Camera.Preset` (-1 = the asset's default); the aim view
  with `gs.Camera.AimArm` / `gs.Camera.AimFOV`; tilt-shift with `gs.Camera.TiltShift 0..1` (0 = off, no pass).
  Changes apply at once in the hub and in a run. Screenshots compare best with the same preset.
- PIE: `remove_from_scene` is refused (teleport below KillZ instead). Round 1 Combat starts 3 s in, so send
  `gs.God 1` / `gs.Round.Pause 1` right after starting PIE. With the editor in the background PIE runs at ~3 FPS:
  set `/Script/UnrealEd.Default__EditorPerformanceSettings` `bThrottleCPUWhenNotForeground` false in memory for
  timing work, then restore it.
- Uncapped frame timing (Prompt 61f):
  - The editor caps PIE at `/Engine/Transient.UnrealEdEngine_0` `SmoothedFrameRateRange` (upper 120) whatever
    `t.MaxFPS` says. Raise it in memory and put it back.
  - Measure in the editor viewport (F11 immersive, editor maximized: 2560 × 1392): a separate PIE window reports 0 render
    thread time.
  - Force native resolution with `r.Editor.Viewport.OverridePIEScreenPercentage 0` and `r.ScreenPercentage 100`.
- Full editor Python (the `unreal` module: asset creation, `MaterialEditingLibrary`, `AnimToTextureBPLibrary`, …):
  - Write a script file and run `console_command("py \"<absolute path>\"")`.
  - Read its output from the `LogPython` lines in `Saved/Logs/BanditBaller.log`.
  - `ProgrammaticToolset` is only a sandbox for chaining MCP tool calls.
- `CaptureViewport` shows the editor world, not PIE; use `CaptureEditorImage` (base64 PNG; decode with PowerShell).
- Tests: stop PIE, then `AutomationTestToolset` → `DiscoverTests`. Area tests: `RunTests(["BanditBaller.Round.PhaseLoop",
  ...])` or `RunTestsByFilter("StartsWith:BanditBaller.Round")`. Full suite (only when a prompt asks for it):
  `RunTestsByFilter("StartsWith:BanditBaller")`, about 6.5 minutes (379 s for 88 tests in Prompt 66). Tests that use the
  real dash input need a Dash Charge pick first (`GrantFirstDashCharge`): the run starts without the dash. Tests that use
  the rifle give it first (`GiveWeaponTo(GetPC(), FindWeaponData("Rifle"))`): the run starts with the pistol only (Prompt 66b). The editor console also works:
  `Automation RunTests BanditBaller`. Each result has a `duration` for speed checks.
- Playing in PIE through MCP: still too slow to fight (each call is a round trip). Read live round state with
  `ObjectTools.get_properties` on `...UEDPIE_0_L_Town_Graybox...:PersistentLevel.BP_GSGameState_C_0` (`RoundPhase`,
  `WaveEnemiesTotal/Remaining/Alive`). Clear waves with `gs.God 1` + `gs.KillAll`, and read results from the `[round]`
  / `[upgrade]` log lines (the log file flushes a few seconds late). Click run-summary buttons with
  `SlateInspectorToolset.Click` on the "Return to Market" button ref.

## Blender
- Blender **5.3** at `C:\Program Files\Blender Foundation\Blender 5.3`, driven through the **MCP for Blender** server
  (`mcp-for-blender`, started with `uvx`; entry `blender` in `.mcp.json`, with `BLENDER_MCP_SAFE_MODE=1` and
  `DISABLE_TELEMETRY=true`). Setup and versions: `docs/PROGRESS.md`, **Blender MCP setup**.
- **Before a prompt that makes models, Blender must be open with its MCP server started:** 3D viewport → `N` →
  **MCP for Blender** tab → **Start MCP Server** (localhost, port 9876). The add-on ("MCP for Blender") must be enabled
  under Edit → Preferences → Add-ons. If it isn't running, ask the user to start it; don't work around it.
- **Session start check:** confirm both `unreal-mcp` and `blender` are connected (the `blender` server's tools load
  only when Claude Code starts; Blender itself is needed only when a prompt uses it).
- **Save the open .blend file before running code in Blender** (`execute_blender_code` runs Python in the open
  scene, and nothing undoes it). Safe mode blocks file access, network, subprocesses and code that keeps running.
  It also blocks appending from another .blend (`bpy.data.libraries.load`).
  - To bring in a mesh from another file, import its FBX from `Art/Export/` (operators are allowed).
  - To start a new file from an existing one, open it and Save As before changing anything, as
    `CrowdBeatCop.blend` was made from `LowPolyBody.blend`.
- **Only this project's Claude Code session uses Blender's MCP server.** Don't connect a second client (Claude
  Desktop, Cursor, another session) to it, and keep it on localhost: the socket has no authentication.
- **The Claude desktop app runs as a Windows (MSIX) package**: anything it starts that *creates* files under
  `%APPDATA%` / `%LOCALAPPDATA%` gets a private copy in `%LOCALAPPDATA%\Packages\Claude_pzs8sxrjxfjjc\LocalCache`.
  So run uv installs and updates (`uvx mcp-for-blender install-addon`, `uvx mcp-for-blender@latest update`, new Python
  versions) in a normal PowerShell from the Start menu, not from this session or the app's terminal panel. Otherwise
  uv's Python links break and the add-on lands where Blender can't see it.

## Placeholder models
"Make it in Blender" means this section. Set up in Prompt 56; details and the reasons in `docs/PROGRESS.md`
(**Prompt 56**).
- **Style:** very basic low poly that gives the idea of the theme (the House: the robber against casino security) and of the final look. Flat shaded
  (every face `use_smooth = False`, FBX smoothing "Face"), clean blocks of colour from a few plain materials, no
  textures, no UVs needed.
- **Budget:** props up to about 300 triangles; characters and vehicles up to about 2,000.
- **Size and axes:** real size. X forward, Z up after import: Blender +X = Unreal +X, Blender +Z = Unreal +Z, Blender
  +Y = Unreal −Y. Props point along +X (a barrel, a baton). Bodies face −Y in Blender (Unreal +Y, as the mannequins;
  the character's mesh component turns them to face +X).
- **Origin:** at the base (a cap, a crate) or the grip (a weapon). Props worn on a body sit on their bone's joint.
- **Names:** meshes `SM_<Name>` / `SK_<Name>`, materials `MI_<Name>` (instances of `M_LowPoly`). A Blender material's
  name becomes the Unreal slot name (`Rubber`, `Top`, …).
- **Folders:** Blender sources `Art/Blender/<Group>.blend` (`Props.blend`, `LowPolyBody.blend`, `CrowdBeatCop.blend`
  for the crowd test's merged cop, `ShieldCop.blend` for the Shield's helmet and riot shield, `HeavyCop.blend` for
  the Heavy's armour, `GrenadierCop.blend` for the Grenadier's vest and grenade, `SniperCop.blend` for the Sniper's
  rifle, boonie hat and shot tracer, `Drone.blend` for the Drone (a static prop file, Unit Scale 1), `HouseSecurity.blend` for the Bouncer's shirt and
  tie, the Armed Guard's security cap and armband (made from `LowPolyBody.blend`), `Strip.blend` for the Strip's
  buildings, signs, wheel, landmarks, cars and street props (static, Unit Scale 1; safe mode allows no classes, lambdas,
  callbacks or stored scripts, so each call carries its own helper functions); one file per group);
  exports `Art/Export/<Kind>/<Asset>.fbx`; Unreal `/Game/Art/Placeholders/<Kind>/` with Kind = Characters, Props,
  Enemies, Weapons or City, and `/Game/Art/Placeholders/Materials/` for `M_LowPoly` and the `MI_` colours.
- **Units (important):**
  - Static props: the file's Unit Scale is 1.0 and a Blender unit is a metre.
  - Anything on the `SK_Mannequin` skeleton (`LowPolyBody.blend` and everything modelled around the body): Unit Scale
    0.01 and a Blender unit is a centimetre (lengths still display in metres). Otherwise the FBX puts a ×100 scale on the
    `root` bone and the animations shrink the body 100 times. The armature object must be named `root` (it becomes the
    root bone).
- **The routine** (FBX; glTF was tried and is not used, see PROGRESS):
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
- **Worn props** (a mask, a bag, a cap): model them in `LowPolyBody.blend` around the body with the origin on the
  bone's joint, export as static meshes, and list them in the character's `MeshAttachments` (`FGSMeshAttachment`,
  `bModeledInMeshSpace` on): they then sit exactly as modelled, with no hand-tuned offsets.

Enabled plugins of note: ModelContextProtocol + AllToolsets, GameplayAbilities, StateTree, GameplayStateTree,
EnhancedInput, CommonUI, ModelingToolsEditorMode, PCG, AnimToTexture (Experimental; since Prompt 61f, for the crowd
test's vertex animation textures). No online subsystems yet.
