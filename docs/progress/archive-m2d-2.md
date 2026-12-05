# BanditBaller — Progress archive: M2d, Prompts 62 on

Unchanged from docs/PROGRESS.md (moved in Prompt 67c). Index: `docs/progress/archive.md`. Entries that leave
docs/PROGRESS.md are added at the end of this file.

## M2d — The House and the Strip (continued)

### Prompt 62 — Shield
The second new enemy type, a special: a slow cop behind a riot shield (CLAUDE.md "New enemy types").
- **`DA_Enemy_Shield`** (a copy of `DA_Enemy_BeatCop`: `ST_BeatCop`, `DA_EnemyAbilities_BeatCop`, the same body and
  animations):
  - body 60 health, speed 312 (0.6 × the full Beat Cop's 520) ±10%;
  - a bash while the shield is up: 15 damage, 0.6 s wind-up (the body glows), 0.8 s recovery;
  - MinRound 6, SpawnCost 2, $20 and 20 XP;
  - drawn at 125% with a 125% capsule (`MeshScale` / `CapsuleScale`, like the Patrol Officer's 110%);
  - in the `DA_WaveSettings` specials pool next to the Patrol Officer, so the cap of 60 full enemies applies.
    `gs.Spawn Shield`.
- **The shield** (`AI/GSEnemyShieldComponent.*`, on every `AGSEnemyCharacter`, active only when `UGSEnemyData::ShieldHealth`
  > 0; new "Shield" fields on `UGSEnemyData`):
  - Shield health 150 × the round's health multiplier (like the body).
  - It covers `ShieldArc` 120° of the front, judged by the direction the hit flies (its trace: a shot, a projectile's
    sweep, the Tomahawk's leg; else from the attacker to the enemy).
  - **Stopped** inside the arc: the rifle and pistol, the Floating Gun, Razor Cards, the Lucky Coin and the Tomahawk (a
    rule in code, by `Damage.Source.*`). A stopped hit takes its damage off the shield, not the body, in the damage
    path (`UGSAttributeSet`), plays a small spark and click, and shows a grey number (`UGSHUDWidget::AddShieldDamageNumber`,
    `ShieldHitColor`, through the local `AGSPlayerController::NotifyShieldHit`, `TODO(co-op)`).
  - **Through to the body:** hits from outside the arc; area damage (Dynamite, the Molotov, Barbed Wire, Powder Keg); and
    a shot with Pierce left: GA_Fire tags a target hit that still has Pierce left with the new `Damage.PiercesTarget`,
    and it uses one Pierce as for any enemy.
  - **Turning:** while the shield is up the movement doesn't turn the enemy; the component turns it toward its target
    at `ShieldTurnRate` 120°/s, and its bash doesn't snap round to the player.
  - **Breaking at 0:** an explosion and a sound, the shield drops off (detached, falls with physics against the world
    only, removed after `ShieldDropLifetime` 5 s), and from then on the enemy fights like `ShieldBrokenData` =
    `DA_Enemy_BeatCop`: its speed (× this enemy's own rolled factor) and its melee values
    (`AGSEnemyCharacter::GetCombatData`, read by `GA_MeleeAttack` and the StateTree's attack range).
- **Look** (Blender, `Art/Blender/ShieldCop.blend`, made by opening `LowPolyBody.blend` and saving it as a new file, so
  `LowPolyBody.blend` is untouched; exports in `Art/Export/Enemies/`):
  - `SM_RiotHelmet` (126 triangles) on `head`: a dark navy shell with a smoked visor;
  - `SM_RiotShield` (212 triangles, 56 × 108 cm, a simple collision hull for the drop) on `spine_03` in front of the
    body: grey-blue face, dark rim, a white band;
  - darker riot gear on the body: `MI_Shield_Top` / `_Trousers` / `_Gloves` / `_Shoes`, and `MI_RiotHelmet_*`,
    `MI_RiotShield_*`.
- **The Tomahawk's** hit result now carries its leg's direction (TraceStart / TraceEnd), so the shield can judge it.
- **Test** `Enemies.Shield` (four checks, see the test table). The first run fired the pistol half a second after it was
  equipped and the shot didn't land; the aim now waits at least 0.6 s of game time (timing only).
- **Enemies tests:** all five pass (`CopLooks`, `CorpseLimit`, `DodgeableShots`, `Rusher`, `Shield`). Full suite not run
  (light testing).
- **PIE check** (town, round paused, `gs.Spawn Shield 2`): two dark, helmeted cops with tall shields walked up and bashed;
  four pistol shots into one's front showed grey "45"s and broke its shield (the body stayed at 60), the shield fell flat
  on the ground, and both fought on without shields.
- **Decided here, to confirm:**
  - The shield's health scales with the round like the body.
  - A stopped hit isn't damage dealt in run stats, doesn't count for the combo and shows no hit marker; a crit still
    multiplies it.
  - The Tomahawk keeps flying and the Lucky Coin keeps bouncing after a stopped hit (the hit is spent on the shield).
  - After the break the speed keeps this enemy's rolled factor (no new random draw).
  - While the shield is up it doesn't snap to face the player when it bashes; it turns at 120°/s.
  - The dropped shield falls with physics and is gone after 5 s.
  - The Shield carries no baton (it bashes with the shield); after the break it hits with the Beat Cop's values.
  - The new art lives in a new `ShieldCop.blend`, because `LowPolyBody.blend` has your uncommitted changes.

### Prompt 63 — Heavy
The third new enemy type, a special: a big, slow, armoured cop whose attack is a ground slam the player can step out of
(CLAUDE.md "New enemy types").
- **`DA_Enemy_Heavy`** (a copy of `DA_Enemy_BeatCop`: `ST_BeatCop`, `DA_EnemyAbilities_BeatCop`, the same body and
  animations):
  - 480 health, speed 260 (half the full Beat Cop's 520) ±10%;
  - MinRound 10, SpawnCost 6, `MaxAliveOfType` 3, $40 and 40 XP, `GuaranteedHealthOrbs` 1;
  - drawn at 160% with a 160% capsule (`MeshScale` / `CapsuleScale`): about 2.9 m tall, so it towers over the crowd;
  - in the `DA_WaveSettings` specials pool (now Patrol Officer, Shield, Heavy), so the cap of 60 full enemies applies.
    `gs.Spawn Heavy`.
- **The ground slam** (new "Slam" fields on `UGSEnemyData`: `SlamRadius` 300, `SlamForwardOffset` 200,
  `SlamMaxHeightDifference` 200; 0 radius = the normal forward sweep, so every other type is unchanged). It is a mode of
  the existing melee ability (`GA_MeleeAttack`), so the chase stops at `AttackRange` 400 (4 m) as for any melee cop:
  - At the start of the 1.0 s wind-up the Heavy stops and faces the player, and the slam's centre is fixed on the ground
    2 m in front of it toward the player (a trace down to world geometry). A ground marker appears there and stays put.
    The body glows as usual.
  - When the wind-up ends the slam lands: every living player whose centre is within 3 m of the centre (flat) and whose
    feet are within 2 m up or down takes `AttackDamage` 30 × the Heavy's Damage through GE_Damage, so dash i-frames, a
    Floating Shield and Second Wind apply as for any hit. Players only: light cops and other enemies are never hit.
  - Then a 1.2 s recovery. If the slam is cancelled (the Heavy dies in the wind-up) the marker goes with it.
- **The ground marker** (`AI/GSGroundMarker.*`, `AGSGroundMarker`, new and shared; the Grenadier will use it):
  `SpawnMarker(World, Location, Radius, Duration)` puts down a bright red glowing ring at the full radius and a dark red
  disc that grows from the centre to the ring as the time runs out (from 8% to 100%), 2–3 cm above the ground; no
  collision, shadow or navigation effect; it lingers 0.25 s after it finishes. Meshes `SM_GroundRing` / `SM_GroundDisc`
  (Blender, `Props.blend`, 1 m radius) with `MI_GroundMarker_Ring` / `_Fill`. Not replicated (`TODO(co-op)`).
- **The guaranteed health orb** (`FGSKillInfo::GuaranteedHealthOrbs`, `AGSGameMode::HandleKill`): every Heavy that dies
  drops one health orb on top of the usual 20% roll, counted in run stats like any dropped orb.
- **Look** (Blender, `Art/Blender/HeavyCop.blend`, made by opening `LowPolyBody.blend` and saving it as a new file, so
  `LowPolyBody.blend` is untouched; exports in `Art/Export/Enemies/`, worn props with `bModeledInMeshSpace`):
  - `SM_HeavyChest` on `spine_04` (front and back plates, a yellow band), `SM_HeavyPauldron_L` / `_R` on `upperarm_l` /
    `upperarm_r`, `SM_HeavyHelmet` on `head` (with a face guard and a dark visor);
  - steel-grey armour (`MI_Heavy_Armor`), a yellow trim (`MI_Heavy_Trim`), a dark visor (`MI_Heavy_Visor`), a
    near-black under-suit (`MI_Heavy_Top` / `_Trousers`); gloves and shoes reuse the Shield's.
- **Spawn height fix:** `AGSEnemyCharacter::SpawnEnemy` placed a new enemy's capsule using the unscaled half height, so
  an enemy with `CapsuleScale` above 1 spawned partly in the ground. It now uses the scaled half height (the Patrol
  Officer's 110% and the Shield's 125% benefit too).
- **NavMesh and the map's gaps** (checked, no change needed): the NavMesh agent is 35 cm in radius and 144 cm tall;
  the Heavy's capsule is about 54 cm in radius and 2.8 m tall.
  - An editor script measured the gaps between the town's cover pieces: 97 under 115 cm (7 × 10 cm, 8 × 16, 13 × 20,
    8 × 26, 8 × 29, 14 × 45, 26 × 55 and 13 × 73 cm). Only the 73 cm gaps (between shacks and crates) are wider than the
    agent but narrower than the Heavy; a NavMesh probe (checked on open ground first) found no NavMesh in any of them, so
    nothing paths through them.
  - Overhead: the only geometry between 1.44 and 2.8 m over walkable ground is stacked crates sitting on crates, which
    stand on no NavMesh.
  - In the PIE check the Heavies walked to the player from their spawn points (12–25 m out); a long walk through the
    outskirts was not tried. Nothing in the map or the NavMesh was changed.
- **Test** `Enemies.Heavy` (three checks, see the test table). Enemies tests: all six pass (`CopLooks`, `CorpseLimit`,
  `DodgeableShots`, `Heavy`, `Rusher`, `Shield`). Full suite not run (light testing).
- **PIE check** (town, round paused, `gs.Spawn Heavy 3` with light cops): the Heavies stood about twice the light cops'
  height; each slam's red circle showed clearly on the road with its fill growing; with god mode off at 1000 health, 6
  slams took 1000 → 820 (30 each); `gs.KillAll` on the three dropped 4 health orbs (3 guaranteed, 1 rolled).
- **Decided here, to confirm:**
  - The slam's damage scales with the round like every enemy attack (30 at round 1).
  - "Inside the circle" = the player's centre within 3 m (flat) and feet within 2 m up or down.
  - The guaranteed orb drops whoever killed the Heavy.
  - The marker goes when the slam is cancelled (the Heavy dies in the wind-up).
  - The Heavy turns to face the player when it starts a slam (no turn-rate limit), and the circle doesn't follow the
    player after that.
  - The slam is a mode of the existing melee ability, so the Heavy reuses `ST_BeatCop` and `DA_EnemyAbilities_BeatCop`.
  - The spawn height now uses `CapsuleScale` for every enemy.
  - The armour lives in a new `HeavyCop.blend`; the marker meshes in `Props.blend`.
  - Gloves and shoes reuse `MI_Shield_Gloves` / `MI_Shield_Shoes`.

### Prompt 63b — Fix: a type at its limit doesn't hold up the specials
A small fix after Prompt 63. Before it, a round's specials queue stopped whenever its next arrival's type was at its
`MaxAliveOfType`: from round 10, with 3 Heavies alive and a Heavy next in line, none of that round's Patrol Officers or
Shields arrived.
- **`UGSWaveDirector::BringForwardArrivalWithRoom`** (called before each special is placed, in `SpawnDueEnemies` and
  `SpawnNextBatchNow`): when the next arrival's type is at its limit and the alive cap has room, it walks the queue's
  arrivals from the front of the line and moves the nearest one whose type has room to the front. A pack moves as one
  block. Every other arrival keeps its order, so the waiting ones come as soon as their type has room. If no type in the
  queue has room, nothing moves and the queue waits as before (the "limit reached; its spawns wait" line).
- Log: one line per round, `[wave] Round 10: Heavy at its limit 3 alive; 1 x PatrolOfficer from further back comes
  first.` (Verbose after that).
- **Unchanged:** the alive cap (60) still holds every special back; the purchase and the round stream (the same seed
  buys the same specials; only the order they arrive in can differ once a limit is reached); the spawn pace; the crowd.
- Test hook `AddToQueueBackForTest(Round, Data)`: one enemy at the far end of a round's line (the round's counts follow).
- CLAUDE.md "New enemy types": the `MaxAliveOfType` line says only that type's spawns wait.
- **Test:** one check added to `Enemies.Heavy` (1b): with 3 Heavies alive and Heavies still queued, a Patrol Officer put
  at the back of the same round's line arrives while the 3 Heavies are alive and the Heavies stay queued. Enemies tests:
  all six pass. `Round.RangedCap` and `Crowd.Rounds` stay untrue (Prompts 62 and 63) until the full run in Prompt 66.
- **PIE check** (town, god mode, `gs.Round.Set 30`: 22 specials, 4 Heavy, 13 Patrol Officers, 5 Shields): after the
  window 21 were alive, every Patrol Officer and Shield among them; only the 4th Heavy waited, at its limit.
- **Decided here, to confirm:**
  - "Nearest" is the closest arrival in line; it moves to the front and everyone else keeps their order.
  - A pack is moved whole; if its type has room for only part of it, the rest follows by the usual cut-short rule.

### Prompt 64 — Grenadier
The fourth new enemy type, a special: a cop who keeps his distance and lobs grenades over cover (CLAUDE.md "New enemy
types").
- **`DA_Enemy_Grenadier`** (a copy of `DA_Enemy_PatrolOfficer`: `ST_PatrolOfficer`, sight 25 m):
  - 45 health, the Patrol Officer's speed (430 ±12%), MinRound 8, SpawnCost 2, $15 and 15 XP, `bRanged`, no gun;
  - the ranged AI keeps 12–20 m (`PreferredRangeMin/Max` 1200 / 2000) and backs off inside 8 m (`RetreatRange`);
  - drawn at 115% with a 115% capsule (`MeshScale` / `CapsuleScale`);
  - in the `DA_WaveSettings` specials pool (Patrol Officer, Shield, Heavy, Grenadier), so the cap of 60 full enemies
    applies. `gs.Spawn DA_Enemy_Grenadier`.
- **The grenade** (`Abilities/GSGameplayAbility_GrenadeThrow.*` → `GA_GrenadeThrow`, in `DA_EnemyAbilities_Grenadier`; new
  "Grenade" fields on `UGSEnemyData`, `GrenadeRadius` 0 = none, so every other type is unchanged):
  - It carries the `Ability.Attack.Ranged` tag, so the ranged StateTree's attack state starts it like a burst. It refuses
    within `GrenadeInterval` 4 s of its last throw and when the target is past `GrenadeRange` 22 m (flat); the tree then
    repositions and tries again.
  - It stops, faces the player and lobs a grenade (`AGSLobbedThrow`, the Dynamite's lob, over cover) at the ground under
    where the player stands at that moment (no lead). A 3 m `AGSGroundMarker` (the Heavy's) appears there at once and
    fills for `GrenadeFuseTime` 1.5 s. The grenade lands after `GrenadeFlightTime` 1.0 s, lies there and explodes when the
    1.5 s are up; then a 0.6 s recovery.
  - The blast: every living player whose centre is within 3 m (flat) and feet within 2 m up or down, and with nothing
    solid (WorldStatic / WorldDynamic) on the line from 30 cm above the grenade to the player's body, takes
    `GrenadeDamage` 25 × the Grenadier's Damage (set at the throw) through GE_Damage, so dash i-frames, a Floating Shield
    and Second Wind apply. Players only: no light cop and no full enemy is hurt.
  - Effect `SimpleExplosion`, sounds `VR_click3_Cue` / `VR_negative_Cue` (the Dynamite's placeholders).
  - Log `[grenade]` (Verbose): one line per throw and per blast. Counters for tests: `GetGrenadesThrown`,
    `GetGrenadeBlasts`, `GetLastBlastHits`, `GetLastBlastBlocked`.
- **`UGSEnemyData::bRangedNeedsLineOfSight`** (new, default true): the ranged AI's "move to firing range" no longer waits
  for a clear line when it is off (the Grenadier), so it lobs from behind cover.
- **`FGSLobLaunch::LieTime`** (new, default 0): seconds a lob lies on the ground after landing before `OnLanded`. Dynamite
  and the Molotov keep 0 (unchanged). A lob launched with no material now clears a pooled actor's old material override.
- **Look** (Blender, `Art/Blender/GrenadierCop.blend`, made by opening `HeavyCop.blend` and saving it as a new file;
  exports in `Art/Export/Enemies/`):
  - `SM_GrenadierVest` (300 triangles) on `spine_04`: a tan chest rig with dark straps over the shoulders and six olive
    grenades with orange bands on the front (`MI_Grenadier_Rig`, `MI_Grenadier_Strap`, `MI_Grenade_Body` / `_Band` /
    `_Fuse`);
  - `SM_Grenade` (72 triangles, real size, origin at its centre): the thrown grenade with fuse and spoon, drawn at ×2.5
    in flight (`GrenadeScale`); the band glows faintly orange;
  - an olive top (`MI_Grenadier_Top`), dark trousers (`MI_Grenadier_Trousers`), the Shield's black gloves and shoes, the
    navy police cap.
- **Test** `Enemies.Grenadier` (four checks, see the test table). Enemies tests: all seven pass. No existing test needed a
  change. `Round.RangedCap` and `Crowd.Rounds` stay untrue (Prompts 62 and 63); fixed in Prompt 64b.
- **PIE check** (town, god mode, round paused, `gs.Spawn DA_Enemy_Grenadier 3`): they stood 12–16 m out and each threw
  about every 4 s; in `slomo 0.1` the red circle filled round the player with a grenade lying at the player's feet and
  another in the air. The tan rig and the olive top read clearly at 15 m.
- **Decided here, to confirm:**
  - No wind-up glow: the circle is the warning. The Grenadier throws at once and stands still for 0.6 s after.
  - Throws are at least 4 s apart (counted from the last throw), not exactly every 4 s: in between it repositions.
  - The ranged AI starts its attack inside 20 m with no clear line needed; the ability itself refuses past 22 m.
  - The landing is the ground under the player (a trace down), so a jumping player is targeted where they would land
    straight below.
  - The grenade's damage scales with the round like every enemy attack (25 at round 1).
  - "Inside the circle" is the Heavy's rule; "nothing solid between" is one line from 30 cm above the grenade to the
    player's capsule centre, world geometry only (pawns don't block it).
  - A grenade already thrown still explodes if the Grenadier dies (then applied as the player's own damage if the
    Grenadier is gone); a new run drops it unexploded.
  - The vest's grenades are part of the vest mesh; there is no grenade in the hand.
  - The new art lives in `GrenadierCop.blend`, made from `HeavyCop.blend`, because `LowPolyBody.blend` has your
    uncommitted changes.

### Prompt 64b — Special enemies: twice as many, half ranged
Data and the wave purchase only; no enemy's stats or behaviour changed.
- **Twice as many specials:** `DA_WaveSettings.CrowdPerBudgetPoint` 50 → **25** (the class default too), so a round's
  specials budget is its light cops ÷ 25 (round 10: 20, round 20: 60, round 30: 120).
- **The ranged cap counts the specials only:** `MaxRangedShare` 0.4 → **0.5** (asset and class default), measured
  against the round's bought specials. `UGSWaveDirector::PurchaseWave` / `PurchaseWaveFromStream` lost their
  `OtherEnemies` parameter (the light cops were added to the total since Prompt 61h, so the cap limited nothing). A ranged
  pick that would go over isn't bought and the budget goes to the other types.
- **`MaxWaveShare`** (the per-type share) is measured against the specials too. No type in the real pool has one.
- **A round buys at most `MaxAliveOfType` of a type:** a type with a limit is bought at most that many times a round
  (the Heavy 3, the Grenadier 4); the budget it can't spend there buys the other types. `DA_Enemy_Grenadier`
  `MaxAliveOfType` **4**.
- **Unchanged:** the 60 full enemies alive (`MaxAliveEnemies`), the light cops, the same seed giving the same rounds.
  `MaxGeneratedEnemies` 150 cuts nothing: the budget peaks at 120 (3,000 ÷ 25) and the cheapest special costs 2, so a
  round has at most 60 specials up to round 35 (seed 5801: at most 54); not raised.
- The `[wave]` round line adds the specials' ranged share ("specials 50% ranged (cap 50%)").
- **Specials by type, seed 5801** (from `Round.RangedCap`):

  | Round | Light cops | Budget | Patrol Officer | Shield | Heavy | Grenadier | Total | Ranged |
  |---|---|---|---|---|---|---|---|---|
  | 5 | 250 | 10 | 5 | – | – | – | 5 | 100% |
  | 10 | 500 | 20 | 1 | 4 | 1 | 2 | 8 | 38% |
  | 20 | 1,500 | 60 | 8 | 9 | 3 | 4 | 24 | 50% |
  | 30 | 3,000 | 120 | 22 | 25 | 3 | 4 | 54 | 48% |

- **Tests** (Round tests, `Crowd.Rounds`, Enemies tests: all 20 pass; no new test):
  - `Round.RangedCap` (untrue since Prompt 62): rewritten for the new rules on the real pool: asset values (0.5, 25,
    Grenadier 4); the purchase rule on the old pool at the new share; a ranged-only pool spends its whole budget (was:
    buys nothing); real rounds 6–30 over 10 seeds: at most half of the specials ranged, never more of a type than its
    alive limit, budget = light cops ÷ 25 and spent; rounds 1–35 under `MaxGeneratedEnemies`; the same seed gives the same
    round 20; round 7's real specials at most half ranged; logs the rounds 5 / 10 / 20 / 30 report above.
  - `Crowd.Rounds` (untrue since Prompt 63): "specials = crowd ÷ 50 ÷ 2" became "the specials spend crowd ÷ 25" (the
    specials cost 2 to 6 now).
  - `Round.WaveDirector`: only the check's text ("budget 50 / 50 = 1" → "none is unlocked before round 2"; still 0).
  - `Round.WaveBudget`: one budget point per 25 light cops and round 12's budget 28 (were 50 and 14).
  - `Round.BiggerWaves`: one budget point per 25 light cops (was 50).
  - `Round.TypeShareCap`: `MaxRangedShare` 0.5 (was 0.4).
  - `Enemies.Heavy`: a round now buys at most 3 Heavies, so two more are put in round 10's line by hand
    (`AddToQueueBackForTest`) for the alive limit to hold back (checks 1 and 1b unchanged).
  - `Enemies.Rusher`: its pack-only test copy clears the Rusher's `MaxWaveShare` 0.3 (counted against the specials it
    would forbid the lone pack); its alive-limit step puts four Rushers in round 4's line by hand (a round buys no more
    than the limit of 3, and a pack of 4 no longer fits under it).
- **PIE check** (town, god mode, seed 6420, `gs.Round.Set 20`): "specials budget 60.0, 0.0 left, specials 50% ranged (cap
  50%)", 24 specials (8 Patrol Officers, 9 Shields, 3 Heavies, 4 Grenadiers), all 24 alive after the window, the HUD at
  "1,500 cops · 24 specials".
- **Decided here, to confirm:**
  - The ranged cap holds only while a non-ranged special is unlocked. Rounds 2–5 have only the Patrol Officer (ranged), so
    a strict 50% would leave them with no specials at all; they stay all Patrol Officers (twice as many as before).
  - Once the Heavy and Grenadier reach their per-round limits and the ranged share is full, the rest of the budget goes to
    Shields, so late rounds are about half Shields (round 30: 25 of 54).
  - `CrowdPerBudgetPoint` and `MaxRangedShare` changed in the class defaults as well as the asset (the asset uses them).

### Prompt 64c — A round clears with its crowd
Special enemies hang back (Patrol Officers at 15–25 m, Grenadiers at 12–20 m) or wait behind an alive limit, and since
64b there are twice as many, so they held back each round's bonus and pickups. A round now goes by its light cops.
- **The clear** (`UGSWaveDirector`, `FGSRoundWave::IsClearReached`): a round with a crowd clears when all of its light
  cops have arrived and none is alive; its specials don't count. `OnRoundCleared` fires once (`FGSRoundWave::bCleared`),
  and the GameMode does what a clear always did: the bonus (no damage between its start and its clear; fast clear inside
  `RoundTimeLimit`), the pop-up, the vacuum and the save. A round with no crowd (tests) clears with its last enemy, as
  before.
- **Its specials stay:** the cleared round stays among the open rounds while its specials are alive, telegraphing or
  still in line, so they keep arriving (outside a breather), fighting and counting toward the alive caps. It leaves once
  they are gone too (`QueuedRetires`; log "Round N's last special is gone"). A special killed after its round cleared
  pays as usual, and its kill, cash and XP count for its own round in the run stats (their record was already keyed by
  the enemy's round); its drops stay on the ground until the next clear's vacuum.
- **Roll-over and the breather count the crowd only:** `IsRollOverReady` uses `FGSRoundWave::GetRuleTotal` (its light
  cops) and `GetRemaining` (light cops not yet killed): the next round at 10% of the crowd left or 45 s; the breather by
  the same rule. The breather already held every round's spawns, cleared rounds' included, so no special arrives in it.
- **"Enemies left"** (`GetRemaining`, the GameState's `WaveEnemiesRemaining`, `gs.Debug.Round`) is a round's light cops.
  `gs.Debug.Round` shows "N of M light cops left, K specials left … cleared". The HUD's "cops · specials" (alive) is
  unchanged. `GetTotal` / `WaveEnemiesTotal` still count every enemy of the round.
- `ForceClearOpenRounds` (`gs.Round.Skip`) returns the rounds it newly clears; a round already cleared just leaves.
- The `[wave] Round N cleared` line adds "K still to beat" (its specials left).
- **Unchanged:** death, the level-up pause, the same-seed rule, the bonus amounts.
- **Test** `Round.CrowdClear` (four checks, see the test table). Round tests and `Crowd.Rounds`: all 14 pass. Changed,
  because the roll-over and the clear now count the crowd only:
  - `Round.AliveCap100`: its "one kill rolls the newest round over" kills a light cop of the round (a special kill no
    longer moves the roll-over).
  - `Round.RollOver`: the 10% point is 10% of round 15's light cops (was all its enemies); each round's specials are
    killed before its last light cop, so their drops are in its clear's vacuum and save for the kills / cash / save checks
    (a special killed after the clear drops where it falls).
- **PIE check** (town, god mode, no `gs.KillAll`: Barbed Wire at 6 Legendary picks killed the crowd, auto-pick on): rounds
  1–3 cleared on their own in 29.2 / 30.5 / 31.5 s, each paying $50 (fast clear). Rounds 2 and 3 cleared with "2 still to
  beat" and "3 still to beat": their Patrol Officers stood 21 m out, outside the ring, and kept shooting; round 4 started
  with 3 rounds open (2 and 3 kept open for their Patrol Officers).
- **Decided here, to confirm:**
  - A cleared round stays "open" in the director (not in the run stats) until its last special is gone: its specials
    still arrive, are capped and are counted alive; the run-stats record closes at the clear, so later damage taken
    doesn't count against it.
  - The clear of a round with all its light cops dead but specials still telegraphing or in line happens at once; they
    arrive afterwards.
  - `WaveEnemiesTotal` stays every enemy of the round; only "enemies left" became the light cops.
  - The fast-clear clock still starts at the round's start and stops at the crowd's clear.

### Prompt 65 — Sniper
The fifth new enemy type, a special: a long-range threat with a clear warning (CLAUDE.md "New enemy types").
- **`DA_Enemy_Sniper`** (a copy of `DA_Enemy_Grenadier` with its grenade removed):
  - 40 health, speed 400 ±10%, MinRound 12, SpawnCost 3, `MaxAliveOfType` 2, $20 and 20 XP, `bRanged`;
  - drawn at 115% with a 115% capsule;
  - in the `DA_WaveSettings` specials pool (Patrol Officer, Shield, Heavy, Grenadier, Sniper), so the cap of 60 full
    enemies applies. `gs.Spawn DA_Enemy_Sniper`.
- **Its own spawn ring** (`UGSEnemyData::SpawnRingMin / SpawnRingMax`, new, 0 = DA_SpawnSettings'): the Sniper's 30–45 m.
  `UGSSpawnLocationFinder::FindSpawnLocations` takes the ring; the wave director's arrivals and `gs.Spawn` pass the type's.
- **Position** (`ST_Sniper`, built with `gs.Editor.BuildEnemyStateTree sniper`): Idle → Position → Attack → Position;
  Position and Attack go to Back Off when the player is inside `RetreatRange` 15 m, then Position.
  - `FGSStateTreeTask_SniperPosition`: done at once when 30–45 m from the player (`PreferredRangeMin / Max`) with a clear
    line; otherwise it walks to a spot 33–42 m out, near its current bearing first (±60°, then anywhere), with a clear
    line from 1.6 m up (run stream). Done on arrival or after `RepositionMaxTime` 8 s.
  - `FGSStateTreeTask_SniperAttack`: stands, turns toward the player (360°/s) and starts the aim whenever it can. With no
    clear line for `SniperRelocateTime` 3 s it goes for a new spot; between shots, once the player is outside 30–45 m too.
  - A "clear line" (`AGSEnemyCharacter::HasClearShotAt`) is world geometry only (WorldStatic / WorldDynamic) from the
    shoulder to the player's chest: pawns don't block it, as the shot passes through them.
- **The aim** (`Abilities/GSGameplayAbility_SniperShot.*` → `GA_SniperShot`, in `DA_EnemyAbilities_Sniper`; new "Sniper"
  fields on `UGSEnemyData`, `SniperFollowTime` 0 = none, so every other type is unchanged). Asset tag
  `Ability.Attack.Ranged`; it starts only with a clear line and `SniperShotCooldown` 3 s after its last shot. A
  per-frame world timer drives it, so it pauses with the game:
  1. **Follow** (`SniperFollowTime` 1.5 s): a thin red laser from the muzzle to the player's chest, every frame; the
     Sniper turns with it. A broken line starts the follow over (the laser goes out until the line is back).
  2. **Lock** (`SniperLockTime` 0.4 s): the laser stops following and holds the line from the muzzle through where the
     chest was (to the first wall, or 80 m), thicker and brighter, flashing at 10 Hz, with `SniperLockSound` and the
     body's wind-up glow. The Sniper doesn't turn.
  3. **The shot**: one pooled `AGSProjectile` along the locked line (no spread), `bEnemyShot` (hits a player or world
     geometry, passes through enemies and light cops), `DA_SniperRifle`: 40 × the Sniper's Damage, `ProjectileSpeed`
     20,000 cm/s, `Range` 80 m, through GE_Damage (dash i-frames, a Floating Shield and Second Wind apply).
  - Log `[sniper]` (Verbose): one line per lock and per shot. Counters for tests: `GetShotsFired`, `GetLastLockTime`,
    `GetLastShotTime`.
- **The aim laser, changed** (`AGSEnemyCharacter`): the Patrol Officer's laser along the facing (unused since Prompt 59b)
  is replaced. `SetAimLaserFollow(Target)` draws from the muzzle to the target's chest every frame (stopped by walls),
  `SetAimLaserLocked(Start, End)` holds a line, `ClearAimLaser()` hides it; `GetAimLaserMode` / `GetAimLaserEnd` for
  tests. Thickness and brightness come from the data (`SniperLaserThickness` 6 / `SniperLockedLaserThickness` 10 cm,
  `SniperLaserIntensity` 20 / `SniperLockedLaserIntensity` 80 on the material's "Intensity"). It shows only with
  `AimLaserMaterial` (`MI_SniperLaser`, an instance of M_XPOrb). `GetAimPoint` gives the chest point. Local only
  (`TODO(co-op)`).
- **Look** (Blender, `Art/Blender/SniperCop.blend`, made by opening `GrenadierCop.blend` and saving it as a new file):
  - `SM_SniperRifle` (248 triangles, 140 cm, origin at the grip, Unreal `Weapons/`): a long rifle with a scope whose lens
    glows red, a cheek rest, a muzzle brake and folded bipod legs (`MI_SniperRifle_Body` / `_Metal` / `_Lens`); it is the
    weapon's mesh on `hand_r` (yaw 90 like the carbine), muzzle at (97, 0, 3.5);
  - `SM_SniperBoonie` (130 triangles) on `head`: a wide-brimmed dark boonie hat (`MI_SniperBoonie_Cloth` / `_Band`);
  - `SM_SniperTracer` (22 triangles, Unreal `Weapons/`): the shot, a glowing spike with a 1.5 m tail, drawn ×2 long
    (`MI_SniperTracer`, M_XPOrb, orange-white);
  - near-black dark gear: `MI_Sniper_Top`, `MI_Sniper_Trousers`, the Shield's black gloves and shoes.
  - Exports: `Art/Export/Props/SM_SniperRifle.fbx`, `SM_SniperTracer.fbx` (next to the carbine and bolt),
    `Art/Export/Enemies/SM_SniperBoonie.fbx`.
- **Test** `Enemies.Sniper` (four checks, see the test table). Enemies tests: all eight pass; also `Round.RangedCap` and
  `Spawn.LocationFinder` (the pool and the spawn finder changed). No existing test needed a change.
- **PIE check** (town, god mode, round paused, `gs.Spawn DA_Enemy_Sniper`, the player moved to 43 m, `slomo 0.15`): the
  Sniper stood on the church plaza and aimed; from the player's camera (preset 3) the following laser showed as a thin
  red-orange line from the rifle to the robber's chest, and once locked as a bright thick beam past the player with the
  Sniper's body glowing; after the shot it was gone.
- **Decided here, to confirm:**
  - "Clear line" ignores pawns (enemies and light cops don't block the Sniper, since its shot passes through them).
  - The Sniper keeps 30–45 m between shots too: a player who walks inside 30 m makes it move to a new spot after its
    current aim (inside 15 m it backs off at once, even mid-aim).
  - During the lock the body glows (the wind-up glow) as well as the laser; the laser keeps flashing for the whole 0.4 s.
  - The locked line runs to the first wall or 80 m, through the player's spot; the shot flies along it from the muzzle.
  - The 3 s wait counts from the shot; a broken line during the follow starts the 1.5 s over without ending the aim.
  - The shot's damage is the round's Damage multiplier × 40, like every enemy attack (40 at round 1).
  - The Sniper's hat is a boonie; the new art lives in `SniperCop.blend`, made from `GrenadierCop.blend`, because
    `LowPolyBody.blend` has your uncommitted changes.

### Prompt 66 — Drone
The sixth and last new enemy type, a special: the first flying enemy, a small black security quadcopter that hovers,
beeps and shoots (CLAUDE.md "New enemy types").
- **How it flies: a flying movement mode on `AGSEnemyCharacter`, not an actor of its own.** Everything that makes something
  an enemy is keyed on `AGSEnemyCharacter`: the wave director's alive cap and per-type limit, the kill path (cash, XP and
  health orbs, the combo, Leech, Powder Keg), round scaling, health bars, GE_Damage, and every weapon's targeting through
  `GSTargets`. A separate actor would need its own version of each, or a base class split out of the enemy. CharacterMovement
  already has a flying mode with collision and sliding along walls, and at most 4 drones are alive, so the cost doesn't matter.
- **`UGSEnemyData`, new fields** (0 / off = every walking type unchanged):
  - "Flying": `bFlying`, `HoverHeight` 300, `FlyingCapsuleRadius` / `HalfHeight` (45 / 45 on the Drone: a ball),
    `DriftSpeed` 150, `ClimbSpeed` 400, `MaxFlyHeight` 1,200 (above the ground under the player), `LookAhead` 400.
  - "Look": `StaticBodyMesh` (a static body instead of the skeletal `Mesh`, its slots get `SlotMaterials`) and
    `TelegraphFlashRate` (the wind-up glow flashes on and off this many times a second; 6 on the Drone).
  - "Ranged": `AimTelegraphSound` (played by `GA_EnemyFire` when the aim telegraph starts: the beep).
  - "DeathBlast": `DeathBlastRadius` 250, `DeathBlastDamage` 20, `DeathBlastMaxHeight` 400, `DeathBlastDamageEffect`
    (GE_Damage), effect and sound (the Powder Keg's placeholders, at 0.8).
- **`AGSEnemyCharacter`:** a flying type gets `MOVE_Flying` (no gravity, no NavMesh), its own round capsule that ignores
  pawns (it never bumps the player or another enemy; walls, the map boundary and its ceiling still stop it), spawns at its
  hover height over the spawn point (`SpawnEnemy`), looks from its centre for a clear line, and fires from its weapon's
  `MuzzleOffset` on its body (the Drone's gun has no mesh). `MaxFlySpeed` follows MoveSpeed. A static body
  (`StaticBodyComponent`) replaces the skeletal mesh. The tick stays on while a flashing glow is on. A gun with no mesh is
  no longer attached to `hand_r`.
- **The flight** (`FGSStateTreeTask_DroneFly`, the whole of `ST_Drone`: Idle → Fly; `gs.Editor.BuildEnemyStateTree drone`):
  - Every 0.1 s it plans: a spot on a circle 10–15 m round the player (`PreferredRangeMin/Max`, radius rolled on the run
    stream); farther out it heads straight in, on the circle it drifts round at 150 cm/s, and the drift may turn round every
    4–9 s (run stream).
  - Height: its capsule centre `HoverHeight` above the top of whatever is under it and under a point 4 m ahead (so it rises
    over crates, walls and low roofs before it gets there).
  - Anything it would have to climb above `MaxFlyHeight` to clear (a tower, a landmark): it tries ±40°, ±80°, ±120° (drift
    side first) and takes the first way it can clear; boxed in, it holds and turns its drift round.
  - Inside the map boundary (4 m from its walls) and 1.5 m under the ceiling.
  - It faces the player (360°/s) and starts its attack whenever it isn't attacking, is within 15 + 5 m and has a clear line.
- **The attack:** `GA_EnemyFire` (`DA_EnemyAbilities_Drone`), unchanged code: the 0.7 s aim telegraph (now with the beep,
  `/Engine/EngineSounds/1kSineTonePing`, and the red light flashing), then 3 shots 0.2 s apart (`DA_DroneGun`: 300 rounds
  a minute, 5 damage, the Patrol Officer's bolt at 2,800 cm/s, 3.5° spread, aimed at the player's chest where it is at each
  shot), then 2.5 s (`BurstRecovery`). It keeps drifting during all of it.
- **Shot down** (`AGSEnemyCharacter::ExplodeOnDeath`, after the kill is counted): it explodes at once. Every full enemy and
  light cop within 2.5 m flat and 4 m up or down (so it reaches the ground under it) takes 20 through `GSTargets::DamageTarget`
  (GE_Damage / `DamageCop`), from the killer's ASC when the player shot it down, so the blast's kills are the player's (cash,
  XP orb, health orb chance, combo, Leech, Powder Keg). Players are never in the gather. New `Damage.Source.DroneBlast` and
  `EGSDamageSource::DroneBlast` ("Drone blast" in the run stats). The body hides (no ragdoll, no corpse) and the actor goes
  0.2 s later. Log `[drone]` one line per blast.
- **Its drops:** the kill's location is the ground under it (`AGSEnemyCharacter::FindGroundBelow`), so the cash, the XP
  orb, a health orb and a Powder Keg blast start on the ground below it.
- **`DA_Enemy_Drone`:** 20 health, 650 cm/s ±10%, MinRound 14, SpawnCost 1.5, `MaxAliveOfType` 4, $10 and 10 XP, `bRanged`,
  drawn at 150%; in the `DA_WaveSettings` specials pool (Patrol Officer, Shield, Heavy, Grenadier, Sniper, Drone), so the
  cap of 60 full enemies, the 50% ranged cap and "a round buys at most 4" apply. `gs.Spawn DA_Enemy_Drone`.
- **Look** (Blender, `Art/Blender/Drone.blend`, a new file; `Art/Export/Enemies/SM_Drone.fbx` →
  `/Game/Art/Placeholders/Enemies/SM_Drone`, 460 triangles, 60 × 60 × 23 cm, origin at its centre): a flattened octagonal
  black body with a tapered top, four arms, motors and two-blade rotors, a camera turret under the nose, landing skids, and
  the red light (a dome on top and a band on the nose). Slots `DroneBody` / `DroneRotor` / `DroneLight` / `DroneLens` →
  `MI_Drone_Body` / `_Rotor` / `_Light` / `_Lens` (M_LowPoly). Only the light glows on the wind-up (`TelegraphColor` red
  ×60; the others black), and it glows faintly red the rest of the time.
- **Which weapons can hit it** (PIE: four drones flying with their AI round a player in god mode, all seven weapons, the
  player's Damage at 0.03 so they lived; damage by source over 12 s; and the code):

  | Weapon | Hits a drone? | Why |
  |---|---|---|
  | Rifle, pistol | yes | aimed at it |
  | Floating Gun | yes (+17 in 12 s) | aimed at its centre |
  | Razor Cards | yes (+7) | home on its centre |
  | Lucky Coin | yes (+4) | homes on its centre; bounces to and from drones |
  | Dynamite | yes (+4; every blast "target hit") | the 3 m blast is centred over the landing at body height, 2.55 m from a drone 3 m up |
  | Molotov | **no** (every patch "0 enemies in it") | the patch reaches 2 m up; the drone is 3 m up. It still throws at drones (they're often the nearest) |
  | Tomahawk | **no** (+0) | flies level at the throw height (1.4 m) with a 30 cm sweep; the drone's capsule starts at 2.55 m. It still throws at drones |
  | Barbed Wire | **no** (+0) | it holds 10–15 m away, outside the ring; and a drone right over the ring is 2.04 m above the player's centre, just past its 2 m reach |
  | Powder Keg | yes, under 3 m away | its blast is a 3 m sphere from where the enemy died on the ground |
- **Test** `Enemies.Drone` (four checks, see the test table). Measured: 4 beeps before 4 bursts of 3, each beep 0.7 s and
  each burst's first shot 0.7 s after its beep began (off by 0.001 s), flying at 3.00 m; the blast took a Beat Cop 60 → 40,
  two light cops 30 → 10, the farther ones and the player nothing.
- **Tests changed** (one line each): `UI.RoundHUD` killed a full enemy and expected "enemies left" to drop, untrue since
  Prompt 64c (enemies left = light cops), so it kills a light cop of the round; `Round.BiggerWaves` required the budget left
  to be under the cheapest special, untrue since Prompt 66 (the Drone at 1.5 is ranged and can be held back by the ranged cap
  or its limit of 4), so it compares with the cheapest non-ranged type still below its per-round limit.
- **Full suite:** 88 tests; 86 passed, then the two above were fixed and pass (`UI.RoundHUD`, `Round.BiggerWaves`).
  Prompts 62–65 broke nothing else.
- **PIE check** (town, god mode, `gs.Spawn DA_Enemy_Drone 4`): the four held 10.8–14.4 m from the player at 3.00 m up,
  attacking; seen from the default camera they were small black quadcopters with red lights against the skyline. The weapon
  check above was the same session.
- **Round 30 with every special, measured as Prompt 61i's Part 4:** town, the editor maximized on the main monitor, PIE in
  the F11 immersive viewport at 2560 × 1392, screen percentage 100, frame cap lifted, throttling off; camera preset 3 held at
  pitch −35, god mode, cop shadows on, XPGain 0; Barbed Wire, Dynamite and Molotov at power 5, Powder Keg 10 picks, the
  pistol on `gs.Debug.AutoFire`; seed 6301, standing on the ring road at (0, −83 m); `gs.Crowd.Stats 60` from the start of
  round 30's Combat. Round 30's specials: 25 Shields, 16 Patrol Officers, 4 Drones, 4 Grenadiers, 3 Heavies, 2 Snipers
  (54, budget 120; 48% ranged). Nothing was changed to make it faster.

  | fps | Frame avg / p95 / worst | Game thread avg / p95 | Most light cops alive | Most full enemies alive | Frames over 33 ms |
  |---|---|---|---|---|---|
  | 141.3 | 7.08 / 9.43 / 23.54 ms | 5.60 / 8.60 ms | 2,470 (at 20 s) | 38 (at 20 s) | 0 |

  - The most alive are from the 5 s samples (light / full: 6 / 0, 757 / 12, 1,429 / 23, 1,933 / 30, 2,470 / 38, 2,301 / 33,
    2,000 / 28, 1,750 / 28, 1,659 / 27, 1,410 / 27, 1,261 / 22, 1,157 / 22, 1,857 / 33); round 30 is a breather round, so the
    breather came at 45 s and round 31 at 55 s.
  - The worst frame is a garbage collection at 1.1 s. 31.6 kills and 207 hits a second.
  - Against Prompt 61i's Part 4 (30 Patrol Officers, half the specials): 141.0 fps, 7.09 / 8.55 / 26.72 ms, game 5.08 /
    8.00 ms, peak 2,454 light cops and 29 specials. Twice the specials cost about 0.5 ms of game thread on average and 0.9 ms
    at frame p95. The p95 is well under 16.7 ms, so no costs are named.
- **Decided here, to confirm:**
  - Flying is a movement mode on the existing enemy (above), with its steering in one StateTree task.
  - "About 3 m above the ground" is the capsule centre 3 m above whatever is under it, a crate or a roof included: it rises
    over low cover and roofs it can clear, and goes round anything that needs more than 12 m over the player's ground.
  - The blast is measured flat (2.5 m) with 4 m up or down, so a drone 3 m up reaches the cops under it; measured in 3D from
    its centre, 2.5 m would hardly reach the ground.
  - The blast does a flat 20 (no crit, not × the player's Damage), like an enemy's explosion; it's the player's damage when
    the player shot the drone down (otherwise nobody is credited).
  - The drone's own kill is counted before its blast, so the blast's kills come after it in the combo.
  - Its drops and a Powder Keg blast start on the ground under it (the toss lands there anyway).
  - The beep is the engine's 1 kHz ping, the light flashes 6 times a second, and the shots have the carbine's 3.5° spread.
  - It keeps drifting while it beeps and shoots (it doesn't stop like the Patrol Officer).
  - Drawn at 150% (90 cm across) so it reads at 15 m; the capsule is a 45 cm ball.
  - Health 20 scales with the round like every enemy (52 at round 14).
  - The new art lives in a new `Drone.blend` (`LowPolyBody.blend` has your uncommitted changes).

### Prompt 66f — Fix: Molotov and Tomahawk don't aim at Drones
A small fix after Prompt 66 (it runs before 66e). Both weapons picked the nearest enemy, often a Drone, which neither can
reach (the Molotov's patch reaches 2 m up, the Tomahawk flies level at 1.4 m, a Drone hovers at 3 m), so the throw was wasted.
- **`bCanTargetFlyingEnemies`** (new, "Targeting", default on) on the settings of every weapon that picks a target:
  `UGSMolotovSettings`, `UGSTomahawkSettings`, `UGSDynamiteSettings`, `UGSFloatingGunSettings`, `UGSLuckyCoinSettings`,
  `UGSRazorCardsSettings`. **Off on `DA_MolotovSettings` and `DA_TomahawkSettings`**; on for the other four (they reach a
  Drone). Barbed Wire picks no target and has none.
- **With it off** the weapon's candidates (`GSTargets::GatherNearest`) lose the flying full enemies (`GSTargets::RemoveFlying`,
  `GSTargets::IsFlying`: `UGSEnemyData::bFlying`; light cops never fly), then it picks by its usual rule among the rest, full
  enemies and light cops alike. With only flying enemies in range it finds no target, so it doesn't throw (nothing banked,
  as with nothing in range) and throws as soon as something else comes into range. Each component honours the setting in all
  its target picks (Dynamite's "anything in range" and target, the Lucky Coin's target and bounces, the Floating Gun's,
  Razor Cards' and the Tomahawk's targets, the Molotov's).
- **Unchanged:** damage, timing, ranges, and what a throw hits on its way (a Tomahawk still hits anything on its line).
- **Test changed:** `Enemies.Drone` gets a fifth check (asked for by the prompt): a still Drone 5 m away and a still Beat
  Cop on the ground 9 m away: the Molotov and the Tomahawk both throw at the Beat Cop; once it is gone, with only the Drone
  in range, neither throws in 6 s of game time (longer than both intervals) and neither finds a target. The Enemies tests,
  `Upgrades.Molotov` and `Upgrades.Tomahawk` pass (their settings copies inherit the off; they have no Drones).
- **PIE check** (town, god mode, Damage 0.01, `gs.Spawn DA_Enemy_Drone 4`, `gs.Spawn DA_Enemy_BeatCop 3`, Molotov and
  Tomahawk granted): every bottle in 15 s went at a Beat Cop, the Beat Cops took the fire and the tomahawks, and all four Drones
  kept 20 / 20 health.
- **Decided here, to confirm:**
  - The setting is on all six targeting weapons (on for four), so each weapon's data says whether it may target a flyer.
  - The Lucky Coin's bounces follow the same setting as its first target.

### Prompt 66b — Start with the pistol
A run starts with the pistol in slot 1 and slot 2 empty (was the rifle and the pistol), and the pistol has a placeholder
model. Runs after 66f. Better guns will come from the Black Market (M3) with a loadout of up to two; none of that is built.
- **The starting guns are on the character:** `UGSWeaponComponent::StartingWeapons` on `BP_GSCharacter`'s weapon component
  (it was already a data list there), now `[DA_Pistol]` (was `[DA_Rifle, DA_Pistol]`). The hub uses the same character, so it
  has the pistol only too. A loadout can fill both slots later through the same list.
- **No gameplay code changed for it:** `GA_SwapWeapon` already refused with fewer than two guns (no sound, no error);
  reloading, aiming and the automatic weapons don't care how many guns there are; `gs.GiveWeapon Rifle` (it existed) puts
  the rifle into the empty slot 2 and equips it, and the swap input then works both ways. New query
  `UGSWeaponComponent::GetWeaponDataAt(Index)` (tests).
- **The HUD** shows only the equipped gun's name and ammo, as before ("Pistol 12 / 12"); it never listed the second slot, so
  the empty slot is simply not shown.
- **The rifle** stays as `DA_Rifle` (still the engine cube). No number changed: the pistol is still 45 damage, 300 rounds a
  minute, 12 rounds, 1.2 s reload.
- **The pistol model** (Blender, `Art/Blender/Props.blend` with the other props; `Art/Export/Props/SM_Pistol.fbx` →
  `/Game/Art/Placeholders/Weapons/SM_Pistol`): a low-poly semi-automatic, 160 triangles, flat shaded, the slide 20.5 cm from
  its back to the muzzle (23 × 3 × 18 cm with the slanted grip), origin at the top of the grip, +X forward. A dark frame,
  trigger guard and sights (`MI_Pistol_Frame`), a dark brown grip (`MI_Pistol_Grip`) and a lighter steel slide
  (`MI_Pistol_Slide`, the part that reads against the robber's dark clothes).
- **Seated in the right hand** (`DA_Pistol.MeshTransform` on `hand_r`, measured in PIE on the idle pose): the grip runs down
  the palm along the fingers with its top 2 cm into the palm from the wrist, the slide toward the wrist, and the barrel along
  the robber's forward (its direction · his forward = 1.00, almost level). The first try, the carbine's yaw 90, pointed the
  barrel sideways across the hand. `MuzzleOffset` (16.5, 0, 3.9): the barrel's end, so shots and the muzzle effect start
  there (17 cm in front of the grip).
- **Test** `Weapons.PistolStart` (four checks, see the test table).
- **Tests changed** (each gets the rifle given first, nothing else changed): `Weapons.HeldFire` (it tests the rifle's held
  fire), `Upgrades.FireRateAndMagnet` (the rifle's refire), `Upgrades.BiggerMagsAndLeech` (the rifle's magazine of 30),
  `Upgrades.LoadedDice` (a real rifle hit of 20), `Upgrades.FloatingGunLevels` (its rifle DPS info line). All five and the new
  test pass. The full suite isn't run here (Prompt 66e runs it).
- **PIE check:** the hub (via `gs.Market.Teleport`): the robber with the pistol, no weapon HUD (safe area). A run (via
  `gs.Market.Return`): "Pistol 12 / 12" on the HUD and no second gun; the pistol's placement measured as above.
- **Decided here, to confirm:**
  - The starting list stays on the character (where it already was), not on the run's settings: the hub and the run share
    it, and the M3 loadout can write it per run.
  - `gs.GiveWeapon Rifle` equips the rifle as it fills slot 2 (it always equipped what it gave).
  - The HUD doesn't show an empty second slot (it never showed the second gun).
  - The pistol is held pointing forward with the hand hanging (the idle pose has no aiming animation), the grip along the
    fingers; the rifle keeps its cube and its transform.
  - The model lives in `Props.blend` with the carbine and the other props.

### Prompt 66g — Pistol animations
The player holds, aims, fires and reloads the pistol with the engine mannequin's pistol animations, in a run and in the
hub. Player only; nothing about how shooting works changed (where shots go, damage, spread, recoil, timing).
- **How it's built: a C++ anim instance, no anim graph.** Editor Python can't add anim-graph nodes, so there is no
  animation blueprint. `Core/GSWeaponAnimInstance.*` (`UGSWeaponAnimInstance`, with its own `FGSWeaponAnimInstanceProxy`)
  evaluates the pose in code: the proxy's `Evaluate` samples the sequences and the aim offset directly (the same path
  `UAnimSingleNodeInstance` uses). The game thread works out the times and weights each frame (`FGSWeaponAnimFrame`).
  No step needed the editor by hand.
- **Data:** `Core/GSWeaponAnimSet.h` (`UGSWeaponAnimSet`) → `Weapons/DA_PistolAnims` (the animations and every number
  below), set as `DA_Pistol.AnimSet` (new `UGSWeaponData::AnimSet`). A gun without one keeps the character's default anim
  class.
- **The switch** (`AGSCharacter::RefreshWeaponAnimation`, on `UGSWeaponComponent::OnWeaponStateChanged` and at
  BeginPlay): the active gun's set → the mesh runs `WeaponAnimClass` (`UGSWeaponAnimInstance`) with it; no set → the mesh's
  Blueprint class (`ABP_Unarmed`, kept as `DefaultAnimClass`). Not after death.
- **The layers, bottom to top:**
  1. Legs and body: `MF_Pistol_Idle_ADS` standing; the walk and jog sets in eight directions on one shared phase (the two
     clips either side of the moving direction blended, walk 300 / jog 600 cm/s, played at speed / set speed between 0.6x
     and 1.6x; idle → moving over 150 cm/s, 0.15 s blend).
  2. Air: `MM_Pistol_Jump_Start` after a jump (or an air jump), then `MM_Pistol_Jump_Fall_Loop` (walking off a ledge
     goes straight to the fall), 0.12 s blends; on landing `MM_Pistol_Jump_RecoveryAdditive` fading out over its 0.7 s.
  3. Upper body (`spine_01` and `ik_hand_root` and everything under them): the steady aim pose (`MF_Pistol_Idle_ADS`)
     while aiming, while firing and 0.6 s after a shot (raise 0.1 s, lower 0.25 s).
  4. Reload: `MM_Pistol_Reload` (2.0 s) stretched to the reload's length (ReloadTime / ReloadSpeed: 1.2 s, so ×1.67),
     blending in over 0.1 s and out over the last 0.15 s, so it is done when the reload is; a reload cut short blends out.
  5. Fire: `MM_Pistol_Fire` (a mesh-space additive kick, 0.67 s) on the upper body per shot. Each shot restarts it and the
     kick it cuts short fades out over 0.06 s; nothing is queued, so at 300 shots a minute (one every 0.2 s) and at any
     Fire Rate the kicks stay with the shots (`GA_Fire` calls `AGSCharacter::NotifyShotFired`).
  6. Aim offset: `AO_Pistol` (pitch only, mesh space) with input = camera pitch / 90°. Measured from the hip: camera
     −35° / 0° / +35° → the muzzle points −40.4° / +0.4° / +34.6°.
  7. While raised: the chest turns the rest of the way so the muzzle points at what the crosshair is on (a trace along the
     view, at least 3 m out), half on `spine_03` and half on `spine_05`, at most 25°, heading too only once the body faces
     the camera. Measured when firing at a cop: 0.6° at 10 m, 2.1° at 30 m.
  - The root is held still (the clips' root motion is ignored; CharacterMovement moves the capsule).
- **The slide, the dash, death:** the slide and the dash play the pistol jog at its 1.6x cap (as `ABP_Unarmed` played its
  run), with the upper-body layers on top, so firing while sliding raises the gun. Death ragdolls as before
  (`bBlendPhysics` takes the whole body from the animation's pose; the pistol stays on the hand).
- **The pistol in the hand:** `DA_Pistol.MeshTransform` re-seated for the aim pose (`MF_Pistol_Idle_ADS` frame 0): the
  barrel level along the character's forward, the top of the grip in the right palm under the index knuckle, so the left
  hand, which the animation wraps round the right, is at the grip. `MuzzleOffset` (16.5, 0, 3.9) unchanged (the barrel's
  end). No IK: the hands are where the animation puts them.
- **The rifle** (`gs.GiveWeapon Rifle`) has no anim set, so it keeps today's look: `ABP_Unarmed`, the rifle cube in the
  hanging right hand. Swapping back to the pistol brings the pistol animations back.
- **Crosshair** (PIE, preset 3): from the hip and while aiming, on both shoulders, the masked head and the raised gun stay
  below and beside the crosshair. While aiming from behind, the gun is in front of the face, so the head hides it.
  `Camera.ShotsHitCrosshair` (every preset, hip and aiming, 10 m and 30 m) still passes: shots still leave the muzzle
  toward the crosshair's aim point.
- **Hooks:** `AGSCharacter::NotifyShotFired` / `NotifyReloadStarted(Duration)` (counters read by the animation; local,
  `TODO(co-op)`), `IsUsingWeaponAnimation`, `GetDefaultAnimClass`; `GA_Reload` passes its duration.
- **Test** `Art.PlayerPistolAnims` (four checks, see the test table). Changed: `Art.PlayerMesh` expected `ABP_Unarmed` as the
  player's anim class; now the pistol runs the pistol setup and `ABP_Unarmed` is the default class.
- **Tests run:** Art (2), Camera (3), Weapons (3): all pass. Full suite not run (Prompt 66e).
- **PIE check** (town, god mode, round held): walk, run, jump (the jump start, legs tucked), slide, dash, aim, a full
  magazine fired with `gs.Debug.AutoFire` (11 of 12 rounds by the time it was switched off; the gun raised and kicking,
  the view climbing with the recoil), a reload from the side; the hold in the hub. Screenshots
  in `Saved/Screenshots/Prompt66g/`: `Hip_Preset3.png` and `Aim_Preset3.png` (with the HUD), `Aim_LeftShoulder_Preset3.png`,
  `Side_AimPose_Preset0.png`, `Reload_Preset0.png`.
- **Unused:** `MM_Pistol_Fire_Montage` (the kick is sampled directly, no montage or slot), `MM_Pistol_Equip`,
  `MM_Pistol_DryFire`.
- **Decided here, to confirm:**
  - A C++ anim instance instead of an animation blueprint (above); the animations and tuning live in `DA_PistolAnims`.
  - The steady aim pose also shows while firing from the hip and for 0.6 s after a shot, not only while aiming; between
    shots and fights the pistol jog holds the gun low in front ("low ready").
  - The chest correction (at most 25°) on top of the aim offset, while raised.
  - The slide and the dash play the jog (there are no slide or dash animations).
  - The reload animation blends out before the reload ends, so it never runs past it.
  - Root motion in the clips is ignored.

### Design update — the House and the Strip

Prompt 66e (with the names and colours below). From here on these docs use the on-screen names (Bouncer, Runner, Armed
Guard); entries before it keep the names of their time.

**Decisions (user)**
1. **The game is a roguelike built around gambling.** It still plays as it does now (rounds, the crowd, automatic
   weapons); **gambling events in the run are the highlight**. The motto is **"The House always wins"**.
2. **The enemies are the House: casino security.** There are no police any more.
3. **The player is still the robber**, as built.
4. **A run takes place on the Strip:** a neon casino boulevard at night, **400 × 400 m**, in four quarters named after
   the card suits (**Diamonds, Hearts, Clubs, Spades**), with a **roulette wheel in the central plaza**. It is built in
   Prompt 67 and **replaces the planned 500 × 500 m city**.
5. **Events in a run pay mostly in items; the hub's gambling is where money is made.** Planned events (none built yet):
   - slot machines everywhere;
   - blackjack tables in Diamonds;
   - bookies (side bets on yourself) in Clubs;
   - a poker hand collected across the map and handed in in Hearts;
   - the roulette plaza.
6. **The hub stays the Black Market.**
7. **Names on screen** (code, asset and test names stay): Beat Cop → **Bouncer**, Rusher → **Runner**, Patrol Officer →
   **Armed Guard**; Shield, Heavy, Grenadier, Sniper and Drone keep their names. "cops" → **"guards"** wherever the HUD
   or a message counts the crowd. `gs.Spawn` takes the new names; the old ones stop working. The table that maps code
   names to on-screen names is in CLAUDE.md, under the game summary.
8. **Looks:** every House enemy reads as casino security, carries the House's red and has a bright part that shows at
   night from the default camera (details under Prompt 66e).

**What this changes later**
- Prompt 67 builds the Strip instead of the city; 67b puts the crowd on it (flow field, grid and spawns on the new map).
- The items, the slot machines, blackjack and the other events come after that, then the rebalance.

### Prompt 66e — The House: names and colours
What the player sees changes from cops to the House's casino security: names, colours, the crowd counter and the docs.
No behaviour, stats, code names, asset names or test names changed.
- **Names on screen** (`UGSEnemyData::DisplayName` and `DA_CrowdSettings.Types[].DisplayName`; the crowd type's class
  defaults too): `DA_Enemy_BeatCop` and crowd type 0 "Bouncer", `DA_Enemy_Rusher` and crowd type 1 "Runner",
  `DA_Enemy_PatrolOfficer` "Armed Guard", `DA_PatrolCarbine` "Guard Carbine". The others keep theirs.
- **"guards" for the crowd:** the HUD's round line ("1,500 guards · 24 specials", `UGSHUDWidget::GetEnemiesText`), the
  `gs.Debug.Round` line ("Guards alive") and `AGSGameMode::DescribeRoundLoop` ("N of M guards left", "guards alive",
  "roll-over at 10% of the guards left"). Log lines (`[wave]`, `[crowd]`, …) keep "light cops": they are code-side, not
  shown to the player.
- **`gs.Spawn` by on-screen name:** `UGSCrowdSettings::FindTypeBySpawnName` (the type's on-screen name without spaces,
  case-insensitive) and `UGSDebugLibrary::FindEnemyDataBySpawnName` (an enemy's on-screen name without spaces, or a full
  `DA_*` asset name). `gs.Spawn Bouncer|Runner` places light ones, `ArmedGuard`, `Shield`, `Heavy`, `Grenadier`, `Sniper`,
  `Drone` spawn full enemies, `DA_Enemy_BeatCop` / `DA_Enemy_Rusher` the full Bouncer and Runner. `BeatCop`,
  `PatrolOfficer` and `Rusher` are refused with the list (`UGSDebugLibrary::GetSpawnNames`). The help text says so. Code
  helpers keep the code names: `FindEnemyData`, crowd `FindType`, the MCP tool `spawn_enemies` (its docstring says so).
- **Looks** (placeholders; the House palette: black 0.010–0.015, dark grey 0.065, mid grey 0.11, House red 0.55, and a
  glowing House red: colour (0.8, 0.02, 0.02), emissive (1, 0.03, 0.02) × 3 on `M_LowPoly`). Per-type MIs recoloured in
  place (their names stay); new ones are `MI_House_Shirt`, `MI_House_Tie`, `MI_SecurityCap_Crown / _Brim / _Badge`,
  `MI_GuardArmband` and, for the crowd, `MI_CrowdBeatCop_Shirt / _Tie` (+ `_Dying`).

  | Type | Colours | Props | Its glowing part |
  |---|---|---|---|
  | Bouncer (crowd and the full `DA_Enemy_BeatCop`) | black suit (top 0.012, trousers 0.010), skin hands, dark brown hair | `SM_BouncerShirtTie` on `spine_04` (white shirt front, red tie); no police cap, no baton: empty hands | the tie |
  | Runner (crowd and the full one) | white shirt (top 0.8), black trousers and shoes, black headband | the vest is now a red waistcoat (`MI_Rusher_Vest` 0.55 red) | the waistcoat's band |
  | Armed Guard | dark grey uniform (top 0.065, trousers 0.03) | `SM_SecurityCap` on `head` (mid-grey crown, black brim, red badge), `SM_GuardArmband` on `upperarm_l`; the carbine | the badge and the armband |
  | Shield | black top, dark grey trousers, dark grey helmet, smoked visor | shield face dark grey, rim black | the shield's band |
  | Heavy | black under-suit, mid-grey armour, dark visor | as built | the armour trim |
  | Grenadier | dark grey top, black trousers, black chest rig, dark grey straps and grenades | the police cap removed (bare head); vest as built | the six grenade bands |
  | Sniper | near-black top, dark grey trousers; boonie dark grey | as built | the boonie's band (and the scope's red lens, as built) |
  | Drone | as built (black, red light) | as built | its light |

- **Told apart at 25 m from the default camera** (checked in PIE): Bouncers are black with a white-and-red chest and bare
  heads; Runners are white with red waistcoats (the brightest thing in a crowd); the Armed Guard is dark grey with a cap,
  a glowing armband and a carbine; the Shield has the tall shield with a glowing band; the Heavy is 160% with mid-grey
  armour; the Grenadier has a row of glowing grenade bands on a black rig and no cap; the Sniper stands 30–45 m out in a
  boonie with a long rifle; the Drone flies. **The robber** (charcoal with a black ski mask and the tan loot bag) is the
  only figure with a masked head and the bag; no House type has either.
- **Blender:**
  - `Art/Blender/CrowdBeatCop.blend` (the crowd Bouncer): the cap and baton faces and their six slots deleted, a white
    shirt front and a red tie added (on `spine_04`, weight 1.0): 1,636 triangles (was 1,772), slots Skin, Top, Trousers,
    Shoes, Gloves, Headwear, Shirt, Tie. Re-exported to `Art/Export/Enemies/SK_CrowdBeatCop.fbx`.
  - `Art/Blender/HouseSecurity.blend` (new, made by opening `LowPolyBody.blend` and saving it as a new file before any
    change; the other worn props removed from the copy; `LowPolyBody.blend` untouched): `SM_BouncerShirtTie` (112
    triangles, slots Shirt / Tie), `SM_SecurityCap` (68, CapCrown / CapBrim / CapBadge), `SM_GuardArmband` (80, Armband),
    each modelled around the body with its origin on its bone's joint, exported to `Art/Export/Enemies/` and imported
    to `/Game/Art/Placeholders/Enemies/` (Nanite off), worn with `bModeledInMeshSpace`.
- **The crowd Bouncer re-baked:** `SK_CrowdBeatCop` re-imported in place (`import_mesh_file`), `SM_CrowdBeatCop`
  updated in place (`ConvertSkeletalMeshToStaticMesh`), `DA_CrowdBeatCop_VAT` re-baked (frames unchanged: run 0–53,
  attack 54–84), every Bouncer MI (and `_Dying`) refreshed from the bake, `DA_CrowdSettings.Types[0].Materials /
  DyingMaterials` set to the eight slots. The 12 unused police MIs of the crowd (`MI_CrowdBeatCop_BatonBlack`,
  `_Rubber`, `_Steel`, `_CopNavy`, `_VisorBlack`, `_BadgeGold` and their `_Dying`) were deleted. **The Runner wasn't
  re-baked**: its colours are per-slot MIs, not in the mesh, so only `MI_CrowdRusher_*` (and `_Dying`) were recoloured.
- **Fixed along the way:** `SM_SniperBoonie`'s two slots had no material (they rendered as the engine's grid); they now
  use `MI_SniperBoonie_Cloth` / `_Band`. The setting `DA_CrowdSettings.Types` can't be written from editor Python (its
  fields are `EditDefaultsOnly` on a struct); it was set with `unreal.ToolsetLibrary.set_object_properties` in two steps
  (shorten the arrays, then change the elements: the toolset refuses an array whose size and elements change at once).
- **Tests changed** (no new test, as asked):
  - `Enemies.CopLooks`: display names "Bouncer" / "Armed Guard" (were "Beat Cop" / "Patrol Officer"); the Bouncer's prop
    is the shirt and tie on `spine_04` (was cap + baton), the Armed Guard's the security cap on `head` and the armband
    on `upperarm_l` (was the police cap).
  - `Enemies.Rusher`: display name "Runner"; `gs.Spawn Runner 3` (was `Rusher`, which no longer works).
  - `Crowd.Rounds`: `gs.Spawn Bouncer 5` and `gs.Spawn ArmedGuard 1` (were `BeatCop` / `PatrolOfficer`); the HUD line
    "50 guards · 0 specials" (was cops).
  - `UI.RoundHUD`: its expected HUD line says "guard(s)" (was "cop(s)").
- **Full suite:** 90 tests, 89 passed in 384 s. `Run.GameOver` failed once ("No new enemies": the one Armed Guard alive
  at the death was gone 3 s later) and passed 4 of 4 runs alone; nothing in this prompt changes enemy behaviour, so it is
  listed as a flake under Known issues, and the test is unchanged.
- **PIE check** (hub → `gs.Market.Return`, god mode, round paused): `gs.Spawn Bouncer 40`, `Runner 40`, `ArmedGuard 2`,
  `Shield 2`, `Heavy`, `Grenadier 2`, `Sniper`, `Drone 2` all spawned (the log names them by code: "light BeatCop",
  `DA_Enemy_PatrolOfficer`); `gs.Spawn PatrolOfficer` and `gs.Spawn BeatCop` were refused with the new list. The HUD
  read "130 guards · 0 specials" (`gs.Spawn` specials are in no round, so not counted, as before). Screenshots in
  `Saved/Screenshots/Prompt66e/` (`Round1_EveryType_Crowd.png`, `Robber_Specials_Close.png`).
- **Decided here, to confirm:**
  - The security cap is a new baseball-style cap (`SM_SecurityCap`), not the police cap recoloured; `SM_PoliceCap` and
    `SM_PoliceBaton` stay in the project, unused by any enemy.
  - The red armband is a new Blender prop (the prompt limits Blender to the caps and baton, but an armband needs
    geometry); on the left upper arm, glowing.
  - The Bouncer's shirt and tie are a worn prop on the full Bouncer and merged into the crowd mesh; the tie glows.
  - The Grenadier lost its police cap and goes bare-headed (so it isn't a second capped grey guard next to the Armed
    Guard).
  - The Runner's hi-vis vest mesh is reused as the red waistcoat (only recoloured); its band glows red.
  - "Bright part at night" is a glowing House-red part on every type (emissive × 3); checked in the town's daylight only,
    since there is no night map yet.
  - Logs and code-facing text keep "light cops" and the code names; only what the player sees (HUD, `gs.Debug.Round`,
    help text, `gs.Spawn` names) changed.
  - `gs.Spawn` matches on-screen names without spaces; full asset names still work; old short code names don't.
  - The robber's charcoal is close to the Bouncer's black: the mask and the tan bag tell them apart (the player wasn't
    to be touched).

### Prompt 67 — The Strip
The run map: a neon casino strip at night, `Maps/L_Strip_Graybox`. Map and model work; no gameplay changed and no event is
built. The town stays for the automation tests.
- **The plan** (made first, then built as planned unless noted under "Decided here"): one quarter template mirrored
  four ways, so the map is symmetric in its streets but each quarter has its own colour, suit, building types and
  landmark; towers on the boulevards and the plaza, small buildings with ramps in the back blocks, car parks between;
  every piece a low-poly Blender mesh reused (instanced where it repeats); the level built by an editor-Python script that
  also checks the gap rule and picks the event spots, so it can be built again.
- **Size and frame:** 400 × 400 m of flat ground centred on the origin, top at Z 0 (`SM_StripTile` scaled, 1 m thick);
  `AGSMapBoundary` `PlayAreaSize` 40000 × 40000, `CeilingHeight` 10000 (100 m); kill Z −5000.
- **Layout** (north = +X, east = +Y; per quarter in local metres from the boulevard axes):
  - **Boulevards:** north–south and east–west, 24 m wide (a 16 m roadway with centre dashes, 4 m pavements each side).
  - **The plaza:** a 70 m round floor where they cross; the **roulette wheel** (`SM_RouletteWheel`, 40 m across, 37
    pockets in the European order, red / black / one green, numbers on a band, gold frets and rim, a wooden inner cone) is
    set into it, 4 cm proud; a low gold dome in the middle (`SM_RouletteHub`, 6 m wide, 0.5 m high, 19° at its edge).
    Eight palms round the edge. The run starts beside the wheel (the PlayerStart at (−25, 0), facing north).
  - **Each quarter** is a 3 × 3 grid of blocks: side streets 14 m wide at 76–90 m and 146–160 m from each boulevard, a
    14 m service road along the boundary (186–200 m). Blocks have pavement-coloured ground; streets are asphalt.
    - The corner block by the plaza: a casino tower (34 × 34 m). Two hotel slabs (30 × 44 m), one facing each boulevard,
      with forecourts in front and car parks behind.
    - The back blocks: rows of 1- and 2-storey buildings with 6 m alleys between them and a car park in the middle; car
      park decks (Clubs, Spades); open corner lots.
  - Nothing is walled off: every block is open to at least two streets; alleys are 6 m.
- **The quarters** (sign colour, suit on signs, on the blade signs and on the pavement; the colour chosen to stay clear of
  the magenta bolts and the three pickups):

  | Quarter | Where | Sign colour | Its buildings | Landmark |
  |---|---|---|---|---|
  | Diamonds | north-east | ice white (0.85, 0.95, 1.0) | cream resorts: fountains in the forecourts, limousines | a giant diamond (35 m) on the north hotel; THE HOUSE ALWAYS WINS on its corner tower, the tallest (162 m with its spire) |
  | Hearts | north-west | orange (1.0, 0.22, 0.02) | rose show hotels; two wedding chapels with steeples in the back block | a 60 m observation wheel by the east–west boulevard |
  | Clubs | south-east | violet (0.5, 0.15, 1.0) | slate nightlife blocks, ticket booths, two car park decks | a pair of 20 m dice on the east hotel's roof, one tipped on its edge |
  | Spades | south-west | cyan (0.0, 0.78, 1.0) | tan pawn shop, liquor store, a two-storey motel, the big car park, two car park decks | the Last Chance Motel sign (41 m: a pole, MOTEL, VACANCY, an arrow) in a forecourt on the north–south boulevard |

  Why these colours: gold is the coins, green the bills and health orbs, deep blue the XP orbs, hot magenta the enemy
  bolts and red the guards' glow, so the signs use ice white, orange, violet and cyan; the pavement symbols, which share
  the ground with the pickups, are the same colours at about half the glow.
- **Buildings** (no interiors; nothing can be entered):
  - Towers go through the ceiling (112–162 m); 12 of them, three per quarter, each with an entrance canopy, a sign band, two
    blade signs with the suit and a 12 m suit on its front (all without collision).
  - **37 small buildings** (1-storey 4.5 m, 2-storey 7.5–8 m, decks 11 m) with flat roofs the player can jump onto; each
    has a **ramp 4 m wide at 28°** from the ground to its roof edge, perpendicular to the wall (`SM_StripRamp`, a unit
    wedge scaled to the height); tagged `StripLowRoof`.
- **Cover:** limousines, taxis and House security SUVs (on the boulevards, in the forecourts and car parks), planters,
  fountains, ticket booths, palm trunks (the fronds have no collision). Small decorations (pavement symbols, lane dashes,
  signs, canopies) have no collision, so nothing small snags the player. **The gap rule:** the build script measures the
  gap between every pair of solid things (286 footprints) and against the boundary: none is between 0.7 and 1.2 m.
- **The pieces** (Blender, `Art/Blender/Strip.blend`, static, Unit Scale 1; exports in `Art/Export/City/`; Unreal
  `/Game/Art/Placeholders/City/`, Nanite off): 39 meshes. Towers A / B / C (290–318 triangles), small buildings
  `SM_StripLowrise_1S` / `_2S`, `SM_StripMotel`, `SM_StripChapel` + `SM_StripChapelSteeple`, `SM_StripDeck` (36–112),
  `SM_StripRamp` (12), signs `SM_StripCanopy` / `SM_StripSignBand` / `SM_StripBladeSign` and the four suits `SM_Suit_*`
  (12–168), `SM_RouletteWheel` (5,997, most of it the numbers) and `SM_RouletteHub`, landmarks `SM_LandmarkDiamond`,
  `SM_LandmarkDie`, `SM_ObsWheel` + `SM_ObsWheelLegs`, `SM_MotelSignPole` + `SM_MotelSignBoard`, `SM_HouseSign`, cars
  `SM_Limousine` / `SM_Taxi` / `SM_SecuritySUV` (260–304), props `SM_Planter`, `SM_PalmTrunk` + `SM_PalmFronds`,
  `SM_Fountain`, `SM_TicketBooth`, and `SM_StripTile` / `SM_StripDecal` / `SM_StripDisc` (ground), `SM_StripMoon`,
  `SM_StripSkyDome`. Slots are generic (Body, Trim, Neon, Glass, Window, …) so one mesh takes each quarter's colours.
  - **Collision:** a box from the bounds for the buildings, towers, booths, planters, palm trunks and the motel pole; one
    convex hull for the ramps, fountains, cars and the wheel; complex for the observation wheel's legs; none for signs,
    decals, fronds and the sky pieces. Every solid piece has `bRasterizeAsFilledConvexVolume` and
    `bFillCollisionUnderneathForNavmesh` (no NavMesh islands inside), the legs and the ground excepted.
  - **Instancing:** decals (pavements, block ground, car parks, lane dashes, the plaza floor), signs, suits, cars, palms,
    planters, booths and fountains are instanced static meshes in one actor per quarter group; buildings, ramps, towers and
    landmarks are single actors (they carry tags and per-quarter materials).
  - **Materials:** 49 `MI_Strip_*` instances of `M_LowPoly` in `/Game/Art/Placeholders/Materials/Strip/` (quarter Body /
    Trim / Neon / Symbol, ground, glass, lit windows, wheel, cars, landmarks) and `M_StripNightSky` (unlit, a gradient from
    a dusky purple horizon to a near-black zenith, `IsSky`).
- **Light** (night, cheap, no light per sign): a **moon** (directional, 3.5 lux, pale blue, 60° up from the south-east,
  the one shadow-casting light, forward-shading priority 1); a **fill** (directional, 1.6, violet-blue, from the other
  side, no shadows); a sky light with real-time capture (3.0); the sky dome (3 km) and a moon disc; a thin height fog
  (cut off past 2 km so the dome stays clean); an unbound post-process volume with **manual exposure** (bias −1.6, no
  physical camera) and bloom 1.4. Neon is emissive in `M_LowPoly` only.
  - **Reading the guards at night** (they wear black and dark grey): the ground is kept mid-tone (asphalt 0.16, pavement
    0.30, plaza 0.36 linear); the exposure is fixed, so a dark sky doesn't push the street darker; the fill light lights
    the sides the moon doesn't, so the guards' faces, the Bouncers' red ties, the Runners' waistcoats, the Heavy's grey
    armour and every special's red glow read against the ground from the default camera, and the moon was raised to 60° so
    tower shadows don't cover the plaza. Checked in PIE with 30 Bouncers, 10 Runners, 2 Armed Guards, a Heavy and health
    orbs around the robber at the plaza (`Saved/Screenshots/Prompt67/Plaza_GuardsReadability.png`): all readable; the
    aiming glow and the spawn markers stand out most.
- **Event spots:** `AGSEventSpot` (`Core/GSEventSpot.*`, new): a hidden marker with `Quarter` (`EGSQuarter`: Plaza,
  Diamonds, Hearts, Clubs, Spades); `GetAll` / `GetAllInQuarter` / `GetQuarterName` for the events to come;
  **`gs.Map.ShowEventSpots 1`** (cheat cvar) draws each as a 3 m circle, a post and its name in the quarter's colour.
  - 52 placed: **12 per quarter, 4 round the plaza** (on the ring between the wheel and the plaza edge, 26 m out on the
    diagonals). The script takes every 3 m point of a quarter that is at least 3.3 m from anything solid (so no alley, no
    ramp, no roof), off the plaza, not under the observation wheel, then picks the 12 farthest apart (farthest-point
    sampling, every quarter against all spots already chosen). Closest pair: **36.8 m**. They spread over boulevards,
    side streets, car parks and the service road.
- **Moving the game:** `BP_GSHubGameMode.RunMap` → `L_Strip_Graybox` (the portal and `gs.Market.Return` open it). The
  NavMesh: a `NavMeshBoundsVolume` over ±201 m from −5 m up to 170 m (above the tallest tower; see below); one connected
  area over the ground, the ramps and the 37 roofs. **16 EnemySpawn fallback points** on the service road (7 m from the
  wall, 4 per quarter).
- **The tests stay in the town:** `AGSHubGameMode::SetRunMapOverrideForTests(Path)` / `GetRunMapToOpen()` (new): while
  automation tests run (`GIsAutomationTesting`; since Prompt 72b while the test that set it runs), Start Run opens the override. `BeginPIE` sets it to the town, so every
  test that goes hub → run (`Map.Town`, `Run.NewRunResets`, `Weapons.PistolStart`) still lands in `L_Town_Graybox`;
  `Map.StartRunPortal` and `Map.Strip` clear it and use the real portal. Outside tests the override is ignored.
- **The build script is in the repo:** `Tools/Strip/strip_assets.py` (materials, collision, default slots) and
  `Tools/Strip/build_strip.py` (the whole level, the gap check, the spots); both run in the editor with `py "<path>"`.
  The pieces come from `Art/Blender/Strip.blend`.
- **Test** `Map.Strip` (four checks, see the test table): 2,023 ground samples on the 8 m grid, 0 unreachable, the 4
  corners, the plaza and the 37 roofs reached; 52 spots, closest 36.8 m; the run starts at (−25, 0). Map tests: all 6
  pass (`Boundary`, `Hub`, `StartRunPortal`, `Strip`, `Town`, `TownLayout`). The full suite wasn't run (light testing).
  - Changed: `Map.StartRunPortal`: the portal now opens the Strip (it expected `L_Town_Graybox` as RunMap and travelled
    there), so it checks RunMap = `L_Strip_Graybox`, waits for the Strip and runs its round-1 crowd checks there.
- **Found while building:** the first NavMesh had a floor inside every tower: the bounds stopped at 20 m and Recast
  clipped the towers, so their filled volumes were cut open (the Prompt 26b trap). `Map.Strip` caught it (256 of 2,247
  samples unreachable, all inside towers); the bounds now reach 170 m and the samples inside the towers are gone.
- **PIE check** (from the Strip's PIE and from the hub; god mode for the walk):
  - **3 rounds** with Barbed Wire and `gs.KillAll` while walking the quarters: rounds 1–3 cleared in 30.5 / 29.8 / 24.5 s
    (50 / 102 / 153 guards), fast clear each time, 0 fallback spawns.
  - **The crowd on the Strip (its code unchanged):** the grid builds over the countdown (400 × 400 cells, 117,430 = 73%
    walkable, 226–242 ms). In each quarter (Diamonds' back-block car park, Hearts under the observation wheel, a Clubs
    side street, Spades' big car park) `gs.Crowd.Test 200` placed 200 guards 20–60 m out, and after about 30 s all had
    streamed in round the robber (163–180 of 200 in view; the rest were the tails of the streams just outside the frame,
    none left out at 20–60 m). Nothing looked broken. Roofs and ramps are blocked cells to the crowd, so a roof is safe
    from the light guards (67b).
  - **Spawn rings:** at the plaza, on a boulevard and in a back street, `gs.Spawn ArmedGuard 6` (12–25 m ring) and
    `gs.Spawn Sniper 2` (30–45 m) all found ring points, 0 fallbacks.
  - **Edges:** running into each wall and each corner stops the robber at ±199.57 m (the wall minus the capsule radius),
    on the ground. Up a ramp: from the Diamonds back-block car park onto a 4.5 m roof.
  - **Landmarks:** each seen from its quarter's boulevard; the observation wheel and THE HOUSE ALWAYS WINS read from the
    plaza, the dice and the motel sign from their boulevards. The giant diamond reads as a glowing white shape above its
    tower rather than a cut gem (bloom on a low-poly glass).
  - **Frame rate:** 120 fps (the editor's cap) with 200 guards; nothing looked slow. The renderer logs one warning at the
    start of PIE: "[VSM] Non-Nanite Marking Job Queue overflow" (many non-Nanite meshes cover large parts of the virtual
    shadow map; the towers are the likely cause). Not tuned (as asked).
  - **Screenshots** (`Saved/Screenshots/Prompt67/`): `Plaza_HouseSign_Diamond.png`, `Diamonds_GiantDiamond.png`,
    `Hearts_ObservationWheel.png`, `Clubs_Dice.png`, `Spades_MotelSign.png`; also `Plaza_GuardsReadability.png` and the
    four crowd shots `Crowd_*.png`.
- **Decided here, to confirm:**
  - North is +X and east +Y (the Unreal axes), so Diamonds is +X +Y, Hearts +X −Y, Clubs −X +Y, Spades −X −Y.
  - One block template for all four quarters (mirrored), with the buildings, colours, cover and landmark chosen per quarter.
  - Sign colours: Diamonds ice white, Hearts orange, Clubs violet, Spades cyan (above). The House's own sign is House red.
  - The plaza is 70 m across (35 m radius); the wheel 40 m (pockets 8–19.5 m out); the hub a 0.5 m dome you can run over.
  - The PlayerStart at (−25, 0) facing north, beside the wheel.
  - Ramps run perpendicular to the wall at 28°, 4 m wide, from the back or side of the building into a car park or yard;
    the decks' ramps are about 21 m long.
  - Towers are 112–162 m (through the 100 m ceiling); the ceiling is above every low roof (max 11 m + a 7 m steeple).
  - Landmarks on roofs above the ceiling (the diamond, the dice) and the signs have no collision; the observation wheel's
    rim and cabins have none either (its lowest cabin hangs 0.7 m off the ground, by the boulevard).
  - The event spots: 3.3 m clear (3 m and a margin), farthest-point picking; the plaza's four on the diagonals.
  - 16 EnemySpawn fallback points on the service road (the town had 4).
  - A soft fill light without shadows is added to the moon (the prompt asked for the moon as the one shadow-casting light).
  - Manual exposure (fixed) instead of auto exposure, so the night stays the same brightness everywhere.
  - Tests reach the town through a test-only override on the hub GameMode rather than a second hub or a changed portal.
  - The level is built by a script kept in `Tools/Strip/`.

### Prompt 67b — The crowd on the Strip
The light guards fitted to the Strip: a flow field near the player only, walkable roofs with heights, and (asked for during
the prompt) a crowd that closes in as a swarm instead of single file. Then one measurement of a real round 30 on the Strip.
- **Flow field near the player only** (`DA_CrowdSettings.FlowFieldRadius` 11,000 cm, new; 0 = the whole grid):
  - A rebuild runs Dial's search only over the cells inside the radius (its bounding box, then the circle) and resets only
    the cells the last rebuild touched. A cell outside holds no direction (`FlowCost` MAX).
  - A cop on a cell the field doesn't reach (past the radius or cut off) counts as left behind and is moved by the round
    placement rule (35–60 m out, off camera first), like one past `LeftBehindDistance` 90 m (`RelocateLeftBehind`).
  - Inside the radius the costs are exactly the whole-grid ones (`Crowd.Strip` compares 19,362 cells within 80 m).
  - **One rebuild on the Strip** (200 cops, `gs.Crowd.RunCircle` on a 20 m circle, the same setup before and after): whole
    grid 1.75 ms on average, 2.38 ms at worst; bounded **0.73 ms on average, 1.15 ms at worst**. In the round-30 readings
    below 0.41–0.74 ms each (2 a second standing, 9 a second running).
  - **Kept on the game thread:** the average is under the ~1 ms the prompt allowed, and the worst rebuild is 1.15 ms at
    most 9 times a second (about 0.05 ms a frame on average). A worker thread would need a second cost buffer and a frame
    of lag for nothing that shows in the frame times.
- **Heights and roofs** (`DA_CrowdSettings` new "Grid" values: `MaxSurfaceHeight` 1,300, `MaxStepHeight` 80,
  `MaxSlopeAngle` 40°, `SameLevelHeight` 220):
  - Each cell has one walkable height. The grid traces down from `MaxSurfaceHeight` above the ground to the top surface
    (a roof, a ramp, the ground), and from 2.5 m for the ground under anything higher. A surface steeper than 40° or with
    geometry in the 30–170 cm band above it (raised on slopes) is blocked.
  - Two cells connect only when their heights differ by at most `MaxStepHeight` (`CanStep`). The flow field, the field
    direction, the move step and both slide axes all use it, so a cop never walks off a roof's edge or up a wall: it
    takes the ramp.
  - After the build the main connected area (4-neighbour, with the step rule) is kept. A raised area not joined to it (a
    roof with no ramp, a car, a planter, a crate top) falls back to the ground under it, or is blocked if that is blocked.
    Towers are blocked cells (their walls fill the band from the ground).
  - Strip: 124,570 cells walkable (78%, was 73%), 7,016 of them raised (roofs and ramps), built in 298 ms over the
    countdown (8 rows a frame). Town: 83,263 walkable, none raised (no ramps there).
  - Cops are placed, drawn and hit-tested at their cell's height (`SurfaceZAt`: bilinear over the step-compatible cell
    centres, so a cop goes smoothly up a ramp and doesn't sink into a roof's edge).
  - **Same level:** a cop touches the player, steers straight at them within 3 m, stops by them and plays the attack loop
    only with its feet within `SameLevelHeight` of the player's. A cop under the roof edge doesn't hit the player on
    the roof; it takes the ramp.
  - Weapons and blasts already gathered cops by their 3D centre, so a blast on a roof hits the cops there
    (`Crowd.Strip` check 4). **Drops:** a crowd kill's cash or XP merges only into a pile within `SameLevelHeight` up or
    down (`UGSCashPickupSubsystem::AddToPile`'s new `MaxMergeHeight`), so a roof kill doesn't feed a pile on the street.
- **No more single-file lines** (asked for by the user during this prompt: "It looks like they are all getting in a line
  to come get me"). Two things made the lines: every cop stepped to its single cheapest neighbour cell (8 directions, so
  all cops from one area followed the same chain of cells), and a cop about to walk into the one ahead only stopped,
  so it queued behind it. Now:
  - **Straight lines when clear** (`DirectLineRange` 6,000, `DirectLineCheckInterval` 0.2 s): within 60 m a cop runs
    straight at its aim point whenever the grid line there is clear (`IsGridLineClear`: every cell on it free and each
    step within `MaxStepHeight`, so not through a wall or off a roof; checked in turns, one cop in N each frame). Otherwise
    it follows the field.
  - **Flank offsets** (`FlankSpread` 900, `FlankFadeDistance` 1,500): each cop's aim point is beside the player by its own
    fixed share (−1..1, from its id, no random stream) of 9 m, fading to nothing over the last 15 m. The crowd arrives as a
    wide front and closes round the player.
  - **A smoother field:** the direction is a blend of every lower neighbour (weighted by the drop per cm, squared), kept
    only while within 45° of the best single step. On a ridge (two equal ways round a building) the blend can point at the
    wall; the 45° rule falls back to the best step there.
  - **Sidestep** (`SidestepStrength` 0.8): a cop about to walk into the one ahead steps to its own side (the sign of its
    share) round it. The sidestep is added after the neighbour pass and then may not walk into any close cop either, and
    it never makes a cop faster than its speed.
  - Screenshots (`Saved/Screenshots/Prompt67b/`): `Spread_Arriving.png` and `Spread_Gathered.png`, 300 guards closing on
    the player in a Spades car park, from above: broad bands from every side, merging round the player.
  - Measured with it on: the crowd's own game-thread time is unchanged (0.70 ms running at about 2,900 cops, as before);
    with guards from every side the area weapons kill faster (51 kills a second in the plaza reading against 37).
- **`gs.Crowd.RunRoute <Seconds> X1 Y1 X2 Y2 …`** (new measuring aid, metres): the player runs to each point in turn,
  looping, turning toward the run.
- **Round 30 on the Strip** (Prompt 66's setup: editor maximized, PIE in the F11 immersive viewport at 2560 × 1392, screen
  percentage 100, frame cap lifted, throttling off, camera preset 3 held at pitch −35, `gs.God 1`, XPGain 0, Barbed Wire,
  Dynamite and Molotov at power 5, Powder Keg 10 picks, the pistol on `gs.Debug.AutoFire`, seed 6301, `gs.Round.Set 30`
  and `gs.Crowd.Stats 60` from the start of Combat). Standing: beside the wheel in the plaza (−25, 0). Running:
  `gs.Crowd.RunRoute 75` from the plaza up the north–south boulevard, east along the Diamonds side street, up the R1a ramp,
  across its roof and off the front edge, west along the side street across the boulevard into Hearts, and back.

  | Reading | fps | Frame avg / p95 / worst | Game thread avg / p95 | One flow rebuild | Most light cops alive | Most full enemies alive | Frames over 33 ms |
  |---|---|---|---|---|---|---|---|
  | Plaza, standing | 134.4 | 7.44 / 9.76 / 25.66 ms | 5.00 / 7.68 ms | 0.41 ms (1.9 a s) | 2,127 (20 s) | 37 (20 s, 60 s) | 0 |
  | Loop, running | 132.8 | 7.53 / 11.59 / 31.24 ms | 5.49 / 9.53 ms | 0.74 ms (8.9 a s) | 3,000 (60 s; 2,941 at 20 s) | 54 (25–30 s) | 0 |

  - **The bar (p95 ≤ 16.7 ms) is met in both.** The most alive are from the 5 s samples. Round 30 is a breather round,
    so round 31 starts at 55 s (the 60 s sample).
  - Before the sidestep and flank change (the same setup, same session): plaza 132.1 fps, 7.57 / 10.13 / 26.85 ms, game
    5.71 ms, 2,398 light cops and 37 specials at most, 36.8 kills a second; running 143–145 fps, 6.9–7.0 / 10.7–10.9 ms.
    The flow rebuild in those was 0.47 / 0.74–0.75 ms.
  - **One-off hitches:** the first running reading in a fresh session had 5 frames over 33 ms (711, 243, 173, 43 and
    35 ms, at 42 s and 55–57 s, game thread, as the player first crossed into Hearts). The profiled parts (crowd step, kill
    path, weapons, placement) were under 7 ms in each. The same run repeated in that session had none (worst 28.4 ms),
    and the reading above (a later session) had none either: first-use loading (shaders or assets), not a recurring cost.
- **Test** `Crowd.Strip` (four checks, see the test table): a 10 × 6 m block with a 4.5 m roof and its 28° ramp spawned
  on the town's south ring road. Measured: the field within 80 m is the whole-grid one (19,362 cells) and 30 of 30 cops
  reach the player; 16 of 20 cops on the roof within the wait, each seen on the ramp, none through the wall, no step over
  80 cm; a blast on the roof hit 7 of 7 cops inside it; the cop 70 m out past a 50 m field was moved to 47 m.
  - While building it: the grid was first rebuilt before the two meshes had finished loading (no collision yet), so the
    test now waits until a trace hits the roof and the ramp; and a Powder Keg blast needs a stack, so the test grants one.
- **Crowd tests:** all five pass (`Combat`, `Hold`, `Rounds`, `Strip`, `Test`). No existing test needed a change.
  `Crowd.Test`'s spacing check (no pair closer than 60 cm) caught the first sidestep (58.2 cm) and its building check
  caught the ridge stall; both were fixed in the code. `Crowd.Test` also logs any cop that hasn't come round its building.
- **PIE check** (the Strip, `gs.God 1`, seed 6302): round 3 with the player standing on the R1a roof in Diamonds, then
  round 4 from the roof's side: the guards came across the car park, gathered at the foot of the ramp, went up it and
  spread over the roof round the player; none came up a wall. Screenshots `Roof_CrowdOnRoof.png` and
  `Roof_RampClimb.png` in `Saved/Screenshots/Prompt67b/`.
- **Decided here, to confirm:**
  - The flow field rebuild stays on the game thread (above).
  - A cop on a cell the field doesn't reach is moved by the placement rule, like a left-behind one.
  - Small props (cars, planters, crate tops) are blocked cells, not walkable tops: only a raised area joined to the ground
    by a ramp is walkable.
  - The same-level tolerance is 2.2 m (`SameLevelHeight`), the step 80 cm, the steepest walkable slope 40°.
  - Piles merge only within 2.2 m up or down.
  - The swarm (asked for mid-prompt): straight lines within 60 m when the grid line is clear, a flank offset of up to 9 m
    each side fading over the last 15 m, the blended field direction, a sidestep of 0.8. All are in `DA_CrowdSettings`
    (class defaults); `DirectLineRange`, `FlankSpread` and `SidestepStrength` at 0 give the old steering except the blend.
  - The flank share and sidestep side come from the cop's id (no random draw), so they don't touch the run stream.
  - `gs.Crowd.RunRoute` added as a measuring aid.

### Fix — the camera pitch stayed locked after measuring
User report after 67b: when shooting, the camera locked looking down at about 45° and could only turn side to side.
- The cause was `gs.Crowd.KeepLook` (Prompt 61i), the measuring aid that sets the camera's pitch every frame while the
  crowd runs. It was left at −25 after 67b's roof check, and a console variable keeps its value across PIE sessions in
  the editor. It acted once the round's guards were alive (shortly after the shooting started), so it looked tied to
  shooting. No gameplay code was at fault.
- Fix: `UGSCrowdSubsystem::Deinitialize` puts `gs.Crowd.KeepLook` back to 0, so it never outlives the session (or map) it
  was set in. Measuring is unchanged: it is set inside the session it measures.
- Checked in PIE on the Strip: set to −25, PIE stopped, the cvar read 0; a new session in Combat after firing, the camera
  turned up to 50.6°.

### Design update — movement, fast levels and items (2026-12-02)

Prompt 70. Docs only; no code changed and no tests run. Where older text (the M2b and M2c design updates, the
level-up rules, **Next up**) differs, this is right. Until Prompts 71–83 build it, the code still follows the old
design.

**The rule (user).** Level-up cards are numbers that make the player stronger. Things that change how the player plays
(moves and abilities) are **items**, won from slot machines and later from the other gambling games.

**1. Movement from the start of a run**
- **Slide-hop:** jumping out of a slide keeps the slide's speed; chaining slide → jump → slide holds it, up to about twice
  the running speed.
- **Ramp boost:** sliding down a ramp builds speed.
- No dash and no extra jump at the start of a run (as today since Prompt 61d). Both become items (5).

**2. Level-up cards** (the value of one Common pick; the rarity multiplies it as today: ×1 / ×1.5 / ×2 / ×3)

| Card | Per Common pick | Status |
|---|---|---|
| The seven weapons (Floating Gun, Razor Cards, Barbed Wire, Dynamite, Lucky Coin, Molotov, Tomahawk) | weapon power, as today | kept |
| Damage | +10% | kept |
| Fire Rate | +8% | kept; it will speed the automatic weapons too (today only the rifle and pistol) |
| Loaded Dice | +5% crit chance | kept |
| Move Speed | +8% | kept |
| Magnet | +15% pull range | kept |
| XP Gain | +7% XP (no cap) | new |
| Max Health | +15 | new |
| Regen | +0.3 health a second | new |
| Armor | 5% less damage taken; each pick a little less, never reaching zero damage | new |
| Luck | +5%: better rarities from cards and gambling; never changes a win or lose chance | new |
| Sticky Fingers | +10% cash from kills | new |
| Projectile Count | +10% chance of one extra projectile per attack | new |
| Size | +8% (weapon size: rings, blasts, patches, projectiles) | new |
| Raise the Stakes | +10% guards each round | new |

- **Leaving the cards:**
  - Reload Speed and Bigger Mags: out of the game for now.
  - Dash Charge, Extra Jump, Floating Shield, Piercing Rounds, Leech, Powder Keg and Second Wind: they become items (5).
- **Falling chance:** each pick of Move Speed, Magnet or XP Gain makes that card 2% less likely to be offered again, never
  below a fifth of its starting chance.
- **Offers:** three cards. No guarantee beyond today's first weapon card in a run's first offer.
- **Rerolls:** 3 to start, and one more every 10 levels.
- **Banish:** 3 per run (a banished card is not offered again that run). No skip.

**3. Levels**
- **XP:** 10 for level 2, then 5 more per level (today 100 and +30). A standard run ends between level 50 and 200; level
  1,000 and more is possible for a rare run.
- **Per level:** +2 max health (today +10) and a 10% heal (today a full heal).
- The pause for the card pick stays; level-ups earned together are picked back to back.
- **Starting pull range** (PickupRadius): 6 m (today 3 m).
- Enemies are retuned to this pace later, in the rebalance. No rebalance before then.

**4. Gambling and cash in the run**
- **Slot machines** as designed on 2026-11-24, on the Strip's event spots (`AGSEventSpot`). That design is not written
  into these docs yet.
- **Run cash and banked cash:** cash picked up in a run pays for the slot machines; what is left at the end is banked
  (the profile).

**5. Items** (won in the run; each has a limit where noted)

| Item | What it does | Limit |
|---|---|---|
| Dash | +1 dash charge | 12 |
| Extra Jump | +1 air jump | 12 |
| Wall Kick | +1 kick off a wall per jump | 5 |
| Wall Run | 1.5 s along walls taller than 3 m; +0.5 s per further one | – |
| Momentum | +2% damage per m/s above running speed | – |
| Trample | Legendary only: running through guards at speed knocks them down and hurts them | – |
| Floating Shield | as the card today | – |
| Piercing Rounds | as the card today | – |
| Leech | as the card today | – |
| Powder Keg | as the card today | – |
| Second Wind | Legendary only; as the card today | – |
| Spiked Jacket (new) | an enemy that hits the player takes 15 damage | – |

- Moves: Dash, Extra Jump, Wall Kick, Wall Run, Momentum, Trample. Abilities: the rest.
- An item at its limit stops dropping.
- The first item won in a run is Dash or Extra Jump.
- Target: about 15–20 items by round 15.

**6. Later, not in this block**
- The Black Market sells starting movement items, a wider starting pull range, extra rerolls and banishes, and a grapple
  hook as a loadout gadget. This replaces the upgrades NPC.
- Ground Slam may come later as a movement and damage ability.

**What this changes** (for the prompts that build it; checked against today's code, not built)
- `DA_XPCurve` BaseXP 100 → 10, XPIncreasePerLevel 30 → 5; `DA_LevelRewards` +10 → +2 MaxHealth, `GE_FullHeal` → a 10%
  heal; `GE_InitPlayerStats` PickupRadius 300 → 600.
- `DA_UpgradePool`: Reload Speed, Bigger Mags and the seven upgrades that become items leave it; nine new cards join it;
  `UGSUpgradePool` gets the falling chance, Banish and the reroll per 10 levels.
- The Floating Gun and Razor Cards fire on their own rate today, not the player's FireRate (an open question since Prompt
  38; decided here: Fire Rate speeds them).
- The Ability category and Legendary abilities on cards (0.8% chance) go with the abilities; items need their own data,
  drop rules and HUD.
- Tests that name the leaving upgrades or the old XP numbers (`Upgrades.*`, `Progression.*`, `Checkpoint.*`,
  `UI.UpgradeChoice`) change in the prompt that makes them untrue.

**Open questions** (settled in each prompt)
- Raise the Stakes: are the extra guards light guards only, and do they pay as usual?
- Luck: which rolls it touches beyond the card rarity (slot machine prizes?) and how much one point moves them.
- Banish: does a banished card come back after a new run only, and do weapons count?
- Wall Run's and Momentum's limits; Item rarities other than Trample and Second Wind.
- Where the slot machine design of 2026-11-24 is recorded.

### Prompt 71 — Slide-hop chains and ramp boost
Movement every run starts with (no card, no item); it works in the hub too. The camera, the dash and the normal jump are
unchanged.
- **New numbers** in `UGSSlideSettings` (`DA_SlideSettings` uses the class defaults): "Slide Hop" `MaxChainSpeed` 1,800
  cm/s, `ChainSlideBufferTime` 0.15 s, `ChainSlideHoldTime` 0.25 s; "Ramp Boost" `RampMinAngle` 5°, `RampAcceleration`
  1,700 cm/s², `MaxRampSpeed` 2,250 cm/s. Both caps × the Move Speed ratio, like the slide's other speeds
  (`GetMaxChainSpeed`, `GetMaxRampSpeed`). `SlideHopSpeedMultiplier` stays 1.1; `GetHopSpeed(Speed, Ratio)` = Speed × 1.1
  up to the chain cap, a speed already above it kept.
- **A hop keeps its speed** (`AGSCharacter::Jump` during a slide): the hop takes over the slide's friction override, so
  the air doesn't brake it while it is faster than running speed (at or below running speed the air brakes as before).
  Air steering is as before. The override ends when it lands (or the jump never leaves the ground within 0.2 s, or a
  dash starts). Landing without sliding brakes back to running speed as before.
- **Chain slide on landing** (`HandleHopLanded`, from `OnMovementModeChanged`): if the slide input is held, or was
  pressed up to 0.15 s before landing (`UGSAbilitySystemComponent::GetLastInputPressTime`, new: the last press time of
  every input tag), `GA_Slide` activates at once; its `CheckCooldown` lets it through while the character asks
  (`IsChainSlideRequested`). The slide starts at the landing speed (no boost, no MaxSpeed cap) and holds it for 0.25 s
  before it decays, so hopping again in that window loses nothing.
- **Ramp boost** (`TickSlide`): the slope of the floor along the slide (`GetDownhillAngle`, from the floor's impact
  normal); above 5° downhill the slide doesn't slow or time out and gains `RampAcceleration` × sin(slope) a second, up to
  the ramp cap. Back on flat ground the decay starts over from the speed it has. Uphill slides decay as before.
- **Hooks:** `GetSlideSpeed`, `IsRampBoosting`, `IsChainSlide`, `IsHopMomentumActive`, `GetLastHopSpeed`,
  `GetLastHopLandingSpeed`, `GetSlideHops`, `GetChainSlides`. Log `[slide] chain slide N at X cm/s (hop K)` (Verbose).
- **Measured** (`Movement.SlideHop`, a 200 m strip and a 20° ramp spawned 50 m over the town): a hop left at 1,530 cm/s
  and landed at 1,530; six chained hops 1,650 / 1,800 / 1,800 / 1,800 / 1,800 / 1,800, never faster; a second down the
  20° ramp 1,500 → 2,081 cm/s; at Move Speed ×2 hops 3,300 / 3,600 / 3,600 and half a second down the ramp 3,000 →
  3,291 (cap 4,500).
- **Test** `Movement.SlideHop` (five checks, see the test table). Abilities tests and `Upgrades.MoveSpeedSlideDash` pass;
  no existing test needed a change. Full suite not run (light testing).
- **PIE check** (the Strip, god mode, round paused, driven frame by frame by an editor Python script with `GSRun`,
  `GSPress Ability.Slide` 0.85 s after each takeoff and `GSJump` on each landing): five chained hops up the north
  boulevard from x = 41 m landed at 1,629 / 1,792 / 1,800 / 1,800 / 1,800 cm/s, each a chain slide, 83 m in all; a slide
  started 1.5 m before the top of Diamonds' R1a roof ramp (8.5 m long, 4.5 m high) reached the bottom at 1,708 cm/s
  (running: 900).
- **Decided here, to confirm:**
  - A chain slide starts at the landing speed with no SpeedBoost and no MaxSpeed cap, and it applies the 1 s cooldown
    again (only the landing ignores it).
  - The ramp's gain is 1,700 cm/s² × the sine of the slope (a little under the player's gravity); it doesn't grow with
    Move Speed (only the caps do).
  - After a ramp the decay starts over for its full 0.8 s from the speed the slide has.
  - A slide that runs off the end of a ramp (or a roof) into the air is not a hop: the air brakes it as before.
  - A hop's speed and chain cap use the Move Speed ratio at the moment of the hop.
  - A dash during a hop ends the hop's momentum (the dash sets its own exit speed).
  - The press buffer is kept for every input tag on the ASC (used by the slide only).
- **Seen while checking (not changed):** after automation tests in the same editor session, `gs.Market.Return` (and the
  portal) still opened the town: the tests' run-map override is honoured while `GIsAutomationTesting` is true, and it
  stayed true after the MCP test run. Opening the Strip with `open` worked. Fixed in Prompt 72b.

### Prompt 72 — Faster levels
Numbers, plus how several level-ups in a row are picked. Enemies and weapons are not rebalanced (later).
- **The curve:** `DA_XPCurve` (`UGSXPCurve` class defaults; the asset uses them) `BaseXP` 10, `XPIncreasePerLevel` 5: level
  2 costs 10, level 3 15 more, level 4 20 more; 6,370 XP in total reaches level 50 (table in Tuning values). A light guard
  still pays 1 XP.
- **What a level gives:** `GE_LevelUp_MaxHealth` +2 MaxHealth per level (was +10; the class default, which the asset
  inherits). The full heal is gone: `UGSLevelRewards::LevelUpHealFraction` 0.1 (new, `DA_LevelRewards`) heals 10% of
  MaxHealth after each level's rewards, through `UGSHealEffect` (`LevelUpHealEffect` can replace it), never above
  MaxHealth and not for a dead player; several levels at once heal 10% each (`UGSProgressionComponent::ApplyLevelUpRewards`).
  `UGSLevelRewards::FullHealEffect` is removed; `GE_FullHeal` / `UGSFullHealEffect` stay, unused. Still three cards per
  level and a pause for each pick.
- **Several level-ups at once:** already so since Prompt 19 (a pick that opens the next queued offer keeps the game paused;
  the screen says "+N more upgrades after this"). Fixed here: the line went stale when offers were queued behind an open one
  (one gain worth three levels showed "+1 more" with two waiting) and before the cards were revealed.
  `UGSUpgradeComponent::OnQueuedOffersChangedNative` (new) fires when an offer is queued behind the open one, and the
  choice screen refreshes the line on every offer change (`UGSUpgradeChoiceWidget::GetQueuedLabel` for tests).
- **Pull range:** `GE_InitPlayerStats` PickupRadius 300 → 600. A Magnet pick stays +15% of the starting range per Common
  pick (now +90 cm).
- **Test** `Progression.FastLevels` (five checks, see the test table).
- **Tests changed** (one line each):
  - `Progression.XPAndLevels`: held the old curve (100 / +30); now 10 / +5 (26 XP → level 3 with 1 over).
  - `Progression.EndlessLevels`: totals and HUD texts for the old curve (155,430 to level 100, "3,070") and a full heal;
    now 25,245, "505", and 98 heals of 10% that fill Health again.
  - `Progression.LevelUpRewards`: +10 per stack and a full heal; now +2 and 10% per level. Its new-run clamp check now sets
    Health full first (the 10% heals no longer fill it).
  - `Progression.LevelUpFeedback`: "+20" / "+30 Max Health" → "+4" / "+6"; the kill's orb is collected at XPGain 0.5,
    since its 10 XP is now a level-up of its own and the next step needs two level-ups from one gain.
  - `Upgrades.Offers`, `UI.UpgradeChoice`, `Upgrades.WeaponSlots`, `Checkpoint.SevenWeapons`: awarded a flat 100 XP for "one
    level-up" (now five); they award the curve's level-2 cost. `Upgrades.Offers` also expects +2 MaxHealth and a 10% heal.
  - `Economy.KillCombo`, `UI.RoundHUD`: `gs.XP.Add 100` / `200` for one level-up; now the XP to the next level
    (`XPToNextLevel()` helper).
  - `Economy.XPOrbs`: its 15 XP orb now levels up and pauses the game; the test takes the offers.
  - `Economy.CashPickups`: its kills' XP orbs now level up and pause the game mid-wait; XPGain 0 (it checks cash only).
  - `Upgrades.FireRateAndMagnet`: the base radius is 600 (was 300); the drop is placed 900 cm away (was 520) to stay
    beyond it and inside Magnet ×10 (1,500); the orb's level-up offer is taken while the drop flies in.
- **Tests run:** the Progression tests, `Upgrades.Offers`, `UI.UpgradeChoice`, the Economy tests,
  `Upgrades.FireRateAndMagnet` and the other three changed tests (`Upgrades.WeaponSlots`, `Checkpoint.SevenWeapons`,
  `UI.RoundHUD`): all pass. Full suite not run: other areas' tests that collect enemy XP orbs may now level up and pause
  mid-wait (Known issues).
- **PIE check** (the Strip, god mode, `gs.Debug.AutoPickUpgrades 1`, `gs.KillAll` every 2 s, every pickup vacuumed at each
  clear; the `[round]` lines): level 4 after round 1 (50 kills, 50 XP), 8 after round 2 (102 kills, 130 XP), 12 after
  round 3 (153 kills, 195 XP). 17 offers were taken in the three rounds.
- **Decided here, to confirm:**
  - The 10% heal is measured after that level's +2 (so 10% of the new MaxHealth).
  - The heal goes through the health orbs' heal effect (so a heal over MaxHealth is clamped, nothing is banked).
  - The level-up banner still lists only the "+N Max Health" line (no heal line).
  - The "+N more" line follows the queue at once, also while the "LEVEL UP!" banner plays before the cards.

### Prompt 72b — Fix: the portal opens the Strip after tests
A small fix. After automation tests had run in an editor session, the Start Run portal and `gs.Market.Return` opened
`L_Town_Graybox` until the editor was restarted. The tests' run-map override was honoured while `GIsAutomationTesting`
was true, and that stayed true after a test run through the MCP tools.
- **The override lasts only as long as the test that set it** (`AGSHubGameMode::SetRunMapOverrideForTests`):
  - Setting it binds a one-shot handler on `FAutomationTestFramework::OnTestEndEvent` that clears it.
  - That event fires from `StopTest` for every ending test: a pass, a failure, a latent timeout or an abort (the framework
    empties the latent queue and still stops the test).
  - Clearing it by hand (an empty path) removes the handler.
  - Compiled only with `WITH_AUTOMATION_TESTS`.
- **The hub no longer reads `GIsAutomationTesting`:** `GetRunMapToOpen` returns the override while it is set, else `RunMap`.
  `HasRunMapOverrideForTests()` is new.
- `BeginPIE` still sets the town override at the start of every test.
- **Test changed:** `Map.StartRunPortal` gets one check: with its own override cleared, the run map the hub would open
  (`GetRunMapToOpen`) is the Strip.
- **Tests run:** the Map tests (6) and `Player.ReturnToHubRestoresInput`: all pass.
- **PIE check:** in the same editor session, right after those tests, PIE in the hub. Walking into the portal logged
  "starts a run (/Game/BanditBaller/Maps/L_Strip_Graybox …)" and the run started on the Strip. `gs.Market.Return` calls the
  same `StartRun`.

### Prompt 73 — Rerolls every 10 levels and Banish
The level-up screen gets earned rerolls and a Banish button on every card.
- **Data** (`UGSUpgradePool`, class defaults; `DA_UpgradePool` uses them):
  - `RerollsPerRun` 3, as before;
  - `RerollEveryLevels` 10 (new; 0 = none);
  - `BanishesPerRun` 3 (new).
- **Earned rerolls:** `UGSUpgradeComponent::HandleLevelUp` adds one reroll on reaching level 10, 20, 30 and every 10th
  level after (`[upgrade] … level 10, +1 reroll (4 left)`). There is no limit on how many are held. Several levels in
  one gain add one for each 10th level crossed.
- **Banish** (`UGSUpgradeComponent::BanishCard(Index)`, through `AGSGameMode::BanishUpgradeCard(PS, Index)` like
  `ChooseUpgrade` / `RerollUpgradeOffer`):
  - What it does:
    - The card's upgrade goes on the run's banished list (`GetBanished`, `IsBanished`), and every later offer leaves it
      out (`UGSUpgradePool::RollOffer` takes an excluded set).
    - The card is replaced at once by one new roll from what is left, leaving out the offer's other cards
      (`UGSUpgradePool::RollCard`, the same per-card roll as an offer).
    - The other cards stay, no reroll is used, and one banish is.
  - **Refused** (`CanBanishCard` says why, the log too):
    - no offer open, or no such card;
    - no banishes left;
    - an owned weapon's card;
    - fewer upgrades would be left than an offer needs (`UGSUpgradePool::CountOfferable` < `ChoicesPerOffer`).

    A weapon not yet owned can be banished.
  - **First offer:** a banished weapon card is replaced by another weapon card while no other card of the offer is a
    weapon, as a reroll keeps one.
  - New offer event `EGSUpgradeOfferChange::CardReplaced`; `OnBanishesLeftChangedNative`.
  - **Run state:** `ResetUpgrades` (a new run) refills the banishes and forgets the banished list.
  - There is still no skip.
- **The pool's roll** was split into `GatherCandidates` / `RollOneCard` (shared by `RollOffer`, `RollCard` and
  `CountOfferable`). With nothing excluded it draws from the stream exactly as before.
- **Choice screen** (MCP):
  - `WBP_UpgradeCard`: the card's overlay is wrapped in a VerticalBox with a dark red `BanishButton` ("BANISH") under
    the card, outside the card's click area. It is greyed out while that card can't be banished
    (`UGSUpgradeCardWidget::SetBanishAllowed`).
  - `WBP_UpgradeChoice`: "Banish (N left)" (`BanishText`) next to the Reroll button, and the hint line mentions banish.
  - Keys: B (keyboard) and X (gamepad) banish the selected card; with no card selected they do nothing.
  - A banish swaps the cards in place and locks input for 0.3 s, like a reroll.
- **Debug:**
  - `gs.Upgrade.Banish <card index>` (new).
  - `gs.Upgrade.List` adds "Rerolls: N left (+1 every 10 levels); banishes: N left; banished: …".
  - The offer line (`gs.Upgrade.Offer` / `Choose` / `Reroll`) ends with "N banish(es) left".
- **Test** `Upgrades.Banish` (four checks, see the test table).
- **Tests changed** (both untrue since Prompt 72, found by this prompt's Upgrades run):
  - `Upgrades.Dynamite`: its kills' XP orbs now level the player up and the pause stopped game time. XPGain 0 (it checks
    Dynamite only).
  - `Upgrades.PowderKegChainEnds`: the same, and the level's +2 MaxHealth read as Health 102. XPGain 0 (it checks blasts
    only).
- **Tests run:** the Upgrades tests (25) and `UI.UpgradeChoice`: all pass.
- **PIE check** (the Strip, god mode, round paused):
  - `gs.XP.Add 10` opened the first offer: Dash Charge, Lucky Coin, Barbed Wire.
  - `gs.Upgrade.Banish 1` banished the Lucky Coin. The card became the Floating Gun; the other two stayed; banishes went
    3 → 2 and rerolls stayed 3.
  - `gs.Upgrade.Reroll` gave a new offer (rerolls 2).
  - Picking and `gs.XP.Add 260` reached level 10: "level 10, +1 reroll (3 left)".
  - A later offer showed BANISH under each card, greyed out on the owned weapon (Dynamite), and "Banish (2 left)" next to
    "Reroll".
  - Screenshot: `Saved/Screenshots/WindowsEditor/ScreenShot00180.png`.
- **Decided here, to confirm:**
  - An owned stat boost or ability can be banished (it stays owned, it just isn't offered again); only owned weapons are
    protected.
  - "Fewer upgrades would be left than an offer needs" counts every upgrade that could be offered now (weapon slots
    respected, Legendary abilities included) after the banish.
  - On the first offer, a banished weapon card is replaced by a weapon only when no other card is a weapon. With no
    weapon left to roll, the card is replaced as usual.
  - The banish key works on the selected card only (B / gamepad X); the mouse uses each card's button.
  - The earned reroll comes on the level-up itself (before its offer opens).

### Prompt 74 — The number cards
Six new stat boosts join the level-up cards. Reload Speed and Bigger Mags leave the pool. Move Speed, Magnet and XP Gain
get less likely with each pick. The abilities stay on the cards until Prompt 78 turns them into items.
- **The six cards** (built like the other stat boosts: a `UGSUpgradeEffect_*` class, a `GE_Upgrade_*` Blueprint child, a
  `DA_Upgrade_*` asset with `ValueText`, an attribute, the placeholder icon `DefaultTexture` like every card; the rarity
  multiplies as for the others):

  | Card | Common pick | Attribute | How it works |
  |---|---|---|---|
  | XP Gain | +7% XP | `XPGain` (existing), Multiply | every orb's XP x XPGain at pickup |
  | Max Health | +15 max health | `MaxHealth`, Additive | each pick also heals what it added (`UGSUpgradeEffect::bHealsByPickValue`, through `UGSHealEffect`; not when dead) |
  | Regen | +0.3 health a second | `HealthRegen` (new) | `AGSGameMode::TickRegen` every `DA_CombatSettings.RegenInterval` 0.5 s heals HealthRegen x 0.5 (world timer: pauses with the game; only the run's GameMode; never while dead; nothing at full health) |
  | Armor | 5% less damage taken | `Armor` (new, the share removed, 0..0.99) | the picks multiply (`UGSUpgradeData::bPicksMultiply`: total = 1 - the product of (1 - each pick)); in the damage path after a Floating Shield and before Health and Second Wind |
  | Luck | +5% luck | `Luck` (new) | every card roll multiplies the Rare, Epic and Legendary weights and the Legendary ability chance by 1 + Luck (`UGSUpgradePool::RollRarity` / `GetLegendaryAbilityChance`, `UGSUpgradeComponent::GetLuck`); which upgrade comes up and whether a bet wins aren't touched |
  | Sticky Fingers | +10% cash from kills | `KillCashMultiplier` (new, base 1), Multiply | `AGSGameMode::HandleKill`: the kill's cash (after the combo, as before) + its share x (multiplier - 1); the fraction carries to the next kill (`AGSPlayerState::TakeKillCashBonus`, run state); not the round bonus |

  - Cards and "Now:" lines: "+7% XP", "+15 max health", "+0.3 health a second", "5% less damage taken" (two picks: "Now:
    9.75% less damage taken"), "+5% luck", "+10% cash from kills". Shown values now round to 0.01, not 0.1
    (`UGSUpgradeData::ToDisplayValue`), so a Rare Regen reads "+0.45".
  - `gs.Upgrade.List`'s Stats line adds XPGain, MaxHealth, HealthRegen, Armor, Luck and KillCashMultiplier.
- **Out of the pool:** `DA_Upgrade_ReloadSpeed` and `DA_Upgrade_BiggerMags`. Their assets, effects and attributes stay,
  and `gs.Upgrade.Grant` still grants them. `DA_UpgradePool` holds 25 upgrades: 11 Stat Boosts, 6 Abilities, Second Wind
  and 7 Weapons.
- **Falling chance** (`UGSUpgradeData::ChanceFalloffPerPick` and `MinChanceShare`, `GetAppearanceWeight(Picks)`):
  - Each pick of any rarity multiplies the card's AppearanceWeight by 1 - falloff, never below the floor share of its
    start.
  - The offer roll (`PickByWeight`) uses it with the player's picks, so it resets with the run.
  - Move Speed, Magnet and XP Gain: 0.02, floor 0.2.
- **The pool's roll** takes Luck (`RollOffer`, `RollCard`, `RollRarity`, default 0). With Luck 0 and no picks of a falling
  card it draws from the stream exactly as before.
- **Assets** (editor Python): `GE_Upgrade_XPGain` / `_MaxHealth` / `_Regen` / `_Armor` / `_Luck` / `_StickyFingers`;
  `DA_Upgrade_XPGain` / `_MaxHealth` / `_Regen` / `_Armor` / `_Luck` / `_StickyFingers`; `DA_UpgradePool`;
  `DA_Upgrade_MoveSpeed` and `DA_Upgrade_Magnet` (falloff).
- **Test** `Upgrades.NumberCards` (five checks, see the test table). Measured:
  - XPGain 1 → 1.07 → 1.28; MaxHealth 100 → 115 → 160 (the health with it); Regen 0.3 → 1.2; Armor 0.05 → 0.1925;
    Luck 0.05 → 0.2; KillCashMultiplier 1.1 → 1.4.
  - 20 Armor picks: Armor 0.6415, and a 50 hit took 17.92.
  - 2,000 offers: 1,047 non-Common cards without Luck, 1,739 with +100%; the same upgrades in the same places in all
    1,911 offers with no Legendary ability.
  - XP Gain's weight is ×0.8171 after 10 picks and 0.2 after 100.
- **Tests changed** (one line each):
  - `Upgrades.Offers`: it counted 21 upgrades and 20 even ones; now 25 and 24.
  - `Upgrades.PickValues`: its list gets the six cards (Armor's total multiplies) and expects Reload Speed and Bigger Mags
    out of the pool.
  - `Upgrades.BiggerMagsAndLeech`: Bigger Mags is no longer in the pool.
  - `Checkpoint.SevenWeapons`: 25 upgrades, the six in, the two out, which also aren't required to be in the pool.
  - `Upgrades.LuckyCoin`: XPGain 0. Untrue since Prompt 72: its kill's XP orb levels the player up, and the offer's pause
    came after the test had unpaused (it passed in Prompt 73 by timing).
- **Tests run:** the Upgrades tests (26), `Economy.CashPickups`, `Checkpoint.SevenWeapons`: all pass.
- **PIE check** (the Strip, round paused; one `gs.Upgrade.Grant` of each card):
  - The Stats line read XPGain 1.07, MaxHealth 115, HealthRegen 0.3/s, Armor 0.05, Luck 0.05, KillCashMultiplier 1.1.
  - Armor: `gs.Damage.Self 50` with god mode off took 47.5 (115 → 67.5).
  - Regen: Health rose to 73.65 over the next ~20 s.
  - Sticky Fingers: three Armed Guards ($15) killed one after another paid $16, $17 (the carried half dollar) and $16.
  - XP Gain: a collected 15 XP orb gave +16.
- **Decided here, to confirm:**
  - Max Health heals the pick's value at once (not to full); a dead player's pick doesn't heal.
  - Regen heals in 0.5 s steps (in `DA_CombatSettings`). It isn't shown as a pop-up or counted in run stats.
  - Armor applies to every hit that reaches Health (enemy hits, `gs.Damage.Self`, a grenade); damage numbers and run-stats
    damage taken show the reduced amount.
  - Luck multiplies only the weights above Common (not Common's), and the Legendary ability chance (capped at 1). It is
    stored as a fraction (0.05 = 5%).
  - Sticky Fingers multiplies the kill's cash after the combo; light guards' $1 piles get the extra whole dollars as the
    carry fills; the carry resets with the run.
  - The falling chance's floor is a field on every card (default 0.2), used only where the falloff is above 0.
  - Shown values round to 0.01 (they rounded to 0.1).


### Prompt 75 — Fire Rate, Projectile Count and Size on every weapon
Two new cards, and Fire Rate now reaches the automatic weapons.
- **Fire Rate on every weapon.** Each weapon's time between attacks is divided by the player's `FireRate`
  (`GSCombat::GetFireRate`):
  - The Floating Gun (`GetShotInterval`) and Razor Cards (`GetThrowInterval`): a change mid-burst re-times from the last
    attack, as a power pick does.
  - Dynamite, the Lucky Coin, the Molotov and the Tomahawk (`Get…Interval`): the next attack is due one new interval
    after the last scheduled one.
  - Barbed Wire's time between hits (`UGSBarbedWireComponent::GetTickInterval`, new).
  - Every schedule stays exact and drift-free (attacks are due from the last scheduled time, not the frame).
  - The Fire Rate card now reads "Your gun fires faster, and every automatic weapon attacks more often."
- **Projectile Count** (new card, `DA_Upgrade_ProjectileCount`, `GE_Upgrade_ProjectileCount`, attribute `ProjectileCount`,
  +0.1 per Common pick, "+10% chance of an extra projectile"):
  - `GSCombat::RollExtraProjectiles` per attack: the whole part is certain and the fraction is one roll on the run stream
    (no roll at a whole value, so a player without the card replays as before). There is no cap.
  - **The gun** (`GA_Fire`): each extra bullet is its own trace from the muzzle, fanned out
    `DA_CombatSettings.ExtraBulletSpread` 3° to alternating sides. It has its own damage, crit and impact, uses no
    ammo and adds no recoil. The damage loop moved into `UGSGameplayAbility_Fire::ApplyShotDamage`, shared by the shot and
    its extras; `GetExtraBullets` counts them.
  - **Floating Gun, Razor Cards, Lucky Coin** (each component's `FindTargetsFor`): extra ones at the next nearest targets
    they can see (a few line checks per extra), or the same target if there is only one. A Lucky Coin extra is a flip of
    its own.
  - **Tomahawk:** extra tomahawks in the volley (`FindAnyTargets`; round the targets again if there are few).
  - **Dynamite** (`FindAnyTargets`) and **Molotov** (`FindAnyTargetsInOrder`): extra throws at the next group, meaning
    the next target outside the blasts or patches already aimed at, or the first again.
  - **Barbed Wire** doesn't gain.
  - Shared target pick: `GSTargets::PickForExtras`. Counters: `GetExtraShots` / `GetExtraCards` / `GetExtraFlips` /
    `GetExtraTomahawks` / `GetExtraThrows`.
- **Size** (new card, `DA_Upgrade_Size`, `GE_Upgrade_Size`, attribute `Size` base 1, +8% per Common pick, "+8% size"):
  - It multiplies Dynamite's blast radius, Powder Keg's blast radius, the Barbed Wire ring and the Molotov patch.
  - It widens how cards, coins and tomahawks hit (their sweep radius) and how they look (mesh scale).
  - Bullets (the gun's and the Floating Gun's) don't change.
  - What the player sees grows with it: the blast effects and the patch are drawn at their radius, and the ring is rebuilt
    at its radius.
- `DA_UpgradePool` holds 27 upgrades (13 Stat Boosts). `gs.Upgrade.List`'s Stats line adds ProjectileCount and Size.
- **Test** `Upgrades.EveryWeaponStats` (five checks, see the test table). Measured:
  - Fire Rate ×2: Dynamite every 2.000 s (3 throws in the window, 3 expected) and Barbed Wire every 0.250 s (20 ticks,
    20 expected).
  - Projectile Count 100%: 4 Razor Cards attacks threw 8 cards; 3 pistol shots used 3 rounds and fired 3 extra bullets.
  - Projectile Count 50%: 176 of 400 attacks sent an extra one.
  - Size ×2: blast 300 → 600, ring 350 → 700, drawn at 700.
  - Barbed Wire: 5.00 per hit with and without Projectile Count 300%, one hit per tick.
  - While building it: the cop from an earlier step was still in the ring (two hits per tick). The test now clears the
    enemies first.
- **Tests changed** (one line each):
  - `Upgrades.Offers`: it counted 25 upgrades and 24 even ones; now 27 and 26.
  - `Upgrades.PickValues`: the two new cards are added, and the Floating Gun's shots a second now include the Fire Rate
    the test picks earlier (it expected 1.5 × 1.55 and got 3.72 = × Fire Rate 1.6).
  - `Checkpoint.SevenWeapons`: 27 upgrades with the two new cards.
- **Tests run:** the Upgrades tests (27), the Weapons tests (3), `Checkpoint.SevenWeapons`: all pass.
- **The cost** (PIE on the Strip, round 20, god mode, Razor Cards, Dynamite and the Lucky Coin at power 5, the pistol on
  `gs.Debug.AutoFire`, camera pitch held; `gs.Crowd.Stats 20`; the editor caps PIE at 120 fps):

  | | fps | Frame avg / p95 / worst | Game thread avg / p95 | Kills a second | Over 33 ms |
  |---|---|---|---|---|---|
  | Projectile Count 300%, Fire Rate ×2 | 119.3 | 8.38 / 8.42 / 14.1 ms | 6.81 / 8.25 ms | 58.5 | 0 |
  | Projectile Count 0, Fire Rate ×1 (right after) | 119.8 | 8.35 / 8.33 / 26.9 ms | 5.15 / 6.79 ms | 8.9 | 0 |

  - No clear drop: the frame stays at the cap, and the game thread is about 1.7 ms higher on average while killing six
    times as fast.
  - With the loaded build the round's crowd was killed as it arrived (797 alive at the start, 0 at 20 s).
  - The weapons themselves cost under 0.04 ms a frame each; projectiles 0.08 ms, pickups 0.19 ms.
- **Decided here, to confirm:**
  - The gun's extra bullets fan out sideways (3° apart, alternating sides), not randomly, and fly to the weapon's range.
  - A Lucky Coin extra is a separate flip with its own bounces.
  - "The next nearest group" for Dynamite and the Molotov is the best (Dynamite) or nearest (Molotov) target outside the
    blasts or patches already aimed at in that attack.
  - Size scales the Powder Keg blast too (the player's blast).
  - Fire Rate isn't applied to Molotov patches' burn interval (the patch's own timer), only to how often bottles are
    thrown.
  - Extra attacks are counted in the existing counters (a Razor Cards attack with an extra card counts two cards, one
    attack).

### Prompt 76 — Raise the Stakes
One new stat boost that changes the rounds.
- **The card** (`DA_Upgrade_RaiseTheStakes`, `GE_Upgrade_RaiseTheStakes` / `UGSUpgradeEffect_RaiseTheStakes`, new attribute
  `RaiseTheStakes`, +0.1 per Common pick, the rarity multiplying it as for the others): a Stat Boost, "+10% guards each
  round", description "More guards every round. More guards, more XP and cash." Its "Now:" line shows the total. The
  placeholder icon like every card. `DA_UpgradePool` holds 28 upgrades (14 Stat Boosts).
- **Rounds that start after a pick** (`UGSWaveDirector`):
  - When a round starts it takes the players' share (`GetStakesBonus`, the highest `RaiseTheStakes` of the players;
    `TODO(co-op)`) and keeps it (`FGSRoundWave::StakesBonus`). Its light guards are `CopsByRound` x (1 + the share),
    rounded (`UGSCrowdSettings::GetCopsForRound(Round, StakesBonus)`). Rounds already open keep their size.
  - The specials budget is the round's light guards ÷ 25 as before, so it rises in step (round 10 at +50%: 750 guards,
    budget 30).
  - Only the count is scaled: the round stream draws the Runner share, the order and the specials exactly as before, so
    the same seed and the same picks give the same wave.
  - The `[wave]` round line starts with "Raise the Stakes +50%," when a round has it.
- **The limits stay.** The crowd cap is the newest round's own count (with its share), at most
  `DA_CrowdSettings.MaxRoundCopsAlive` 3,000 (new). The rest of a bigger round waits and comes in as others die (the
  usual "held at the cap", nothing banked). At most 60 specials alive and each type's own limit, as before. The roll-over
  rule (10% of the round's light guards left, or 45 s) is unchanged and counts the round's own bigger total.
- No extra pay per guard: each still pays the type's flat cash and XP.
- `gs.Upgrade.List`'s Stats line adds RaiseTheStakes.
- **Test** `Round.RaiseTheStakes` (four checks, see the test table). Measured: round 10 at +50% 750 light guards, budget
  30.00; round 5 kept its 250 after 10 picks while open (250 arrived), round 6 had 600 (300 x 2); round 30 at +100% had
  6,000, at most 3,000 alive, and after 500 were killed 500 more came in (2,500 still to come).
- **Tests changed** (one line each):
  - `Upgrades.Offers`: it counted 27 upgrades and 26 even ones; now 28 and 27.
  - `Upgrades.PickValues`: Raise the Stakes added to its list (30 checked).
  - `Checkpoint.SevenWeapons`: 28 upgrades with Raise the Stakes.
  - `Round.ClearBonus`: untrue since Prompt 72 (the cleared rounds' XP orbs level the player up and the offer's pause
    stopped the vacuum); it now runs with a copy of the XP curve whose level 2 is out of reach (`OverrideXPCurveForTest`),
    so the XP earned is still checked.
  - `Round.WaveBudget`: untrue since Prompt 72 (the same pause stopped the waiting spawns); XPGain 0 (it checks no XP).
- **Tests run:** the Round tests (14), `Crowd.Rounds`, `Upgrades.Offers`, `Upgrades.PickValues`,
  `Checkpoint.SevenWeapons`: all pass.
- **PIE check** (the Strip, god mode, seed 7606): five `gs.Upgrade.Grant RaiseTheStakes` in round 1 (the log read "total
  +50% guards each round", `gs.Upgrade.List` "RaiseTheStakes 0.50"), then `gs.Round.Skip`. Round 2 started with "Raise
  the Stakes +50%, crowd 150" (100 without it), specials budget 6 (3 Armed Guards; 2 without it), crowd cap 150; 12 s
  later the HUD read "ROUND 2 / 91 guards · 3 specials" with the guards streaming in, and the x5 Raise the Stakes icon in
  the upgrade row.
- **Decided here, to confirm:**
  - The share is read when a round starts (a pick between two rounds counts for the next one, also when it rolls in).
  - The count is rounded to whole guards; Runners keep their 20–30% share of the bigger crowd.
  - The 3,000 alive limit is a new setting (`MaxRoundCopsAlive`) rather than the `CopsByRound` value; `gs.Crowd.Test`
    and `gs.Crowd.Hold` keep their own limits.
  - Raise the Stakes can be picked any number of times (no cap); the alive limits hold however big a round gets, and
    from round 30 a +100% round takes about twice as long to arrive in full.
  - The specials budget follows the bigger crowd with no limit of its own, so `MaxGeneratedEnemies` 150 (a round's
    purchase cap) can now be reached: round 30 at +100% bought 114 specials.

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


### Prompt 81b — Wall run tilt
The user saw the body tilt the wrong way during a wall run: the head into the wall and the feet away from it.
- `AGSCharacter::TickWallRunLean` now tilts the mesh the other way and about the capsule's centre instead of the feet: the
  body's up turns toward the wall's normal (away from the wall), and the mesh's place (ACharacter's `BaseTranslationOffset`,
  which follows crouching) turns with it, so the feet swing in toward the wall and the head leans out. 20° as before
  (`WallRunLeanAngle`), eased in and out at 120°/s; upright again (place and rotation) after the run.
- **Tests run:** Movement (3): all pass (no test checks the tilt).
- **PIE check** (the Strip, the Diamonds corner tower's plaza face, a Legendary Wall Run): mid-run, the feet were at the
  wall and the head leaned out (the wall on the left of the camera). Screenshot: `Saved/Screenshots/Prompt81/WallRunTilt.png`.
- **Decided here, to confirm:** the pivot is the capsule's centre, so at 20° the feet come about 30 cm toward the wall
  (still clear of it: the capsule's side runs 0–60 cm off the wall).


### Prompt 81c — Wall run sidestep
The user felt stuck to the wall: only a jump or the end of the time took them off it. They chose (asked first): any move
input pointing away from the wall ends the run, judged on the world direction of the input (camera-relative, as movement
is), with a small sidestep away.
- **The sidestep** (`AGSCharacter::TickWallRun`, `IsWallRunLeaveInput`): while running, move input that points away from
  the wall (toward its normal) and more than `WallRunLeaveAngle` 30° off the run direction ends the run ("Leave"). With the
  camera behind the player that is W+A or A alone for a wall on the right, W+D or D for one on the left; the gamepad stick
  the same. The player leaves at the speed along the wall plus `WallRunLeaveSpeedScale` 0.5 × the running speed away from
  it, with no lift, then falls as normal. It uses no Wall Kick, no air jump and no push-off. The wall stays blocked until
  landing or another wall, as for any end of a run.
- A run doesn't start with the input already pointing that far away from the wall (it would step off at once).
- Unchanged: holding the input along the wall or a little toward it keeps running; letting go or turning back past 80°
  still ends it with no sidestep; a jump still pushes off.
- **Test changed:** `Movement.WallRun` gets check 5: W+A (away from the wall) 0.3 s into a run ends it with the sidestep.
  Measured: "Leave", velocity (883, −457, −14) against a running speed of 900, nothing else used.
- **Tests run:** Movement (3): all pass.
- **PIE check** (the Strip, the Diamonds corner tower's plaza face, the wall on the player's left, a Legendary Wall Run):
  0.35 s into the run the input turned to forward-right (W+D); the run ended ("Leave") and the player moved 2.7 m off
  the wall while falling and landed.
- **Decided here, to confirm:** the 30° and the half running speed are in `DA_PlayerMovementSettings` (`WallRunLeaveAngle`,
  `WallRunLeaveSpeedScale`); the stepped-off wall stays blocked until landing or another wall.


### Prompt 81d — Wall run per item
The user wanted to go back to the same wall and run it again after jumping off, stepping off or kicking off it, when
holding several Wall Run items; the Prompt 81 rule allowed a wall again only after landing or another wall. They chose
(asked first): one run per Wall Run item per jump, on any wall, and a short wait before the same wall takes a run again.
- **Runs per jump:** a new attribute `WallRuns`, +1 per Wall Run grant (`GE_Upgrade_WallRun` now also has a picks
  modifier, `Data.UpgradePicks`). `AGSCharacter` counts the runs started since landing (`GetWallRunsSinceLanded`) and a
  run starts only while it is below `GetWallRunsPerJump()`; landing sets it back to 0. Each run lasts as before (1 s +
  0.5 s per grant × rarity: two Commons 2.0 s each).
- **The same wall:** the old block ("not until landing or another wall") is gone. After a run ends (a push-off, a sidestep,
  the time, anything) or a kick off a wall, a new run on that same wall waits `WallRunReattachDelay` 0.3 s
  (`DA_PlayerMovementSettings`), so the player doesn't snap straight back on; another wall has no wait. Landing clears it.
- Unchanged: the push-off, the sidestep and Wall Kicks use no run; a run uses no air jump or Wall Kick.
- **A change with one item:** one Wall Run now gives one run per jump (before, a second wall in the same jump could be
  run). This follows the choice.
- **Debug:** the `[jump] wall run N (i of n this jump)` log line.
- **Test** `Movement.WallRunRepeat` (three checks, see `docs/reference/tests.md`). Measured with two Wall Runs: back at the
  same wall 0.4 s after a push-off, a second run (2 of 2 this jump); after the second push-off, no third run; after landing,
  runs at 0 and a run again. The first try failed check 2 on the test's timing: it held the input 0.5 s, long enough to
  fall 3 m to the floor and land (which rightly gave the runs back); the window is now 0.25 s and watches for a landing.
- **Tests run:** Movement (4) and Items (2): all pass. `Movement.WallRun` unchanged (each of its tries starts from the
  floor).
- **PIE check** (the Strip, the Diamonds corner tower's plaza face, two Wall Runs): a run at 4.5 m, a jump off 0.2 s in
  (up to 6.3 m, away from the wall), the input back toward the wall and along it: a second run on the same wall at 6.3 m
  ("2 of 2 this jump", 832 cm/s along it).
- **Decided here, to confirm:** the wait is 0.3 s and applies only to the wall just left; runs can now climb a tower
  (each push-off rises about 2 m before the next run), up to one run per Wall Run held.


### Prompt 81e — Wall run diagonal start
The user, coming back to a wall after a jump-off with W+A (wall on the left) or W+D (wall on the right), got no new run;
only W alone started one. Cause: in the air the speed is capped at running speed, so a 45° approach has only ~70% of it
along the wall, under the 90% a start needed. They chose (asked first): the whole air speed counts and the run goes at
that whole speed along the wall; input up to 70° into the wall; for every start.
- **The start** (`AGSCharacter::TryStartWallRun`): an air speed of at least `WallRunStartSpeedScale` 0.9 × running (the
  whole horizontal speed, no longer only the part along the wall), moving along the wall at most `WallRunMaxApproachAngle`
  70° into it (new; so the run has a direction: at least a third of the speed along it), and the move input within
  `WallRunMaxInputAngle` 70° of the run direction toward the wall (was 50°) or `WallRunLeaveAngle` 30° away from it.
- **The run** goes at that whole speed turned along the wall (`WallRunSpeed`; slide-hop speed included as before).
- For every start: the first run of a jump and the repeat runs.
- Unchanged: the run count per jump, the 0.3 s wait on the wall just left, the sidestep, the push-off, the time.
- **Test changed:** `Movement.WallRunRepeat` gets check 4: back beside the wall moving 45° into it with W+A, a run starts
  at the whole speed. Measured: 2 of 2 this jump, velocity (897, −4, 0) against a running speed of 900.
- **Tests run:** Movement (4) and Items (2): all pass.
- **PIE check** (the Strip, the Diamonds corner tower's plaza face, the wall on the left, two Wall Runs): a run, a jump
  off, then W+A back toward the wall: the second run started while still coming in, at 891 cm/s along the wall (832 with
  the same moves before the fix).
- **Decided here, to confirm:** the 70° approach limit (`WallRunMaxApproachAngle`); a run started from a slower diagonal
  approach after a slide-hop keeps the whole hop speed along the wall.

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

### Prompt 85 — Blackjack tables
The second gambling event in a run, after the slot machines, and built the same way: placed on event spots on the run
stream, used with E, the game paused while its screen is open, paid from run cash, prizes from DA_ItemPool.
- **Shared first:**
  - The item pick (`AGSSlotMachine::PickItem`, Prompt 79) moved unchanged to `UGSItemPool::PickPrize`, with its rules
    (`LegendaryOnlyChance`, `bFirstItemIsMovement`, `FirstItemChoices`: Dash, Extra Jump) now on DA_ItemPool instead of
    DA_SlotMachineSettings. Every gambling game uses it; the slots draw the same numbers as before (`Items.SlotMachine`
    passes unchanged apart from the call). The spot helpers moved to `AGSEventSpot` (`SortByLocation`, `TakeSpaced`).
  - The Use input: `IGSUsable` (`Core/GSUsable.h`) with a registry, `UGSUseSubsystem`; `AGSPlayerController::TryUse` uses
    the nearest usable thing in reach (flat distance), and each casino widget shows its prompt only while its own kind is
    that nearest one. `IA_Use` has a gamepad button: D-pad up (`IMC_Default`); the screens close with it too.
- **Where** (`AGSGameMode::PlaceBlackjackTables`, right after `PlaceSlotMachines` in `StartRun`): `TableCount` 3 tables on
  event spots of `Quarter` Diamonds that no machine stands on (`AGSBlackjackTable::PickSpots`: sorted, then random on the
  run stream, 40 m apart where the spots allow); the same seed gives the same three. They face the plaza.
- **The table** (`AGSBlackjackTable`, `Casino/`; `BP_GSBlackjackTable`; `DA_BlackjackSettings` on BP_GSGameMode): Blender
  placeholders in `Art/Blender/Casino.blend`: `SM_BlackjackTable` (a half-round table, green felt, a padded rail, wood
  apron, chip tray and card shoe; 277 triangles) and `SM_BlackjackDealer` (a static dealer in a white shirt, black
  waistcoat and red bow tie, 1.81 m, 240 triangles; a box blocks pawns, nothing can hurt him), an ice-white neon column
  (`SM_SlotBeacon` with `MI_Blackjack_Neon`) with a turning diamond on top (`SM_BlackjackDiamond`, 30 triangles) and an
  ice-white light. New materials `MI_Blackjack_Felt`, `_Rail`, `_Wood`, `_Chips`, `_Shirt`, `_Vest`, `_Hair`, `_Neon`
  (the bow tie is `MI_House_Tie`).
- **A deal** (`StartDeal` / `MakeMove`, rules in `Casino/GSBlackjack.h`): three stakes $150 / $400 / $1,000, +20% a deal
  on that stake at that table only; a split or a double costs the deal's price again with no raise. A fresh 52-card deck
  shuffled on the run stream each deal. Two cards each, the dealer's second face down; a natural on either side ends the
  deal at once. Hit, Stand, Double (first two cards: one card, then it stands), Split (same rank, once per deal; each
  hand gets its second card at once, hand 1's first; split aces get one card each and stand). The dealer draws to 17
  and stands on every 17, soft included. A hand on 21 stands by itself.
- **Payouts** (each hand on its own, `FinishDeal`): a win one item (a doubled win two, each rolled on its own), its
  rarity the slot bet's roll at that stake (`SlotBetForRarity`, Luck included) raised one step; a natural (not after a
  split) the item and twice the stake back; a push the stake back; a loss or bust nothing. Items through `PickPrize` and
  `GrantItem` (source "Blackjack"). The cards never see Luck.
- **The screen** (`UGSBlackjackWidget`, `UI/`, built in C++ like the slot machine's): the table, run cash, the dealer's
  cards and total (the hole card face down until the hands are done), each hand with its cards, total, stake and what it
  won, a marker on the hand being played, the moves (H / S / D / P, gamepad A / X / Y / RB; greyed out when not allowed
  or not paid for) and the three stakes (1 / 2 / 3, gamepad D-pad left / down / right) with price and rarity shares. E,
  Esc, gamepad B or D-pad up leaves, refused mid-deal ("Finish the hand first").
- **Run stats and summary:** deals, cash staked (doubles and splits included), cash won (all cash paid back) and items
  won (`RecordBlackjackStake` / `RecordBlackjackPayout`, `gs.Run.Stats`); WBP_RunSummary has a **Blackjack** row
  (`BlackjackValue`) after Slot machines.
- **Debug:** `gs.Blackjack.Show [0|1]` and `gs.Blackjack.Deck <cards>` (the next deal's cards first; also
  `AGSBlackjackTable::SetNextDeckForTest` in tests).
- **Test** `Casino.Blackjack` (five checks, see `docs/reference/tests.md`). Measured: three tables on Diamonds spots
  beside two machines, the same for seed 8501 twice; a low win gave a Rare Dash (−$150, the stake $180 at that table
  only); push ±0; bust −$216; a natural +$150 with an item; split aces −$360 with the 21 paid only its item; 8 8 split
  with a double: two items and one, −$450; the dealer stood on A 6; 2,000 low wins Rare 70.5% / Epic 22.0% / Legendary
  7.6%, no Common.
- **Tests run:** `Casino.Blackjack`, the Items tests (4) and `Economy.RunCash`, while working and once before the commit:
  all pass. `Items.SlotMachine` changed in one line: check 5 calls `UGSItemPool::PickPrize` (the pick moved; same check).
- **PIE check** (the Strip, seed 635708060, god mode, round held): `gs.Blackjack.Show` listed tables at (19300, 9100),
  (5200, 15400) and (10600, 1600) among 11 free Diamonds spots (the machines' Diamonds spot excluded). At Table 3 the
  prompt showed within 2.5 m; E opened it and paused the game. With $6,000: low $150 (3 2 4 A = 20 against J 6 9, a
  bust): the run's first item, a Legendary Dash; mid $400 (K K 20 against 17): an Epic Wall Run; high $1,000 (A 6,
  doubled to 14 against 18): lost $2,000. Then `gs.Blackjack.Deck 8s 10h 8d 6c 3h 10s Kd Qc` and the low stake ($180):
  split 8 8, doubled 11 to 21, stood on 18, the dealer drew to 26: a Rare Dash and a Rare Spiked Jacket for the doubled
  hand and a Rare Momentum for the other ($720 staked). E mid-deal was refused; after the hand E closed it and unpaused.
  Screenshots: `Saved/Screenshots/Prompt85/BlackjackTable.png` and `BlackjackScreen.png`.
- **Decided here, to confirm:**
  - The item pick's rules live on DA_ItemPool (the shared place), not on either game's settings.
  - The Use input's gamepad button is D-pad up (A, B, X, Y and LB were taken); the prompts still say "[E]".
  - A won item's rarity reads DA_SlotMachineSettings' bet weights (`SlotBetForRarity`), so the two can't drift apart.
  - A hand on 21 stands by itself; a split deals both second cards at once (hand 1's first); a player natural ends the
    deal without the dealer drawing; the dealer doesn't draw when every hand is bust; two naturals push (stake back, no
    item).
  - If no item can be given (every item at its limit), each missing prize pays the deal's price × 2 in run cash.
  - "Cash won" counts all cash paid back (pushes and naturals' double stake).
  - A deal can't be left; if the run ends under one (death can't happen while paused; a new run), it is dropped and its
    stakes are lost.
  - The tables face the plaza, 40 m apart where possible, Diamonds only (fewer free spots, fewer tables); the dealer is
    a static mesh; the neon column's EmissiveStrength is 12 (white blooms more than the machines' green at 25).
  - A test deck's cards are dealt first and removed once each from the fresh deck; repeats are allowed.


### Prompt 86 — The bookie
The third gambling event in a run, after the slot machines and the blackjack tables, on their pattern: event spots, the
run stream, E, run cash and the shared item pick of Prompt 85.
- **Where** (`AGSGameMode::PlaceBookies`, right after `PlaceBlackjackTables` in `StartRun`): `BookieCount` 2 bookies on
  Clubs event spots no slot machine or blackjack table uses (`AGSEventSpot::PickFreeInQuarter`, now shared with the tables;
  40 m apart where the spots allow); the same seed gives the same two. They face the plaza.
- **The bookie** (`AGSBookie`, `Casino/`; `BP_GSBookie`; `DA_BookieSettings` on BP_GSGameMode): Blender placeholders in
  `Casino.blend`: `SM_BookieBooth` (a violet kiosk with a counter, an awning, a glowing sign and an odds board; 104
  triangles) and `SM_BookieFigure` (a stocky figure in a brown jacket, green tie and flat cap, leaning on the counter; 196
  triangles; static, a box blocks pawns, nothing can hurt him), a violet neon column (`SM_SlotBeacon` with
  `MI_Bookie_Neon`) with a turning club (`SM_BookieClub`, 96 triangles) and a violet light. New materials
  `MI_Bookie_Wall`, `_Jacket`, `_Cap`, `_Tie`, `_Neon`.
- **The offers** (`RollOffers`, on the run stream): three bets at once, easy / medium / hard, each with a different challenge
  (of those offered this round: Headhunter from round 5) and the item it wins, picked by `UGSItemPool::PickPrize` at Rare /
  Epic / Legendary (while the player has no item: Dash or Extra Jump). Rolled the first time his screen opens, kept until a
  bet is taken, rolled again when that bet is over. Stakes $150 / $400 / $1,000, +20% per bet taken at that bookie.
- **The screen** (`UGSBookieWidget`, `UI/`, built in C++): "[E] Talk to the bookie" within 2.5 m opens it and pauses the
  game: the bookie, run cash and the three offers side by side (the bet and stake, the item's icon, name and rarity, the
  challenge). 1 / 2 / 3 (gamepad D-pad left / down / right) takes one: paid, the screen closes and the game unpauses. While
  a bet runs he says so and offers nothing. E or Esc leaves.
- **A bet** (`UGSBookieBetComponent` on the PlayerState): one at a time in the whole run (`IsAnyBookieBetRunning`). It ticks in
  game time (it stops while the game is paused) and hears the bettor's kills (`HandleKill`), hits that reach Armor and
  Health (`HandleDamageApplied`) and gun shots (GA_Fire, `NotifyGunFired`). Met: the offer's item at once (`GrantItem`,
  source "Bookie"); broken or out of time: lost, the stake gone; death loses it; a new run drops it. The HUD shows a tracker
  at the top right (the challenge, progress and a bar, the time left and the prize) and a pop-up when it ends ("BET WON!
  RARE EXTRA JUMP" / "BET LOST -$180 (time ran out)", 3 s).
- **The challenges** (`Casino/GSBookieChallenge.h`): a data row each in `DA_BookieSettings` (name, text, numbers per bet,
  MinRound, a class) and a small `UGSBookieChallenge` subclass each (`ComputeTarget`, `OnKill`, `OnDamageTaken`,
  `OnGunFired`, `OnTick`, `WinsWhenTimeRunsOut`): Body count, Untouchable, Headhunter, Speed, Hands off, with the prompt's
  numbers (`docs/reference/tuning.md`).
- **Run stats and summary:** bets taken, won and cash staked (`RecordBookieBet` / `RecordBookieResult`, `gs.Run.Stats`);
  WBP_RunSummary has a **Bookie** row (`BookieValue`) after Blackjack.
- **Debug:** `gs.Bookie.Show`, `gs.Bookie.Take <easy|medium|hard>`, `gs.Bookie.Finish <win|lose>`.
- **Test** `Casino.Bookie` (five checks, see `docs/reference/tests.md`). Measured: two bookies on Clubs spots beside a
  machine's, the same for seed 8601 twice; offers Rare Extra Jump (Body count 10), Epic Extra Jump (Untouchable 30 s),
  Legendary Dash (Speed 18 s), the same when reopened; the easy bet −$150, its price $180 at that bookie only, a second
  bet refused at both; Untouchable won after 20 s with the Rare Dash shown (grants 0 → 1); Hands off lost on one shot, the
  stake kept; the timer stood at 30.000 s through 0.51 s of pause, then ran (29.8 s).
- **Tests run:** the Casino tests (2) and the Items tests (4), while working and once before the commit: all pass. No test
  changed.
- **PIE check** (the Strip, seed 342091634, god mode, round held, $5,000): bookies at (−12700, 13600) and (−14500, 8500) on
  11 free Clubs spots. At Bookie 2 the prompt showed; E opened his screen (paused): Hands off for a Rare Extra Jump, Body
  count 20 for an Epic Extra Jump, Speed 18 s for a Legendary Dash. The easy bet ($150) closed the screen and unpaused;
  the HUD tracker showed "0 / 8 kills, 28.3 s left, prize: RARE EXTRA JUMP"; `gs.Spawn Bouncer 12` and `gs.KillAll` (kills
  without the gun) won it at the 8th kill with 19.5 s left (the Rare Extra Jump given, three new offers). Then the new easy
  bet (Speed 8 s, $180) with the player standing still lost exactly 30 s later ("time ran out", the stake gone, the "BET
  LOST" pop-up shown, new offers). The same seed again gave the same bookies and offers. The offer cards were first hard to
  read (rarity colours on a light card) and were darkened. Screenshots: `Saved/Screenshots/Prompt86/BookieScreen.png` and
  `BookieBetHUD.png`.
- **Decided here, to confirm:**
  - The offers roll the first time a bookie's screen opens (with the player who opens it), not at the run's start; each
    item is picked then and the win gives exactly it. Before any item is owned all three offers show Dash or Extra Jump
    (two can show the same).
  - Body count and Hands off count any enemy kill credited to the player (light guards and specials, the automatic weapons
    and Powder Keg included); "the current round" is the newest round, so its count changes with it until the bet is taken,
    then it is fixed. Headhunter counts full enemy characters. Hands off loses on any shot of the hand gun (the pistol or the
    rifle), not on the automatic weapons.
  - Untouchable counts every hit that reaches Armor and Health (Second Wind's saving hit too); it is won when its time runs
    out. A bet's time runs whenever the game isn't paused; a level-up pick or another casino screen stops it.
  - A won bet whose item reached its limit since the offer pays the stake × 2 in run cash.
  - The tracker sits at the top right under the cash; the pop-up in the upper middle for 3 s (real time). The prompt says
    "[E]" on a gamepad too.
