# Lane: battle (handoff)

The ship battle: the table of battle ships (`g_battleShips`, two sides of four, 0x4a8 bytes each, index
side * 4 + slot), its loop (DoShipBattleCore, u055), movement, firing, effects and HUD.

## u053, battle/BattleShipMotion, 2026-11-13 (wave 3)

State: 7 functions written: 0 identical, 5 match (IsLandAt, DrawBowFroth, DrawShipWake, SpawnBattleEffect,
BlastOverboard), 2 inlined (DrawBattleButtons: GetRoughDistanceFromComponents; GetPointOfSailSpeed: Sign), 0 open.
2 not written (core's String members, below). DrawShipWake's FUN_004be9c0 arguments (12 corner coordinates in one
call) are taken from the decompiler's order; the gate does not check argument order.

### What the unit is

76130..774f4 less the two String members at its start. Not ship motion as such: the battle's land test, its HUD
buttons and compass, the bow froth and wake of each ship, two effect pools (debris thrown overboard, and the
20-entry effect pool spawned on a ram) and the point-of-sail speed table lookup. The file name is kept; a better
one would be BattleEffects.

- 75ff0 `String::AppendChar` and 76050 `String::Left(count)` (result in ESI, source EDI, count ECX) are core's
  (u108 / the consolidation worker); not written. `string_appendChar` stays declared in BattleShipMotion.h only for
  core/Remarks.cpp (TODO(handoff)); `FUN_00476050` is gone from the header (the core files declare their own).

### Names

IsLandAt (76130), DrawBattleButtons (76190), DrawBowFroth (76630), DrawShipWake (76790), SpawnBattleEffect (76ea0),
BlastOverboard (76f10, Adam's), GetPointOfSailSpeed (77450, was UnkSpeedVsWind; a forwarder under the old name
stays in the header for sailing/MoveShip.cpp). Globals and the new types (BattleDebris, BattleEffect,
BattleButton, eDebrisType, eShotType, eBattleButton) are in BattleShipMotion.h; rows in checks/names/u053.tsv.
Unsure: SpawnBattleEffect / g_battleEffects (what the effect is), g_wakeMaterial / g_wakeFoamMaterial,
g_bowWaveModels vs g_bowFrothModel (which is which), g_battleCompassFrame, g_battleModelParent,
g_unkDebrisThrownCount.

### Header changes outside the unit

- render/EffectManager.h: `class SceneModel` (0xc0 bytes, virtual dtor, ctor at baa30, width / height at
  +0x34 / +0x38) replaces the free `FUN_004baa30`; the same class is game/ShipSpawn.cpp's local `HudModel` and
  the 0xc0-stride HUD / prefab arrays. `kHudModel(SceneModel*, x, y, scale %, rotation deg)` with an int forwarder
  for ShipSpawn / GameState; `FUN_004bbc10(model, x, y, z, angleX, angleY, angleZ, a8, timeMs, size)` (size was
  in EDX); `DrawSceneModelScaled` (the inlined helper; ShipSpawn.cpp's static `DrawHudModelScaled` is the same).
  Another worker is on this header at the same time (SceneModel::GetRoot = baaa0).
- render/ShipModelParts.h: `FUN_004be9c0(material (ECX), 4 x {x, y, z}, 4 x {u, v}, 4 colours)`;
  `FUN_004c1000(model (EAX), name, NiPoint3* out (EBX))` re-added (it had been dropped from the header).
- render/ShipModelSetup.h: `FUN_004bc9c0(SceneModel* (ECX), const char* nationCode)`.
- town/TownScene.h: `FUN_00488b00(int* sound, int soundId, NiPoint3 position, ...)` (plays a positioned sound).
- terrain/LandscapeConfig.h was rewritten by its own worker meanwhile: e7510 / e7760 are
  `LandscapeManager::GetGroundHeight` / `IsSurfaceTypeAt`, `this` = g_pUnkCameraController (32cd78). So
  `UnkCameraController` (game/CityEconomy.cpp, GameState.cpp) **is LandscapeManager**; the global should be
  renamed g_pLandscape at consolidation.

For off-limits files (after consolidation), declared in BattleShipMotion.h:
- game/GameGlobals.h: kCursorX / kCursorY (4dc30c / 4dc310), g_pointsOfSail [9][16] (324238), g_nationCodes[8]
  (325694), g_pUnkCameraController as LandscapeManager* (32cd78).
- game/GameTypes.h: battleShip +0x52 is a short of its own (read here as HIWORD(field_50); nonzero turns the sail
  keypad lights off); field_70 / field_1D8 / field_340 are the wake history x / y / heading, 90 samples newest
  first; GF_Unknown6 (0x40) is "the compass rose turns with the ship"; the BattleDebris / BattleEffect structs,
  if they are to live there.

### Oddities left alone

- DrawBattleButtons: with the rose fixed (GF_Unknown6 clear) it is drawn turned by one angle unit (the constant is
  360 / 2^32 degrees, not 0).
- g_battleButtons in the image holds only the compass (id 7) before the -1; the sails (10) and status (15)
  branches are unreachable unless the table is rewritten at run time.
- BlastOverboard tests the slot as busy by x != 0, decides the splash by `type == 0 || debris.type == 1` (one
  argument, one stored field: as the instructions have it).
- DrawBowFroth reads the root node's scale at +0x68; stock 1.1.2 has m_kLocal.m_fScale at +0x64 (the engine's
  4-byte shift, NOTES 2026-11-12 night). Written as GetScale(); the gate does not see the offset.

### Next in this lane

Read the debris / effect pool updaters in DoShipBattleCore (u055) against BattleDebris / BattleEffect; the
velocity / rotation / spin field names are placeholders until then.
