# Notes

Lab notebook. Measurements and the reasoning behind them; append-only in spirit.
`LEDGER.md` holds the current state.

## 2026-11-11: first measurements of the target

Target: `Pirates!.exe`, 3,334,144 bytes, sha256 `ff63d5dc...153e`, image base 0x400000,
entry RVA 0x1F232C, linker 7.10.

### Sections

| section | VA | virtual size | raw size | non-zero tail ends at |
|---|---|---|---|---|
| `.text` | 0x001000 | 0x2C1000 (2,887,680) | 0x2C1000 | 2,885,050 |
| `.rdata` | 0x2C2000 | 0x057000 (356,352) | 0x057000 | 355,943 |
| `.data` | 0x319000 | 0x1D8000 (1,933,312) | 0x011000 (69,632) | 66,409 |
| `.rsrc` | 0x4F1000 | 0x002000 | 0x002000 | directory size 0x1B08 |
| `.modCode` | 0x4F3000 | 0x001000 | 0x001000 | all zeros, flags 0x70000020 (RWX-ish) |
| `.modData` | 0x4F4000 | 0x001000 | 0x001000 | all zeros, flags 0xC0000040 |

- 0xCC bytes in `.text`: 70,451 (upper bound on int3 padding; includes operand bytes).
- `.data` is 66 KB initialised, about 1.86 MB zero-fill.
- **The section table is not pristine linker output.** Every virtual size is exactly
  page-rounded, file alignment is 0x1000, and two empty `.modCode` / `.modData` sections
  sit at the end. Origin unknown (open question for the user: is this Adam Milazzo's
  patch-ready exe?). Contents of the original four sections have not been compared with
  an untouched retail copy.
- **No base relocation table** (data directory 5 is empty). Absolute address references
  can only be found by analysis; a ck2-style delink has no ground truth for DIR32 here.
- No export table. Imports at RVA 0x316DA8, IAT at 0x2C2000 (0x5AC bytes).

### Rich header (`tools/pirlib/rich.py`)

| product | build | objects |
|---|---|---|
| Utc1310_LTCG_CPP | 3077 | 161 |
| Utc1310_CPP | 3077 | 410 |
| Utc1310_CPP | 4035 | 121 |
| Utc1310_C | 3077 | 15 |
| Utc1310_C | 2067 | 12 |
| Utc1310_C | 2179 | 2 |
| Utc1310_C | 4035 | 1 |
| Utc13_C | 9178 | 3 |
| Masm710 | 3077 | 8 |
| Masm614 | 8444 | 6 |
| AliasObj710 | 2067 | 6 |
| Implib710 / Implib700 | various | 27 |
| Import0 | 0 | 518 |
| Cvtres710 / Linker710 | 3052 / 3077 | 1 / 1 |

- **161 `/GL` objects** compiled with cl 13.10.3077 (VC++ 2003 RTM). That is the LTCG
  tier. Presumed to be the game's own code; not yet verified which bytes they own.
- **About 570 non-LTCG compiled objects** across four compiler builds: a COFF tier of
  static libraries. Which library owns which build number is not yet established.
- Visual Studio .NET 2003 is installed on this machine at
  `C:\Program Files (x86)\Microsoft Visual Studio .NET 2003` (cl build not yet checked
  against 3077).

### Strings

- Gamebryo 10.1.0.0, statically linked: `NiMain`, `NiAnimation`, `NiCollision`, `NiDX9`
  version strings, plus the NIF and KFM file-format banners.
- D3DX (76 hits), zlib (`deflate 1.` / `inflate 1.` banners), libpng.
- PDB path only: `c:\Projects\branches\piratespcpatch\Pirates\Release\Pirates!.pdb`.
- One source path: `.\FLandscape.cpp`.
- **RTTI is effectively off.** Four type descriptors in the whole image: `type_info`,
  `exception`, `std::logic_error`, `std::length_error`. Class hierarchies cannot be
  recovered from RTTI for game or Gamebryo classes (Gamebryo carries its own `NiRTTI`
  name strings, which is a separate thing and not yet examined).

### Acquired inputs (all under `artifacts/`, sha1 checked against the archive.org metadata)

| what | archive.org item | file sha1 |
|---|---|---|
| VS .NET 2003 Professional disc 1 | `X09-46364` | `33a96c2dfe0ed5bd344f8f77de13133c5b850850` |
| VS .NET 2003 Professional disc 2 | `X09-46368` | `73cb52de769b38701df39cb55a82cb1536458857` |
| Gamebryo 1.1.2 evaluation, unpacked | `gamebryo-1.1.2-evaluation-unpack` | `166775f1e872b6b27bdb00640f6f8a667576168e` |
| Gamebryo 1.2 full source | `gamebryo-1.2-source` | `eb9eabd360f17401502c71018e011ec0f295d31b` |

- The disc dumps are Alcohol MDF images with 2448-byte sectors (2352 raw + 96 subchannel),
  Mode 1; `tools/toolchain/mdf2iso.py` cooks them to ISO for 7-Zip. The compiler is loose
  on disc 1 under `Program Files\Microsoft Visual Studio .NET 2003\Vc7\bin`; `msobj71.dll`
  (needed by `/GL` code generation) is only on disc 2 under `Common7\IDE`.
