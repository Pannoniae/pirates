# Render oracle: the Direct3D 9 stream of the original against ours

The same view is captured from the original exe and from ours with apitrace's D3D9 tracing wrapper, then compared
draw by draw. The question it answers: "what does the original send to Direct3D for this frame that we do not, or
send differently?" (shaders, textures, vertex formats, render / sampler / stage states, constants, render targets,
screen-space geometry). Pixels come second (snapshot.py).

## Fetch

    python tools/render_oracle/fetch_apitrace.py            # the pinned version (apitrace.lock.toml)
    python tools/render_oracle/fetch_apitrace.py --latest   # the latest release; rewrites the lock

Into `artifacts/apitrace/<tag>/{win32,win64}/` (the GitHub release's 7z archives, sha256 checked against GitHub's
digest and the lock; unpacked with 7-Zip). Pinned: 14.0.

## Capture

    python tools/render_oracle/capture.py views
    python tools/render_oracle/capture.py original <view> [--seed 1] [--frames N] [--size 1024x768]
    python tools/render_oracle/capture.py ours <view> [--dxvk] [--size 1280x720] [--exe-dir build\msbuild\x64\Release]

Output: `build/render_oracle/traces/<view>/<side>.trace` (+ `.json`), side = `original`, `ours`, `ours_dxvk`, with
`_<w>x<h>` when the size is not 1024x768.

- **Original**: `build/render_oracle/RenderOracleOriginal` (exe copy, the repo root's DLLs, junctions to Assets / miles
  / custom, apitrace's 32-bit `d3d9.dll`). Launched by `tools/oracle/dump.py`'s `Run` (off-screen, never activated,
  no display mode change, no Num Lock, single-instance check answered, killed in a finally); Config.ini in
  `Documents\My Games\RenderOracleOriginal`. The debugger patches the main menu's action table (choice 0 -> the
  view's developer action, table at 0x7253c0) and jumps from after LoadGameModels to the menu's switch (2bbb1). The
  random state is pinned as in the logic oracle. The capture ends N RenderFrame calls after the view's entry function
  by sending the game thread into ExitProcess (the wrapper flushes on detach). ShowMessageBox calls are logged.
- **Ours**: `build/render_oracle/RenderOracleOurs` (a copy of the exe directory given by `--exe-dir`, default
  `build\devbuild\x64`; never run in place), under cdb with `/headlesstest /mode=<action> /script=menu.txt`.
  apitrace's 64-bit wrapper is put there as `d3d9x64.dll` (the name our exe imports Direct3D from) and forwards to the
  system d3d9; `--dxvk` points it at DXVK instead (`APITRACE_FORCE_MODULE_PATH` = a sub folder with DXVK's d3d9.dll).
  Same pins in cdb: the rand state written at rand+9 (after `__acrt_getptd`, state at +0x28) at the first rand after
  InitializeWorld's entry, the k-th srand after it gets seed + k + 1. Every gameplay fix is off.
- Both sides: the user's detail settings (DisplayShadows 1, TrilinearFiltering 1, DisableShaders 0,
  AdvancedLighting 1, WaterDetail 3, WorldDetail 5, ObjectDetail 2), windowed, AudioSystem 0, no intro.
- Nothing launches while a Pirates!.exe / pirates64.exe not started from build\ is running (waits up to `--wait`).
  The foreground window before / after is recorded (process id and title) so a change by the user is told apart.

### Views

| view | how | ends |
|---|---|---|
| sailing_town | quick start (menu action 6): at sea outside the start town (seed 1: Leogane) | RenderFrame 100 after PlayCareer (the town card opens at ~114) |
| tavern | quick start, the start town's card answered "tavern" (ShowTownCard forced to 1 on both sides) | 60 after VisitTavern |
| shipwright | the same, answered "shipwright" (3) | 250 after VisitShipwright (the transition fade ends at ~140 in the original) |
| landbattle, shipbattle, duel | developer actions 5, 3, 1 | defined, not yet run |

`open_sea` is not defined yet (quick start + steering held, or a ship position written).

## Compare

    python tools/render_oracle/diff.py <view> [--ours ours_dxvk] [--frame -1] [--list] [--full] [--draw N ...]
    python tools/render_oracle/verts.py <view> <side> [--tex SUBSTR] [--last N] [--calls A-B] [--quads]
    python tools/render_oracle/snapshot.py <view> [--side original]

- `d3dtrace.py` runs `apitrace dump` once (cached `.dump`), parses every call, replays the device state from the start
  (state blocks included) and records each draw: render target / depth / viewport / clears before it, declaration or
  FVF + stride, primitive type and counts, index buffer size, textures per stage, shaders, render / sampler / stage
  states, shader constants. Texture identity = `WxH FORMAT#sha1` of the level-0 bytes uploaded (blobs dumped for those
  memcpy calls only); render targets are `RT:WxH FORMAT`. Shader identity = version, constant-table names and a hash
  of the instructions (apitrace prints the bytecode as disassembly); constants are compared by name, and for assembled
  programs (no table) by every register the code reads.
- `diff.py`: per side the device, render targets, texture formats (created and bound), passes, shader pairs; then the
  alignment per render target (in-order strict match first, then looser keys) with the unmatched draws on each side;
  then the most frequent differing fields, and a table of differing shader constants. Fields that cannot matter are
  dropped (blend factors with blending off, stage ops under a pixel shader, samplers without a texture, ...).
- `verts.py`: screen-space positions (pixels) and texture coordinates of the selected draws, from the vertex / index
  buffer contents rebuilt out of the trace's Lock + memcpy blobs and the transforms (fixed function or pre-transformed
  only; under a vertex shader positions are not projected).
