# Native macOS (arm64) build — plan (draft for iteration)

## Context

The modern build (MSVC x64, Gamebryo 1.2.2 from source, D3D9 via DXVK, Miles 9.3, Bink 1, SDL3, Steamworks) runs on Windows only. This plan adds a **native macOS arm64 build** of the same `src/` tree. **Decided (user, 2026-12-08): the repo builds native macOS alongside its current targets, and code is built and written per target OS** (`DECISIONS.md`, CLAUDE.md Goals). The Windows builds keep their stack (D3D9 + DXVK, Miles 9.3, Bink); macOS gets native implementations behind OS conditionals.

Estimate: **4.5–6.5 person-months**. Confidence ~50%: based on surveys of the tree, the engine and the assets, no trial build. (Was 4–8, then 4–6 once the assets showed the shader set is vs/ps 1.1 only; raised again after the engine survey found the NSB loader is D3D-typed and the window is Win32, not SDL.)

Facts this plan rests on (from surveys, 2026-12-08):
- `src/`: 376 files; 34 include `<windows.h>`; heaviest in `render/` (13) and `platform/` (10). No registry, no DirectInput. **The window and input are Win32** (window class and `CreateWindowExA` in `platform/Application.cpp`, `PeekMessage` pumps in four places); SDL3 is used only for the gamepad (`platform/Gamepad.cpp`).
- Renderer: the game talks to **Gamebryo types only** (`NiDX9Renderer`, properties, lights, `NiRenderedTexture`, NSB/`NiD3DShader*`), except a few direct D3D9/D3DX touches: `render/Renderer.cpp`, `render/Water.cpp`, `render/Reflection.cpp`, `render/InterfaceTexture.cpp`, `platform/HeadlessScript.cpp`, `MovieAndGamepad.cpp`, `Benchmark.cpp`.
- `NiDX9Renderer` = 186 files / 52k LOC under platform-independent `NiRenderer` (`CoreLibs/NiMain/NiRenderer.h`). Gamebryo has only Win32 + PS2 platform layers (`NiSystem/Win32`).
- Shaders: **NSB passes with vs_1_1 / ps_1_1 programs** (`.vsh`/`.psh` from the player's `assets/shaders/fx/DX9`), plus three `NiD3DXEffectShaderLib` `.fx` effects (HLSL vertex shader compiled at run time via `d3dcompiler_43`, inline `asm ps_1_1`). The assets have no shader model above 1.1. A shaders-off path exists (`DisableShaders`).
- Textures: DDS DXT1/3/5, BMP, TGA, loaded via D3DX in `NiDX9SourceTextureData.cpp` only.
- Audio: all Miles calls in `src/audio/AudioDriver.cpp` (+3 queries in `Sound.cpp`); ~45 functions in the `PIRATES_MODERN` branch; WAV (the code can also take MP3, but the assets have none), samples, streams, loop counts, rate, vol/pan, EOS callbacks, 3D (listener, cones, doppler, rolloff). No MIDI, filters, timers.
- Portability: `_stricmp` ×229, `__declspec` ×35, `__int64`, `_snprintf`/`_strdup`, `unsigned long` ×44 (8 bytes on LP64), `wchar_t` ×81 (4 bytes on macOS), `__cpuid` in `cpu_gate.cpp`/`CrashHandler.cpp`, SSE in `core/MathUtil.h`, `/arch:AVX2`, `/fp:fast`. Saves are raw struct I/O (`game/SaveGame.cpp`, one size `static_assert`).
- Third-party: no macOS binaries in `third_party/`. SDL3 and Steamworks have macOS builds. Miles and Bink are not used on macOS (own `mss.h` on miniaudio; FFmpeg), so their Mac availability no longer matters.

### What the assets show (Steam install copied to `Assets/`, examined 2026-12-08)

- **Shaders are small and old**: 38 `.vsh` (vs_1_1), 17 `.psh` (all ps_1_1), 3 `.fx` (`OceanWaterEMBM_ps11`, `OceanWaterEMBM_ps11_GF3`, `DanceReflection_ps11`: HLSL `compile vs_1_1` + inline `asm ps_1_1`), 53 `.nsb` / 14 `.nsf` (Gamebryo NSB/NSF, with FixedFunction implementations alongside). No SM2/SM3 programs found, no flow control. Only hard op: `texbem` (EMBM) in the two ocean `.fx`. `.xvu`/`.xpu`/`.xsc` are Xbox, ignored.
- **Shader libraries are already linked in**: the `.nl9`/`.np9` files in the FPKs are never loaded; `render/Renderer.cpp` `CreateShaderLibrary` registers `NSBShaderLib` / `NiD3DXEffectShaderLib` statically. No change needed for the Mac build.
- **Sounds**: 1137 `.wav`, no MP3 anywhere. 629 IMA-ADPCM (0x11), 508 16-bit PCM; mono and stereo; 22.05/44.1 kHz. Plus 12 binary `.cue` cue tables and the audio CSV/XML scripts in the FPKs (game-side, already parsed by our code).
- **Movies**: 4 `.bik`, all Bink 1 rev `BIKi`, 640×480. FFmpeg decodes these.
- **Textures**: 3344 DDS, all DXT1/3/5 (no uncompressed); also 183 `.tga`, 301 `.bmp`, 7 `.pcx`, 5 `.jpg`. There are also 11 `.cur` + 2 `.ani` cursor files, which the game never loads (see Phase 3).
- **Text**: `lang0.FPK` `.txt`/`.ini` are UTF-16LE with BOM; other data files ASCII, one Latin-1.
- **Case**: disk is `Assets/Shaders/FX/DX9`, code says `assets/shaders/fx/DX9`; `"Firaxis_Logo.bik"` vs `firaxis_logo.bik`; `"Assets\\Pak0.FPK"` uses a backslash. FPK entries are lowercase and looked up case-insensitively. Works on default (case-insensitive) APFS by accident.

## Decisions taken in discussion

- **Windows keeps Miles 9.3** (follows from per-OS code, 2026-12-08): the miniaudio `mss.h` is the macOS build's only.
- **Per-OS code** (user): Windows code paths are unchanged; macOS-only code is selected by target OS. **Renderer: Metal directly** (user, 2026-12-08), not SDL_GPU and not DXVK on MoltenVK: Windows keeps D3D9 + DXVK, so nothing shares a renderer across OSes. SDL3 stays on both for window, input, gamepad and timers.

- **Audio**: own `mss.h` (the Miles 9.3 signatures the `PIRATES_MODERN` call sites use) + one implementation file on **miniaudio**. Call sites unchanged. **Not OpenMiles** (GPL-3.0, no native mac exports, 0.1.0) — its docs/tests may be consulted for behaviour, not its source.
- **Bink**: decode Bink 1 with **FFmpeg** (libavcodec bink/binkaudio, minimal build with only the Bink decoders).
- **Binary**: arm64 only; no Intel, no universal binary. **Minimum macOS: the oldest that runs on Apple Silicon, macOS 11 Big Sur** (user, 2026-12-08: "the oldest version that supports arm64"); `CMAKE_OSX_DEPLOYMENT_TARGET=11.0`, so Metal features are limited to what Big Sur offers (MSL 2.3; BC texture formats on Apple Silicon).
- **Signing**: the user has an Apple Developer ID; the build is signed (and notarized) through Xcode, so CMake generates an Xcode project (`-G Xcode`) for release builds.
- **Steam**: no Steamworks on macOS; `SteamPresence` is excluded there. The assets just have to come from the Windows version of the game; where they were bought does not matter (user, 2026-12-08).
- **Ocean `.fx`**: translate the HLSL vertex shader and effect states of `TOceanWaterEMBM_11` at load time (user, 2026-12-08); see Phase 5.
- **Assets**: the player supplies the assets from the Windows version of the game and selects their folder (user, 2026-12-08). Assets from any store are taken as identical; no hash check. **Folder choice** (user, 2026-12-08): a first-run folder picker (`SDL_ShowOpenFolderDialog`, the native panel) whenever no valid folder is configured, validated by finding `Pak0.FPK`, with the result saved to the config, which can also be edited by hand. Config and saves live in `~/Library/Application Support/`, never in the game folder (it may be read-only or inside a CrossOver bottle).
- **Third-party code** (user, 2026-12-08): no submodules; a clone still builds on its own. miniaudio and stb_image are checked in as source (single headers). SDL3 and a Bink-only FFmpeg are checked in as arm64 libraries built for macOS 11, with the script that builds them, like the Windows libraries in `third_party/`.
- **Floating point** (user, 2026-12-08): no fast-math on macOS. Compile strictly with `-ffp-contract=off -fno-math-errno`; relax a flag only if a measured need appears. The bit-exact paths stay in `X87Single` / `X87Ftol` / `IsNanUnderFastMath` (`core/MathUtil.h`).
- **3D audio** (user, 2026-12-08): the Mac shim follows the original's Fast 2D formulas exactly (Phase 4), not the Windows build's Miles 9.3 behaviour; it can then serve as a reference for checking the Windows build's audio.

## Phase 0 — Spike (1 week)

- **Compile spike**: CMake + Apple clang over `src/` and the Gamebryo libs `port.py` builds, with Windows pieces stubbed. Output: error census per subsystem.

## Phase 1 — Build system (1–2 weeks)

- `CMakeLists.txt` for macOS only (MSBuild stays the Windows build; no change to `pirates.vcxproj`).
- Reuse `tools/gamebryo/port.py`'s VC7.1-project file lists to emit the engine's source lists (add a `cmake` subcommand) rather than hand-maintaining them.
- New define `PIRATES_MACOS` (implies `PIRATES_MODERN`); follow `STYLE.md` rule that non-original code is marked.
- Flags: `-arch arm64`, `-mmacosx-version-min=11.0`, `-ffp-contract=off` (x87 original never fuses; mirrors the vcxproj note), `-fno-math-errno`, no fast-math, `-fno-exceptions`, unity build optional.

## Phase 2 — Portability layer (1–2 weeks)

- `src/platform/posix/compat.h`: `_stricmp`→`strcasecmp`, `_snprintf`, `_strdup`, `__int64`, `__declspec` mapping, Windows typedefs. **`DWORD` = `uint32_t`, `LONG` = `int32_t`, `ULONG` = `uint32_t`**, never `unsigned long`/`long` (8 bytes on LP64); `FILETIME` as two 32-bit fields (the FPK entry header raw-reads it: `FpkArchive::ReadEntryHeader`, `core/AssetIndex.cpp`, `AssetEntry` in `AssetIndex.h`). About 300 lines use `DWORD`/`LONG`/`ULONG` and about 150 use `long`; most are API types and are fine once the typedefs are 32-bit.
- `long` that must stay 32-bit: the `Interlocked*` counters `g_openAssetStreams` (`GameGlobals.h`, `AssetIndex.cpp`), `g_sceneModelLoadCount` (`SceneModel.h`), `AudioQueue::m_outstanding`, and the `HeadlessScript.cpp` input arrays → `std::atomic<int32_t>`. `ReadAssetFile` / `ReadAllBytes` return `unsigned long*` buffers: check element-size arithmetic.
- **`wchar_t` reads file data** and must become `char16_t` (or convert to UTF-8 on load): `core/TextFile.cpp` (`TextFileStream`, BOM detection, `m_wideText`, memcpy of `count*sizeof(wchar_t)`), `StringTable.cpp` (`str_enc.str`, `length*2` bytes), `IniFile.cpp` (`keymap_enu.ini`, `ReadLineWide`, `%S`), `NameTables.cpp`, `Terrain.cpp` (city names, opedia), `FFont.cpp` (reads and writes `sizeof(wchar_t)` per char), `String.cpp` (`WideString` = `BasicString<wchar_t>`, `AssignWide`, `wcs*`, `%S`/`%ls`). Plan: make `WideString` a `char16_t` string and give it its own length/compare/search/format helpers. Win32-only `wchar_t` uses (`CrashHandler.cpp`, `AssetIndex.cpp` `OpenWide`, `SceneLighting.cpp` BSTR) are excluded or narrowed on macOS.
- Save structs: **checked, safe.** Everything `LoadOrSaveGameCore` (`game/SaveGame.cpp`) raw-reads uses `int`, `short`, `char`, `float`, `double` and plain enums; no `long`, `bool`, `wchar_t`, pointer or `size_t` members found (a text search, not a full read of every struct). The P64X extension chunks use fixed-width `u32` tag/size. Only `SavedCityStats` has a size `static_assert`; add one per saved struct, with the sizes taken from the Windows build, so any drift fails to compile. Enums have no explicit underlying type; clang makes them `int` like MSVC as long as their values fit.
- `cpu_gate.cpp`: excluded on arm64.
- `core/MathUtil.h`: **checked.** Only two SSE users, both deliberately bit-exact and feeding game logic: `X87Single` (round a double through float, as the original's x87 24-bit mode) → scalar `(double)(float)x`; `X87Ftol` (truncate like `__ftol2`; NaN and out-of-range give 0, low 32 bits kept) → scalar with an explicit NaN/range check, because arm64's float-to-int conversion saturates instead. Add unit checks over edge values (NaN, ±inf, ±2^31, ±2^63, halves).

## Phase 3 — Platform services (1–2 weeks)

- Timers (`timeGetTime` ×14 files, QPC ×7) → SDL3 `SDL_GetTicks`/`SDL_GetPerformanceCounter` behind one helper.
- **Window and input layer (checked; about 1 week).** On macOS SDL3 creates the window and pumps events:
  - Window: `RegisterClassExA` / `CreateWindowExA` (`Application.cpp`) → `SDL_CreateWindow` with a Metal layer.
  - Pumps: `PeekMessageA` loops in `Application.cpp` (`GameApp::Run`), `Input.cpp` (the blocking key read and the idle path) and `cheats/Console.cpp` → one `SDL_PollEvent` pump.
  - Input: `FilterInputMessage` (`input/Input.cpp`) turns `WM_KEYDOWN/UP`, `WM_SYSKEY*`, `WM_CHAR`, mouse move/buttons/double-click/X-buttons/wheel into the game's key codes (`INPUT_KEY_VIRTUAL + VK_*`). Translate SDL events into the same `(msg, wParam, lParam)` form so `FilterInputMessage` and the cheat console (`WM_KEYDOWN`, `WM_CHAR`, `WM_DEADCHAR`) are reused unchanged. An SDL-scancode → `VK_*` table; the `VK_*` constants (42 files use them, mostly key tables) come from the compat header.
  - `GetAsyncKeyState` polls (11 files: `Input.cpp`, the land battle files, `PediaScreen.cpp`, `PediaText.cpp`) → `SDL_GetKeyboardState` / `SDL_GetModState` behind the same name.
  - Window state: `WM_ACTIVATEAPP` / `WM_ACTIVATE` / `WM_SIZE` / `WM_DISPLAYCHANGE` / `WM_DPICHANGED` / `WM_GETMINMAXINFO` / `WM_CLOSE` (`Application.cpp` `WndProc`, `WinMain.cpp` `PiratesApp::HandleMessage`, which also rescales the mouse to the back buffer) → SDL window events (focus gained/lost, minimised, resized, pixel size changed, close requested). `WM_WTSSESSION_CHANGE` (Windows logoff) is dropped.
  - Cursor: `ClipCursor` (`Application.cpp` `ClipCursorToWindow`, `CrashHandler.cpp`) → `SDL_SetWindowMouseGrab`; `ShowCursor` (`MovieAndGamepad.h`) → `SDL_ShowCursor` / `SDL_HideCursor`.
  - `MessageBoxA` (`cpu_gate.cpp`, `WinMain.cpp`) → `SDL_ShowSimpleMessageBox`. The game's own `ShowMessageBox` (`ui/MessageBox.cpp`) is game UI and stays.
  - `HeadlessScript.cpp` posts `WM_KEYDOWN/UP` (with `MapVirtualKeyA` scan codes and the repeat bit), `WM_CHAR`, mouse messages and `WM_CLOSE` to the window → `SDL_PushEvent` with key, text-input, mouse and quit events (about 1 day).
- `CreateThread` (3 sites) → `std::thread`; `Interlocked*` → `std::atomic`.
- File/path APIs (`Application.cpp`, `AssetIndex.cpp`, `FileStream.cpp`, `LoadSaveMenu.cpp`) → `<cstdio>`/`std::filesystem`. `PatchIronManFightInSave` (`SaveGame.cpp`) patches the save in place with `LARGE_INTEGER`/`WriteFile` → `fseek`/`fwrite`.
- Folders, one function each on macOS:
  - **User folder** `GetUserGameDirectory` (`core/FileStream.cpp`, about 20 callers): `CSIDL_PERSONAL` + `My Games\` + the current directory's leaf name → `~/Library/Application Support/<name>/`. Saves (`GetSaveFilePath`, `SaveGame.cpp`), `KeyMap.ini` and `champ.ion` (`WinMain.cpp`) follow it.
  - **Config** `ResolveConfigPath` (`WinMain.cpp`): `<game dir>/Config.ini` if writable, else `Config64.ini` in the user folder; the writability probe uses `CreateFileA` with delete-on-close → `access()` or a temp file.
  - **Game dir**: `GetModuleFileNameA` + `SetCurrentDirectoryA` (`Application.cpp`, `WinMain.cpp`) → the player's install folder, configured or found next to the `.app` (the asset location is still to be designed; see Phase 6). `Input.cpp` finds `KeyMap_WASD.ini` by `GetModuleFileNameA` + `strrchr('\\')` → bundle resources.
  - `GetSaveFilePath` treats a name with `:`, `\\`, `/` or `.` as a full path; keep, it works with `/`.
  - `MovieAndGamepad.cpp` `OpenInputLog` (checked): the developer input log (`/Si`, `/So` on the command line) overwrites the option with `D:\\` and opens that, so `/So foo.log` writes `D:\\foo.log`. On macOS open the bare name in the user folder instead.
- Asset paths: one path-resolve helper for loose files (backslash → slash, case-insensitive directory walk with a cache), used by `AssetIndex`, the shader directory, Bink and sounds. FPK lookups are already case-insensitive.
- Text: the UTF-16LE language files are read as `char16_t`; see Phase 2's `wchar_t` list.
- Cursors: **checked, nothing to port from the assets.** The game uses only the system arrow and wait cursors (`LoadCursorA(NULL, IDC_ARROW)` in `Application.cpp`; `IDC_WAIT` in `ShipBattleCore.cpp`, `MessageBox.cpp`) plus `ShowCursor`/`ClipCursor` → `SDL_CreateSystemCursor`, `SDL_ShowCursor`/`SDL_HideCursor`, `SDL_SetWindowMouseRect`. The `.cur`/`.ani` files are never loaded.
- `CrashHandler` → signal handler + minimal report; `SingleInstance` → lock file; `FileVersion`, `EvalTimelock`, `D3DXGuids` → stub/exclude. `SteamPresence` → excluded on macOS.
- Gamebryo `NiSystem`: add a `POSIX` platform layer (`NiFile`, critical sections, timers, aligned alloc) as part of `port.patch`.
- **Rest of the engine (checked; small).** Libraries `port.py` builds besides the renderer and NiSystem:
  - **NiMain** (small): three files of x86 inline assembly need C++ versions — `Win32/NiMath.inl` (`fsincos`), `Win32/NiSkinInstance_Win32.cpp` (skinning loops), `Win32/NiProcessor.cpp` (matrix × vertex loops and CPUID; called from `NiMainSDM.cpp`). The skinning loops must give the same results as the asm. About 20 pointer → `unsigned int` casts: stride arithmetic in `NiPoint3_Win32.cpp` / `NiSkinInstance_Win32.cpp`, a pointer hash in `NiTextureAccumulator.inl`, and `NiAVObject.cpp` packing `this` and a stream pointer into `unsigned int[4]` for `NiCollisionData::Initialize` (already touched by `port.patch` for x64; check). `NiRefObject.inl` `InterlockedIncrement` → atomics; `NiStream`'s background-load thread (`_beginthreadex`, `__stdcall`) → `std::thread`; `DllMain` excluded. NIF reading uses sized types (no `long`), and link IDs are indices, so NIF loading is LP64-safe.
  - **`WIN32` define policy**: without `WIN32` the engine silently takes its console/PS2 branches (`NiMaterialProperty`, `NiGeometry` / `NiSkinPartition` buffer data, `NiScreenTexture`, the `NiMatrix3` layout). Build the engine with `WIN32` defined on macOS and replace the few Windows-only pieces, rather than letting it fall through to PS2 code.
  - **NiAnimation, NiCollision, NiParticle, NiOldParticle**: trivial (no Windows headers, assembly or `long`).
  - Shader libraries: see Phase 5.

## Phase 4 — Audio and movies (3–5 weeks)

- Formats to decode: 16-bit PCM and IMA-ADPCM WAV only (dr_wav, inside miniaudio, does both). No MP3 decoder needed; the `.mp3` fallback in `AudioDriver.cpp` never fires with these assets.
- `src/audio/miniaudio/mss.h` + `MilesShim.cpp`: map samples/streams/3D to `ma_engine`/`ma_sound`; loop counts via EOS counting; marshal EOS callbacks to the game thread; ms positions and `AIL_digital_latency` from miniaudio.
- **Loudness and pan (checked): Miles's own formulas are in `milessrc/`**, so they are implemented, not tuned by ear.
  - The game applies its own distance fade first (`Sound3D::GetMixVolume`, `audio/Sound3D.cpp`: silent past max distance, linear in d² between min and max) in both builds; kept unchanged.
  - **2D** (`AIL_set_sample_volume_pan`, `milessrc/src/wavefile.cpp`): `g = vol^(10/6)`; `L = g·(1−pan)^0.3`, `R = g·pan^0.3` (0.812 each at centre).
  - **3D, the original's "Miles Fast 2D Positional Audio" provider** (`milessrc/src/mssbase.cpp`, `DOLBY_update_sample`): `g = vol^(10/6)`; past the min distance `g ·= min / (min + rolloff·(d − min))` (rolloff stays 1.0: the game never sets it); silent past max; pan `lr = acos(dot(listener right, unit direction)) / π`, gains `L = g·lr`, `R = g·(1−lr)` (0.5 each at centre); a 0.75 factor for sources behind the listener unless the DLL was built with `USE_REAR` (unknown for 6.6a); cones ignored. The game sets the distance factor to 0.001 and doppler to 0, so doppler is off.
  - Unknown, needs measuring against the original: the `USE_REAR` build flag in the 6.6a DLL, whether 6.6a matches the 6.6g source, and the mixer's final scale and clipping (`wavefile.cpp`, `2048 · volume · master · dry`).
  - The Windows build's Miles 9.3 pans centred 3D sounds at about 0.71 per side instead of 0.5 (estimated in `checks/lanes/audioport.md`, not measured), so its 3D sounds may be up to 3 dB louder than the original's. The Mac build follows the original (decided).
- `MovieAndGamepad.cpp`: FFmpeg-backed Bink 1 player (4 files, all `BIKi` 640×480; FFmpeg built with only the bink/binkaudio decoders and bink demuxer) → texture via the renderer; audio through the shim.

## Phase 5 — Metal renderer (3–5 months)

- **`NiMetalRenderer`** in Gamebryo (subclass of `NiRenderer`), modelled on `NiDX9Renderer`, implementing only what the game uses: render states (alpha, stencil, z, fog), texturing modes, lights, render targets (`NiRenderedTexture`, reflection, `InterfaceTexture`), screen polygons, VB/IB managers.
- **D3D9 features in use (checked):**
  - Not used: user clip planes, point sprites, w-buffer, cube maps, `BUMPENVMAP` in fixed-function stages.
  - Used: render-to-texture (planar water and dance-floor reflections, `Reflection.cpp`; the shadow projector, `ShadowProjector.cpp`, a `NiTextureEffect` with world-parallel coordinates; an environment-map texture effect, `SceneGraph.cpp`); projected texture coordinates (`TextureTransformFlags` PROJECTED in the ocean, dance and `AdditiveReflective` passes); camera-space reflection coordinate generation (`EnvironmentMap.NSF`, fixed function); `texbem` (ocean `.fx`) and `texkill` (`PSCanopy.psh`); alpha test (51 state blocks); stencil (32 state blocks, device created with a stencil buffer); fog linear in Z, with fog values written by the vertex shaders; fixed-function stage ops `SelectArg1`, `Modulate`, `BlendTextureAlpha`, `AddSigned`, `AddSigned2x`, `Add`.
  - All of these map to Metal by generating shader code from the state; nothing needs a feature Metal lacks.
- **Shader path**: own **vs_1_1 / ps_1_1 source → MSL translator**, run at load time on the player's `.vsh`/`.psh` and the inline `asm` of the `.fx` files. ps_1_1 is ~25 instructions and 8 constant/4 texture/2 temp registers; vs_1_1 has no flow control in this set. Parse the asm text directly (no D3DX assembler, no bytecode, no SPIR-V). Needs ps_1_x semantics: clamped [-1,1] fixed-point registers, modifiers (`_x2`, `_bx2`, `_sat`), co-issue (`+`), `texbem` (offset second lookup by the 2×2 bump matrix). Estimate 3–5 weeks.
  - **Shaders the game can load (checked).** NSBs: `TTerrain_2B`..`10B` and their `_UC` forms (names built at run time in `TerrainShader.cpp`; `_UC` when the UBYTE4 vertex format is missing, never on Metal if we report it), `TOceanWaterEMBM_XB`, `TOceanWaterSparkle_11`, `TWaterSparkle_11`, `TDanceReflections_11`, `TShipHull_11`, `TCanopy`, `TownSneakZPass` and `TownSneakOne..EightLight`, plus the fixed-function-only `Additive*`, `DoubleAdditive`, `AdditiveReflective`, `EnvironmentMapNSF`, `EnvMapMultiPassNSF`, `SailShaderNSF(_MultiPass)` (only `Additive` is used, by 44 models; see fixed-function emulation below). Programs: about 40 `.vsh`/`.psh` under `DX9/` (terrain, sneak, canopy, dance, hull, water, sparkle); the two version-less `VSTerrain_Base_11.vsh` / `VSTerrain_Base_UC11.vsh` are `#include`d fragments, so the translator needs `#include`. All programs are vs_1_1 / ps_1_1; nothing newer exists.
  - Names with no shader in the assets, so dead: `TOceanWater_11/_14/_20` (`OceanWaterShaderChoice` in `render/ShaderChoice.cpp`, created but never attached) and `TTerrain_BlendTex` (`FLandscapeCells.cpp`).
  - **Dance reflection uses the NSB, not the `.fx`.** `NiD3DShaderFactory::RetrieveShader` takes the first library that has the name, iterating a 37-bucket hash map; `NSBShaderLib` hashes to bucket 11 and `NiD3DXEffectShaderLib` to 30, so the NSB always wins regardless of load order (confirmed by running the hash: "NSBShaderLib" → bucket 11, "NiD3DXEffectShaderLib" → 30; the hash is case-sensitive). The Mac build must keep that order.
  - **The `.fx` path that is live**: `TOceanWaterEMBM_11`, the ocean at the default water detail 2 (`Water::SetReflectiveShaders`, `render/Water.cpp`). Its HLSL vertex shader is about 30 lines (`mul`, `saturate`, `%`, constructors, swizzles, one output struct; no loops, branches, `dot`, `normalize`) plus a single-pass effect with render states, sampler states and the bump matrix. `TOceanWaterEMBM_GF3_11` is chosen only for GeForce3 device IDs and never on Mac. **Decided (user, 2026-12-08): translate this HLSL subset and the effect states** (about a week) so the ocean matches Windows, rather than steering to `TOceanWaterEMBM_XB`, which would drop the bump-distorted reflection.
  - No game shader is copied or hand-written into the repo (assets are not ours to publish).
- **Engine shader libraries (checked; the biggest renderer item after the translator, 2–4 weeks).**
  - `NiBinaryShaderLib` loads the `.nsb` files into D3D-typed objects (41 files, about 1,370 D3D tokens: render states, texture stage and sampler states, vertex declarations, `Win32/NSB*_DX9.cpp`). On macOS: a loader that reads the same `.nsb` binaries into renderer-neutral pass descriptions (render states, stage/sampler states, vertex layout, program file names, constant maps) for `NiMetalRenderer`. `NSBShaderLib` (11 files) is a thin loader over `NiD3DShaderFactory` / `NiD3DShaderDeclaration` / `NiD3DUtility` and is ported against Metal stand-ins for those.
  - `NSFParserLib` (the `.nsf` text compiler) is not built today and is not needed: the game loads the compiled `.nsb` files.
  - `NiD3DXEffectShaderLib` (D3DX effects) is not built on macOS; its one live effect (`TOceanWaterEMBM_11`) goes through our HLSL-subset translator and is registered under the same name in a library that keeps the NSB-first lookup order.
- **Fixed-function emulation** in MSL, generated from render and texture-stage state (checked):
  - The `Additive` shader, used by 44 models (named in each geometry's shader field, e.g. `ship_deck_03s.nif`, `pirate_capt_enc.nif`), is fixed-function only; the other `Additive*` NSBs are not used by any model. Also fixed-function: `EnvironmentMapNSF`, `EnvMapMultiPassNSF`, `SailShaderNSF(_MultiPass)`.
  - Terrain: the game always takes the fading shader path (`LandscapeManager::LoadLandscape`, `terrain/LandscapeConfig.cpp`; `TerrainShader=1` and the shipped `Landscape.ini` keep fading on). Fixed-function terrain cells (`FadingFixedFunctionCell`) run only with shaders off: per layer, vertex colour (1,1,1,weight), alpha blend on vertex alpha, dark map (shadow, UV set 1) then base texture, both modulate.
  - Report UBYTE4 vertex support (Metal has `uchar4` attributes) so `TerrainShader.cpp` uses the normal terrain shaders, not the `_UC` variants.
  - The `DisableShaders` path as a whole.
- Textures: DDS DXT1/3/5 → Metal BC1/2/3 directly (Apple Silicon supports BC; no CPU decode). TGA/BMP/PCX/JPG via `stb_image` (or ImageIO) in place of D3DX in `NiDX9SourceTextureData`'s equivalent.
- `src/` direct D3D touches (`Renderer.cpp`, `Water.cpp`, `Reflection.cpp`, `InterfaceTexture.cpp`, `HeadlessScript.cpp` `shot`) → go through the renderer abstraction or `#ifdef PIRATES_MACOS`. D3DX math → own matrix helpers.
- Widescreen/any-aspect, alt-tab, modern resolutions carry over via SDL3.

## Phase 6 — Packaging (≤1 week)

- `.app` bundle, `Info.plist`, third-party libraries in `Contents/Frameworks` (or linked statically), the asset folder the player chose, signed with the user's Developer ID and notarized through Xcode, arm64 only, deployment target macOS 11.

## Verification

- **Logic**: `tests/logic` + `tools/oracle` state dumps (globals, RNG per frame) from the Mac build compared with the original exe's run on Windows; same input via `HeadlessScript` `/script` files.
- **Rendering**: `shot` verb on both builds, image diff against x64 Windows captures per scripted scene (apitrace `render_oracle` doesn't apply to Metal; Metal frame capture for debugging).
- **Audio**: recorded output of scripted scenes vs original; loop/EOS/stream behaviour unit checks.
- **Saves**: load Windows-made saves on Mac and vice versa; round-trip byte compare.
- **FP**: oracle runs over long sessions to catch arm64 FP drift.

## Open questions

None at present.
