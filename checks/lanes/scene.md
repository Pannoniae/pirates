# Lane: scene (handoff)

The game's set pieces outside the town menus: the pirate haven captain's room, the promotion and marriage scenes,
the desert island and prison, the town scenery. They are drawn with SceneModel (render/EffectManager.h): models and
quads loaded from .nif / .kfm / .dds, placed with Draw or drawn on the HUD with kHudModel.

## u036 scene/PirateCaptainEncounter (2026-11-13)

State: 5 functions written and claimed: 0 identical, 3 match, 1 inlined, 1 open; 2 functions in the range not
written (they are not this unit's).

- 53030 `BeginPirateCaptainScene`: open only because the original inlines WaitCursor (game/ShipSpawn, 12db0 / 12da0)
  and ours calls it; the calls and stores are otherwise in the original's order (checked with --diff).
- 534b0 `DrawPirateCaptainScene` (match): the original subtracts `(int)(elapsed * -1000.0f)` where ours adds
  `(int)(elapsed * 1000.0f)`; the same value, as truncation is symmetric. SpeakToPirateCaptain (u005) does the same
  with an animation's duration.
- 53a20 `ShowTopTenPirates` (inlined): `DrawTopTenNumber` is a file helper the original has written out six times.

Edges: 53030..538cf is the captain's scene, 538d0..544c3 the top ten (SortTopPirates and the pause menu's list page).
Both are about the top-pirate table, so they stay in one file; the top-ten half could move to a ui/ file if the
pause menu pages get one each. Not written, not mine:
- 53810: a member of the overworld camera (g_pOverworldCamera, 32cd74; `this` in EBX): swaps the NiCamera smart
  pointer at +0xcc for the one passed by value and returns the old one. Its class is declared only inside
  game/CityEconomy.cpp (OverworldCamera); it belongs with render/Water's camera code (FUN_004e24b0's class).
- 53890: `GetCameraNearFar(NiCamera* camera /*EAX*/, float* nearPlane, float* farPlane)`: copies the view frustum
  (+0x128, 7 dwords) and returns its near and far. The pair of SetCameraNearFar in game/ShipSpawn (off limits);
  caller u058 (scene/Promotion).

Header changes outside my own header (all provisional headers; buildcheck shows no error from them in any file):
- render/EffectManager.h: `SceneModelAnimation` (what GetAnimation returns; float seconds at +0xc); SceneModel gains
  `ClearLitNode` (bef50), `GetAnimation` (bc0d0), `GetAnimationDuration` (inline, as the original inlines it in
  u005, u035 and here), `Draw` (bbc80, was draw_call); `m_unk2c` renamed `m_duration`. Forwarder:
  `FUN_004bc0d0(char, int)` for game/CityEconomy.cpp.
- render/ShipModelParts.h: c1150 typed `FUN_004c1150(model, dummyName, effect)` (effect in EAX); the old
  `FUN_004bef50(int, int)` removed (now SceneModel::ClearLitNode; CityEconomy.cpp declares its own copy locally).
- render/ShipModelSetup.h: `UnkSetUpPlayerNicelyDressedModel` renamed `DressPlayerModel(SceneModel*, eRank, eNation,
  int aging)` (model in EBX). No other caller in src.
- render/Sky.h: dadc0 `NiMatrix3 MakeEulerRotation(float, float, float)` (result through EAX).
- battle/BattleSetup.h: 81100 / 81140 `TurnOffWorldLights` / `TurnOnWorldLights`, the world-lights stack
  (`g_bWorldLightsOn` 325d98, `g_worldLightsStack` 326814, `g_worldLightsDepth` 326820) and the inline
  `PushWorldLightsOff` / `PopWorldLights` the scenes inline (16 units use the stack). Another worker has since added
  `PushWorldLightsOn` beside them.
- audio/AudioControl.h: `g_bMusic2Playing` (4c827e) and `g_music2Sound` (4c8284) beside another worker's
  `g_bMusicPlaying` / `g_musicSound`.
- town/TownScene.h: 87fd0 `TruncateTextToWidth(int maxWidth, void* font)`.
- menu/PauseMenu.h: b24a0 / b2760 named `DrawPauseMenuBackdrop` / `GetPauseMenuInput` with forwarders for
  game/EventLog.cpp (another worker has since typed them with PauseMenu*).