- Not fetched yet: DirectX SDK Summer 2004 / October 2004 (`dxsdk_sum2004`, `dxsdk_oct2004`
  exist on archive.org) for the static D3DX; which one matches is untested.
- Prior Pirates! projects cloned to `artifacts/prior` (GitHub, shallow): `pemfofficial/PEMF`
  @ 27a146c, `twitchplayskh/Pirates-Unbound` @ ec87727, `DENYHAX/sidmeierspirates-pvp`
  @ bc5fd73. Their addresses are for the retail 1.02 and/or Steam executables; the Steam
  build is, per the pvp project's log, a different compile of the same source, so its
  addresses do not carry over directly.

### Gamebryo: the libraries in the image are the 1.1.2 evaluation SDK's

`python tools/libmatch/match.py gamebryo_1.1.2_release artifacts/extracted/gamebryo_1.1.2_eval/SDK/Win32/Lib/VC71/ReleaseLib`

33 libs, 33,704 code sections: 10,852 found at exactly one address, 1,783 at several
(identical small functions), 9,237 absent, 11,832 too small to search for (< 16 bytes or
no 6-byte relocation-free run). 695,165 bytes of `.text` covered (24.1%); 3,329 distinct
addresses named. Largest: NiMain 266 KB, NiCollision 164 KB, NiAnimation 139 KB,
NiDX9Renderer 137 KB, NiParticle 90 KB. Libraries the game does not link (the DX8
renderer, NiOpenFlight) also score, through COMDATs they share with the ones it does, so
the per-library unique counts overstate which libraries are present.

### What the ck2 workflow keeps and loses here

ck2 reconstructs from a full private PDB; every gate there reads it. Without one:

- Kept: repo shape, pinned target, PE/Rich readers, headless Ghidra, the debugger tracer,
  the idea of holding out one function at a time behind convention adapters, structural
  audits (callees, vtable slots, literals, control flow) re-keyed by address.
- Lost: line gate, per-line callee gate, TPI type extractor, source layout from recorded
  paths, parameter locations from symbol records (LTCG custom conventions must come from
  analysis), contribution-based delink.
- The bar set by the user: same behaviour, not same bytes.

## 2026-11-11 (later): three builds, the library partition, the toolchain end to end

### Three builds of 1.0.2.0 (30927)

| | size | sha256 | link time | PDB path | who uses it |
|---|---|---|---|---|---|
| retail 1.02 | 3,325,952 | `ffb2cd92...` | 2005-07-06 | `c:\Projects\branches\piratespcpatch\...` | pvp project; Adam Milazzo's database |
| ours | 3,334,144 | `ff63d5dc...` | 2005-07-06 | same | retail 1.02 with `.text` patches and `.modCode` / `.modData` appended |
| GOG | 3,323,288 | `6e88b90e...` | 2007-02-16 | `d:\projects\archive\PiratesPC\...` | PEMF, nicolas-found42 |
| Steam | 1,189,888 | `5342209c...` | (packed) | | packed; PEMF reports the unpacked code passes its GOG byte probes, pvp reports its `.text` differs from retail 1.02 |

- Sizes, hashes and the GOG header facts are as recorded by those projects, not measured
  here: neither a clean retail exe nor the GOG / Steam exe is on this machine.
- The Steam install folder (`D:\SteamLibrary\steamapps\common\Sid Meier's Pirates!`) holds
  our patched exe (same sha256, written 2026-05-05), not Steam's. Every other file there
  dates from the install.
- GOG `.text` is 2,878,602 bytes against 2,885,050 here: a recompile, not a patch.
- Recommendation: pin the 2007 compile. It is the code on sale, a clean copy is obtainable,
  and the larger body of outside knowledge (PEMF) is keyed to it. Adam's database then
  crosses over through a function map between the two compiles, which is needed in either
  direction anyway.

### D3DX: the Summer 2004 SDK's static `d3dx9.lib` is the one in the image

`python tools/libmatch/match.py d3dx9_sum2004 artifacts/extracted/dxsdk_sum2004/x/Lib/d3dx9.lib`

7,552 code sections: 2,037 unique, 400 multi, 3,861 absent. 793,658 bytes of `.text`
(27.5%), 1,775 names. The libjpeg / libpng / zlib banners are D3DX's own copies. The
VS2003 CRT / ATL / MFC static libs account for 2,157 bytes (the CRT is the DLL).

### The partition (`tools/libmatch/coverage.py`)

Non-LTCG objects sit in link order, so the libraries are bands:

    0x001000 - 0x127700   game
    0x127700 - 0x137020   game and Gamebryo COMDATs interleaved
    0x137020 - 0x1F3000   Gamebryo
    0x1F3000 - 0x2B5000   D3DX (the CRT entry point 0x1F232C sits at the seam)
    0x2B5000 - 0x2C0000   Gamebryo again (small)

