# Lane: render (handoff)

The game's own rendering code on the engine: wakes, water, sparkle, sky, lighting, ship models and shaders, HUD
drawing. The engine is a modified Gamebryo 1.1.2 (NOTES.md, 2026-11-12/13).

## u100 render/Wake, 2026-11-13 (wave 3)

State: 10 functions written: 1 identical, 7 match, 2 open, 0 inlined. 12 functions in the range not written (not
wakes, see edges).

Open:
- e0a80 `WakeFunction::Sample`: open only on `-CIfmod +CIfmod`. A gate quirk: the original calls the CRT thunk
  named `MSVCR71.DLL::_CIfmod`, which the gate keys by name; ours resolves `__CIfmod` to an address. Same function.
- e1510 `ShipWake::Update`: our compile does not inline `ClearPoints`, `NiPoint3::operator-` and `Length` (one path),
  and the original's `lea ecx, [eax - 0x1e]` is our `add ecx, -0x1e` (the `+0xffffffe2`). Read through: same calls,
  branches and stores.

Edges: the dispatch range starts at dfec0, but dfec0..e0880 (12 functions) are the trade screen's: fragments of
u099's FUN_004dd8f0 / FUN_004de1e0 taking the shopData in a register (buy / sell one unit, the two checkboxes, the
cursor, the cargo value, dumping cargo until it fits, the crew check), plus e0390, which quest/VillainQuests.h reads
as `GetShipHudModelPose` (also called by the shipwright). Not written: they need u099's shopData layout (GameTypes.h
is frozen this wave) and the context of dd8f0; their declarations moved from render/Wake.h to town/TradeScreen.h.
checks/units.tsv: dfec0..e08cf should be town/TradeScreen; render/Wake starts at e08d0 (OutputPirateGraphicsRemarksF)
and ends at e2487 (after ShipWake::Update).

What the unit is:
- `WakeFunction` (12 bytes: NiPixelDataPtr, scale, offset): a curve read from row 0 of an 8-bit image, `Load`,
  `SampleNearest`, `Sample` (linear). Two in `g_wakeFunctions` (WakeSpreadFunc, WakeAlphaFunc); render/WaterSparkle
  (u102) has three more at 726bc8 / 726bd4 / 726be0 (SparkleAlphaFunction, SparkleRotationFunction,
  SparkleScaleFunction) and calls Load, Sample and SampleNearest. A neutral name (`FunctionImage`) would fit both;
  kept the wake one because the strings say "wake function image".
- `ShipWake` (0x36c bytes, `g_shipWakes[256]` per ship slot): a 30-point ring of `WakePoint` (0x1c), a 60-vertex
  NiTriStrips on the scene root. Created by battle/BattleReset (5a940) as `new ShipWake(ship, ship->GetScale())`,
  then `Update(ship, time, flag)` every frame.
- `LoadWakeSettings(iniPath)`: the ini group WAKE (also sets `g_bRenderWaypointLines`), called from InitEngine.
- `OutputPirateGraphicsRemarksF(level, format, ...)`: the remark wrapper for the group "PiratesGraphics"
  (`g_pirateGraphicsRemarkGroup`, 32648c), the same shape as core's `OutputMainRemarksF`.

Header changes outside render/Wake.h:
- terrain/FLandscapeCells.h: FUN_00514ae0 -> `bool IntersectSegments2D(NiPoint2 a0, NiPoint2 a1, NiPoint2 b0,
  NiPoint2 b1, NiPoint2* hit)` (four points by value, 8 dwords; the hit point comes back through ECX). Only caller
  is ShipWake::Update. Build-checked: no includers.
- town/TradeScreen.h: the 12 trade-screen declarations above. Build-checked: only game/GameState.cpp fails, as it did.

For off-limits files (in render/Wake.h, "For game/GameTypes.h and game/GameGlobals.h (after consolidation)"):
- `UnkCameraController` with `worldDetail` at +0xc (CityEconomy.cpp's struct, copied whole; Update draws no wake at
  world detail 0; u101 and u105 test the same field). `g_pUnkCameraController` (32cd78).
- `NiNodePtr g_spSceneRoot` (4e9fe8): set in InitEngine, nodes all over the game attach to it; u015's names row calls it
  `g_pUnkWaterArg`.
- game/GameState.cpp has to drop its local `extern void* g_shipWakes[256]` and its local `UnkCameraController`
  (both now clash with render/Wake.h: two of its current errors), and free a wake with `delete g_shipWakes[i]`.

Forwarder left: `FUN_004e1470(int)` in render/Wake.h (calls `~ShipWake`) for game/GameState.cpp's ResetShipWake.

