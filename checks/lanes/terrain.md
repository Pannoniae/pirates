# Lane: terrain (handoff)

The world's landscape: Landscape.ini, the terrains made from it (FLandscape, the one class the image names by
source file, `.\FLandscape.cpp`, and the game's Terrain on it), their cells, textures, shaders, canopy and surf,
and the thread that streams their maps and cells in. Units u103..u106, u121..u123; the background loader (u124,
core/BackgroundLoader) is the stream controller's base class.

## u103 terrain/LandscapeConfig, 2026-11-13

**State**: 14 claimed: 1 identical, 9 match, 4 open, 0 not written. Gate: `python tools/gate/tucheck.py
src/terrain/LandscapeConfig.cpp`. Layout: `checks/layout/Terrain.cpp` (compiles; every offset the code uses).

Open, all explained, none a behaviour difference I know of:
- e6770 `~LandscapeManager`: our NiTPointerList<void*> destructor (canopy +8) is inlined to RemoveAll; the original
  calls its out-of-line copy ee250.
- e6ac0 `LoadLandscape`: `-CIfmod +CIfmod`, the same function under two symbol forms (import thunk vs `__CIfmod`).
- e7510 `GetGroundHeight`: the original inlines FLandscapeStreamController::SetControlMode (ee310: Mutex lock, store,
  ReleaseMutex); ours calls it.
- e7060 `ProbeLand`: in the first of its two wait loops the original inlines BackgroundLoader::IsContextLoaded
  (119880, the context map lookup, the two remarks, the mutex); the second loop calls it. Ours calls it in both.

**Real edges**: the unit is one class, `LandscapeManager` (no vtable, 0xcc bytes): constructor e65a0 and destructor
e6770 sit in u102's range (render/WaterSparkle) and are written here; e6ac0..e7f00 as dispatched; its
LoadLPTextureNames e7fe0 and LoadLandscapeGlobals e80c0 continue into u104 (declared in my header, not written).
e6fe0 is the compiler's vector deleting destructor of Terrain (`??_ETerrain@@UAEPAXI@Z`), emitted here for
`delete[] m_terrains`; claimed, identical. Add e65a0 / e6770 to terrain/LandscapeConfig in `checks/units.tsv`.

**The manager is game/CityEconomy's `UnkCameraController`** (`g_pUnkCameraController`, rva 32cd78; also declared in
GameState.cpp and CityQueries.cpp). After consolidation: replace that struct with `LandscapeManager`
(terrain/LandscapeConfig.h) and rename the global (`g_pLandscapeManager`); CityEconomy's local declarations of
FUN_004e65a0 / FUN_004e6770 become `new LandscapeManager(...)` / `delete`; its `landscape` field (+0x88) is
`m_pStreamController`, its `unkMode` (+0x5c) `m_framesSinceStreaming`, `bUnkActive` (+0x78) `m_bActive`.

