# Console commands and CVars

Kept current: a prompt that adds or changes a command updates this file. (Moved from docs/PROGRESS.md in Prompt 67c.)


Non-Shipping cheats. They run on the server; clients forward them through `ServerExecDebugCommand`.

| Command / CVar | What it does |
|---|---|
| `gs.Spawn <Name> [Count=1]` | Spawn enemies around the player by their on-screen names (since Prompt 66e). `Bouncer` and `Runner` place light ones of that type 35–60 m out (round 0); `ArmedGuard`, `Shield`, `Heavy`, `Grenadier`, `Sniper`, `Drone` or a full `DA_Enemy_*` name (`DA_Enemy_BeatCop` = the full Bouncer) spawn full enemies via the spawn finder. The code names alone (`BeatCop`, `PatrolOfficer`, `Rusher`) are refused with the list of names. |
| `gs.KillAll` | Kill every living enemy through GE_Damage, credited to the player (they drop cash and XP orbs; no XP until the orbs are collected). Since Prompt 61g also every light cop of the crowd test, as the player's kills. |
| `gs.God [0\|1]` | Toggle/set damage immunity (one `State.Invulnerable` count). |
| `gs.GiveWeapon <Weapon>` | Equip `Rifle` / `Pistol` / `PatrolCarbine` with a full mag (replaces the equipped one if both slots are full). |
| `gs.SetAttr <Attr> <Value>` | Set a player attribute base value (Health, MaxHealth, MoveSpeed, Damage, FireRate, PickupRadius, XPGain, ReloadSpeed). |
| `gs.Upgrade.Grant <Name> [Count=1] [Rarity=Common]` | Add picks of an upgrade at a rarity (Common, Rare, Epic, Legendary or C / R / E / L; Count and Rarity in any order; whole-unit upgrades have no Rare) (`ReloadSpeed`, `Damage`, `MoveSpeed`, `FireRate`, `Magnet`, `BiggerMags`, `ExtraJump`, `DashCharge`, `Leech`, `LoadedDice`, `PiercingRounds`, `PowderKeg`, `FloatingShield`, `SecondWind`, `FloatingGun`, `RazorCards`, `BarbedWire`, `Dynamite`, `LuckyCoin`, `Molotov`, `Tomahawk` or `DA_Upgrade_*`). E.g. `gs.Upgrade.Grant ExtraJump 45`, `gs.Upgrade.Grant Damage 2 Epic`. |
| `gs.Upgrade.List` | List every upgrade by category (Stat Boosts and Weapons; since Prompt 78 the abilities are items, see `gs.Item.List`) with this run's picks by rarity, total value, Common pick value, cap and description, the rerolls and banishes left and what is banished (Prompt 73), plus ReloadSpeed / Damage / FireRate / MoveSpeed / PickupRadius / ExtraJumps / MagazineSizeMultiplier / HealthOnKill / CritChance / Pierce / PowderKeg / Shields / SecondWinds / FloatingGunLevel / FloatingGunPower, the magazine (ammo / size), the dash charges (max = base + ExtraDashCharges, ready now), the floating shields (ready / each recharge / hits blocked), the Floating Gun (picks, power, guns, shots and target), Razor Cards (picks, power, damage per card, cards a second, cards thrown, target), Barbed Wire (picks, power, radius, damage per tick, ticks, hits, enemies inside on the last tick), Dynamite (picks, power, damage per blast, blast radius, interval, lead factor, throws, blasts and how many caught their target, hits, hits of the last blast), Lucky Coin (picks, power, damage per hit, bounces, interval, flips, hits, hits of the last flip, target), Molotov (picks, power, damage per burn, patch radius, interval, lead factor, throws, patches lit and how many caught their target at the first burn, patches burning now, burns, hits), Tomahawk (picks, power, damage per hit, tomahawks a throw, interval, throws, tomahawks thrown, in the air, hits), Second Wind (left / used this run) and Powder Keg (stacks, chance per kill, blast damage and radius). The Stats line also shows the slide / dash speed ratio (MoveSpeed / base walk speed, at least 1), the current slide speed cap and dash distance. |
| `gs.Upgrade.Offer` | Queue a level-up offer without the level (opens at once if none is open) and print the open offer. Refused in GameOver. |
| `gs.Upgrade.Choose <0-2>` | Take a choice of the open offer; the next queued offer opens. |
| `gs.Upgrade.Reroll` | Reroll the open offer for one of this run's rerolls (refused with none left or no offer). |
| `gs.Upgrade.Banish <card index>` | Prompt 73: banish card N of the open offer for one of this run's banishes: its upgrade is in no later offer of the run, and the card is replaced at once by a new roll (no reroll used). Refused with no banishes left, for an owned weapon, or when too few upgrades would be left for an offer. |
| `gs.Molotov.Patches [Count=4]` | Light Molotov fire patches 4 m around the local player at the current Molotov power (they burn for the usual 4 s). For frame-time checks (Prompt 51). |
| `gs.HealthOrb.Spawn [Count=1]` | Drop health orbs around the local player (no drop roll). At full health they wait on the ground until the player is hurt. |
| `gs.XP.Add <N>` | Grant N raw XP to the local player (XPGain not applied; may level up several times). |
| `gs.XP.SetLevel <N>` | Reset to level 1, then add exactly the XP for level N (0 XP into it; no cap, only the int32 XP limit at about level 11,960). |
| `gs.Profile.AddCash <N>` | Add N to the banked cash (local profile; saved at the next save point). |
| `gs.Item.Grant <Name> [Rarity=Common]` | Prompt 78 (WallKick since Prompt 80, WallRun since 81, Momentum since 82, Trample since 83): grant an item of DA_ItemPool once at a rarity (Common, Rare, Epic, Legendary or C / R / E / L; a Legendary-only item, Second Wind or Trample, defaults to Legendary): `Dash`, `ExtraJump`, `WallKick`, `WallRun`, `Momentum`, `Trample`, `FloatingShield`, `PiercingRounds`, `Leech`, `PowderKeg`, `SecondWind`, `SpikedJacket` (the display name without spaces, the asset name or the asset name without `DA_Upgrade_`; `DashCharge` works too). Values x1 / x1.5 / x2 / x3, whole units +1 / +1 / +2 / +3; an item at its limit is refused, a grant past it gives up to it. Items never come from cards; `gs.Upgrade.Grant` refuses them. In a run only. |
| `gs.Item.List` | Prompt 78: every item of DA_ItemPool with its kind (item, movement item, Legendary item), limit, this run's grants and total, its lowest grant's value and description, then Spiked Jacket's damage per hit and the hits it returned this run (on screen and in the log). |
| `gs.Slots.Show [0\|1]` | Prompt 79: mark this run's slot machines (a 30 m cylinder in the quarter's colour over each, with its number, quarter and bet prices; no argument toggles) and list them with their position, distance from the player and each bet's price and spins. |
| `gs.Slots.Spin <low\|mid\|high> [N=1]` | Prompt 79: spin a bet N times at the slot machine nearest the player (any distance, no screen), as the screen does: paid from run cash (stops when it can't pay), the price raised, the result logged as `[slots]`. Also `1` / `2` / `3` or the bet's name. |
| `gs.Blackjack.Show [0\|1]` | Prompt 85: mark this run's blackjack tables (a 30 m ice-white cylinder over each, with its number, quarter and stake prices; no argument toggles) and list them with their position, distance from the player and each stake's price and deals. |
| `gs.Blackjack.Deck <cards>` | Prompt 85 (tests and checks): the next deal at any table deals these cards first, in order: the player, the dealer face up, the player, the dealer face down, then every card drawn (hits, doubles, a split's second cards, hand 1's first, then the dealer's); then the rest of a shuffled deck. Ranks `A`, `2`–`10`, `J`, `Q`, `K` with an optional suit `s` / `h` / `d` / `c` (spades if none): `gs.Blackjack.Deck 8 10 8 6 3 10 10 10`. Used once; no cards clears it. |
| `gs.Bookie.Show [0\|1]` | Prompt 86: mark this run's bookies (a 30 m cylinder in the quarter's colour over each, with its number and bet prices; no argument toggles) and list them with their position, distance and their three offers (stake, bets taken, challenge, item), or "not rolled yet". |
| `gs.Bookie.Take <easy\|medium\|hard>` | Prompt 86: take a bet at the bookie nearest the player (any distance, no screen; his offers rolled first if he has none), paid from run cash as the screen does. Refused while a bet runs, without the cash or without an offer. Also `1` / `2` / `3`. |
| `gs.Bookie.Finish <win\|lose>` | Prompt 86: end the player's running bookie bet now: won gives the offer's item (pop-up), lost keeps nothing; the bookie rolls new offers. |
| `gs.Poker.Show [0\|1]` | Prompt 87: mark the poker cards on the map (a 20 m cylinder in the quarter's colour with the card) and the hand-in places (30 m), and list them with their position and distance, then the hand and its name. No argument toggles. |
| `gs.Poker.Give <card>` | Prompt 87: put a card into the poker hand (rank `A`, `2`–`10`, `J`, `Q`, `K` and suit `S` / `H` / `D` / `C`: `AS`, `10H`). Refused with a full hand or a card already held; the same card lying on the map is removed. |
| `gs.Poker.HandIn` | Prompt 87: hand in a full poker hand now, anywhere: its prize (logged as `[poker]`), an empty hand and eight new cards. |
| `gs.Roulette.Show` | Prompt 88: name the roulette pocket under the player ("17 black", or no pocket) with their distance from the wheel's centre and the next spin's price; during a spin also the time left, the lit pocket and the winner. |
| `gs.Roulette.Spin [pocket]` | Prompt 88: start a roulette spin from anywhere, paid from run cash as at the post (refused while one runs, without the cash or with a screen open). `pocket` is the number on the wheel (0–36) and sets the winner. The result is logged as `[roulette]`. |
| `gs.Run.AddCash <N>` | Prompt 77: add N to the local player's run cash (in a run only; banked when the run ends; not counted as cash earned). |
| `gs.Profile.Reset` | Wipe the profile: delete the save file, cash 0. |
| `gs.Profile.Save` | Save the profile now. |
| `gs.Profile.Print` | Print slot, save version, cash and owned items to the log and screen. |
| `gs.Damage.Self <n>` | Damage the local player through GAS. |
| `gs.Perf [Seconds=5]` | Log avg/p95/max frame time, game/render/GPU time and enemies alive. |
| `gs.Round.Skip` | PreRound → Combat; in Combat, remove what is left of every open round so each clears now (bonus, vacuum, save) and the run moves on (next round or the breather); in the breather, start the next round; nothing in GameOver. |
| `gs.Round.Set <N>` | Stop every open round without a bonus (leftovers removed), then round N's 3 s countdown. |
| `gs.Round.Pause [0\|1]` | Freeze / resume the phase timer and the safety guard; while paused nothing rolls over. |
| `gs.Run.Seed [N]` | Town: print the run seed, or restart the run (stream + stats, round 1) with seed N. Hub: print / set the next run's seed (0 = random); the portal passes it on. |
| `gs.Run.Stats` | Print run stats to log and screen (works on clients), plus this round's stats and the last round-clear bonus. Since Prompt 48 also the damage dealt by source (rifle/pistol, Floating Gun, Razor Cards, Barbed Wire, Powder Keg, Dynamite (Prompt 49), Lucky Coin (50), Molotov (51), Tomahawk (52), other) and the health orbs dropped / collected / healed. |
| `gs.Market.Teleport` / `gs.Market.Return` | Debug shortcuts. Teleport (in a run) opens the hub map (`AGSGameMode::OpenHubMap`). Return (in the hub) starts a run like the portal (`AGSHubGameMode::StartRun`). |
| `gs.Editor.RemoveSublevel <ShortName>` | Editor only: remove a streaming sublevel from the open map (MCP can't); save the map afterwards. |
| `gs.Editor.BuildEnemyStateTree [melee\|ranged\|all]` | Editor only: regenerate ST_BeatCop / ST_PatrolOfficer from code. |
| `gs.Debug.Round 1` (cvar) | On-screen round, phase, time left, area, wave counts (alive in every round, the newest round's remaining / total), enemy HP/DMG multipliers, and since Prompt 59 the open rounds (each with its enemies left / alive and "ready"), the roll-over point, the breather rule, the safety guard and "PAUSED". |
| `gs.Debug.Spawns 1` (cvar) | Draw the spawn ring and chosen points (green ring, yellow fallback) for 8 s. |
| `gs.Debug.Boundary 1` (cvar) | Draw the map boundary's play area (walls + ceiling) every frame. |
| `gs.Map.ShowEventSpots 1` (cvar) | Prompt 67: draw the map's event spots (`AGSEventSpot`): a 3 m circle, a 6 m post and "<Quarter> spot", in the quarter's colour (Diamonds ice white, Hearts orange, Clubs violet, Spades cyan, the plaza gold). |
| `gs.Debug.Weapons 1` (cvar) | Debug-draw shots and log enemy shots (`[shot]`). |
| `gs.Debug.DamageLog 1` (cvar) | Log every health loss (`[dmg] victim took N from X (health) at t=`). |
| `gs.Debug.NoFXPool 1` (cvar) | Prompt 60: spawn one-shot hit, impact and blast effects without Niagara's component pool (for measuring the pool's gain). |
| `gs.Debug.AutoPickUpgrades 1` (cvar) | Playtests from the console: every open upgrade offer is taken a frame later. It picks an unowned weapon while a slot is free, else an owned weapon, else the rarest card. An offer that is all Common with no weapon is rerolled first while rerolls last. Logs `[upgrade] auto-pick (debug): …`. |
| `gs.Wave.MaxAlive <N>` (cvar) | Override the alive cap (0 = DA_WaveSettings). |
| `gs.Cash.Lifetime <s>` (cvar) | Lifetime of uncollected cash pieces (0 = DA_CashSettings). |
| `GSFire`, `GSPress <InputTag>`, `GSAimAt X Y Z`, `GSJump` | Exec on the controller: drive fire, any ability input, the camera, or a jump tap from the console. |
| `GSAim 1\|0`, `GSSwapShoulder`, `GSRun <Seconds>` | Exec on the controller (Prompt 56): aim down sights on / off, swap the camera shoulder, hold the move input toward the camera's facing for that long (game time). For camera and animation checks from MCP. Since Prompt 61b `GSAimAt` solves on the camera boom, so one call puts the crosshair on the point from any preset. |
| `gs.Camera.Preset <N>` (cvar) | Prompt 61b, not a cheat: the camera preset from `DA_PlayerMovementSettings.CameraPresets` (0 = the camera before 61b, 1–3 = further back and higher; -1 = the asset's `DefaultCameraPreset`, 3 since Prompt 61e). Applies at once, in the hub and in a run. |
| `gs.Camera.AimArm <cm>`, `gs.Camera.AimFOV <deg>` (cvars) | Prompt 61b: the aim view's arm length and FOV, overriding the preset's (any preset); 0 = the preset's. |
| `gs.Camera.TiltShift <0..1>` (cvar) | Prompt 61b: tilt-shift strength (blur bands at the top and bottom of the picture, sharp middle; fades out while aiming). 0 = off, no post-process pass (the default); 0.15 = very low. |
| `gs.Crowd.Test <N>` | Prompt 61f crowd test: replace the light-cop crowd (`UGSCrowdSubsystem`) with N cops on walkable ground 20–60 m around the player; 0 removes them all. Run map only (needs `DA_CrowdSettings` on the GameMode). Since Prompt 61g the cops can be fought: every weapon hurts them, kills pay into piles. A new run (`gs.Run.Seed`) removes them. |
| `gs.Crowd.Stats [Seconds]` | No argument / 0: a snapshot (cops, instances, grid, last frame's flow / separation / move / instance times, flow rebuilds, touch hits, memory). N: sample N seconds of real time and log fps, frame avg / p95 / worst, game / render / GPU (avg and p95), cops alive and in view, the crowd's per-step times, flow rebuilds a second and memory. Since Prompt 61i also kills and hits a second, specials alive, cash and XP piles, crowd damage numbers, Niagara effects alive, ms per frame per weapon / projectiles / kill path / pickups / placement with their crowd-query part (`Core/GSFrameProfile`, only while sampling), process memory, the cops alive every 5 s, and every frame over 33 ms with its breakdown (plus the 10 slowest). |
| `gs.Crowd.RunCircle <Seconds> [RadiusM=15]`, `gs.Crowd.Look [Pitch=-35]` | Crowd test measuring aids: the player runs a circle through where they stand (centre to the camera's right) while the camera stays on the crowd; turn the camera to the crowd's centre. |
| `gs.Crowd.Shadows -1\|0\|1`, `gs.Crowd.Draw 0\|1` (cvars) | Crowd test: light cops' shadows (-1 = DA_CrowdSettings); 0 hides the instances while the crowd keeps moving (to measure the drawing cost). |
| `gs.Crowd.Hold <N> [Round=1]` | Prompt 61i, measuring: keep N light cops alive, 30% Rushers (`HoldRusherShare`), at that round's health and touch; each one that dies is replaced by the round placement rule (35–60 m, off camera first; at most 400 a frame). Round-0 cops (in no round's enemies left). A lower count or a new round removes the extra / old held cops; 0 turns it off and removes them; a new run and `gs.Crowd.Test` turn it off. |
| `gs.Debug.AutoFire 0\|1` (cvar) | Prompt 61i, measuring: press fire every frame (the weapon still fires at its own rate, with its reloads). |
| `gs.Crowd.KeepLook <Pitch>` (cvar) | Prompt 61i, measuring: every frame set the camera's pitch to this (e.g. -35; the yaw is left alone), against `gs.Debug.AutoFire`'s recoil. 0 = off. Since the fix after Prompt 67b it switches itself off when the play session (or map) ends. |
| `gs.Crowd.RunRoute <Seconds> X1 Y1 X2 Y2 ...` | Prompt 67b, measuring: the player runs to each point (metres, world) in turn and loops, turning toward the run, for that long (0 stops). |

Launch arg: `-GSSeed=N` fixes the run seed.

MCP toolset `banditballer_toolset.toolsets.BanditBallerTools`:
- `spawn_enemies(type, count)` (PIE)
- `get_player_attributes()` (PIE): attributes plus Ammo, Cash (the bank, the profile), RunCash (Prompt 77), Level, XP, XPForNextLevel, TotalXP,
  Combo, ComboMultiplier, ComboTimeLeft, God, Invulnerable, Dead.
- `list_enemies_alive()` (PIE)
- `simulate_upgrade_offers(count=10000, seed=1, owned="")` (no PIE needed): rolls DA_UpgradePool offers with its own stream (with the comma-separated `owned` upgrades counted as one pick each, e.g. three weapons for full slots) and
  returns JSON text with how often each upgrade and rarity appears.
- Editor tools (Prompt 56, no PIE needed): `export_asset_fbx(asset_path, file_path)` (a skeletal or static mesh to FBX,
  LOD 0, inside the project folder), `import_mesh_file(file_path, destination_path, asset_name)` (Unreal's default
  importer; replaces an existing asset in place, which is how placeholder meshes are updated), `describe_ref_pose(mesh_path,
  bones="", max_bones=0)` (a skeletal mesh's reference pose per bone) and `console_command(command)` (one console command
  in PIE, else in the editor world).

