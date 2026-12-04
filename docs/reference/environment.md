# Environment gotchas

How this machine, the editor and the MCP tools behave (moved from Known issues in docs/PROGRESS.md in Prompt 67c). Read
before measuring frame time, scripting the editor or PIE, or working with Blender.

**Environment gotchas**:
- Uncapped frame timing in PIE (Prompt 61f):
  - The editor caps the tick rate at `UnrealEdEngine_0.SmoothedFrameRateRange` (upper bound 120) whatever `t.MaxFPS`
    says. Raise it in memory and put it back.
  - A separate PIE window reports 0 for the render thread time. Measure in the editor viewport: F11 immersive with the
    editor maximized is 2560 × 1392 on the 2560 × 1440 monitor.
  - PIE uses the editor's automatic screen percentage. Force 100 with `r.Editor.Viewport.OverridePIEScreenPercentage 0`
    and `r.ScreenPercentage 100`.
  - A `shot` costs a few hundred ms in its frame, so take screenshots between timing samples.
- Editor Python: `console_command("py \"<absolute path>\"")` runs a script file with the full `unreal` module. Output is
  in the `LogPython` lines of the log. The MCP `ProgrammaticToolset` can only chain tool calls.
- Blender's safe mode refuses `bpy.data.libraries.load` (appending from another .blend). Import the FBX export instead.
- Windows Smart App Control blocks freshly built unsigned DLLs: the editor shows "Bad Image … 0xc0e90002" and "The game
  module 'BanditBaller' could not be loaded". Check `Microsoft-Windows-CodeIntegrity/Operational` (events 3077 / 3118). It
  switched to On on 2026-11-22 and the user turned it off. A shipped build needs code signing (release milestone).
- The Claude desktop app is an MSIX package: files its child processes create under `%APPDATA%` / `%LOCALAPPDATA%`
  land in `%LOCALAPPDATA%\Packages\Claude_pzs8sxrjxfjjc\LocalCache` instead. Run uv installs and updates (and anything
  else that must write real AppData files, like the Blender add-on) in a normal PowerShell from the Start menu
  (Prompt 55).
- There is no Python on this machine (`python` isn't found). uv has its own managed Python 3.15.2 since Prompt 55 (used
  by uvx only; still no `python` on PATH). Use PowerShell, the Edit tool, or MCP's
  `ProgrammaticToolset`.
- Bash heredocs with quotes fail. Write to the scratchpad and append instead.
- After `ObjectTools.set_properties` on a Blueprint CDO, run `BlueprintTools.compile_blueprint` before
  saving/PIE, or spawned instances keep the old value.
- With the editor in the background PIE runs at about 3 FPS. Set
  `EditorPerformanceSettings.bThrottleCPUWhenNotForeground` false in memory for timing work.
- Round 1 Combat starts 3 s into PIE. Send `gs.God 1` / `gs.Round.Pause 1` right after starting PIE, or the wave
  can kill the player first. Starting PIE and typing the commands in the same `ProgrammaticToolset` script avoids
  that race. Slow Slate lookups in between can let the wave kill the player.
- `ObjectTools.set_properties` refuses an array whose size and elements both change ("insertion points are
  ambiguous"). To append a GE modifier, read the array, append a deep copy and set it back in one script.
- The MCP toolset registry needs typed containers in tool signatures (`dict[str, float]`, `list[...]`). A bare `dict`
  fails registration of the whole `BanditBallerTools` toolset (`LogPython: Error: … missing specification for
  contained type`), so nested results are returned as JSON text. Restart the editor after Python edits.
- Screenshots: `CaptureEditorImage` → `AssetTools.write_file` into `Saved/` as `.txt` (only .csv / .html / .json /
  .md / .py / .txt are allowed), then base64-decode with PowerShell. `SlateInspectorToolset.PressKey` (key names
  like `Two`, `R`, `Gamepad_DPad_Right`) sends real key presses to the focused widget, e.g. the choice screen.
- MCP calls now arrive within a frame or two (since the Prompt 56 session; earlier notes say 1–3 s). Wait with
  PowerShell `Start-Sleep` between a command and what should follow it (a run before a slide, a camera blend before a
  screenshot); `slomo 0.1` helps catch a move mid-way. Screenshots: `console_command("shot")` →
  `Saved/Screenshots/WindowsEditor/`.
- The `cd` in a Bash call moves the session's working directory for later calls; a folder can't be renamed while a
  shell sits in it ("in use").
- Holding an input in PIE from MCP: the engine console commands `Input.+key <Key>` / `Input.-key <Key>` hold and
  release a key (`LeftMouseButton` holds fire). Reads inside one `ProgrammaticToolset` script all come from the same
  frame (no world time passes between calls in a script), so read changing values across separate tool calls.
- Level-ups pause the game (upgrade offers). Tests or PIE sessions that need world time after a level-up must pick
  the offers (`gs.Upgrade.Choose 0`, `PickAllUpgradeOffers` in tests).
- NavMesh from MCP: `RebuildNavigation` in the editor console rebuilds it. `ShowFlag.Navigation` doesn't show up in
  `CaptureViewport`, so check islands with `Map.TownLayout`. A `NavModifierComponent` uses each collision element's
  bounding box (a cylinder becomes a square), so it is no good for clearing the inside of round meshes.
- `CaptureEditorImage` returns about 1 MB of base64. Write it to a file inside the script
  (`AssetTools.write_file`, `file_path` absolute under `Saved/`) rather than returning it.
