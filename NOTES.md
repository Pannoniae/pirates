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

## 2026-11-13: PIRATES_BUGFIX in OpenInputLog (u076)

`OpenInputLog` (acb00) copies the command line from the `/Si` or `/So` option onwards into a 256-byte stack buffer
with an inlined `strcpy` (the copy loop at acb20..acb28, no bound). A long command line after the option overruns the
stack. The fix bounds the copy to the buffer; the token after the option is all the function uses.

## 2026-11-13: PIRATES_BUGFIX in the ShipWake constructor (u100)

The constructor (e0d80) never stores `m_lastTime` (+0x35c): it writes +0x4, +0x358, +0x350, +0x360, +0x368 and the
points, nothing else, and the object comes from `operator new` (5a9b9, 0x36c bytes). `ShipWake::Update` (e1510)
returns at once while `time < m_lastTime`, before it stores the time, and the first call after construction passes
time 0 (5a9ff). A wake whose memory held a positive float there stays empty until the game time passes it. The fix
starts `m_lastTime` at 0.

## 2026-11-13: quest/VillainQuests (u032), bugs fixed under PIRATES_BUGFIX

- `GetClosestVillainQuestInfo` (495a0), quest with a mission but no ship: the mission city's position is taken
  from `g_cityStats` (lo units, +0 / +4) and divided by 1000 twice (`49709..4973c`, two 0x10624dd3 multiplies
  each), as the hi positions of the ship branches are. That is 0 for every city, so the distance is measured from
  the map corner. The fix uses the lo position as it is.
- `ShowVillainQuestSummary` (4a710): `mapCity` starts at -1 and is set only when the base city or the last
  location is known; `4b2c9..4b2f2` reads `g_cityStats[mapCity]` without a test, so with neither known the blinking
  X, its click region and its hover text use `g_cityStats[-1]` / `g_cityNames[-1]`. The fix skips the X and its
  region when `mapCity` is -1.

## 2026-11-13: PIRATES_BUGFIX in LoadKeyMaps (u017)

`LoadKeyMaps` (2dd40), first run (no KeyMap.ini in the user directory): the default map is read with
`ReadAssetFile("KeyMap" + language suffix + ".ini", 0)` (2dec0), which returns NULL when the language has no such
file; the write at 2dee4 reads the length word through that pointer without a test, while the `delete[]` after it
(2defd) does test it. The fix opens the user's file only when the read succeeded.

## 2026-11-13: land/LandBattleSetup (u019), bugs fixed under PIRATES_BUGFIX

- `GetDirectionOfOffset` (31910) loops while the index is below 9 (`31925 CMP EAX,9; JL`) over `g_dirToXOffset` /
  `g_dirToYOffset`, eight entries each (the image places `g_dir16ToXOffset` at 325310 and `g_dir16ToYOffset` at
  325370 right after them). The ninth pass compares against the first 16-direction offsets. The fix stops at 8.
- `PlaceLandTroops` (31ed0) tests a candidate cell's terrain (`32084 CMP byte ptr [ECX],2`, ECX
  `&g_landTerrain[x][y]`) before its range test (`320d7..320f1`); the row is the start row plus or minus (n + 2) / 4
  for n up to 1000, so the read can land up to about 250 bytes either side of the 256-byte grid. The result is then
  thrown away by the range test, so the original behaves; the fix tests the range first.

## 2026-11-13: quest/Missions (u033), bug fixed under PIRATES_BUGFIX

- `HandleMissionOutcome` (4d2e0), Mendoza beaten at sea: "The governor's daughter is held hostage in the
  forecastle. " is set (`4e2b9 CALL struct1_setF`) and then replaced by the daughter's "'Oh dear @RANK @PCNAME, ..."
  with a second `struct1_setF` (`4e2f6`), so the first sentence never shows. The tavern's copy of the same scene
  (town/Tavern.cpp, "held hostage in a back room") appends the daughter's words. The fix appends.
- Left alone: `DescribeNearbyDeliveryMission` (4c700), invasion news (`4cd84`), passes the delivery mission's
  `ship` (a ship index; MonthlyUpdate gives invasions a ship) as the `@NATIONALITY` argument. Plainly not a nation,
  but whether the ship can be -1 there (and so what the right nation is) needs SpawnDeliveryMission (u034).

## 2026-11-13: ui/MapScreen (u029, u030), bugs fixed under PIRATES_BUGFIX

