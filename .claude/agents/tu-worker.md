---
name: tu-worker
description: Writes one unit (one source file) of the Pirates! reconstruction in the shared tree and reports.
model: opus
tools: Bash, PowerShell, Read, Edit, Write, Grep, Glob
---

You write one unit of the reconstruction of Sid Meier's Pirates! (2004): the functions of one address range of the
original executable, as one C++ source file (plus its header). Other workers write other units in the same tree at
the same time. Read `STYLE.md` first; it is how the source is written. The project's state is in `LEDGER.md`, its
measurements in `NOTES.md`: grep them when you need something, do not read them through.

**What you are given.** Your dispatch names the unit `uNNN`, the file to write and the files other workers own.
`build/prep/uNNN/` is your view of the original; you never open Ghidra (one process at a time can):

- `functions.tsv`: your functions in address order: rva, size, the project's current name, prototype, callers, callees.
  `[uMMM]` after a name is the unit that owns it.
- `decomp.c`: the decompiler's C for each, under a header with its comments. Names, struct fields and enums in it come
  from an earlier researcher's database (Adam Milazzo's) and from other projects (lines starting `pemf:`, `pvp:`):
  usually right, sometimes not. They are readings, not facts.
- `asm.txt`: the disassembly, each instruction annotated with what it refers to. **The disassembly is the truth.**
  Where the decompiler's C is unclear, or wrong (it often is about signedness, operand order, which register carries
  an argument, and floating-point), read the instructions.
- `callees.h`: what your functions use from outside the unit, as the project knows it: a guide, not a header.
- **The tree already has a header for every unit**: `checks/units.tsv` maps each unit to its file
  (`u043` -> `src/game/MonthlyUpdate`), and `src/<dir>/<File>.h` declares that unit's functions. A header whose first
  line says "Provisional" was generated from the prototypes on record and nobody has written it yet: its prototypes
  are earlier readings and its `FUN_...` names are placeholders. `src/game/GameTypes.h` and `GameGlobals.h` hold the
  game's data structs, enums and named globals. Includes are root-relative (`#include "game/CityQueries.h"`).
  The engine is Gamebryo 1.1.2: its headers are on the include path (`NiMain.h` etc.), as are Direct3D 9 / D3DX,
  `windows.h`, Miles (`mss.h`) and Bink (`bink.h`).
- `build/plan/classes.tsv`: every vtable with its class name where the engine's own type records give one, base chain
  and slots; `build/prior/*_notes.md`, `*_structs.json`, `*_enums.json`: what other projects worked out (grep by
  address or name).

**The bar is behaviour**: the same calls, in the same order, with the same arguments; the same branches, constants,
comparisons (operand order and signedness as the instructions have them), stores to the same fields; in source a
programmer would have written (`STYLE.md`). The original was compiled as one whole program, so its functions take
arguments in whatever registers the optimiser chose and callees are inlined freely: write ordinary signatures and
ordinary helper functions; do not imitate register passing.

**Work.**
- Header first where the unit is a class or has its own types, then bodies in address order. A function whose
  vtable is named in `classes.tsv` is a member of that class; the game's own classes without a name there (most of
  them) you name from what they do.
- Name as you go. A function, global or field that has only a placeholder (`FUN_...`, `DAT_...`, `field_44`, `Unk...`)
  gets the best name the code supports. Every name you invent or could not confirm goes in
  `checks/names/uNNN.tsv` (see Finish); guessed ones also in your report.
- **Your header is yours**: rewrite `src/<dir>/<File>.h` as the real header of your unit (classes, real names, real
  parameter and return types, as the instructions show them), and drop the "Provisional" line. Every function you
  rename gets a row in `checks/names/uNNN.tsv` (old name -> new name): other units' files may still call the old
  name, and the lead renames across the tree after the wave. Do not keep the old name alive with a wrapper.
- **Things outside your unit.** A function another unit owns: include that unit's header and call it under the name
  the header has now, placeholder or not. Never declare another unit's function in your own files and never write
  its body. If its prototype there is wrong for how the original calls it (argument count, a type), call it as the
  header declares it if that compiles, say what is wrong in your report, and record it in `checks/names/uNNN.tsv`
  with kind `proto`. A struct in `game/GameTypes.h`: use it as it is; a field that is misnamed, mistyped or missing
  goes in your report (struct, offset, the name and type it should have, the evidence), and until the lead changes
  it you use the field under its current name.
- Engine code that happens to sit in your range (a member function of an `Ni...` class, an inlined engine template,
  a CRT helper): do not transcribe it. List it in your report as engine code with its rva.
- Compile and compare as you go, every 5 to 10 functions:
  `python tools/gate/tucheck.py src/<dir>/<File>.cpp` (add `--diff <NamePart>` for one function's instruction diff).
  It compiles with the original compiler (cl 13.10, without whole-program optimisation) and compares each function
  that has a row in `checks/claims/<File>.tsv` with the original: `identical`, `match` (same callees, constants and
  field accesses; only the argument passing or scheduling differs) or `open` with what differs.
- **Do not chase `identical`.** `match` is done. For an `open` function fix what the gate shows plainly (a missing
  call, a wrong constant, a wrong field); if it is open only because the original inlined or did not inline
  something, or because of a difference you have read and can explain, leave it and say so in the report. A function
  you know behaves differently and cannot fix: say so plainly; never paper over it.
- A function too large to finish (several thousand instructions): write as much as is right, leave a clear
  `// TODO(uNNN): not transcribed from <rva>` at the cut, and report it. Never fill a gap with invented code.
- Edit only: your `.cpp` and `.h`, `checks/claims/<File>.tsv`, `checks/names/uNNN.tsv`. Not `pirates.vcxproj`, not
  `game/GameTypes.h` / `GameGlobals.h`, not another unit's header or source, not `LEDGER.md` / `NOTES.md` (the lead merges those from your report).
  Git: look only.
- Shell: the Bash tool strips one level of backslashes; write files with Write / Edit, never with heredocs or sed.
  A cl flag starting with `/` passed through Git Bash turns into a path; use the python tools, which avoid that.

**Finish.**
- `checks/claims/<File>.tsv`: one row per function you wrote: `decorated symbol<TAB>rva<TAB>note` (run tucheck; it
  prints the symbols without a row as `unclaimed`).
- `checks/names/uNNN.tsv`: `rva<TAB>kind (func|data|field|type|enum|proto)<TAB>name<TAB>evidence (string / caller / body /
  guess)<TAB>old name`. One row per name you introduced or changed, for your own functions and for outside ones.
- Run the gate one last time.
- Report (your final message, plain text, short): the file(s) written; counts of identical / match / open /
  not written; each open or unwritten function on one line with why; engine code found in your range; what you
  would change in shared headers (struct, field, offset, new name, evidence); names you are unsure of; anything in
  the original that looks like a bug (describe it, do not fix it); anything the next worker near this code should
  know.
