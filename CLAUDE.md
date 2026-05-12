# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this project is

A static-disassembly reimplementation of **Sid Meier's Pirates!** (2004 Firaxis remake) in C++. The plan is to take the shipped 32-bit Windows binary, decompile/reverse it function-by-function, and reproduce its behaviour in modern C++ that runs natively on current systems — option 3 from the user's framing ("be a complete schizo and try to disassemble the whole game into C++").

The project is at the **bootstrap stage**. There is no source tree, no build system, and no decompilation output checked in yet. The working directory currently holds only the original game install (the reverse-engineering target), so almost every "how do I…" question about source layout, build commands, or test runners has no answer yet — those decisions are still to be made. **Don't invent them.** When the user starts laying down structure, update this file.

## What's actually in the directory

This is a verbatim copy of the retail install:

- `Pirates!.exe` — the target. PE32 i386 GUI binary, ~3.3 MB, **v1.0.2.0 build 30927**, Firaxis 2004. This is the binary to disassemble.
- `ChallengePack.exe` — separate .NET assembly (the Challenge Pack DLC launcher). Different tech stack; treat as a side-quest, not part of the main RE work.
- `Mss32.dll` + `miles/win32/*.m3d`,`*.asi`,`*.flt` — Miles Sound System runtime. Audio goes through this.
- `binkw32.dll` + `Assets/Bink/*.bik` — RAD Bink Video for intro/logo movies.
- `msvcp71.dll`, `msvcr71.dll` — **Visual C++ 2003 (MSVC 7.1)** runtime. The original was built with MSVC 2003 — useful for matching calling conventions, name-mangling, RTTI layout, and CRT behaviour during decompilation.
- `Assets/Pak[0-8].FPK`, `Assets/lang0.FPK` — proprietary pack archives holding most game data. Format is undocumented; an unpacker is one of the first tools that'll be needed.
- `Assets/Bink/`, `Assets/Sounds/`, `Assets/Interface/`, `Assets/Shaders/FX/` — loose assets outside the FPKs. Sounds are plain `.wav`; shaders are FX (D3D9 effects).
- `Support/readme_*.htm` — the shipped HTML readme. Has install/system info, not game internals.
- `custom/` — user-replaceable DDS textures (flags, sail emblems). Useful as a known-format reference when figuring out asset loading.
- `milessrc/` — **Miles Sound System 6.6g SDK source** (in-tree). Headers + lib + 98 source files. The right version-match for Pirates!'s Mss32.dll. See "Working notes" below.
- `*.url` — marketing bookmarks. Ignore.

## Working notes for the RE effort

A few facts worth keeping in mind that aren't obvious from listing files:

- **32-bit, i386, MSVC 7.1, single binary.** Decompilers (Ghidra, IDA, Binary Ninja) all handle this comfortably. The MSVC 7.1 RTTI and STL fingerprints are well-known, which helps recover class hierarchies.
- **External middleware (Miles, Bink) stays as-is.** Stable C-ABI DLLs that the shipped binary links against. Decomp surfaces them as ordinary imports; keep calling `Mss32.dll` / `binkw32.dll` directly. Replacing them would diverge from original behaviour without solving anything — the compat issues live in `Pirates!.exe` itself.
- **Pirates!'s `Mss32.dll` is MSS 6.6a (2004 build).** Confirmed by the embedded `DLS Listing - Version 6.6a` and `MIDI Listing - Version 6.6a` copyright strings. Ignore the PE resource `FileVersion: 3.0.0.0` — RAD never updated VERSIONINFO across major bumps; that field is stale stub metadata on most of their middleware.
- **Miles SDK source at `milessrc/` is version 6.6g** (`mss.h` defines `MSS_VERSION "6.6g"`). 6.6g vs 6.6a is patch-level drift — same major.minor — so signatures and struct layouts match closely. **Use this as the primary semantic reference for any Pirates! code path that touches Miles.**
  - `milessrc/include/mss.h` — full Miles API header (~5500 lines).
  - `milessrc/lib/mss.lib` — companion lib.
  - `milessrc/src/` — 98 files of MSS implementation: DSP (autopan, bandpass, chorus, compress, flange, parmeq, phaser, allpass, delay, ringmod, shelfeq, lowpass/highpass), DLS synth + parsing, MIDI ↔ XMI, MP3 codec, EAX/IA3D headers, hand-written x86 math asm (math_a / math_amd / math_sse).