Below 0x137020: 3,006 functions, 1,205,982 bytes, of which 124 (10,650 bytes) are matched
library COMDATs. The remaining 2,882 functions, 1,195,332 bytes, are the reconstruction's
work list. Sizes: the largest is 32,911 bytes, ten are over 11,900, the median is 127.
Adam's database hand-names 247 of them and gives 1,579 a type string. Its other "user"
names are on library functions (745 on D3DX, 65 on Gamebryo), where the vendor symbol now
supersedes them (201 addresses carry both; the hand name stays as a secondary label).

### Toolchain inputs added

| what | archive.org item | sha1 |
|---|---|---|
| DirectX 9.0 SDK Summer 2004 | `dxsdk_sum2004` | `73d875b97591f48707c38ec0dbc63982ff45c661` |
| Platform SDK February 2003 (13 cabs) | `psdk-full.-1` | per file, all checked against the item metadata |

- The Platform SDK is MSI + cabs; `msiexec /a CoreSDK-x86.msi /qn TARGETDIR=...` unpacks it
  without installing. Headers and libs land under `common\`.
- Gamebryo's D3D headers need `/D_DX9`. 1.1.2 has no `NiNew`; objects are made with `new`.
- **The evaluation SDK is time-locked.** `smoke.exe` exits inside `NiInit` with a message
  box "NetImmerse Evaluation Copy: The supplied Gamebryo timelock (8469DD85B0554A49,
  Internal) has expired". The code is `NiSystem.lib`'s `timelock.obj`
  (`?NiInitTimeLock@@YAHXZ`) and `NiSystemTimelock.obj`; the string `timelock` does not
  occur in the game's image, and 39 other NiSystem sections do match it. `smoke.py`
  therefore links only, and runs with `--run`.

### Game data

`python tools/fpk/unfpk.py`: the FPK container is the Civ4 one (format in the script's
docstring; PEMF's `tools/fpk.py` was the reference). 15,116 entries, 846,972,160 bytes,
flat namespace, no name in more than one archive.

### The outside projects, read

- **PEMF** (`pemfofficial/PEMF`): a `version.dll` mod framework for the GOG build. The
  worth is `docs/GAME_API.md` (413 distinct addresses), `src/core/game.h` and
  `re/out/offsets.json`; about 1,300 distinct addresses across the tree.
- **nicolas-found42/sid-meiers-pirates** @ 3a3c634: GOG build. A Ghidra inventory of 8,181
  functions (8,099 placeholder names; the 82 others are Ghidra's own), machine-generated
  C++ candidates for 7,862 functions of which 6 are byte-identical (119 fail, the rest
  unverified), and `reconstruction/include/vtable-map.json`, 562 vtables with their slots
  and storing functions. No names, no types beyond synthetic ones. Its matching premise
  (byte-identical per function with `/O2`) does not hold for the LTCG band.
- **pvp**: the ship battle on retail 1.02, so its addresses are ours: `ShipBattle`
  0x479FA0, `ShipMove` 0x477460, `Fire` 0x477C10, the AI 0x478690, the 0x4A8-byte ship
  table at 0x8BE468, and more in `docs/DEVLOG.md` "Session 1".

## 2026-11-12: goals agreed, repinned to the GOG exe

### Decisions (user; the full text is `CLAUDE.md`, "Goals")

- Deliver the source and a game that works on a modern machine; the source wins a conflict.
- Rebuild, do not swap: no reconstructed functions hosted in the original process. The
  VC7.1 x86 matching build is the oracle; a modern x64 build is compiled alongside and
  used at the end.
- The target is the 2007 compile (GOG). Features: widescreen and alt-tab, falling out of
  the reconstruction; gameplay changes opt-in with vanilla defaults, none chosen.
- "Addresses are ours" in the entries above means the 2005 image, now called `retail05`.

### The GOG image, measured

`artifacts/target/gog/Pirates!.exe`, copied from `D:\games\Sid Meier's Pirates`:
3,323,288 bytes, sha256 `6e88b90e...47c9`, as PEMF and nicolas-found42 recorded.

- Linked 2007-02-16 22:13:27 UTC. PDB path `d:\projects\archive\PiratesPC\Pirates\Release\Pirates!.pdb`.
- Four sections, virtual sizes not rounded (`.text` 0x2BEC8A): untouched linker output.
  `.text` 0x1000, `.rdata` 0x2C0000, `.data` 0x317000, `.rsrc` 0x4EF000. Entry RVA
  0x1F09AC. No base relocations here either.
- Rich header: the same as the 2005 image entry for entry (161 `/GL` objects, 410 + 121
  C++, the same C and MASM counts) except Import0, 516 against 518.
- Library match, same commands as 2026-11-11: Gamebryo 1.1.2 10,852 unique / 1,783 multi /
  9,237 absent, 695,165 bytes; D3DX Summer 2004 2,037 / 400 / 3,861, 793,658 bytes; VC7.1
  libs 2,157 bytes. **Every count is identical to the 2005 image's.** The two compiles
  link the same library objects; what differs is the game band.
- Ghidra auto-analysis: 8,526 functions in 2.7 min; `apply_names.py` named 5,120 and
  created 1,094 more. 45,050 bytes of `.text` in no function, 76,154 padding.
- Partition: solid library code starts at RVA 0x134410 (0x137020 in the 2005 image). Below
  it 2,463 unclaimed functions, 1,152,439 bytes, and 100 matched library COMDATs (6,212
  bytes). Largest function 32,911 bytes, the same size as the 2005 image's largest; tenth
  largest 11,969; median 159.