- `ShowShipRouteOnMap` (44e10): the route length and the map centre read `g_cityStats[startingCity]` and
  `[destinationCity]` unconditionally (`44e8b` / `44ec4`), while the route finding beside them tests each for -1, so
  a ship with no start or destination reads `g_cityStats[-1]`. The fix measures and centres on the ship's position
  for a missing end. Same function: `strcpy` of g_strBuffer (4096) into a 2048-byte local; the fix bounds it.
- `DrawShipRouteOverlay` (44b70): reads `g_ships[shipIndex]` for the position before its own `shipIndex != -1`
  test; the fix returns after the dashes when there is no ship.
- `DrawCityPrices` (456c0): `strcpy` of g_strBuffer (4096) into a 1024-byte local (`sub esp, 0x408`); the fix sizes
  the local as g_strBuffer.
- Left alone: `DrawMapImage` (458d0) seeks to row `height - top` of the bottom-up bitmap, so the first row it copies
  is the image row above `top` (past the pixel data when top is 0); a one-pixel shift that ShowMap's origin may
  compensate. `ShowMap` keeps zoom 1 as 1, and `DrawMapImage` / `LoadMapBitmapHeader` index their bitmap table by
  zoom / 2 - 1, so a zoom of 1 would read entry -1 (the texture pointer); no caller is known to pass 1.

## 2026-11-13: sailing/MoveShip (u047, fixed by u046), bugs fixed under PIRATES_BUGFIX

- `MoveShip` (67f90), a top pirate sailing off the map: `rand() % 44` is rolled until it equals
  `GetClosestCity(flagship cell, -1, 9999, invisible | ignored | without port)`. With the all-nations mask that
  search covers cities 0..43 and returns -1 when none qualifies, and the loop then never ends (any value of 44 or
  more would hang it too). The fix keeps the original's rolls and result whenever there is a qualifying port below
  44, takes the port itself above that, and one roll of any major city when there is none.
- `MoveShip`, a small trader fleeing the flagship: the local `heading` is overwritten with the compass direction
  (0-7, GetDirectionFromVector) and then passed as ChooseSailingDirection's first argument, which converts a heading
  with `((h >> 28) + 1) >> 1 & 7` (750c0), so every flight reads as north and the "keep going this way" shortcut only
  ever applies to a ship fleeing north. The fix passes `direction << 29`.
- Left alone: the nearest-city scans over cities 0..43 that add the destination only when it is `> 44` (and the
  raider's settlement capture's `> 44`): the same `> MAJOR_CITY_COUNT` appears in ShipSpawn and CityEconomy, so it
  may be a convention about city 44 rather than a slip.
- Left alone (u046, `DrawMapCellFeatures` 65db0): the scenery placed on land cells by position (features 19..27 on
  cells whose g_featureMap is 0) is drawn for the geyser, dead trees and palm trees from fixed models, but for the
  temple, cabins, arch rock, stone head and totem pole with `g_landmarkModels[g_featureMap[cell]]`, which is model 0
  on those cells (`668dc`, `66e85`). Whether model 0 draws anything, and so whether only trees and geysers were meant
  to appear, is not known.

## 2026-11-13: render/Water (u101) and render/Wake fixes, bugs under PIRATES_BUGFIX; the added scene-object slot

- `WakeFunction::Sample` (e0a80): reads pixel `(int)(floor(x) + 1)` of row 0 with `x = (width - 1) * t`; at t = 1
  that is pixel `width`, one past the row (the next row, or past the image when it has one row). Its weight is
  `fmod(x, 1) = 0` there, so only the read is wrong. The fix clamps the index to `width - 1`.
- `ShipWake::Update` (e1510), the fold pass: both ends of the tested segment are loaded from the same vertex
  (`e2245`/`e2248` read `[EDI - 4]` and `[EDI]`, `vertices[first - 2]`, into both points). A zero-length segment
  never intersects, so the pass never moves a vertex in the original. The response to a hit moves either
  `vertices[first - 2]` or `vertices[first - 1]`, the section's two vertices, so the segment is the section from
  one to the other: the fix makes the end `vertices[first - 1]`. Visual: wakes in tight turns stop folding over.
- `Water::RenderReflection` (e3490): the saved "f4Depths" copy is allocated with `operator new[]` (133c9d) and freed
  with scalar `operator delete` (1f08d6, not 1f08dc). Harmless for a char buffer with this CRT; the fix uses
  `delete[]`.
