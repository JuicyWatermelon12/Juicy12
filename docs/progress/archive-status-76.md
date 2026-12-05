# BanditBaller — Status after Prompt 76 (archive)

The Known issues, Next up (with the done steps) and Decided (user) sections of docs/PROGRESS.md as they stood after
Prompt 76, unchanged (moved in Prompt 67c). The open issues, the next steps and the decisions that still hold are
summed up in docs/PROGRESS.md. The environment gotchas from Known issues are in `docs/reference/environment.md`; co-op is
in `docs/reference/coop.md`.

## Known issues, TODOs and deviations

**Not built yet / stubs**
- The M2c upgrade rework is complete (Prompts 41–48), and so are the last four weapons (49–52) and the weapons checkpoint
  (53). M2d (Prompts 55–69) is next, then M3.
- M2d (designed in Prompt 54) is only started: the player is the robber (Prompt 56) and the enemies are cops in
  Blender models (Prompt 57) whose shots are dodgeable bolts with a 40% ranged cap (Prompt 58), and rounds roll over
  (Prompt 59), and up to 100 are alive at once (Prompt 60), but the code still has engine-shape placeholders for weapons,
  pickups and cover, only the two enemy types, and the 300 × 300 m town.
- Faster levels (Prompt 72):
  - A full enemy's XP orb (10–40 XP) is now a level-up or more on its own early in a run, and a level-up pauses the game.
    Tests outside the areas run in Prompts 72–73 (Round, Enemies, Crowd, Weapons, Map, …) that collect XP orbs and then
    wait on game time may stall; the full suite at the end of the block will show which. The fix is the one used there:
    XPGain 0 in a test that doesn't check XP, or take the offers (`PickAllUpgradeOffers`). The Upgrades tests all pass
    since Prompt 73 (`Upgrades.Dynamite` and `Upgrades.PowderKegChainEnds` were fixed that way; `Upgrades.LuckyCoin` in Prompt 74).
  - `GE_FullHeal` / `UGSFullHealEffect` are unused (kept).
  - Enemies aren't retuned to the new pace (the rebalance).
- Slide-hop chains (Prompt 71):
  - The ramp boost reads the floor under the capsule; a slide that crosses from a ramp onto flat ground starts its 0.8 s
    decay over from the ramp speed, so a long ramp gives a long slide after it.
  - Chain slides re-apply the 1 s cooldown, so a plain slide right after a chain waits for it.
