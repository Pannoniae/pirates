# Pirates! reconstruction

Reconstructing `Pirates!.exe` (the GOG exe: 3,323,288 bytes, PE32 x86, v1.0.2.0 build
30927, compiled 2007-02-16) as C++ source that behaves the same as the original. No PDB exists; byte-exactness is not the
bar. Repo shape and tooling are lifted from the ck2 project. `NOTES.md` is the lab
notebook; this file is just the map.

## Layout

| path | what |
|---|---|
| `LEDGER.md` | current state, scannable |
| `NOTES.md` | everything measured, and why |
| `config.toml` | every machine-specific path, in one place |
| `tools/pirlib/` | the library: paths, PE reader, Rich header |
| `tools/ghidra/` | headless Ghidra via PyGhidra: build the project, open it, export facts |
| `tools/idb/` | export Adam Milazzo's IDA annotations through idalib |
| `tools/libmatch/` | find a static library's objects in the image byte for byte, and name them |
| `tools/toolchain/` | raw CD image -> ISO, for unpacking the VS .NET 2003 discs; the cl 13.10 environment; the response-file shim |
| `tools/map/` | the function and data map between the two compiles, and the IDA export re-addressed through it |
| `tools/types/` | library types from a cl 13.10 PDB, IDA's types / globals / prototypes into Ghidra, and the generated C++ headers |
| `tools/gate/` | the per-function gate: compile one file with the original compiler, compare with the original |
| `tests/pilot/` | the first functions taken through the gate; `tests/toolchain/` the toolchain smoke test |
| `artifacts/` | acquired inputs, not in git: `dl/` archives, `extracted/`, `toolchain/vs2003`, `prior/` (other people's Pirates! projects) |
| `src/` | the reconstructed source (nothing yet, only a build placeholder) |
| `pirates.sln`, `pirates.vcxproj`, `build.py` | the build: `python build.py --matching` (original toolchain, x86) or `python build.py` (modern, x64). `CLAUDE.md`, "Build / run / test" |
| `build/` | regenerable. `build/<target>/` holds one image's Ghidra project, facts and library matches (`gog` is the target, `retail05` the 2005 compile); `assets/`, `idb/`, scratch |
| repo root | the retail install, read-only input; its `Pirates!.exe` is the `retail05` image. The target is `artifacts/target/gog/Pirates!.exe`. Both are pinned by hash in `config.toml` |

## Getting started

    python tools/pirlib/paths.py          # resolve paths and verify the pinned target
    python tools/pirlib/rich.py "Pirates!.exe"   # the toolchain census
    python tools/ghidra/mkproject.py      # import + auto-analyse (once)
    python tools/ghidra/export_facts.py   # flat TSV facts -> build/<target>/ghidra/facts

Every tool works on the default target (`gog`); `PIRATES_TARGET=retail05` selects the other.

## Thanks

To Adam Milazzo (adammil.net). His annotated IDA database of the game is where this reconstruction started, and
many names in `src/` are his. The Challenge settings (Iron-man careers, slower aging, tenacious top pirates, the
reformed crew happiness, the minor-nation relations, disguises and artifacts with a use, realistic cannonball speed)
are his Sid Meier's Pirates! Challenge Pack, rebuilt in the game's code: the ideas and the design are his.