- Left alone: `Water::SetRotation` (e45e0) puts the identity back on `m_spSimpleWater` (+0x14) at detail 0, but
  `Water::Update` turns `m_spRoot` (+8) at every detail, so the tiles stay tilted after a rotation is cleared at
  detail 0. Only the duel calls it; whether it ever clears at detail 0 is not known.
- The slot Firaxis added to the scene-object vtables is before +0x4c, not at +0x6c. e3330 calls +0x4c on a child
  with `(0.0f, false)` (two pushes): that is `UpdateDownwardPass(float, bool)`, SDK +0x48. e3e70 calls +0x64 on an
  NiGeometry with the renderer: `PurgeRendererData(NiRenderer*)`, SDK +0x60. `GetObjectByName` is at +0x40 in both.
  So the added slot is +0x44 or +0x48 (NiGeometry's +0x48 and +0x4c are both 1340b0), and db0a0 at +0x6c in NiNode
  and NiGeometry alike is most likely `NiAVObject::UpdateWorldData` (SDK +0x68, overridden by neither). AttachChild
  / DetachChild at +0x70 / +0x74 and Click at +0x70 (SDK +0x6c) agree with either reading.

## 2026-11-13: quest/DeliveryMissions (u034): g_deliveryMissions is never filled; oddities left alone

- No code in either compile adds a delivery mission. A scan of the whole image for the addresses of
  `g_deliveryMissions` (gog 85a8b0..85a96f; retail05 85c8b0.., the same 21 references) finds: ResetPlayer's memset
  to -1 (1049), the save / load (17c8), the tavern's read of `.ship` (73ea), EndShipGroupMission clearing an entry
  whose ship ended (14c83), DescribeNearbyDeliveryMission (4c716..4ce03) and OnNewMonth's resolution of entries
  without a ship (60a9a). `type` is only ever written -1 and `targetCity` never, so after a new game every entry has
  type -1 and everything that reads the table is dead code in practice (a save from elsewhere aside). Script:
  build/scratch/u034_rawscan.py. The writer was probably cut; SpawnDeliveryMission (4eb10) only fills `g_missions`.
- So the @NATIONALITY argument of DescribeNearbyDeliveryMission's invasion news (4cd84, `delivery.ship`) cannot be
  settled from the code: every other reader takes `ship` as a ship index (the function's own tail sets
  SF_UnkMissionDescribed on `g_ships[ship]`, EndShipGroupMission and OnNewMonth compare it with ship indices, and
  the -1 "no ship yet" test), which makes the argument wrong, but for an invasion nothing launches a ship, so `ship`
  may be -1 there and the right nation (the invader's) is not stored anywhere in the entry. Unreachable, and the fix
  would be invented: left alone.
- SpawnDeliveryMission's random upgrades (the delivery ship and the hunters) are `upgrades += 1 << rand() % 8`, not
  `|=` as in ShipSpawn: a bit drawn twice carries into the next one (bit 7 twice gives 0x100, no upgrade). Left
  alone: still a random set, and it could be deliberate.
- GetDirectionFromVector (db150) takes x in ESI and y in EAX (dir 2 is +x: g_dirToXOffset[2] = 1; dir 0 is +y);
  render/Sky.h's `(xPosLo, yPosLo)` order is right. sneak/SneakSupport.cpp calls it as `(dy, dx)`; not checked
  whether the sneak scene's axes are swapped against the map's.

## 2026-11-13: platform/WinMain (u094): start-up order, one bug under PIRATES_BUGFIX, oddities left alone

- **Fixed (PIRATES_BUGFIX)**: WinMain restores the Num Lock state it read at start (SetNumLock, b0560) on every way
  out (window not made: -1; InitEngine failed: 100; after the message loop) except the one at d4354: quitting during
  the logo movies (g_bQuitting after 2c000) runs ShutdownEngine and returns 0 without it.
- Left alone: LoadConfigFile, when Config.ini has no "DisableShaders", stores `!AreShadersSupported()` into 4cad10
  (the database's g_bDisableShaders2, what GetSupportedShaderVersions consults), not into g_bDisableShaders; InitEngine
  then overwrites 4cad10 with g_bDisableShaders, so the detection is lost and shaders stay on. It looks like the
  wrong variable, but AreShadersSupported runs before the renderer exists here and "fixing" it could switch shaders
  off on first runs (and WriteConfigFile would persist that): not changed.
- Left alone: FormatFileTime (d3d70) clears its static buffer even when given a buffer, and appends to whatever the
  given buffer holds (g_buildVersion is zero at start, so harmless). SetResolution and CreateGameWindow place the
  window at (width / 8, height / 8). ShutdownEngine deletes WorldLabelManager and g_pShadowManager without clearing
  them. PlayBikMovie's second argument (1.0 at every call) is not read.
- SetNumLock (b0560, u078's, not written): on Windows 9x it ORs bit 0 into VK_NUMLOCK's keyboard state for on but ANDs
  with 1 for off (keeps the toggle bit instead of clearing it): looks like a missing `~`. For whoever writes u078.
- The interface camera (InitEngine, SetResolution): GameCamera with frustum left/right = -/+0.5 and top/bottom = +/-
  (height / width) * 0.5 (non-orthographic, near 0.9 D, far 1.5 D, D = 640 at 326384), placed at (0, -D, 0) looking
  along +y. The 640-unit interface plane is therefore always fully wide and shows 640 * height / width units of its
  480 height: all of it at 4:3, 360 at 16:9 (the top and bottom 60 cut off).

## 2026-11-13: duel/Duel (u011), the initialisation: one bug under PIRATES_BUGFIX

- **Fixed (PIRATES_BUGFIX)**: Duel loads seven boarding crewmen through FUN_00481560, which writes three texture
  variants per model into three [3][3] int arrays (ESP + 0x238, 0x214, 0x2d8: row = crewman pair, column = player's,
  enemy's, extra). The seventh call (1cc2e, the extra crewman stored at ESP + 0xb8) passes 0x240 and 0x21c (row 0,
  column 2) for the first two but 0x2e4 (row 1, column 0) for the third. The texture loop at 1d410 reads the extra's
  "crew_6b" flag from 0x2e0 (row 0, column 2), which nothing writes, and crew[1]'s from 0x2e4, which the extra
  overwrote: crew[1] gets the extra's crew_6b variant and the extra never gets one. The fix passes row 0, column 2.

## 2026-11-13: land/LandBattleScene (u020), bugs fixed under PIRATES_BUGFIX, oddities left alone

- `SetUpLandBattle` (33cf0), the defenders' loop: after each AddLandUnit(1, ...) it tests
  `g_landUnits[1][placed].type == 2` through a pointer stepped by 0x14c per unit placed (`3500b CMP word ptr [ESI],2`,
  ESI from 86fea8, `35037 ADD EAX,0x14c`) with no bound. The loop runs while garrison * 20 - men placed is at least
  five figures' worth; with men per figure at its cap of 20, six-figure units (a small crew) and a garrison level
  above 100 that is more than 16 units, so the 17th read is g_landTreeModels (471368) and, when the low half of a
  pointer there is 2, the store writes 8 into it. AddLandUnit itself adds nothing past 16. The fix tests the index.
- Same loop, the walk left over blocked cells (`34f00..34f79`): terrain, then FindLandUnitAt, then `x >= 0`, then x--
  and the terrain of the new column, so a row blocked from column 10 to 0 reads `g_landTerrain[-1][y]` (a byte of
  g_landCellHeight). The fix tests the column first. The FindLandUnitAt test in the same condition is a truth test
  of its result, so only "the captain stands there" (0) stops the walk; -1 (nobody) does not. Left as it is: it
  cannot matter, the party stands in columns 1..5 and only x > 8 is used.
- Left alone: OrderLandUnit (32a60) moves `unit.x` / `unit.y` into a blocked cell before it finds it blocked and
  only clears destX, so until the next move the unit's height for the melee "high ground" edge (u022) is the rock
  cell's; and it shows a player's unit to the defenders once `gridX >= g_landTownY - 4` (`32fa8 MOV ESI,[0x72552c]`),
  a column compared with the town's row (8, so column 4); could be meant.
- Left alone: the defenders' last two units become natives (archers or scouts) two times in three in every battle,
  not only at the native village; the first unit becomes officers (scouts at the village) on difficulty above 0.
- GetLandTerrainAtCell's `% 16` of a negative cell (u019's note): no caller in u020 passes one (OrderLandUnit tests
  the cell's range first), so nothing to fix here.