- **Miles + bitness:** No x64 build of MSS exists pre-9.x. Going 64-bit would require either porting 6.6g ourselves or jumping to a much later MSS — which the user's domain knowledge says involves significant API churn (don't assume compat). This is a real constraint behind the 32-bit Windows default, not just a stylistic choice.
- **MSS 9.3 SDK at `D:\vault\milesss-v9.3b` is superseded** for this project. Don't use 9.3 headers, libs, or PDBs as references for 6.6a Pirates! work — too much API drift between 6 and 9 to trust. Path is noted only in case some 9.3-only doc is incidentally useful for unrelated context.
- **We have Bink *headers*** (no source — location TBD). Enough to correctly type Bink imports during decomp (`BINK*`, `BINKBUF*`, function signatures, enums) instead of reverse-typing from call sites. Execution still goes through `binkw32.dll`.
- **FPK archives are the gating item for asset work.** Until the format is reversed, the game's data model can only be inferred from code. There may be community tools for this (Pirates! has had a modding scene); check before writing one from scratch.
- **D3D9** is the rendering API (FX shaders confirm this). Keep it; it still works on Win11. Render-backend abstractions are a not-yet-decided question, not a default.
- **Default target is 32-bit Windows**, matching the original. That keeps Miles/Bink/D3D9 ABI-compatible, makes 1:1 byte/behaviour comparison against `Pirates!.exe` straightforward, and avoids whole categories of pointer-size and FP-semantics divergence during decomp. 64-bit / cross-platform are *possible later moves*, not assumed goals — flag explicitly if the user signals that direction.
- **Compiler choice is split by component:**
  - Greenfield code, tooling, build scripts, anything standalone → **modern MSVC (VS2022)**. Modern C++, working tooling (ASAN, TTD, decent IntelliSense), targets 32-bit i386 fine.
  - The hook DLL is a special case. Calling conventions, plain struct layouts, and vtable layouts for single/multiple inheritance are stable enough across MSVC 7.1↔2022 that simple hooks work fine. **STL ABI is not stable** — `std::string`, `std::vector`, `std::map` have different layouts. Exceptions and RTTI also don't survive a compiler mismatch.
  - For hooks at clean C-style API surfaces (DirectInput, Win32 messages, D3D9, Miles, Bink) — modern MSVC is fine, no STL on the boundary.
  - For hooks deep in the game's own C++ logic (UI, save/load, internal subsystems) — boundary types include STL. Two real options: write VS7.1-layout adapter structs (`vs7_string`, etc.) and never let real STL types cross, OR install **VS2003 specifically for the hook DLL**. The right call depends on volume of deep-hook work; defer the decision until we actually hit it.
  - DON'T pretend "boundary discipline" makes STL on the seam go away — for hooks of existing C++ functions, the boundary types are dictated by the original's signatures, not by us.

## Build / run / test

**There is no build system yet.** When one is added (CMake is the obvious default for a C++ port of this size), document the canonical configure/build/test/run commands here.

To run the original game for reference behaviour, launch `Pirates!.exe` directly on a Windows machine — it works on Win11 in most cases, with the usual caveats that motivated this project (compatibility quirks on modern hardware).

## House rules (from global CLAUDE.md, worth restating for this project)

- The user is an expert in C++/Python/C#. Skip tutorial-level explanations.
- For open-ended tasks, ask what's actually wrong before reading code, and read the relevant system end-to-end before patching.
- Flag improvements; don't silently overengineer.
- Don't fabricate commands, file paths, or "common tasks" that haven't been established. If the answer is "we haven't decided yet," say that.