- The function count is not comparable with the 2005 image's 2,882: that project had IDA's
  10,401 function starts applied before counting, this one has only Ghidra's discovery.
  The byte totals (1,152,439 against 1,195,332) are the better comparison, and 43 KB of
  that gap is about the size of what is in no function here. Not resolved.

### Tooling change

`config.toml` now holds `[targets]`; `PIRATES_TARGET` selects one and everything derived
from an image lives under `build/<target>/`. The 2005 project moved to `build/retail05/`
unchanged (still opens: 11,151 functions). `apply_idb.py` refuses a target without
`idb = true`.

### Build system (as2's shape)

`pirates.sln` / `pirates.vcxproj` at the root, Debug / Release x Win32 / x64, the installed
toolset by default and `/p:PiratesMatching=true` for the original one. `build.py` wraps it.
Tested with MSBuild from VS Insiders 12217.175 on `src/scaffold.cpp` (the smoke test as a
WinMain).

- **cl 13.10 and link 7.10 cannot read the response files MSBuild writes** (UTF-16 with a
  BOM): cl reports `unrecognized source file type 'ÿþ/'`, link `cannot open input file`.
  as2 does not meet this (VS2015 reads them). `tools/toolchain/vc71shim.cs`, compiled by a
  project target with the .NET Framework's csc into `build/vc71shim/{cl,link}.exe` and put
  first on the build's PATH, rewrites each `@file` as ANSI and runs the next tool of the
  same name on PATH.
- Switches the targets add that the old tools ignore with a warning: cl D4002 for
  `/diagnostics:classic /sdl- /fp:precise /Zc:inline /permissive /external:W3 /analyze-
  /errorReport:queue`; link LNK4044 for `/ERRORREPORT /MANIFEST:NO /LTCGOUT /DYNAMICBASE
  /NXCOMPAT`. `/fp:precise` being ignored matters: the floating-point model in the matching
  build is cl 13.10's default, as it should be.
- `/SAFESEH` (the targets' default) fails the link: LNK2026 on six MASM objects of the
  Summer 2004 `d3dx9.lib`. Off in matching mode. Whether the game's image has a safe
  handler table has not been looked at.
- Result: `build/msbuild/Win32/ReleaseMatching/Pirates!.exe`, 1,175,552 bytes, Rich header
  `Utc1310_LTCG_CPP 3077` x 1 and `Linker710 3077`.
- **Modern build, compile only** (`/std:c++latest /permissive-`), errors all in Gamebryo
  1.1.2 headers. Before `/Zc:twoPhase-`: over 100 (dependent base members named without
  `this->`, `NiTPointerMap.inl`, `NiTStringMap.inl`). With it, Win32: 6 (`NiDX9Renderer.inl`
  154-161 return string literals as `char*`; `NiRTTI.h`'s `NiDeclareRootRTTI` expansion in
  `NiObject.h` and `NiShader.h` returns `false` from a function returning a pointer). x64:
  18, those plus inline `__asm` in `NiD3DUtils.h`. The headers are vendor files under
  `artifacts/` and were not edited. Not tried: `/Zc:strictStrings-`, the 1.2 source's
  headers.
- Later the same day the modern configuration took as2's flag set at the user's word
  (`/arch:AVX2` + `src/cpu_gate.cpp`, `/fp:fast`, exceptions off, `/Ob3`, unity). x64 then
  reports 14 errors, in the same four Gamebryo headers (`NiD3DUtils.h` 8,
  `NiDX9Renderer.inl` 4, `NiObject.h` 1, `NiShader.h` 1).
### The function map, retail05 -> gog (`tools/map/fnmap.py`)

Each function is reduced to its instruction bytes with every image address zeroed (absolute
operands inside the image, call / jump targets outside the function, jump tables as offsets)
and the two images are paired: unique identical signatures, then votes from the references
of paired functions (which also gives a data map), then alignment in address order between
paired neighbours. 0.4 min, pure Python with capstone.

- **10,762 function pairs; 10,621 have the identical signature.** In the game band (gog RVA
  below 0x134410): 2,980 pairs, **2,944 identical (1,219,773 bytes), 36 differing (18,556
  bytes)**. The 2007 compile is the 2005 source with a handful of functions changed
  (`_WinMain@16` among them); some of the 36 may instead be the patches in our 2005 exe.
  The list: `build/map/fnmap.tsv`, rows with sim < 1.
- 11,811 data addresses mapped by votes. `tools/map/maplib.py` also translates an address
  between two voted neighbours that moved by the same amount (within 0x1000).
- Checked against outside names for the gog build: PEMF's `GAME_API.md` (5 functions that
  also carry one of Adam's names: `GetMoraleLevel` / `GetCrewHappiness`, `WrapText` /
  `WordWrap`, `AddText0` / `struct1_setF`, `AddText1` / `struct1_appendF`, `TextFormat` /
  `struct1_vsformat`) and `src/core/game.h` (10: the same plus `ShowDialogDirect` /
  `UnkShowMsgOrAskPlayer`, `PlayWorldSound` / `UnkAudio1`, `SpawnShipFn` / `SpawnShip`,
  `SpawnShipRole4Fn` / `CreateVillainShip`, `SpawnShipRole3Fn` / `CreateTreasureFleetShip`,
  and `MainLoop` / `GetRawInput`, the one pair that does not obviously say the same thing).
