# BanditBaller — Progress archive: M2d, Prompts 54–61j

Unchanged from docs/PROGRESS.md (moved in Prompt 67c). Index: `docs/progress/archive.md`.

## Design update — cops, city and round flow (M2d)

Prompt 54. Docs only; no code changed. **M2d** is a block after the weapons checkpoint (Prompt 53) and before the
market (M3). It gives the game a new theme, look and round flow, and adds six enemy types. Until the prompts below
build them, the code still follows the old design: bandits, the 300 × 300 m town, hit-scan enemy shots, an alive cap
of 30 and separate rounds with a countdown.

**Decisions (user).** Every number is a placeholder and lives in data.

1. **Theme: cops and robbers.** The player is the robber, out to get all the cash. The enemies are law enforcement.
   This replaces "bandits in a bandit town". The project and code names (BanditBaller, the `GS` prefix) stay.
2. **Setting.** A run takes place in a city. The hub stays the black market and casino (`L_Hub_Graybox`). The run map
   becomes a **city graybox of 500 × 500 m with a 100 m ceiling**, built later in this block (Prompt 67). It replaces
   the 300 × 300 m `L_Town_Graybox` and its 75 m ceiling.
3. **Look: low poly** (faceted, flat shaded, clean blocks of colour, no texture detail) **with high-quality shaders
   and lighting:** coloured rim light, glowing emissives with bloom, coloured shadows, soft gradient skies. The
   reference is the game RevenBlade. The art pass is still M5; until then placeholders follow the low-poly look.
4. **Placeholder models are made in Blender from now on** (set up in Prompts 55 and 56), not from engine cubes, cones
   and cylinders.
   - That includes new models for the player (the robber) and for every enemy: very basic low poly that gives the
     idea of the theme and the final look, with props such as a cap, a baton, a carbine and a shield.
   - No new animations yet: the models use the skeleton and the animations the game has today.
   - The older engine-shape placeholders (weapons, pickups, the portal, cover) are remade in Prompt 68.
5. **Enemy names.** MeleeBandit becomes the **Beat Cop** (a regular cop with a baton). RangedBandit becomes the
   **Patrol Officer** (carbine). The code, assets, commands and tests keep the old names until Prompt 57.
6. **Dodgeable ranged shots.** Ranged enemies fire projectiles the player can dodge: visible, about 28 m/s, aimed at
   where the player was when the shot was fired (no lead). The aim warning and the burst stay. No enemy uses instant
   hit-scan shots. (Today GA_EnemyFire traces each shot instantly, an object query, after its 0.4 s laser aim.)
7. **At most 40% of a generated wave is ranged** (all ranged types together), for now. (Today the budget buys ranged
   bandits freely: round 6 is 8 of 12 ranged, round 7 9 of 13; see the M2 checkpoint.)
8. **Enemy types unlock as the rounds go on**, so later rounds mix more types. There is no wanted level and there are
   no agency tiers. Eight types in all (placeholder unlock rounds; `UGSEnemyData::MinRound` already exists):

   | Enemy | Unlocks in round | Kind | Status | Prompt |
   |---|---|---|---|---|
   | Beat Cop | 1 | melee (baton) | built as MeleeBandit | 57 |
   | Patrol Officer | 2 | ranged (carbine) | built as RangedBandit | 57, 58 |
   | Rusher | 4 | melee | new | 61 |
   | Shield | 6 | melee | new | 62 |
   | Grenadier | 8 | ranged | new | 64 |
   | Heavy | 10 | melee | new | 63 |
   | Sniper | 12 | ranged | new | 65 |
   | Drone | 14 | ranged | new | 66 |

9. **The new types in short** (the details come with their prompts):
   - **Rusher:** half a Beat Cop's health, about 1.5 times its speed, comes in packs of 4–6, a quick weak hit.
   - **Shield:** the shield stops the rifle, the pistol and weapon projectiles from the front. Area damage, Piercing
     Rounds and hits from the side or behind get through. The shield breaks after enough damage and leaves a normal
     cop. Slow; melee only (a bash).
   - **Grenadier:** keeps 12–20 m away and lobs an explosive grenade every 4 s; a red circle shows for 1.5 s before
     it explodes. It doesn't hurt other enemies.
   - **Heavy:** about 8 times a Beat Cop's health, slow, a ground slam that marks a 3 m circle for 1 s before it
     lands. About 4 times the cash, and it always drops a health orb (instead of the 20% chance).
   - **Sniper:** stands 30–45 m away, on the ground for now. A laser follows the player for 1.5 s, locks in place and
     flashes for 0.4 s, then it fires one very fast visible projectile along the locked line for heavy damage.
     Moving or dashing during the lock dodges it; cover blocks it.
   - **Drone:** flies over cover at about 3 m, low health. It hovers, beeps just before it starts shooting, then fires
     dodgeable shots. When it is shot down it explodes and hurts enemies near it, never the player.
10. **Many more enemies.** The alive cap (`DA_WaveSettings.MaxAliveEnemies`, 30 today) goes to **100** in this block,
    and the game must hold **60 fps on the user's PC with 100 alive** (Prompt 60). The long-term goal is thousands of
    enemies at once, like Megabonk; that is a later block and is not designed yet.
11. **Roll-over rounds.** Play stays split into rounds but feels continuous:
    - The next round's enemies start arriving when only a few of the current round are left, with no countdown.
    - Enemies arrive in a steady stream, not in a few batches. (Today: DT_Waves rows spawn in batches of 2–3 every
      1.6–2 s, generated waves 3 every 1.5 s; a wave ends when all have spawned and died; PreRound is a 3 s countdown
      and RoundClear a 4 s pause with the summary panel.)
    - The round-clear bonus shows as a small pop-up while play goes on (not the RoundClear summary panel).
    - Level-ups still pause the game for the card pick.
12. **A breather every 10 rounds:** 10 seconds (both numbers are placeholders). A boss goes there later.
13. **The block ends with a checkpoint (Prompt 69)** whose income numbers (cash per round and per run at real
    play) set the M3 prices.

**What this changes in the code and tests** (checked for this plan; built in Prompts 55–69)
- Names (57): `DA_Enemy_MeleeBandit` / `_RangedBandit`, their BPs, ability sets, StateTrees, materials, `gs.Spawn`
  names, the MCP toolset's `spawn_enemies` types, log lines and every test that names them.
- Models (56, 57, 68): the player and enemies use the template mannequins with tinted materials today; the pickups,
  weapons, portal and cover use engine shapes.
- Shots (58): GA_EnemyFire's instant trace becomes a projectile. The player-side projectile (`AGSProjectile`) ignores
  player pawns, so enemy shots need their own path. `Balance.TimeToKill` and the Floating Shield test (a ranged burst
  blocked) rely on enemy shots landing.
- The ranged cap (58): the budget purchase in `UGSWaveDirector`; `Round.WaveBudget` checks today's purchase.
- Round flow (59): `EGSRoundPhase` (PreRound / Combat / RoundClear), the profile save at the end of RoundClear, the
  round-clear bonus (its fast-clear and no-damage rules assume one round at a time), `WBP_RoundSummary`, the round
  banners and countdown in WBP_HUD, and `Round.PhaseLoop`, `Round.ClearBonus`, `Round.WaveDirector`, `UI.RoundHUD`,
  `Profile.PermanentCash`.
- Alive cap (60): `MaxAliveEnemies`, `MaxGeneratedEnemies` 150, per-enemy cost (StateTree, sight perception, health
  bar widgets, CharacterMovement), the weapons' target searches over every enemy.
- City (67): `L_Town_Graybox`, `BeginPIE`'s default map, `Map.Town`, `Map.TownLayout`, `Map.Boundary`, the hub's
  RunMap, and the spawn ring (12–25 m) in a bigger map.

**Open questions** (settled in each prompt; not decided)
- Roll-over (59): how many enemies are "a few left" (a count or a share of the round), whether PreRound and RoundClear
  stay as phases, when the profile saves without a RoundClear pause, and how the no-damage and fast-clear bonuses work
  when two rounds overlap.
- Breather (59): does it count as a round, and is the pickup vacuum there or at every round's end?
- Shield (62): the angle that counts as "from the front", the shield's health, and whether the weapons' area damage
  (Barbed Wire, Dynamite, Molotov, Powder Keg) all counts as area.
- Drone (66): do enemies killed by its explosion count as the player's kills (cash, XP, combo)?
- Heavy (63): does its always-dropped health orb replace or add to the 20% roll?
- How the new types fit the budget waves: their SpawnCost, and whether DT_Waves (rounds 1–5) changes.

**Docs changed**
- CLAUDE.md: the game summary (theme, city, roll-over rounds, enemies), a new **Art and placeholders** rule, the
  combat rule's map note, the enemy-name convention (old code names until Prompt 57) and the current block.
- This file: the game summary, the intro and the step table, this entry, **Decided (user)**, the open items (the
  round-6 ranged share is decided by item 7), a known issue and **Next up** (Prompts 54–69, then M3).

## M2d — Cops, city and round flow (Prompts 54–69)

Prompt 54 is the design update above.

### Prompt 55 — Blender MCP setup
Tooling only: no game code, assets or tests changed.
- **Installed:**
  - **uv / uvx 0.13.9** (`winget install --id=astral-sh.uv -e`, approved by the user). uvx.exe is at
    `%LOCALAPPDATA%\Microsoft\WinGet\Packages\astral-sh.uv_Microsoft.Winget.Source_8wekyb3d8bbwe\uvx.exe`; winget added
    the `uv` / `uvx` aliases and the PATH entry (new terminals only).
  - **mcp-for-blender 2.3.1** (PyPI; the project was formerly `blender-mcp`, which is now a wrapper that installs it),
    run with uv's managed **Python 3.15.2** and **mcp 1.30.0**.
  - **The Blender add-on "MCP for Blender" 2.0** (`bl_info` version), copied by `uvx mcp-for-blender install-addon` to
    `%APPDATA%\Blender Foundation\Blender\5.3\scripts\addons\blender_mcp.py`, for **Blender 5.3** (`C:\Program
    Files\Blender Foundation\Blender 5.3`).
- **`.mcp.json`** has a second server next to `unreal-mcp`:

  ```json
  "blender": {
    "type": "stdio",
    "command": "C:\\Users\\bbehm\\AppData\\Local\\Microsoft\\WinGet\\Packages\\astral-sh.uv_Microsoft.Winget.Source_8wekyb3d8bbwe\\uvx.exe",
    "args": ["mcp-for-blender"],
    "env": { "BLENDER_HOST": "localhost", "BLENDER_PORT": "9876", "BLENDER_MCP_SAFE_MODE": "1", "DISABLE_TELEMETRY": "true" }
  }
  ```

  - The full path to uvx.exe is used because Claude Code was started before uv was on PATH.
  - `BLENDER_HOST` / `BLENDER_PORT` are the defaults, written out so the server stays on localhost:9876.
  - `BLENDER_MCP_SAFE_MODE=1` makes the server check scripts before they run in Blender: it blocks file access,
    running other programs, network access and code that keeps running after the script. `DISABLE_TELEMETRY=true`
    turns off the server's telemetry. The safe-mode variable is in the README's table. `DISABLE_TELEMETRY` was only
    in the summarized part of the README that was read.