For off-limits files (in my header, `// For ... (after consolidation)` blocks): g_screenId / g_screenDepth /
g_screenStack with inline `PushScreenId` / `PopScreenId` (the screen-state push / pop the original inlines everywhere;
GameState.cpp and CityQueries.cpp have file-static copies), `g_pPauseMenu` (PauseMenu*), `g_topPiratePortraits`
(4d4658, SceneModel[10]); u015's g_pCamera, g_pUnkSceneNode2 / 3, g_bUnkSceneLightsAttached and u049's
g_pUnkOverlayNode.

Forwarders left: `FUN_004bc0d0` (EffectManager.h, for CityEconomy.cpp); `FUN_004b24a0` / `FUN_004b2760`
(PauseMenu.h, for EventLog.cpp).

Engine / library code in the range: none. NiRefObject's inline constructor increments `ms_uiObjects` (327444, the
database's LiveSceneObjects); names row in u036.

Bugs fixed: none. Oddities left alone:
- BeginPirateCaptainScene pops a camera when the room model is NULL (it never pushed one), and FUN_004ae5b0 pushes
  nothing when the model has no "cam_myster", while EndPirateCaptainScene always pops: unbalanced in both failure
  cases. The room is used unguarded before that anyway.
- ShowTopTenPirates draws the column label for a hovered region id up to 6; there are six columns (0..5).
- SortTopPirates breaks ties by index (strict >), so the player (index 0) ranks above a pirate with equal gold.

Names unsure of (also in checks/provisional_names.tsv): SceneModelAnimation, SceneModel::m_duration, the captain's
animations 2 / 3 (`PIRATE_CAPTAIN_ANIM_UNK2/3`) and the music played with them (0x16 / 0x17), the screen id bits
0x80000020 and 0x1000, `g_bWorldLightsOn`, `TruncateTextToWidth`, `g_topPiratePortraits`. FUN_004c1000 returns the
node's position by value (result pointer in EBX); its header has it as an out parameter, which behaves the same.

Next in this lane: u035 (scene/MaroonAndPrison) uses the same pattern (wait cursor, SceneModel globals at 4dc960..,
GetAnimationDuration inlined, world lights pushed) and calls 53810 above; write 53810 with the overworld camera's
class when render/Water is written. u058 (scene/Promotion) calls 53890.

## u035 scene/MaroonAndPrison (2026-11-13)

State: 8 functions written and claimed: 0 identical, 0 match, 2 inlined, 6 open (all six open only through
inlining, read with --diff); none unwritten. The range is the four "player is away" scenes: the desert island, the
prison, the reunion with a lost relative (or the rescued daughter) and the treasure dig. They share one pattern and
one set of helpers, so they stay in one file; the last two could move to a scene/Rewards file if the lane wants one.

- 50110 `MaroonOnDesertIsland` (was UnkOnDesertIsland; forwarder in the header for CityQueries.cpp): open: the
  original inlines SceneModel::SetUnk8000 and SetCopperPlating (-0x8000, -FUN_004bc5c0); -INT_008cabd4 is
  g_timeOfDay, read by ours: u042.tsv still maps the name g_timeOfDay to 3253b8 (core.tsv renamed that one
  g_unkBattleTimeOfDay), so the gate resolves ours to the wrong address. Strike u042.tsv's row.
- 50cf0 `BeginPrisonScene`, 51110 `EndPrisonScene`: inlined (SetBackgroundColor inline in the original).
- 51270 `PlayPrisonIntro`, 514c0 `DrawPrisonScene`: open only by the AudioCommand's String destructor: the original
  (LTCG) knows the string is still empty and only resets it; ours keeps the delete[] (+operator_delete, +-8).