- `snapshot.py`: a PNG of the frame, replayed by the 32-bit `d3dretrace --headless` under dbg.py with the original's
  desktop guards (window off-screen and never activated, CREATE_NO_WINDOW) and a watchdog that kills the replay if any
  of its windows is visible on the screen. It replays on the system d3d9; our 64-bit traces replay too (so a PNG of
  ours shows our call stream on the system D3D9, not what DXVK makes of it).

## Known differences (status as of the last rerun)

Rerun the view's captures and diff to update a row. "Open" = still in the stream of the last capture of ours.

| view | difference (original -> ours) | how it shows in diff.py | status |
|---|---|---|---|
| sailing_town | NSB programs missing: terrain cells etc. on the fixed-function pipe | shader pairs FF; 16+12 vs 3+3 created | closed (port.patch ResolveShaderFileName; 05:10 build) |
| sailing_town | one assembled pair never created: vs 45a01e73 + ps 53c7c076 (two scrolling textures x vertex colour, fog) | shader sets (see NOTES) | open |
| tavern, shipwright | stage 0 MAG/MIN filter LINEAR -> POINT on almost every draw | samp 0.MAGFILTER / 0.MINFILTER | open |
| sailing_town (HUD) | HUD sheet MIPFILTER LINEAR -> NONE | samp 0.MIPFILTER | open |
| tavern | multi-textured characters: stage 1 and stages 2..3 textures swapped (same stage ops) | tex 1 / tex 2 / tex 3 | open |
| shipwright (all town scenes) | transition overlay fade: 204 -> 0 in ~140 frames vs 236 -> 32 after 245 (linear) | ours-only screen-copy quads late in the scene | open |
| shipwright | 7 far billboards per pass (512x512 DXT5 atlas #6730e0f8, uv outside the cell, WRAP) | ours-only draws | open |
| sailing_town, shipwright | fog / clear colour (0xFF75B1D9 vs 0xFF677AB9; 0xFF9D9B92 vs 0xFF6D7AA8), sky dome 4x4 texels | rs FOGCOLOR, clears before, psc/vsc c0/c9, tex 4x4 X8R8G8B8 | open |
| shipwright | directional light (vs#990daee1 c10) | vsc c10 | open |
| shipwright | ship model on the ship card (sloop rig vs square rig) | PNG pair | open |

## Limits

- Timing: both games run in real time under a debugger; animation phase, the camera's drift and dynamic meshes differ
  slightly between the two sides. Compare structure, not exact values (transforms are not compared; constants are
  printed, matrices included).
- Draw alignment is heuristic. Skinned characters with the same vertex format can be paired with the wrong partner at
  the loose levels: read level 3 / 4 pairs with care.
- The original's run ends with a fault in another thread during ExitProcess now and then (`fault` in the json); the
  trace is complete when `frames` reached the target.
- Not compared yet: vertex buffer contents of matched draws (verts.py can rebuild them), texture contents uploaded at
  run time beyond level 0, DXVK's own rendering (the stream through DXVK equals the stream through the system d3d9 for
  sailing_town; a replay through DXVK would need the 64-bit replayer under a 64-bit guard).
- The 32-bit replayer replays our traces on the system D3D9 only.
