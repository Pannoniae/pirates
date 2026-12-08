# Native macOS (arm64) build — plan (draft for iteration)

## Context

The modern build (MSVC x64, Gamebryo 1.2.2 from source, D3D9 via DXVK, Miles 9.3, Bink 1, SDL3, Steamworks) runs on Windows; the **native Linux build** (upstream PR #1, merged 2026-12-08; `linux/`) already compiles the same `src/` with clang on SDL3 and POSIX. This plan adds a **native macOS arm64 build** by reusing the Linux port, so the Mac-only source is as small as possible. **Decided (user, 2026-12-08): the repo builds native macOS alongside its current targets, and code is built and written per target OS** (`DECISIONS.md`, CLAUDE.md Goals). **Governing rule (user, 2026-12-08): reuse as much existing code as possible.** The Windows builds and the Linux build are unchanged.

What the Linux port gives us (`linux/README.md`; read it first):

| Linux piece | Reused on macOS |
|---|---|
| `linux/winshim/` (kernel32, shell32, winmm, CRT wide functions, the program's entry; SDL3 + POSIX) | as is, with a few Mac branches (below) |
| `src/platform/SdlHost.*` (window, events, keys, cursor, monitors on SDL3; `HWND` = `SDL_Window*`) | as is, with Mac branches |
| `linux/miles/` (own Miles 9.3 `mss.h`, software mixer on one SDL3 audio stream, dr_wav / dr_mp3) | as is |
| `linux/bink/` (the Bink calls on FFmpeg's decoder; sound through the mixer) | as is, over an arm64 FFmpeg |
| `linux/d3dx/` (Wine's d3dx9 + vkd3d-shader) | as is |
| `linux/compat/` (`pirates_linux.h`, `pirates_crt.h`, Wine's Windows headers) | as is, on Wine's headers (CompatMac.h dropped) |
| `linux/tools/gensources.py` (source lists from the VS projects), `enginepatch.py` + `gamebryo-linux.patch` (engine clang fixes) | generalised / as is |
| DXVK built natively | **tested first on MoltenVK** (Phase 0) |

Estimate: **~1.5–2.5 person-months** (Mac-only code about 10–14 files, ~1,000–1,600 lines); no Metal work is planned. Confidence ~50%: surveys of the tree, the engine, the assets and the Linux port; the DXVK-on-MoltenVK test passed (Phase 0), but the game's own renderer on it is untried. (History: 4–8 months, then 4.5–6.5 for a Metal-only plan, before the Linux port landed.)

Facts this plan rests on (surveys, 2026-12-08):
- `src/`: 376 files; 34 include `<windows.h>`. **Window, events and input are SDL3 on Linux** (`src/platform/SdlHost.*`, written under `#ifdef PIRATES_LINUX`; the window loop and monitors in `platform/Application.cpp` and `WinMain.cpp` are SDL there; ~168 `PIRATES_LINUX` sites in ~40 files). The game's input vocabulary stays Windows' (WM_ numbers, VK_ codes); SdlHost translates. The gamepad is SDL3 on all targets.
- Renderer: the game talks to **Gamebryo types only** (`NiDX9Renderer`, properties, lights, `NiRenderedTexture`, NSB/`NiD3DShader*`), except a few direct D3D9/D3DX touches: `render/Renderer.cpp`, `render/Water.cpp`, `render/Reflection.cpp`, `render/InterfaceTexture.cpp`, `platform/HeadlessScript.cpp`, `MovieAndGamepad.cpp`, `Benchmark.cpp`. `NiDX9Renderer` = 186 files / 52k LOC and builds on Linux against DXVK's headers.
- Linux flags worth knowing (`linux/CMakeLists.txt`): C++23, `-fdeclspec -fshort-wchar -fno-strict-aliasing -fwrapv`, `-mavx2 -mfma -ffast-math`, `WINE_UNICODE_NATIVE`, `__vectorcall=`, `_M_X64`/`_M_AMD64` defined in `pirates_linux.h`; engine libs `-fno-rtti -fno-exceptions -fdelayed-template-parsing -std=gnu++17`; game `-fno-rtti -fexceptions`; link `-lSDL3 -ldxvk_d3d9`. `cpu_gate.cpp` and `CrashHandler.cpp` are not built.
- Shaders: **NSB passes with vs_1_1 / ps_1_1 programs** plus three `NiD3DXEffectShaderLib` `.fx` effects; no shader model above 1.1 (assets, below). DXVK translates these to SPIR-V; nothing of ours is needed if it runs.
- Audio: all Miles calls in `src/audio/AudioDriver.cpp` (+3 in `Sound.cpp`); `linux/miles` implements the 52 calls the game makes.
- Portability the Linux port already settled: `_stricmp`, `__declspec`, `__int64`, `unsigned long`/`DWORD` (Wine's headers: 32-bit `DWORD`), `wchar_t` (`-fshort-wchar` plus the CRT wide functions in `winshim/crt.cpp`), file/thread/timer calls (`winshim`). Saves are raw struct I/O (`game/SaveGame.cpp`); checked safe on LP64 (below).
- Third-party: no macOS binaries in `third_party/`. Linux builds SDL3, DXVK, FFmpeg and vkd3d in `linux/docker/Dockerfile`; Mac needs the same built natively. Steamworks is not used on macOS.

### What the assets show (Steam install copied to `Assets/`, examined 2026-12-08)

- **Shaders are small and old**: 38 `.vsh` (vs_1_1), 17 `.psh` (all ps_1_1), 3 `.fx` (`OceanWaterEMBM_ps11`, `OceanWaterEMBM_ps11_GF3`, `DanceReflection_ps11`: HLSL `compile vs_1_1` + inline `asm ps_1_1`), 53 `.nsb` / 14 `.nsf`, with FixedFunction implementations alongside. No SM2/SM3, no flow control. Only hard op: `texbem` (EMBM) in the two ocean `.fx`. `.xvu`/`.xpu`/`.xsc` are Xbox, ignored.
- **Shader libraries are already linked in**: the `.nl9`/`.np9` files in the FPKs are never loaded; `render/Renderer.cpp` `CreateShaderLibrary` registers `NSBShaderLib` / `NiD3DXEffectShaderLib` statically.
- **Sounds**: 1137 `.wav`, no MP3. 629 IMA-ADPCM (0x11), 508 16-bit PCM; mono and stereo; 22.05/44.1 kHz. Plus 12 binary `.cue` tables and audio CSV/XML scripts in the FPKs (game-side).
- **Movies**: 4 `.bik`, all Bink 1 `BIKi`, 640×480. FFmpeg decodes these.
- **Textures**: 3344 DDS, all DXT1/3/5; also 183 `.tga`, 301 `.bmp`, 7 `.pcx`, 5 `.jpg`. 11 `.cur` + 2 `.ani` files the game never loads.
- **Text**: `lang0.FPK` `.txt`/`.ini` are UTF-16LE with BOM; other data files ASCII, one Latin-1.
- **Case**: disk is `Assets/Shaders/FX/DX9`, code says `assets/shaders/fx/DX9`; `"Firaxis_Logo.bik"` vs `firaxis_logo.bik`; `"Assets\\Pak0.FPK"` uses a backslash. FPK entries are lowercase and looked up case-insensitively. Linux handles this with `linux/tools/casefix.py` (headers) and `winshim`'s `NameSearch` (files); check it holds on case-insensitive APFS and on a case-sensitive volume.

## Decisions

Taken in discussion and kept (2026-12-08 unless noted):

- **Per-OS code** (user): Windows code paths are unchanged; macOS-only code is selected by target OS.
- **Binary**: arm64 only; no Intel, no universal. **Minimum macOS: macOS 12 Monterey** (user, 2026-12-08, after the DXVK test: Homebrew MoltenVK 1.4.2's `libMoltenVK.dylib` has `minos` 12.0; every Apple Silicon Mac runs 12); `CMAKE_OSX_DEPLOYMENT_TARGET=12.0`, `-mmacosx-version-min=12.0`.
- **Signing**: the user has an Apple Developer ID; the build is signed and notarized (Xcode project from CMake, `-G Xcode`, or `codesign`/`notarytool` over the Ninja build; decide in Phase 6).
- **Steam**: no Steamworks on macOS; `SteamPresence` excluded (as Linux). Assets come from the Windows version of the game from any store, taken as identical; no hash check.
- **Assets and folders**: a first-run folder picker (`SDL_ShowOpenFolderDialog`, validated by finding `Pak0.FPK`) whenever no valid folder is configured, saved to the config, hand-editable. Config and saves in `~/Library/Application Support/`, never in the game folder (read-only or inside a CrossOver bottle). The picker is new Mac work; Linux runs from the current directory or `PIRATES_GAME_DIR`.
- **Defines** (user): the game's OS-neutral SDL/POSIX code that Linux put under `#ifdef PIRATES_LINUX` is written `#if defined(PIRATES_LINUX) || defined(PIRATES_MACOS)` at each site; no new umbrella define. `PIRATES_MACOS` also defines `PIRATES_MODERN` and `PIRATES_BUGFIX`. **Do not copy Linux's `_M_X64`/`_M_AMD64` definition for arm64**; anything that tests it gets a deliberate branch.
- **Windows headers**: Wine's headers as Linux does (`linux/compat`, `-include pirates_linux.h`); no `CompatMac.h`. Add `static_assert(sizeof(DWORD) == 4)`, `LONG`, `ULONG`, `FILETIME` and friends in the Mac prefix header, so any drift fails to compile.
- **Layout** (user): `linux/` stays where it is; the macOS CMake points into it (winshim, miles, bink, d3dx, compat, `gensources.py`). A small top-level **`macos/`** folder holds the Mac-only pieces: CMake, the Mac branches/patches (engine and DXVK), packaging (`Info.plist`, icon, signing), and the dependency build script. `Mac`-suffix files under `src/<subsystem>` only for the few truly Mac-only pieces, if any. Engine clang fixes: reuse `linux/gamebryo-linux.patch` through `linux/tools/enginepatch.py`; Mac additions go in a second patch in `macos/`.
- **Display** (user): borderless fullscreen at the desktop resolution only, no mode switching, rendered at the full Retina (backing) resolution, plus a render-scale option. `SdlHost` already creates high-pixel-density desktop-fullscreen windows; the render scale is new work, and the Mac mode list is not D3D adapter modes (`BuildModeList` unused).
- **Keyboard** (user): Mac conventions. Cmd+Q quits (SDL_EVENT_QUIT); Cmd acts as Ctrl for the game's Ctrl bindings (`SDL_KMOD_GUI` → `VK_CONTROL` in `SdlHost`; typed-character generation drops characters while GUI is held).
- **Shared code** (user): a change to shared (all-target) code is allowed if the Windows builds (matching cl 13.10 and modern x64) still build and behave identically and the gate (`tools/gate/tucheck.py`, `strict.py`) still passes; otherwise it goes under `#if defined(PIRATES_MACOS)`.
- **Floating point** (user): no fast-math on macOS: `-ffp-contract=off -fno-math-errno`, relax a flag only on a measured need. **A deliberate difference from Linux's `-ffast-math -mavx2 -mfma`.** The bit-exact paths stay in `X87Single` / `X87Ftol` / `IsNanUnderFastMath` (`core/MathUtil.h`).
- **Gate** (user): Mac-only files have no original, so no `checks/claims/` rows.
- **No decompiling for the port** (user): work from `src/` on a best-effort basis; Ghidra / `decomp.py` only when absolutely necessary.
- **Third-party code** (user; "no submodules, prebuilt checked in", kept): a clone still builds on its own. SDL3, FFmpeg (Bink-only), vkd3d-shader (static, inside `libd3dx.a`), DXVK (patched) and MoltenVK are checked in as arm64 libraries (macOS deployment target as above) with **the native build script in `macos/`** that makes them (Linux builds these in Docker). dr_wav, dr_mp3 and Wine's d3dx sources are already in `linux/`.
- **Build entry** (user): `python build.py --mac` configures `macos/` CMake and builds. The source list is **`linux/tools/gensources.py` generalised** (same VS-project-derived `sources.cmake`; add a Mac skip list if any file differs), not a new vcxproj reader and no `port.py cmake` subcommand.

Changed by the Linux port (user, 2026-12-08), reversing or replacing earlier choices:

- **Renderer: DXVK on MoltenVK (decided 2026-12-08, the Phase 0 test passed).** The Mac draws through unchanged `NiDX9Renderer` → D3D9 → DXVK → MoltenVK and the whole Metal phase is dropped. There is no fallback renderer (user, 2026-12-08: "Don't implement metal as the fallback for now. If [we] decide to implement metal it will be the primary."); if DXVK blockers appear, patch DXVK/MoltenVK and raise a decision with the user, not a switch to Metal. The earlier "Metal directly" decision is superseded. The MoltenVK libraries and the Vulkan loader join SDL3, FFmpeg, vkd3d-shader and DXVK in the `macos/` dependency script; the `.app` bundles `libMoltenVK` with its ICD json (or links MoltenVK directly) and `libvulkan`.
- **Audio: reuse `linux/miles`; miniaudio dropped.** The earlier miniaudio `mss.h` is not written. 3D follows Linux's Miles 9.3-style panning (constant-power pan, cones, doppler), **reversing the earlier "Fast 2D formulas" decision**: the modern Windows build runs real Miles 9.3 and cannot use Fast 2D, so all modern builds sound alike; in practice the game sends no velocity and z = 0. The milessrc Fast 2D findings stay below as a note.
- **Bink**: reuse `linux/bink` over an arm64 FFmpeg (the Dockerfile's configure line); `BinkMac.cpp` dropped.
- **Platform**: reuse `SdlHost` and `winshim`; the POSIX `NiSystem` layer, thread/atomic/file rewrites, the path-resolve helper (`PiratesUnixPath`) and `WindowMac.cpp` are dropped.
- **`wchar_t`**: Linux's `-fshort-wchar` + winshim's CRT wide functions; the `WideString` → `char16_t` rewrite is dropped.
- **Layout**: `macos/` plus `linux/`, replacing "Mac suffix files under `src/<subsystem>`", `third_party/<lib>/macos-arm64/` and `third_party/gamebryo-1.2.2/macos/` (the last only if Metal is ever chosen; see "Metal renderer (not planned)").

## Phase 0 — Spikes (3–4 weeks)

1. **DONE 2026-12-08: DXVK on MoltenVK (decided the renderer: DXVK).** Results below the list. Original brief: Build DXVK 3.1.1 (the tag `linux/docker/Dockerfile` pins) natively for macOS arm64 against MoltenVK, with `-Dnative_sdl3=enabled` and d3d9 only, plus a patch making `VK_EXT_transform_feedback` optional (used only by D3D11 stream output; MoltenVK lacks it; d3d9 does not need it). Get the **unchanged** `NiDX9Renderer`, with `linux/d3dx` (Wine d3dx9 + vkd3d-shader), to draw the game's menu, the sea and a town scene via `HeadlessScript` `shot`. Go: renderer settled. No-go: patch DXVK/MoltenVK and raise a decision with the user (no Metal fallback). Risks:
   - DXVK native is Linux-targeted: futex/eventfd (`util_sync`, threading), library loading (`dlopen` of `libvulkan`, `.so` naming), SSE intrinsics on arm64.
   - Feature reporting on Apple Silicon: `shaderInt64`, `scalarBlockLayout`, `nullDescriptor` (robustness2), push constants, descriptor indexing (MoltenVK argument buffers), `VK_EXT_depth_clip_enable`, `VK_EXT_extended_dynamic_state`, `customBorderColor`; each missing feature needs an optional path or an emulation, and DXVK's own device-selection checks may reject MoltenVK.
   - MoltenVK's minimum macOS exceeded 11: now 12 (Decisions).
   - Performance of D3D9 → SPIR-V → MSL for a 52k-LOC fixed-function/ps1.1 game: measure frame times at Retina resolution.

   **DXVK test results (2026-12-08; patch `macos/dxvk-macos.patch`, README beside it).**
   - DXVK 3.1.1 d3d9 builds natively on macOS arm64 (Apple clang 21, meson, SDL3 WSI with `DXVK_WSI_DRIVER=SDL3`, `SDL_Window*` as `HWND`) against MoltenVK 1.4.2 + vulkan-loader 1.4.363 (Homebrew) on an Apple M4 Max; Vulkan API 1.4.
   - The patch: 10 files, ~78 lines added, 14 removed. `__APPLE__` beside `__unix__` in `util_win32_compat.h`; `pthread_setname_np` one-argument form and `_NSGetExecutablePath` in `util_env.cpp`; `<cstddef>` in `util_math.h`; no `-Wl,--version-script` on darwin; `libvulkan.1.dylib` names and `/opt/homebrew`, `/usr/local` paths; `VK_KHR_portability_enumeration` + the `ENUMERATE_PORTABILITY` bit; five required features made optional (`geometryShader`, `shaderCullDistance`, `depthClipEnable`, `robustBufferAccess2`, `nullDescriptor`); a zeroed 64 KB dummy buffer (`DxvkContext::getNullBuffer`, `#ifdef __APPLE__`) at five sites in `dxvk_context.cpp` where DXVK binds `VK_NULL_HANDLE` buffers (MoltenVK crashed in `MVKBuffer::getMTLBuffer`). Transform feedback was already optional.
   - MoltenVK lacks: transform_feedback, depth_clip_enable (it has depthClipControl), custom_border_color, robustBufferAccess2, nullDescriptor, geometryShader, shaderCullDistance, depthBounds, logicOp, wideLines.
   - Drawn and verified (pixel read-back + screenshot): fixed function (XYZRHW and transformed XYZ), ps_1_1, vs_1_1 / vs_2_0 with `dcl`; ~120 fps at vsync. A `dcl`-less vs_1_1 drew nothing (unresolved), but all 38 of the game's `.vsh` files declare their inputs (checked), so the game does not hit it.
   - Still untested: null image and buffer views (unbound textures; likely needs dummy image views like the buffer one), clip planes with depthClip / cullDistance disabled, MSAA, odd formats, performance, and the game's `NiDX9Renderer` itself (needs the compile test first). libc++ is linked dynamically (`-static-libstdc++` is ignored on macOS).
2. **Compile test (about 1 week).** Apple clang over `src/` and the engine libs through the Linux CMake project (`macos/` CMake pointing into `linux/`), with Windows pieces as on Linux. Output: error census per subsystem (the stubs live on a throwaway branch; only the census goes into this plan). Checks inside it:
   - **`-fshort-wchar` with libc++**: libc++ and Apple's SDK headers assume 32-bit `wchar_t`; verify `<cwchar>`, `<string>`, `std::wstring` and `winshim/crt.cpp`'s wide functions compile and link together, or confine `-fshort-wchar` to the game and engine TUs and keep libc++ headers out of them.
   - **Wine's headers on Apple clang** (`WINE_UNICODE_NATIVE`, `__vectorcall=`, the `ms_abi` overrule in `pirates_linux.h`, `windef.h` under `-isystem`), `linux/tools/casefix.py` on a case-insensitive volume, `static_assert(sizeof(DWORD) == 4)` and kin.
   - arm64 builds of `NiMatrix3.h` (SSE) and `NiD3DUtils.h` (`_mm_cvtss_si32`): list every x86 intrinsic user in `src/` and the engine.
3. **Original under CrossOver: deferred** (user, 2026-12-08: skipped for now). See Verification.

## Phase 1 — Build system (1 week)

- `macos/CMakeLists.txt`: Apple clang, arm64, `CMAKE_OSX_DEPLOYMENT_TARGET` from Phase 0; includes `linux/sources.cmake` (regenerated by `gensources.py`), reuses `linux/CMakeLists.txt`'s `engine_library`, `win_compat`, `winshim`, `d3dx`, `miles`, `bink` logic (factor shared parts into an included file rather than copying; the Linux CMake changes only if it stays identical on Linux). Entry: `python build.py --mac`.
- `PIRATES_MACOS` (implies `PIRATES_MODERN`, `PIRATES_BUGFIX`); not `PIRATES_LINUX`. Flags: `-arch arm64`, `-ffp-contract=off -fno-math-errno`, no `-mavx2/-mfma/-ffast-math`, `-fdeclspec -fshort-wchar -fno-strict-aliasing -fwrapv`, engine `-fno-rtti -fno-exceptions -fdelayed-template-parsing`, game `-fno-rtti -fexceptions`, as Linux otherwise. `cpu_gate.cpp` and `CrashHandler.cpp` skipped as on Linux (a crash prints a stack to stderr; a `.ips` from the OS covers the rest).
- Engine: `python tools/gamebryo/port.py prepare`, `linux/tools/enginepatch.py apply`, then the Mac patch from `macos/`.
- `macos/` dependency script: SDL3 (`release-3.4.22`, the Dockerfile's tag), FFmpeg `n7.1.1` with the Dockerfile's configure line (Bink-only), vkd3d-shader `vkd3d-2.2` (static), DXVK `v3.1.1` + the Mac patch, MoltenVK; output checked in under `third_party/` as arm64 libraries (the "prebuilt checked in" decision).

## Phase 2 — Portability (1–2 weeks)

Mostly a compile-and-fix loop over the census from Phase 0; the Linux port did the bulk. Mac work:

- **`X87Single` / `X87Ftol`** (`core/MathUtil.h`): the two SSE users, bit-exact and feeding game logic. `X87Single` (round a double through float, as x87 24-bit mode) → scalar `(double)(float)x`; `X87Ftol` (truncate like `__ftol2`; NaN and out-of-range give 0, low 32 bits kept) → scalar with an explicit NaN/range check, because arm64's float-to-int conversion saturates. Unit checks over edge values (NaN, ±inf, ±2^31, ±2^63, halves).
- **`FastFloatToInt`** (`_mm_cvtss_si32` in `NiD3DUtils.h`) and `NiMatrix3.h`'s SSE: arm64 branches (`vcvtns_s32_f32` for round-to-nearest-even, to match `_mm_cvtss_si32`'s default rounding).
- Other engine x86: `Win32/NiMath.inl` (`fsincos`), `NiSkinInstance_Win32.cpp`, `NiProcessor.cpp` (x86 inline assembly) as they already compile on Linux (it builds with clang; check which are assembly and which are intrinsics, and that the skinning results match on arm64).
- `/proc/self/exe` → `_NSGetExecutablePath` (`winshim/crt.cpp`); `/proc/self/cmdline` → `argv` stored by the entry (`winshim/kernel.cpp`, `main.cpp`); `malloc_usable_size` → `malloc_size` (`winshim/crt.cpp`); `XDG_DATA_HOME`/`XDG_RUNTIME_DIR` paths → `~/Library/Application Support` and the lock file (`winshim/misc.cpp`, `kernel.cpp`, `SingleInstance.cpp`); `-lrt`/`atomic`/`-ldl` link bits; `mmap` use is POSIX and stays.
- Save structs: **checked, safe.** Everything `LoadOrSaveGameCore` (`game/SaveGame.cpp`) raw-reads uses `int`, `short`, `char`, `float`, `double` and plain enums; no `long`, `bool`, `wchar_t`, pointer or `size_t` members found (a text search, not a full read). P64X chunks use fixed-width `u32`. Only `SavedCityStats` has a size `static_assert`; add one per saved struct, sizes from the Windows build (shared change, flagged for a gate run). Enums have no explicit underlying type; clang makes them `int` like MSVC while values fit.
- `FILETIME` as two 32-bit fields (the FPK entry header raw-reads it: `FpkArchive::ReadEntryHeader`, `core/AssetIndex.cpp`): Wine's header already; covered by the `static_assert`s.

## Phase 3 — Platform (1–1.5 weeks)

Reuse `SdlHost` and `winshim`; the Mac deltas only:

- Window: `SDL_WINDOW_VULKAN` (surface via MoltenVK; a Metal renderer, if ever chosen, would use `SDL_WINDOW_METAL`) in `SdlCreateWindow`; borderless desktop fullscreen at backing resolution (already how `SdlHost` does desktop fullscreen); **render scale** (new): the game renders at scale × backing size and the swapchain/blit scales to the drawable; the mouse is rescaled as in `PiratesApp::HandleMessage`.
- Keyboard: `SDL_KMOD_GUI` → `VK_CONTROL` in the modifier translation and `GetAsyncKeyState(VK_CONTROL)`; `TypedCharacter` drops characters while GUI is held; Cmd+Q via `SDL_EVENT_QUIT`; the application menu's Quit.
- Folders: user folder (`GetUserGameDirectory`, about 20 callers: saves, `KeyMap.ini`, `champ.ion`) and config (`ResolveConfigPath`: `Config.ini` next to the game if writable, else `Config64.ini` in the user folder) → `~/Library/Application Support/<name>/`; the game dir comes from the folder picker/config, not the `.app` (read-only). `KeyMap_WASD.ini` and `pirates64_assets` ship in the bundle's `Resources`, found through the executable path.
- **Folder picker** (to write): `SDL_ShowOpenFolderDialog` on first run or when the configured folder lacks `Pak0.FPK`; saved to the config.
- `OpenInputLog`'s `D:\` rewrite (`MovieAndGamepad.cpp`): check how the Linux port left it; on macOS the bare name in the user folder.
- Cursor and message boxes: already SDL in `SdlHost`.
- **Rest of the engine**: the Linux patch (`gamebryo-linux.patch`) covers the clang/POSIX fixes (pointer-size casts, atomics, threads, `WIN32` define policy: the engine builds with `WIN32` defined, as Linux does); Mac needs only what Phase 0's compile test finds.

## Phase 4 — Audio and movies (1 week)

- Audio: `linux/miles` as is (own `mss.h`, software mixer on one SDL3 audio stream, dr_wav for PCM and IMA-ADPCM, dr_mp3 present but unused by these assets). CoreAudio is behind SDL3. Verify latency (`AIL_digital_latency`), EOS callbacks, loop counts and stream behaviour with `linux/miles/test`.
- **3D**: Linux's Miles 9.3-style panning (constant-power, cones, doppler), identical to the modern Windows build in intent. In practice the game sends no velocity and z = 0, and sets the distance factor to 0.001 and doppler to 0.
- **Note for a possible future all-builds fix** (not this port): the original's "Miles Fast 2D Positional Audio" provider (`milessrc/src/mssbase.cpp`, `DOLBY_update_sample`) pans differently. 2D (`AIL_set_sample_volume_pan`, `wavefile.cpp`): `g = vol^(10/6)`, `L = g·(1−pan)^0.3`, `R = g·pan^0.3`. 3D: past the min distance `g ·= min / (min + rolloff·(d − min))`, silent past max, `lr = acos(dot(listener right, unit direction)) / π`, `L = g·lr`, `R = g·(1−lr)` (0.5 each at centre), a 0.75 rear factor unless built with `USE_REAR` (unknown for 6.6a); cones ignored. Miles 9.3 pans centred 3D sounds at about 0.71 per side instead of 0.5, so the modern builds may be up to 3 dB louder than the original (estimated in `checks/lanes/audioport.md`, not measured). The game's own distance fade (`Sound3D::GetMixVolume`) applies first in all builds.
- Movies: `linux/bink` on an arm64 FFmpeg built with only the bink/binkaudio decoders and bink demuxer (the Dockerfile's `configure` line, `n7.1.1`); 4 files, `BIKi` 640×480; picture to a texture through the renderer, sound through the mixer.

## Phase 5 — Renderer

**The DXVK test passed: a small integration phase.** `NiDX9Renderer` unchanged → `d3d9` (DXVK, `libdxvk_d3d9.dylib` or static) → MoltenVK → Metal; D3DX from `linux/d3dx`. Work left (about 1–2 weeks): the Mac patch to DXVK (optional transform feedback and whatever Phase 0 found), swapchain and Retina/render scale (above), MoltenVK in the bundle, frame-time tuning, shader cache location (`~/Library/Caches`), and the `.fx` ocean through vkd3d-shader (already how Linux compiles `TOceanWaterEMBM_11`; check `texbem` and the inline `asm ps_1_1` path in `linux/d3dx/port/fx_compiler.c` on arm64).

### Metal renderer (not planned)

Not implemented, and not a fallback (user, 2026-12-08). If Metal is ever chosen it replaces DXVK as the primary renderer, which is a new decision. Kept as condensed design notes from the earlier plan; cost if ever chosen: ~3–5 person-months in all (about 2–3 more than the DXVK plan).

- **`NiMetalRenderer`** (new files in `third_party/gamebryo-1.2.2/macos/`, not in `port.patch`; C++ on Apple's **metal-cpp**, one thin Objective-C++ glue file for the `CAMetalLayer` from SDL; subclass of `NiRenderer`), modelled on `NiDX9Renderer`, implementing what the game uses: render states (alpha, stencil, z, fog), texturing modes, lights, render targets (reflections, `InterfaceTexture`), screen polygons, VB/IB managers. Used D3D9 features (checked): render-to-texture (planar water and dance reflections, shadow projector, env-map effect), projected texture coordinates, camera-space reflection generation, `texbem` and `texkill`, alpha test, stencil, linear fog in Z with vertex-shader fog, fixed-function stage ops `SelectArg1`, `Modulate`, `BlendTextureAlpha`, `AddSigned(2x)`, `Add`. Not used: user clip planes, point sprites, w-buffer, cube maps, `BUMPENVMAP` stage ops.
- **Shaders**: own vs_1_1 / ps_1_1 source → MSL translator at load time (3–5 weeks; parse the asm text; ps_1_x clamped fixed-point semantics, modifiers, co-issue, `texbem`; `#include` for the two fragment `.vsh`). The live `.fx` is `TOceanWaterEMBM_11` (water detail 2): translate its ~30-line HLSL vertex shader and effect states (about a week; decided earlier). Dance reflection uses the NSB, not the `.fx` (NSB-first lookup in `NiD3DShaderFactory`; keep that order). No game shader is copied into the repo.
- **Engine shader libraries** (2–4 weeks): an NSB loader into renderer-neutral pass descriptions (the 41 `.nsb` files, ~1,370 D3D tokens), `NSBShaderLib` ported against Metal stand-ins for `NiD3DShaderFactory` / `NiD3DShaderDeclaration` / `NiD3DUtility`; `NiD3DXEffectShaderLib` not built (the ocean `.fx` through the translator). `NSFParserLib` not needed.
- **Fixed-function emulation** in MSL from render/texture-stage state: the `Additive` shader (44 models), `EnvironmentMapNSF`, `EnvMapMultiPassNSF`, `SailShaderNSF(_MultiPass)`, the shaders-off path, fading terrain cells with shaders off; report UBYTE4 support so `TerrainShader.cpp` avoids the `_UC` variants.
- Textures: DDS DXT1/3/5 → Metal BC1/2/3 directly; TGA/BMP/PCX/JPG via `stb_image` in place of D3DX; `src/` direct D3D touches go through the renderer or `#if defined(PIRATES_MACOS)`; D3DX math → own helpers. The POSIX `NiSystem` and engine rewrites from the earlier plan are not needed (the Linux patch covers them).

## Phase 6 — Packaging and release (≤1 week)

- `.app` bundle (`macos/Info.plist`, icon): `pirates64` in `Contents/MacOS`; SDL3, DXVK, MoltenVK, `KeyMap_WASD.ini`, `pirates64_assets` in `Contents/Frameworks` / `Resources`; hardened runtime, signed with the Developer ID, notarized, arm64 only, deployment target 12.0; `libMoltenVK` + ICD json (or MoltenVK linked) and `libvulkan` inside. No assets inside; the folder picker finds them.
- **Release workflow**: a macOS job (a `macos-14` runner or the user's machine) beside the existing release workflow, building the dependencies with the `macos/` script and publishing the `.app` zip. Later, after the first working build.

## Verification

Fact (user, 2026-12-08): no GOG exe, no Windows machine or VM. The only original available is the Steam copy under CrossOver 26.3 on the Mac (`~/Applications/CrossOver.app`; bottle "Steam", win64). The Steam exe (sha256 5342209c…, NOTES "Three builds") is the GOG 2007 code under a packer (two sections, stub + encrypted payload, unpacked at runtime); its file does not match the pinned gog hash. No oracle dumps or render captures are checked in (only the tools), so there is no golden data to compare against.

- **Phase 0 third spike, "original under CrossOver"** (**deferred**, user, 2026-12-08: until it runs, verification uses the "If it doesn't" path below, side-by-side play against the Steam game under CrossOver): (a) the Steam game runs (`cxstart` from the command line); (b) dump the unpacked image from the running process and check its `.text` against the GOG layout (NOTES: PEMF's GOG byte probes pass on the unpacked Steam code); a precondition for (c), not for decompiling: `dbg.py` breaks at hard-coded GOG addresses, which hold only if the unpacked Steam code sits where GOG's does (its tools' hash check needs a "steam-unpacked" target or an override; decide then); (c) run `tools/oracle/dbg.py` with a Windows Python under CrossOver's wine, attached to the unpacked process: do breakpoints, WOW64 thread contexts and force-return work; (d) whether apitrace's 32-bit `d3d9.dll` wrapper traces under CrossOver.
- **If (c) works**: logic verification uses `tests/logic` + `tools/oracle` state dumps (globals, RNG per frame) of the Steam game under CrossOver, compared with the Mac build's by `tools/oracle/compare*.py` natively; same input via `HeadlessScript` `/script` files.
- **If it doesn't**: side-by-side play against the Steam game under CrossOver (manual screenshot comparison of scripted scenes), save files cross-loaded between the Steam game and the Mac build, audio listened against it. No x64-build captures are possible here (they need the modern Windows build and cdb).
- **Gate**: `tucheck.py` (cl 13.10) needs Windows and the GOG exe and does not run on this Mac. Shared-code changes made from the Mac cannot be gate-checked locally: they stay minimal and are flagged for a gate run by whoever has Windows, or kept under `#if defined(PIRATES_MACOS)` when in doubt.
- **Rendering**: `shot` verb on the Mac build against the Steam game's screenshots per scripted scene (under the DXVK path, Metal frame capture and `VK_LAYER` tools for debugging; apitrace's `render_oracle` does not apply).
- **Audio**: recorded output of scripted scenes vs the modern Windows build (same mixer family) and, by ear, the original; `linux/miles/test` and `linux/bink/test` as unit checks.
- **Saves**: load Steam-game saves on Mac and vice versa; round-trip byte compare.
- **FP**: dump runs over long sessions to catch arm64 FP drift (the strict flags and the `X87*` helpers are why this should hold).

## Open questions

- Signing flow in Phase 6: Xcode project vs scripted `codesign`/`notarytool` (Xcode was the earlier choice, from before the Linux CMake base).
