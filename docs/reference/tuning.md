# Tuning values (current)

Kept current: a prompt that changes a tuned value updates it here. (Moved from docs/PROGRESS.md in Prompt 67c.)


- **Camera** (Prompt 61b; `DA_PlayerMovementSettings`): presets 0–3 = arm 350 / 525 / 700 / 875, pivot +0 / +50 /
  +100 / +150 cm, shoulder offset (0, 60, 60), FOV 90; aiming 180 / 65 / +0 in preset 0, 300 / 80 at half the pivot
  height in 1–3; default preset 3 (since Prompt 61e; was 2); blend speed 12; camera lag 15. Soft collision probe 30 cm, pull in 18, out 4. Spread
  cone apex at most 350 cm (hip) / 180 cm (aiming) behind the player. Tilt-shift: bands to 0.25 and from 0.78 (or below
  the player's feet + 0.03), 1.2% of the screen height of blur at strength 1; off (0) by default.
- **Player**: walk 900 cm/s, accel 6000, jump 800, air jump 800 (~1.87 m each), gravity ×1.75, coyote 0.12 s. Slide: +600 boost, max 1600, end 600, 0.8 s, 1 s cooldown; since Prompt 71 a hop out of a slide ×1.1 up to a chain cap of 1,800, a slide on a hop's landing (held or pressed 0.15 s before) holds its speed 0.25 s, ramps over 5° add 1,700 × sin(slope) cm/s a second up to 2,250 (caps × the Move Speed ratio). Dash: 600 cm in 0.15 s, exit 900 cm/s (since Prompt 84 the larger of that and the speed it began with, never past the ramp cap of 2,250 × the ratio; in the air during a slide-hop it keeps the hop: no air braking, a held slide chains on), 0.25 s
  i-frames, 0 charges to start since Prompt 61d (the dash is earned: +1 / +2 / +3 per Common / Epic / Legendary Dash
  Charge pick), 3 s recharge each, one after another. Since Prompt 44b the slide's boost,
  max and end speed and the dash's distance and exit speed are × the speed ratio (MoveSpeed / 900, at least 1, taken
  when the slide or dash starts): at Move Speed ×2 the slide caps at 3,200 and ends at 1,200 cm/s, the dash covers
  12 m in the same 0.15 s and exits at 1,800 cm/s.
- **Weapons** (damage / RPM / mag / reload). Since Prompt 66b a run starts with the pistol only (slot 2 empty;
  `StartingWeapons` on `BP_GSCharacter`); `gs.GiveWeapon Rifle` fills slot 2.
  - Rifle: 20 / 600 auto / 30 / 1.8 s, spread hip 2° and ADS 0.5°. Held fire is exactly 600 rounds a minute
    (0.100 s apart, Prompt 31b), at any frame rate.
  - Pistol: 45 / 300 semi / 12 / 1.2 s.
  - PatrolCarbine (enemy): 7 / 360 / 4-shot bursts, 3.5° spread, 60 m.
- **Enemies** (`Enemies/DA_Enemy_*`):

  | Enemy | HP | Speed | Combat | SpawnCost | MinRound | Cash |
  |---|---|---|---|---|---|---|
  | BeatCop (full; since Prompt 61h in no round, `gs.Spawn DA_Enemy_BeatCop`) | 60 | 520 (±15%) | 12 dmg melee, 0.55 s wind-up, range 170 | 1 | 1 | $10 |
  | PatrolOfficer (drawn at 110% with a 110% capsule since Prompt 61h) | 45 | 430 (±12%) | range 15–25 m, backs off < 8 m, 0.4 s aim (body glow only, no laser since Prompt 59b), 4-shot bursts | 2 | 2 | $15 |
  | Rusher (Prompt 61; full; since 61h in no round, `gs.Spawn DA_Enemy_Rusher`) | 30 | 780 (±10%) | 5 dmg melee, 0.25 s wind-up (glow), 0.4 s recovery, range 170; packs of 4–6 | 0.5 each | 4 | $5, 5 XP |
  | Shield (Prompt 62; drawn at 125% with a 125% capsule) | 60, shield 150 (both x the round's health multiplier) | 312 (±10%; the full Beat Cop's 520 x its own factor once the shield breaks) | 15 dmg bash, 0.6 s wind-up (glow), 0.8 s recovery, range 170; the shield stops the guns, Floating Gun, Razor Cards, Lucky Coin and Tomahawk inside its front 120°, turns 120°/s; after the break the Beat Cop's melee | 2 | 6 | $20, 20 XP |
  | Heavy (Prompt 63; drawn at 160% with a 160% capsule) | 480 | 260 (±10%) | ground slam: stops within 4 m, a 3 m red circle 2 m in front toward the player, 1.0 s wind-up (glow + circle filling), 30 dmg to a player inside it when it lands (players only), 1.2 s recovery; at most 3 alive; always drops a health orb | 6 | 10 | $40, 40 XP |
  | Grenadier (Prompt 64; drawn at 115% with a 115% capsule) | 45 | 430 (±12%) | ranged AI at 12–20 m, backs off < 8 m, no clear line needed; every 4 s at most, within 22 m, a grenade lobbed at the player's spot (1.0 s flight), a 3 m red circle filling for 1.5 s, then 25 dmg to a player inside with no cover between (players only), 0.6 s recovery | 2 | 8 | $15, 15 XP |
  | Drone (Prompt 66; flies; drawn at 150%, a 45 cm ball capsule) | 20 | 650 (±10%) | flies 3 m over the ground, holds 10–15 m from the player and drifts round at 150 cm/s; with a clear line a 0.7 s beep (red light flashing), then 3 shots 0.2 s apart (5 each, the Patrol Officer's bolt, 3.5° spread), then 2.5 s; shot down it explodes: 20 to every enemy and light cop within 2.5 m (the player's kills); at most 4 alive | 1.5 | 14 | $10, 10 XP |
  | Sniper (Prompt 65; drawn at 115% with a 115% capsule) | 40 | 400 (±10%) | spawns 30–45 m out and holds a spot 30–45 m away with a clear line (a new spot after 3 s without one), backs off inside 15 m; laser follows 1.5 s, locks 0.4 s (bright, flashing, sound, body glow), then one shot along the locked line at 20,000 cm/s, 40 dmg, 80 m (passes enemies and light cops); 3 s before the next aim; at most 2 alive | 3 | 12 | $20, 20 XP |

  XP: BeatCop 10, PatrolOfficer 15, Rusher 5. MaxAliveOfType 0 (no limit) for all three. MaxWaveShare (Prompt 61c): Rusher
  0.3 (at most 30% of a generated wave), the others 0 (no limit). Corpses stay 5 s (at most 20 at
  once since Prompt 60).