Engine code: none in the range. Engine functions the unit calls, given names rows in checks/names/u100.tsv:
NiAVObject::UpdateProperties 134130 and UpdateEffects 134350 (in u135's range), NiImageConverter::GetImageConverter
14aad0, NiPoint3::operator== 284c0 (out of line; Ghidra calls it D3DXVECTOR3::operator==), the NiTriStrips /
NiTexturingProperty / Map / NiObjectNET constructors, NiColorA::WHITE 31779c, NiPoint3::ZERO 327430,
NiMessageBox::ms_pfnMessageBox 317a84.

What the render-side classes showed (for u101, u102, u097):
- The added scene-object virtual: `NiNode::AttachChild` is at vtable +0x70 and `DetachChild` at +0x74 in the image
  (SDK: +0x6c / +0x70). Neither this unit nor anything it calls overrides or calls db0a0 itself.
- `NiGeometryData` vtable +0x34 / +0x38 are `SetActiveVertexCount` / `GetActiveVertexCount` as in the SDK (no shift:
  not a scene object). +0x32 is `m_usDirtyFlags` (consistency in the top bits), +0x3c `NiTriBasedGeomData::m_usTriangles`.
- The game's `NiTexturingProperty::SetBaseMap` is a bare `m_kMaps.SetAt(BASE_INDEX, map)`; the SDK's also deletes the
  old map when it differs. Harmless here (only called when there is no base map), but it is another place where
  the image's engine headers are not the evaluation SDK's.
- NiVertexColorProperty / NiAlphaProperty / NiZBufferProperty constructors are inlined (NiObjectNET ctor + vtable
  store); `new` of engine objects is `operator new` 133c78, arrays `operator new[]` 133c9d.

Bugs fixed under PIRATES_BUGFIX:
- ShipWake::ShipWake (e0d80): `m_lastTime` was never initialised and Update returns while `time < m_lastTime`;
  starts at 0 now. Evidence in NOTES.md (2026-11-13).

Oddities left alone:
- Update overwrites `g_wakeFunctions[WF_Spread].m_scale` (the configured WakeSpreadFuncScale) with
  `distanceAlong * 0.0025 * 250` for every point, then samples it.
- Update samples the spread function a second time with `1 - age` and throws the result away; the alpha function
  (WakeAlphaFunc) is loaded but never sampled. Looks like the second call was meant for WF_Alpha, but nothing says
  what it would have fed.
- The fold pass passes the same point twice as the first segment (`vertices[first - 2]` for both ends), so it tests
  a degenerate segment against the next three cross-sections. Probably meant `first - 1`; visual only, left.
- `SetActiveVertexCount` (slot 13) on NiTriStripsData looks like the engine's empty base implementation (113ce0,
  shared by many slots), so the clamp to 2..58 probably does nothing; the triangle count stays 58.
- `WakeFunction::Sample` reads one past the row at t = 1 (`floor(x) + 1`), and neither sampler clamps t.
- `MarkAsChanged` gets vertex | colour, not texture, though Update rewrites the texture coordinates.

Names I am unsure of (checks/provisional_names.tsv): `m_spUnk` (+0x358, only ever cleared), `m_unkFlag` (+0x364),
`g_wakeTexture`'s size (512), `IntersectSegments2D`'s argument order.

Next worker in this lane: u101 render/Water is the scene root's main user next to this; read the WaterSparkle
(u102) calls into WakeFunction before naming its three curves, and keep `OutputPirateGraphicsRemarksF` as the
logging entry point.

## u101 render/Water (+ u102 started), 2026-11-13 (wave 3)

State: 27 functions written in render/Water.cpp: 1 identical, 22 match, 1 inlined, 3 open. u102 render/WaterSparkle:
1 of its functions written (match), the rest not written (list below).

Open:
- e2ec0 `Water::Update`: only `-CIfmod +CIfmod`, the gate's name quirk for the CRT fmod thunk (as WakeFunction::Sample).
- e3ee0 `Water::CreateReflectiveWater`: the original inlines `NiTexturingProperty::ShaderMap`'s constructor (Map
  constructor + vtable store); ours calls it. Same calls and stores otherwise.
- e3800 `Water::GetReflectionTexture`: the original inlines GetD3DDevice (1002d0); and the gate resolves our
  `NiRenderedTexture::Create` to another "Create" (4fcaa0). Read through: same calls.

Edges: the class continues outside the range. e45e0 (in u102's range) is `Water::SetRotation` and 53810 (in u036's,
left by the scene lane) is `Water::SetCamera`; both written and claimed in Water.tsv. e24b0..e45df is all Water.

