# Lane: duel (handoff)

The sword duel: `Duel` and the functions around it, `src/duel/`.

## 2026-11-12: u012 (duel/DuelSupport), wave 3

**State: no functions. u012 is not a unit, and neither is u013.** 0 identical / 0 match / 0 inlined / 0 open /
0 not written; no `.cpp`, no claims, nothing added to `pirates.vcxproj`.

### What the range is

The seven "functions" of u012 (1c450, 20a60, 20d70, 213c0, 21420, 214d0, 21550) and u013's single 14 KB
"function" (21660) are all inside `Duel`. Duel is one function, 1b1d0..24c4c, followed by its jump and index
tables up to 24f10 (u014 starts there): IDA has it so (`build/idb/functions.tsv`: 1b1d0..24c4c, next sub_424F10),
fnmap pairs it exactly at the same rva in both images with 40428 bytes, and a linear disassembly of 1b1d0..24c4c
has one `ret` (at the end) and no int3. Every one of the eight starts is the middle of an instruction whose
displacement holds a 0xCC byte, e.g. 20a5c `mov [ebp+0x72ccdc], 0x18` (bytes `c7 85 dc cc 72 00 ...`): the
fighter globals are at 0x72ccXX.

Why the planner made them: Ghidra's body for Duel is 22 ranges with gaps (switch cases it did not follow,
`build/gog/ghidra/facts/functions.tsv` rows for 1b1d0). `tools/map/fnmap.py` treats an aligned address after a
0xCC byte, in bytes no known body covers, as a function start; the gaps are not covered, so the 0xCC inside
`0x72ccXX` displacements made starts. fnmap prunes such starts inside paired functions in its rounds, but
`tools/plan/units.py` uses `Image(...).build()` directly and never gets the pruning. The comment in fnmap
("which split the 33 KB function when tried") is this function.

**For the lead:**

