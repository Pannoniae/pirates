# Lane: land (handoff)

The land battle: setup and troop placement (u019), the scene (u020), the turn loop and HUD (u021), combat and
figure movement (u022), input (u023), the grid helpers in u075.

## u022 land/LandBattleCombat, 2026-11-13

State: 2 functions written, 0 identical / 0 match / 0 inlined / 2 open / 0 not written. Both open only for
reasons read and explained:

- 36ac0 `FindNearestLandUnit`: the original unrolls the 16-unit loop by four (-0x530 / +0x14c) and inlines the
  rough distance.
- 36c30 `UpdateLandBattleSide`: inlining only. The original inlines SafeGetAxisAlignedDistance (the -0x7d00 /
  -0x7fffffff / GetAxisAlignedDistance), GetLandTerrain / GetLandTerrainAtCell (-0x2134, g_landTerrain),
  DrawHudTextCentred, rand1, Sign and the rough distance; the + mask constants are AND / OR immediates the gate
  filters on the original's side only. Flank test: ours computes (facing - enemy.facing - 4) & 7, the original
  (facing ^ ~3) - enemy.facing & 7: equal in the three bits kept. Ground height goes through
  `g_pUnkCameraController->GetGroundHeight` (e7510, LandscapeManager, the terrain lane's).

Edges: 36ac0..38e0d, exactly the dispatch range; u021 ends before it, u023 (38e30) after.

### Shared structures (build on these)

`land/LandBattle.h` is the lane header: `LandUnit` (0x14c bytes, all fields placed; size checked),
`LandUnitType` (7-byte rows of 325418), `g_landUnits[2][16]`, `g_landTerrain[16][16]` ([gridX][gridY]),
`g_landUnitModels[][5]` (SceneModel*), the lane's globals (4ca95c..4ca981, 46c57c..46c5dc, 325520..325534,
46c36c, 46c460, 4c7190), and the enums `eLandUnitFlags` (LUF_), `eLandFigureAnim` (LFA_, the one-character
animation codes), `eLandTerrain`, `LUT_Cavalry`, LAND_* constants. Globals are declared there, not in
GameGlobals.h: they are this lane's. Field and global meanings, with evidence, in checks/names/u022.tsv.

### Header changes outside my unit

- land/LandBattleSetup.h (u019, provisional): real prototypes for the helpers u022 calls: `LandGridX`,
  `LandGridY` (31930 / 31970), `GetLandTerrain` (319b0), `GetLandTerrainAtCell` (31a30), `HasLineOfSight`
  (31a60), `GetFormationPosition` (31bc0), `FindLandUnitAt` (31e50; side in EDI). Read from u019's bodies and
  u022's call sites; register order in names rows.
- audio/TimeOfDayAudio.h (u074, provisional): a90a0 / a91e0 / a9270 / a93b0 renamed PlayLandUnitFireSound,
  PlayLandFigureDeathSound, PlayLandUnitRoutSound, PlayLandEnemySightedSound (unit in EAX). Nothing else
  called them.
- buildcheck: LandBattleCombat, menu/IntroScene, town/Tavern pass; game/GameState.cpp fails on consolidation
  errors (UnkCameraController redefinition, g_shipWakes, stringp) not related to these headers.

For game/GameGlobals.h (after consolidation), declared in land/LandBattle.h: `g_cameraTargetX` / `Y` (45a128 /
45a124), `g_pUnkCameraController` as LandscapeManager* (32cd78; battle lane: rename g_pLandscape). Also there,
for the core timer: `GetElapsedMs()`, the inline whose local static is g_lastSystemTicksMs and whose guard is
g_bLastSystemTicksMsInitialized (the same expansion is in u020 / u023).

No forwarders left. No engine or library code in the range.

### Bugs and oddities

No PIRATES_BUGFIX. Left alone (could be tuning):
- "Forest: /3" for a cavalry defender in forest divides Defend by 2; for the attacker it divides by 3.
- "Morale +@NUM" shows the panic difference / 25 and adds / 20, on both sides.
- the nearest-friendly-unit distance is computed every targeting pass and never used (the original computes it
  too).
- on difficulty 0 a charge the attacker loses the dice on still succeeds unless attack < defend.

### Unsure names

All in checks/provisional_names.tsv; the weakest: LandUnit::unk08, lastSeenX/Y (may be a marker position),
figureGone, stepCounter, LUF_StayVisible, LUT_Cavalry (no string names type 3), g_landNewTurn, g_landUnk97C.

### Next in this lane

Start with u019 (LandBattleSetup): it owns the helpers whose prototypes are now in its header and fills
LandUnit (31c80); confirm LandUnit's field names against it. u020 loads g_landUnitModels and the landscape;
u021 / u023 read the same globals.