- **Crowd** (DA_CrowdSettings; the light cops, since Prompt 61h the Beat Cops and Rushers of every round):
  - grid cells 100 cm, cop radius 35 cm, obstacle band 30–170 cm above the ground; since 61h built 8 rows a frame from
    the start of the run (about 2 s of the round 1 countdown);
  - flow field rebuilt on a player cell change (at most every 0.1 s) and every 0.5 s; since Prompt 67b only within
    `FlowFieldRadius` 110 m of the player (0.4–0.75 ms a rebuild on the Strip); a cop on a cell it doesn't reach is moved;
  - heights (Prompt 67b): one walkable height per cell, traced from `MaxSurfaceHeight` 13 m; cells connect within
    `MaxStepHeight` 80 cm; surfaces up to `MaxSlopeAngle` 40°; touch, stopping and the attack loop only within
    `SameLevelHeight` 2.2 m of the player's feet; piles merge within 2.2 m up or down;
  - the swarm (Prompt 67b): straight at the aim point within `DirectLineRange` 60 m when the grid line is clear (checked
    every `DirectLineCheckInterval` 0.2 s), the aim point up to `FlankSpread` 9 m beside the player (a fixed share per
    cop, fading over `FlankFadeDistance` 15 m), the field direction a blend of the lower neighbours (within 45° of the
    best), `SidestepStrength` 0.8 round the cop ahead;
  - turning 3,000 cm/s² and 720°/s; cops kept 70 cm apart, 70 cm from the player, and stop inside 90 cm;
  - `gs.Crowd.Test` ring 20–60 m, at most 10,000 cops;
  - one touch hit for the whole crowd at most every 0.5 s within 100 cm, the nearest touching cop's damage (GE_Damage);
  - a dead cop tips over in 0.35 s and is gone at 1.0 s;
  - piles merge within 2 m, at most 300 cash and 300 XP piles, drawn at the cube root of the value up to ×3; at the cap a
    drop goes to the nearest pile of its own round (a round with none starts one);
  - at most 60 crowd damage numbers; a 2% health orb chance, and one Leech heal per 10 crowd kills;
  - **types** (Prompt 61h; `Types`, health and touch × the round's DA_DifficultyCurve multipliers at spawn):

    | Type | Health | Speed | Touch | Pay | Drawn at | Hit radius | From round | Share of a round |
    |---|---|---|---|---|---|---|---|---|
    | Beat Cop | 30 | 520 ±15% | 12 | $1, 1 XP | 85% | 29 cm | 1 | the rest |
    | Rusher | 15 | 780 ±10% | 5 | $1, 1 XP | 80%, 85% wide | 24 cm | 4 | 20–30% (round stream) |

    Run loop frames 0–53 (played at speed / 600), attack loop 54–84 (play rate 1) within 1.5 m of the player and under
    150 cm/s (back to the run loop past 1.95 m or 250 cm/s);
  - **cops per round** (`CopsByRound`, straight lines between, flat after 30): 50 in round 1, 500 in 10, 1,500 in 20,
    3,000 in 30, x (1 + Raise the Stakes) for a round that starts after a pick (Prompt 76); the newest round's count caps the light cops alive (every round together), at most `MaxRoundCopsAlive` 3,000;
  - a round's cops arrive evenly over `RoundSpawnWindow` 20 s, 35–60 m out (`RoundSpawnRingMin/Max`) on cells the flow
    field reaches, off camera first, no markers; a cop more than 90 m (`LeftBehindDistance`) from the player is moved to
    a new spot by the same rule (checked every 0.5 s).
- **Rounds** (DA_RoundSettings, since Prompt 61h): a 3 s PreRound before round 1 only; the next round starts when the
  newest has `RollOverShare` 10% or fewer of its light cops left (since Prompt 64c; specials no longer count) or
  `RoundTimeLimit` 45 s after it started; a round clears when its last light cop is dead (since 64c); after every
  `BreatherEveryRounds` 10th round no roll-over: at 10% or 45 s a `BreatherDuration` 10 s breather (nothing spawns,
  leftovers keep chasing); the save at a clear waits up to `ClearSaveMaxWait` 3 s for its vacuum.
  GameOver (death) is untimed. (Before 61h: 3 left, a full clear before the breather and a 180 s safety guard.)
- **Run end:** run summary input lock 1 s, fade-in 0.4 s and fade-out 0.5 s (WBP_RunSummary class defaults); camera
  fade before the hub opens 0.5 s (`ReturnToHubFadeTime`, BP_GSGameMode).
- **Spawn ring** (DA_SpawnSettings): 12–25 m, 2 m spacing, 20 attempts, prefer off-screen. The user chose to keep
  12 m.
- **Town map** (L_Town_Graybox, Prompt 26b): 300 × 300 m, boundary 30000 × 30000 cm with a 75 m ceiling, NavMesh
  bounds Z −5 to 35 m, EnemySpawn fallback points 142 m out on the axes, landmarks 125 m out.
- **Wave table** (DT_Waves): unused since Prompt 61h (left in the project; nothing reads it).
- **Specials** (full enemies, DA_WaveSettings, since Prompt 61h): bought every round with a budget of the round's light
  cops ÷ `CrowdPerBudgetPoint` 25 (since Prompt 64b; was 50): round 10 budget 20, round 20 60, round 30 120. Pool:
  Patrol Officer (2, from round 2), Shield (2, round 6), Grenadier (2, round 8, at most 4), Heavy (6, round 10, at most 3).
  `MaxRangedShare` 0.5 of the specials (while a non-ranged type is unlocked); a round buys at most `MaxAliveOfType` of a
  type. MaxGeneratedEnemies 150 (never reached: at most 60 a round), `MaxAliveEnemies` 60 (was 100), MaxCorpses 20,
  telegraph 0.75 s (M_EnemyLaser). They arrive one at a time over the 20 s window like the crowd. Specials per round
  (seed 5801): 5 in round 5, 8 in 10, 24 in 20, 54 in 30 (by type: Prompt 64b).
  (Before 61h: a budget of 5 + 5 × round bought Beat Cops, Patrol Officers and Rusher packs; DT_Waves rounds 1–5.)
- **Difficulty curve** (DA_DifficultyCurve, linear, extrapolates past 30):

  | Round | 1 | 5 | 10 | 20 | 30 |
  |---|---|---|---|---|---|
  | Health ×| 1.0 | 1.4 | 2.0 | 3.5 | 5.0 |
  | Damage × | 1.0 | 1.15 | 1.35 | 1.8 | 2.3 |

  Measured time-to-kill: round 10 melee (120 HP) takes 6 rifle shots (0.50 s) or 3 pistol shots (0.40 s).
- **Cash** (DA_CashSettings):
  - Split: TargetPieceValue 4, 2–6 pieces, bills at $4+. A Beat Cop drops $4 + $3 + $3; a Patrol Officer drops
    $4 + $4 + $4 + $3.
  - Scatter 40–140 cm, toss 0.35 s / 80 cm high, rest 25 cm above the floor.
  - Lifetime 20 s, blink for the last 4 s.
  - Magnet 400 → 3000 cm/s (accel 3000), collected within 80 cm. Pool prewarm 48 (shared with XP orbs).
  - XP orbs: one per kill worth XPValue, same toss / magnet / vacuum, no lifetime (XPOrbLifetime 0), sphere ×0.32
    with M_XPOrb, pulse ±15% at 1.5 Hz.
  - Health orbs: 20% chance per player kill (run stream), heal 15 (never over MaxHealth), same toss / magnet /
    vacuum, ignored at full health (except by the vacuum), no lifetime, sphere ×0.42 with M_HealthOrb, pulse ±12%
    at 1 Hz. On average one in five kills drops one: a round 5 wave (13 enemies) drops about 2.6 orbs, ~39 health.
- **XP** (DA_XPCurve, since Prompt 72; no level cap): `BaseXP` 10 for level 2, then `XPIncreasePerLevel` +5 more for
  every level after that (XP from the previous level = 10 + 5 × (level − 2)):

  | Level | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 25 | 50 | 100 |
  |---|---|---|---|---|---|---|---|---|---|---|---|---|
  | XP from the previous level | 10 | 15 | 20 | 25 | 30 | 35 | 40 | 45 | 50 | 125 | 250 | 505 |
  | Total from level 1 | 10 | 25 | 45 | 70 | 100 | 135 | 175 | 220 | 270 | 1,620 | 6,370 | 25,245 |

  - Prompt 45 to 71 the curve was 100 for level 2, then +30 per level (1,980 for level 10, 40,180 for level 50); before
    that +25% per level with a cap of 50.
  - XP per enemy (orb value, flat): a light guard 1, the full Bouncer 10, the Armed Guard 15, Runner 5 (see the enemy
    table for the specials). Each level-up: +2 MaxHealth and a heal of 10% of MaxHealth (`DA_LevelRewards`
    `LevelUpHealFraction` 0.1), one card offer.
  - **Levels at the end of rounds 1–3** (PIE, the Strip, `gs.KillAll` every 2 s, every pickup collected, Prompt 72): level
    4 after round 1 (50 XP), 8 after round 2 (130 XP), 12 after round 3 (195 XP). Enemies aren't retuned to this pace yet
    (the rebalance).
- **Kill combo** (DA_ComboSettings): 2.5 s window, restarted by every kill. Cash x1 from 1 kill, x1.25 from 3,
  x1.5 from 6 and x2 from 10. Damage ends it; XP isn't multiplied.
  - Beat Cop drops: $10 / $13 / $15 / $20.
  - Patrol Officer drops: $15 / $19 / $23 / $30.
- **Round-clear bonus** (DA_RoundClearSettings, the same every round): base $20, + $15 for no damage taken, + $15
  for a fast clear, so up to $50 a round.
  - The fast-clear limit is 8 s + 1.5 s per wave enemy: round 1 (4) 14 s, round 5 (13) 27.5 s, round 15 (~29)
    ~52 s.
  - Round 1 pays $40 of drops (more with the combo), so a perfect clear more than doubles it there. The bonus
    matters less as waves grow.
- **Upgrades** (per stack, additive on the base value): Reload Speed +10%, Damage +10%, Move Speed +8%, Fire Rate
  +8%, Magnet +15% pickup radius, Bigger Mags +15% magazine size (rounded up) (Common); Extra Jump +1 air jump, Dash
  Charge +1 dash charge, Leech +1 health per kill, Loaded Dice +5% crit chance, Floating Shield +1 shield (Rare);
  Piercing Rounds +1 enemy
  pierced, Powder Keg +3% chance that a kill explodes, Floating Gun +1 level (1: a gun, 2: a second gun, 3+: +10%
  gun damage and fire rate) (Epic); Second Wind +1 (Legendary, used up when it saves the
  player). Nothing is capped since Prompt 44: Loaded Dice past 100% (20 Common picks) gives triple hits, Powder Keg past
  100% (34 Common picks = 102%) double-size blasts.
  - Since Prompt 74 (Common picks; the rarity multiplies them): XP Gain +7%, Max Health +15 (healed at once), Regen +0.3 a
    second, Armor 5% less damage taken (picks multiply: 2 picks 9.75%, 20 picks 64.15%), Luck +5% (weights above Common and
    nothing else since Prompt 78), Sticky Fingers +10% cash from kills. Reload Speed and Bigger Mags are out of
    the pool. Move Speed, Magnet and XP Gain: 2% less likely per pick (x 0.98 each), at least a fifth of the start.
  - Since Prompt 75: Fire Rate divides every automatic weapon's time between attacks and Barbed Wire's between hits;
    Projectile Count +10% (one extra per attack; past 100% one certain and the rest a chance; the gun's extras 3 deg apart,
    `DA_CombatSettings.ExtraBulletSpread`); Size +8% (blasts, ring, patch, and the hit width of cards, coins, tomahawks).
  - Since Prompt 76: Raise the Stakes +10% guards in every round that starts after the pick (the specials budget follows); no cap.
- **Items** (Prompt 78; DA_ItemPool, 12 items since Prompt 83; the item data are `DA_Upgrade_*` assets with Category Item): one grant at a
  rarity gives the Common value x1 / x1.5 / x2 / x3 (the cards' DA_UpgradePool multipliers), whole units +1 / +1 / +2 / +3;
  Legendary-only items only as Legendary. Dash +1 dash charge (movement item, limit 12; the first gives the dash), Extra
  Jump +1 air jump (movement item, limit 12), Floating Shield +1, Piercing Rounds +1, Leech +1 health per kill, Powder Keg
  +3% (no limit), Second Wind +1 (Legendary only), Spiked Jacket 15 damage x the player's Damage to an enemy whose hit
  reaches the player (no limit). Their effects and numbers are the abilities' (above) and unchanged. None is on a card.
  - **Wall Kick** (Prompt 80; `DA_Upgrade_WallKick`, `GE_Upgrade_WallKick`, attribute `WallKicks`): +1 wall kick per jump
    (whole units +1 / +1 / +2 / +3), limit 5, a movement item (not one of the slot machines' first items). The kick
    (`DA_PlayerMovementSettings`, Wall Kick): a wall within `WallKickReach` 60 cm of the capsule's side, steeper than
    `WallKickMinSteepness` 70°; away from it at `WallKickAwaySpeedScale` 1 × the running speed (MaxWalkSpeed, 900 at the
    start), the speed along the wall kept; up at `WallKickZVelocity` 0 = the normal jump's JumpZVelocity (800); no air
    braking for `WallKickCarryTime` 0.4 s after a kick (landing ends it); at least `WallKickCooldown` 0.2 s between kicks.
    Puff and sound: BP_GSCharacter's `WallKickEffect` / `WallKickSound`, unset = the air jump's.
  - **Wall Run** (Prompt 81; `DA_Upgrade_WallRun`, `GE_Upgrade_WallRun`, attribute `WallRunTime`): +0.5 s per Common
    grant (× the rarity multiplier; not whole units), no limit, a movement item; a run lasts `WallRunBaseTime` 1 s +
    WallRunTime (one Common grant: 1.5 s, two: 2.0 s; an Epic first grant: 2.0 s). The run (`DA_PlayerMovementSettings`,
    Wall Run): starts in the air with a wall steeper than `WallRunMinSteepness` 80° within `WallRunReach` 60 cm of the
    capsule's side, at least `WallRunMinWallHeight` 3 m of wall around the character's height (1.5 m below and above
    its centre), an air speed of at least `WallRunStartSpeedScale` 0.9 × the running speed (since Prompt 81e the whole
    speed, moving along the wall at most `WallRunMaxApproachAngle` 70° into it) and the move input within
    `WallRunMaxInputAngle` 70° (50 before Prompt 81e) of the run direction toward the wall, `WallRunLeaveAngle` 30° away
    from it; runs at that whole speed turned along the wall and keeps it and the height; ends at the time, the wall's
    end, the speed along it below `WallRunEndSpeedScale` 0.6 × running, the input let go (or turned back past 80°), the input away from the wall (since Prompt 81c: over `WallRunLeaveAngle` 30° off the run direction, toward the wall's normal; a sidestep away at `WallRunLeaveSpeedScale` 0.5 × running, no lift, the speed along the wall kept; a run doesn't start with the input already that far away),
    a dash or the ground. A jump pushes off: away at `WallRunPushAwaySpeedScale` 1 × running, up at
    `WallRunPushZVelocity` 0 = the jump's (800), the speed along the wall kept. Tilt `WallRunLeanAngle` 20° about the capsule's centre
    (feet toward the wall, head away; since Prompt 81b) at `WallRunLeanSpeed` 120°/s. Since Prompt 81d: one run per Wall Run grant per jump (attribute `WallRuns`), on any wall, the same one included, refilled on landing; a run on the wall just left (a run's end or a kick off it) waits `WallRunReattachDelay` 0.3 s (another wall: none).
  - **Momentum** (Prompt 82; `DA_Upgrade_Momentum`, `GE_Upgrade_Momentum`, attribute `Momentum`): +2% damage per 1 m/s
    the player moves (flat) faster than their current MoveSpeed (`BaseValue` 0.02, `DisplayScale` 100; × the rarity
    multiplier; grants add up), no limit, a movement item (not one of the slot machines' first items). On every source of
    the player's damage, × the Damage stat, read at each hit; running gives nothing (the bonus comes from slides, hops,
    ramps, the dash, wall runs). The HUD item icon is lit (frame `LitFrameColor` (1, 0.95, 0.45), icon tint `LitIconTint`
    (1.8, 1.7, 1.2), on WBP_UpgradeIcon's class defaults) while the bonus is above zero.
  - **Trample** (Prompt 83; `DA_Upgrade_Trample`, `GE_Upgrade_Trample`, attribute `Trample`): Legendary only (the slot
    machines give it only on a Legendary result: a Legendary-only item 1 time in 4, shared with Second Wind), +30 damage per
    grant, no limit, a movement item. At `DA_CrowdSettings.TrampleSpeedScale` 1.5 × running speed (the current MoveSpeed)
    or more, every light guard whose centre is within `TrampleRadius` 100 cm (flat, on the player's level) takes Trample ×
    Damage (no crit; Momentum applies where the hit lands) and is knocked down for `KnockDownTime` 1 s (no move, no touch),
    then can't be trampled for `TrampleImmuneTime` 1 s from the trample; a special within the same gap from its capsule's
    edge takes it too, once per 1 s, never knocked down. The look: `KnockTipAngle` 80° away from the player in
    `KnockFallTime` 0.15 s, standing up in the last `KnockRiseTime` 0.3 s, the run pose frozen meanwhile.
- **Slot machines** (Prompt 79; `DA_SlotMachineSettings` on BP_GSGameMode as `SlotMachineSettings`; `MachineClass`
  BP_GSSlotMachine): `MachineCount` 5 per run on the run map's event spots (one per suit quarter first), `MinSpacing` 80 m
  where the spots allow; use within `UseRadius` 2.5 m and `UseHeight` 2 m. Bets (`Bets`, low / mid / high): `StartPrice`
  $150 / $400 / $1,000; `CashChance` 18% each; `NothingChance` 2% / 1% / 0.25%; an item the rest (80% / 81% / 81.75%);
  rarity weights Common / Rare / Epic / Legendary 70 / 22 / 7 / 1, 35 / 40 / 20 / 5, 0 / 0 / 80 / 20 (Luck multiplies
  Rare, Epic and Legendary by 1 + Luck). `PriceRaisePerSpin` 20% per spin of that bet on that machine (rounded to whole
  dollars, at most $1,000,000,000). Cash win: the bet × `CashWinMin` 1.25 to `CashWinMax` 2.5; `JackpotChance` 5% of cash
  wins pay × `JackpotMultiplier` 5. Since Prompt 85 the item pick's rules are on `DA_ItemPool` (`UGSItemPool::PickPrize`,
  shared by every gambling game): `LegendaryOnlyChance` 25% of Legendary items are a Legendary-only item (Second Wind, Trample).
  `bFirstItemIsMovement` on (the run's first item from any game is one of `FirstItemChoices`, since Prompt 80 Dash and Extra
  Jump, even odds). `SpinDuration` 1.5 s (real time).
  The machine (`BP_GSSlotMachine`): the beacon 16 m tall, scaled 2.5 × 2.5 wide (about 50 cm); the coin ×1.5 at 19 m,
  turning 90°/s (`CoinTurnSpeed`); a green point light 8,000 with a 9 m radius, no shadows.
- **Blackjack tables** (Prompt 85; `DA_BlackjackSettings` on BP_GSGameMode as `BlackjackSettings`; `TableClass`
  BP_GSBlackjackTable): `TableCount` 3 per run on event spots of `Quarter` Diamonds that no slot machine uses, `MinSpacing`
  40 m where the spots allow; use within `UseRadius` 2.5 m and `UseHeight` 2 m. Stakes (`Stakes`, low / mid / high):
  `StartPrice` $150 / $400 / $1,000, `SlotBetForRarity` 0 / 1 / 2; `PriceRaisePerDeal` 20% per deal of that stake at that
  table (a split or a double pays the deal's price again, no raise). `DealerStandsOn` 17 (soft 17 included). A won hand:
  `WinItems` 1 item, a doubled one `DoubledWinItems` 2, each rolled on its own: the slot bet's rarity weights (with Luck)
  raised `RarityStepsUp` 1 step (low Rare 70 / Epic 22 / Legendary 8, mid 35 / 40 / 25, high Legendary 100); a natural
  the item and the stake × `NaturalCashMultiplier` 2 back; a push the stake back; a prize with no item to give pays the
  deal's price × `NoItemCashMultiplier` 2. The table (`BP_GSBlackjackTable`): SM_BlackjackTable 1.3 × 2.44 × 1 m (277
  triangles), SM_BlackjackDealer 1.81 m (240), a box blocks pawns; the column SM_SlotBeacon with MI_Blackjack_Neon
  (ice white, EmissiveStrength 12) 1.35 m behind, 16 m tall, scaled 2.5 × 2.5; SM_BlackjackDiamond (30 triangles) ×1.5 at
  17.6 m, turning 60°/s (`DiamondTurnSpeed`); an ice-white point light 8,000 with a 9 m radius, no shadows.
- **Bookies** (Prompt 86; `DA_BookieSettings` on BP_GSGameMode as `BookieSettings`; `BookieClass` BP_GSBookie):
  `BookieCount` 2 per run on event spots of `Quarter` Clubs that no slot machine or blackjack table uses, `MinSpacing` 40 m
  where the spots allow; use within `UseRadius` 2.5 m and `UseHeight` 2 m. Bets (`Tiers`, easy / medium / hard):
  `StartPrice` $150 / $400 / $1,000, the item `Rarity` Rare / Epic / Legendary; `PriceRaisePerBet` 20% per bet taken at that
  bookie; a won bet whose item is at its limit by then pays the stake × `NoItemCashMultiplier` 2; `ResultPopupTime` 3 s
  (real time). Challenges (`Challenges`; `Numbers` easy / medium / hard: Amount, MinCount, TimeLimit):
  - Body count (`UGSBookieChallenge_BodyCount`): kill 5% / 10% / 15% of the current round's crowd count, at least
    10 / 20 / 30, in 30 s (any enemy kill counts).
  - Untouchable (`_Untouchable`): no damage for 20 / 30 / 45 s (a hit a Floating Shield or the dash's i-frames stop doesn't count).
  - Headhunter (`_Headhunter`): kill 1 / 2 / 3 specials in 30 s; `MinRound` 5.
  - Speed (`_Speed`): 8 / 12 / 18 s above `Param` 1.5 × running speed (the current MoveSpeed) within 30 s.
  - Hands off (`_HandsOff`): kill 4% / 8% / 12% of the crowd count, at least 8 / 16 / 24, in 30 s; a gun shot loses it.
  The bookie (`BP_GSBookie`): SM_BookieBooth 1.7 × 1.7 × 2.85 m (104 triangles), SM_BookieFigure 1.79 m (196) 15 cm
  behind the origin, a box blocks pawns; the column SM_SlotBeacon with MI_Bookie_Neon (violet, EmissiveStrength 20) 95 cm
  behind, 16 m tall, scaled 2.5 × 2.5; SM_BookieClub (96 triangles) ×1.5 at 17.3 m, turning 60°/s (`ClubTurnSpeed`); a
  violet point light 8,000 with a 9 m radius, no shadows.
- **The poker hand** (Prompt 87; `DA_PokerSettings` on BP_GSGameMode as `PokerSettings`; `CardClass` BP_GSPokerCard,
  `HandInClass` BP_GSPokerHandIn): `CardsPerQuarter` 2 cards in each suit quarter (8 a deal) from one shuffled 52-card deck,
  on event spots no other event uses, `CardMinSpacing` 40 m within a quarter where the spots allow; `HandSize` 5;
  `HandInCount` 2 hand-in places in `HandInQuarter` Hearts, `HandInMinSpacing` 40 m; use within `UseRadius` 2.5 m and
  `UseHeight` 2 m. `Prizes`: high card one Common; one pair one Rare; two pair or three of a kind one Epic; a straight or a
  flush one Legendary; a full house, four of a kind or a straight flush two Legendaries (items by the shared pick);
  `NoItemCash` $300 for a prize item that can't be given. The card (`BP_GSPokerCard`): SM_PokerCard 42 × 60 × 2.4 cm (108
  triangles), its centre 80 cm up, turning 30°/s (`SpinSpeed`); on each face the rank as text (22 cm, red 200,10,10 /
  black 15,15,18) and the suit (`SM_PokerPip*`, 12–120 triangles, ×1.2, `MI_Poker_PipRed` / `_PipBlack`); a 20 cm × 6 m
  neon column (SM_SlotBeacon with MI_Poker_Neon, scaled 1 × 1 × 0.375) from 1.5 m; a warm point light 3,000 with a 5 m
  radius. The hand-in place (`BP_GSPokerHandIn`): SM_PokerTable (1.24 m round, 0.93 m tall, 172 triangles) and
  SM_BlackjackDealer 75 cm behind, a box blocks pawns; the column SM_SlotBeacon with MI_Poker_HandInNeon (orange,
  EmissiveStrength 20) 1.25 m behind, 16 m tall; the heart SM_PokerPipHearts ×10 at 16.9 m, turning 60°/s; an orange
  point light 8,000 with a 9 m radius.
- **The roulette plaza** (Prompt 88; `DA_RouletteSettings` on BP_GSGameMode as `RouletteSettings`; `WheelClass`
  BP_GSRouletteWheel, placed on the map's `WheelMesh` SM_RouletteWheel):
  - Pockets: `PocketNumbers`, the European order (0, 32, 15, 19, …, 26); `RedNumbers`, the standard 18; the ring
    `PocketInnerRadius` 8 m to `PocketOuterRadius` 19.5 m; the first pocket at `FirstPocketYaw` 0°, each next one at
    360/37° × `PocketDirection` −1. The player counts with their feet at most `MaxPocketHeight` 3 m above the wheel.
  - Use: within `UseRadius` 2.5 m and `UseHeight` 2.5 m of the centre.
  - Price: `StartPrice` $1,000, +`PriceRaisePerSpin` 20% a spin (rounded).
  - The spin: `SpinDuration` 10 s of game time, `SpinLaps` 4 whole laps plus the way to the winner, the light's position
    1 − (1 − t)^`SlowdownPower` 3; the winner flashes for `FlashDuration` 4 s at `FlashRate` 4 a second.
  - Prizes: on the winner `JackpotItems` 5 of `JackpotRarity` Legendary; on its colour `ColorWinItems` 3, each rolled at
    DA_SlotMachineSettings' bet `ColorWinSlotBet` 2 (High: Epic 80 / Legendary 20, Luck included), at least
    `ColorWinMinRarity` Epic; an item that can't be given pays the price × `NoItemStakeMultiplier` 1. The pop-up shows
    for `ResultPopupTime` 6 s.
  - The actor (`BP_GSRouletteWheel`):
    - SM_RoulettePost: 0.63 m wide, 1.2 m tall, 126 triangles; `MI_Roulette_Post`, MI_Strip_Gold and
      `MI_Roulette_Button` (red, EmissiveStrength 12). It stands 54 cm up on the hub, in a box (64 × 64 × 110 cm) that
      blocks pawns.
    - The column: SM_SlotBeacon with MI_Roulette_Neon (red, EmissiveStrength 20), scaled 1.5 × 1.5 × 1, from the
      post's top, 14 cm behind its centre, 16 m tall.
    - SM_RouletteBall: 0.5 m, 80 triangles, MI_Roulette_Ball (ivory, EmissiveStrength 2). It circles 1.1 m out at the
      column's top, 120°/s (`BallTurnSpeed`).
    - A red point light: 8,000 with a 9 m radius.
    - The pocket light: SM_RoulettePocketLight, a 35 cm frame round one pocket (20 triangles, MI_Roulette_PocketLight,
      EmissiveStrength 30), 5 cm up, plus a warm point light (`PocketLightIntensity` 200,000, a 15 m radius) 13.75 m out
      and 3.5 m up.
- **Second Wind** (DA_CombatSettings): back at `SecondWindHealthFraction` 30% of MaxHealth (rounded to whole points),
  `SecondWindInvulnerableTime` 2 s. HUD (WBP_HUD, HUD|Second Wind): full-screen flash (1, 0.85, 0.4) from 0.85 alpha
  over 0.7 s, `SecondWindSound` = `/Engine/VREditor/Sounds/UI/Teleport_Committed` (editor content), banner color
  (1, 0.7, 0.15) for the round banner's 1.8 s.
- **Floating Gun** (DA_FloatingGunSettings): 8 damage per hit × the player's Damage (crits ×2 with Loaded Dice),
  1.5 shots a second (0.667 s apart, exact schedule), range 20 m with a clear line, projectile 60 m/s with a 0.75 s
  lifetime (45 m) and an 8 cm sweep, pool prewarm 16. Rest point (−15, 45, 115) cm from the capsule center in the
  camera's yaw frame (19 cm above the head top); follow 14, turn 12; off the crosshair: radius 10% of the screen
  height, slide 600 cm/s, at most 150 cm. Look: engine cube (0.4, 0.1, 0.12) with M_FloatingGun, engine sphere ×0.12
  with M_FloatingGunProjectile, `VR_click1_Cue` (editor content), RadialBurst ×0.25 on impact. About 12 damage a
  second at Damage 1, so a round-1 Beat Cop (60 HP) takes 8 hits, about 5 s.
  - Levels: 1 gun at level 1, 2 from level 2 (mirrored over the left shoulder; never more). From level 3,
    `DamageBonusPerLevel` and `FireRateBonusPerLevel` +10% each per level, added up: level 5 = 10.4 per hit at 1.95
    shots/s, 20.3 DPS per gun, 40.6 for both. The rifle does 200 while firing, 125 with reloads.
- **Critical hits** (DA_CombatSettings): CritMultiplier 2.0, TripleCritMultiplier 3.0 (crit chance past 100%: the rest is
  the triple-hit chance). Damage numbers: normal 20 white, crit 28 gold "N!", triple 36 orange-red "N!!".
- **Powder Keg** (DA_CombatSettings): `ChancePerStack` 3% that a player kill explodes (10 stacks 30%, 34 stacks 102%; past 100% the rest is the chance of a double-size blast: 6 m, the same damage),
  rolled per kill on the run stream. The blast is always 30 damage × the player's Damage in 3 m, at any stack count;
  chain kills roll again and explode 0.1 s later; no line of sight; never hurts the player; no crits. Since Prompt 61g a chain
  stops after `MaxChainLinks` 3 blasts one after another (the kill that starts it, then at most 3 links), full enemies included.
- **Floating Shield** (DA_CombatSettings): `ShieldCooldown` 10 s per shield, each on its own world timer (pauses with
  the game). Visuals on BP_GSCharacter's `FloatingShields` component: engine cylinder at (0.45, 0.45, 0.06) with
  M_FloatingShield, orbit 85 cm, 40 cm above the capsule center (chest height), 120°/s; block flash ×1.8 over 0.15 s,
  return pop 0.35 s.
- **Upgrade offers** (DA_UpgradePool, 21 upgrades since Prompt 78: 14 Stat Boosts and 7 weapons; the seven abilities are
  items and the 0.8% Legendary ability chance is gone; placeholders): per card an upgrade by AppearanceWeight (all 1) and a rarity from its category's weights: Stat Boosts and
  Weapons 100 / 20 / 6 / 1, Abilities 100 / 10 / 3 / 0.5 (whole units: Rare → Common). 3 choices, 3 rerolls per run plus one at every 10th level (Prompt 73), 3 banishes per run.
  Pick values ×1 / ×1.5 / ×2 / ×3, whole units +1 / +2 / +3.
  - `simulate_upgrade_offers(10000, 1)` (Prompt 53, 21 upgrades): each weapon on 4.7–5.2% of cards (14.2–15.5% of offers); cards by category: Stat Boost 35.0%, Weapon 34.6% (in 74.2% of offers), Ability 29.7%, Legendary ability 0.77%. With three weapons owned (slots full): the three owned weapons on 5.9–6.2% of cards each, the other four on none; Weapon 18.2% of cards (48.1% of offers), Stat Boost 43.4%, Ability 37.6%. Earlier, Prompt 46 (16 upgrades): each of the 15 non-Legendary upgrades on 6.3–6.9% of cards
    (Razor Cards 6.6%), Second Wind on 0.77%. Cards by category: Stat Boost 46.3%, Ability 39.8%, Weapon 13.2% (in
    36.7% of offers; was 7.0% / 21.1% with one weapon), Legendary ability 0.77%.
  - By rarity: Common 84.8% of cards, Rare 10.0%, Epic 3.8%, Legendary 1.4%. Offers with a Rare card 27.0%, an Epic
    11.0%, a Legendary 4.2%. No short offers.
- **Razor Cards** (DA_RazorCardsSettings): 6 damage per card × the player's Damage (crits with Loaded Dice), 2 cards a
  second on an exact schedule, range 25 m from the throw point with a clear line, cards fly at 30 m/s and turn 720°/s
  toward their target (turning circle ~2.4 m), lifetime 1.25 s (37.5 m), sweep radius 10 cm. Thrown from 30 cm in front
  of and 40 cm above the capsule center. Each point of power: +10% damage and +10% fire rate. Look: the engine cube at
  (0.25, 0.18, 0.01) with MI_RazorCard (white), spinning 1,080°/s, `VR_click3_Cue` (editor content), RadialBurst ×0.2
  on impact.

  | | Damage per card | Cards / shots a second | DPS (Damage 1, no crits) |
  |---|---|---|---|
  | Razor Cards, power 0 (one Common pick) | 6 | 2 | **12** |
  | Razor Cards, power 1 / 3 (two Common picks / + an Epic) | 6.6 / 7.8 | 2.2 / 2.6 | 14.5 / **20.3** |
  | Floating Gun, one gun (one pick) | 8 | 1.5 | **12** |
  | Floating Gun, both guns (two picks, power 0) / power 3 (five Common picks) | 8 / 10.4 | 1.5 / 1.95 each | 24 / 40.6 |
  | Rifle (for scale) | 20 | 10 | 200 held, 125 with reloads |

  One pick of either weapon is 12 DPS. The Floating Gun's second pick doubles it (the second gun), while Razor Cards'
  second pick adds 10%; from there both grow 10% per power point, and the gun has twice the base. Razor Cards' edge is
  that its cards home in: they hit a running cop every time (8 of 8 in the test), where the gun's bullets lead the
  target once and can miss a turning one.
- **Barbed Wire** (DA_BarbedWireSettings): a ring of radius 3.5 m on the ground around the player (enemy centers within
  the radius flat and within 2 m up or down); every 0.5 s (exact schedule) 5 damage × the player's Damage to every enemy
  inside, each with its own crit roll. Each point of power: +10% damage, +5% radius (power 3: 6.5 per tick, 4.025 m;
  power 10: 10 per tick, 5.25 m). That is 10 DPS per enemy inside at power 0 (no crits), with no cap on how many: 4
  cops inside = 40 DPS. Look: 48 segments of the engine cube, 4 cm wire, 3 cm above the floor, MI_BarbedWire (grey);
  RadialBurst ×0.06 on each enemy hit.
- **Dynamite** (DA_DynamiteSettings): every 4 s (exact schedule) a stick lobbed at the enemy within 20 m with the most
  other enemies within the blast radius of it (nearest on a tie; no clear line needed); it lands 0.6 s later (arc 3 m
  high) on the ground where that enemy will be (`LeadFactor` 1: its flat velocity × the flight time; a Beat Cop at
  520 cm/s is led about 3.1 m) and blasts every enemy within 3 m of the body over that point for 40 × the player's
  Damage, each with its own crit roll. Each point of power: +10% damage, +5% blast radius (power 3: 52 per enemy, 3.45 m). Look: the engine
  cylinder (0.08, 0.08, 0.3) with MI_Dynamite (red), tumbling 720°/s, SimpleExplosion scaled to the radius.
- **Molotov** (DA_MolotovSettings): every 5 s (exact schedule) a bottle lobbed at the nearest enemy within 15 m; it lands
  0.6 s later on the ground where that enemy will be (`LeadFactor` 1, as Dynamite) and leaves a 2.5 m patch (flat, 2 m up
  or down) that burns every enemy in it for 4 × the player's Damage every 0.5 s for 4 s (8 burns). Each point of power:
  +10% burn damage, +5% patch radius.
- **Lead in the PIE check (Prompt 52b),** the first 10 throws at running Beat Cops: Dynamite caught its target 7 of 10
  times with LeadFactor 0 and 9 of 10 with 1; the Molotov's first burn caught it 0 of 10 times with 0 and 10 of 10 with 1.
- **Weapons at power 0, Damage 1, no crits** (power 5 and the Floating Gun per gun: the table under Prompt 53):

  | Weapon | One enemy | Five enemies |
  |---|---|---|
  | Floating Gun | 12 (24 with the second pick's gun) | 12 / 24 (one target at a time per gun) |
  | Razor Cards | 12 (never misses) | 12 |
  | Barbed Wire | 10 (inside 3.5 m) | 50 (all five inside) |
  | Dynamite | 10 (40 every 4 s) | 50 (all five within 3 m) |
  | Lucky Coin | 6.7 (10 every 1.5 s) | 26.7 (four of the five hit a flip, within 8 m of each other) |
  | Molotov | 6.4 (32 per patch every 5 s; 8 while it burns) | 32 (all five in the 2.5 m patch) |
  | Tomahawk | 8 (12 out + 12 back every 3 s) | 40 (a line of five; one tomahawk passes all five both ways) |
- **Combo curves**: there is no combo system yet.