- The Strip (Prompt 67):
  - ~~The crowd treats roofs and ramps as blocked cells.~~ Fixed in Prompt 67b: ramps and low roofs are walkable.
  - The renderer logs "[VSM] Non-Nanite Marking Job Queue overflow" once at the start of each PIE (many non-Nanite meshes
    over large parts of the moon's virtual shadow map; the 12 towers are the likely cause). Not tuned; Nanite on the
    towers, or fewer shadow casters, would be the first things to try.
  - The giant diamond reads as a glowing white shape, not a cut gem (bloom on a low-poly glass); the dice and the motel
    sign read clearly.
  - Box collision is taken from each mesh's bounds, so the walls' proud window and neon panels make the collision 6–14 cm
    bigger than the walls; the observation wheel's lowest cabin hangs 0.7 m off the ground without collision.
  - Small buildings are scaled to their footprints, so some (the chapels most) are stretched.
  - Hearts' orange comes out amber at a distance; it is on walls and on the pavement symbols, the gold coins are small 3D
    pieces on the ground. Worth a look once real play has coins on a Hearts pavement.
  - The NavMesh bounds reach 170 m (above the towers) so Recast doesn't build a floor inside them; a taller tower needs
    taller bounds (see Prompt 67, "Found while building").
  - `BugItGo` (the engine's teleport) leaves the player in ghost mode: send `Walk` after it before any check that needs
    collision.
  - The map is built by `Tools/Strip/build_strip.py`; hand edits to `L_Strip_Graybox` are lost if it is run again.
- The crowd on the Strip (Prompt 67b):
  - A ramp is 4 m wide, so guards following the player onto a roof still bunch at its foot and go up it a few abreast
    (the swarm spreads them only where the ground is open). In `Crowd.Strip` 16 of 20 were on the roof within the wait.
  - The first time the player runs into a part of the Strip in a session, a few game-thread hitches of 0.2–0.7 s can
    happen (seen once, entering Hearts; not again in the same run repeated, nor in a later session). Probably first-use
    loading; not profiled further.
  - A cop's straight-line check is refreshed every 0.2 s, so for up to that long a cop can run at a wall that has just
    come between it and the player; the move step stops it at the wall (it never goes through).
  - A cop whose aim point beside the player falls in a wall or past a roof edge follows the field instead (no flank
    offset): next to a building the crowd closes in from the open side.
- The House (Prompt 66e):
  - None of the gambling events, the items or the Strip is built yet (67 onwards); the run is still in the daylit town,
    so the glowing House-red parts were only seen in daylight.
  - The Bouncer's black suit is close to the robber's charcoal; the ski mask and the tan loot bag tell the robber apart,
    but in a thick crowd standing on the player the robber is hard to find (it was with the navy Beat Cops too, less so).
    A rim light or outline on the robber (or a lighter robber top) would help; the player wasn't to be changed here.
  - The Shield's and Heavy's wind-up glow (`TelegraphColor`, yellow-white) is unchanged and very bright against the House
    black.
  - Log lines and code-facing text still say "light cops" and use the code names (`[crowd] 40 light BeatCop placed`).
  - `Run.GameOver` failed once in the full suite (the one Armed Guard alive at the death was gone 3 s later) and passed
    4 of 4 runs alone. The run's seed is random, so it is probably a rare case of that special falling or being removed;
    not looked into.
  - `SM_PoliceCap` and `SM_PoliceBaton` are no longer worn by any enemy (kept in the project).
- Pistol animations (Prompt 66g):
  - No hand IK: the left hand is where the animation puts it, round the right fist; the gun was seated for the aim pose,
    so in the jog and reload poses the grip and the hands can drift a little apart (the one-bone body parts leave gaps
    too).
  - While aiming from behind, the head hides the gun (it is held in front of the face).
  - The aim offset is pitch only; the heading comes from the body turning to the camera (aiming or firing). Turning on
    the spot slides the feet (no turn-in-place animation), as before.
  - The slide and the dash play the jog; there is no landing sound, holster, equip or dry-fire animation.
  - The fire kick and the reload are driven by local counters (`TODO(co-op)`: other machines wouldn't see them).
  - The rifle still has no animations of its own (`ABP_Unarmed`, the cube in the hanging hand).
- Drone (Prompt 66):
  - The Molotov and the Tomahawk can't reach a drone (3 m up); since Prompt 66f they no longer aim at one. A tomahawk thrown
    at a cop still flies under a drone on its line. Barbed Wire never reaches one (it holds 10–15 m away, and the ring reaches
    2 m up).
  - Its steering only looks 4 m ahead and straight down: it can scrape along a wall it slides past, and with a tall landmark
    between it and its spot it goes round by trying ±40° to ±120°, not by a path. In the town that was enough in the test
    and the PIE check; the city (67) may need more.
  - No rotor spin or tilt (one static mesh); it turns to face the player.
  - The beep (`1kSineTonePing`) and the blast effect and sound are engine / editor placeholders.
  - Run-stats kills count it as `Drone`; its blast's damage shows as "Drone blast".
- Sniper (Prompt 65):
  - No aiming or firing animation: the Sniper holds the rifle in the `ABP_Unarmed` hand pose, so the laser starts at the
    muzzle of a rifle that points off to the side; it turns its body toward the player while following.
  - The laser is a thin cylinder (6 cm following, 10 cm locked) with `MI_SniperLaser` (M_XPOrb, red); at 43 m in
    daylight it read clearly in PIE (preset 3), thin at the Sniper's end. It has no previous-frame motion, like the crowd.
  - The tracer (`SM_SniperTracer`, ×2 long, 3 m) crosses 36 m in under 0.2 s; it wasn't caught in a still screenshot.
  - The lock sound (`VR_shep_scale_up_04_Cue`) and fire sound (`VR_click3_Cue`) are editor placeholders and may not cook.
  - A round buys at most 2 Snipers (its alive limit; Prompt 64b) and they count as ranged.
  - The Sniper's spot search uses a line from 1.6 m above the ground; the attack's clear line starts at its shoulder.
- Grenadier (Prompt 64):
  - It is ranged (`bRanged`); since Prompt 64b at most half of a round's specials are ranged and a round buys at most 4
    Grenadiers. Four at once lob four circles at the player.
  - No throwing animation: the grenade leaves from over the right shoulder while the body stands in the idle pose.
  - The blast's player count (`[grenade]` line, `GetLastBlastHits`) counts the damage applied even when god mode or a dash
    blocks it.
  - The vest's grenades and the thrown grenade are placeholders; the placeholder explosion and sounds are the Dynamite's
    (editor sounds may not cook).
- Heavy (Prompt 63):
  - The slam's circle outline blooms orange-white at its glow strength; the fill reads red. Fine on the road; not checked
    on every ground colour.
  - The Heavy has no slam animation: the wind-up is the body glow and the circle, and the landing has no effect or
    sound of its own (only the damage).
  - Since Prompt 64b a round buys at most 3 Heavies (its alive limit), so none waits for room unless rounds overlap.
- Shield (Prompt 62):
  - Since Prompt 64b late rounds are about half Shields: once the ranged share is full and the Heavy and Grenadier are
    at their limits, the rest of the budget buys Shields (round 30, seed 5801: 25 of 54).
  - The placeholder spark, explosion and click sounds are engine / editor content; the sounds may not cook.
  - With `ABP_Unarmed` the arms swing through the shield a little; there is no holding animation yet.
  - Blender's add-on reports protocol 16 against the MCP server's 17 (code still runs); update it with
    `uvx mcp-for-blender install-addon` from a normal PowerShell when convenient.
- Crowd (Prompts 61f–61h; since 61h every round's Beat Cops and Rushers):
  - Seen in Prompt 61i's readings:
    - Health orbs a full-health player ignores never expire and have no cap, so in a long fight (or with god mode) they
      pile up by the hundreds; with the ~600 cash and XP piles at their cap, pickups cost about 1–1.3 ms a frame.
    - Game-thread spikes of 13–24 ms (none over 33 ms) that the profiled parts explain only 1–3 ms of; garbage collection
      frames of 23–28 ms about once a minute.
    - `gs.Crowd.Stats`'s "in view" count read ~50–80 in a real round after `gs.Run.Seed` while hundreds were on screen;
      the hold readings looked right. Cause not found; the timings aren't affected.
    - `gs.Debug.AutoFire` with the pistol tips the view up through recoil; use `gs.Crowd.KeepLook` when measuring.
    - The editor keeps F11 immersive between PIE sessions, so pressing F11 in a script can turn it off; check with a
      screenshot.
    - A real round 30 peaks at about 2,450 light cops alive with three area weapons at power 5 (they kill as the cops
      arrive), so 3,000 at once only happens with weaker weapons or overlapping rounds.
  - Light cops don't block the player. Near the player they play the attack loop (a punch; the Beat Cop's baton swings
    with it), but the touch hit is still one crowd hit every 0.5 s, not timed to the swing.
  - Round 10's last light cops can arrive late (30 s instead of 20 s in `Round.RollOverPace`): the cap (500) holds them
    back while round 9's leftovers are still alive.
  - The breather pauses spawning; a breather round's light cops still queued arrive after it, together with the next
    round's.
  - The 61h pace with `gs.KillAll` once a second: round 10 after 163 s, round 20 after 354 s of game time (the breather
    included); the same play reached round 10 in 117 s before 61h.
  - DT_Waves is unused (kept in the project); the Beat Cop and Rusher full assets are in no round.
  - The death is a tip-over and a dithered fade of the instance (no death animation). The pose freezes on the loop's
    first frame, so a cop can jump to that pose as it starts to fall.
  - Dynamite's target search counts the neighbours of every enemy and light cop in range (20 m) every 0.1 s. With a big
    crowd that is the likely cause of the worst frames in the 61g reading.
  - Light cops get no Barbed Wire hit effect.
  - Every Powder Keg chain now stops after 3 links (full enemies too).
  - Piles never expire. The HUD's crowd numbers have their own pool of 60 (round robin).
  - The flow field is a whole-grid search, 1.3–2.5 ms in the frame it is rebuilt (up to 7.5 times a second while the
    player runs). On the 500 × 500 m city (250,000 cells) it will cost more.
  - The crowd's instances have no previous-frame transforms, so motion blur and temporal AA see no motion for them
    (faint smearing on fast arms).
  - Measuring in PIE: a separate PIE window reports 0 for the render thread time (it is set per Slate window), and the
    editor caps the frame rate at its `SmoothedFrameRateRange` upper bound (120) unless that is raised in memory.
  - `gs.Crowd.Stats` counts cops in view by projecting every cop every 10th frame; at 3,000 that inflates the game
    thread's p95.
  - The AnimToTexture plugin is Experimental.
  - `SM_CrowdBeatCop`'s material slots lost their names in the conversion; the MIs are assigned by index in the skeletal
    mesh's order.
- Pulled-back camera (Prompt 61b):
  - When the camera swings behind a wall edge (turning next to cover), the boom's probe snaps it in, up to about 1.2 m in
    one frame in preset 3 (39 cm in preset 0). Easing back out is smooth. A probe that looks ahead of the turn, or
    fading walls between the camera and the player, would soften it.
  - Shots whose gun line is blocked by cover the crosshair clears fly along the crosshair's ray. From preset 2–3 the
    player can shoot over cover up to about 2 m tall that stands right in front of them (the gun itself couldn't).
  - In preset 3 the player is only about 4° from the crosshair on screen (60 cm shoulder offset at 8.75 m): still to one
    side, but close. Suggested: shoulder Y about 80 / 90 cm for presets 2 / 3.
  - Health bars and damage numbers are a fixed pixel size, so at 25 m from presets 2–3 a bar is about three times as
    wide as the cop under it.
  - Tilt-shift at 0.15 is barely visible (about 2 px of blur at the edges at 1080p); 0.4–0.6 is where it starts to read.
  - The soft camera collision also applies to preset 0 (its distance, height, FOV and aim view are as before).
  - The frame-time numbers hit the editor's 120 fps cap; game and GPU time are the useful columns.
- Rusher (Prompt 61):
  - ~~**Rushers dominate generated waves.**~~ Fixed in Prompt 61c: at most 30% of a generated wave (`MaxWaveShare`);
    round 10 is 44–46 cops instead of 65–78. The budget the Rushers no longer take buys Beat Cops and Patrol Officers,
    so the ranged share by count is back to about 30–36% in round 20 (it was 12–14%).
  - A pack of 5 hits a player who stands still for 320 in 10 s (64 hits of 5, round 1): a standing player at 100 Health
    lasts about 3 s against one pack.
  - A pack cut short by a cap: its rest arrives at a new spawn-ring point when there is room, not next to the first part.
  - `Enemies.Rusher` sets `MaxAliveOfType` 3 on the real `DA_Enemy_Rusher` in memory for one step and puts 0 back after
    it (not saved). If that test fails in that step, restart the editor before playing.
  - The lean body is the shared mesh scaled to 85% in width (`MeshScale`), props included; the capsule is the Beat Cop's.
- One hundred enemies (Prompt 60):
  - The biggest single cost left with a crowd is the Barbed Wire hit effect: the RadialBurst placeholder has a ribbon
    trail built on the CPU, about 1.9 ms for the ~270 bursts alive with 40 cops in the ring. A cheaper hit effect (the
    art pass, M5) would remove it; it wasn't changed here because it changes the look.
  - The frame numbers are from PIE in the editor with a 120 fps cap (frames under 8.33 ms read 8.33). A packaged build
    has no editor overhead (Slate alone is ~2 ms of game thread in PIE).
  - The first measuring session (a freshly started editor) read much higher (100 cops with weapons 21.7 ms, GPU 6.4 ms);
    a restarted session read 15.5 ms with the same setup and GPU 3.8 ms. Only numbers from one session are compared.
  - From round 26 one round alone has about 100 cops; with overlapping rounds and slow kills the cap is reached earlier
    (`Round.AliveCap100`: 250 cops in three open rounds, 100 alive).
  - Waves are now about twice as big for the same flat cash and XP per cop, so income per round roughly doubles from
    round 6. Balance (and the M3 prices) comes from the M2d checkpoint (69).
  - Skipping the pose off screen gained nothing measurable (cops behind the camera still cast shadows into view, and most
    of a crowd is on screen); it is kept because it costs nothing and helps when the crowd is spread out.
- Roll-over rounds (Prompt 59):
  - The full suite went from 180 s to 250 s: the three new round tests take 54 s together (`Round.RollOverPace` 27 s,
    it plays rounds 1–9 at ×4).
  - Nothing yet fills the breather (a boss goes there later); it is 10 s of nothing spawning, with the countdown.
  - The safety guard is 180 s (the asset's value): a round before a breather that keeps one unreachable enemy holds
    the run for 3 minutes before it is cleared. Other rounds have no guard: their leftovers just stay while the next
    rounds roll on.
  - From round 5 on every round arrives in about 20 s while the fast-clear limit keeps growing (8 s + 1.5 s per enemy),
    so the fast-clear bonus gets easier with the round (table under Prompt 59).
  - Roll-over and its pop-ups were checked with `gs.KillAll`, not real shooting; how the stream feels in real play is
    the M2d checkpoint's (69).
  - `AGSGameState::OnWaveCountsChanged` and the per-round stats are server-only, as before (`TODO(co-op)`).
- Enemy shots (Prompt 58):
  - The bolt is an opaque emissive mesh with its tail modelled in; there is no particle trail, and the impact flash and
    the two click sounds are engine / editor placeholders (the sounds may not cook).
  - Shots aim at where the player is with no lead, so a player who keeps moving is rarely hit at range, and one who
    stands still takes every shot inside the spread (3.5° cone, ±1.2 m at 20 m). Balance with real play.
  - The Patrol Officer has no aim laser since Prompt 59b; its warning is the 0.4 s body glow. (The laser pointing along
    the facing instead of at the player moved to the Sniper's line in Next up.)
  - The carbine has no muzzle effect set (`DA_PatrolCarbine.MuzzleEffect` is empty), so a shot shows only the bolt and
    the fire sound; a placeholder muzzle flash could help the player see who fired.
  - Bolts pass through target dummies (they aren't players).
  - With the cap, generated waves have more enemies for the same budget (melee costs 1, ranged 2): round 10 has 22
    instead of 20, round 14 30 instead of 26. Wave sizes are revisited with the new types and the 100 cap (Prompt 60).
  - Not replicated (`TODO(co-op)`).
- Cop models (Prompt 57):
  - The baton and the carbine follow `hand_r` of the `ABP_Unarmed` pose (yaw 90 on the bone, like the player's rifle),
    so both stick out sideways from the hanging hand. There are no holding, aiming or swinging animations yet.
  - The wind-up glow is the old enemy materials' colour (6, 4.5, 0.5) at full strength on every body slot: the whole
    body turns bright yellow during a wind-up, which is very loud next to the low-poly colours. The props don't glow.
  - `M_Enemy_BeatCop` is now only the parent of `MI_CashCoin` / `MI_CashBill`; `M_Enemy_PatrolOfficer` is unused.
    Both are kept (renamed), not deleted.
  - `Art/Blender/Props.blend` still has the first, free-standing `SM_PoliceCap`; the exported cap now comes from
    `LowPolyBody.blend` (placed on the head). Export the cap from there.
  - The game thread rose by about 0.6 ms with 34 cops (props on every body); the frame stays at the 120 fps cap.
- Placeholder pipeline and the robber (Prompt 56):
  - The level-up glow (`M_LevelUpGlow`) still lacks the skeletal-mesh usage flag (known since Prompt 14), so on
    `SK_LowPolyBody` the overlay falls back to the default material (tests log "Overlay material with missing skel mesh
    usage flag"). It doesn't reach the worn props either.
  - The rifle and pistol are still the engine-cube placeholders (Prompt 68), held by the `ABP_Unarmed` hand pose:
    there are no weapon-holding, slide or aim animations yet.
  - Rigid one-bone parts leave small gaps or overlaps at bent knees, elbows and the neck. That's by design (no weight
    painting).
  - The ski mask and loot bag aren't part of the run summary or any gameplay; they are cosmetic components built in
    `OnConstruction`.
  - `AssetTools.exists` reported false for assets that exist in this session, and `AssetTools.delete` removed
    `_ImportTest/SK_Body_FbxFactory` from the registry but left its file until the editor closed. Use `find_assets` to
    check.
  - The two `.blend` files and every export are in git LFS; re-export after editing a .blend, or Unreal and the
    exports drift apart.
- Tomahawk (Prompt 52):
  - Placeholder look: a flattened grey engine cone spinning end over end, the RadialBurst template on hits, an editor
    click sound that may not cook. No trail, so it is hard to follow at 20 m/s.
  - It flies level at the throw height (40 cm above the capsule center): it passes over a crouched or short enemy only
    if they are lower than its sweep, and on a slope it can hit the ground and turn back early.
  - On the way back it flies through walls (so it always comes home) and homes on the player; a player who moves fast
    makes the return longer (it is gone after 4 s whatever happens).
  - With fewer targets than tomahawks, the extra ones go at the same targets again (they still pass anything on their
    line).
  - Not replicated (`TODO(co-op)`).
- Molotov (Prompt 51):
  - Placeholder look: a dark green cylinder for the bottle, a flat orange glowing disc for the fire (no flames, no
    particles), editor sounds (`VR_click3_Cue`, `VR_negative_Cue`) that may not cook. Big patches (high power) cover the
    floor in flat orange.
  - Since Prompt 52b the patch lands where the target will be (its velocity at the throw × the flight time). A cop
    that turns, stops or reaches the player during the 0.6 s flight can still be out of it. Cops walk through the
    fire rather than avoiding it (no AI reaction to fire).
  - Burns ignore walls (an enemy behind a thin wall inside the radius burns), like Barbed Wire.
  - The burn damage and radius are set when the bottle is thrown; a pick doesn't change a patch already burning.
  - Every burn shows a damage number per enemy: with a crowd in a patch that is many numbers every 0.5 s.
  - Not replicated (`TODO(co-op)`).
- Lucky Coin (Prompt 50):
  - Placeholder look: a small gold disc spinning, the RadialBurst template on impact, an editor click sound that may not
    cook. The bounce is a straight homing leg from the hit point, with no arc.
  - A coin hits the first living enemy it touches (like the other projectiles), so a leg can hit an enemy in front of
    its target; that enemy then counts as hit for the flip and the chain goes on from it.
  - A bounce needs a clear line from the enemy just hit; a coin that misses (a wall, or its 1 s flight runs out) ends
    the flip.
  - Not replicated (`TODO(co-op)`).
- Dynamite (Prompt 49):
  - Placeholder look: a red cylinder tumbling through the air, the `SimpleExplosion` template scaled to the blast, editor
    sounds (`VR_click3_Cue`, `VR_negative_Cue`) that may not cook.
  - Since Prompt 52b the stick lands where the target will be (its velocity at the throw × the flight time). A cop
    that turns or stops at the player during the 0.6 s flight can be missed, and one running straight at the player can
    have its lead land past the player (the blast then still covers the player's spot, but not always the cop).
  - The lead uses the velocity at the throw only, with no path prediction: a cop pathing round cover can leave the
    led spot.
  - The blast has no line-of-sight check (like Powder Keg): enemies behind a wall inside the radius are hit.
  - `Upgrades.Dynamite` took about 23 s; since 52b it runs on a test copy with a 1 s interval (about 7 s).
  - Not replicated (`TODO(co-op)`).
- M2b + M2c checkpoint (Prompt 48), seen in the PIE loops:
  - The PIE loops cleared rounds with god mode and `gs.KillAll`, as in Prompt 28, so health stayed full: the health
    orbs (14 dropped, all collected) healed nothing, and the round times aren't real kill speed.
  - The rifle's numbers in the loops are small because MCP can't hold fire (`Input.+key` releases after a few
    frames). They don't measure the rifle.
  - With both guns at power 2 the Floating Gun cleared rounds 5 and 6 (13 and 12 enemies) on its own in 39 s and 32 s,
    while the player stood still in god mode. It dealt 2,821 of loop 2's 5,518 damage (2,416 were `gs.KillAll`).
  - All 7 offers in the two loops had a weapon card. Only the first is guaranteed; the other six came at the normal
    48% chance (about 1.2% for six in a row). `Upgrades.WeaponSlots` checks that later offers are rolled as usual.
  - Loop 1's round 1 counted 5 kills for a wave of 4. It may have been a target dummy in the plaza hit by the
    rifle; not looked into.
  - Damage dealt by source is in `gs.Run.Stats`, the `[round]` line and the "Run over" line, but not in the run
    summary.
- Barbed Wire (Prompt 47):
  - Placeholder look: 48 grey cube segments in a circle (no torus in the engine content), no barbs, no animation. The
    hit effect is the RadialBurst template at ×0.06; even halved from ×0.12, 30 of them every 0.5 s are busy on screen.
    A proper small spark effect is still needed.
  - "Inside" is the enemy's center within the radius (flat), so a cop whose body overlaps the wire but whose center
    is just outside isn't hit. It also ignores walls: an enemy behind a wall inside the radius is hit.
  - Every tick hits everyone inside at once (30 damage numbers in one frame with a crowd).
  - Not replicated (`TODO(co-op)`).
- `M_XPOrb` got the "Used with Instanced Static Meshes" usage flag (Prompt 47) for the ring's material instance;
  without it the ring rendered with the default material.
- Endless levels (Prompt 45): XP amounts are int32 (`FGSProgressionState`, `AddXP`), so a run's total XP tops out at
  about 2.1 billion, around level 11,960; `gs.XP.SetLevel` above that uses the highest level that fits (with a
  warning). Far beyond real play. A single gain of many levels applies every level's reward and queues every offer
  (level 1 → 100 at once: 99 offers), which is instant at that size.
- Move Speed (Prompt 44b): at a high Move Speed a dash or slide into cover that is turned a few degrees skids round it and
  keeps going (×33: 127–184 m past a tower or shack); it never passes through. A ×33 dash covers 198 m, two-thirds of the
  town. No limit was added (44b asked only for a report); revisit with real play.
- Floating Shield (Prompt 36):
  - The shields are flat placeholder discs, and the block and return sounds are editor sounds that may not cook.
  - There is no HUD readout of ready shields or their recharge (only the discs, and `gs.Upgrade.List`).
  - The shields keep recharging after death (harmless: GameOver).
  - A shield always takes a whole hit, however small; there is no partial block.
  - The shield states aren't replicated (`TODO(co-op)`).
- Health orbs (Prompt 35b):
  - The sound is an editor sound that may not cook (`VR_confirm_Cue`), and the look is a plain emissive sphere.
  - The orbs aren't in the run summary (only `gs.Run.Stats`).
  - The orb's kind isn't replicated, like XP orbs (`TODO(co-op)`).
  - The 20% chance and the heal of 15 are first-pass numbers, not balanced against real fights.
- Second Wind (Prompt 37):
  - The sound is an editor sound that may not cook (`Teleport_Committed`); the flash is a plain full-screen color.
  - The banner reuses the round banner's widgets and spot. It shows at once and pushes a round banner back into the
    queue, but it can overlap a "LEVEL UP!" banner that is showing at the same moment.
  - The run summary's upgrade icons show only the Second Winds still left (a used one is removed from the stacks).
  - Pre-existing, seen here: the `[round] … died` line doesn't include the killing blow's damage, because death fires
    from the Health change before `HandleDamageApplied` records it.
  - Not replicated (`TODO(co-op)`).
- Razor Cards (Prompt 46):
  - Placeholder look: a white unlit box spinning flat, an editor click sound that may not cook, the RadialBurst template
    on impact. In a still capture the small fast cards are hard to see (motion blur streaks); there is no trail.
  - Several cards in flight all home in on the target they were thrown at; when it dies, the rest fly on straight and
    usually expire (they don't pick a new target), so some damage is wasted on the last hits of a kill.
  - A card hits the first living enemy it touches, not only its target, like the gun's bullets.
  - The turning circle is ~2.4 m (30 m/s at 720°/s): a card thrown at a cop that is right next to the player and
    moving sideways can circle before it hits. Not seen in the tests.
  - The first pick's `[upgrade]` log line reads "+0% Razor Cards damage and fire rate" (a Common first pick adds no
    power; the card hides that line). The Floating Gun has the same.
  - It targets by distance only, like the Floating Gun, and isn't replicated (`TODO(co-op)`).
- Floating Gun (Prompts 38–39):
  - The guns split targets by "not the other gun's", not by side: with two cops the right gun may shoot the one on
    the left (seen in the test), so their shots can cross.
  - Since Prompt 39 the "+10%" in the level 3+ card text is typed by hand; retuning the bonuses needs the card text
    changed too (`Upgrades.FloatingGunLevels` fails until they match).
  - The player's Fire Rate upgrade doesn't speed up the guns (still an open question).
  - At level 2 with the left-shoulder camera, the left gun sits where the right gun sits with the right-shoulder camera
    (mirrored), so the same crosshair push applies; only the right gun's 24 views are measured in a test.
  - Placeholder look: a gold box for the gun, a glowing sphere for the projectile, an editor click sound that may not
    cook, and the RadialBurst template on impact. There is no muzzle flash or tracer.
  - It targets by distance only. It doesn't prefer the enemy the player is shooting; it picks the nearest again
    every 0.1 s, so it can switch targets mid-fight.
  - The clear-line check and the projectile ignore other enemies on the way, so a projectile can hit an enemy in front
    of its target (it hits the first one it touches).
  - Damage is set when the shot is fired, so a Damage pick doesn't change projectiles already in the air.
  - At steep downward pitches over the right shoulder the gun is pushed 10–20 cm away from the crosshair; the push
    can be seen as a small slide.
  - Gun, projectiles and sounds aren't replicated (`TODO(co-op)`).
- Every rarity tier now has upgrades. Epic has Piercing Rounds, Powder Keg and Floating Gun.
- Powder Keg (Prompt 35):
  - The explosion and sound are placeholders (the Niagara template `SimpleExplosion`; an editor sound that may not
    cook). The first blast of a session costs a ~140 ms frame while they load; warm chains peak at ~29 ms.
  - Effect and sound play only on the server (`TODO(co-op)`).
  - A blast that kills many enemies drops their cash and XP orbs together. In the PIE chain the orbs leveled the
    player up twice at once (the upgrade screen paused the game).
  - The card shows stacks x `DisplayScale` 3 (Prompt 42), set by hand to match ChancePerStack; `Upgrades.PowderKeg`
    fails until they match. No pick cap since Prompt 44.
- Piercing Rounds (Prompt 34): there is no tracer effect, so the shot's line through the targets is only visible with
  `gs.Debug.Weapons 1`. Target dummies count as targets (they have an ASC), so shots pierce them too.
- Bigger Mags (Prompt 32): after a run restart in the same map (`gs.Run.Seed`, debug) the magazine can hold more
  rounds than its new, smaller size until it is fired down; it counts as full meanwhile. A real run loads a fresh town.
- Dash Charge (Prompt 30): charges spent before a run restart in the same map (`gs.Run.Seed`, debug) keep
  recharging after the Dash Charge stacks are removed. Until enough of them come back the player can have 0 of 1
  charges for a few seconds. A real run loads a fresh town, so this only happens with the debug restart.
- **Not yet built for the decisions before M3:**
  - Owned items in `OwnedItems`, item types (usable items, gear) and the gear loadout (M3/M4).
- Prestige and the two-layer profile (playthrough data + prestige data) are a later milestone; the save layout
  changes in M3.
- Upgrade icons are a placeholder engine texture (shown on the cards).
- Choice screen: no sound, no card hover highlight and no UMG animations (the fade-in is code). Only the
  single-player / host path exists (`TODO(co-op)`).
- `Balance.TimeToKill` failed once in a full run (round 1 melee vs rifle: 4 shots instead of 3, the first case
  after PIE starts) and passed when re-run alone and in the next full run. Probably a missed first shot; watch it.
- Start Run portal (placeholder): a flat glowing ring made of two engine cylinders (no torus in the engine content)
  and a world-space "START RUN" text. There is no sound, no fade-in when the town opens, and no prompt on the HUD.
- `EGSArea::MarketDistrict` now only means "in the hub map". The in-town district and its travel are gone.
- Town map (Prompt 26b):
  - The outskirts, streets and landmarks are plain graybox shapes (no props or detail). The cover density was
    matched by eye, not measured.
  - Roofs, crate tops and landmark tops have small NavMesh patches that walking can't reach (only jumping does). This
    is expected; nothing paths or spawns there.
  - New cover needs `bRasterizeAsFilledConvexVolume`, and the NavMesh bounds must reach above its top. Otherwise
    Recast builds an island inside it. `Map.TownLayout` finds those on its 5 m grid.
  - The edges and corners were visited in PIE by teleport plus a push into the wall, not by a full walk from the
    center. Walking reachability comes from the NavMesh path checks.
- No shop or casino logic yet (M3/M4); CashSpent is never used.
- Crits come only from the player's weapons (Loaded Dice, Prompt 33). Enemy shots never crit. There is no crit
  sound or VFX, only the damage number.
- Run end (Prompt 27):
  - The run summary is placeholder UMG: no sound, no count-up and no animation beyond the code fades. The upgrade
    icons are the small HUD icons (placeholder texture).
  - Enemies left alive at death keep running their AI around the body. Nothing despawns them; the summary covers the
    scene.
  - `gs.Round.Set` and `gs.Run.Seed` still work in GameOver (debug). They restart rounds with a dead player, whose
    run summary stays up.
  - GameOver logs the wave's "stopped early" line as a warning, like any early stop.
- M2 checkpoint (Prompt 28):
  - Balance is unexamined with real shooting. The PIE loops cleared waves with god mode and `gs.KillAll`, so their
    round times are the spawn time plus command delay, and the no-damage bonus was always paid.
  - Generated waves start smaller than the last DT_Waves row (round 6: 12 enemies vs 13 in round 5) and are mostly
    ranged (8 of 12, 9 of 13). The ranged share is decided (M2d item 7: at most 40% ranged, built in Prompt 58); the
    smaller round 6 is still open.
  - A player who stands still dies in 7–10 s of combat in rounds 1–7.
- Profile: there are no upgrade steps yet (version 1 is the only layout). A crash between save points loses the cash
  earned since the last RoundClear.
- Cash drops and enemy XP don't scale with the round. This is by design (flat economy, user decision). The kill
  combo multiplies the cash of a kill; it depends on kill speed, not the round.
- Kill combo: no sound or VFX yet (only the HUD panel and its punches). The combo steps are first-pass numbers,
  not balanced against real fights.
- Round-clear bonus: every Combat → RoundClear pays it. That includes `gs.Round.Skip` (debug; a skip right after
  Combat starts earns the fast-clear and no-damage bonuses) and the 180 s Combat safety timer (enemies left alive,
  never fast). The bonus amounts and the time limit are first-pass numbers. The summary has no sound or count-up
  animation.
- Round HUD:
  - With `gs.Round.Pause 1` in PreRound the countdown still counts down to "in 0…", because it follows the phase end
    time and the debug pause only freezes the phase timer.
  - The round banners have no sound.
  - The upgrade icons use the placeholder engine texture (hence the name under each icon).
  - "ROUND N" is white and reads poorly against the light graybox walls while it fades.
- The only level-up reward so far is +10 MaxHealth and a full heal. Player death ends the run; the next run loads a
  fresh town, which resets levels and their MaxHealth stacks.
- Level-up feedback is placeholder: an editor chime for the sound and a plain overlay glow, with no VFX or
  animation assets.

**Co-op**: deferred to M6. Known gaps are listed in **Later — co-op (M6)**.

**Not visually verified** (covered by tests or logs only)
- Spawn telegraph disc, "+$N" popup, pickup blink.
- Wave PIE runs used `gs.KillAll`, not real shooting.

**Done differently from the original prompts**
- M1 enemies (5 melee, 3 ranged) were placed in the level. Prompt 4 removed them; the 3 target dummies remain.
- `gs.Spawn` originally took a radius argument. Since Prompt 3 it uses the spawn finder (no radius).
- Enemy base stats are written with `SetNumericAttributeBase` from UGSEnemyData (not an init GE); only round
  scaling is a GE.
- Player MoveSpeed comes from DA_PlayerMovementSettings, not GE_InitPlayerStats.
- Cash pickup details:
  - "+$N" popups collected within 0.35 s merge.
  - A target farther than 100 m (teleported away) is paid instantly.
  - Dead players collect nothing.

**Balance**: left as-is after M1 (user choice). Standing still, the M1 test group (5 melee + 3 ranged) killed the
player in 9.4 s; the 3 Patrol Officers alone took 19.3 s.

**Placeholder art**:
- The player is the robber since Prompt 56: `SK_LowPolyBody` (Blender, low poly) with `SM_SkiMask` and `SM_LootBag`;
  see CLAUDE.md **Placeholder models**. Props ready for the cops: `SM_PoliceBaton`, `SM_PoliceCap`, `SM_PatrolCarbine`.
- Enemies (Prompt 57): `SK_LowPolyBody` with `MI_BeatCop_*` / `MI_PatrolOfficer_*` colours, `SM_PoliceCap` (both),
  `SM_PoliceBaton` (Beat Cop) and `SM_PatrolCarbine` (`DA_PatrolCarbine.Mesh`).
- Crowd test (Prompt 61f), in `/Game/Art/Placeholders/Enemies/Crowd/`:
  - `SK_CrowdBeatCop` (Blender, `CrowdBeatCop.blend`; body + cap + baton, 1,772 triangles) and `SM_CrowdBeatCop`;
  - `DA_CrowdBeatCop_VAT` and the textures `T_CrowdBeatCop_BonePosition` / `_BoneRotation` / `_BoneWeight`;
  - `M_CrowdVAT` and `MI_CrowdBeatCop_*` (the Beat Cop's own colour values).
- Enemy shots (Prompt 58): `SM_EnemyBolt` (Blender) with `MI_EnemyBolt_Core` / `_Trail`, the Niagara
  `DirectionalBurstLightweight` template on impact, `VR_click2_Cue` / `VR_click1_Cue` (editor sounds).
- `MI_CashCoin` / `MI_CashBill` are instances of `M_Enemy_BeatCop` (changing that material changes the cash).
- The telegraph uses `M_EnemyLaser`.
- Level-up: `M_LevelUpGlow` overlay and the `CompileSuccess` editor sound.
- XP orb: `M_XPOrb` on the engine sphere.
- Health orb: `M_HealthOrb` (green copy of M_XPOrb) on the engine sphere, and the `VR_confirm_Cue` editor sound.
- Floating Gun: the engine cube with `M_FloatingGun` (gold copy of M_XPOrb), its projectile the engine sphere with
  `M_FloatingGunProjectile`, and the `VR_click1_Cue` editor sound.
- Air jump: the Niagara `RadialBurst` template and the `VR_teleport_Cue` editor sound (may not cook into a packaged
  build).

**Warnings**:
- `C4701` potentially uninitialized `BestLocation` in `AI/GSSpawnLocationFinder.cpp:262`.
- Every PIE test logs `LogCrowdFollowing: Unable to find RecastNavMesh instance…` (harmless so far).

**Leftover template code and content**: `Content/ThirdPerson`, `Variant_*` (reference only), and
`BanditBallerCharacter` / `GameMode` / `PlayerController`. `AGSPlayerController` derives from
`ABanditBallerPlayerController`.


---

## Next up

Each step is its own prompt. It builds, is tested and is committed, and it is built and tested for single-player
only. CLAUDE.md's rule "Only do what the current prompt asks" applies: the steps below are suggestions until a
prompt asks for one. (Earlier attempts at run loop cleanup and a per-player profile were reverted in 1a84a63.
Permanent cash was then built as a single local balance in a2dc3b7.)

14. ~~**Run loop cleanup.**~~ Done (see Prompt 14).
15. ~~**Upgrade data + stat upgrades.**~~ Done (see Prompt 15). The upgrade pool with rarity weights moved to 18.
16. ~~**Extra Jump.**~~ Done (see Prompt 16). It stays uncapped (user decision). The map boundary's ceiling
    (Prompt 21) limits the height.
17. ~~**Design update — decisions before M3.**~~ Done (docs only).
18. ~~**Upgrade offers (4 rarity tiers + rerolls).**~~ Done (see Prompt 18; log / console only). The weights are
    placeholders, and which upgrades become Epic or Legendary is decided later.
19. ~~**Choice screen (with reroll).**~~ Done (see Prompt 19).
20. ~~**XP pickups.**~~ Done (see Prompt 20).
21. ~~**Map boundary.**~~ Done for the town (see Prompt 21). The hub map gets its own `AGSMapBoundary` in Prompt 25.
22. ~~**Kill combo.**~~ Done (see Prompt 22).
23. ~~**Round clear bonus.**~~ Done (see Prompt 23): flat base + no-damage + fast-clear bonuses and the RoundClear
    summary.
24. ~~**Round HUD.**~~ Done (see Prompt 24).
25. ~~**Hub map + hub GameMode.**~~ Done (see Prompt 25). Original plan:
    - **Hub map** `Maps/L_Hub_Graybox`: the district content moves out of the sublevel, gets its own lighting, sky,
      boundary (walls + ceiling) and a PlayerStart at `MarketArrival`. It becomes `GameDefaultMap` /
      `EditorStartupMap`.
    - **GameModes:** a hub GameMode (no rounds; shop, casino and portal later) with its own Blueprint. The current
      `AGSGameMode` keeps the round loop as the town map's GameMode.
    - **Tests** open `L_Town_Graybox` explicitly, since the startup map changes (done: `BeginPIE`).
26. ~~**Start Run portal + town cleanup.**~~ Done (see Prompt 26).
26b. ~~**Bigger town.**~~ Done (see Prompt 26b): 300 × 300 m with streets, outskirts cover, a landmark on each side,
    the boundary and spawn points moved out, and a NavMesh without islands.
27. ~~**Death → summary → hub.**~~ Done (see Prompt 27): GameOver on death (wave stopped, offers dropped), the run
    summary, and "Return to Market" (button, R, Start / Y) with a fade back to the hub.
28. ~~**Tests + M2 checkpoint.**~~ Done (see Prompt 28 and **M2 checkpoint**). **M2 is complete.**

**Next: M2b — more level-up upgrades** (after M2, before M3; see **Design update — M2b upgrades** for the list, the
rules and the open questions). Each prompt adds its upgrades to DA_UpgradePool and updates the tests that assume the
smaller pool.

29. ~~**M2b docs.**~~ Done (see **Design update — M2b upgrades**; docs only).
30. ~~**Dash Charge** (Rare): +1 dash charge per pick; the player starts with 1 charge instead of 2.~~ Done (see
    Prompt 30).
31. ~~**Fire Rate + Magnet** (Common): +8% FireRate and +15% PickupRadius per pick, on the existing attributes.~~
    Done (see Prompt 31).
31b. ~~**Fix: exact fire rate for held fire.**~~ Done (see Prompt 31b): a held burst stays inside GA_Fire on an exact
    shot schedule; the rifle fires exactly 600 rounds a minute.
32. ~~**Bigger Mags + Leech** (Common, Rare): +15% magazine size per pick (rounding decided here); heal 1 health per
    kill per pick.~~ Done (see Prompt 32): rounded up, no refill on a pick.
33. ~~**Loaded Dice** (Rare, MaxStacks 20): +5% chance per pick for a shot to deal double damage, rolled on the run
    stream.~~ Done (see Prompt 33): one roll per hit (`GSCombat::RollCriticalHit`), CritMultiplier 2 in
    DA_CombatSettings.
34. ~~**Piercing Rounds** (Epic): shots pass through 1 more enemy per pick.~~ Done (see Prompt 34).
35. ~~**Powder Keg** (Epic): enemies the player kills explode and damage enemies nearby; the blast grows per pick.
    Blast kills count as the player's.~~ Done (see Prompt 35): chains 0.1 s apart; a 25-blast chain peaks at ~29 ms
    warm.
35b. ~~**Health orbs** (not an upgrade): enemies the player kills have a chance (20%, run stream) to drop a health orb
    that heals 15 when collected (never over MaxHealth). A third pickup kind on the cash / XP pickup system; full-health
    players don't attract it; the RoundClear vacuum collects it; it doesn't expire.~~ Done (see Prompt 35b).
35c. ~~**Powder Keg: chance to explode.** Each stack adds a 3% chance (ChancePerStack in DA_CombatSettings, rolled on
    the run stream per player kill) that the enemy explodes; the blast is a fixed 30 damage (× Damage) in 3 m; MaxStacks
    34 (100%); chains roll the same chance after 0.1 s.~~ Done (see Prompt 35c).
36. ~~**Floating Shield** (Rare): +1 shield per pick; a shield takes a hit and comes back after 10 s. The damage order
    starts here (dash invulnerability → shield → Health).~~ Done (see Prompt 36).
37. ~~**Second Wind** (Legendary): survive one killing blow per pick at 30% health; the last step of the damage order.~~
    Done (see Prompt 37).
38. ~~**Floating Gun, part 1** (Epic): the projectile and the first gun (right shoulder). Its kills count as the
    player's.~~ Done (see Prompt 38).
39. ~~**Floating Gun, part 2:** the second gun (left shoulder) and the +10% damage / fire rate picks from the 3rd on.~~
    Done (see Prompt 39).

The M2b checkpoint (planned as Prompt 40) moved to Prompt 48, after the rework.

**Next: M2c — upgrade rework** (see **Design update — upgrade rework (M2c)** for the design, the rules and the open
questions). Each prompt updates the tests that assume the old design.

40. ~~**M2c docs.**~~ Done (see **Design update — upgrade rework (M2c)**; docs only).
41. ~~**Upgrade data and per-pick values:** the three categories (and Legendary abilities), the rarity multipliers
    (×1 / ×1.5 / ×2 / ×3) and whole-unit values (+1 / +2 / +3, no Rare) in data; a pick of a given rarity applies that
    much; weapon power and the per-weapon steps (the Floating Gun's levels become steps); Second Wind as charges.~~
    Done (see Prompt 41): offered picks stay Common until 42; picks 1 and 2 of the Floating Gun give its guns.
42. ~~**Offer roll and cards:** a rarity rolled per card on the run stream with the category weights (100 / 20 / 6 / 1;
    Abilities 100 / 10 / 3 / 0.5); the 0.8% Legendary ability chance; cards show the rolled rarity and the pick's value;
    the simulator.~~ Done (see Prompt 42). MaxWeapons and the first level-up's weapon card moved to 43.
43. ~~**Weapon slots and HUD:** three weapon slots in the top left, like the upgrade icons, filled in pick order (icon
    only); MaxWeapons 3 and owned-only weapons after that; a weapon card in the first level-up of a run (moved from 42).~~
    Done (see Prompt 43).
44. ~~**Overflow effects and no pick caps:** every MaxStacks removed; Loaded Dice past 100% gives a chance of a
    triple-damage hit, Powder Keg past 100% a chance of a double-size blast.~~ Done (see Prompt 44).
44b. ~~**Fix: slide and dash scale with Move Speed** (the snag found in 44): SpeedBoost / MaxSpeed / EndSpeed and the dash's
    Distance / ExitSpeed × MoveSpeed ÷ base walk speed (at least 1), kept per slide or dash.~~ Done (see Prompt 44b).
45. ~~**Endless levels:** no level cap; the XP needed per level grows by a fixed amount.~~ Done (see Prompt 45): 100 for
    level 2, +30 per level after that.
46. ~~**Razor Cards** (weapon).~~ Done (see Prompt 46): homing playing cards at the nearest enemy.
47. ~~**Barbed Wire** (weapon).~~ Done (see Prompt 47): a damaging ring around the player.
48. ~~**M2b + M2c tests + checkpoint:** tests for the M2b and M2c rules and a PIE checkpoint, like Prompt 28. Replaces
    the old Prompt 40.~~ Done (see Prompt 48 and **M2b + M2c checkpoint**). **M2b and M2c are complete.**

**Then more weapons** (each follows the rules for every weapon):

49. ~~**Dynamite** (weapon).~~ Done (see Prompt 49): a stick lobbed at the biggest group, a 3 m blast where it lands.
50. ~~**Lucky Coin** (weapon).~~ Done (see Prompt 50): a coin that bounces from enemy to enemy, each once per flip.
51. ~~**Molotov** (weapon).~~ Done (see Prompt 51): a bottle that leaves a burning patch for 4 s.
52. ~~**Tomahawk** (weapon).~~ Done (see Prompt 52): a tomahawk that cuts through a line of enemies and comes back.
52b. ~~**Fix: Dynamite and Molotov lead their target**, plus tidying from 49–52 (PROGRESS.md repair, faster weapon tests,
    the unity-build naming rule).~~ Done (see Prompt 52b).
53. ~~**Weapons checkpoint.**~~ Done (see Prompt 53 and **Weapons checkpoint**). **The weapons block is complete.**

**Next: M2d — cops, city and round flow** (after the weapons checkpoint, before M3; see **Design update — cops, city
and round flow (M2d)** for the decisions and open questions). Each prompt updates the tests that assume the old design.

54. ~~**M2d docs.**~~ Done (see **Design update — cops, city and round flow (M2d)**; docs only).
55. ~~**Connect Blender:** a Blender MCP server for this project, checked from a session.~~ Done (see Prompt 55); both
    servers checked after the restart.
56. ~~**Placeholder pipeline and the robber:** Blender → Unreal for low-poly placeholders (export, import, materials in
    the low-poly look), and the player's robber model on today's skeleton and animations.~~ Done (see Prompt 56).
57. ~~**Rename the enemies and give them cop models.**~~ Done (see Prompt 57).
58. ~~**Dodgeable ranged shots and the ranged cap.**~~ Done (see Prompt 58).
59. ~~**Roll-over rounds and the breather.**~~ Done (see Prompt 59).
59b. ~~**Fix: no aim laser on the Patrol Officer.**~~ Done after Prompt 60 (see Prompt 59b).
60. ~~**One hundred enemies:** the alive cap to 100 at 60 fps on the user's PC (profile and optimize).~~ Done (see
    Prompt 60).
61. ~~**Rusher** (unlocks in round 4).~~ Done (see Prompt 61).
61b. ~~**Pulled-back camera:** presets further back and higher, a wider aim view, tilt-shift off by default.~~ Done (see
    Prompt 61b).
61e. ~~**Camera preset 3 is the default.**~~ Done (see Prompt 61e). The presets and the tilt-shift strength become
    view-menu settings later.
61c. ~~**Rushers are at most 30% of a generated wave.**~~ Done after 61e (see Prompt 61c).
61d. ~~**The dash is earned.**~~ Done (see Prompt 61d).
61f. ~~**Crowd test: light cops.**~~ Done (see Prompt 61f): 3,000 at 112–122 fps (p95 under 10 ms).
61g. ~~**Crowd combat:** the light cops can be fought.~~ Done (see Prompt 61g). Notes for 61h and 61i:
    - Dynamite's neighbour count is the first suspect for frame cost with a big crowd.
    - Piles merge only within a round.
    - A crowd kill counts for the newest round today.
61h. ~~**The crowd in real rounds.**~~ Done (see Prompt 61h): every round's Beat Cops and Rushers are light cops
    (50 in round 1 to 3,000 from round 30), specials bought with crowd ÷ 50, roll-over at 10% left or 45 s.
61i. ~~**3,000 in real combat**, measured in parts.~~ Done (see Prompt 61i): every part passed, no saving needed.
    Suggestions from it (not scheduled):
    - Before the city (67): bound the flow-field rebuild to the cells near the player, or spread it over frames.
    - Pickups are the biggest named game-thread cost (about 1–1.3 ms with ~600 piles and the health orbs a full-health
      player leaves): cheaper idle pickups would help most.
    - The unexplained 13–24 ms game-thread spikes are the next thing to profile (Unreal Insights) if more cops are wanted.
62. ~~**Shield** (round 6).~~ Done (see Prompt 62). Note for 63–66 (from Prompt 61h): `MaxRangedShare` 0.4 now counts the whole wave, light cops
    included, so it limits nothing. Before a ranged special (Grenadier, Sniper, Drone) joins the pool, decide whether the
    cap should count the specials alone. (Decided in Prompt 64b: the specials alone, 50%.)
63. ~~**Heavy** (round 10).~~ Done (see Prompt 63).
63b. ~~**Fix: a type at its limit doesn't hold up the specials.**~~ Done (see Prompt 63b).
64. ~~**Grenadier** (round 8).~~ Done (see Prompt 64).
64b. ~~**Special enemies: twice as many, half ranged.**~~ Done (see Prompt 64b).
64c. ~~**A round clears with its crowd.**~~ Done (see Prompt 64c).
65. ~~**Sniper** (round 12).~~ Done (see Prompt 65).
66. ~~**Drone** (round 14).~~ Done (see Prompt 66). All eight enemy types are built.
66f. ~~**Fix: the Molotov and the Tomahawk don't aim at Drones.**~~ Done (see Prompt 66f; run before 66e).
66b. ~~**A run starts with the pistol only.**~~ Done (see Prompt 66b; run after 66f). Prompt 66e (it runs the full suite) is
    named in 66b; not planned here yet.
66g. ~~**Pistol animations.**~~ Done (see Prompt 66g; run after 66b).
66e. ~~**The House: names and colours.**~~ Done (see Prompt 66e and **Design update — the House and the Strip**).
67. ~~**The Strip.**~~ Done (see Prompt 67): the run map; the tests stay in the town.
67b. ~~**The crowd on the Strip.**~~ Done (see Prompt 67b): a flow field near the player only, walkable roofs, and a crowd
    that closes in as a swarm instead of single file (asked for during the prompt).
70. ~~**Design update — movement, fast levels and items.**~~ Done (docs only; see **Design update — movement, fast levels
    and items (2026-12-02)**). It replaces the old plan for 68 onwards.
71. ~~**Slide-hop and ramp boost.**~~ Done (see Prompt 71).
72. ~~**Faster levels.**~~ Done (see Prompt 72).
72b. ~~**Fix: the portal opens the Strip after tests.**~~ Done (see Prompt 72b).
73. ~~**Rerolls and Banish.**~~ Done (see Prompt 73).
74. ~~**The number cards.**~~ Done (see Prompt 74).
75. ~~**Fire Rate, Projectile Count and Size on every weapon.**~~ Done (see Prompt 75).
76. ~~**Raise the Stakes.**~~ Done (see Prompt 76).
77. **Run cash and banked cash.**
78. **Items:** Dash, Extra Jump, Floating Shield, Piercing Rounds, Leech, Powder Keg, Second Wind and Spiked Jacket as items
    (limits, the first item is Dash or Extra Jump).
79. **Slot machines** on the Strip's event spots (the 2026-11-24 design).
80. **Wall Kick.**
81. **Wall Run.**
82. **Momentum.**
83. **Trample.**
- **Then** the other gambling games (blackjack tables in Diamonds, bookies in Clubs, the poker hand handed in in Hearts,
  the roulette plaza), the rebalance (enemies retuned to the new level pace; the balance report and damage rebalance that
  were planned as 66c and 66d), remaking the older placeholders in Blender (planned as 68) and the M2d tests and
  checkpoint (planned as 69; its income numbers set the M3 prices). Not numbered yet.
- **Later, not in this block:** the Black Market sells starting movement items, a wider starting pull range, extra
  rerolls and banishes, and a grapple hook as a loadout gadget (replacing the upgrades NPC); Ground Slam maybe.

**Then M3** (after the M2d checkpoint; not planned in detail yet; each item needs its own prompt). From the decisions so far:
- The two-layer save (playthrough data: cash, owned items, loadout, total cash earned; prestige data, empty until
  prestige), with an upgrade step from save version 1.
- Item types: usable items (consumables, bought again to restock, used up in a run) and gear (bought once, one per
  loadout slot). Other types (abilities, powerups) are decided in M3.
- The static shop in the hub (a fixed catalogue, `TrySpendCash`), owned items in the profile, the hub loadout, and
  owned things applied at the start of the next run.
- Prices set from the M2d checkpoint's income numbers.

Suggestions from the M2 checkpoint (not scheduled): look at the DT_Waves → budget hand-off (round 6 is smaller than
round 5), and replace `gs.KillAll` play with real shooting before balance work. (The ranged share is decided: M2d
item 7.)

Decided (user):
- **Single-player first;** co-op is M6.
- **Upgrade choice:** the game pauses while an upgrade is being chosen.
- **Hub map:** a separate hub map with its own GameMode; `OpenLevel` between hub and town.
- **Extra Jump:** no cap (MaxStacks 0); it can be picked any number of times. The map boundary's ceiling
  (Prompt 21) limits the height.
- **Owned items:** shop purchases and casino prizes are stored in the profile (`OwnedItems`) and are active or
  usable from the start of the next run, by item type. Built in M3/M4.
  - Usable items (consumables) can be bought again to restock; using one in a run uses it up.
  - Gear is bought once and applies through the hub loadout (one item per slot, swapped in the hub) from the next
    run.
  - Other types (abilities, powerups) are decided in M3.
- **Static shop:** a fixed catalogue, never random or rerolled. Only the casino uses the hub random stream.
- **Prestige** (later milestone): an optional reset that wipes cash and all bought or won items for bonuses based on
  the playthrough's total cash earned. The profile gets two layers, playthrough data and prestige data, when the
  save layout changes in M3.
- **Flat economy:** cash and XP per enemy are the same every round, and so is the round clear bonus. There is no
  round scaling for drops.
- **Epic / Legendary upgrades:** Floating Gun, Piercing Rounds and Powder Keg are Epic and Second Wind is Legendary
  (M2b). The rarity weights are still placeholders. (Replaced by M2c: rarity is rolled per card.)
- **M2b upgrades** (after M2, before M3; the pool grows from 4 to 15). Every number is a starting value in data; no
  cap unless noted. (M2c replaces the rarities and caps below with rarity per card and no caps; the per-pick values
  become the Common values.)
  - Common: Fire Rate (+8% FireRate), Magnet (+15% PickupRadius, cash and XP orbs), Bigger Mags (+15% magazine
    size).
  - Rare: Dash Charge (+1 charge; the player starts with 1 instead of 2), Floating Shield (+1 shield; a hit uses one
    up, and it comes back after 10 s), Loaded Dice (+5% double-damage chance per shot, MaxStacks 20 = 100%), Leech
    (heal 1 per kill).
  - Epic: Floating Gun (a gun over the right shoulder, then one over the left, then +10% gun damage and fire rate
    per pick), Piercing Rounds (+1 enemy pierced), Powder Keg (+3% chance per pick that a kill explodes and damages
    nearby enemies; a fixed blast; MaxStacks 34 = 100%; changed in 35c).
  - Legendary: Second Wind (survive one killing blow per pick at 30% health).
  - Rules: the Extra Jump pattern (attribute + infinite stacking GE, DA_Upgrade_* asset, DA_UpgradePool,
    `gs.Upgrade.Grant` short name, `gs.Upgrade.List` line). Damage order: dash invulnerability → Floating Shield →
    Health → Second Wind on a killing blow. Floating Gun and Powder Keg kills are the player's (cash, XP orb,
    combo, Leech). New rolls use the run stream; all damage goes through GE_Damage. Single-player only,
    co-op-ready.
- **Second Wind** (Prompt 37): a killing blow uses one instead: back at 30% of MaxHealth, invulnerable for 2 s, and
  one stack of the upgrade is removed (the card's "Owned" and `gs.Upgrade.List` show what's left; picking it again adds
  one). Order: shields first, then Health, then Second Wind only if the hit would kill. Feedback: a strong screen
  flash, a sound and a "SECOND WIND" banner. The saving hit counts as damage taken (the Health it removed): it ends
  the kill combo and costs that round's no-damage bonus.
- **Floating Shield** (Prompt 36): a hit a shield blocks is not damage taken (the kill combo goes on, the no-damage
  round bonus is kept, run-stats damage taken doesn't change). The shield recharge pauses with the game.
- **Upgrade rarities and rerolls:** four tiers (Common, Rare, Epic, Legendary), rolled per card since M2c. The 3
  choices can be rerolled a limited number of times per run (3 to start). There is no skip.
- **Upgrade rework (M2c, Prompt 40).** Every number is a placeholder in data.
  - Categories: Stat Boosts (Damage, Fire Rate, Reload Speed, Move Speed, Magnet, Bigger Mags, Loaded Dice),
    Abilities (Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech, Powder Keg; Legendary abilities are
    a sub-group: Second Wind today, more later) and Weapons (automatic attacks: Floating Gun; Razor Cards and Barbed
    Wire next; Dynamite, Lucky Coin, Molotov and Tomahawk after the checkpoint).
  - Rarity is rolled for each card. A higher rarity gives a bigger pick: ×1, ×1.5, ×2, ×3. Whole-unit upgrades
    (Extra Jump, Dash Charge, Floating Shield, Piercing Rounds, Leech) give +1 / +2 / +3 and have no Rare version.
  - Rarity weights per card: Stat Boosts and Weapons 100 / 20 / 6 / 1; Abilities 100 / 10 / 3 / 0.5.
  - Legendary abilities have no rarities: each card has a fixed 0.8% chance to be one, and a pick adds one charge.
    Second Wind charges are used one at a time; the next can save the player once the last one's invulnerability
    has ended.
  - Weapons: at most `MaxWeapons` 3 different weapons per run; until then any weapon can be offered, after that only
    the owned ones, as upgrades. The rifle and pistol aren't part of this. The first level-up of a run always
    includes one weapon card.
  - Weapon picks: the first pick gives the weapon. Every pick adds weapon power equal to its rarity multiplier; the
    first pick adds the multiplier − 1, so a Common first pick is the plain weapon. Each point of power is one
    upgrade step, defined per weapon.
  - Every weapon: attacks on its own; damage × the player's Damage, can crit (Loaded Dice); Piercing Rounds doesn't
    apply; its kills are the player's; it doesn't act while the player is dead, in a safe zone or while the game is
    paused; exact schedule (as Prompt 31b); no collision; a new run removes it.
  - No pick caps. Loaded Dice past 100% becomes a chance of a triple-damage hit, Powder Keg past 100% a chance of a
    double-size blast.
  - Endless levels: no level cap; the XP needed per level grows by a fixed amount instead of 25%.
  - HUD: three weapon slots in the top left, like the upgrade icons, filled as weapons are picked. Icon only.
  - The roll (Prompt 42): per card the Legendary ability chance first, else an upgrade by AppearanceWeight across the
    three categories and a rarity from its category's weights. A whole-unit upgrade's Rare roll counts as Common.
- **Casino bets** risk cash only, never owned items.
- **XP pickups:** XP comes from pickups enemies drop, not instantly on the kill.
- **Map boundary:** every map has invisible walls around the play area and a ceiling, blocking pawns only.
- **Cops, city and round flow (M2d, Prompt 54).** Every number is a placeholder in data.
  - Theme: cops and robbers. The player is the robber, out to get all the cash; the enemies are law enforcement. The
    project and code names (BanditBaller, GS) stay.
  - Setting: runs take place in a city; the hub stays the black market and casino. A 500 × 500 m city graybox with
    a 100 m ceiling replaces the 300 × 300 m town (75 m ceiling) later in M2d.
  - Look: low poly (faceted, flat shaded, clean blocks of colour, no texture detail) with high-quality shaders and
    lighting (coloured rim light, glowing emissives with bloom, coloured shadows, soft gradient skies); reference
    RevenBlade. The art pass is still M5; placeholders follow the look until then.
  - Placeholder models are made in Blender, not from engine shapes: the robber and every enemy, very basic low poly
    with props (cap, baton, carbine, shield), on today's skeleton and animations (no new animations yet).
  - Names: MeleeBandit → Beat Cop (baton), RangedBandit → Patrol Officer (carbine); the code keeps the old names
    until Prompt 57.
  - Ranged enemies fire visible, dodgeable projectiles (about 28 m/s, aimed at where the player was when fired, no
    lead); the aim warning and the burst stay; no enemy uses hit-scan.
  - At most 40% of a generated wave is ranged (all ranged types together), for now.
  - Eight enemy types unlock by round (no wanted level, no agency tiers): Beat Cop 1, Patrol Officer 2, Rusher 4,
    Shield 6, Grenadier 8, Heavy 10, Sniper 12, Drone 14. Rusher: half health, ×1.5 speed, packs of 4–6, a quick weak
    hit. Shield: blocks the rifle, pistol and weapon projectiles from the front (area damage, Piercing Rounds and side
    or rear hits get through), breaks after enough damage into a normal cop, slow, melee bash. Grenadier: 12–20 m
    away, a grenade every 4 s with a 1.5 s red circle, doesn't hurt enemies. Heavy: ×8 health, slow, a ground slam
    with a 3 m circle 1 s before it lands, ×4 cash, always drops a health orb. Sniper: 30–45 m away on the ground, a
    laser follows for 1.5 s, locks and flashes 0.4 s, then one very fast visible heavy shot along the locked line
    (moving or dashing dodges it, cover blocks it). Drone: flies over cover at about 3 m, low health, hovers, beeps
    before shooting, dodgeable shots, explodes when shot down and hurts nearby enemies, never the player.
  - Alive cap 30 → 100 in M2d, holding 60 fps on the user's PC. Thousands at once (like Megabonk) is a later,
    undesigned block.
  - Roll-over rounds: rounds stay but feel continuous. The next round's enemies start arriving when only a few of the
    current round are left, with no countdown; a steady stream instead of a few batches; the round-clear bonus as a
    small pop-up while play goes on. Level-ups still pause for the card pick.
  - A 10-second breather every 10 rounds; a boss goes there later.
  - M2d ends with a checkpoint whose income numbers set the M3 prices.
- **3,000 enemies on screen (Prompt 61f).** The goal is 3,000 enemies on screen at once, and it is now the project's top
  priority.
  - The crowd test came first, as a test that changes nothing in the game. It is done: 3,000 at 112–122 fps.
  - Turning the light cops into the real Beat Cops and Rushers is suggested next, not scheduled (see Prompt 61f).
  - Measuring at 2,000 straight after 500 (skipping 1,000) and then 3,000 was the user's call.
- **The House and the Strip (Prompt 66e).** It replaces the cops theme and the planned city (see **Design update — the
  House and the Strip**).
  - A roguelike built around gambling; it plays as before, and gambling events in the run are the highlight. Motto: "The
    House always wins".
  - The enemies are the House's casino security (no police); the player is still the robber; the hub stays the Black
    Market.
  - The run map is the Strip: a neon casino boulevard at night, 400 × 400 m, four quarters named after the card suits,
    a roulette wheel in the central plaza (Prompt 67).
  - Events pay mostly in items; the hub's gambling is where money is made. Planned: slot machines everywhere, blackjack
    in Diamonds, bookies in Clubs, a poker hand collected across the map and handed in in Hearts, the roulette plaza.
  - On screen: Bouncer, Runner, Armed Guard (Shield, Heavy, Grenadier, Sniper, Drone unchanged), "guards" for the crowd;
    code, asset and test names stay. Every House enemy carries the House's red and a part that shows at night.

Still open from M2: more DA_LevelRewards entries.

## Later — thousands of enemies

Not designed yet; noted in Prompt 60. The long-term goal is thousands of enemies at once (like Megabonk). Today every
enemy is a full character (CharacterMovement, a StateTree AI controller with sight, an ability system, a skeletal mesh
with animation), and 100 of them cost about 6.7 ms of game thread in PIE. Thousands need a lighter kind of enemy for the
common types (for example Mass entities with instanced or vertex-animated meshes and simple steering), with full
characters kept for the few special ones. Nothing about it is decided.

Prompt 61f tested that lighter kind (a manager with arrays, a flow field and VAT-animated instanced meshes; not Mass):
3,000 light cops run at 112–122 fps on this PC, and the crowd alone would reach 60 fps at roughly 10,000–11,000. What
building it into the game would take is listed under Prompt 61f. Prompt 61g made them fightable (every weapon, the kill path, piles).
61h puts them in real rounds, and 61i measures 3,000 in real combat.

