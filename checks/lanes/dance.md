# Lane: dance (handoff)

The dance with the governor's daughter (`Dance`, u009) and what sits around it, `src/dance/`.

## 2026-11-13: u010 (dance/DanceSupport), wave 3

**State: 16 functions written in two files.** 1 identical / 11 match / 0 inlined / 4 open / 0 not written.

- `src/dance/DanceSupport.cpp` (claims `DanceSupport.tsv`): `PlayDanceCamera` (18dd0), open.
- `src/duel/DuelSetup.cpp` (claims `DuelSetup.tsv`, **new file**): 192f0..1a27f, 15 functions; add
  `u010 (192f0..1a27f) -> duel/DuelSetup` to `checks/units.tsv`'s notes. Both files are in `pirates.vcxproj`.

Open, each explained:
- `PlayDanceCamera`: only the inlined constructor: the original inlines `SceneModel`'s constructor (baa30) and
  calls its loader bdca0 (and bumps `NiRefObject::ms_uiObjects`); ours calls baa30.
- `AttachCrewSwords` (19ac0): the original inlines `AttachNifAtNode` (c0cf0) four times; ours calls it.
- `DuelFightersFree` (19a60): the original inlines the first `IsSpecialDuelAnim` call (its range constants show
  as missing); ours calls it twice.
- `DuelTestMenu` (19370): the original calls `DuelOptions`'s compiler-generated destructor out of line (a610,
  named `??1DuelOptions@@QAE@XZ`), ours inlines it (the extra `operator delete` and -8 constant); `choice - 11` is
  `add eax,-0xb` there and `lea` here.

### Where the unit's edges are

- **18dd0 is the dance's** (called only by `Dance`): it plays one camera animation of dance_intro_camera.kfm
  (ids below 70) or dance_outro_camera.kfm, with music for ids 60 / 70 / 71 / 72, the floor mirrored through a
  `Reflection`, until it ends or the player skips it. It stays in `dance/DanceSupport`.
- **192f0..1a27f is the duel's** and runs straight into u011 (1a280 on, `duel/Duel`). It went to a new file,
  `duel/DuelSetup`, not to `Duel.cpp` (u011's, unwritten) and not to `DuelSupport` (the dispatch's in-progress file;
  the duel lane has since found u012 / u013 are inside `Duel`). Contents: `GetRandomDuelingSkill` (villain special
  move, called by the quests), the developer duel-test menu (19370, mutiny.pcx; no callers), Duel's helpers (cells,
  anim test, keypad, time of day / lighting, shadow points), the stage set-up shared with other scenes (sword
  models: 19ac0 is also called by u028 and u038, 19c20 by u058; shadow points by u014's rampart scene; the tavern
  interior; the stage water reflection). If the lead prefers them in `Duel.cpp`, moving them is a cut and paste.

### Header changes outside my own

All in free (provisional) headers; `buildcheck` on every one of them: the failures are all the core consolidation
(`struct1_*`, `stringp::pssStr`, `AssetStream` redefinition), none from these. The wave files that use them
(PirateCaptainEncounter, LandscapeConfig, Tavern, BattleShipMotion) compile.

- `duel/Duel.h`: `eDuelStage`, `DuelOptions` (Duel's last argument; 0x24 bytes, three Strings first), `g_duelUnkCells[90]`,
  `g_duelEnemyCharacter`; `Duel`'s prototype: `stage`, `pirateCaptain`, `DuelOptions* options`.
- `render/EffectManager.h` (`SceneModel`, being extended by several workers at once): `SetAnimationTime` (bbe10),
  `Animate` (bbf50), `m_bDrawn` (+0x24); removed the unused `FUN_004bbe10` / `FUN_004bbf50` declarations.
- `render/ShipShaders.h`: class `Reflection` (d4e60 `Release`, d4eb0 `Init`, d4fe0 `Render`; layout from them).
- `render/SceneLighting.h`: `g_pCamera`, `g_pUnkWaterArg`, `g_pUnkWorldRoot`, `g_pUnkSceneNode2/3` (CityEconomy.cpp
  declares the same locally: move to GameGlobals.h after consolidation), `PopCamera` (ae4f0), `SetFogColor` (ad730,
  the fog property's colour).
- `render/HudDraw.h`: `CreateLetterbox` (afe30), `DrawLetterbox` (afee0).
- `audio/AudioControl.h`: `FUN_004a2080(track, track2, a3, a4)`, `FUN_004a21c0()`, `g_bMusicPlaying`, `g_musicSound`.
- `town/TownScene.h`: `FUN_00488ed0(float)`, `FUN_00489130(int* sound)`.
- `render/Renderer.h`: `GetSupportedShaderVersions(unsigned int*, unsigned int*)` (compared unsigned),
  `NiNode* FUN_00500600(const char* path)`.
- `render/ShipModelParts.h`: `AttachNifAtNode` (c0cf0).
- `sailing/SailingLoop.h`: `eKeypadHighlight` (kKeypad's key bits).
- `ui/MessageBox.h`: `UnkShowMsgOrAskPlayer`'s image is `const char*`.

Forwarders: none.

### Engine / library code

None in the range. Found while reading: 134350 is `NiAVObject::UpdateEffects` and 134130
`NiAVObject::UpdateProperties` (names rows; u015's note had 134350 as UpdateProperties). The calls past the added
scene-object virtual: `NiNode::AttachChild` / `DetachChild` (+0x70 / +0x74 in the original, 4 lower in ours); I do
not call or override db0a0.

### Bugs and oddities (none fixed)

- `PlayDanceCamera`: if the camera model's allocation fails it pops a camera it never pushed and then dereferences
  the null model. Out-of-memory only; left alone.
- `DuelTestMenu`: `DuelOptions::unk20` is left unset for stages above Ship Deck 3 and for "Select Character". A
  developer menu; left alone.

### Names I am unsure of

All in `checks/provisional_names.tsv`: `PlayDanceCamera`'s parameter roles, `IsSpecialDuelAnim`,
`DuelFightersFree`, `RandomlyClearDuelCells` / `g_duelUnkCells`, `g_duelEnemyCharacter`, `g_bNotInDuelTest`,
`DuelOptions`'s fields, `eDuelLight`, `Reflection`, `FUN_004a2080`'s parameters, `g_bMusicPlaying`.

### Next in this lane

u009, `Dance` (one 13.7 KB function at 15860): it calls `PlayDanceCamera`; read its call to name the three models
(which is the player, which the daughter) and correct `PlayDanceCamera`'s parameter names.