- Function starts. Ghidra alone leaves 45 KB of gog's `.text` in no function. Functions are
  16-aligned and separated by int3, so an aligned address after int3 **in bytes no known
  function covers** is taken as a start in both images; 1,652 starts were added to gog
  (`build/map/newstarts.gog.tsv`, `tools/ghidra/mkfuncs.py`), 285 to retail05.
  **Mistake made on the way:** without the "no known function covers" condition the rule
  split real functions (an instruction can end in 0xCC before an aligned one), including the
  33 KB `Duel`; that version was applied to the gog project, which was then rebuilt from
  scratch. A pair whose sides differ in size by more than 1.2x now drops padding-derived
  starts inside the longer side's span.
- Carried over to gog (`tools/map/xlate_idb.py` -> `build/gog/idb`, then `apply_idb.py`):
  10,208 of IDA's 10,401 functions, 31,188 of 32,275 line comments, 586 of 612 hand data
  labels. Hand-named game-band functions: 259 of 265; the six lost are `DoNothing1`,
  `DoNothing2`, `std::logic_error::heap_DTOR`, `virtualStream_base_dtor` and two
  `reserve_message` library names.
- gog after all of it: 11,260 functions in Ghidra. **Game band: 2,894 functions,
  1,196,471 bytes**, 248 with a hand name; plus 101 library COMDATs (6,243 bytes). Largest
  32,911, tenth 11,707, median 135.

### Types in the gog Ghidra project

- **Library types from the original compiler** (`tools/types/mktypes.py`,
  `import_types.py`). cl 13.10 `/Zi` on a generated translation unit that includes the
  Windows, Direct3D / D3DX, DirectInput, Gamebryo (NiSystem, NiMain, NiAnimation,
  NiCollision, NiParticle, NiDX9Renderer, NiBinaryShaderLib, NiD3DXEffectShaderLib) and Miles
  headers and holds one pointer to each of the 519 classes / structs / unions found in the
  preprocessed text. The PDB (MSF 7.00, 4.4 MB) is loaded by Ghidra on `libtypes.exe`,
  imported into the same project, and its types copied over: 1,166 structs, 263 enums, 549
  typedefs, 8,679 function types. `NiNode` 236 bytes, `NiAVObject` 180, `NiObject` 12,
  `NiDX9Renderer` 1,888, `D3DXMATRIX` 64. 473 types are declared but empty (nothing in the
  translation unit completes them).
- `tools/ghidra/demangle.py`: 5,178 of 5,185 mangled vendor names demangled and applied as
  signatures, in their class namespaces.
- **IDA's types** (`tools/idb/export_types.py`, `tools/types/import_idb_types.py`): the 460
  local types exported as structure (member offsets and sizes), not parsed from `types.h`.
  286 are library or Windows names the PDB already supplies (kept); built into `/idb`: 77
  structs (1,047 members), 29 unions, 67 enums. 2,430 typed globals placed through the data
  map, among them `g_ships` (`ship[256]`, 1,116 bytes each) and `g_shipTypes`; 2,783 not
  placed are strings IDA typed as `char[]` without a length and import slots.
- **IDA's prototypes with their argument locations**: 3,642, of which 2,105 applied to
  game functions with explicit storage per parameter (189 `__usercall` and 53 `__userpurge`
  in the game band: registers such as `al`, `eax`, `esi`, `edi`, `ebx` carry arguments).
  1,468 on library functions skipped in favour of the vendor signatures, 62 unmapped.
- Effect: `SpawnShip` decompiles to `g_ships[i].crewCount = (short)g_shipTypes[t].maxCrew -
  ...`, `ResetPlayer` to `void ResetPlayer(char bResetMissions, eResetPlayer resetType)`
  calling `HandleMissionOutcome(i, MS_Canceled)`. `tools/ghidra/decomp.py` prints a function
  with its callers and callees.
- Not done: PEMF's `game.h` structs and 83 addresses are not entered; field comments on
  struct members are imported, enum-typed 16-bit fields stay `short` as in IDA.

### The per-function gate and the first pilot

- `tools/types/mkheader.py` writes IDA's game types as C++ (`build/idb/idb_types.h`: 228
  structs, unions and enums, packed, every member at its offset, a compile-time size check
  after each) and the 212 hand-named typed globals as externs (`idb_globals.h`). cl 13.10
  compiles them; every size check holds.
- `tools/gate/tucheck.py <file.cpp>`: cl 13.10 `/O2 /Gy /MD /GR-` **without `/GL`** (a `/GL`
  object has no code until the whole program links), then each function with a claim
  (`claims.tsv`: decorated symbol, gog rva) against the original: similarity of the masked
  instruction streams, and the differences in callees, constants and named globals.
