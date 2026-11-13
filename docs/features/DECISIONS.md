# Feature and fix decisions (user)

Read with `widescreen.md`, `alt_tab.md`, `controls.md` in this directory: these answer their open questions.

## 2026-11-13

**The deliverable**: "x64 + with alt-tab fixed + widescreen fixed (and modern resolutions added!) + WASD controls".

**Build target**: x64 only; no 32-bit modern stepping stone ("Yeah fuck that, let's do x64"). The first run and
all testing are `pirates64.exe`.

**Packaging**: "a quick drop into game dir kinda deal": the release is unpacked into the player's existing
install and run from there; it uses that install's assets. **Flat, straight into the game's root folder**: no
subfolder, no launcher ("this shit is confusing and that's a kludge solution. Cut it. Let's just drop into the
folder, I don't care if it messes up the original"). DXVK's DLL is then renamed so the original keeps working
("we could just rename the d3d9 dll so we're nice to the og game"): it ships as `d3d9x64.dll`, which the modern
x64 build imports through its own import library (`third_party/d3d9x64/d3d9x64.def`). `Config.ini` is written in
the game folder (fallback: the original's My Games location, as `Config64.ini`); saves stay in My Games. The PDB
ships ("Yes we can ship the pdb"; `--no-pdb` leaves it out).

**The release artefact**: one self-contained `.7z` with every dependency in it ("has all the dlls / deps / miles
shit in it, extract into game folder, launch pirates64, play"), produced by `build.py` as in the user's other
projects. Implemented in as2's shape: `python build.py -b` builds and packs `release/Pirates64.7z`; plain
`python build.py` packs what is built; `--dev` only builds
(`checks/lanes/packaging.md`).

**Features are built now**, alongside the build and quality work, not after the first run ("Why don't we do the
three features now? Overlapping the other crap so we're done faster").

**Widescreen**
- Any aspect ratio, ultrawide included; no 16:9 bool ("it should work with all aspect ratios / ultrawide").
- Authored 4:3 scenes on wide displays: cap the aspect per scene. Yes.
- Pillarbox bars: black. Yes.
- HUD anchored to screen edges: later, not in the first deliverable. **Superseded the same day** after he played at
  2560x1440: "we really gotta fix the UI aspect ratio, especially the floating elements on the sailing view.
  1. city names aren't on the edges (they're 4:3). 2. the wheel / visual numpad aren't on the edge. shit like that".
  Edge-anchored groups go to the real edges; centred elements stay; one `Config.ini` key, `[Modern] HudAnchor`
  (1 default, 0 the centred 4:3 HUD).
- In black-barred scenes the HUD sits "at the edge of visible, so if it's black-barred then yes, inside the scene".
- Ultrawide: "Capping at 16:9 makes sense": the HUD panels anchor to a centred 16:9 box on screens wider than 16:9.
  The off-screen city names point at the world and use the true screen border.
- The world map page: "Wider IMO": a wider view of the sea on a wide screen, not a 4:3 parchment with bars.
  **Parked** later the same day: "IDK about the map, to be honest. I really just want to finish this up and test".
  The code stays behind `WIDESCREEN_WIDE_MAP` (render/Widescreen.h), off: the map page is the centred 4:3 chart.
- Authored scenes: first "I wouldn't widen those" (4:3 with bars), then, after seeing the uncapped shipwright dock,
  "what's wrong with keeping shit like this 16:9? I don't see any problems there", and finally "Just make all that
  3d crap 16:9 who cares": every authored 3D set (town scenes, duels, dance, cutscenes, the shipwright) is shown up
  to 16:9, a centred 16:9 picture with black bars on a wider screen. The per-scene cap table is dropped. 2D
  paintings and movies keep their 4:3 bars; the sailing / battle / sneak views stay full width at any aspect.
- The keypad's labels over its icons are the original's look (the render oracle: identical to 0.1 px): unchanged.

**Alt-tab / display**
- Ship DXVK's `d3d9.dll` beside the exe ("slapping DXVK on it and calling it a day"); no D3D9Ex, no DX11.
  Shipped as `d3d9x64.dll` (Packaging above).
- d3d9 is linked statically in the modern build ("do it properly for our modern build"). On x64 the import is
  `d3d9x64.dll` (DXVK), so there is no fallback to the system copy: without a Vulkan 1.4 driver the game does not
  start its renderer.
- Gamma slider where the gamma ramp cannot work (windowed / borderless): disable it. No gamma render pass.
- While the window is not focused: keep drawing normally ("Keep drawing at 60fps who cares"): no throttle, no
  stop. (The original pauses game time and audio on deactivate: that stays.)
- Cursor clipped to the window: on by default ("this is an immersive game"), with an ini setting to turn it off.
- An application manifest ("declare DPI crap, segmentheap and so on"): per-monitor v2 DPI awareness, the segment
  heap, Windows 10 / 11 as the supported OS, long paths, asInvoker (`pirates.manifest`). No UTF-8 code page: the
  game's strings stay ANSI.
- Which monitor ("Monitor choosing config should be added yes"): `[Modern] Monitor` (0 primary, N the N-th: primary
  first, then left to right, top to bottom); also an options-page row when there is more than one, after a restart.
- A resizable window ("window resize would be nice. Make it a thing"): in windowed mode the back buffer follows the
  window's size when a drag ends or it is maximised; the size is saved as the resolution; minimum 640 x 480. The game
  is frozen during the drag.

**Crash reports** ("dump the stacktrace too"): a minidump and a text report (exception, registers, the crashing
thread's symbolised call stack from the shipped PDB, modules, system, build id) beside the exe, or in %TEMP%, then a
message box naming them (`platform/CrashHandler.cpp`).

**Icon and version** ("time to fix"): the original's icon as a file in the repo, not extracted at build time ("fragile.
Grab the icon": `src/res/pirates.ico`); a version resource whose text carries the build id `<date>-<commit>` as the
release archive is named (`src/res/pirates.rc`, `tools/modern/stamp_version.ps1`).

**Settings in the options page** (the config-only ones: `ClipCursor`, the gameplay fixes): "If it's easy to build
it in the UI do it, if not, config will do for now". Built: a "Confine Mouse to Window" check box in Video
Settings, and a "Gameplay Fixes..." row opening a message-box list that toggles each fix (no new widget code).
Both apply at once and are written to `Config.ini` when the page closes.

**WASD on the map**: W A S D scroll and E / Q zoom the pause menu's map page ("if it's hard we can cut it but
that'd be nice"); built as a `[Map]` group the map page applies itself in the WASD scheme.

**Controls**
- A numpadless WASD scheme, toggleable, numpad remains the default. The proposed layout is accepted, including
  quick save on Shift+K and arrival load on Shift+R.

**Fixes to the original's bugs** (three classes; `STYLE.md` has the rule, `changelog.txt` lists every one)
- Invisible fixes (crashes, out-of-bounds, leaks): always on.
- Fixes that change only what is seen or heard: always on ("all of them should be fixed").
- Fixes that change how the game plays: **on by default, each with its own `Config.ini` key to turn it off**
  ("we do on by default, but having options to turn shit off would be nice"): `<Key> = 0` in the `[Fixes]` group
  gives the original's behaviour back at that one place. Each documented in `changelog.txt` through the
  `/changelog` skill, with its key.
- Sneak music timers: fix (always on). World generation's dead treasure-temple branch: fix (a gameplay
  fix: on, with a key). The distance function's wrong branch: fix (the same).
- `SurfDistance`: stays a toggle, like the other gameplay fixes ("Could make it a toggle, whatever").
- The duel riposte's two difficulty tests: do not fix. The escort copying the flagship's battle damage: leave
  ("seems intended").
- **Provisional, for the user** (lead, 2026-11-13): the distance function's read past the sine table
  (`GetAxisAlignedDistance`, core/Angles.cpp): **A, reproduce** chosen over B (the former always-on fix, a smooth
  999 for a length of 1000) and C (a special case for the exact end of the table). Facts: the original reads one int past
  the table, the audio queue's first histogram count, 0 until a sound has played. In the last 0.35 degrees before
  a cardinal heading its 32-bit product wraps: a sawtooth of 64 teeth, +/-0.8% (992 .. 1007 for 1000), and exactly
  1000 at the cardinal heading itself, where ships mostly are (fleet and AI headings are multiples of 45 degrees).
  B made the modern game differ from the original there (the sneak's look row, ship positions); A matches the
  original before any sound; once sounds have played the original drifts with the count and no option reproduces
  that.
