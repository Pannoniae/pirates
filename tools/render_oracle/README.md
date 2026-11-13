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
  the newest settled build, see "Which exe"; never run in place), under cdb with `/headlesstest /mode=<action> /script=menu.txt`.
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
| townmenu | quick start, the start town's card itself (not answered) | 60 after ShowTownCard |
| governor / merchant | quick start, card answered "talk" (0) / "merchant" (2) | 120 after SpeakToLeader / VisitMerchant |
| open_sea | quick start, card answered 6 ("sail away") | 300 after the answer |
| mainmenu | no action: the main menu waiting (ours: no /mode, no script) | 60 after its ShowMessageBox |
| landbattle | developer action 5 (RunLandBattle(26)): troop placement | 200 after RunLandBattle |
| shipbattle | developer action 3; WaitForKey answered 0, the first 6 boxes (difficulty, ...) answered 0 | 200 after DoShipBattleCore |
| duel | developer action 1; the first 8 boxes answered 0 (stage, difficulty, time, nationality, ...: a ship deck at noon) | 200 after DuelTestMenu |
| dance | developer action 4; difficulty and ballroom boxes answered 0 (`boxes=2`) | 200 after Dance |
| sneak | developer action 2; its first 3 boxes answered 0 (ours: RunSneakDemo is inlined, so the boxes after the main menu's) | 200 after RunSneakDemo (ours: SneakAroundTown) |

Developer screens do not go through InitializeWorld: the random pins are armed at the view's entry on both sides.
Not reached: the pause menu's map page (`map`): it needs a key press in the running sailing loop (on the original:
a posted WM_KEYDOWN to its off-screen window or an answered GetInput; on ours: a script line), or a direct call of
ShowMap with its seven arguments from the debugger. Not attempted.

`bash tools/render_oracle/run_all.sh [view ...]` captures, diffs and snapshots views on both sides (log in
build/render_oracle/run_all.log, diffs in build/render_oracle/diff_<view>.txt).

### The game clock is pinned

By default both sides run on the same game clock: the exe's QueryPerformanceCounter import (GetElapsedSeconds ->
GetInputLogTime -> UpdateInputLogTime, and anything else in the exe that reads QPC) is pointed at a stub that returns
a counter the debugger advances by 1/30 s of the real frequency at every RenderFrame. Frame N after the view's entry
is the same game time on both sides (fades, animation phases, scrolls, ship motion). DLLs keep the real clock; frame
pacing (timeGetTime) is untouched. `--real-clock` turns it off. `<side>_flash.tsv` logs per frame the previous
frame's dt and the screen flash's duration / elapsed.

### Which exe

`--exe-dir` defaults to the newest of build/devbuild_render/x64 and build/msbuild/x64/Release whose pirates64.exe
has not changed for 60 s (a build in progress is waited for). The json next to each trace records the folder used.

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
- `vbdiff.py`: the vertex and index bytes each matched draw reads (every declared stream, its vertex range; its
  index range), original against ours: "same", or the differing vertices decoded side by side.
- `snapshot.py`: a PNG of the frame, replayed by the 32-bit `d3dretrace --headless` under dbg.py with the original's
  desktop guards (window off-screen and never activated, CREATE_NO_WINDOW) and a watchdog that kills the replay if any
  of its windows is visible on the screen. It replays on the system d3d9; our 64-bit traces replay too (so a PNG of
  ours shows our call stream on the system D3D9, not what DXVK makes of it).

## Known differences that are not bugs

diff.py labels these "(known <letter>: ...)" on the line; do not chase them.

| | difference | why | how it shows |
|---|---|---|---|
| a | tavern crowd textures crew_N_tav.dds (ours) vs crew_N.dds (original) | our PIRATES_BUGFIX for the original's misspelt texture names (scene/CrewModels.cpp CREW_SECOND_TEXTURE) | tex 0: 256x256 crew_N.dds -> 512x512 crew_N_tav.dds |
| b | POINT filter, CLAMP addressing, stage-1 PROJECTED texture transform, black linear table fog in the original | leftovers of D3DX's start-up state blocks the original's state cache does not know about; they last until normal play resynchronises each state (docs/engine_changes.md 14). Our engine resyncs (`--no-resync` captures ours with PIRATES_D3DX_RESYNC=0, which shows them too). The `<view>_warm` views play first (quick start, tavern, sail away) | samp MAG/MIN POINT -> LINEAR, ADDRESS CLAMP -> WRAP, tss TEXTURETRANSFORMFLAGS PROJECTED -> DISABLE, rs FOG* |
| c | interface sheets MIPFILTER LINEAR (original) vs NONE (ours) | the textures have one level on both sides: inert | samp N.MIPFILTER on a single-level texture |
| d | the main menu's version text has more glyphs on ours | our build id | prim / ib counts in mainmenu |
| e | particle sprites (fx_fire_glow, fx_fireswirl) present on one side only | random flicker | unmatched draws with those textures |
| f | cloud billboards (cloud_bw.dds) present on one side only | the random sky layout, if it still differs after the random pin | unmatched draws with cloud_ textures |
| g | terrain blend weights (COLOR1 / COLOR2 streams) one LSB apart in a few vertices | float rounding in the packer | vbdiff.py, streams 2 / 3 |

Texture names: `python tools/render_oracle/texname.py --all` hashes every DDS under unpacked/ into
build/render_oracle/texnames.tsv (diff.py shows `<label>=<file>.dds` from it); `texname.py <prefix>` names one.
Stage arguments: diff.py drops the arguments of a disabled colour / alpha operation (and the unused argument of
SELECTARG1 / SELECTARG2) and reads CURRENT on stage 0 as DIFFUSE, so inert argument leftovers do not show.
A capture of a build without PIRATES_BUGFIX (`--exe-dir` at it, once one is made) would remove row a.