What the unit is: `Water` (0x108 bytes, `g_pWater` 32cd74; GameTypes.h's `OverworldCamera`): the sea as a 3 x 3 grid
of tiles that follows the camera's sea point snapped to whole tiles (100000 * scale), Water.nif at detail 0,
ReflectiveWater.nif with the TOceanWaterEMBM shaders above it, a WaterBasin.nif grid 161 below on the scene root, two
`WaterSparkle`s, and from detail 2 a reflection: `AddReflectedObject` nodes and a sky box (SkyBoxMidDayREF_FLAT.nif,
textured from the sky dome each frame) drawn mirrored with a `GameCamera` into a 512x512 NiRenderedTexture, and the
"mtxReflect" / "fBumpOffset" / "f4Depths" / "fWaterTexScale" shader constants.

Header changes outside render/Water.h:
- render/WaterSparkle.h (u102): `WaterSparkle` (0x3c; constructor inline, it is inlined in ~Water's owner),
  g_sparkleBattleScale / g_bSwirlDisableShipBattle (3264b8 / 3264bc); removed the FUN_ lines of the methods.
- render/Renderer.h (u113, another worker edits it too): `SkyBox` (100ce0 ctor, 100ea0 dtor, 101040 Render),
  `GetCameraFov` ff4c0, `SetCameraFov` ff510, `GetCameraSeaPoint` ff890, `GetCameraViewMatrix` ff930,
  `GetCameraProjectionMatrix` ff9a0, `FindObjectOfType` 101140 (names in checks/names/u101.tsv).
- render/FEntity.h (u126): `FEntity` with its seven virtual slots (vtable 312a2c) and `m_spRoot` (+0x44); slots 1,
  5, 6 named from their bodies only.
- render/Sky.h (u097): `UnkSkyDome` derives from `SkyBox` (d94f0 builds the SkyBox part first) and has the inline
  `GetRoot()` that e2ec0 inlines.
- render/Wake.cpp: two PIRATES_BUGFIX fixes (below).
Buildcheck of those headers: clean except files failing for their own reasons (platform/MovieAndGamepad.cpp
FUN_004d3c60 undeclared, sneak/SneakAroundTown.cpp missing sneak/SneakDraw.h).

Forwarder left: `Water::SetUnk68` -> SetShipBattle, for duel/Duel.cpp.

For the lead (after consolidation):
- game/CityEconomy.cpp lines 132..159 now read `g_pWater->m_spLitNode` (+0xc) where the original reads +0x1c, which
  is `m_spBasin` (the old OverworldCamera::pLitNode was at +0x1c): the scene lights must attach `m_spBasin`.
- GameTypes.h `OverworldCamera` / GameGlobals.h `g_pOverworldCamera` are `Water` / `g_pWater`;
  `g_bWidescreen` (4cac36) is declared in render/Water.h.

Engine / library code found: none in the range. Named: NiShaderFactory::GetInstance 147720, NiShader::GetName 1dbd60,
NiMatrix3::IDENTITY 3179b0, NiNode / NiGeometry m_RTTI, the D3DXMatrixMultiply / D3DXMatrixTranslation thunks.
The added scene-object vtable slot is before +0x4c, not at +0x6c (NOTES.md, this date): db0a0 is most likely
NiAVObject::UpdateWorldData. Water calls UpdateDownwardPass (+0x4c), PurgeRendererData (+0x64), UpdateUpwardPass
(+0x80), all by name.

Bugs fixed under PIRATES_BUGFIX (NOTES.md):
- WakeFunction::Sample (e0a80): read one past the row at t = 1; index clamped.
- ShipWake::Update (e1510): the fold pass's segment had the same vertex at both ends; now left to right vertex.
- Water::RenderReflection (e3490): new[] freed with scalar delete; delete[].
Left alone: Water::SetRotation resets m_spSimpleWater at detail 0 though Update turns m_spRoot.

u102 not written: e4660 (the WATERSPARKLE ini group, 1687 bytes), e4d30 (frees the sparkle textures and the three
Sparkle*Function images 726bc8 / 726bd4 / 726be0), e4f70 (spawn: wind direction, random scale and speed,
AddReflectedObject), e5240, e52c0 (caller u077), e5440, e54b0, e5530, e55f0 (`WaterSparkle::Update`), e59f0
(`WaterSparkle::Reset`, 1876 bytes), e6150 (caller u086), e62b0, e6320, e6480, and the scalar deleting destructors
e4d00, e6290, e6300, e6360, e63c0, e63e0, e64f0, e6540, e6560, e6580 (identify their classes first; several look
like engine template instantiations). e65a0 / e6770 are LandscapeManager's (terrain lane): not u102's.

Next in this lane: finish u102 from e55f0 / e4f70, then e4660. e55f0 calls Sample (result to e5240, the vertex
alpha), Sample again (to e5440, a z rotation in degrees) and SampleNearest (times m_scale, the node's scale): that
fits SparkleAlphaFunction, SparkleRotationFunction, SparkleScaleFunction, but read which of 726bc8 / 726bd4 / 726be0
each call gets from its register before naming them.