## u019 land/LandBattleSetup, 2026-11-13

State: 14 functions written, 0 identical / 10 match / 1 inlined / 3 open / 0 not written. The open ones, read and
explained:

- 31840 `StartLandTurn`: ours unrolls the 16-unit loop by four (+0x530); the original walks one pointer per side.
  Same stores.
- 31c80 `AddLandUnit`: ours unrolls the free-slot search by four; the original's last copy (destX / destY from figure
  0) indexes by the slot alone because it is under side == 0. Same stores.
- 31ed0 `PlaceLandTroops`: inlining only: the original inlines `GetInput("menu")` (GetRawInput, sprintf, the
  g_inputMap1 lookup) and the rough distance; the call sequence otherwise matches one for one.

Edges: 31510..32a53, exactly the dispatch range; u018 (ui/MessageBox) ends before, u020 (32a60) after. All of it is
land code. No engine or library code in the range.

What the unit showed about the shared structures (land/LandBattle.h):

- LandUnit's layout as u022 placed it holds; no field moved. `figures == 0` is what marks a free slot for
  AddLandUnit and FindLandUnitAt (not type -1; PlaceLandTroops memsets the whole array to 0). AddLandUnit sets
  liveFigures = figures, target -1, targetDistance 0x7fff, heading = facing << 29, x / y the cell's middle, and a
  player unit's destX / destY to its figure 0 (so the goal hint shows when the placed party "arrives").
- `LUT_Cavalry` gets two thirds of the figures (figures -= figures / 3), not a third.
- New: `LUF_Unk80` (the looker sees all within 1500 instead of 500 in HasLineOfSight), `LUT_Captain` = 9
  (g_landUnits[0][0] after placement), `LandFormationSlot` / `g_landFormation[2][12]` (325460, [playerSide][figure]:
  +0 across to the right, +4 ahead, times 1000 / spacing; spacing 24, cavalry 18, type 4 12, each less a third),
  `g_landCameraX` / `Y` (46c578 / 46c574, u023 scrolls and clamps them), `g_landCameraDistance` (46c570),
  `g_landNextUnit` (46c5d0, u023's unit cycle).
- Renamed across the lane: `g_landUnk97C` -> `g_landPlacingTroops` (1 while the placement screen is up);
  LandBattleCombat.cpp and names/u022.tsv updated.

Header changes outside my own: land/LandBattle.h only (above). buildcheck on land/LandBattle.h and
land/LandBattleSetup.h: 2 files, 0 fail. LandBattleSetup.cpp added to pirates.vcxproj.

For game/GameGlobals.h (after consolidation), declared in land/LandBattleSetup.h: `g_menuBulletModel` (4d1418), the
SceneModel u016 loads "bullet_up.nif" into; kHudModel draws it before each menu line.

No forwarders left.

### Bugs and oddities

PIRATES_BUGFIX (NOTES 2026-11-13):
- `GetDirectionOfOffset`: the loop runs to index 8 of the eight-entry direction tables; the fix stops at 8 entries.
- `PlaceLandTroops`: the candidate cell's terrain is read before the range test, up to ~250 bytes outside
  g_landTerrain; the fix tests the range first.

Left alone:
- `GetLandTerrainAtCell` takes `% 16` of signed coordinates, so a negative cell indexes before the grid. Its callers
  pass a unit's own cell.
- PlaceLandTroops re-places the whole party after every key that is not start / quit (the arrow keys too); the
  placement is deterministic for a start location, so nothing visible changes.
- Enter with nothing highlighted gives 0x1ff, which nothing handles; Esc starts the battle like "Start the battle!".
- `GetNearestLandUnitDistance` rounds with the same modf expansion as VillainQuests.cpp's file-static
  `RoundHalfTowardZero`; written out inline here (a second file static of that name would collide in the unity
  build). One shared helper once quest/VillainQuests is free.

### Unsure names

LUF_Unk80, LUT_Captain, g_landCameraDistance, g_landNextUnit, g_menuBulletModel (provisional_names.tsv);
DrawLandModifierKeys (gated by g_bKeypadSomething, read as the on-screen keypad); type 4's wider formation is
unnamed.

### Next in this lane

u020 (LandBattleScene, 32a60..): it builds g_landTerrain (values 1, 2 and 5 appear there: eLandTerrain needs 5), loads
g_landUnitModels, calls AddLandUnit for the defenders (side 1, facing 6), PlaceLandTroops(g_landMenPerFigure) and
StartLandTurn. Then u021 / u023, which use GetNearestLandUnitDistance, DrawLandModifierKeys, GetDirectionOfOffset,
LandGridX / Y and the camera globals.