- **Followed from the README** (https://github.com/ahujasid/blender-mcp, now `ahujasid/mcp-for-blender`): the uvx
  command, `install-addon`, the add-on and tab names, port 9876, and "only one MCP client". Not used: the one-line
  `irm … | iex` installer and `uvx mcp-for-blender setup`, which also configure other MCP clients.
- **Snag: the Claude desktop app runs as an MSIX package.** Files its child processes *create* under `%APPDATA%` /
  `%LOCALAPPDATA%` go to a private copy in `%LOCALAPPDATA%\Packages\Claude_pzs8sxrjxfjjc\LocalCache`.
  - The first `uvx mcp-for-blender install-addon`, run from the session, downloaded Python into that private copy. uv's
    `cpython-3.15` junction then pointed at the real, empty path ("Missing expected target directory for Python minor
    version link").
  - The add-on file would also have gone into the private copy, where Blender can't see it.
  - The private `uv` folders were deleted, and the user ran `install-addon` in a normal PowerShell. From the session
    `uvx --offline mcp-for-blender --help` then ran fine (31 packages into the cache).
  - Rule (CLAUDE.md, **Blender**): uv installs and updates run outside the Claude app.
- **The user's steps in Blender** (once, before the first model prompt):
  1. Start Blender 5.3.
  2. Edit → Preferences → Add-ons, search "MCP for Blender", tick **Interface: MCP for Blender**. Preferences save
     automatically (or use the ☰ menu → Save Preferences).
  3. In the 3D viewport press `N`, open the **MCP for Blender** tab and click **Start MCP Server**. Leave the host on
     localhost and the port on 9876.
  4. Don't press "Connect to Claude" or connect any other client: only this project's Claude Code session uses it.
- **Checked after a Claude Code restart:** the `blender` server loaded and `get_addon_status` reached Blender 5.3.0
  (add-on 2.0, protocol 16, up to date, telemetry off; no asset libraries or 3D generators switched on). `unreal-mcp`
  answered `list_toolsets` once the editor was started (it refuses connections while the editor is closed).
- **CLAUDE.md:** a new **Blender** section (Blender open with its server started before a model prompt; the session
  start check confirms `blender` too; save .blend files before running code; one client only; the MSIX rule) and
  Blender MCP in the tooling split.

### Prompt 56 — Blender placeholder pipeline and the robber
How placeholder models get from Blender into Unreal, the first props, a low-poly body on the mannequin skeleton, and
the robber on the player. Nothing about how the game plays changed. The routine and the style rules are in CLAUDE.md
(**Placeholder models**).
- **Folders:** `Art/Blender/` (`Props.blend`, `LowPolyBody.blend`) and `Art/Export/<Kind>/` in the repo;
  `.gitattributes` already sends `.blend`, `.fbx`, `.glb` / `.gltf` and `.bin` to LFS; `.gitignore` now skips Blender's
  `.blend1` backups. In Unreal `/Game/Art/Placeholders/` with `Characters`, `Props`, `Enemies`, `Weapons`, `City` and
  `Materials`.
- **FBX, not glTF** (the baton both ways): both gave the same geometry in UE 5.8 (140 triangles, 240 vertices, flat
  shading kept, X forward, the right size, the Blender material names as slots). FBX through the MCP tools imports one
  mesh where it is asked, with no extra assets and Nanite off, and it is the only path that binds a mesh to an
  existing skeleton (`SkeletalMeshTools.import_file`). glTF needs Interchange (the MCP import only takes FBX / OBJ),
  which adds its own `<file>/StaticMeshes` and `/Materials` folders, makes three material assets we'd throw away and
  turns Nanite on.
- **`/Game/Art/Placeholders/Materials/M_LowPoly`**: `Color` (vector) → Base Color, `Roughness` (0.75), `Metallic` (0),
  `EmissiveColor` × `EmissiveStrength` (0) → Emissive; usage flags for skeletal and instanced meshes. 26 `MI_` colour
  instances so far (`MI_LowPoly_*` for props and the body's neutral defaults, `MI_Robber_*` for the player).
- **Props** (`Props.blend`, Unit Scale 1, metres), checked in Blender and in Unreal (sizes below are the UE bounds):

  | Asset | Folder | Triangles | Size | Origin | Slots |
  |---|---|---|---|---|---|
  | `SM_PoliceBaton` | Props | 140 | 62 cm long (−2 to 60 on X) | grip end | Baton, Rubber, Metal |
  | `SM_PoliceCap` | Props | 134 | 28 × 24 × 12 cm, visor toward +X | bottom of the band | CapNavy, CapVisor, CapBadge (gold, faint glow) |
  | `SM_PatrolCarbine` | Weapons | 148 | 87 cm (−28.5 to 58.5 on X) | top of the pistol grip, muzzle toward +X | GunMetal, Polymer, GunAccent (tan magazine) |

  Not attached to anything yet (Prompt 57).
- **`SK_LowPolyBody`** (`/Game/Art/Placeholders/Characters`), on the existing **`SK_Mannequin`** skeleton with
  **`PA_Mannequin`**, so `ABP_Unarmed` and every existing animation drive it unchanged:
  - Made from `SKM_Quinn_Simple` exported from Unreal (new tool `export_asset_fbx`) and imported into Blender: the
    armature (88 bones) was kept, Quinn's mesh dropped, and blocks built on the bones: head (+ nose, ears, a headwear
    block), neck, chest, belly, hips with a belt, upper and lower arms, hands with a thumb, upper and lower legs, feet.
    17 bones carry geometry; **every vertex is weighted 1.0 to exactly one bone** (checked: 0 vertices with another
    count or weight), so nothing needs weight painting and nothing stretches.
  - **1,524 triangles** (Quinn's LOD 0: 87,280). Six slots for re-colouring: Skin, Top, Trousers, Shoes, Gloves,
    Headwear (neutral `MI_LowPoly_Body*` defaults on the asset).
  - Its reference pose matches `SKM_Quinn_Simple` bone for bone (new `describe_ref_pose`): `root` scale 1, `pelvis`
    (0, 2.38, 98.69), `head` (0, 0.14, 162.5), the same rotations. Bounds 181.5 cm tall (Quinn 180.2).
  - **The trap that cost the most time:** exported from a metre-scale file, Blender's FBX writes the ×100 unit scale on
    the armature node. Unreal then keeps `root` at scale 100 with every other bone in metres; the mesh looks right in
    its reference pose (and its bounds are right), but every animation sets `root` back to 1 and the body shrinks to
    1.8 cm. "Apply Transform" (`bake_space_transform`) and `FBX_SCALE_ALL` didn't help (the second gave 0.9 cm bounds).
    Fix: the body file works in centimetres (Unit Scale 0.01, data ×100), so the exporter needs no scale at all.
    `Art.PlayerMesh` now checks `root` scale 1 and the animated height.
  - Updating an asset already in use goes through the new `import_mesh_file` (Interchange reimport in place). The MCP
    import refuses an existing name, and delete + import failed while the old object stayed in memory.
- **The robber** (the player, `BP_GSCharacter`, in the hub and in a run): `SK_LowPolyBody` with the robber's colour
  overrides (`MI_Robber_*`: charcoal top, dark navy trousers, black gloves, dark brown shoes) and two **worn props, not
  part of the mesh**, so the body stays one shared mesh for every character:
  - `SM_SkiMask` (242 triangles): black, crown over the head, a strip round the sides and back, a chin piece with a
    nose, a neck cuff, a thin red trim; only the eyes show through a slit. On the `head` bone.
  - `SM_LootBag` (308 triangles): a tan sack on the back with a tie, two dark straps over the shoulders, and a green
    "$" with a faint glow. On `spine_04`.
  - Robber total: 2,074 triangles (body + mask + bag).
  - **`Core/GSMeshAttachment.*`** (new): `FGSMeshAttachment` (Mesh, Bone, `bModeledInMeshSpace`, Offset, Materials)
    and `GSMeshAttachments::Apply`. `AGSCharacter::MeshAttachments` (set on BP_GSCharacter) builds one static mesh
    component per entry in `OnConstruction`: no collision, no overlaps, no navigation effect, created by the
    construction script. With `bModeledInMeshSpace` the prop keeps the mesh's own axes at the bone's joint in the
    reference pose and then moves rigidly with the bone, so a prop modelled around the body in Blender fits without
    any hand-tuned offset (both props have offset 0). `GetMeshAttachmentComponents()` for tests. The cops can use the
    same list for caps and batons (Prompt 57; enemies don't use it yet).
- **New MCP tools** (`BanditBallerTools`, editor): `export_asset_fbx(asset_path, file_path)` (skeletal or static mesh,
  LOD 0, into the project folder), `import_mesh_file(file_path, destination_path, asset_name)` (Unreal's default
  importer, Interchange in 5.8; replaces an existing asset in place), `describe_ref_pose(mesh_path, bones, max_bones)`
  (`UGSDebugLibrary::DescribeRefPose`) and `console_command(command)` (runs in PIE or the editor world; much faster than
  typing into the Cmd box).
- **New debug execs** on the controller: `GSAim 1|0`, `GSSwapShoulder`, `GSRun <seconds>` (MCP can't hold keys).
- **Checks in PIE** (town and hub, screenshots with `shot` / `shot showui`):

  | Check | Result |
  |---|---|
  | Right shoulder, hip fire, level / looking up / looking down ~50° | Crosshair clear. The masked head comes within ~50 px when looking up; the bag never comes near it. |
  | Right shoulder, aiming down sights | Clear; the robber and bag on the left third. |
  | Left shoulder, hip fire and aiming down sights | Clear; the robber on the right. (A shot taken during the 1 s shoulder blend shows the body crossing the centre, as before.) |
  | Rifle and pistol | Both sit in the right hand as before (`hand_r`, unchanged weapon transforms); both fire (30 → 29, 12 → 11). They are still the engine-cube placeholders. |
  | Run, jump, slide, dash | All play with the existing animations; the blocks stay together at the joints (small gaps at bent knees and elbows). The slide plays the run pose (there is no slide animation), as before. |
  | Floating Gun (2 guns) and Floating Shields (3) | Same positions as before: the guns above the shoulders, the shields at chest height; neither collides with the bag. Shields orbit through the view as before. |
  | Death | The ragdoll (`PA_Mannequin`) falls; the mask and the bag stay on their bones. |
  | Hub | The robber under the hub's warm light. |

- **Frame time** (`gs.Perf 5`, town, PlayerStart, round paused, no enemies, 120 fps cap): before (Quinn, its own
  session) 8.33 ms, game 2.46, render 2.76, GPU 2.66; after (the robber) 8.33 ms, game 2.57, render 2.83, GPU 2.64. A/B
  in that same session with Quinn swapped back in: 8.37 ms, game 2.66, render 2.87, GPU 2.71. The difference is noise:
  one character's triangles don't show at this scale.
- **Tests:** new `Art.PlayerMesh` (see the test table). No existing test named the old player mesh, so none changed.
- **Fixed along the way:** the export tool first lowercased the folders it created (`art/export/reference`); fixed, and
  the folder renamed back to `Art`. A "save all dirty" call had saved `L_Hub_Graybox` while test actors were placed
  in it; the map was restored from git (no change to the hub).
- **Full suite:** 64 tests, all passing, in 161.0 s.

### Prompt 57 — Rename the enemies: Beat Cop and Patrol Officer
The two enemy types get their cop names everywhere and cop models in Blender. Nothing about how they play changed:
health, speed, damage, attacks, AI, cash, XP and wave contents are as before.
- **Old names → new names** (entries before this one keep the old names): MeleeBandit → **Beat Cop** (`BeatCop`),
  RangedBandit → **Patrol Officer** (`PatrolOfficer`), BanditCarbine → `PatrolCarbine`, "bandit(s)" → cop(s).
- **Assets renamed** (MCP `AssetTools.move`; every referencer re-saved, no redirectors left on disk):

  | Old | New |
  |---|---|
  | `Enemies/DA_Enemy_MeleeBandit`, `DA_Enemy_RangedBandit` | `DA_Enemy_BeatCop`, `DA_Enemy_PatrolOfficer` |
  | `Enemies/BP_Enemy_MeleeBandit`, `BP_Enemy_RangedBandit` | `BP_Enemy_BeatCop`, `BP_Enemy_PatrolOfficer` |
  | `Enemies/DA_EnemyAbilities_MeleeBandit`, `_RangedBandit` | `DA_EnemyAbilities_BeatCop`, `_PatrolOfficer` |
  | `Enemies/ST_MeleeBandit`, `ST_RangedBandit` | `ST_BeatCop`, `ST_PatrolOfficer` |
  | `Materials/M_Enemy_MeleeBandit`, `M_Enemy_RangedBandit` | `M_Enemy_BeatCop`, `M_Enemy_PatrolOfficer` |
  | `Weapons/DA_BanditCarbine` | `DA_PatrolCarbine` |

  - DT_Waves (rounds 1–5) and the DA_WaveSettings pool follow through their references; their contents are unchanged.
  - `DisplayName`: "Beat Cop", "Patrol Officer", "Patrol Carbine".
- **Code and text:** the StateTree builder's default paths (`ST_BeatCop`, `ST_PatrolOfficer`), the `gs.Spawn` help
  (`gs.Spawn BeatCop 10`), `UGSDebugLibrary` lookups and comments, the wave log's composition ("20 BeatCop, 10
  PatrolOfficer"), run-stats kill types (`BeatCop`, `PatrolOfficer`, from the asset names), the MCP toolset's
  `spawn_enemies` docs, and in the tests every name, helper (`SpawnToughCop`, `SpawnFrozenCop`, …), check text and
  comment. No old name is kept as an alias: `gs.Spawn MeleeBandit` now finds nothing.
- **What is left named "Bandit"** (searched in `Source`, `Config`, `Content/Python` and the asset names): only the
  project name. That is the module and `BanditBaller.h`, `LogBanditBaller`, the template classes
  `ABanditBallerCharacter` / `GameMode` / `PlayerController` (`AGSPlayerController` derives from the last), the
  `/Game/BanditBaller` content folder, the `banditballer_toolset` Python package and the `BanditBaller.` test prefix.
- **`UGSEnemyData` look fields** (for every later enemy type too):
  - `SlotMaterials`: a material per body slot, by slot name (Skin, Top, Trousers, Shoes, Gloves, Headwear).
  - `BodyMaterial` stays as the fallback for a slot without an entry (both cops leave it empty now).
  - `MeshAttachments`: props as `FGSMeshAttachment`, the struct the player uses.
- **`AGSEnemyCharacter`:** one dynamic material per slot (the slot's entry, else the fallback), so `TelegraphAmount`
  reaches every slot; props through `GSMeshAttachments::Apply` (no collision). Test getters
  `GetMeshAttachmentComponents`, `GetWeaponMeshComponent`, `GetAimLaserComponent`, `GetBodyMaterials`, `IsTelegraphing`.
- **`M_LowPoly`:** new `TelegraphColor` (6, 4.5, 0.5, the old enemy materials' colour) × `TelegraphAmount` (0) added to
  its emissive, so the wind-up glow shows on the low-poly body.
- **The look** (both on `SK_LowPolyBody` with `ABP_Unarmed`, in place of the mannequins):

  | | Beat Cop | Patrol Officer |
  |---|---|---|
  | Top | `MI_BeatCop_Top` navy (0.03, 0.07, 0.30) | `MI_PatrolOfficer_Top` light blue (0.30, 0.50, 0.85) |
  | Trousers | `MI_BeatCop_Trousers` navy (0.022, 0.045, 0.19) | `MI_PatrolOfficer_Trousers` near black (0.02, 0.028, 0.07) |
  | Skin, hands (Gloves slot) | `MI_LowPoly_BodySkin` | the same |
  | Shoes, hair (Headwear slot) | `MI_LowPoly_BodyShoes`, `MI_LowPoly_BodyHeadwear` | the same |
  | Props | `SM_PoliceCap` on `head`, `SM_PoliceBaton` on `hand_r` | `SM_PoliceCap` on `head` |
  | Gun | none | `SM_PatrolCarbine` from `DA_PatrolCarbine.Mesh` (no second attachment) |

  - The robber is charcoal and near black with a black ski mask and a tan bag; the cops are clearly blue with skin
    faces and caps. In PIE the Patrol Officer read as a light-blue shirt under a cap at about 17 m, and the Beat Cop as
    an all-blue uniform.
  - **The cap was re-placed around the head** in `LowPolyBody.blend` (worn-props rule), origin on the `head` joint,
    108 triangles (crown, band, visor to the front, a gold badge), and `SM_PoliceCap` was updated in place with
    `import_mesh_file` (its slots CapNavy / CapVisor / CapBadge kept their materials). It is worn with
    `bModeledInMeshSpace`, no offset.
  - The baton: `hand_r`, bone-relative, yaw 90 (like the player's rifle).
  - `DA_PatrolCarbine`: `MeshTransform` yaw 90 on `hand_r` at the grip, `MuzzleOffset` (58, 0, 3) at the barrel's end,
    so the aim laser and the muzzle effect start at the barrel.
- **Frame time with 34 enemies** (`gs.Perf 5` twice, PIE, town, god mode, round 1's 4 + `gs.Spawn` 15 + 15 around the
  player, 120 fps cap):

  | | Frame avg | p95 | Max | Game avg | Render avg | GPU avg |
  |---|---|---|---|---|---|---|
  | Before (mannequins) | 8.33 ms (120 fps) | 8.33 | 8.61 / 8.50 | 4.34 / 4.35 | 2.91 / 2.95 | 2.97 / 2.98 |
  | After (low-poly cops) | 8.33 ms (120 fps) | 8.33 | 8.42 / 8.44 | 4.93 / 4.90 | 3.09 / 3.08 | 2.85 / 2.88 |

  About +0.6 ms game thread and +0.15 ms render (two or three prop components on every cop); the GPU is slightly lower
  (1,524-triangle bodies instead of the mannequins). The frame stays at the cap.
- **Tests:** new `Enemies.CopLooks` (see the test table). Every existing test passed with only names changed (the
  rename pass above); none had its checks changed.
- **PIE check** (town, god mode): `gs.Spawn BeatCop` / `PatrolOfficer`: the Beat Cop in navy with cap and baton walked
  up and swung (its body glowed yellow during the wind-up), the Patrol Officer in light blue with cap and carbine kept
  its distance; both clearly apart from the robber.
- **Decided here, to confirm:**
  - The cap is re-placed around the head in `LowPolyBody.blend` and updated in place (it was a free-standing prop in
    `Props.blend`, unused).
  - Hands use the skin colour (cops wear no gloves); the Headwear slot (the hair block) keeps the neutral dark brown.
  - The wind-up glow is on the body slots only, not on the props, and keeps the old colour and strength.
  - `M_Enemy_BeatCop` stays as the cash materials' parent; `M_Enemy_PatrolOfficer` stays, unused.
- **Full suite:** 65 tests, all passing, in 161.6 s.

### Prompt 58 — Dodgeable enemy shots and the ranged cap
The Patrol Officer's shots are visible bolts the player can step out of, and a generated wave is at most 40% ranged.
- **Enemy shots are projectiles** (`GA_EnemyFire::FireShot`): no instant trace any more, for any enemy.
  - Each shot aims at the target's chest (`UGSEnemyData::AimHeightOffset` 35 cm above its capsule centre) where it is
    when *that* shot is fired, with no lead, plus the weapon's spread (`UGSRunRandom::VRandCone`, run stream, as before).
  - It launches a pooled `AGSProjectile` (the Floating Gun's and Razor Cards' pool) from the muzzle, flying straight at
    `UGSWeaponData::ProjectileSpeed` (2,800 cm/s on `DA_PatrolCarbine`) for up to the weapon's `Range` (60 m, so
    2.14 s).
  - Unchanged: 7 damage per shot × the enemy's Damage, the 0.4 s aim warning with the laser and the body glow, the
    4-shot burst at 360 RPM, the burst recovery and the AI's ranges.
  - `MulticastShotFired` (existing replication) now plays only the muzzle effect and the fire sound; the 0.06 s
    laser "tracer" flash along the shot is removed (it showed an instant hit).
  - `TODO(co-op)`: enemy shots are local (the projectile isn't replicated).
- **`FGSProjectileLaunch::bEnemyShot`** (new, `AGSProjectile::HandleEnemyShotHit`):
  - It hits a living player (an ASC) or world geometry (cover, walls, floors), which stops it.
  - It passes through every other pawn and anything else with an ASC (other enemies, target dummies), pickups (no
    collision), the map boundary (its own object type isn't swept) and dead players.
  - The damage is `GE_Damage` from the enemy's ASC with `Data.Damage` and the hit result, and **no critical roll**. So
    the existing damage path decides the hit in its usual order: dash invulnerability (GE_Damage blocked), a Floating
    Shield (each shot is its own hit and uses its own shield), Health, then Second Wind.
  - `ImpactSound` (new, optional) plays with the impact effect; `IsEnemyShot()` for tests.
  - A new run already releases every projectile (`UGSProjectileSubsystem::ReleaseAll` in `StartRun`), and projectiles
    tick with the world, so they stop while the game is paused.
- **`UGSWeaponData` "Projectile" section** (enemy weapons): `ProjectileSpeed`, `ProjectileRadius` (10 cm),
  `ProjectileMesh`, `ProjectileMaterial` (slot 0), `ProjectileScale`, `ProjectileImpactEffect` and its scale,
  `ProjectileImpactSound`.
- **The bolt** (Blender, `Art/Blender/Props.blend` → `Art/Export/Props/SM_EnemyBolt.fbx` →
  `/Game/Art/Placeholders/Weapons/SM_EnemyBolt`): a faceted six-sided head (16 cm in front of the origin) with a
  tapered tail 62 cm behind it as its short trail, 78 cm long and 11 cm wide, 24 triangles, two slots:
  - `BoltCore`: `MI_EnemyBolt_Core`, hot magenta (1, 0.06, 0.4) with emissive strength 30;
  - `BoltTrail`: `MI_EnemyBolt_Trail`, (0.9, 0.03, 0.28) with emissive strength 10.

  None of the player's weapons uses magenta: the gun bullets and Lucky Coin are gold, the cards white, the tomahawk
  grey, the dynamite red, the fire orange, the orbs blue and green. In PIE the bolts read clearly against the floor and
  sky. Impact: the Niagara `DirectionalBurstLightweight` template at ×0.15 (a small flash; `RadialBurst` was tried at
  ×0.2 and ×0.06 and stayed a big spark fountain on the player). Sounds (reused, editor content): `VR_click2_Cue` on
  firing (the carbine had none) and `VR_click1_Cue` on impact.
- **The ranged cap:**
  - `UGSEnemyData::bRanged` (true on `DA_Enemy_PatrolOfficer`; every later ranged type sets it) and
    `UGSWaveSettings::MaxRangedShare` 0.4 (class default; `DA_WaveSettings` uses it).
  - `UGSWaveDirector::PurchaseWave(…, MaxRangedShare)`: a ranged pick is allowed only while (ranged + 1) ≤ share ×
    (count + 1); otherwise the pick is among the other affordable types, so the budget the wave can't spend on ranged
    enemies goes to them and the wave never ends above the share. `MaxRangedShare` 1 = the old purchase exactly.
    `GetRangedShare` (new). The `[wave]` start line of a generated wave adds "N% ranged (cap 40%)".
  - DT_Waves rows are not capped. Their ranged share: Round 1 0% (4 Beat Cops), Round 2 17% (5 + 1), Round 3 25%
    (6 + 2), Round 4 30% (7 + 3), Round 5 31% (9 + 4).
- **Generated waves, rounds 6–15, before and after the cap** (the same purchase with seed 5801, no cap vs 40%):

  | Round (budget) | Before | After |
  |---|---|---|
  | 6 (20) | 8 Beat Cops, 6 Patrol Officers (43%) | 10, 5 (33%) |
  | 7 (22.5) | 8, 7 (47%) | 10, 6 (38%) |
  | 8 (25) | 9, 8 (47%) | 11, 7 (39%) |
  | 9 (27.5) | 9, 9 (50%) | 13, 7 (35%) |
  | 10 (30) | 10, 10 (50%) | 14, 8 (36%) |
  | 11 (32.5) | 10, 11 (52%) | 14, 9 (39%) |
  | 12 (35) | 11, 12 (52%) | 15, 10 (40%) |
  | 13 (37.5) | 13, 12 (48%) | 17, 10 (37%) |
  | 14 (40) | 12, 14 (54%) | 20, 10 (33%) |
  | 15 (42.5) | 14, 14 (50%) | 20, 11 (35%) |

  A Beat Cop costs 1 and a Patrol Officer 2, so the same budget now buys **more enemies** (round 10: 22 instead of 20;
  round 14: 30 instead of 26). Over rounds 6–30 and 10 seeds the highest share was 40%.
- **Flight time** (measured in `Enemies.DodgeableShots`, game time, muzzle to the player's capsule):

  | Distance | Shot arrives after | A walking player (900 cm/s) moves |
  |---|---|---|
  | 15 m | 0.51 s | 4.6 m |
  | 20 m | 0.69 s | 6.2 m |
  | 25 m | 0.87 s | 7.8 m |

- **Frame time with 12 Patrol Officers firing** (PIE, town, god mode, round paused, `gs.Spawn PatrolOfficer 12`, all
  15–21 m out and bursting, `gs.Perf 5` twice, 120 fps cap): frame 8.34 ms (120 fps) both times, p95 8.33, max 9.30 /
  11.08; game 4.48 / 4.18, render 3.49 / 3.35, GPU 2.95 / 3.00. The bolts cost nothing visible at this count.
- **Tests:**
  - New `Enemies.DodgeableShots` and `Round.RangedCap` (see the test table).
  - **No test that assumed instant shots needed a change.** `Upgrades.FloatingShield` (a Patrol Officer's burst blocked)
    already waits for the block and then 2 s for the rest of the burst; `Map.Boundary`'s "enemy shots pass through"
    trace still checks `GetShotObjectQueryParams`, which the aim laser uses, and the bolt sweeps the same object types.
  - **Changed: `Run.GameOver`.** Not because of the shots: the run's seed is random, and in one full-suite run the
    level-up card the test always picked (choice 0) was a Floating Shield, which blocked the test's killing blow (the
    same flake `Run.NewRunResets` had in Prompt 42). It now picks a card that can't stop a killing blow (not Floating
    Shield or Second Wind), as `Run.NewRunResets` does. Everything it checks is unchanged.
  - `Upgrades.LoadedDice` missed its first rifle shot once right after an editor start (the known flake from Prompt
    44); it passed alone and in the next full run.
- **PIE check** (town, god mode, round paused): 12 Patrol Officers bursting at the player from 15–21 m: magenta bolts
  with their tails flying in, each burst's aim laser first, the `[shot]` log showing "fired at … 18 m away, 0.66 s to
  get there" and "hit … after 0.64 s".
- **Decided here, to confirm:**
  - The aim point is 35 cm above the capsule centre (the chest), in data (`AimHeightOffset`).
  - Enemy shots never crit (like before) and pass through target dummies as well as other enemies.
  - The shot's damage is set when it is fired (the enemy's Damage at that moment), like the player's projectiles.
  - The bolt and its trail are one mesh (opaque, emissive), not a particle trail.
  - Sounds: the carbine gets a fire sound (`VR_click2_Cue`) and the bolt an impact click; both are editor sounds.
- **Full suite:** 67 tests, all passing, in 179.7 s.

### Prompt 59 — Roll-over rounds and the breather
Rounds stay, but play no longer stops between them: the next round's enemies start arriving while the current round
still has a few left, every round pays its own bonus at its own clear, and every 10 rounds there is a 10 s breather.
- **Phases** (`EGSRoundPhase`): WaitingToStart, PreRound (only the 3 s countdown before round 1), Combat, **Breather**,
  GameOver. **RoundClear is gone.** `RoundNumber` is always the newest round.

  | From | To | When |
  |---|---|---|
  | PreRound | Combat | its 3 s timer; round 1 starts |
  | Combat | Combat (round N + 1 starts) | the newest round N has `RollOverRemaining` 3 or fewer enemies left (not yet spawned + telegraphing + alive) and at least one of its own enemies has died |
  | Combat | Breather | the newest round is a breather round (N % `BreatherEveryRounds` 10 = 0), so nothing rolls over, and every open round is cleared |
  | Breather | Combat | its `BreatherDuration` 10 s timer; round N + 1 starts |
  | any | GameOver | the player dies |

- **Several open rounds at once** (`UGSWaveDirector`, rewritten): one `FGSRoundWave` per open round, with its queue,
  counts (total / spawned / killed / lost / telegraphing), its living enemies, start time and spawn gap. Every enemy
  carries its round (`AGSEnemyCharacter::GetWaveRound`, set before it begins play). A round's leftovers stay and stay
  its own: a round clears when its own last enemy dies (`OnRoundCleared`); `OnRollOverReady` fires once per round.
  Events are sent after the director's state is consistent, so the GameMode can start the next round from inside them.
  - **Steady spawns:** each round places its enemies **one at a time**, the next one gap after the last, gap =
    `RoundSpawnWindow` 20 s ÷ wave size, kept between `MinSpawnGap` 0.25 s and `MaxSpawnGap` 2 s
    (`UGSRoundSettings::GetSpawnGap`). Older rounds go first. The alive cap (`MaxAliveEnemies` 30, unchanged) counts
    every open round together; while it is full nothing is banked: when room appears one enemy comes and the next is
    due one gap later.
  - **Removed:** `FGSWaveRow::SpawnInterval` / `SpawnBatchSize` (DT_Waves) and `UGSWaveSettings::GeneratedSpawnInterval`
    / `GeneratedBatchSize`. `UGSRoundSettings::RoundClearDuration` is removed too.
  - **Same seed, same waves:** a round's contents (its DT_Waves row or bought wave, then the shuffle) come from a stream
    made from the run seed and the round (`UGSRunRandom::MakeRoundStream`), so the waves don't depend on how fast the
    player kills or on anything else that drew from the run stream before. Spawn points, drops, crits and the AI stay
    on the run stream. `BuildRoundWave(Round, OutQueue)` gives a round's wave without starting it.
  - GameState counts: `WaveEnemiesTotal` / `Remaining` are the newest round's, `WaveEnemiesAlive` is every round's.
  - API: `StartRoundWave`, `StopAll(bDespawn)` (death: leftovers stay; `gs.Round.Set`: removed),
    `ForceClearOpenRounds(Why)` (skip, safety guard), `FindRoundWave`, `GetActiveRounds`, `GetNewestRound`,
    `IsRollOverReady`. The "current wave" getters report the newest open round (else the last finished one).
- **The round loop** (`AGSGameMode`): `StartRound(N)`, `TryRollOver` (held while `gs.Round.Pause` is on),
  `HandleRoundCleared`, `HandleSafetyTimerExpired`. `DA_RoundSettings` (`UGSRoundSettings`): PreRoundDuration 3,
  **RollOverRemaining 3, RoundSpawnWindow 20, MinSpawnGap 0.25, MaxSpawnGap 2, BreatherEveryRounds 10, BreatherDuration
  10, ClearSaveMaxWait 3** (new), CombatFallbackDuration 180 (now only the guard below). `SetRoundSettingsOverride`
  for tests.
  - **The breather:** after a breather round nothing rolls over: the run waits until every open round is cleared,
    then Breather for 10 s with nothing spawning, then the next round. It has no round number of its own (still N), no
    bonus and no stats row. The vacuum is the one at that round's clear.
  - **Safety guard:** the 180 s Combat fallback now only guards the wait before a breather. It starts when the breather
    round is down to where it would have rolled over; when it runs out, the stuck leftovers are removed and the open
    rounds clear as usual (their fast-clear bonus is usually missed).
  - Death: GameOver stops every open round (no spawns, telegraphs cancelled, leftovers stay), their stats records close
    without a clear, and no bonus is paid for them. Killing the leftovers afterwards pays nothing.
- **Per-round stats** (`UGSRunStats`): a record (`FGSRoundStats`) for every round of the run, with `bOpen`, `bCleared`,
  `ClearedAt` and its `Payout` (new). `FindRound(N)`, `GetRounds()`, `GetOpenRounds()`; `GetCurrentRound()` is the
  newest. Kills, cash, XP, health orbs and damage dealt count to **the enemy's round**: pickups carry their round
  (`AGSCashPickup::SourceRound`; `UGSCashPickupSubsystem::SetDropRound` around a kill's drops), and the awards take it.
  Enemies with no round (debug spawns) and dummies count to the newest round. **Damage taken counts to every open
  round**, so one hit while two rounds overlap costs both their no-damage bonus. Run-summary "rounds cleared" counts
  cleared rounds.
- **At a round's clear** (when its last enemy dies): the round is recorded as cleared, its bonus is worked out and
  paid as before (base $20; no damage between its start and its clear $15; fast clear $15 within 8 s + 1.5 s per enemy
  of its own start), every pickup on the ground is vacuumed, and **the profile is saved once that vacuum has landed**
  (at most `ClearSaveMaxWait` 3 s later; `GetRoundClearSaves`, `IsClearSavePending`). The `[round] Round N cleared`
  line is written with that save, so its cash and XP include the vacuum as before. Saves also happen at death and on
  quit, as before.
- **HUD** (WBP_HUD, MCP):
  - Round line: "ROUND 4", phase "COMBAT" / "BREATHER" / "PRE-ROUND", "7 enemies left · 12 alive" (the newest round's
    enemies left, every round's alive). The countdown shows before round 1 ("Round 1 in 3…") and in the breather
    ("Round 11 in 10…").
  - A short **"ROUND N"** banner (still "GET READY") when a round starts, also when it rolls over. **No ROUND CLEAR
    banner.**
  - **Round-clear pop-up** (new `RoundClearPopup` VerticalBox under the round info with `RoundClearPopupTitle` /
    `RoundClearPopupLines`): "Round 4 clear  +$50" and "Round clear +$20 · No damage +$15 · Fast clear +$15 (12 s / 23
    s)" (or "missed"), green, about 3 s (`RoundClearPopupDuration`), fading. It is bound to the new
    `UGSRunStats::OnRoundClearPaid`. It shares the banner queue: one banner or pop-up at a time, none while LEVEL UP!
    or the cards are up; a queued "ROUND N" is dropped once a newer round has started; pop-ups are never dropped.
  - Test hooks: `IsAnyBannerShowing`, `IsRoundClearPopupShowing`, `GetRoundClearPopupRound / Title / Lines`,
    `GetRoundClearPopupsShown`, `GetQueuedRoundClearPopupCount`.
- **Removed:** `UGSRoundSummaryWidget` (`UI/GSRoundSummaryWidget.*`), `WBP_RoundSummary` and
  `AGSPlayerController::RoundSummaryWidgetClass` / `GetRoundSummaryWidget` (BP_GSPlayerController re-saved).
- **Debug:**
  - `gs.Round.Skip`: PreRound → Combat; in Combat it removes what is left of every open round, so each clears now
    (bonus, vacuum, save) and the run moves on (the next round, or the breather); in the breather it starts the next
    round.
  - `gs.Round.Set N`: stops every open round without a bonus (leftovers removed), then round N's 3 s countdown.
  - `gs.Round.Pause 1`: freezes the phase timer and the safety guard and holds the roll-over.
  - `gs.Debug.Round 1` adds the open rounds (each with its enemies left / alive and "ready"), the roll-over point, the
    breather rule, the safety guard and "PAUSED".
- **Numbers** (`Round.RollOverPace`, game time; `gs.KillAll` once a game second from round 1's Combat):
  - **Empty time between rounds 1–6:** before, 7.75 s each (RoundClear 4 s + PreRound 3 s + the 0.75 s telegraph,
    from the settings). After, **0 s**: in every pair the next round's first enemy was on the field 4.3–5.3 s before
    the round before it cleared.

    | Rounds | Empty before | Empty after | Next round's first enemy arrived before the clear by |
    |---|---|---|---|
    | 1–2 | 7.75 s | 0 s | 5.26 s |
    | 2–3 | 7.75 s | 0 s | 5.25 s |
    | 3–4 | 7.75 s | 0 s | 5.25 s |
    | 4–5 | 7.75 s | 0 s | 5.25 s |
    | 5–6 | 7.75 s | 0 s | 4.25 s |

  - **Time to reach round 10** with `gs.KillAll` once a second: **109.1 s** after round 1's Combat started.
  - **Arrival vs the fast-clear limit, rounds 1–20** (last enemy on the field after the round starts =
    (size − 1) × gap + 0.75 s; rounds 1–8 measured, the same to 0.1 s; rounds 9–20 from the wave sizes of seed 5903):
    **no round's limit is shorter than its arrival time** (limit not changed).

    | Round | Size | Gap | Last arrives | Fast-clear limit |
    |---|---|---|---|---|
    | 1 | 4 | 2.00 s | 6.8 s | 14.0 s |
    | 2 | 6 | 2.00 s | 10.8 s | 17.0 s |
    | 3 | 8 | 2.00 s | 14.8 s | 20.0 s |
    | 4 | 10 | 2.00 s | 18.8 s | 23.0 s |
    | 5 | 13 | 1.54 s | 19.2 s | 27.5 s |
    | 6 | 16 | 1.25 s | 19.5 s | 32.0 s |
    | 7 | 16 | 1.25 s | 19.5 s | 32.0 s |
    | 8 | 19 | 1.05 s | 19.7 s | 36.5 s |
    | 9 | 20 | 1.00 s | 19.8 s | 38.0 s |
    | 10 | 22 | 0.91 s | 19.8 s | 41.0 s |
    | 11 | 24 | 0.83 s | 19.9 s | 44.0 s |
    | 12 | 27 | 0.74 s | 20.0 s | 48.5 s |
    | 13 | 28 | 0.71 s | 20.0 s | 50.0 s |
    | 14 | 29 | 0.69 s | 20.1 s | 51.5 s |
    | 15 | 32 | 0.62 s | 20.1 s | 56.0 s |
    | 16 | 33 | 0.61 s | 20.1 s | 57.5 s |
    | 17 | 35 | 0.57 s | 20.2 s | 60.5 s |
    | 18 | 37 | 0.54 s | 20.2 s | 63.5 s |
    | 19 | 39 | 0.51 s | 20.2 s | 66.5 s |
    | 20 | 40 | 0.50 s | 20.2 s | 68.0 s |

    The closest is round 4 (18.8 s against 23 s). From round 5 on every round arrives in about 20 s while the limit
    grows by 1.5 s per enemy, so the fast-clear bonus gets easier with the round (a balance note, not changed).
- **Tests:**
  - New `Round.RollOver`, `Round.Breather`, `Round.RollOverPace` (see the test table). The same-seed waves check was
    added to `Run.SameSeedSameRun`.
  - **Changed, because the new round flow made them untrue** (what each checks is otherwise unchanged):
    - `Round.PhaseLoop`: no RoundClear phase; a skip clears round 1 and round 2 starts in Combat with no countdown;
      round 10's clear → Breather → its timer → round 11 (was: RoundClear timer → PreRound).
    - `Round.WaveDirector`: runs with RollOverRemaining 0 (a settings copy) so round 1's wave is checked alone; "round
      1 cleared" by its record instead of "phase is RoundClear"; the skip clears round 2 and round 3 starts (was: the
      wave stops and the counts reset).
    - `Round.ClearBonus`: the RoundClear summary panel is gone, so it checks the HUD pop-up and each round's record and
      payout; one round at a time (RollOverRemaining 0); "RoundClear from PreRound pays nothing" became "`gs.Round.Set`
      stops an open round without a bonus"; round 9 instead of 10 for "pays the same as round 1" (10 is a breather
      round now).
    - `UI.RoundHUD`: no ROUND CLEAR banner: checks that it never shows and that round 2's pop-up does; the enemies line
      has "· N alive"; round 3 rolls in during round 2 (no countdown); the stale-banner check uses ROUND 4 (two skips
      while the cards are up) instead of ROUND CLEAR; the overlap check covers pop-ups too; XPGain 0 after the forced
      level-up (the skips' vacuums would level up again and hold the queue).
    - `Profile.PermanentCash`: saved at the clear (nothing on the ground, so at once), counted by
      `GetRoundClearSaves` (was: saved when RoundClear ended).
    - `Run.GameOver`: round 1 cleared by a skip, round 2 starts when the round timer is unpaused (was: RoundClear, then
      PreRound); "no spawns after death" compares the spawned count with the one at death (the stopped round keeps its
      count now).
    - `Run.SeedAndStats` (comment only), `Progression.LevelUpRewards` ("RoundClear works the same" became "right after
      a round's clear"), `Economy.CashPickups`, `Economy.XPOrbs`, `Economy.KillCombo`, `Economy.HealthOrbs` (they
      entered RoundClear only for its vacuum; they call the vacuum directly now), `Round.RangedCap` (`StopWave` →
      `StopAll`).
- **PIE check** (hub → `gs.Market.Return`, god mode, `gs.KillAll` every few seconds): round 2 started while round 1
  still had enemies, round 3 while round 2 did; "Round 1 clear bonus: $50 … cleared in 13.6 s of 14.0 s", then "[round]
  Round 1 cleared: … $46 collected + $50 bonus, 40 XP" and "Saved slot GSProfile (RoundClear)". The HUD showed "ROUND 3 /
  COMBAT / 6 enemies left · 0 alive" and the fading "Round 2 clear +$50 / Round clear +$20 · No damage +$15 · Fast
  clear +$15 (11 s / 17 s)" pop-up under it.
  - Found and fixed there: the `[round]` line was written at the clear, before the vacuum landed ("$0 collected"); it
    now waits for the clear's save.
- **Decided here, to confirm:**
  - The phases: PreRound only before round 1; no RoundClear; Breather after rounds 10, 20, …
  - Roll-over needs at least one of the newest round's own enemies to have died, so a round with 3 or fewer enemies
    doesn't start the next one the moment it starts.
  - The breather waits for **every** open round (older leftovers too) to be cleared.
  - The safety guard (180 s) starts once the breather round is down to where it would have rolled over, and clears the
    leftovers when it runs out.
  - Waves come from a stream per round (run seed + round), not from the run stream.
  - Enemies with no round (`gs.Spawn`) count to the newest round; enemy scaling uses the enemy's own round.
  - The save at a clear waits for its vacuum to land (at most 3 s).
  - `gs.Round.Skip` in Combat clears every open round at once (each pays its bonus); `gs.Round.Set` stops them with
    none; `gs.Round.Pause` holds the roll-over.
  - The batch and interval fields are removed (not left unused).
  - The "ROUND N" banner keeps "GET READY" as its subtitle; the pop-up shares the banner queue in its own panel.
  - `CombatFallbackDuration`'s class default is now 180 (the asset's value) instead of 60.
- **CLAUDE.md:** the run line (no RoundClear phase), "saves at each round's clear", the suite time (about 4 minutes).
- **Full suite:** 70 tests, all passing, in 249.8 s.

### Prompt 60 — One hundred enemies
Up to 100 cops alive at once at 60 fps on this PC, bigger generated waves so the cap matters, and at most 20 corpses.
Nothing about how the cops behave or look up close changed.
- **How it was measured:** PIE in the town, god mode, the round paused in PreRound, editor throttling off, `t.MaxFPS 0`
  (PIE still caps at 120 fps, so frames under 8.33 ms read 8.33). Cops were added with `spawn_enemies` (60% Beat Cops,
  40% Patrol Officers), left 12–25 s to close in and attack, then `gs.Perf 5`. "With weapons" = Barbed Wire, Dynamite ×2
  and Molotov hitting the crowd, the player's Damage at 0.01 so nobody dies and every hit still runs, XPGain 0. Each change
  is a switch in data or a cvar (below), so before and after were measured in one editor session: switched off for
  "before", on for "after", new cops spawned after each switch.
- **Before and after** (ms; frame avg / p95 / game thread avg / render avg / GPU avg):

  | Alive | Weapons | Before | After |
  |---|---|---|---|
  | 30 | none | 8.34 / 8.33 / 5.05 / 3.34 / 2.97 | 8.33 / 8.33 / 3.75 / 3.13 / 3.01 |
  | 60 | none | 8.47 / 9.17 / 7.66 / 3.65 / 3.29 | 8.34 / 8.33 / 4.83 / 3.33 / 3.32 |
  | 100 | none | 10.70 / 12.86 / 10.69 / 3.80 / 3.62 | 8.37 / 8.39 / 6.71 / 3.75 / 3.64 |
  | 30 | three area weapons | 8.45 / 8.92 / 7.50 / 4.21 / 3.04 | 8.36 / 8.36 / 6.55 / 4.20 / 3.08 |
  | 60 | three area weapons | 11.29 / 13.41 / 11.28 / 5.63 / 3.42 | 9.45 / 11.04 / 9.44 / 5.74 / 3.45 |
  | 100 | three area weapons | 15.50 / 17.71 / 15.49 / 6.56 / 3.83 | 11.97 / 14.18 / 11.97 / 6.85 / 3.91 |

  - The worst case (100 with weapons) went from failing 60 fps at p95 (17.7 ms) to 12.0 ms average and 14.2 ms p95: 4.7
    ms of room on average. Every case is game-thread bound; the GPU stays under 4 ms.
  - A first session in a freshly started editor read higher for the same setup (100 none 13.85 ms, 100 with weapons
    21.66 ms, GPU 6.4 ms), probably shader warm-up; only one session's numbers are compared.
- **What cost the most** (`stat dumpave`, 100 cops with weapons, before): character movement 3.4 ms; the physics bodies
  of each cop's body mesh following its animation (`UpdateKinematicBonesToAnim`) 2.1 ms; animation update and evaluation
  ~2.5 ms; ~285 live RadialBurst hit effects (Barbed Wire's, 40 cops in the ring hit every 0.5 s) ~4 ms; StateTree 0.4 ms,
  sight perception 0.3 ms.
- **The steps**, each measured at 100 cops with the three weapons (frame avg):

  | Step | Frame avg | Gain |
  |---|---|---|
  | Before | 15.50 ms | |
  | 1. Body mesh without collision while alive (its physics bodies don't follow the animation; the capsule takes every hit already) | 12.43 ms | −3.1 ms (character movement 3.4 → 1.8 ms: no more sweeps against 100 meshes; kinematic bones 2.1 → 0) |
  | 2. No pose update off screen | 12.39 ms | ~0 (the crowd is on screen, and cops behind the camera still cast shadows into view) |
  | 3. Animation update rate optimization (far bodies animate less often) | 12.31 ms | −0.1 ms (the crowd is close) |
  | 4. No overlap events on the cops' capsules | 12.20 ms | −0.1 ms |
  | 5. Pooled one-shot effects (Niagara's component pool) | 11.97 ms | −0.2 ms |

  Stopped there: 100 holds 60 fps with room. Not touched, since nothing more was needed: StateTree tick rate,
  health-bar widgets, damage numbers and pickups.
- **The switches** (`UGSEnemyData`, "Performance", all on by default; `DA_Enemy_BeatCop` / `_PatrolOfficer` use the class
  defaults): `bMeshCollisionOnlyWhenDead`, `bSkipPoseWhenOffScreen`, `bAnimUpdateRateOptimizations`,
  `bNoCapsuleOverlapEvents`. Applied in `AGSEnemyCharacter::ApplyEnemyDataVisuals`.
  - Why nothing changes: the CharacterMesh profile already ignores Visibility, so the player's shots always hit the
    capsule; projectiles and enemy bolts now stop on the capsule instead of the mesh (the capsule surrounds the body).
    Gameplay reads no bone of a cop (melee is an overlap query in front, the muzzle is the gun mesh's socket). Nothing
    listens to a cop's overlap events.
  - At death (`OnDeathStarted`) the mesh gets its pose refreshed, the Ragdoll profile, its physics state rebuilt at the
    current pose and full pose updates again, then simulates as before (`Enemies.CorpseLimit` checks the ragdoll starts
    at the cop).
- **Pooled effects:** `Core/GSEffects.*` (`GSEffects::SpawnOneShot`) spawns one-shot effects from Niagara's pool
  (`ENCPoolMethod::AutoRelease`): Barbed Wire hits, projectile impacts (Floating Gun, Razor Cards, Lucky Coin, enemy
  bolts), Tomahawk hits, Dynamite and Powder Keg blasts. Same effect, no new component each time. Cvar
  `gs.Debug.NoFXPool 1` turns the pool off (for measuring).
- **The cap and the waves** (`DA_WaveSettings`; the asset uses the class defaults, which changed): `MaxAliveEnemies` 30 →
  **100**; `BudgetPerRound` 2.5 → **5** (budget 5 + 5 × round, placeholder); DT_Waves rounds 1–5 unchanged. Enemies per
  generated round (seed 6101; "up to N alive" = if nothing dies while the round arrives, plus the 3 left from the round
  before, capped; roll-over needs the newest round down to 3, so this is the most one round brings):

  | Round | Before: enemies (budget) | up to alive | After: enemies (budget) | ranged | up to alive |
  |---|---|---|---|---|---|
  | 6 | 15 (20) | 18 | 25 (35) | 40% | 28 |
  | 7 | 16 (22.5) | 19 | 31 (40) | 29% | 34 |
  | 8 | 19 (25) | 22 | 33 (45) | 36% | 36 |
  | 9 | 20 (27.5) | 23 | 36 (50) | 39% | 39 |
  | 10 | 23 (30) | 26 | 40 (55) | 38% | 43 |
  | 11 | 23 (32.5) | 26 | 44 (60) | 36% | 47 |
  | 12 | 26 (35) | 29 | 47 (65) | 38% | 50 |
  | 13 | 27 (37.5) | 30 (cap) | 50 (70) | 40% | 53 |
  | 14 | 29 (40) | 30 (cap) | 54 (75) | 39% | 57 |
  | 15 | 31 (42.5) | 30 (cap) | 58 (80) | 38% | 61 |
  | 16 | 33 (45) | 30 (cap) | 61 (85) | 39% | 64 |
  | 17 | 34 (47.5) | 30 (cap) | 65 (90) | 38% | 68 |
  | 18 | 36 (50) | 30 (cap) | 68 (95) | 40% | 71 |
  | 19 | 38 (52.5) | 30 (cap) | 73 (100) | 37% | 76 |
  | 20 | 40 (55) | 30 (cap) | 76 (105) | 38% | 79 |

  The old cap held every round from 13 back. Now one round alone reaches 100 from round 26 (97 cops; round 27 has 100,
  round 30 111). With overlapping rounds and slow kills the cap is reached earlier: `Round.AliveCap100` had 250 cops in
  three open rounds with 100 alive and 148 waiting.
- **Corpses:** `DA_WaveSettings.MaxCorpses` 20 (0 = no limit). `UGSWaveDirector::RegisterCorpse` (called from
  `AGSEnemyCharacter::OnDeathStarted` on the server, every enemy, wave or not) keeps them oldest first and destroys the
  oldest when there are more. `CorpseLifetime` (5 s) still removes them as before. `GetCorpseCount`,
  `GetCorpsesRemovedByLimit` (tests).
- **Cash, XP and health orbs:** unchanged rules (flat per cop); bigger waves simply drop more.
- **Test speed** (every check kept; durations from the full suite, before → after):

  | Test | Before | After | How |
  |---|---|---|---|
  | `Round.RollOverPace` | 29.4 s | 11.9 s | game time ×10 instead of ×4. A report on the real pacing, so the real timers stay; it still plays rounds 1–10 and logs everything it did |
  | `Enemies.DodgeableShots` | 18.0 s | 9.2 s | game time ×2 instead of ×1: flight times are game time, a frame (~0.02 s) is well inside the 0.08 s tolerance |
  | `Round.RollOver` | 14.1 s | 5.5 s | after checking the asset's values, a settings copy with a 5 s spawn window (max gap 0.5 s); its checks read the copy |
  | `Round.Breather` | 13.0 s | 6.4 s | the same copy plus a 2.5 s breather; the asset's 10 s is checked first, the breather's length against the copy |

  The other tests' durations didn't change (the next slowest: `Upgrades.FloatingGun` 9.9 s, `UI.RoundHUD` 9.7 s,
  `Upgrades.Molotov` 8.7 s, `Round.ClearBonus` 7.3 s, `Upgrades.Dynamite` 7.2 s, `Round.WaveDirector` 6.9 s).
  **Full suite: 251.3 s (70 tests, this build, before the speed-ups) → 213.9 s (73 tests).** It was 249.8 s in Prompt 59.
- **New tests:** `Round.AliveCap100`, `Round.BiggerWaves`, `Enemies.CorpseLimit` (see the test table). Every existing
  test passed unchanged with the new cap, budget and switches (the full suite ran once before the test changes: 70 of 70).
- **Pace report with the bigger waves** (`Round.RollOverPace`): round 10 starts 117.3 s after round 1's Combat with
  `gs.KillAll` once a second (was 109.1 s); no empty time between rounds 1–6 (the next round's first cop arrives 4.3–5.3 s
  before the clear); every round's enemies arrive in about 20 s, and every fast-clear limit is longer than that (round
  20: 76 cops, limit 122 s).
- **PIE check** (town, god mode, `gs.Round.Set 27`, no weapons): round 27's 101 cops arrived over 20 s; the log said
  "alive cap 100 reached; its spawns wait for room", the HUD read "101 enemies left · 100 alive", and `gs.Perf 5` with 100
  alive: frame 8.35 ms (the 120 fps cap), p95 8.34, game 6.59, render 3.73, GPU 4.76. The crowd around the robber looked
  as before (low-poly cops, caps, batons, wind-up glow, magenta bolts).
- **Decided here, to confirm:**
  - The corpse limit destroys the oldest corpse (it doesn't fade or freeze it).
  - The corpse limit lives in `DA_WaveSettings` and counts every enemy's corpse (`gs.Spawn` ones too).
  - Projectiles and enemy bolts stop on the cop's capsule instead of its body mesh while it is alive.
- **Full suite:** 73 tests, all passing, in 213.9 s.

### Prompt 59b — Fix: no aim laser on the Patrol Officer
Written to run between Prompts 59 and 60; it ran after Prompt 60, so it keeps its number and comes after 60 here.
- **The problem:** during its 0.4 s aim the Patrol Officer showed an orange beam from its gun along its facing: the aim
  laser left over from the instant-shot days, which read as the old instant shot.
- **The fix (data only, no source change in the game):** `DA_Enemy_PatrolOfficer.AimLaserMaterial` cleared (was
  `M_EnemyLaser`). `AGSEnemyCharacter` only shows the laser for enemy data that has the material, so no beam shows at any
  point of its aim or burst. The warning before a burst is now the 0.4 s body glow alone (`TelegraphAmount`, as before).
  Aim time (0.4 s), burst (4 shots), bolts and damage are unchanged.
- **Kept:** the aim-laser code (`AimLaserComponent`, `UpdateAimLaser`, `UGSEnemyData::AimLaserMaterial`) for the Sniper
  (Prompt 65), and `M_EnemyLaser`, which the spawn telegraph markers use (`DA_WaveSettings.TelegraphMaterial`).
- **Nothing else draws a line from a Patrol Officer:**
  - `GA_EnemyFire` calls `MulticastShotFired` with no hit, so no impact effect plays there.
  - `DA_PatrolCarbine` has no `MuzzleEffect` and no `ImpactEffect` set, so only the fire sound plays at the gun.
  - The 0.06 s tracer flash was removed in Prompt 58.
  - The only other line is the `gs.Debug.Weapons` debug draw (off unless that cvar is on).
  - What the player sees is the glow, the magenta bolts and their impact bursts where they land. There is no muzzle
    flash today (a known issue).
- **Tests changed:** only `Enemies.CopLooks`. Its "the aim laser shows" check became: no AimLaserMaterial on the data,
  no laser at rest, no laser in any frame of the aim and the burst (it waits until the ranged attack has ended and checks
  the burst fired its 4 bolts), and every body slot glows during the aim. No other test expected the Patrol Officer's
  laser: `Map.Boundary` checks the shot object query (`GetShotObjectQueryParams`), not the laser. Still 73 tests.
- **PIE check** (town, god mode, round paused, `gs.Spawn PatrolOfficer 3`, `slomo 0.1`): the officers kept 14–21 m away
  and fired; screenshots during an aim and a burst showed the glowing body and a magenta bolt in the air, and no beam.
- **Full suite:** 73 tests, all passing, in 214.3 s.

### Prompt 61 — Rusher
The first of the six new enemy types: fast and weak, in packs. CLAUDE.md has the rules for every new type ("New enemy
types").
- **`DA_Enemy_Rusher`** (a copy of `DA_Enemy_BeatCop`, so the same melee StateTree `ST_BeatCop`, ability set
  `DA_EnemyAbilities_BeatCop` / `GA_MeleeAttack`, body and animations): 30 health, 780 cm/s ±10%, a 5-damage hit after a
  0.25 s wind-up (the body glows) and a 0.4 s recovery, range 170 cm, MinRound 4, SpawnCost 0.5, $5 and 5 XP (flat),
  packs of 4–6, `MaxAliveOfType` 0 (no limit). In the `DA_WaveSettings` pool. `gs.Spawn Rusher` spawns it.
- **Look:** a lean, lighter-dressed cop with no cap.
  - The shared `SK_LowPolyBody` scaled to 85% in width (`UGSEnemyData::MeshScale`, new). Its height and the capsule
    stay.
  - Colours: a light-grey athletic top (`MI_Rusher_Top`), charcoal track trousers, white trainers, bare skin hands.
  - Props made in Blender (`LowPolyBody.blend`, worn-prop routine, `/Game/Art/Placeholders/Enemies/`):
    - `SM_RusherVest` (248 triangles) on `spine_04`: a lime hi-vis vest open at the arms (`MI_Rusher_Vest`, (0.55, 1,
      0.05)) with a silver reflective band (`MI_Rusher_VestStripe`).
    - `SM_RusherHeadband` (64 triangles) on `head`: navy (`MI_Rusher_Headband`).
  - Exports in `Art/Export/Enemies/`.
  - At 20+ m the lime vest stands out from the navy Beat Cop, the light-blue Patrol Officer and the charcoal robber.
- **Packs** (`UGSEnemyData`, new, for every type): `PackMin` / `PackMax` (1 / 1 = one enemy), `PackSpread` 160 cm,
  `MaxAliveOfType` (0 = no limit), helpers `IsPackType`, `GetMinArrivalCost`.
  - **Buying:** `PurchaseWave` picks a type as before. A pack type needs room and budget for a whole PackMin pack, and its
    size is then rolled on the same stream (the round's own wave stream, so the same seed gives the same waves).
    `OutArrivalSizes` gives one entry per pick. Types without packs use the stream exactly as before.
  - **The queue in arrivals:** `BuildRoundWave` turns DT_Waves rows into arrivals (a pack type's count splits into packs
    of at most PackMax) and shuffles the arrivals instead of the enemies. With no packs this is the same shuffle as
    before, so rounds 1–3 are unchanged for every seed. `FGSRoundWave::ArrivalSizes` / `Arrivals`.
  - **Spawning:** a pack is one arrival in the steady stream. The gap is the window divided by the arrivals (no longer by
    the enemies), and there is one spawn time per arrival. It uses one spawn-ring point: the first member stands on it,
    the others evenly round it at PackSpread, projected onto the NavMesh, each with its own telegraph.
  - **Caps:** the room for an arrival is the alive cap's, and its type's `MaxAliveOfType` (counting alive and
    telegraphing wave enemies of that type). A pack cut short by either keeps its rest as the next arrival, still due,
    so it comes as soon as there is room. A wave whose next arrival has no room waits, as with the alive cap.
    `GetAliveOfType`; the `[wave]` log says which limit was reached.
- **DT_Waves:** round 4 is now 5 Beat Cops, a pack of 4 Rushers and 3 Patrol Officers (was 7 + 3); round 5 is 6 Beat
  Cops, a pack of 6 Rushers and 4 Patrol Officers (was 9 + 4). Same budget (13 and 17). Rounds 1–3 unchanged.
- **The rules for every type hold for the Rusher without special cases:**
  - Damage, kills and pay go through the usual paths.
  - Its hit only ever hits players (`GA_MeleeAttack` filters to player pawns).
  - The hit goes through dash i-frames, Floating Shield, Health and Second Wind.
  - The wind-up glow is its warning.
  - The Prompt 60 switches are on.
  - It has no one-shot effects of its own.
- **Enemies by type, rounds 1–10** (generated waves from round 6):

  | Round | Seed 6101 | Seed 6102 | Seed 6103 |
  |---|---|---|---|
  | 1 | 4 BC | 4 BC | 4 BC |
  | 2 | 5 BC, 1 PO | 5 BC, 1 PO | 5 BC, 1 PO |
  | 3 | 6 BC, 2 PO | 6 BC, 2 PO | 6 BC, 2 PO |
  | 4 | 5 BC, 4 R (1 pack), 3 PO | the same | the same |
  | 5 | 6 BC, 6 R (1 pack), 4 PO | the same | the same |
  | 6 | 10 BC, 21 R (4), 7 PO = 38 | 6 BC, 30 R (6), 7 PO = 43 | 4 BC, 50 R (10), 3 PO = 57 |
  | 7 | 3 BC, 34 R (7), 10 PO = 47 | 8 BC, 44 R (9), 5 PO = 57 | 4 BC, 48 R (9), 6 PO = 58 |
  | 8 | 3 BC, 51 R (10), 8 PO = 62 | 10 BC, 38 R (7), 8 PO = 56 | 7 BC, 40 R (8), 9 PO = 56 |
  | 9 | 9 BC, 37 R (7), 11 PO = 57 | 11 BC, 53 R (11), 6 PO = 70 | 9 BC, 46 R (9), 9 PO = 64 |
  | 10 | 14 BC, 41 R (8), 10 PO = 65 | 10 BC, 46 R (9), 11 PO = 67 | 10 BC, 61 R (13), 7 PO = 78 |

  BC = Beat Cop, R = Rusher (packs), PO = Patrol Officer. **Rushers are 55–88% of the generated waves by count** (see
  Known issues): a pick is one type at equal odds, and a Rusher pick is a pack.
- **A pack of 5 on a player who stands still:** 320 damage in 10 s (64 hits of 5; round 1, the real AI, starting 6 m
  away). A player at 100 Health lasts about 3 s.
- **Tests:**
  - New `Enemies.Rusher` (see the test table).
  - **Changed, because the Rusher made them untrue** (nothing removed or loosened):
    - `Round.WaveBudget`, `Round.RangedCap` and `Round.BiggerWaves`: "the budget left can't buy anything" compared with
      the cheapest SpawnCost (now the Rusher's 0.5). The cheapest purchase is now a whole pack (2), so they compare with
      the cheapest arrival (`GetMinArrivalCost`).
    - `Round.BiggerWaves`: DT_Waves round 4 and 5 sizes are 12 and 16 (were 10 and 13).
    - `Round.RollOver`:
      - round 5's gap is the window over its arrivals (not its enemies);
      - in the roll-over wait it kills one cop a frame instead of all. Killing a whole pack in one frame jumps past the
        "exactly 3 left" it checks; one at a time, the check is the same.
    - `Round.RollOverPace` (a report): its round-1–20 arrival table counts arrivals, and a round's last arrival is
      measured once its queue is empty (one spawn time per arrival now).
    - `Round.Breather`: the safety-guard step used RollOverRemaining 100 for "one kill makes round 20 ready". With Rusher
      packs round 20 has more than 100 cops, so it is 1000.
  - `Balance.TimeToKill` failed once in the first full run (round 1 rifle: 4 shots instead of 3, the known first-shot
    flake) and passed alone and in the next full run.
- **PIE check** (town, god mode, round paused): `gs.Spawn Rusher 5` with a Beat Cop and a Patrol Officer.
  - The Rushers reached the player within about 2 s and swung, glowing.
  - Up close: lime vest with its silver band, navy headband, light-grey top, white trainers, no cap.
  - In slow motion after a fresh spawn, a Rusher at about 20 m read clearly as a lime-vested figure next to the navy Beat
    Cops.
  - Killed Rushers ragdolled where they stood and dropped their cash and XP.
- **Decided here, to confirm:**
  - A pack is picked like any other type (equal odds per pick), which makes Rushers most of a generated wave (Known
    issues).
  - A DT_Waves row's Rusher count is one pack when it is at most PackMax (rows 4 and 5: 4 and 6).
  - Pack members: the first on the ring point, the rest evenly round it at 1.6 m; each has its own telegraph disc.
  - A pack cut short by a cap: its rest comes as soon as there is room, at a new ring point.
  - `MaxAliveOfType` counts the wave's enemies of that type (alive and telegraphing), not `gs.Spawn` ones.
  - The Rusher has no per-type limit (0).
  - The look: lime hi-vis vest, navy headband, no cap, 85% width.
- **Full suite:** 74 tests, all passing, in 221.1 s.

### Prompt 61b — Pulled-back camera
The camera sits further back and higher, with four presets to choose from by playing, a wider aim view, and a
tilt-shift setting that is off by default. The game stays third-person: the crosshair, the mouse camera, the shoulder
swap and where shots go are as before. Movement, mouse sensitivity, spread, recoil, damage, the HUD and the enemies are
unchanged.
- **Before** (`DA_PlayerMovementSettings`, the same as the class defaults): arm 350, shoulder offset (0, 60, 60), FOV
  90; aiming arm 180, FOV 65; blend speed 12.
- **Presets** (`UGSMovementSettings::CameraPresets`, `FGSCameraPreset`; the class default fills four, the asset uses
  them; `DefaultCameraPreset` 2). The old camera fields `ArmLength`, `ShoulderOffset`, `DefaultFOV`, `AimArmLength` and
  `AimFOV` moved into the presets.

  | Preset | Arm | Pivot height | FOV | Aim arm / FOV / pivot | Camera above the player's centre | Looking down to the player |
  |---|---|---|---|---|---|---|
  | 0 (the old camera) | 350 | 0 | 90 | 180 / 65 / 0 | 60 cm | 9.7° |
  | 1 | 525 | +50 | 90 | 300 / 80 / +25 | 110 cm | 11.8° |
  | 2 (default) | 700 | +100 | 90 | 300 / 80 / +50 | 160 cm | 12.9° |
  | 3 | 875 | +150 | 90 | 300 / 80 / +75 | 210 cm | 13.5° |

  - **"Higher" is the boom's pivot** (the spring arm's `TargetOffset` Z, world space), on top of the unchanged shoulder
    offset. The camera stays that much higher at every mouse pitch, the collision probe starts above low cover, and the
    player sits lower in the frame. The view still points where the mouse points: there is no fixed downward tilt (it
    would shift every aim and the pitch limits). The aim pivot is half the preset's height.
  - **One aim blend** (`AimInterpSpeed` 12) drives the arm, the FOV, the pivot height and the tilt-shift fade.
    FInterpTo is linear in its value, so preset 0 blends along the same curve as before (only FInterpTo's final snap
    differs, by under 1 mm).
  - **Console** (plain cvars, read every frame, so they apply at once in the hub and in a run):
    - `gs.Camera.Preset N` (-1 = the asset's default) switches with no blend.
    - `gs.Camera.AimArm` / `gs.Camera.AimFOV` override the aim view in any preset (0 = the preset's).
- **Shots go to what the crosshair is on**, checked from every preset, hip and aiming, at 10 m and 30 m
  (`Camera.ShotsHitCrosshair`). Found and changed:
  - **Cover the crosshair clears but the gun doesn't.** From further back and higher, the crosshair's ray passes well
    above the gun's line. 2.5 m in front of the player it is 2.27 m above the ground in preset 2 and 2.65 m in preset 3,
    while the gun's line is at about 1 m. So a crate or low wall in front of the player can stop a shot whose
    crosshair is clear of it.
    - **Fix** (GA_Fire): when the muzzle's line is blocked more than 25 cm before the aim point, and nothing is between
      the muzzle and the point where the crosshair's ray passes the player, the shot flies along the crosshair's own
      ray from there. That stretch is clear up to the aim point by construction.
    - A gun that is really behind a wall (the muzzle can't reach that point) still hits the wall.
    - Cover that also blocks the crosshair is hit as before.
    - `UGSGameplayAbility_Fire::GetShotsAlongCrosshair` / `WasLastShotAlongCrosshair` (tests); `[shot]` logs each one
      with `gs.Debug.Weapons 1`.
  - **Spread.** The spread cone started at the camera, so from 7–9 m further back the same 2° covered a much wider patch
    at the target. `Balance.TimeToKill` caught it: round 10 Beat Cop, 7 rifle shots instead of 6. The cone now starts at
    most `HipSpreadApexDistance` 350 / `AimSpreadApexDistance` 180 cm behind the player (the old arms, in the movement
    settings), so spread lands the same at any target in every preset. With preset 0 it is the camera, as before.
  - **The crosshair never rests on the player.** The camera trace ignores the player, as before. The crosshair's ray
    always passes the shoulder offset (60 cm) beside the boom's pivot, even when collision shortens the arm (only the
    arm shortens, not the shoulder offset). The closest it came to the capsule was 18 cm (preset 0, level aim), in every
    preset, hip and aiming, both shoulders, pitch −60 to +30.
  - `GSAimAt` and the tests' aim helper solve for the boom (`AGSCharacter::GetControlRotationToAim`), so one call puts
    the crosshair on a point from any preset. Aiming from the current camera spot misses once a long boom swings round.
- **Camera collision:**
  - **Cops and corpses no longer push the camera.** Cop capsules (Pawn profile) and ragdolls blocked the Camera
    channel, so a cop walking behind the player pulled the camera in. Their capsule and mesh now ignore `ECC_Camera`.
    Walls still stop the camera.
  - **Soft probe** (`SoftProbeRadius` 30 cm, `CollisionPullInSpeed` 18, `CollisionPullOutSpeed` 4, in the movement
    settings). Each frame a sphere wider than the boom's own 12 cm probe is swept from the pivot to the camera, and the
    arm eases in when it hits and back out when clear. The boom's probe still snaps the camera in when something is
    closer. Its snaps feed back into the soft arm, so when the obstacle clears the camera eases out from where it
    actually was.
  - Measured (`Camera.Presets`):
    - A wall 4 m behind in preset 2: the camera stops 3.7 m behind the player. Wall gone: on the first frame the camera
      is still 3.9 m from the pivot (of 7.05 m), and it is back to full in 1.26 s.
    - Backing into a wall at 6 m/s: at most 5 cm of pull-in per frame, never closer than 30 cm to the wall.
    - Four narrow spots next to the town's centre cover, a full camera turn at 120°/s each:
      - Preset 3: pushed in on about 70% of frames; 19 frames pulled in by more than 50 cm in one frame (largest
        1.2 m), when the boom swings behind a wall edge.
      - Preset 0: largest 39 cm.
      - Easing back out never stepped more than 0.1 cm beyond the ease in either preset.
    - The hub (a 50 × 50 m walled square): looked at in PIE from preset 2 only. The narrow-spot sweep ran in the town.
  - Tried: a 60 cm probe with pull-in 30 gave more and bigger pull-ins (largest 2 m) and touched the ground in preset 0.
    Kept 30 cm / 18.
  - The soft collision applies to preset 0 too. Its distance, height, FOV and aim view are exactly as before.
- **Tilt-shift** (`gs.Camera.TiltShift 0..1`, default 0):
  - **How:** a post-process material, `Materials/M_TiltShift` (post-process domain, after tonemapping), with one custom
    HLSL node.
    - A blur mask that is 1 at the top and bottom edges and fades to 0 at `TopBandEnd` (0.25 of the screen height) and
      `BottomBandStart` (0.78), smoothstepped.
    - A 12-tap disc blur whose radius is the mask × strength × `TiltShiftMaxBlur` (1.2% of the screen height at
      strength 1). Pixels in the sharp middle return at once.
    - Taps are mapped with `ViewportUVToSceneTextureUV` and clamped. A first version with `ViewportUVToBufferUV` left a
      coloured line along the bottom edge.
  - **Never on the HUD:** a post-process pass runs before the UI, so the HUD, the crosshair, the damage numbers and the
    screen-space health bars are never blurred.
  - **Never on the player or what the crosshair is on:** the crosshair is the screen centre, and the bands stop at 0.25
    and start at 0.55 at the earliest. Every frame the character projects the bottom corners of its mesh bounds, and the
    bottom band starts at least 3% below the lowest (`TiltShiftPlayerMargin`). Preset 2: feet at 0.83, band from 0.85.
  - **Off costs nothing:** the material instance is in the follow camera's `WeightedBlendables` only while the strength
    is above 0.001. At 0 it is removed, so there is no pass.
  - **While aiming:** strength × (1 − the aim blend), so it fades out with the aim and the pass is removed once fully
    aimed.
  - Why not depth of field: it blurs by distance, so the crosshair's target or the player could fall outside the focus,
    and it has a cost even when subtle. The band shader is cheap and keeps the middle sharp by construction.
  - At 0.15 the blur is at most about 2 px at the very top and bottom edge (at 1080p) and hard to notice. At 1.0 the
    clouds and the far top are clearly soft.
- **Frame time, 100 cops** (PIE, round 27, god mode, no weapons, `gs.Perf 5`, the editor's 120 fps cap, so frames under
  8.33 ms read 8.33):

  | Camera | Frame avg | p95 | Game avg | Render avg | GPU avg |
  |---|---|---|---|---|---|
  | Preset 0, tilt-shift 0 | 8.42 ms (119 fps) | 9.00 | 7.08 | 3.98 | 4.52 |
  | Preset 3, tilt-shift 0 | 8.43 ms (119 fps) | 8.59 | 6.89 | 3.70 | 4.45 |
  | Preset 3, tilt-shift 0.15 | 8.42 ms (119 fps) | 8.65 | 7.09 | 4.03 | 4.61 |
  | Preset 3, tilt-shift 0 (again) | 8.39 ms (119 fps) | 8.45 | 6.86 | 3.68 | 4.47 |

  - The far camera costs nothing measurable here: the 100 cops are within 25 m and on screen either way.
  - Tilt-shift at 0.15 adds about 0.15 ms of GPU and 0.3 ms of render thread (single samples, close to the noise).
- **Every preset** (tests and PIE):
  - **Floating Gun:** the 24 crosshair views (both shoulders, hip and aiming, pitch −70 to +50) in every preset, 96 in
    all; the gun stays off the crosshair (`Upgrades.FloatingGun`).
  - **Floating Shields:** orbit the player at chest height as before (they are on the character; PIE, preset 3).
  - **Damage numbers and enemy health bars:** screen space at a fixed pixel size (numbers 20 / 28 / 36 pt, bars
    90 × 10 px), so they don't shrink with distance and show at any range. At 25 m in preset 2–3 a bar is about three
    times as wide as the cop. Nothing changed.
  - **Spawn markers:** world-space discs that shrink with distance like everything else. Nothing changed.
  - **Start Run portal:** seen from 16 m in the hub. The "START RUN" text is small and faint against the sand there, as
    it was.
  - **After death:** the camera stays on the body (the pivot is on the capsule), behind the run summary.
- **Readability at 25 m** (screenshots, no model changed):
  - The Beat Cop (navy with a cap), the Patrol Officer (light blue with a cap) and the Rusher (lime vest, no cap) are
    easy to tell apart by colour in presets 2 and 3. They are 35–45 px tall in a 1293 × 787 capture (about 50–60 px at
    1080p). Preset 0 shows them about 1.6 times as tall.
  - The wind-up / aim glow is very easy to see: a glowing Patrol Officer stands out at 25 m in preset 3.
  - The magenta bolts are clear in preset 0. In presets 2–3 they weren't caught well in a still capture: small magenta
    specks at 25 m.
  - Pickups were only seen near the player, where they are large and clear. Not checked at 25 m.
- **On screen the player is closer to the crosshair** in the far presets: the shoulder offset is 60 cm whatever the
  arm, so the player is 9.7° / 6.5° / 4.9° / 3.9° to the side in presets 0–3. In preset 3 the robber's right edge comes
  within about 20 px of the crosshair in a 1293 px wide capture. It is still to one side, and the crosshair never rests
  on the player.
- **Suggestions** (not changed): a shoulder offset Y of about 80 cm for preset 2 and 90 cm for preset 3 would keep the
  player as far to the side as before. A tilt-shift of 0.4–0.6 is where it starts to read; 0.15 is barely visible. The
  pull-in snap when the camera swings behind a wall edge (presets 2–3) could be softened with a probe that looks a few
  degrees ahead of the turn, or by fading walls between the camera and the player.
- **Screenshots** in `Saved/Screenshots/Prompt61b/` (town, PlayerStart, aimed 25 m ahead at the three cops, `shot
  showui`):
  - `Preset0_Hip`, `Preset0_Aim`, `Preset1_Hip`, `Preset1_Aim`, `Preset2_Hip`, `Preset2_Aim`, `Preset3_Hip`,
    `Preset3_Aim`;
  - `Preset2_Hip_TiltShift015` and `Preset2_Hip_TiltShift100_reference` (strength 1, to see the bands);
  - `Hub_Preset2_Portal`, `Run_Preset2_Death`, `Preset3_ShieldsGunsNumbers`.
  - The cops were held in place with `slomo 0.02`. For the aim shots the aim blend was sped up in memory (not saved).
- **Tests:**
  - New `Camera.Presets`, `Camera.ShotsHitCrosshair` and `Camera.TiltShift` (see the test table).
  - Changed:
    - `Upgrades.FloatingGun`: its 24 crosshair views run in each of the four presets. It waits for the gun to settle at
      its rest point instead of a fixed 0.5 s: the camera may still be easing out from cover near the PlayerStart.
    - `Balance.TimeToKill` and `Upgrades.PiercingRounds`: their shared `AimAt` helper solves on the boom. What they
      check is unchanged.
  - Nothing was loosened. The first `Balance.TimeToKill` failure was the spread change above, fixed in the game.
- **Full suite:** 77 tests, all passing, in 324 s (`Camera.Presets` 54 s, `Camera.ShotsHitCrosshair` 29 s,
  `Upgrades.FloatingGun` 28 s).

### Prompt 61e — Camera preset 3 is the default
A small follow-up to 61b. Preset 3 (arm 875, pivot +150, aim 300 / 80 at +75) is the default camera. The four presets,
`gs.Camera.Preset`, the aim view, the shoulder offset, the camera collision and the tilt-shift (off by default) are
unchanged; the presets and the tilt-shift strength become view-menu settings later.
- **Default:** `UGSMovementSettings::DefaultCameraPreset` 2 → 3 (class default). `DA_PlayerMovementSettings` doesn't
  store it (it uses the class default), and reads 3 after the build. `gs.Camera.Preset -1` (its default) now means
  preset 3, in the hub and in a run (PIE: arm 875, pivot +150 in both).
- **The hub in preset 3** (`Camera.Presets` now does this every run, game time ×3; the town is measured the same way):

  | Where (preset 3) | Frames pushed in | One-frame pull-ins over 50 cm (largest) | Steps out beyond the ease | Inside geometry |
  |---|---|---|---|---|
  | Hub: a full turn at a corner, mid-wall and beside the portal | 248 of 360 | 13 (2.2 m) | 0.0 cm | never |
  | Town: a full turn at four narrow spots by the centre cover | 328 of 480 | 17 (3.6 m) | 0.1 cm | never |
  | Hub: walking 221 m, 1.5 m inside every wall, then round the portal at 2.5 m | 301 of 995 | 16 (1.7 m) | 0.1 cm | never |
  | Town: walking 99 m, 1.5 m out round the plaza building | 0 of 449 | 0 | 0.1 cm | never |

  - **Turning in place, the hub is no worse than the town.**
  - **Walking, the hub pushes the camera in more:** the square is a closed box. At the inside corners and along the walls
    the camera behind the player swings toward a wall. The largest pull-in (1.7 m in one frame) came while circling the
    portal, which stands 3.5 m from the south wall. Walking round the outside of a building in the town never touches
    the camera. That is the layout, not a camera difference; the camera eases back out smoothly everywhere.
  - The stalls hide the portal from parts of the square in preset 3 (the "START RUN" text still shows over them).
  - Found while building the check, not a camera fault: the boom's camera lag (speed 15) trails a walking player by up to
    about 60 cm, so a walk is measured against the boom's own lagged origin. A poll can also span two game ticks, so
    the ease-out allowance uses the game time since the last poll. Both are in the test.
  - Suggestion (not done): move the portal a few metres off the south wall, or keep the stalls out of the line from the
    arrival point to the portal.
- **Tests that expected default 2** (both in `Camera.Presets`):
  - "The default preset is 2" became "is 3"; "the preset in use is the data's default" expects 3.
  - The hub step "the default preset (2) is in use" (arm 700) became "the default preset (3)": arm 875, pivot 150.
    Then `gs.Camera.Preset 2` (700 / 100) and `0` (350 / 0) switch there, so the hub still checks a switch to another
    preset.
  - No other test depended on the default: the other camera tests set their preset.
- **Test speed** (nothing removed or loosened):

  | Test | 61b | 61e | How |
  |---|---|---|---|
  | `Camera.Presets` | 54.0 s | 38.4 s | game time ×2 for the presets, blends and walls (every blend check is against the blend's own step, so it is dt-aware), ×3 for the turns and walks; the hub walk, the hub turns and the town walk were added (about 13 s) |
  | `Camera.ShotsHitCrosshair` | 28.8 s | 14.5 s | game time ×4 (was ×2); all its waits are game time for blends and the soft collision to settle, and a shot is instant |
  | `Upgrades.FloatingGun` | 27.9 s | 13.6 s | each of its 96 crosshair views waits until the camera's aim and shoulder blends are done, the soft collision has eased and the gun hasn't moved for a frame (at least 0.25 s, at most the 1.0 s it always waited); new `AGSCharacter::GetCameraShoulderY` |
  | Full suite | 324.0 s | 279.4 s | |

- **PIE check:** the hub in preset 3 (arm 875, pivot +150; looking toward the portal over the stalls) and a run started
  from it (round 1, the Beat Cops closing in and glowing on their wind-up). Screenshots in
  `Saved/Screenshots/Prompt61e/` (`Hub_Preset3_Portal`, `Run_Preset3_Round1`).
- **Full suite:** 77 tests, all passing, in 279.4 s.

### Prompt 61c — Fix: Rusher share of a wave
Written as a fix after Prompt 61; it ran after 61e, so it comes after 61e here. Prompt 61 found the problem: the purchase
picks every unlocked type equally often, and one Rusher pick is a whole pack of 4–6. So from round 6 Rushers were 55–88%
of a generated wave by count, and round 10 had 65–78 cops instead of about 40.
- **`UGSEnemyData::MaxWaveShare`** (new, "Spawning", 0 = no limit, 0..1): a generated wave never has more than that
  share of this type, by count. `DA_Enemy_Rusher` 0.3; the Beat Cop and the Patrol Officer leave it 0. Any later type can
  use it (CLAUDE.md "New enemy types").
- **How it works** (`UGSWaveDirector::PurchaseWaveFromStream`):
  - It is the ranged cap's rule, per type, and both apply together. A type with a share can only be picked while (its
    count + n) ≤ share × (wave + n), for the n enemies the pick adds.
  - A pack is cut to fit: its rolled size can't go past what the share allows.
  - If the share leaves room for fewer than PackMin, the type isn't offered, and the budget goes to the other types.
  - With 30% and packs of 4–6, the first Rusher pack can be bought only after 10 other enemies (4 ≤ 0.3 × 14).
  - A type with no share that isn't ranged always fits, so it draws from the round's stream exactly as before. The same
    seed gives the same waves.
  - DT_Waves rows (rounds 1–5) aren't bought, so they aren't limited: round 5 is still 6 Rushers of 16 (37.5%).
  - `UGSWaveDirector::GetTypeShare` (new). The `[wave]` start line of a generated round adds each limited type's share,
    e.g. "30% ranged (cap 40%), Rusher 27% (cap 30%)".
- **Enemies by type, rounds 6–20** (Beat Cops / Rushers / Patrol Officers = total). "Before" is the same purchase from
  the same round stream with the Rusher's share at 0. Its rounds 6–10 match Prompt 61's table exactly.

  | Round | 6101 before | 6101 after | 6102 before | 6102 after | 6103 before | 6103 after |
  |---|---|---|---|---|---|---|
  | 6 | 10 / 21 / 7 = 38 | 16 / 9 / 7 = 32 | 6 / 30 / 7 = 43 | 13 / 8 / 9 = 30 | 4 / 50 / 3 = 57 | 13 / 8 / 9 = 30 |
  | 7 | 3 / 34 / 10 = 47 | 17 / 9 / 9 = 35 | 8 / 44 / 5 = 57 | 16 / 8 / 10 = 34 | 4 / 48 / 6 = 58 | 12 / 8 / 12 = 32 |
  | 8 | 3 / 51 / 8 = 62 | 13 / 8 / 14 = 35 | 10 / 38 / 8 = 56 | 16 / 9 / 12 = 37 | 7 / 40 / 9 = 56 | 18 / 9 / 11 = 38 |
  | 9 | 9 / 37 / 11 = 57 | 17 / 9 / 14 = 40 | 11 / 53 / 6 = 70 | 20 / 12 / 12 = 44 | 9 / 46 / 9 = 64 | 16 / 12 / 14 = 42 |
  | 10 | 14 / 41 / 10 = 65 | 22 / 10 / 14 = 46 | 10 / 46 / 11 = 67 | 20 / 9 / 15 = 44 | 10 / 61 / 7 = 78 | 17 / 12 / 16 = 45 |
  | 11 | 8 / 68 / 9 = 85 | 22 / 12 / 16 = 50 | 14 / 56 / 9 = 79 | 19 / 13 / 17 = 49 | 8 / 71 / 8 = 87 | 18 / 12 / 18 = 48 |
  | 12 | 15 / 43 / 14 = 72 | 23 / 16 / 17 = 56 | 16 / 50 / 12 = 78 | 20 / 13 / 19 = 52 | 14 / 65 / 9 = 88 | 25 / 12 / 17 = 54 |
  | 13 | 10 / 76 / 11 = 97 | 25 / 17 / 18 = 60 | 13 / 61 / 13 = 87 | 21 / 13 / 21 = 55 | 23 / 26 / 17 = 66 | 27 / 14 / 18 = 59 |
  | 14 | 16 / 69 / 12 = 97 | 29 / 16 / 19 = 64 | 14 / 94 / 7 = 115 | 22 / 17 / 22 = 61 | 13 / 87 / 9 = 109 | 30 / 17 / 18 = 65 |
  | 15 | 9 / 78 / 16 = 103 | 23 / 17 / 24 = 64 | 17 / 74 / 13 = 104 | 30 / 16 / 21 = 67 | 13 / 89 / 11 = 113 | 27 / 18 / 22 = 67 |
  | 16 | 12 / 113 / 8 = 133 | 23 / 20 / 26 = 69 | 17 / 63 / 18 = 98 | 31 / 20 / 22 = 73 | 18 / 94 / 10 = 122 | 30 / 18 / 23 = 71 |
  | 17 | 15 / 106 / 11 = 132 | 27 / 22 / 26 = 75 | 9 / 97 / 16 = 122 | 26 / 20 / 27 = 73 | 17 / 78 / 17 = 112 | 37 / 22 / 21 = 80 |
  | 18 | 14 / 78 / 21 = 113 | 30 / 22 / 27 = 79 | 15 / 107 / 13 = 135 | 30 / 21 / 27 = 78 | 17 / 100 / 14 = 131 | 27 / 20 / 29 = 76 |
  | 19 | 26 / 84 / 16 = 126 | 37 / 21 / 26 = 84 | 20 / 79 / 20 = 119 | 40 / 23 / 24 = 87 | 16 / 79 / 22 = 117 | 30 / 24 / 29 = 83 |
  | 20 | 19 / 104 / 17 = 140 | 38 / 26 / 27 = 91 | 22 / 94 / 18 = 134 | 30 / 25 / 31 = 86 | 19 / 96 / 19 = 134 | 36 / 22 / 29 = 87 |
  | 6–20 | 1,367 | 880 | 1,364 | 870 | 1,392 | 877 |

  - Rounds 6–20 have about 36% fewer cops (880 instead of 1,367 for seed 6101). Round 10 has 44–46 instead of 65–78.
  - Rushers went from 55–88% of a wave to 20–30%. The budget they no longer take goes to Beat Cops and Patrol Officers,
    so every round now has more of both. Round 20 has 30–38 Beat Cops (was 19–22) and 27–31 Patrol Officers (was 17–19),
    and its ranged share is 30–36% (was 12–14%).
  - Over rounds 6–30 and 10 seeds the highest Rusher share was 29.9%. With the share at 0, every one of those 250 waves
    was above 30% and the highest was 88.9%.
- **Tests:**
  - New `Round.TypeShareCap` (see the test table).
  - **No existing test needed a change.** Each test that checks a wave still holds with the new mix:
    - `Enemies.Rusher` still finds a Rusher pack in most waves (270 of 270; it needs over 200) and packs of 4, 5 and 6.
    - `Round.RangedCap` and `Round.BiggerWaves` check the budget rule against the cheapest arrival a non-ranged type can
      still buy. That is the Beat Cop (1), and no cap holds it back.
    - `Round.BiggerWaves` still finds every new-budget wave bigger than the old-budget one: both are bought with the share.
- **PIE check** (town, god mode, `gs.KillAll` every 5–8 s, auto-pick on after a level-up paused the game in round 3):
  - Round 6 started with "30% ranged (cap 40%), Rusher 27% (cap 30%)": 30 cops in 24 arrivals (13 Beat Cops, 8 Rushers,
    9 Patrol Officers), one arrival every 0.83 s.
  - The screenshot showed the mix: navy Beat Cops, lime-vested Rushers and light-blue Patrol Officers around the robber.
- **Decided here, to confirm:**
  - The share is checked at every pick, like the ranged cap, so a Rusher pack can't be among the first 10 enemies
    *bought*. That isn't the spawn order: arrivals are shuffled after the purchase.
  - The share is counted per type, not per group of types.
  - A pack whose rolled size would pass the share is cut down to fit (not dropped), as long as PackMin fits.
- **Full suite:** 78 tests, all passing, in 280.6 s.

### Prompt 61d — The dash is earned
A run now starts with running, the slide and one normal jump, and no dash. The Dash Charge upgrade earns it.
- **Data:** `DA_DashSettings.MaxCharges` 1 → **0** (the field's ClampMin is now 0; the class default stays 2).
  - Max charges = MaxCharges + ExtraDashCharges, as before, but no longer at least 1 (`GetMaxCharges`).
  - So the first Dash Charge pick gives the first charge: Common +1, Epic +2, Legendary +3 (whole units, no Rare). Later
    picks add charges as before.
  - Unchanged: the 3 s recharge, one charge after another; the distance; the 0.25 s invulnerability; the Move Speed
    scaling (Prompt 44b).
- **No charge:** `UGSGameplayAbility_Dash::CanActivateAbility` refuses before anything else when max charges is 0.
  - So the dash input does nothing: no dash, no i-frames, no cooldown, no sound.
  - The refusal carries no cooldown or failure tags (the test watches `AbilityFailedCallbacks`). A player who has the
    dash but used every charge still goes through the usual cooldown check.
- **HUD:** `UGSAbilityIconWidget` hides itself while its ability reports 0 max charges, and shows as before from the
  first charge.
  - It is hidden with render opacity 0, not visibility: a hidden or collapsed widget stops ticking and would never come
    back. The slide icon keeps its place.
  - New test hook `IsIconShown()`.
- **Card:** `DA_Upgrade_DashCharge.DescriptionsByOwnedStacks` (the Floating Gun's per-owned-picks text):
  - none owned: "Unlocks the dash: a quick burst in any direction, and a moment where nothing can hurt you.";
  - one or more: "Dash more times before you have to recharge." (its Description, as before).
  - The pick line ("+1 dash charge") and "Now:" are unchanged. `gs.Upgrade.List` and the `[upgrade]` grant line show the
    unlock text before the first pick.
- **Hub:** the hub has no run upgrades, so there is no dash there either (0 charges, input does nothing, icon hidden).
  The slide and the jump work there as before.
- **Unchanged:** Extra Jump (already earned through its upgrade), the slide and the normal jump. Debug and test code that
  calls `AGSCharacter::StartDash` directly (the Move Speed, Extra Jump and boundary tests) uses no charges.
- **Tests:**
  - `Upgrades.DashCharge` rewritten for the new start (see the test table).
    - Its old checks are all still there, counted from 0 instead of 1 charge.
    - New checks: a new run has 0 charges; the dash input does nothing; the icon is hidden at 0 and shown from 1; the
      card text before and after the first pick; one Common pick gives 1 charge, which dashes and recharges in 3.00 s;
      an Epic first pick gives 2 and a Legendary 3; a new run resets to 0.
  - Tests that dash with the starting charge now get one Common Dash Charge pick first. Nothing else in them changed:
    - `Abilities.DashInvulnerabilityBlocksDamage`: the grant before the dash input.
    - `Upgrades.FloatingShield`: `GrantFirstDashCharge` (checks 0 charges, grants one, checks 1) before its real dash.
  - `Checkpoint.WeaponPicksAndNewRun` doesn't dash, but checked the starting value. "A new run starts with 1 dash charge"
    became "0", and the new-run check compares with that value as before.
  - `Map.Hub` gets three new checks: no dash charges in the hub, the dash input does nothing, the icon is hidden.
  - `Upgrades.MoveSpeedSlideDash`, `Upgrades.MoveSpeedCover`, `Upgrades.ExtraJump` and `Map.Boundary` call `StartDash`
    directly and needed nothing.
- **PIE check** (town, god mode, round paused):
  - The HUD showed only SLIDE / READY. `GSPress Ability.Dash` did nothing.
  - `gs.Upgrade.List`: "Dash charges: 0 (base 0 + ExtraDashCharges 0), 0 ready" and the unlock text on Dash Charge.
  - After `gs.Upgrade.Grant DashCharge`, DASH / READY appeared next to SLIDE and the "x1 Dash Charge" icon in the
    upgrade row.
- **Decided here, to confirm:**
  - The dash icon is hidden by opacity, so its spot in the HUD stays empty until the first charge (the slide icon
    doesn't move).
  - "Has the dash" is the same as "owns a Dash Charge pick", since the run starts with 0. A card shows the unlock text
    exactly while none is owned.
  - `DA_DashSettings`' class default stays 2. Only the asset is 0.
- **Full suite:** 78 tests, all passing, in 285.2 s.

### Prompt 61f — Crowd test: light cops
A test, not the final system: a very light kind of cop, to measure how many this PC can run at 60 fps (p95 ≤ 16.7 ms).
The goal is 3,000 on screen. Today's enemies, rounds, weapons and tests are unchanged. Parts run: 500, 2,000 and 3,000
(the user skipped 1,000). **3,000 passes with room to spare.**
- **Why not the real enemy:** each `AGSEnemyCharacter` is a full character (movement component, StateTree, ASC,
  skeletal mesh); 100 cost about 8.4 ms.
- **Approach (plan approved):** one manager with flat arrays, a flow field and instanced static meshes with a vertex
  animation texture (VAT).
  - Not Mass: MassCrowd moves along ZoneGraph lanes (sidewalk pedestrians), not toward one player across open ground,
    and its drawing is ISM + VAT anyway.
  - Not the instanced skinned mesh: it is built around Anim Banks and Nanite skinning, and it is newer. Every vertex of
    our body is on one bone, so VAT in bone mode with one influence is the cheapest skinning there is.
- **`UGSCrowdSubsystem`** (`AI/Crowd/`, a tickable world subsystem that ticks only while it has cops; `TODO(co-op)`:
  single-player only):
  - **Data:** positions, velocities, speeds, yaws and animation offsets in arrays. There is no actor per cop.
  - **Walkable grid:** 1 m cells over the map boundary (300 × 300 = 90,000 cells, 83,415 walkable in the town), built
    once per map on first use (127–132 ms).
    - A cell is blocked if WorldStatic / WorldDynamic geometry (not pawns) is within the cop radius (35 cm) of any
      point of the cell, between 30 and 170 cm above the ground.
    - The ground height per cell comes from a trace down.
  - **Flow field:** a bucket-queue Dijkstra (10 / 14 costs, no corner cutting) from the player's cell, over the whole
    grid. It is rebuilt when the player changes cell (at most every 0.1 s) and every 0.5 s. A cop steps toward its
    cheapest neighbour cell, and straight at the player inside 3 m.
  - **Each frame, single-threaded, sub-stepped only on long frames:**
    - A counting-sort spatial hash on the same grid.
    - The velocity turns toward the flow direction (3,000 cm/s²); the part of it toward a neighbour within 77 cm or
      toward the player is removed.
    - Overlaps under 70 cm are pushed apart, half each.
    - A move never enters a blocked cell (it slides along one axis).
    - Height from the cell; the body turns toward the velocity (720°/s).
  - **Touch damage:** a cop within 1 m (flat) of the player hits for 12, at most once every 0.5 s for the whole crowd.
    It is GE_Damage from the player's own ASC, so god mode, dash i-frames, shields and Second Wind apply as for any hit.
  - **Speed:** the Beat Cop's (`DA_Enemy_BeatCop`: 520 cm/s ±15%).
  - **Spawning:** spawn points come from a stream derived from the run seed; the run stream itself is untouched.
- **`UGSCrowdSettings` → `Data/DA_CrowdSettings`**, set on BP_GSGameMode (`AGSGameMode::CrowdSettings`, the only change
  to existing gameplay code). It holds every number above, the mesh, the frames of the run loop and GE_Damage.
- **The look** (`/Game/Art/Placeholders/Enemies/Crowd/`):
  - **`SK_CrowdBeatCop`** (`Art/Blender/CrowdBeatCop.blend`, a copy of LowPolyBody.blend's body; LowPolyBody.blend
    itself is untouched): `SK_LowPolyBody` plus the police cap (weighted to `head`) and the baton (weighted to `hand_r`,
    placed by the hand's reference pose × the Beat Cop's yaw-90 attachment).
    - 1,772 triangles, every vertex on exactly one bone.
    - The FBX is `Art/Export/Enemies/SK_CrowdBeatCop.fbx`.
  - **The AnimToTexture plugin (Experimental) is enabled.** It converted the mesh to `SM_CrowdBeatCop` and baked
    `DA_CrowdBeatCop_VAT`:
    - bone mode, one influence, 16 bit, UV channel 1;
    - `MF_Unarmed_Jog_Fwd` at 30 fps = frames 0–53;
    - three bone textures `T_CrowdBeatCop_*`.
  - **`M_CrowdVAT`:** `M_LowPoly`'s Color / Roughness / Metallic / Emissive as material attributes, through the plugin's
    `MF_BoneAnimation`. Each instance reads TimeOffset, PlayRate, StartFrame and EndFrame from its own custom data.
  - **`MI_CrowdBeatCop_*`:** one per colour, copied from the Beat Cop's own MIs (skin, navy top and trousers, shoes,
    hair, cap navy, visor, gold badge, baton black, rubber, steel).
  - In PIE next to real Beat Cops they look the same: cap, badge, visor, baton in the right hand, the same blue.
  - Each cop plays the jog loop with its own time offset at play rate = speed / 600. Cops standing at the player keep
    jogging in place (only one loop is baked).
- **How the look was made (to redo or add a loop):**
  1. **Blender:**
     - Open `LowPolyBody.blend` and Save As `CrowdBeatCop.blend` before any change.
     - Import `Art/Export/Props/SM_PoliceBaton.fbx` (safe mode can't append from Props.blend).
     - Move the baton's vertices into mesh space by the `hand_r` reference transform × the yaw-90 attachment. The
       `hand_r` transform comes from composing `describe_ref_pose`'s local bone transforms in UE's row-vector
       FRotationMatrix convention; the composed translations matched every bone within 0.04 cm. Then mirror Y into
       Blender.
     - Duplicate the body and the cap. Give the cap a `head` group and the baton a `hand_r` group (weight 1), join them
       into the body copy, and export it with the skeletal FBX settings (CLAUDE.md, **Placeholder models**).
  2. **Import:** `SkeletalMeshTools.import_file` on `SK_Mannequin`.
     - Check it with `describe_ref_pose`: root scale 1, pelvis (0, 2.38, 98.69), hand_r (−45.47, 14.37, 105.44).
  3. **Bake** (editor Python through `py`):
     - `unreal.AnimToTextureBPLibrary.convert_skeletal_mesh_to_static_mesh(sk, path, 0)`.
     - `set_light_map_index(sm, 0, 0, False)`. The bake refuses a UV channel that the generated lightmap UVs use.
     - Create three Texture2D assets (`Texture2DFactoryNew`) and an `AnimToTextureDataAsset`: bone mode, `SIXTEEN_BITS`,
       one influence, sample rate 30, `uv_channel` 1, `auto_play`, the jog in `anim_sequences`, the three textures.
     - Run `animation_to_texture(da)`. Its `animations[0]` gives the start and end frames for `DA_CrowdSettings`.
  4. **Material:** `M_CrowdVAT` (material attributes on):
     - Color / Roughness / Metallic / EmissiveColor × EmissiveStrength → MakeMaterialAttributes →
       `/AnimToTexture/Materials/MaterialFunctions/MF_BoneAnimation` → the attributes output.
     - The function reads the auto-play frame from per-instance custom data 0–3.
     - For each MI: copy the source MI's values, then `update_material_instance_from_data_asset(da, mi)` (textures,
       bounds, frames, static switches).
     - The converted static mesh lost its slot names, so the MIs are set by index in the skeletal mesh's slot order.
- **Commands:**
  - `gs.Crowd.Test <N>` (0 removes them all) and `gs.Crowd.Stats [Seconds]`.
  - Measuring aids: `gs.Crowd.RunCircle <S> [R]`, `gs.Crowd.Look [Pitch]`, and the cvars `gs.Crowd.Shadows`
    (-1 / 0 / 1) and `gs.Crowd.Draw` (0 hides the instances; the crowd keeps moving).
- **Test** `Crowd.Test` (see the test table). Building it found one real bug and one test bug:
  - **The bug:** separation let pairs get to 49.7 cm (the minimum is 60). The no-walk-into-a-neighbour rule was applied
    to the desired velocity, and the real velocity lagged behind it. It is now applied to the real velocity.
  - **The test bug:** god mode was off while the crowd closed in, so it killed the player before the touch window.
- **How it was measured:**
  - Town, PIE in the editor viewport in immersive mode, the editor maximized: **2560 × 1392**. That is 97% of
    2560 × 1440, the most the window allows over the taskbar.
  - A separate PIE window reported no render-thread time (GRenderThreadTime is set per Slate window), so it wasn't used.
  - Screen percentage forced to 100 (`r.Editor.Viewport.OverridePIEScreenPercentage 0`, `r.ScreenPercentage 100`).
  - Frame-rate cap lifted: `t.MaxFPS 0`, `r.VSync 0`, and the editor's own tick cap. The editor caps at the
    engine's `SmoothedFrameRateRange` upper bound, 120; it was set to 1000 in memory.
  - Throttling off, camera preset 3, `gs.God 1`, round paused in PreRound. Everything was set back afterwards.
  - The player stood on the ring road (0, −83 m). The crowd was given 12–18 s to gather.
  - Each case is one 20 s `gs.Crowd.Stats` sample:
    - **standing still**, camera on the crowd (`gs.Crowd.Look -35`);
    - **running**: `gs.Crowd.RunCircle` along the ring road (an 83 m circle round the town centre, 7.5 flow-field
      rebuilds a second), the camera kept on the crowd.
  - Hardware: RTX 5070 Ti, 2560 × 1440 monitor.
- **Results** (frame: avg / p95 / worst ms; times are averages in ms):

  | Cops | Case | Shadows | fps | Frame avg / p95 / worst | Game | Render | GPU | In view | Crowd game thread (flow / separation / move / instances) |
  |---|---|---|---|---|---|---|---|---|---|
  | 500 | still | on | 137.5 | 7.27 / 7.94 / 22.33 | 2.31 | 7.26 | 6.48 | ~295 | 0.185 (0.017 / 0.119 / 0.029 / 0.019) |
  | 500 | running | on | 144.2 | 6.94 / 7.67 / 9.57 | 2.36 | 6.93 | 6.14 | ~499 | 0.191 (0.062 / 0.080 / 0.030 / 0.017) |
  | 500 | still | off | 149.8 | 6.68 / 7.45 / 23.33 | 2.29 | 6.66 | 5.87 | ~500 | 0.160 (0.016 / 0.098 / 0.027 / 0.019) |
  | 500 | running | off | 148.5 | 6.73 / 7.38 / 9.76 | 2.34 | 6.73 | 5.93 | ~497 | 0.192 (0.059 / 0.089 / 0.027 / 0.017) |
  | 500 | still, not drawn | – | 161.8 | 6.18 / 6.81 / 22.55 | 2.22 | 6.17 | 5.40 | – | 0.160 |
  | 2,000 | still | on | 125.6 | 7.96 / 8.62 / 22.28 | 3.02 | 7.95 | 7.14 | ~809 | 0.560 (0.018 / 0.387 / 0.105 / 0.047) |
  | 2,000 | running | on | 123.5 | 8.10 / 8.96 / 11.21 | 3.07 | 8.09 | 7.27 | ~1,566 | 0.453 (0.070 / 0.232 / 0.111 / 0.038) |
  | 2,000 | still | off | 129.6 | 7.71 / 8.36 / 23.66 | 2.97 | 7.69 | 6.89 | ~1,960 | 0.498 (0.019 / 0.339 / 0.094 / 0.044) |
  | 2,000 | running | off | 129.5 | 7.72 / 8.52 / 10.85 | 3.01 | 7.72 | 6.90 | ~1,747 | 0.498 (0.068 / 0.284 / 0.104 / 0.041) |
  | 2,000 | still, not drawn | – | 162.3 | 6.16 / 6.81 / 22.93 | 2.85 | 6.15 | 5.39 | – | 0.486 |
  | 3,000 | still | on | 111.6 | 8.96 / 9.58 / 13.39 | 3.47 | 8.95 | 8.13 | ~1,654 | 0.813 (0.021 / 0.571 / 0.154 / 0.065) |
  | 3,000 | running | on | 114.6 | 8.72 / 9.80 / 27.98 | 3.36 | 8.71 | 7.90 | ~2,134 | 0.651 (0.077 / 0.354 / 0.164 / 0.053) |
  | 3,000 | still | off | 121.6 | 8.23 / 8.92 / 10.65 | 3.39 | 8.22 | 7.42 | ~2,947 | 0.716 (0.019 / 0.500 / 0.136 / 0.060) |
  | 3,000 | running | off | 121.8 | 8.21 / 9.05 / 16.73 | 3.42 | 8.19 | 7.40 | ~2,519 | 0.718 (0.073 / 0.433 / 0.153 / 0.058) |
  | 3,000 | still, not drawn | – | 162.6 | 6.15 / 7.90 / 22.24 | 3.28 | 6.03 | 5.39 | – | 0.696 |

  - **Every case passes 60 fps by a wide margin.** The worst p95 is 9.80 ms (3,000, running, shadows on).
  - **Drawing the crowd** (drawn, shadows on, against not drawn, still): 1.1 ms of frame time at 500 cops, 1.8 ms at
    2,000 and 2.8 ms at 3,000. The GPU numbers move the same way (1.1 / 1.75 / 2.7 ms). That is roughly 0.9 ms per
    1,000 cops.
  - **Cop shadows** (virtual shadow maps) cost 0.25–0.75 ms at every size.
  - **The crowd's own game-thread work** is 0.19 / 0.56 / 0.81 ms (separation is the largest part).
    - A flow-field rebuild is 1.3–2.5 ms in one frame, the same at any count (it is a whole-grid search). It happens
      2 times a second standing and 7.5 times a second running.
    - Updating the instances is under 0.07 ms.
  - **The frame is render-thread bound.** With nothing drawn the editor and the town already take about 6.1 ms of
    render thread and 5.4 ms of GPU, and the frame follows the render thread.
  - **Memory:** 1.75 / 2.49 / 2.85 MB: the crowd's arrays, the grid (about 1.2 MB of it), the ISM instance data as the
    engine reports it, the mesh and the VAT textures.
  - The "worst" frames of about 22 ms in still samples happen right after `gs.Crowd.Look` or a screenshot.
    - The game thread's p95 (6–8 ms at 2,000–3,000) is inflated by the in-view count. It projects every cop every 10th
      frame and only runs while sampling.
    - Frame p95 isn't affected while drawing (render-bound). The not-drawn 3,000 sample's frame p95 of 7.90 is.
  - A first running sample at 500 was discarded: the circle wasn't centred on the ring road, and a screenshot fell in
    the window (worst frame 378 ms).
  - Screenshots: `Saved/Screenshots/Prompt61f/Part1_500_Still.png`, `Part3_2000_Still.png`, `Part4_3000_Still.png`.
- **No savings were needed or applied:** nothing missed 60 fps, so the "after" columns would equal the "before".
- **Where the limit is on this PC (an extrapolation, not measured):**
  - At 3,000 the frame is about 9 ms. Drawing grows by about 0.9 ms per 1,000 cops, and the crowd's game thread by
    about 0.27 ms per 1,000 (off the critical path while the render thread leads).
  - The crowd alone would reach 16.7 ms at roughly 10,000–11,000 cops in this town (about one per walkable cell inside
    60 m).
  - The real limit in the game will come earlier, from what this test leaves out: hits, kills, drops, damage numbers
    and health per cop.
  - The flow-field rebuild spikes (up to 2.5 ms) are the first thing to fix at larger maps (the 500 × 500 m city has
    250,000 cells).
- **To make this the real game's Beat Cops and Rushers** (suggestions, not built):
  1. **Combat against the crowd:**
     - Player traces, projectiles, Barbed Wire, blasts and the other area weapons query the crowd's spatial hash
       (a capsule test per candidate), not physics.
     - Health lives in an array, and damage is a crowd function that keeps the rules: the Damage attribute, crits,
       damage numbers.
     - A kill calls the GameMode's kill path (cash, XP orb, health orb, combo, Leech, Powder Keg) with a position
       instead of an actor.
     - GAS stays on the player.
  2. **Waves:** the wave director spawns "light" enemy types (a flag on `UGSEnemyData`) into the crowd, with their
     telegraph discs instanced too. Rusher packs work the same.
  3. **Attacks and animation:**
     - The Beat Cop's wind-up glow and melee hit per cop (the glow as a per-instance custom float on `M_CrowdVAT`).
     - More baked loops (idle, attack, death) chosen per instance.
     - Corpses frozen on a death frame and faded, no ragdoll.
  4. **Speed-ups for bigger crowds:**
     - Separation and steering with `ParallelFor`.
     - The flow field rebuilt only within about 80 m of the player, or on a worker thread.
     - Far cops updated less often, and a lower-poly LOD.
  5. **Keep the special types** (Shield, Grenadier, Heavy, Sniper, Drone) as full characters: they are few, and they
     need their own AI.
  6. **Co-op (M6):** crowd state would need replicating (quantized positions or a deterministic simulation).
- **Decided here, to confirm:**
  - 1 m cells.
  - Cops stop 70–90 cm from the player, and the player walks through them.
  - Touch damage comes from the player's own ASC.
  - The colours are per-slot MIs.
  - `AGSGameMode` gets a `CrowdSettings` property.
  - The plugin stays enabled.
  - Part 2 (1,000) was skipped at the user's request.
  - The measuring resolution was 2560 × 1392.
- **Full suite:** 79 tests, all passing, in 291.5 s.

### Prompt 61g — Crowd combat
The first of three crowd-build prompts (61g, 61h, 61i): the light cops of the crowd test can be fought. They still come
only from `gs.Crowd.Test`; rounds, waves and today's enemies are unchanged.

- **A light cop** (`UGSCrowdSubsystem`, `DA_CrowdSettings`):
  - **Health** 30, in the crowd's arrays (no ability system). One pistol shot (45) kills it.
  - **Size:** drawn at `DrawScale` 0.85 of today's cop (instance scale). The hit capsule follows the drawn body:
    radius `HitRadius` 29 cm (85% of a cop's 34), half height from the mesh bounds × 0.85 (154 cm tall).
  - **Pay:** `CashPerKill` $1 and `XPPerKill` 1.
  - **Stable ids.** Every cop has an id that is never reused, with an id → index map, so a projectile or weapon can
    hold one while other cops die.
  - **Death:**
    - The cop stops moving, touching and separating others at once.
    - At the next crowd tick it leaves the living arrays and the living instances (swap-removed in the same order).
    - It then tips over backwards (away from the player) about its feet in `DeathFallTime` 0.35 s, with its pose frozen.
    - It fades out (dithered) and sinks 25 cm until `DeathFadeTime` 1.0 s, then it is gone.
    - **There is no fall-over animation to bake, so the instance tips over and fades.**
    - The fade is a second instanced mesh with masked copies of the colours (`MI_CrowdBeatCop_*_Dying`, blend mode
      overridden to Masked) and a 5th custom float.
    - `M_CrowdVAT` got OpacityMask = DitherTemporalAA(1 − custom data 4). The living instances stay opaque.
  - Touch damage, walking through the cops and the chase are as in 61f.
- **One crowd damage function: `UGSCrowdSubsystem::DamageCop(Id, FGSCrowdHit)`**, the light cops' GE_Damage.
  - **Input:** the same numbers a GE_Damage spec gets: the amount (already × the player's Damage and the crit
    multiplier), the crit level, and the `Damage.Source.*` tag.
  - **What it does:**
    - lowers Health;
    - counts the health actually removed for damage by source and the round (`AGSGameMode::HandleCrowdDamage`);
    - shows the number;
    - at 0, kills for the player.
  - **Same hit, same result:** every weapon computes its number once (Damage, crit roll on the run stream, as before)
    and sends it either to GE_Damage (a full enemy) or to `DamageCop`.
  - **Shared helper** `Combat/GSTarget.h`:
    - `FGSTarget`: a full enemy or a crowd id;
    - `GSTargets::GatherNearest`, `GatherInSphere`, `GatherInCylinder`, `HasClearLine`, `GetCenter`, `GetVelocity`;
    - `DamageTarget`, which builds the GE_Damage spec exactly as the weapons did, or calls `DamageCop`.
- **Crowd queries** (the per-step spatial hash, rebuilt lazily after the cops move):
  - `TraceCops` (line or sphere vs capsules, nearest first, an ignore list);
  - `GatherInSphere`, `GatherInCylinder`, `GatherInRange`.
- **Every weapon against the crowd:**
  - **Guns:** `UGSGameplayAbility_Fire::TraceShot` takes the nearer of the next Visibility hit and the next light cop
    on the line. A cop uses one Pierce, as any enemy does. Walls stop the shot. `FGSShotTrace::TargetCrowdIds` is
    parallel to `TargetHits`. A cop under the crosshair is the aim point too.
  - **Projectiles** (`AGSProjectile`: Floating Gun, Razor Cards, Lucky Coin):
    - the sweep also asks `TraceCops`; whichever is nearer stops it;
    - homing on a crowd id (`HomingCrowdId`); `IgnoredCrowdIds`;
    - `OnFinished` reports the crowd id hit (the coin's bounces);
    - enemy shots ignore the crowd.
  - **Tomahawk:** every cop on its line, out (up to the first wall) and back, once per leg (`HitCopsAlong`).
  - **Areas:** Barbed Wire (cylinder), Dynamite (sphere), Molotov patches (cylinder) and Powder Keg (sphere) hit every
    light cop inside along with any full enemy.
  - **Targeting:** every weapon picks from enemies and light cops by its rule as before:
    - nearest, with a clear line where it needs one;
    - the Floating Gun's other-gun avoidance;
    - Dynamite's most-neighbours count;
    - the Molotov's nearest;
    - the Tomahawk's nearest few (now only as many as it throws, so a crowd doesn't mean a line check per cop);
    - the Dynamite and Molotov lead (`AGSLobbedThrow::AimAtTarget`).
  - The old actor getters (`GetTarget()`, `FindTarget()`, `GetLastTarget()`, `GetLastTargets()`) still return the full
    enemy, or null for a light cop. New getters (`GetAnyTarget`, `FindAnyTarget`, `GetLastAnyTarget(s)`,
    `GetLastFlipCrowdHits`) include light cops.
  - `gs.KillAll` also kills every light cop as the player's kill.
- **A kill.** `AGSGameMode::HandleEnemyKilled` now builds an `FGSKillInfo` (location, type name, round, cash, XP,
  enemy / crowd) and calls the shared `HandleKill`; `HandleCrowdKill(Location, Killer)` does the same at a position.
  - What changed in the path:
    - it takes a position instead of an actor's location;
    - cash and XP come from the info (`UGSEnemyData` for an actor, `DA_CrowdSettings` for a light cop);
    - a crowd kill drops into piles instead of pieces;
    - its health orb roll uses `DA_CrowdSettings.HealthOrbDropChance`;
    - Leech counts crowd kills;
    - a crowd kill broadcasts the new native `OnCrowdKilled(Location, Killer)` instead of `OnEnemyKilled` (a dynamic
      event with an actor; its only listener, the wave director, has nothing to do for the crowd);
    - the per-kill log line is Verbose for crowd kills;
    - `RollHealthOrbDrop` takes the chance.
  - **Everything a kill does:** combo, cash × the combo's multiplier (rounded: $1 at ×1 and ×1.25, $2 at ×1.5 and ×2),
    XP gained at pickup, the health orb roll, Leech, the Powder Keg roll, run stats (kills as `LightCop`, cash, XP and
    damage per round).
  - **Health orbs:** 2% of crowd kills (`HealthOrbDropChance` 0.02); full enemies keep 20%.
  - **Leech:** `AGSPlayerState::CountCrowdKillForLeech`, run state reset when a run starts. Every `KillsPerLeechHeal`
    (10) crowd kills apply the Leech heal once (HealthOnKill = 1 per point), with the rest of the count carried over. A
    full enemy still heals on every kill.
  - **Powder Keg chain limit** (`DA_CombatSettings.MaxChainLinks` 3, every chain):
    - the old bool became a link counter;
    - a kill made by blast link N sets off link N + 1 only up to 3, so it is the kill that starts it, then at most 3
      blasts one after another;
    - kills by the 3rd link don't roll;
    - the `[blast]` line says "link N of 3".
- **Drops in bulk** (`UGSCashPickupSubsystem::AddToPile`, `AGSCashPickup::MakePile` / `AddPileValue`):
  - A crowd kill's cash or XP goes to the nearest pile of that kind and round within `PileMergeRadius` 2 m that is on
    the ground. Otherwise it starts a new pile, dropped straight down with no scatter roll.
  - At `MaxCashPiles` / `MaxXPPiles` (300 each) it goes to the nearest pile of the kind, whatever its distance or state.
  - Nothing is lost: piles never expire.
  - Magnet, collection and the clear's vacuum work on them as on any pickup. Full enemies drop as before.
  - **Look:** cash piles use the coin look, XP piles the orb look. The scale is the look's × the cube root of the value
    (the volume grows with the value), at most `MaxPileScale` ×3 (from 27 up). Not replicated (`TODO(co-op)`).
- **Damage numbers:**
  - The HUD has its own crowd pool of `MaxDamageNumbers` 60, round robin, so the oldest goes first. It is fed by
    `AGSPlayerController::NotifyCrowdDamage`, which is local, not an RPC (`TODO(co-op)`).
  - A gun or projectile hit shows its own number and the hit marker.
  - An area attack (one Barbed Wire tick, Dynamite blast, Molotov burn or Powder Keg blast) shows one total of its
    non-critical crowd damage at its centre (`GSTargets::FAreaHitScope`). A critical hit in it still shows its own.
  - Numbers on full enemies are unchanged (the 24-entry pool).
  - Barbed Wire plays no per-cop hit effect on light cops (hundreds a tick); full enemies keep theirs.
- **`gs.Run.Seed` / a new run** also clears the crowd (`AGSGameMode::StartRun`).
- **New test `Crowd.Combat`** (see the test table). Game time ×2, about 12 s.
- **Existing tests changed** (nothing loosened):
  - `Upgrades.PowderKegChainEnds`: the chain limit made "the chain kills the whole line of 8, 8 blasts" untrue.
    - It now checks that the chain kills the first cop and the next three (3 links), not the 5th, with 3 blasts.
    - It runs at exactly 100% (one stack on a settings copy with `ChancePerStack` 1) instead of 34 stacks (102%). At
      102% a 2% double-size blast could reach two cops at once and make the count random.
    - The other checks (nothing pending, the player unhurt, Powder Keg damage recorded) are unchanged.
  - No other test needed a change: the kill path's new form, the targeting and the area loops give the same results for
    full enemies (the crit rolls happen in the same order).
- **Assets:**
  - `M_CrowdVAT` (opacity mask);
  - 11 `MI_CrowdBeatCop_*_Dying` (masked copies);
  - `DA_CrowdSettings.DyingMaterials` (the new values are class defaults).
  - Made with editor Python like 61f: rebuild `M_CrowdVAT` as before, plus PerInstanceCustomData(4) → OneMinus → the
    `/Engine/Functions/Engine_MaterialFunctions02/Utility/DitherTemporalAA` function ("Alpha Threshold") →
    MakeMaterialAttributes' OpacityMask. Then `duplicate_asset` every slot MI as `<name>_Dying` with
    `base_property_overrides` blend mode Masked, and list them in the mesh's slot order in `DyingMaterials`.
- **PIE check** (town, ring road, god mode, round paused; screenshots in `Saved/Screenshots/Prompt61g/`):
  - `gs.Crowd.Test 300`: the light cops are drawn at 85% and still animate.
  - A pistol shot showed "45" on a cop.
  - Then, granted in turn: Floating Gun, Razor Cards, Lucky Coin, Tomahawk, Barbed Wire, Dynamite, Molotov and Powder
    Keg ×10, with a walk into the crowd and a second wave of 300.
  - 366 kills, all `LightCop`. Every source dealt damage: rifle/pistol 30, Floating Gun 611, Razor Cards 255, Barbed
    Wire 4,312, Powder Keg 4,896, Dynamite 258, Lucky Coin 432, Molotov 142, Tomahawk 1,433.
  - 7 health orbs (1.9%); a 363 combo at ×2.
  - Big coin and orb piles, area totals and single numbers on screen.
  - After `gs.KillAll` in slow motion, cops lying on the ground and fading.
- **One quick reading** (orientation only; the staged measurement is 61i):
  - **Setup:** town, PIE in the editor viewport at about 1,150 × 580 (not 2560 × 1440), frame-rate cap lifted, god mode,
    camera preset 3, `gs.Crowd.Test 1000`.
  - **No weapons** (all 1,000 alive): 256 fps, frame 3.90 ms (p95 5.30), game 3.47, render 3.82, GPU 3.15. The crowd's
    own game thread took 0.30 ms (separation 0.20).
  - **Barbed Wire, Dynamite and Molotov at power 5 plus pistol taps** (8 s; the weapons killed as the crowd came in, so
    on average 663 were alive): 256 fps, frame 3.91 ms (p95 5.34, worst 9.88), game 3.70, render 3.76, GPU 3.04. The
    crowd's own game thread took 0.22 ms.
  - **What costs most:** at this small viewport, the editor and the town on the render and game threads (about 3.5 ms
    each). The weapons and kills added about 0.2 ms of game thread on average. The worst frame (9.9 ms) is likely a
    Dynamite target search (a neighbour count for every cop in range) or a big blast with its kills. Not tuned here.
- **Decided here, to confirm:**
  - The hit capsule's radius is 29 cm and its height is the drawn body's.
  - The death look is a tip-over and a dithered fade (with a 25 cm sink), not a baked animation.
  - Cash piles never expire and always use the coin look; a pile's size grows with the cube root of its value, up to
    ×3. A drop merges only into a grounded pile of its own round within 2 m, or into any pile at the cap.
  - An area attack's crowd total shows at its centre; a crit inside it shows its own number.
  - Leech counts every 10th crowd kill (not fractions of a health point).
  - Crowd cash = $1 × the combo multiplier, rounded.
  - The chain limit applies to full enemies too.
  - Crowd kills count as type `LightCop`.
  - Barbed Wire shows no per-cop hit effect on light cops.
  - A new run clears the crowd.
- **Full suite:** 80 tests, all passing, in 303 s.

### Prompt 61h — Crowd in rounds
The light cops come from the rounds now. Every round's Beat Cops and Rushers are light cops (`UGSCrowdSubsystem`). The
full enemies are the "specials" (today only the Patrol Officer). The round rules are made for thousands.

- **Two crowd types** (`DA_CrowdSettings.Types`, `FGSCrowdCopType`; index 0 = Beat Cop, 1 = Rusher):
  - Values in **Tuning values** (Crowd).
  - The single-type fields of 61f / 61g moved into the types: `Health`, `CashPerKill`, `XPPerKill`, `DrawScale`,
    `HitRadius`, `Mesh`, `Materials`, `DyingMaterials`, the loop frames. `SpeedFrom` / `FallbackSpeed` became per-type
    `Speed` / `SpeedVariance`; `TouchDamage` and `KillTypeName` are per type.
  - **The Rusher's look:** `Art/Blender/CrowdRusher.blend`, made by opening `LowPolyBody.blend` and saving it as a new
    file (LowPolyBody.blend unchanged). It is the body with `SM_RusherVest` (on `spine_04`) and `SM_RusherHeadband` (on
    `head`) merged, each vertex on one bone. Then `SK_CrowdRusher` → `SM_CrowdRusher`, baked into
    `DA_CrowdRusher_VAT` with its three textures, and 9 `MI_CrowdRusher_*` (the `MI_Rusher_*` colours) with `_Dying`
    copies. Drawn at 80%, 85% wide.
  - **The second loop:** `MM_Attack_01` (a punch; the Beat Cop's baton swings with it), baked after the run loop in
    both bakes (Beat Cop re-baked): frames 0–53 run, 54–84 attack. A cop within 1.5 m of the player and under 150 cm/s
    plays it at rate 1; it goes back to the run loop past 1.95 m or over 250 cm/s. The custom data is written only when
    the state changes.
  - **Drawing:** one living and one dying instanced mesh per type. Each cop keeps its instance index, with a reverse
    map per type, so a swap-remove keeps the arrays and the instances in step.
- **A cop's round, health and touch:**
  - Every light cop has a type and a round (0 for `gs.Spawn` / `gs.Crowd.Test` cops).
  - Health = the type's health × `DA_DifficultyCurve` health at its round; touch = the type's touch × the damage
    multiplier. A round-0 cop uses the newest round's.
  - **Touch** is still one hit for the whole crowd every 0.5 s, using the nearest touching cop's damage.
  - **A kill** (`AGSGameMode::HandleCrowdKill(Location, Killer, Round, Type)`): stats, cash and XP for the cop's own
    round (round 0 → the newest), the type's pay, drops into that round's piles, `OnCrowdKilled` with the round (the
    wave director counts it). Run stats count the kill as `BeatCop` or `Rusher` (was `LightCop`). Damage dealt counts
    for the cop's round too (`HandleCrowdDamage(..., Round)`).
  - **Piles at the cap** go to the nearest pile of the drop's own round; a round with no pile starts one (the cap can
    be passed by one per open round).
- **Rounds** (`UGSWaveDirector`; `FGSRoundWave` has a crowd part: `CrowdQueue` of types, total, spawned, killed, lost,
  by type, gap and the next due time):
  - **Every round is built from its round stream** (same seed, same round): the crowd count from `CopsByRound`; from
    round 4 the Rusher share rolled 20–30% and the types shuffled; the specials bought from the pool with a budget of
    crowd ÷ `CrowdPerBudgetPoint` 50 (`UGSWaveSettings::GetSpecialsBudget`); the specials' arrivals shuffled.
    `BuildRoundWave(Round, Queue, &Crowd)` gives both.
  - **DT_Waves is left unused** (in the project, unread). `BudgetBase`, `BudgetPerRound`, `BudgetCurve` and
    `GetBudget` are removed.
  - **The pool** (`DA_WaveSettings.EnemyPool`) is the Patrol Officer only. The full Beat Cop and Rusher are in no round;
    `DA_Enemy_BeatCop` and `DA_Enemy_Rusher` are kept (`gs.Spawn DA_Enemy_BeatCop` spawns the full one).
  - **The ranged cap counts the whole wave** (`PurchaseWave(..., OtherEnemies)`): the light cops are part of it, so
    `MaxRangedShare` 0.4 limits nothing today (Next up, 62).
  - **Arrival:** a round's light cops evenly over `RoundSpawnWindow` 20 s (several per frame when due, at most 400), oldest
    round first; the specials as before, with their markers. `MaxAliveEnemies` 60 (was 100).
  - **The crowd cap** is the newest round's crowd count, every round's light cops together. At the cap the stream waits
    and nothing is banked (`bCrowdHeld`).
  - **Placement** (`UGSCrowdSubsystem::SpawnRoundCops` / `FindRoundSpot`): walkable cells the flow field reaches,
    35–60 m from the player, off camera for the first half of the 24 tries, from a stream of the run seed and the round
    (the run stream is untouched). No markers.
  - **Left behind:** every 0.5 s a cop more than 90 m from the player moves to a new spot by the same rule, keeping its
    health and round (`GetRelocations`).
  - **"Enemies left"** of a round = specials to come + telegraphing + alive, plus light cops to come + alive in that round.
  - A skip (`ForceClearOpenRounds`) and `StopAll(despawn)` remove the round's light cops too.
- **Round rules** (`AGSGameMode`, `DA_RoundSettings`):
  - **Roll-over:** the next round starts when the newest has `RollOverShare` 10% or fewer of its enemies left, or
    `RoundTimeLimit` 45 s after it started (`UGSRoundSettings::IsRollOverReady`). The director checks every open round
    each tick, so the time limit fires on its own.
  - **Removed:** `RollOverRemaining`, `CombatFallbackDuration` with the safety timer (`HandleSafetyTimerExpired`,
    `GetSafetyTimeRemaining`), and the fast-clear fields (`FastClearBaseTime`, `FastClearTimePerEnemy`,
    `GetFastClearTime`).
  - **A round clears** when its own last enemy dies; its bonus is paid then. **Fast clear** = cleared within the 45 s
    limit. The no-damage bonus, the vacuum, the save at each clear and the level-up pause are unchanged.
  - **Breather** (after every 10th round): no roll-over. At 10% or 45 s the 10 s breather begins; leftovers stay and
    chase, spawning pauses for every open round (`SetSpawningPaused`: telegraphs cancelled and their enemies queued
    again, due times shifted on resume), then the next round starts.
- **Specials:** `UGSEnemyData::CapsuleScale` (new, default 1) scales the capsule and the mesh's offset.
  `DA_Enemy_PatrolOfficer`: `MeshScale` 1.1 and `CapsuleScale` 1.1.
- **HUD and debug:**
  - **HUD:** the round line reads "122 cops · 5 specials" (light cops alive, full enemies alive), in Combat and in the
    breather.
  - **GameState:** `WaveCrowdAlive` (not replicated, `TODO(co-op)`).
  - **`gs.Debug.Round`** shows the same, each open round's enemies left (light cops and specials), the 10% / 45 s rule
    and the breather rule.
  - **`gs.Spawn BeatCop|Rusher [N]`** places light cops of that type (round 0); a full asset name spawns the full one.
    `gs.Crowd.Test` and `gs.Crowd.Stats` work as before.
- **Run start:** the crowd's grid is built 8 rows a frame from the start of the run (about 2 s of the countdown) instead
  of in one 130 ms frame, which broke the timing tests. `BeginPIE` waits until it is built.
- **Rounds 1–30** (`Crowd.Rounds`, seed 6301; health and touch at the round's multipliers; pistol 45 a shot):

  | Round | Beat Cops | Rushers | Specials | Beat Cop health | Touch | Pistol shots |
  |---|---|---|---|---|---|---|
  | 1 | 50 | 0 | 0 | 30.0 | 12.0 | 1 |
  | 2 | 100 | 0 | 1 | 33.0 | 12.5 | 1 |
  | 3 | 150 | 0 | 1 | 36.0 | 12.9 | 1 |
  | 4 | 142 | 58 | 2 | 39.0 | 13.3 | 1 |
  | 5 | 178 | 72 | 2 | 42.0 | 13.8 | 1 |
  | 6 | 236 | 64 | 3 | 45.6 | 14.3 | 2 |
  | 7 | 277 | 73 | 3 | 49.2 | 14.8 | 2 |
  | 8 | 311 | 89 | 4 | 52.8 | 15.2 | 2 |
  | 9 | 359 | 91 | 4 | 56.4 | 15.7 | 2 |
  | 10 | 359 | 141 | 5 | 60.0 | 16.2 | 2 |
  | 11 | 446 | 154 | 6 | 64.5 | 16.7 | 2 |
  | 12 | 544 | 156 | 7 | 69.0 | 17.3 | 2 |
  | 13 | 593 | 207 | 8 | 73.5 | 17.8 | 2 |
  | 14 | 659 | 241 | 9 | 78.0 | 18.4 | 2 |
  | 15 | 758 | 242 | 10 | 82.5 | 18.9 | 2 |
  | 16 | 818 | 282 | 11 | 87.0 | 19.4 | 2 |
  | 17 | 886 | 314 | 12 | 91.5 | 20.0 | 3 |
  | 18 | 940 | 360 | 13 | 96.0 | 20.5 | 3 |
  | 19 | 1,015 | 385 | 14 | 100.5 | 21.1 | 3 |
  | 20 | 1,071 | 429 | 15 | 105.0 | 21.6 | 3 |
  | 21 | 1,206 | 444 | 16 | 109.5 | 22.2 | 3 |
  | 22 | 1,355 | 445 | 18 | 114.0 | 22.8 | 3 |
  | 23 | 1,411 | 539 | 19 | 118.5 | 23.4 | 3 |
  | 24 | 1,510 | 590 | 21 | 123.0 | 24.0 | 3 |
  | 25 | 1,599 | 651 | 22 | 127.5 | 24.6 | 3 |
  | 26 | 1,842 | 558 | 24 | 132.0 | 25.2 | 3 |
  | 27 | 1,851 | 699 | 25 | 136.5 | 25.8 | 4 |
  | 28 | 1,992 | 708 | 27 | 141.0 | 26.4 | 4 |
  | 29 | 2,079 | 771 | 28 | 145.5 | 27.0 | 4 |
  | 30 | 2,154 | 846 | 30 | 150.0 | 27.6 | 4 |

  A Rusher has half a Beat Cop's health (one pistol shot up to round 16), touch 5 × the same multiplier.
- **Pace** (`Round.RollOverPace`, god mode, `gs.KillAll` once a game second from round 1's Combat): round 10 starts
  after **162.7 s**, the breather at 180.7 s, round 20 after **353.8 s** (at most 127 light cops alive). Before 61h the
  same play reached round 10 in 117 s. A round's light cops all arrive in 20 s (round 10: 30 s, held by the cap while
  round 9's leftovers lived); every round's fast-clear limit is 45 s.
- **Frame time, three weapons** (one quick reading each; PIE in the editor viewport, not immersive; frame cap lifted,
  god mode, camera preset 3; Barbed Wire, Dynamite and Molotov at power 0, the pistol; `gs.Round.Set N`, then
  `gs.Crowd.Stats 8` while the round's cops arrived and the weapons killed them):

  | Round | Light cops alive (avg) | fps | Frame avg / p95 / worst | Game avg | Render avg | GPU avg | Crowd game thread |
  |---|---|---|---|---|---|---|---|
  | 10 | 293 | 176 | 5.68 / 8.29 / 16.4 ms | 4.40 | 5.65 | 4.63 | 0.13 ms |
  | 20 | 949 | 160 | 6.25 / 8.85 / 27.5 ms | 5.52 | 5.89 | 5.04 | 0.31 ms |

  Both far inside 60 fps. The weapons kill as fast as the cops arrive, so round 20 never had its full 1,500 at once; 61i
  measures 3,000 in combat.

- **PIE check** (town, `gs.God 1`, the pistol and Barbed Wire, auto-pick on, no `gs.KillAll`):
  - Round 1: 50 light cops from 35–60 m. The Barbed Wire ring killed them as they reached the player; cleared in 32.2 s
    (fast clear, $95 + $50, Barbed Wire 1,485 damage, pistol 15).
  - Rounds 2–4 each rolled over about 30 s in, at 10% left. Each stayed open because its Patrol Officers keep 15–25 m
    away, outside the ring, and only the pistol reaches them (with MCP's delay most shots missed; at `slomo 0.05` one
    hit for 45 and a second shot killed one). By round 5 four rounds were open, with 5 specials alive.
  - The screenshot in round 5: "122 cops · 5 specials", the crowd round the ring playing the attack loop, Rushers in
    their lime vests mixed in, a 479 combo.
- **Decided here, to confirm:**
  - The second loop is `MM_Attack_01`, within 1.5 m.
  - The Rusher's hit radius is 24 cm.
  - The crowd cap is the newest round's crowd count.
  - Round-0 cops (`gs.Spawn`, `gs.Crowd.Test`) count to the newest round's stats, not to any round's "enemies left".
  - The breather pauses spawning for every open round; their queued enemies come after it.
  - DT_Waves left unused; `RollOverRemaining`, `CombatFallbackDuration`, the fast-clear fields and the budget fields
    removed.
  - The Patrol Officer's 110% capsule is a new `CapsuleScale` field.
  - At the pile cap a drop stays in its own round's piles.
  - The grid is built over the countdown, and the HUD shows the counts in the breather too.
- **Tests:** new `Crowd.Rounds` (see the test table). Changed (each only where a rule changed; nothing loosened):

  | Test | Old claim | Why it is untrue now | New claim |
  |---|---|---|---|
  | `Round.WaveDirector` | round 1 is DT_Waves' Round1 | DT_Waves unused | round 1 is 50 light cops and no specials; the rest unchanged |
  | `Round.WaveBudget` | the purchase spends 5 + 5 × round | the budget fields are gone | round 12's specials budget is 700 / 50 = 14 and is spent; the alive-cap checks unchanged |
  | `Round.RangedCap` | generated waves are at most 40% ranged; DT_Waves rows not capped | the cap counts the whole wave; DT_Waves unused | the purchase rule still holds on the old pool and budgets; real rounds 1–30: crowd = `CopsByRound`, specials spend their budget, the whole wave ≤ 40% ranged; a ranged-only pool buys nothing past the share |
  | `Round.RollOver` | the next round starts at 3 left; fast clear 8 s + 1.5 s per enemy | `RollOverRemaining` and the fast-clear fields are gone | round 15 → 16 at 10% left; the crowd arrives evenly; fast clear iff within 45 s; RollOverRemaining 0 / 100 became share 0 / 0.99 |
  | `Round.Breather` | a full clear, then the breather; a 180 s safety guard | both rules replaced | the breather starts at 10% with the leftovers alive (by id) and chasing, spawning paused, the HUD showing the counts; the guard step became "the breather by the time limit" (round 20 on a 2 s copy) |
  | `Round.RollOverPace` | a report to round 10 | rounds are 10× bigger | the report to round 20, with the breather; arrival vs the 45 s limit |
  | `Round.AliveCap100` | 100 alive | the cap is 60 | 60 specials alive at most (rounds 31–33); name kept |
  | `Round.BiggerWaves` | the 5 + 5 × round budget and DT_Waves sizes | both gone | `CrowdPerBudgetPoint` 50, `CopsByRound`, the budget spent, ≤ 40%, bigger than the old waves |
  | `Round.TypeShareCap` | the settings pool; DT_Waves not limited; the director's wave | the pool has no Rusher, DT_Waves unused | the share rule on the old pool {Beat Cop, Rusher, Patrol Officer} at 5 + 5 × round; rounds 1–5 have no full Rusher and crowd = `CopsByRound`; the purchase from the round stream |
  | `Round.ClearBonus` | fast-clear limit 8 s + 1.5 s per enemy | the limit is 45 s | round 2 misses fast clear by waiting past 45 s; light cop pay ($1 each) |
  | `Enemies.Rusher` | in the pool; DT_Waves packs; `gs.Spawn Rusher` spawns the full one | not in the pool, DT_Waves unused, `gs.Spawn Rusher` places light ones | no full Rusher in rounds 1–30, light Rushers from round 4; the full one by its asset name; the pack and cap steps on a test pool with a copy of the Rusher (MaxAliveOfType set on the copy, no longer on the real asset) |
  | `Crowd.Test`, `Crowd.Combat` | single-type settings fields; kills as `LightCop` | fields moved into the types; kills by type | the same checks on `Types[0]`; kills as `BeatCop` |
  | `Map.StartRunPortal` | round 1's specials in the 12–25 m ring | round 1 has only light cops | light cops 35–60 m out, reachable, inside the boundary; no specials |
  | `Run.SameSeedSameRun` | the same waves and spawn points | light cops are placed too | also the same light-cop order and placement |
  | `UI.RoundHUD` | "N enemies left · N alive" | the line changed | "N cops · N specials" |

  Also: `KillAllEnemiesAsPlayer` kills light cops too; `BeginPIE` waits for the crowd grid.
- **Full suite:** 81 tests, all passing, in 387 s (was 303 s: `Round.RollOverPace` 36 s, `Round.WaveDirector` 20 s and
  `Round.ClearBonus` 20 s now run bigger rounds).

### Prompt 61i — 3,000 in real combat
Measured, in four parts with a stop after each. Nothing about how the game plays or looks changed. **Every part met the
bar** (p95 ≤ 16.7 ms, no frame over 33 ms), so no saving was tried.
- **`gs.Crowd.Hold <N> [Round=1]`** (`UGSCrowdSubsystem::SetHold`, commit "Crowd hold command"):
  - keeps N light cops alive, 30% Rushers (`DA_CrowdSettings.HoldRusherShare`), at that round's health and touch;
  - each one that dies is replaced by the round placement rule (35–60 m, off camera first; at most
    `HoldMaxPlacementsPerFrame` 400 a frame);
  - held cops are round 0, so they're in no round's enemies left;
  - a lower count or a new round removes the extra or old held cops (no pay); 0 turns it off and removes them; a new run
    and `gs.Crowd.Test` turn it off;
  - its placement stream is derived from the run seed (the run stream is untouched).
- **Measuring aids:**
  - **`gs.Debug.AutoFire 1`** presses fire every frame (`AGSPlayerController::PlayerTick`); the weapon still fires at its
    own rate.
  - **`gs.Crowd.KeepLook <Pitch>`** holds the camera's pitch every frame (0 = off). The pistol's recoil otherwise tips the
    view to the sky within a 20 s reading: the first three readings were thrown away for that.
  - **`Core/GSFrameProfile`**: per-frame times for the rifle/pistol, each weapon, projectiles, Powder Keg, the kill path,
    pickups and placement, each with the part spent in the crowd's queries. It is compiled in but does nothing unless
    `gs.Crowd.Stats` is sampling.
  - **`gs.Crowd.Stats`** also reports:
    - kills and hits a second, specials alive, cash and XP piles, crowd damage numbers, Niagara effects alive;
    - the profile buckets, the process memory, the cops alive every 5 s;
    - every frame over 33 ms and the 10 slowest, each with game / render / GPU, the crowd step (flow rebuilt or not),
      kills and placements, a garbage-collection flag and its buckets.
- **Faster tests** (same checks): `Round.WaveDirector` 20.1 → 1.8 s (×4, a 5 s spawn window on its settings copy),
  `Round.ClearBonus` 19.5 → 7.7 s (a 5 s spawn window and a 12 s time limit on its copy, after the asset's 45 s is checked),
  `Round.RollOverPace` 35.9 → 18.4 s (×20, the engine's maximum, instead of ×10). Suite 386.6 s (81 tests) → 343.6 s (82).
- **New test `Crowd.Hold`** (see the test table).
- **Setup for every reading:**
  - town, editor maximized on the main monitor, PIE in the F11 immersive viewport at 2560 × 1392, screen percentage 100;
  - frame cap lifted (`SmoothedFrameRateRange` 1000, `t.MaxFPS 0`, `r.VSync 0`), throttling off, all set back afterwards;
  - camera preset 3 at pitch −35 (`gs.Crowd.KeepLook -35`), god mode, cop shadows on, XPGain 0;
  - Barbed Wire, Dynamite and Molotov at power 5 (6 Common picks each), Powder Keg at 30% (10 picks), the pistol on
    `gs.Debug.AutoFire`;
  - player on the ring road at (0, −83 m), the crowd given 15 s to reach the player;
  - Parts 1–3 with the round paused in PreRound.
- **Readings** (20 s each): **Busy** = round-1 health, running an 83 m circle on the ring road (`gs.Crowd.RunCircle 23 83`);
  **Thick** = round-30 health, the same circle; **Standing** = round-1 health, standing still.

  | Part | Reading | fps | Frame avg / p95 / worst (ms) | Game avg / p95 | Render avg | GPU avg | Alive; on screen | Kills / hits a s | Piles (cash, XP) | Crowd step | Pickups | Over 33 ms |
  |---|---|---|---|---|---|---|---|---|---|---|---|---|
  | 1 | Busy | 133.3 | 7.50 / 8.42 / 13.81 | 4.20 / 5.97 | 7.49 | 6.65 | 1,000; ~526 | 60.5 / 89.3 | 151 | 0.29 | 0.60 | 0 |
  | 1 | Thick | 131.9 | 7.58 / 8.60 / 13.03 | 4.58 / 6.14 | 7.57 | 6.74 | 1,000; ~764 | 21.5 / 152.8 | 300 | 0.30 | 1.04 | 0 |
  | 1 | Standing | 137.8 | 7.25 / 8.24 / 23.33 (GC) | 3.60 / 5.10 | 7.24 | 6.39 | 1,000; ~309 | 48.7 / 78.3 | 67 | 0.29 | 0.32 | 0 |
  | 2 | Busy | 118.7 | 8.42 / 9.49 / 17.40 | 5.07 / 8.34 | 8.40 | 7.46 | 2,000; ~1,191 | 67.6 / 102.0 | 214 | 0.48 | 0.90 | 0 |
  | 2 | Thick | 119.5 | 8.37 / 9.35 / 14.19 | 5.16 / 8.21 | 8.35 | 7.51 | 2,000; ~1,313 | 27.8 / 215.2 | 293 | 0.47 | 1.14 | 0 |
  | 2 | Standing | 139.2 | 7.18 / 9.03 / 22.03 | 5.65 / 8.85 | 7.07 | 6.34 | 2,000; ~481 | 81.5 / 110.1 | 300 | 0.56 | 1.22 | 0 |
  | 3 | Busy | 112.9 | 8.86 / 10.60 / 25.82 (GC) | 5.47 / 10.22 | 8.76 | 7.88 | 3,000; ~1,571 | 74.6 / 106.2 | 224 | 0.70 | 0.84 | 0 |
  | 3 | Thick | 106.7 | 9.37 / 10.99 / 20.56 | 5.80 / 10.43 | 9.32 | 8.40 | 3,000; ~1,880 | 56.2 / 367.9 | 297 | 0.68 | 1.13 | 0 |
  | 3 | Standing | 131.0 | 7.63 / 11.51 / 15.79 | 6.51 / 11.36 | 7.01 | 6.69 | 3,000; ~772 | 97.7 / 132.4 | 300 | 0.84 | 1.29 | 0 |
  | 4 | Round 30 (60 s) | 141.0 | 7.09 / 8.55 / 26.72 (GC) | 5.08 / 8.00 | 7.01 | 6.17 | 1,528 avg (peak 2,454) + 21 specials | 34.8 / 214.8 | 54 / 41 | 0.44 | 0.20 | 0 |

  - Crowd step, pickups: game-thread ms per frame. Crowd damage numbers alive: 10–17. Effects alive: 10–45.
  - **The weapons' cost is tiny:** every weapon at most 0.023 ms a frame, of which the crowd queries are at most 0.007 ms;
    the kill path at most 0.061 ms and Powder Keg at most 0.053 ms, even at 98 kills a second. The specials' bolts
    (projectiles) 0.095 ms in Part 4.
  - **The crowd step** grows with the count: 0.29 → 0.48 → 0.70 ms running, 0.29 → 0.56 → 0.84 ms standing; separation is
    the biggest part (0.51 ms at 3,000 standing). The flow-field rebuild is 1.2–2.9 ms in the frame it happens, 7.5 times
    a second running and 2 standing.
  - **Memory:** the crowd 2.77 / 3.24 / 3.66 MB at 1,000 / 2,000 / 3,000; the editor process 4.6–4.7 GB throughout.
  - **Before and after:** no saving was needed, so the "after" column equals the "before". Compared with 61f's crowd
    alone (no combat, 3,000 running, shadows on: 8.72 ms avg, p95 9.80), 3,000 in combat cost about 0.1–0.6 ms more on
    average and 0.8–1.7 ms at p95.
  - **Frames over 33 ms: none in any reading.** The worst were 23–27 ms garbage-collection frames (one each in Parts 1, 3
    and 4), then game-thread spikes of 13–24 ms of which the profiled parts (weapons, kill path, pickups, crowd step)
    explain only 1–3 ms.
  - **Part 4** (seed 6301, `gs.Round.Set 30`, the round unpaused, `gs.Crowd.Stats 60` from the frame Combat started):
    3,000 light cops and 30 Patrol Officers. Alive every 5 s (light / specials): 1 / 0, 752 / 7, 1,432 / 14, 2,018 / 22,
    2,454 / 28, 2,256 / 29, 1,944 / 28, 1,692 / 26, 1,567 / 26, 1,350 / 23, 1,187 / 21, 1,008 / 21, 1,665 / 28.
    - Round 30 is a breather round: no roll-over; at 45 s a 10 s breather, then round 31 at 55 s.
    - The weapons kill as fast as the cops arrive, so a real round 30 peaks at about 2,450 alive, not 3,000.
    - A 3 s check in round 31 right after: 2,989 alive, p95 12.5 ms, worst 28.4 ms.
- **Where the limit is on this PC** (extrapolated, not measured):
  - Running, the render thread leads: frame p95 rises about 1.1 ms per 1,000 cops (8.4 → 9.5 → 10.6).
  - Standing in a dense crowd, the game thread leads from 3,000: its p95 rises about 2.5 ms per 1,000 (8.85 at 2,000,
    11.36 at 3,000), so it would reach 16.7 ms at roughly **5,000 light cops in combat**. That is half of 61f's estimate
    for the crowd alone (10,000–11,000).
  - Unexplained game-thread spikes and garbage collection are the first threat to the 33 ms line, not the average.
- **What the 500 × 500 m city (250,000 cells, 2.8 times the town) will need:**
  - **The flow field:** today a whole-grid rebuild is 1.2–2.9 ms, up to 7.5 times a second while running; on the city
    grid that is about 3.5–8 ms per rebuild. It needs a bounded rebuild (only cells within about 100 m of the player,
    ~31,000 cells; cops beyond it are moved by the left-behind rule anyway) or a rebuild spread over frames or on a
    worker thread.
  - **The grid build:** 130 ms in the town, about 360 ms in the city; built 8 rows a frame it takes 63 frames, still
    inside round 1's 3 s countdown.
  - **Memory:** the grid about 1.2 MB → 3.3 MB.
  - Separation, moving and drawing grow with the cops, not the map, so they don't change.
- **Screenshots:** `Saved/Screenshots/Prompt61i/Part1_Hold1000.png`, `Part2_Hold2000.png`, `Part3_Hold3000.png`,
  `Part4_Round30_31.png` (round 31, 2,770 cops and 42 specials).
- **Decided here, to confirm:**
  - Held cops ignore the Rusher's MinRound (always 30% Rushers) and a new hold round replaces them.
  - XPGain 0 during the readings, so no level-up pause interrupts one.
  - The standing readings face the crowd once (`gs.Crowd.Look`); the running readings turn with `gs.Crowd.RunCircle`.
  - Part 4 stands still (the heaviest game-thread case at 3,000).
- **Full suite:** 82 tests, all passing, in 344.9 s.

### Prompt 61j — Lighter testing
Docs only; no code changed and no tests run. Testing was taking more time than the project needs, so from now on a
prompt does less of it, to cut the time spent on testing by at least half. The rules in CLAUDE.md (**Testing is
light**) replace "area tests while working, the full suite once per prompt" from **Workflow update — faster test runs**:
- **Which tests:** only the touched area's tests (`Enemies`, `Crowd`, `Round`, `Upgrades`, `Camera`, `Map`, …), while
  working and once before the commit. Not the full suite.
- **The full suite** runs only when a prompt asks for it: at the end of each block of prompts and at checkpoints. A
  failure there that an earlier prompt caused is fixed where that prompt made the test untrue, naming the prompt.
- **New tests:** one per prompt, at most five checks, on the rules most likely to break unnoticed. A rule that is easy to
  see in play needs no check.
- **Existing tests:** change only what a change made untrue, named in one line of the entry (no table).
- **Never weaken, skip or delete a test just to get a pass** (unchanged).
- **PIE:** one short check per prompt (unchanged).
- **Reports and measurements:** only what the prompt asks for; no frame-time readings, round or seed tables or test
  speed passes unless asked.
- CLAUDE.md also: the tooling note says the full suite runs only when a prompt asks; a new enemy type's
  `Enemies.<Name>` test follows the five-check limit.