**Lane header**: `src/terrain/LandscapeTypes.h` holds what the lane shares: FLandscape (0xac; base vtable 311868, 11
slots, the ones not read are `UnkVirtualN`), Terrain (0x124, vtable 30fe2c), LandscapeRenderMode and its two fading
kinds, the texture table `g_landscapeTextures[256]` (LandscapeTexture is a bare NiRefObject: its 0x48-byte layout is
u121's 111f90 to read), the sand colours, FLandscapeStreamController (0x180) and, in a `// For
core/BackgroundLoader.h (after consolidation):` block, `BackgroundLoader : Thread` with its three context
functions and `g_pBackgroundLoader` (4cad2c). The boundary between BackgroundLoader and the stream controller (I put
it at 0x70) is a guess; the controller's own fields are placed by offset only.
`UnkLandscapeCanopy` (0x18: model NiPointer, int, NiTPointerList) is in terrain/TerrainShader.h, next to its
functions. TerrainConfig and LandscapeManager are in terrain/LandscapeConfig.h.

**Header changes outside my own header** (all provisional, all compile; `buildcheck` fails now only in core files
of the consolidation in flight):
- terrain/FLandscape.h, LandscapeTextures.h, LandscapeShader.h, TerrainShader.h, LandscapeStreaming.h: placeholders
  that are now members or named functions removed (each header says where they went); the rest that I call kept as
  FUN_ with real prototypes: e8500 / e8560 (LandscapeManager*), ea9a0 / eb5b0 / ec000 (Terrain*), ebf70, ee510,
  eeff0, eee00 (no arguments), ee4d0 (canopy), 511c80 (FLandscape*). These include terrain/LandscapeTypes.h now.
- ui/Fonts.h: d02e0 is `ParseColorText(char* text, NiColor* color)` (text in EAX, colour in EDI).
- render/WaterSparkle.h: e65a0 / e6770 removed (they are the manager's constructor and destructor).
- render/Renderer.h already had `GetSupportedShaderVersions(unsigned int*, unsigned int*)` (the compares are
  unsigned).

**Forwarders left**: terrain/TerrainShader.h keeps `unsigned int FUN_004ee310(unsigned int)` for
game/CityEconomy.cpp (`// TODO(handoff)`); the real one is `FLandscapeStreamController::SetControlMode(int)` and needs
the controller (EDI in the original; CityEconomy passes none). In LandscapeConfig.cpp `ProbeLand` reads
g_heightMap through `(short)` casts (`TODO(handoff)`): the original reads it with MOVSX; game/GameGlobals.h should
have it as `short g_heightMap[135366]`.

**For the lead (off-limits files)**: game/GameGlobals.h `short g_heightMap` (above); the UnkCameraController
replacement (above). core/BackgroundLoader.h: take the block from LandscapeTypes.h. IniFile: I use the
consolidated core/IniFile.h (`IniFile ini;` with its constructor and destructor; the original's e6ac0 builds the
NiTArray inline and calls f8f50 at the end).

**Engine / library code**: effc0 `NiTMapBase<unsigned char, String*>::SetAt`, e6420 `NiTMapBase::RemoveAll` (core's
stringint_map_clear), ee250 `NiTPointerList::~NiTPointerList` (vtable 70fce8), 13bb30 NiNode::NiNode, 127b0 the
vector constructor iterator: names rows in checks/names/u103.tsv with the decorated symbols so the gate resolves
them. NiNode::AttachChild is called at vtable +0x70 in the original (the Firaxis slot db0a0 before it); ours goes
through the SDK header (+0x6c), same function (NiNode slot 28 = 13c280).

**Bugs / oddities left alone**:
- e6770: after deleting the LP texture names' strings it empties the LB map a second time instead of the LP map;
  harmless (the LP map's destructor empties it right after).
- e6ac0: passes TerrainConfig.cellHeight (CellHeight) where FLandscape::InitLandscape stores its cell width (+0x7c,
  divided into m_width) and cellWidth where it stores the cell height; equal in the shipped data or deliberate,
  not known.
- e6ac0: ZPos is scaled and then overwritten by `(127.5 - WaterLevel) * unitsZ - ZScale * 127.5` (ZPos from the ini
  ends up unused except as iniZPos).
- e7db0 (LoadTerrainTextures, not reloading) loads each texture once per terrain; LoadLandscapeTexture returns at
  once when the slot is filled, so only the first counts.
- e7db0 reads "Color" twice per group, once per sand texture id.
- e7760 passes the world position (not the divided one) to Terrain::IsSurfaceType; e7850 passes the divided one to
  GetCanopyDensity. The caller passes divisors of 1, so nothing differs today.
- u104's e80c0 (not mine) sets m_bFadingEnabled from the last int it read, which is NumCausticImages when
  CausticImages is present: a reused local in the original. The next worker: check, and fix under PIRATES_BUGFIX
  if that reading holds.

**Names I am unsure of** are in checks/provisional_names.tsv (25 rows: the class names LandscapeManager and
Terrain, the render modes, ProbeLand, several fields). Names rows: checks/names/u103.tsv; members and engine
templates are written as decorated symbols there, because the gate's resolver does not match `Class::Method` rows.

**Next worker in this lane (u104, terrain/LandscapeTextures)**: start from LandscapeTypes.h's Terrain: its
constructor e8ff0 and destructor e9170 give the fields 0xac..0x124 (+0xac NiPointer, +0xb8 / +0xcc the canopy map,
+0xe8..+0xf4 four NiPointers, +0xf8 an array with vtable 70fe10, +0x114 a NiTMap); the 0x124 total is pinned by the
layout check. Write LoadLandscapeGlobals (e80c0) and LoadLPTextureNames (e7fe0) as LandscapeManager members (the
field names are in my header, from e80c0's keys), and FUN_004e8500 / e8560 as members too (they delete the elements
of m_unkListAC / m_unkListBC: name the lists' element types from what fills them). Then u121 (FLandscape): the
virtuals of slots 1..9 still have placeholder names and guessed signatures.