## Known differences (status as of the last rerun)

Rerun the view's captures and diff to update a row. "Open" = still in the stream of the last capture of ours.

| view | difference (original -> ours) | how it shows in diff.py | status |
|---|---|---|---|
| sailing_town | NSB programs missing: terrain cells etc. on the fixed-function pipe | shader pairs FF; 16+12 vs 3+3 created | closed (port.patch ResolveShaderFileName) |
| sailing_town | one assembled pair never created: vs 45a01e73 + ps 53c7c076 (two scrolling textures x vertex colour, fog) | shader sets (NOTES) | open |
| tavern, shipwright, townmenu | stage 0 MAG/MIN LINEAR -> POINT on almost every draw | samp 0.MAGFILTER / MINFILTER | closed (both LINEAR) |
| sailing_town, landbattle, dance, developer menus | stage 0 POINT in the original, LINEAR in ours; the original's POINT is a state-cache desync and path-dependent (open_sea after a town visit is LINEAR) | `filters.py`; PNG pairs + 2x crops in traces/landbattle, traces/sailing_town (also 1600x1200) | decision (the user picks the look) |
| landbattle | samplers 2, 3 ADDRESSU/V CLAMP -> WRAP (16 draws) | samp 2/3 | open |
| dance | stage 0 and 1 ADDRESSU/V CLAMP -> WRAP (259 / 41 draws); stage 1 TEXTURETRANSFORMFLAGS PROJECTED -> DISABLE (39) | samp 0/1, tss 1 | open |
| every view (interface) | interface sheets MIPFILTER LINEAR -> NONE | samp 0.MIPFILTER | open |
| tavern | multi-textured characters: stage 1 and stages 2..3 textures swapped | tex 1 / 2 / 3 | closed |
| tavern | ~96 crowd draws bind 512x512 DXT1 variants where the original binds 256x256 DXT1; 6 small sprites (candles / glows) not drawn | tex 0; original-only | open |
| governor | stage 3 TEXTURETRANSFORMFLAGS PROJECTED -> DISABLE | tss 3 | closed in the latest build (still in dance, stage 1) |
| governor | stage 0 COLORARG2 / ALPHAARG2 DIFFUSE -> CURRENT (70), stage 1 ALPHAARG1 TEXTURE -> CURRENT (118) | tss 0/1 args | open (new in the latest build) |
| governor | one character (7 parts) missing from the two 512x512 RT passes | original-only draws | open |
| shipwright (all town scenes) | transition overlay fade | ours-only screen-copy quads | not a difference (time-based; identical under the pinned clock) |
| shipwright, landbattle | far billboards from the 512x512 DXT5 atlas #6730e0f8 (uv outside the cell, WRAP) | ours-only draws (2 per pass) | open |
| sailing_town, shipwright | fog / clear colour, sky dome texels, light direction | rs FOGCOLOR, clears, vsc c10 | not a difference (time-of-day drift; equal under the pinned clock) |
| sneak | fog ON (black, table + vertex LINEAR, start 0, end 1.0) on 255 draws in the original, OFF in ours: the original's town is nearly black, ours fully visible; 2 normal-mapped draws (BINORMAL/TANGENT decl) original-only | rs FOG*; PNG pair | open |
| landbattle, dance, duel, sneak | sampler ADDRESSU/V CLAMP in the original, WRAP in ours (stages vary per view) | samp N.ADDRESSU/V | open |
| shipbattle | all 575 draws match; only the stage-0 filter and the interface MIPFILTER differ; HUD reload text differs at the same pinned frame | - | timing (a clock outside the QPC pin?) |
| duel | stage 1 ALPHAARG1 differs both ways (28 draws); background fighters differ | tss 1 | open |
| open_sea | the player's ship ends ~1100 units elsewhere after leaving the town (same clock and seed) | transforms / constants | open (logic, not rendering) |
| shipwright | ship model on the ship card (sloop rig vs square rig) | PNG pair | open |
| sailing_town | terrain blend weights (COLOR1/2 streams) 1 LSB apart in a few vertices | `vbdiff.py` | open (rounding in the packer) |

## Limits

- Timing: both games run in real time under a debugger, and our frames are much shorter (about 3 ms against the
  original's 5..27 ms in the harness), so frame N is a different game time on each side. **Never compare a
  time-dependent quantity (fades, animation phase, scrolls, camera drift) per frame**: compare it against the game's
  clock (`<side>_flash.tsv` logs the frame's dt and the screen flash's elapsed / duration per frame on both sides) or
  pin the clock. Compare structure, not exact values (transforms are not compared; constants are printed, matrices
  included).
- Draw alignment is heuristic. Skinned characters with the same vertex format can be paired with the wrong partner at
  the loose levels: read level 3 / 4 pairs with care.
- The original's run ends with a fault in another thread during ExitProcess now and then (`fault` in the json); the
  trace is complete when `frames` reached the target.
- Not compared yet: vertex buffer contents of matched draws (verts.py can rebuild them), texture contents uploaded at
  run time beyond level 0, DXVK's own rendering (the stream through DXVK equals the stream through the system d3d9 for
  sailing_town; a replay through DXVK would need the 64-bit replayer under a 64-bit guard).
- The 32-bit replayer replays our traces on the system D3D9 only.