- **Pilot: `GetCrewHappiness` (gog 0x4810), `tests/pilot/crew.cpp`.** Written from the
  decompiler output in one attempt; 43 instructions, **identical** to the original's. That
  one result covers the compiler build, `/O2`, the generated headers and the gate. It is a
  leaf with no calls and a plain `__cdecl`; it says nothing yet about functions whose
  callers pass arguments in registers, which the non-`/GL` compile cannot reproduce.

### Compiler flags, measured on the game band (2,826 functions of 8 bytes or more)

| evidence | game | Gamebryo (vendor `/O2`, for scale: 3,611 functions) |
|---|---|---|
| calls `__security_check_cookie` | 0 | 0 |
| starts `push ebp; mov ebp, esp` | 29 | 11 |
| uses SSE | 0 | 0 |
| uses x87 | 611 | 581 |
| calls `__ftol2` | 805 | 46 |
| inline `fistp` | 0 | 16 |

No `/GS`, frame pointers omitted, no `/arch`, no `/QIfist`. Nothing contradicts `/O2 /MD
/GR-`. Not separated: `/G6` from `/G7`, and whether exceptions were enabled.

### Translation units: what was tried

- The CRT's initialiser table (`_initterm` call at RVA 0x1F0ACC, table 0x317000..0x31774C):
  466 entries in increasing address order, all at the end of `.text` (0x2BBEE3..0x2BDD60,
  where cl 13.10 puts dynamic initialisers), not in the game band. 22 are matched Gamebryo
  code; many of the rest register an RTTI name string. 41 call into the game band.
- Data locality: of 2,847 `.data` / `.bss` addresses the game band refers to, 2,059 are
  used within a span of 60 functions. Rank correlation between a datum's address and the
  code position that uses it: 0.20. Data is not laid out in code order.
- Cuts where no local call or data span crosses: 455, giving 456 pieces; 376 are one
  function, 48 have ten or more, the largest 237. Not a partition into 161 files.

### Exceptions in the game band

- By byte pattern (`push -1; push handler; mov eax, fs:[0]`):
  9 frame setups below RVA 0x134410 against 80 in the library bands, among about 2,570
  functions. The pattern is one prologue shape only, so 9 is a lower bound.

### The time lock

`NiSystem.obj` in the evaluation `NiSystem.lib` has a static initialiser, `dummy = NiInitTimeLock()`; the function is in
`timelock.obj`, with `NiSystemTimelock.obj` (`ReadNDLDevLock`, which reads an `ndldevlock` environment variable,
`NormalizeExpireTime`, `DialogBoxExit`) behind it. The result is stored and never read. `src/platform/EvalTimelock.cpp`
defines `int NiInitTimeLock()` in the matching build; the linker then takes neither library object (the map file has
`?NiInitTimeLock@@YAHXZ` from `EvalTimelock.obj` and no `sucExpired` or `DialogBoxExit`). `Pirates!.exe` (the placeholder)
runs and exits 0.

### Gamebryo for the modern build: 1.2.2, ported

What is on hand: the 1.1.2 evaluation SDK (binary, x86 VC7.1) and the 1.2.2 build 6 source (dated 2006-06-19; the
archive.org uploader took it from a studio's repository, without the installer). Also fetched to measure against:
the 3.2.0.661 source-only archive (archive.org `gamebryo`, 64 MB, flattened into one directory).

- **1.2.2 is complete for the game's libraries.** The nine VC7.1 projects (NiSystem, NiMain, NiAnimation, NiCollision,
  NiParticle, NiDX9Renderer, NSBShaderLib, NiBinaryShaderLib, NiD3DXEffectShaderLib) list 1,263 files; none is missing.
- **It reads the game's data.** NIF / KF versions in `unpacked/`: 10.1.0.0 x 9,652, 10.0.1.0 x 200, 4.2.2.0 x 5,
  4.2.1.0 x 2; 1.2.2's minimum is 3.3.0.11 and it has `NiOldAnimationConverter`. The 1,180 `.kfm` are "KFM File
  Version 1.0", which `NiKFMTool` loads as an old version. 3.2's minimum NIF version is 10.1.0.114: it rejects them.
- **The engine API the game uses** (direct calls from the game band to matched library functions): 212 functions,
  1,444 sites; 129 are `Class::Method` of 40 `Ni` classes. Not in 1.2.2: `NiKFMTool::GetEventCodes`,
  `GetNumTransTextKeyPairs`, `GetTransDuration`, `GetTransTextKeyPair`, `GetTransType`, `StreamFile` (1.2.2 has
  `GetTransition` returning a `Transition`, and `LoadFile`), `NiControllerManager::SetGlobalTransform`,
  `NiTimeController::FindHighestPriority`, `NiShaderFactory::SetShaderProgramFileDirectory` (1.2.2:
  `AddProgramDirectory`). About 15 call sites. In 3.2, by the same search: up to 46 functions and about 275 sites,
  4 classes with no file (`NiScreenPolygon`, `NiBltSource`, `NiRendererExtraData`, `NiDX8Renderer`), 144 of 650
  1.1.2 headers gone against 7 in 1.2.2. The search is by identifier in the class's files, so it is an upper bound.