1. Duel is u011 + u012 + u013: 1a280..24f10 is `duel/Duel` (u011's three helpers and Duel). `DuelSupport.h` and
   `DuelScene.h` are placeholders of non-units with nothing declared in them; nothing includes them. Delete them
   and drop u012 / u013 from `checks/units.tsv` (I left that to you: it is the plan's file).
2. **The prep for Duel is missing about 5.7 KB of its code.** u011's `asm.txt` has the decompiler's body and an
   extra block covering only 1c014..1c44b. Not in any prep file: 1c44c..1c8d4, 1d075..1d10b, 1f72a..1f7f2,
   1f9f1..1fa26, 1fa55..1fa92, 1fd38..1fd52, 2083c..209a6, 20a09..217f9 (3.5 KB: the 30-case switch at 209f2,
   table at 24d48 / index bytes at 24d54), 21812..21820, 21a22..21a32, 21b16..21b46, 21bb6..21c2e, 21dc6..21dda,
   21df4..21e35. 24c4c..24f10 is the tables (dwords like 0x0041c014). Before the Duel worker starts, Ghidra should
   be told the switch tables (or the body set to 1b1d0..24c4c) and the prep re-run, or the worker gets those ranges
   some other way. A plain capstone listing is what I used (`build/scratch_u012/u012dis.py lo hi`, gog rvas; it
   has no annotations).
3. Duel is a 40 KB function with a 0x484-byte frame: more than one worker's unit. It splits naturally only by
   the switch cases; say how you want it cut.

### The duel's shared types (in `src/duel/Duel.h`)

Written from Duel's initialisation (1e65f..1e791) and the references in 18dd0..24c4c; names rows in
`checks/names/u012.tsv`, the unread ones in `checks/provisional_names.tsv`.

- `DuelFighter`, 0x4C bytes, `g_duelFighters[2]` (32ccd8; fighter 1 at 32cd24). Fighter 0 is the player
  (crew / level from the player's arguments), fighter 1 the opponent.
  `+00 move, +04 anim, +08 animTime, +0C x, +10 y, +14 unk14, +18 deckPos, +1C unk1C, +20 queuedMove,
  +24 queuedMove2, +28 animLength, +2C unk2C, +30 unk30, +34 unk34, +38 unk38, +3C level, +40 crew, +44 flags,
  +48 allowedMoves`.
  - Start: both records zeroed; queuedMove, queuedMove2, unk34 = -1; level and crew from the arguments at
    [esp+4a0]/[esp+49c] (fighter 0) and [esp+4a8]/[esp+4a4] (fighter 1); allowedMoves = g_duelMoveMask or
    0x0fffffff; x = 30 / -70, y = 0; flags |= 0x20 on both at duel location 2 or 5; a nonzero byte at 0x869b21
    (player record) shifts fighter 0's deckPos and both x.
  - level is clamped to >= 0 every frame and used as clamp(12 - level, 3, 13).
  - x, y are ints, the first two coordinates of the NiPoint3 handed to the positional sound call (488a80).
  - allowedMoves is tested as `1 << move` for moves 0..9.
  - flags bits seen: 0x1, 0x10, 0x20, 0x1000. No enum yet: name them when the code that sets them is read.
  - **Idiom**: the code indexes fighters with ebp = 0 or 0x4C, and reaches the *other* fighter as
    `0x72cd68 - ebp` (fighter 1's flags minus the index): that is `g_duelFighters[1 - i].flags`, not a pointer
    trick.
- `g_duelWeapons[2]` (32ccb8): read as `[fighter*4 + 0x72ccb8]`; the opponent's is set by u011's 1a300 (villain
  setup) and pvp says rand()%3 otherwise; values 0..2, which weapon is which not established.
- `g_duelMoveMask` (4ca918): only the developer duel-test menu (19370, in u010) writes it.
- `g_duelTwoPlayers` (4ca91c, bool): pvp's debug two-player flag.

Not declared yet, for the Duel worker: 32ccc0..32ccd4 (six ints of duel state: 32ccc4 set to 1 / 0x82 / 0x87 by
1a300 and 19578, 32ccd0 set to -3 / -16 / -2, 32ccd4 set to 250 at 1c155 and subtracted from a fighter's x when its flag 0x20 is set, at 21d23),
32cd70 / 32cd74 right after the fighters, the time step 3268ec (stores 2 * dt, dt = ms * 2 / 5 clamped 5..20 at
1e943..1e979), 4ca91d (byte, set by 1a300). `g_duelLocation` (32cb4c) is already in GameGlobals.h.

### Other

- Header changes outside my own: only `src/duel/Duel.h` (u011's provisional header; free this wave). Its
  prototypes are untouched and still provisional. `buildcheck duel/Duel.h`: the one includer,
  `game/GameState.cpp`, fails on `core/TextFormat.h` (the consolidation in flight), nothing from Duel.h; Duel.h
  alone compiles clean.
- Forwarders: none. Engine / library code: none in the range. Bugs: none.
- **Duel-side code in the dance unit** (u010, being written now, not touched): 19370 is the developer duel-test
  menu (calls Duel, writes g_duelMoveMask); 199e0..1a1e0 are called by Duel and touch the fighter globals (the loop
  at 199f0..19a0f runs up to `g_duelWeapons`). Whoever writes them should use the types above; if they defined their
  own, merge into `DuelFighter`.
- Names I am unsure of: everything from pvp's log labels (move, anim, animTime, animLength, queuedMove*) and
  `level` (IDA calls it speed).

**Lead, 2026-11-13, on 1-3:**

1. Done. u012 / u013 are gone from `checks/units.tsv`, the two placeholder headers are deleted, and `fnmap.Image`
   no longer makes padding-derived starts unless the mapper asks (`pad=True`), so the planner cannot do this again.
   `build/plan/functions.tsv` still has the old rows until the plan is regenerated: ignore them.
2. Done. `build/prep/u011/asm.txt` is regenerated: Duel's listing now has everything to 24c4c; the 1,800 lines
   after "not in the decompiler's body" are the switch cases (plain disassembly, symbol notes only). `decomp.c`
   still lacks them: Ghidra's body is unchanged.
3. One worker, one function, written in passes: the frame setup and initialisation, then the per-frame loop, then
   the 30-case switch at 209f2, with the handoff here updated after each pass so a second session can continue. Do
   not split it into several C++ functions: the original is one.

**Next in this lane:** then u011 as the whole of 1a280..24f10, starting with the
three helpers (1a280 reads both anims and fighter 0's deckPos; 1a300 picks the opponent's weapon by villain).

## 2026-11-13: u011 (duel/Duel), wave 3, session 1

**State: 1 identical / 1 match / 0 inlined / 2 open / Duel mostly not written.** `src/duel/Duel.cpp` compiles
with the gate and is in `pirates.vcxproj`; claims in `checks/claims/Duel.tsv`, names in `checks/names/u011.tsv`.

- 1a280 `GetDuelViewDeckPos`: identical.
- 1a9f0 `LoadDuelStage(nation, props, winCamera, loseCamera)`: match. The player's duel model name is built in
  g_strBuffer (armour prefix + stage .kfm); the cameras go to the two buffers (EDX win, EAX lose); props[0..2] are
  `new SceneModel`. c24e0 is `NiPointer<SceneModel>::operator=` out of line (names row added).
- 1a300 `GetDuelOpponentModel(nation, crew, level, villain, pirateCaptain, unk)`, returns `String` by value
  (hidden pointer first on the stack; nation ECX, crew EDX, pirateCaptain EAX): open only because the original
  biases its two switches with `lea eax, [ebp - 0x1e]` / `[ebp - 2]` and ours with `add` / `sub`, which the gate
  counts as constants; blocks and calls are the same. Leave it.
- 1b1d0 `Duel`: **open, written 1b1d0..1b608 only** (the claim row says so). The code stops at a
  `TODO(u011): not transcribed from 1b608 to 24c4c` and returns pOutcome. Written: WaitCursor, the water
  Reflection, saved object detail / g_strBuffer / g_backgroundColor, the tavern background, the screen push,
  location / nation / weapons, the sky dome by time of day, the cells cleared, the opponent level (+ difficulty,
  + tavern rank bonus, - 1 with the fencing skill), g_duelIntro, SwapUnkSceneTriple, the water set-up, the
  fWaterTexScale constant, and the eight NiPointer<SceneModel> arrays (constructed with vector_constructor_iterator
  in the original).

### Duel's frame (offsets from ESP after the four register pushes; the decompiler's local_N is at 0x4a4 - N)

Stack arguments: [0x498] pOutcome, 49c playerCrew, 4a0 playerLevel, 4a4 opponentCrew, 4a8 opponentLevel (written
back + difficulty), 4ac nation, 4b0 villain, 4b4 pirateCaptain, 4b8 a10, 4bc options; ECX = stage.
Locals seen so far: 0x24 `fighters[3]` (0x24 the player's model from af680 with g_strBuffer, 0x28 the opponent's
from GetDuelOpponentModel's name), 0x7c [3], 0x88 [3], 0xa8 [2], 0x124 `props[3]` (LoadDuelStage), 0x184 [5],
0x1a8 `crewCounts[20]` ("Crewcount_01.nif".. in g_pUnkOverlayNode), 0x208 [3]; 0xc8 light; 0xd0 saved object
detail; 0x110 the opponent's model name (String); 0x158 time of day; 0x29c saved background colour; 0x2a8 saved
fWaterTexScale; 0x2b8 saved water height; 0x2bc 2.5f; 0x2d0 WaitCursor; 0x328 Reflection; 0x344 saved scene
triple; 0x350 saved g_strBuffer (64 bytes); 0x390 lose camera; 0x410 win camera; 0x7b water-was-hidden flag.

### Where the rest is (for the next session)

- 1b608: the sky dome's object at +0x14 (vtable 312a2c, built in 5202b0; slot 4 at 120790 sets its node's
  translation from three floats, slot 3 at 120810 not read) gets vfunc 4 (0, 0, -(float)g_duelWaterLevel) and
  vfunc 3 (0). That class needs a name and a header before the line can be written; I stopped there rather than
  guess.
- 1b64f..1b7eb: g_duelSwordModel = -1; GetDuelOpponentModel(...) into 0x110; fighters[1] = new SceneModel(node2,
  name); FUN_004a6710(g_duelLocation, nation, g_bDuelUberVillain) (EAX = g_duelIntro); LoadDuelStage(nation,
  props, win, lose); fighters[0] = FUN_004af680(g_pUnkSceneNode2 by value, g_strBuffer, 0,0,0,0, -1, 1, 0,0,0,0).
- 1b7eb..1bc72: crewCounts[0..9] = new SceneModel(g_pUnkOverlayNode, "Crewcount_01.nif" .. "_10.nif") written out.
  1bc72..1bf15: FUN_004bb500 on each (ten calls). Then two models in g_pUnkWorldRoot, the stage switch at 1c004
  (table 24c4c: stage 0..5 -> 1c014 1c058 1c086 1c14e 1c0c7 1c104), 1c155 the fighter globals (32ccd4 = 250,
  32ccc8 = 0x55, 32ccd0 = -3, 32cb3c = 0), the drifting smoke by light, the stage switch at 1c290 (table 24c64).
- 1c8d4: the boarding text ("The ships collide...", "Select your weapon...") and UnkShowMsgOrAskPlayer picking
  g_duelWeapons[0]; 1caca..1cc66 seven FUN_00481560 models; energyBar, sword-hit and dizzy effects, fire by stage
  (723908 table), duel_props.kfm twice, bucket / gaff, explosion; 1d049 the pirate captain's texture variant
  (switch at 1d05d, table 24c80, "morgan_var.dds"...); 1d173 Blackbeard's fire; 1d8f0..1e523 the introductions
  by g_duelIntro (0x12c / 0x130, 0x82, 0x87, 0x259); 1e65f..1e791 the fighters' records.
- The frame loop runs from about 1e799 (GetRawInput) to 24358; timing at 1e918 (timeGetTime) and 22e7a; the
  "Camera All" view at 2393a..23e97 uses GetDuelViewDeckPos. Clean-up from 24358 (Sleep / timeGetTime wait, the
  vector_destructor_iterator calls at 24aee..24c01) to the ret at 24c4b.
- The switches in the loop: 1f723 (10 cases, table 24c9c), 1f9ea / 1fa4e (input ids 0x200.. / 0x2c8..), 1fd31
  (table 24d00), **20835: the fighter's move - 1** (table 24d24: moves 1 and 7 -> 20ce1, 3 and 5 -> 210d9,
  8 -> 2083c, 9 -> 21191, 2 / 4 / 6 -> 209a6); that switch's cases are most of 2083c..217f9, not the one at
  209f2. **209f2 is small**: anim - 40 through the byte table 24d54 to three targets (40..43 -> 21820, the same
  as anims 0x50..0x53; 44..47 and 66..69 -> 21812; others 2182e), with anims >= 0x454 (1108) through 217ff
  (table 24da4 / bytes 24db0). Then 21a1b (82 cases, bytes 24de0), 21b0f, 21b93 / 21baf, 21dbf (48), 21ded.

### Header changes outside my own

- `render/Renderer.h`: FUN_00500920 is `SetBackgroundColor(NiColor)`; `g_backgroundColor` (4cade0).
- `render/Water.h`: class `Water` (Show e2df0, SetUnk68 e4370, SetDetail e43c0, SetHeight e4580; m_height +0x2c,
  m_bShown +0xf0), `g_pWater` (32cd74), `GetWaterTexScale` (e4550); the five FUN_ declarations removed (nothing
  called them; game/CityEconomy.cpp declares its own e43c0 and calls 32cd74 `g_pOverworldCamera`, as u042's names
  row does: one of the two names has to go at consolidation).
- `render/Sky.h`: `struct UnkSkyDome;`, `g_pUnkSkyDome`, FUN_004d96a0(sky in EAX, path, float).
- `render/ShipShaders.h`: `Reflection()` / `~Reflection()` (d4da0 / d4e00, names rows).
- `duel/DuelSetup.cpp`: g_duelEnemyCharacter is now `g_duelIntro`.
- buildcheck of all five headers: the only failures are game/GameState.cpp, game/CityEconomy.cpp and
  game/ShipSpawn.cpp, on the core consolidation's types (stringp, AssetStream); none mentions these headers.

For game/GameGlobals.h (after consolidation), in duel/Duel.h: `g_bUnkFencingSword` (4cac15), `g_timeOfDay`
(4cabd4), `g_tavernBackgroundColor` (327424). For game/CityEconomy.h: UnkSceneTriple's three fields are floats
(Duel passes 0, 2125.17f, -1764.16f; written as their bit patterns until the struct is fixed). For
game/ShipSpawn.h: `WaitCursor`'s constructor is out of line in the original (12db0); the header's inline body
makes the gate show GetCursor / LoadCursorA in Duel.

### Other

- SceneModel's out-of-line constructor (baa30) also takes EBX = 1 (the u049 form's flags argument); every caller
  in the tree uses the 11-argument declaration without it. Whoever writes render/EffectManager should merge the
  two constructors.
- Engine / library code: c24e0 (NiPointer<SceneModel>::operator=). Bugs: none found in the helpers.
- Names unsure: listed in checks/provisional_names.tsv (GetDuelViewDeckPos, g_duelIntro, g_bDuelUnkFlag,
  g_bUnkFencingSword, g_tavernBackgroundColor, g_timeOfDay, g_duelWaterLevel, g_duelUnkC0, g_duelUnk70, Water).

**Next in this lane:** continue Duel from 1b608: name the sky dome's +0x14 class (vtable 312a2c) first, then the
model loading to 1c004, then the rest of the initialisation to 1e799, updating this section after each pass.

## 2026-11-13: u011 (duel/Duel), wave 3, session 2

**State: 1 identical / 1 match (LoadDuelStage) / 1 open (GetDuelOpponentModel, as before) / Duel open, written
1b1d0..1e7a5: the whole initialisation.** The file compiles with the gate; the cut is the single
`TODO(u011): not transcribed from 1e7a5 to 24c4c`. Every callee the written part makes matches one of the original
Duel's (the gate's `+` list is only WaitCursor's inline body, FUN_00481100 = TurnOffWorldLights, which the original
inlines in PushWorldLightsOff, and String's operator= now expanding inline: the core consolidation's String.h, not
this file).

### What 1b608..1e7a5 is (in source order)

The sky dome's FEntity (`g_pUnkSkyDome->m_pEntity`, render's u101 declared FEntity meanwhile: slot 3 Update, slot 4
SetPosition) to -water level; the opponent's model (GetDuelOpponentModel into a String) as fighters[1]; FUN_004a6710;
LoadDuelStage; fighters[0] = FUN_004af680; the 10 crew counters and their 10 clones; the win / lose camera models;
`player` / `opponent` copies of fighters[0] / [1]; the stage camera (switch 1c004); the stage globals; the drifting
smoke by light; the stage model (switch 1c290; the tavern also loads the railing and three global models and sets the
renderer's background colour); the boarding text and the weapon question (g_duelWeapons[0]); the seven boarding crew
models with their texture variants (only with playerCrew != -1 and object detail on); energy bar, sword hit, dizzy,
the stage's fires (g_duelStageEffects), duel_props x2, bucket / gaff, explosion; the pirate captain's texture variant;
Blackbeard's fire and smoke; the duel swords; the slow-machine node updates; crew cutlasses and crew textures; the
tavern interface (the 10th argument, now `SceneModel* tavernInterface`); the crew counter textures; world lights off;
UnkAttachSceneLights; stage placement and effects; the tavern floor shadow point; the introductions by g_duelIntro
(300 / 0x130 one block, then 0x82, 0x87, 0x259: PreloadDuelIntro, WaitForBackgroundLoads, PlayDuelIntro); camera
set-up; garden-pool reflection; the deck obstacles (rand); the fighters' records; FlushInput.

### Locals (offsets from ESP after the four pushes)

Smart pointers, declared in the original's construction order (from the destructor order at 24a8c..24c01):
0x24 fighters[3], 0xa8 duelProps[2], 0x124 props[3], 0x17c unkModel17C, 0xb4 explosion, 0x168 unkModel168,
0xb8 crewExtra, 0x208 groundProps[3] ([1] bucket, [2] gaff), 0x7c crew[3], 0x88 enemyCrew[3], 0xe8 blackbeardFire,
0xe0 blackbeardSmoke, 0x18 stageModel, 0x9c railing, 0xc0 swordHit, 0x1a8 crewCounts[20], 0x138 dizzy, 0x94 smoke,
0x184 stageEffects[5], 0xd8 energyBar; then String 0x110 opponentModel; 0x2c4 loseCameraModel (raw copy at 0xb0),
0x25c winCameraModel (raw copy at 0xec), 0x4c cameraModel, 0x2b4 player, 0x2ac opponent; Strings 0xcc oldTexture,
0xc4 newTexture. Plain: 0x390 loseCamera[128], 0x410 winCamera[128]; 0x238 / 0x214 / 0x2d8 the crew texture
variants [3][3] (0x2d8 is reused as deckObstacles[17] at 1e601); 0x1fc the tavern floor NiPoint3.
Loop locals set by the initialisation (declared with Unk names in the source; name them when the loop reads them):
0x198, 0xd4 = 0; 0x14c, 0x148 = -1; 0x40, 0x144, 0x44, 0x30, 0x20 = 0; 0x64 = (pistols + 4) * 10; 0x154 = 0. Not
yet declared: the ones session 1's part sets at 1b35d..1b3a0 (decomp.c lines 1002..1017: 0x150, 0x174, 0x120 (the
loop's frame counter, read at 1e7d9), 0x68 = 0, 0x34 = -1 and others), and 0x98 (a SceneModelPtr constructed empty
at 1e7bb), 0xa0 = 1 (1e7c8).

### Where the next session starts

1e7a5: `SetCursor(waitCursor.m_previous)` needs a public member on WaitCursor (game/ShipSpawn.h, off limits this
wave: add `void Restore() { SetCursor(m_previous); }` or make m_previous public at consolidation); then
`SceneModelPtr unk98;`, `int unkA0 = 1;` and the loop head at 1e7d3 (decomp.c line 2805, LAB_0041e7d3): water detail,
SetCameraNearFar, a fade-in quad for the first 70 frames when there is no introduction, the timing at 1e918 (dt =
ms * 2 / 5 clamped 5..20, g_duelTimeStep 3268ec = 2 * dt), the advantage bar and the names / weapons HUD at
1e9a0..1f0xx. The rest of the frame map from session 1 above still holds.

### Header changes outside my own

- `render/EffectManager.h`: SceneModel's out-of-line constructor (baa30) takes `unsigned int flags = 1` last (EBX in
  the original; Duel passes 0 for the intro cameras, the rope, the lockets and Blackbeard's fire / smoke). New names
  row with the new decorated name. `SceneModel::SetUnk4000()` (c0940).
- `scene/CrewModels.h`: FUN_00481560's three outputs are `int*` (the crew texture variants) and a7 is the nation;
  FUN_00482a00 is `SceneModel* CreateCrewModel(int nation, int kind, int city)`.
- `audio/AudioEmitters.h`: FUN_004a6710 (intro, location, nation, uberVillain), FUN_004a69b0 (four ints),
  FUN_004a6fc0 (stage, heading, x, y, z); FUN_004a74d0 is `PlaceSceneModel(model, heading, x, y, z)`.
- `land/RampartScene.h`: 24f10 `PlayDuelIntro`, 27db0 `WaitForBackgroundLoads`, 27de0 `PreloadDuelIntro`. That unit
  (u014, "land/RampartScene") is the duel's introduction code, not a rampart scene: its file name is wrong.
- `render/Renderer.h`: FUN_00501e50 takes a NiAVObject*, with a forwarder for the old int form.
- `render/HudDraw.h`: FUN_004afb90 takes a NiAVObject*.
- `duel/DuelSetup.h` / `.cpp`: SetDuelShadowPoints takes `NiPointer<SceneModel>*` arrays (claim row updated; still
  match).
- `town/Tavern.cpp`: DuelSceneModel returns SceneModel* (static_cast from GameGlobals' void* models, marked TODO:
  drop at consolidation).
- `duel/Duel.h`: Duel's 10th parameter is `SceneModel* tavernInterface`; DUEL_INTRO_*; the stage globals
  (g_duelUnk74, g_duelUnkC8 / CC / D0 / D4, g_duelStagePlacement[s], g_duelStageEffects), the three tavern models
  g_spDuelTavernWindow / Crew / BrokenGlass. For game/GameGlobals.h (after consolidation): g_dialogFrameTexture
  (4e66f0), the camera globals 45a120..45a138. For game/CityEconomy.h: `UnkAttachSceneLights(SceneModel* stage)`
  (its int form is the pre-consolidation one; this overload is undefined until then).
- buildcheck of all of these: the only failures are land/LandBattleScene.cpp (g_bUnkAfterShipBattle) and
  platform/MovieAndGamepad.cpp (FUN_004d3c60), files in progress, not from these headers.

### Bugs

- Duel, the seventh boarding crewman (crewExtra, 1cc2e): his "crew_6b" variant is written to the slot of crew[1]
  (`&crew6bVariants[1][0]`, ESP + 0x2e4) while his other two outputs go to row 0 column 2; crew[1] loses its own
  variant and crewExtra's is always 0. Fixed under PIRATES_BUGFIX (`&crew6bVariants[0][2]`).

### Other

- g_bUnkSceneLightsAttached (GameGlobals, 4c9df4) is duel/DuelSetup.h's g_bSwordsAttached: two names for one byte.
  Duel uses the GameGlobals one; DuelSetup's should go at consolidation.
- 1d6b2: the world lights are turned off inline in the original (PushWorldLightsOff with TurnOffWorldLights inlined).
- Names rows: checks/names/u011.tsv; provisional ones in checks/provisional_names.tsv.

**Next in this lane:** continue Duel at 1e7a5 (above), into the frame loop, keeping the TODO marker moving.