- 517b0 `SpendTimeInPrison`: open by the same String destructor (DressPrisonerInRags' path string; +0xfffffff8).
- 51e50 `PlayFoundPersonAnimationAndUpdateState`, 52890 `PlayTreasureDigScene`: open: the original inlines
  TurnOn/TurnOffWorldLights into PopWorldLights (-AttachAffectedNode -DetachAffectedNode, +FUN_00481140) and
  SetUnk8000 (-0x8000); "+0SceneModel" is our compiler not inlining SceneModel's inline constructor once.

Helpers (file statics, inline in the original): PostSceneSound (audio command 0x13 for a sound id, posted each frame;
the same block is inlined in ui/MessageBox (0x29), land/RampartScene, ui/RetirementScreen, sailing/SailingRender,
scene/PlunderScene, quest/TreasureMaps, ...: once the audio lane names command 0x13 it belongs in audio/ as an
inline; it needs g_bUnkAudioDisabled, now in town/Tavern.h), PoseSceneCamera (camera Draw / SetAnimationTime /
Animate / m_bDrawn = false, also written out in dance/DanceSupport), FindMission (the first mission of a basic and
detailed type), ShowPrisonMessage, PassPrisonMonth, DressPrisonerInRags. Several are __forceinline so the gate
compares the original's calls.

53810 is `Water::SetCamera` (render/Water.h, the class another worker declared at 32cd74 as g_pWater; GameGlobals.h
still has the same object as g_pOverworldCamera / OverworldCamera): declared, not written (u036's range; it belongs
in render/Water.cpp). Names row in u035.tsv.

Header changes outside my own (buildcheck: no error from them; the files failing at the moment fail on
terrain/LandscapeConfig.h, game/GameGlobals.h and audio/AudioControl.h edits in flight):
- render/Water.h: `NiCameraPtr SetCamera(NiCameraPtr)` member, `<NiCamera.h>`.
- render/HudDraw.h: aff70 `void DrawLetterboxCaption(const char* text)` (was FUN_004aff70; no other caller).
- render/ShipModelParts.h: bf760 typed `void FUN_004bf760(NiAVObject*, int, const char* oldTexture, const char*)`.
- render/EffectManager.h: SceneModel::SetZRotation (bcd30) and SetOpacity (c2200). Another worker added the same two
  at the same time as SetWindAngle / SetOpacity; we raced on the file and it now holds SetZRotation / SetOpacity
  once each (FleetAndLandmarks.cpp uses SetZRotation). ShipModelSetup.h / BackgroundObjects.h point there.
- battle/BattleReset.h: 5a7c0 `void FUN_0045a7c0(SceneModel* shipModel, int shipIndex)`.
- battle/BattleSetup.h: 81180 `void RestoreWorldLights()` (PopWorldLights + g_bUnkSceneLightsAttached = 1, out of
  line; EndPrisonScene calls it).
- scene/CrewModels.h: 81560 given its two register arguments (the duel lane has since typed the rest).
- scene/Promotion.h: 82ca0 `SceneModel* FUN_00482ca0(int cityIndex, int variant, int beauty, int a4)`.
- town/TownScene.h: UnkPlaySound1's first argument is `int* sound` (Tavern's `(int)&handle` would truncate on
  x64), with an int forwarder; 88e50 `void FUN_00488e50(int soundId, float a2)` (command 0x14).

Forwarders left: `UnkOnDesertIsland` (scene/MaroonAndPrison.h, for game/CityQueries.cpp); `UnkPlaySound1(int, ...)`
(town/TownScene.h, for the int callers; the other worker's edit names CityQueries.cpp in its TODO).

For off-limits files (my header, "after consolidation"): g_timeOfDay (4cabd4, as duel/Duel.h has it),
g_tavernBackgroundColor (327424: also the prison's colour, so the name is too narrow), and g_battleModelParent
(4e9ff0) as `NiNode*`: battle/BattleShipMotion.h has it as void*; the scenes load their rooms under it (the island,
the cell, the relative's room, the dig background), so a scene-node name fits better than u053's.

Data defined here (statics): the prison scene's state 4ca998..4ca9a8, the rat's animation 32559c (-1), the saved
background colour 4cad8c, the five prison models 4dc958..968, the relatives' model table 3255a0, the age codes 3270dc.

Engine / library code in the range: none.

Bugs fixed: none. Oddities left alone:
- The island formats "@MONTH @NUM" for each month that passes but never shows it (the prison shows it in a box).
- The daughter's looks index a three-name table with `daughterBeauty & 3`: 3 would read past it (daughterBeauty is
  0..2 everywhere it is set, as far as is read).
- The lost city's map piece is given at g_mapQuests[MQ_LostRelative]'s position, with type MQ_LostCity.
- MaroonOnDesertIsland uses the camera model unguarded after testing it for NULL (as u036's scene does).

Names unsure of: in checks/provisional_names.tsv (PlayPrisonIntro, PostSceneSound, SOUND_SCENE_AMBIENT, MESSAGE_WIDTH,
DrawLetterboxCaption, RestoreWorldLights, Water::SetCamera).

Next in this lane: u058 scene/Promotion (82ca0 is the daughter's model the reunion uses; 53890 GetCameraNearFar is
its callee) or u041 scene/RescueAndRewards (calls PlayFoundPersonAnimationAndUpdateState and PlayTreasureDigScene).