- **The port** (`tools/gamebryo/port.py`; the patch `third_party/gamebryo-1.2.2/port.patch`, 15 files):
  - inline x87 assembly, kept for x86 and given a C++ path otherwise: `FastFloatToInt` (`_mm_cvtss_si32`, which
    rounds to nearest as `fistp` does), `NiSinCos`, the two Pentium transform routines and the CPUID code in
    `NiProcessor.cpp` (x64 reports `NI_PENTIUM_III` and keeps the C++ transforms), one weighted add in
    `NiSkinInstance_Win32.cpp`;
  - pointer arithmetic done in `unsigned int` (`NiSkinInstance_Win32.cpp`, `NiPoint3_Win32.cpp`, `NiObjectGroup.inl`,
    `NiAnimationKey.inl`), pointer hashing (`NiTMapBase.inl`, `NiTextureAccumulator.inl`), and two pointers passed
    through an `unsigned int[4]` (`NiAVObject.cpp` -> `NiCollisionData::Initialize`);
  - six pointers to member functions without `&Class::` (`NiD3DDefaultShader.cpp`), a use of a macro that no longer
    exists (`NiDX9LightManager.cpp`), `return false` from `DynamicCast` (`NiRTTI.h`), string literals returned as
    `char*` (`NiDX9Renderer.inl`).
  - `check` compiles everything with C4311 / C4312 / C4302 as errors: 0 sites, x64. **That finds explicit casts
    only.** A pointer stored through a 32-bit field without a cast is not found by it.
- **A measuring mistake on the way:** the first probe ran with `/W0`, which silences the truncation warnings even with
  `/we`, and passed relative paths that cl could not open; it reported 0 errors twice when nothing had been checked.
  The check now fails when cl fails without a parsed error.
- Compiled against d3dx9_43's headers (NuGet `Microsoft.DXSDK.D3DX` 9.29.952.8, sha1 `b4a86540...`), since that is
  the D3DX the modern build links; the Summer 2004 static D3DX has no x64 build.
- Game code in the modern build is `/permissive`: under `/permissive-` the engine's container templates fail on
  unqualified members, static members and types of dependent bases (20 errors at first, more behind them in the
  allocators); `/Zc:twoPhase-` does not cover it. `/Zc:strictStrings /Zc:rvalueCast /Zc:ternary` are put back.
- Result: `pirates64.exe` and `pirates32.exe` link against the nine libraries, d3dx9 and Miles 9.3 and run the
  placeholder (NiInit, a node, `Update`, a D3DX call, NiShutdown), exit 0. Nothing has drawn or loaded a file.

### Second pilot: `GetShipName` (gog 0x13080), `tests/pilot/shipname.cpp`

IDA: `void __usercall(signed int shipIndex@<eax>)`; it calls `string_set`, itself `__usercall` (`eax`, `ebx`), three
times. Written with two small static helpers and ordinary signatures. cl 13.10 `/O2` without `/GL` gives 95 instructions
against the original's 91, similarity 0.699: the same three inlined copies of the tail, the same registers for the
arithmetic, and every difference is at the calls (`push` / `add esp, 8` against `mov eax` / `mov ebx`) or the store
order after them. Verdict `match`.

Changes to the gate that this forced:
- constants on instructions that adjust `esp` are not compared (the clean-up after a `__cdecl` call is the convention);
- file-static helpers are not listed as unclaimed;
- globals are compared with their fixed offset (`g_ships+2e`), ours from the relocation's addend and the original's from
  the address inside the named data item. Writing `targetShip` where the original writes `nameIndex` then shows as
  `-g_ships+2e +g_ships+8` and the verdict is `open`. Before this the wrong field passed as `match`.
- `tools/types/mkheader.py` no longer emits IDA's stand-ins for Windows macro groups (`MACRO_NULL { NULL }`,
  `GENERIC_READ`): `NULL = 0` inside an enum does not survive `<stdlib.h>`. 187 types now.

What `match` does not prove: the order of operations between calls, and anything the constants, callees and field
offsets do not distinguish (a comparison the wrong way round, say). Similarity is the only signal for those.

### Bink and Miles in the modern build

**Bink.** The game imports ten functions from `binkw32.dll`: `BinkOpen`, `BinkClose`, `BinkDoFrame`, `BinkNextFrame`,
`BinkWait`, `BinkCopyToBuffer`, `BinkGetError`, `BinkSetVolume`, `BinkSetSoundSystem`, `BinkOpenDirectSound`. All ten
are in the med2 project's newer Bink header with the same shapes, so nothing changes at the call sites. Copied to
`artifacts/extracted/bink-med2` from `D:\vault\med2_upgrade_n\external\bink` (header, `binkw64.lib`, `binkw32.lib`),
`binkw64.dll` from its `bin\tools`, `binkw32.dll` from `D:\vault\Med2_upgrade\bin` (not checked that this DLL is the
build the x86 import library was made for). `pirates64.exe` / `pirates32.exe` link it and start. No movie has played.

**Miles.** The game imports 71 functions from `mss32.dll` (6.6a). 39 exist under the same name in 9.3's `mss.h`; 32
do not (signatures of the 39 not yet compared one by one):
- the whole 3D-provider API, 28 functions: `AIL_enumerate_3D_providers`, `AIL_open_3D_provider` / `close`,
  `AIL_open_3D_listener` / `close`, `AIL_allocate_3D_sample_handle` / `release`, `AIL_set_3D_sample_file`,
  `AIL_start_3D_sample` / `stop` / `resume` / `end`, `AIL_3D_sample_status` / `volume` / `playback_rate` / `offset` /
  `loop_count` and their setters, `AIL_set_3D_position` / `orientation` / `velocity_vector`,
  `AIL_set_3D_sample_distances` / `cone`, `AIL_register_3D_EOS_callback`. In 9.3 a 3D sound is an ordinary `HSAMPLE`
  (`AIL_set_sample_3D_position`, `_distances`, `_cone`, `_orientation`, `_velocity_vector`) and the listener belongs
  to the driver (`AIL_set_listener_3D_position(HDIGDRIVER, ...)`); the three `AIL_set_3D_*_factor` calls take the
  driver where 6.6 took the provider.
- stream volume and rate: `AIL_stream_volume_pan`, `AIL_set_stream_volume_pan`, `AIL_stream_playback_rate`,
  `AIL_set_stream_playback_rate`. In 9.3: `AIL_stream_sample_handle(stream)` and the sample calls.
- `AIL_get_DirectSound_info` (the game hands Miles' DirectSound object to Bink through it): gone. 9.3 has
  `AIL_platform_property`; the Bink header has `BinkOpenMiles` and `BinkOpenXAudio2`.
Decided (user, 2026-11-12): this is done with `#ifdef PIRATES_MODERN` at the call sites when the audio code is
transcribed, not with an adapter layer.

**The reference for the Miles work is med2's port**, `D:\vault\med2_upgrade_n\src\game\sound2_impl.inl` (same
`mss64.dll`, 9.3b), not the header diff above. What it shows that the header does not:
- one `HSAMPLE` pool for 2D and 3D: raise it before opening the driver (`AIL_set_preference(DIG_MIXER_CHANNELS, 96)`),
  the old 3D provider had its own pool; streams take handles from it too;
- **after `AIL_open_digital_driver`, call `AIL_set_speaker_configuration(dig, NULL, 0, 1.0f)`**: 9.3 leaves
  `falloff_power` at 0 and divides by its square root, so every 3D sound is silent (line 1056);
- a sample becomes 3D by being given a position (`AIL_set_sample_3D_position`); `AIL_set_sample_3D_distances(S, max,
  min, 1)` takes max first; the listener calls take the `HDIGDRIVER`; rolloff and doppler factors take the driver;
- streams: `AIL_stream_sample_handle(stream)` then sample calls;
- Bink: `BinkSoundUseMiles(dig)` in place of handing over a DirectSound object (`binkvideosprite.cpp:60`);
- gone with no replacement: `AIL_set_3D_provider_preference`, `AIL_set_filter_preference`,
  `AIL_set_digital_master_room_type` (room type is per driver and bus: `AIL_set_room_type`);
- 9.3 keeps advancing a sample at volume 0, so no minimum-volume floor is needed.

## 2026-11-12 (night): the game's engine is not exactly the SDK's 1.1.2

Found by the u015 worker (a virtual `AttachChild` call at vtable +0x70 where the SDK headers give +0x6c) and
checked against the image:

- `NiNode`'s vtable in the image (RVA 0x2C0BD8) has 33 slots. Slot 27 (+0x6c), between `UpdateWorldBound` and
  `AttachChild`, is the function at RVA 0xDB0A0, **which is in the game band**, not in any SDK library. The same
  function sits in 23 vtables (the node family). The SDK's `NiNode.h` has no virtual there. So the engine the game
  was linked with had at least one virtual added to the node classes, implemented in the game's own code.
- Fuzzy library match (`build/tmp/vtshift.py`): of 10,854 code sections of 24+ bytes in the nine libraries, 6,378 are
  in the image byte for byte, **95 only with bytes that are exactly 4 higher** (0x68 -> 0x6c, 0x6c -> 0x70, but also
  0x4c -> 0x50, 0x50 -> 0x54 and small values), 4,381 not found or different otherwise (unused code is in that
  number too, so it bounds nothing). The 4-byte shifts are not all at one offset, so "one added virtual at slot 27"
  does not explain all of them. Not resolved: whether it is several added virtuals, an added data member, or both.
- This is where part of the 2,148 unmatched functions inside the library bands comes from (LEDGER work queue).

What it means, as far as established:
- Firaxis built Gamebryo from source with their own changes. The evaluation SDK's libraries are close to that
  engine, not the same.
- Source transcribed against the stock 1.1.2 headers is self-consistent with the stock libraries, but a virtual
  call on a node past that slot compiles to an offset 4 lower than the original's. The gate does not flag it (a
  small constant).
- The function at 0xDB0A0 has to exist as a virtual of the node classes. The modern build can have it (the engine
  is built from our patched 1.2.2 source). The matching build links prebuilt libraries and cannot, so as it stands
  the matching build can serve as the per-function oracle but cannot become the complete, running game.
- To do: read 0xDB0A0 and its callers; list every engine class whose vtable in the image has more slots than the
  SDK's; decide what the matching build is for in the light of that.
