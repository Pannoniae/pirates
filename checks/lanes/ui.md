# Lane: ui (handoff)

The game's screens and their widgets: the pause menu pages (status, map, log, fleet, career), message boxes, the
Fx* widget classes, fonts and HUD text.

## u029: ui/StatusScreen (+ ui/MapScreen), 2026-11-13

State: 8 functions written in two files. identical 1, match 2, inlined 2, open 3 (all explained below), not
written 0. One engine template not transcribed (44600).

| rva | function | file | verdict |
|---|---|---|---|
| 43a00 | ShowStatusScreen | ui/StatusScreen.cpp | open: inlining only (below) |
| 44620 | FillInMinDistanceToCoastMap | ui/MapScreen.cpp | inlined: the gate does not resolve the original's self-call (`call 0x444620`); same code (sim 0.98) |
| 446c0 | InitializeMinDistFromCoastMap | ui/MapScreen.cpp | identical |
| 44770 | IsMapPointUnderPauseMenu | ui/MapScreen.cpp | open: the original inlines three of its four GetRoughDistanceFromComponents calls; the constants it flags are LEA displacements on its side |
| 44830 | GetCityDescription | ui/MapScreen.cpp | match |
| 44a90 | MapPositionToScreen | ui/MapScreen.cpp | open: only `-40` (LEA displacement in the original, SUB here) |
| 44b70 | DrawShipRouteOverlay | ui/MapScreen.cpp | match |
| 44e10 | ShowShipRouteOnMap | ui/MapScreen.cpp | inlined: GetRoughDistanceBetweenCities (town/TownGossip) inlined in the original |

ShowStatusScreen is open because the original inlines `String(const char*)` (12cb0) with its SetLength /
Reallocate (string_resize, memmove, the `& ~31` capacity constant); the other constants (-12, -13) are the
optimiser's strength-reduced y / x offsets. Calls, globals and the rest agree.

### Edges

- The dispatch range is two things. 43a00 (+ 44600, the out-of-line `NiPointer<T>::~NiPointer`, engine, not
  transcribed) is the status page. 44620..45090 is the head of the world-map module that u030 and u031 continue
  (the coast-distance map, the city description and the map projection used by ShowMap, the ship-route view).
  Those seven went to a new file **ui/MapScreen.cpp** (u031's file; u031 and u030 were free). The u031 worker adds
  ShowMap there; MapScreen.h is "partly provisional" until then. Add to `checks/units.tsv` notes: u029's
  44620..45090 is in ui/MapScreen.
- The coast-distance map has no file of its own. It sits with the map code in the image (same object, by
  adjacency) and is used by sailing (MoveShip) and AI; if sailing gets a world-geography file, move the two
  functions there.
- u030 ("MapLabels") is really the route finder and route drawing (45410 FindMapRoute, 45550 DrawMapRoutes, the
  path cost callbacks 45370 / 453b0) plus the map bitmaps and maplabel.dta; its name may want to change.

### What the code showed about the widget interface (for every UI screen after this one)

- **FxWidget : NiNode** (ui/FxWidgetBase.h), 0x290 bytes (NiNode is 0xec in the SDK, so 420 bytes of FxWidget
  fields, not read yet: +0xf2 a bool that makes SetStepX/Y do nothing, +0xf8 what the manager lists, +0xfc the
manager).
  Ctor at 106e60 takes `this` in EAX: `FxWidget(name, modelPath, x, y, z, scale, unk7)`; name -1 means none, 0 a
  generated one; modelPath can be a .nif, .kfm (an animated model) or .dds.
- **FxScrollbar : FxWidget** (ui/FxWidgets.h), 0x2a0 bytes, ctor 103270 (`this` in EBX, 13 stack arguments: name,
  track texture, thumb / up / down models, x, y, z, length, thickness, an unread float, an int passed to FxWidget,
  vertical). Children: +0x290 / +0x294 two FxButtons, +0x298 an FxDragWidget thumb, +0x29c vertical. Inline members
  written from the inlined code in 43a00: `SetStepCount`, `GetStep`, `SetStep` (the original inlines them at every
  use; `SetStepCount` needs `__forceinline` with this compiler).
- **FxDragWidget : FxWidget** (ui/FxDragAndDrop.h), 0x2b4 bytes: step counts +0x290 / +0x294, drag offset +0x2a0 /
  +0x2a4 and range +0x2a8 / +0x2ac (floats), +0x2b0 has-range. `SetStepX` / `SetStepY` are 10c550 / 10c5d0,
  `this` in ESI; they sit at the end of u118's range (render/FShadowManager), not in u119. `GetStepX/Y` are inline.
- **FxButton : FxWidget**, no fields of its own (0x290 bytes).
- **FxWidgetManager** (ui/FxWidgets.h; name invented, provisional): `AddWidget` 103fb0 / `RemoveWidget` 104070
  (thiscall), +4 `m_root`, the NiNode the caller attaches shown widgets under. The pattern a page uses (43a00):
  `new` the widget into a NiPointer, `AddWidget`, `m_root->AttachChild(w, true)`, `UpdateProperties()`,
  `Update(0.0f)`; on leaving, `RemoveWidget`, `w->GetParent()->DetachChild(w)`, release.
- `NiAVObject::UpdateProperties` is 134130 (Firaxis wrapped it in the scene lock); `NiAVObject::Update(0, true)`
  is 133d10. The AttachChild call is game vtable slot +0x70 / DetachChild +0x74 (one slot later than the SDK,
  the added scene-object virtual); code calls them through the SDK's NiNode, which is right.
- **PauseMenu** (menu/PauseMenu.h, partial): +0 page, +4 shown page, +0x10 `FxWidgetManager* m_widgets` where a
  page adds its own widgets. A page's loop: `DrawPauseMenuBackdrop(g_pPauseMenu, false)`, `kRegionN = 0`, draw,
  `GetPauseMenuInput(g_pPauseMenu, false)`; leave on 1 (tab clicked), 27, 32. The mouse wheel is g_unkZoomLevel
  (read and reset to 0 by the page). Keys: 0x100 + VK_UP / VK_DOWN.
- Page layout constants are initialised data, never written: `g_infoColumnX[3]` (3261dc: 60, 238, 420) and
  `g_infoRowY[3]` (3261e8: 60, 90, 147); u026 and u028 read them too. Title font is `g_fonts[0]` (4c9568,
  capt_kidd_30pt.fnt).
- HUD text: `DrawHudText(font in EAX, text, x, y, size%, colour, align, wrapWidth, angle)`; align 1 left, 2 right,
  4 centred, | 0x40000000 to wrap at wrapWidth. The caller stores the size in g_unkDisplayedMessage first (the
  function resets it to 100 after drawing); one call in 43a00 passes 67 without the store.
- HUD models: SceneModel (render/EffectManager.h) is the old HudModel; `DrawSceneModelScaled` is the inlined
  corner-to-centre helper. Special item models come from `CreateSpecialItemModel(item)` (2e900, ui/MessageBox.h,
  item in EAX, returns a SceneModelPtr); item + 17 is the item's second kind.

### Header changes outside my own headers

- ui/FxWidgetBase.h: class FxWidget (dropped FUN_00506e60, its ctor). ui/FxDragAndDrop.h: class FxDragWidget.
  ui/FxWidgets.h: FxButton, FxScrollbar, FxWidgetManager (dropped FUN_00503270 / 503fb0 / 504070); another
  worker (pedia) has since added FxWidgetLibrary using FxWidgetManager. render/FShadowManager.h: dropped
  FUN_0050c550 / 0050c5d0 (now FxDragWidget members).
- menu/PauseMenu.h: class PauseMenu; DrawPauseMenuBackdrop / GetPauseMenuInput (the menu lane's names) now take
  `PauseMenu*` and `bool`; their FUN_ forwarders kept for EventLog.cpp.
- ui/FFont.h: `MeasureText(void* font, const char* text, bool)` + forwarder for EventLog.cpp.
- ui/MessageBox.h: FUN_0042e900 -> CreateSpecialItemModel; the two string-map prototypes take `void*` (the old
  `stringint_map` type is gone from GameTypes.h and broke every includer).
- ui/MapLabels.h: FUN_00445410 -> FindMapRoute(slot, x0, y0, x1, y1), FUN_00445550 -> DrawMapRoutes(count, view).
- ui/MapScreen.h: rewritten (MapView, MapOverlayFn, ShowMap's real parameter types, my functions).
- Rebuilt with buildcheck: every includer of those headers; the 7 failing files (CityEconomy, CityQueries,
  EventLog, GameState, MonthlyUpdate, SaveGame, TownGossip) fail only on the core consolidation (struct1_*,
  stringp::pssStr, stream_*), none on these headers.

### For off-limits files (in my headers' "after consolidation" blocks)

- ui/StatusScreen.h: SPECIAL_ITEM_COUNT, GOOD_TYPE_COUNT (GameTypes.h); g_fonts, g_infoColumnX, g_infoRowY,
  g_goodIcons (was u002's g_unkHudModels: the goods icons), g_menuHighlightSound, g_pPauseMenu (GameGlobals.h).
- ui/MapScreen.h: MAP_WIDTH / MAP_HEIGHT (GameTypes.h); g_distFromLandMap, g_landCountMap (as sailing/MoveShip.h
  has them), the route globals (g_mapRoute*), g_nationFlagIcons, g_mapRouteVillainIcon, WorldLabelManager,
  g_pCurrentFont (GameGlobals.h); `DrawHudModelAt(SceneModel*, ...)` for game/ShipSpawn.h, whose HudModel is
  SceneModel.
- `cityStats::populationLevel` must be unsigned char (MOVZX); GetCityDescription casts until GameTypes.h changes.
- town/Tavern.h (in progress) declares `int FUN_00444e10(caption, ship, mode)`: it is
  `void ShowShipRouteOnMap(const char* title, int shipIndex, int kind)` in ui/MapScreen.h (kind: eShipRouteKind;
  the original returns nothing meaningful). Tavern should switch to it; no forwarder added (Tavern.h declares it).
- quest/VillainQuests.h keeps `FUN_0044a670` as a forwarder "until ui/StatusScreen.cpp is updated": MapScreen.cpp
  calls ScaleToRange now, the forwarder can go.

### Bugs and oddities (none fixed)

- ShowShipRouteOnMap reads `g_cityStats[-1]` for the route length and the map centre when the ship has no start
  or destination city (-1); DrawShipRouteOverlay reads `g_ships[-1]` before its own `shipIndex != -1` test. Not
  fixed: no caller is known to pass such a ship.
- The route flag is drawn with rotation 8.38e-8 (0x33b40000), in effect 0.
- "@PROP2.\n " is formatted and then the ".\n " trimmed off again.

### Names unsure

IsMapPointUnderPauseMenu (what the x > 410 line and four points are), g_mapRouteVillainIcon, FxWidgetManager,
the `unk` fields: rows in checks/provisional_names.tsv.

### Next in this lane

u030 / u031 (the map): MapScreen.h has MapView and the overlay type ShowMap calls; FindMapRoute / DrawMapRoutes
prototypes are read from their callers only. Then u116 / u114 (FxWidget, FxScrollbar) can fill in the widget
classes declared here: their fields are padding until then.

## u030 (+ u029's map half, + 49320): ui/MapScreen, 2026-11-13

State: u030's 11 functions plus 49320 written into ui/MapScreen.cpp (u031 not started). identical 2, match 4,
inlined 2, open 4 (all explained), not written 0. With u029's seven the file has 19 claims.

| rva | function | verdict |
|---|---|---|
| 45090 | DrawCityRouteOverlay | match |
| 451f0 | ShowCityRouteOnMap | inlined (GetRoughDistanceBetweenCities, twice) |
| 45370 | MapRouteEstimate | identical |
| 453b0 | MapRouteStepCost | match |
| 45410 | FindMapRoute | match |
| 45550 | DrawMapRoutes | inlined (GetRoughDistanceFromComponents) |
| 456c0 | DrawCityPrices | open: the original loads the flags before `test ecx, 0x101` and ends the icon loop on &g_goodIcons[5] (`jle`) where ours ends on [6]; same code otherwise |
| 458d0 | DrawMapImage | open: the original inlines AssetStream::Read / Seek / Close / the destructor (ReadEntry fe190, stream_read, SetFilePointer, InterlockedDecrement); and its engine calls an out-of-line NiObject::DynamicCast (49390) where the SDK's NiDynamicCast is inline |
| 45d40 | LoadMapBitmapHeader | open: AssetStream inlining, as above |
| 46050 | ResetMapLabels | match |
| 460e0 | LoadMapLabels | open: AssetStream inlining, as above |
| 49320 | FreeMapImages | identical (in u032's range; only ShowMap calls it) |

189be0 (`mov eax,1; ret`, a folded body) is the route finder's step-test callback: MapRouteCanStep, names row only,
no claim.

### Edges: the map module is one file

- **ui/MapScreen** holds u029's 44620..45090, all of u030 (45090..461bf), 49320 and (to come) u031's ShowMap. One
  file because ShowMap reads and resets the route views' state (325540.., 472bc8, 4ca98c) and the map image's cache
  (32554c..), so the data is shared by every function; they are file statics now (`s_`), not GameGlobals entries.
  The u029 worker's `g_mapRoute*` "after consolidation" globals became `s_mapRoute*` (names rows in u029.tsv
  updated). For checks/units.tsv notes: u030 -> ui/MapScreen (ui/MapLabels.h deleted; "MapLabels" was the map
  labels loader only); u032's 49320 is in ui/MapScreen.
- The coast-distance map (44620, 446c0) stays here until sailing has a world-geography file.

### Header changes outside my own

- ui/FxWidgets.h (u114, provisional): `PathNode` and `class PathFinder` (the A* finder at 102c80..1031e0: Free,
  Init, FindPath; callbacks, layout 0x4c) replace FUN_00502c80 / 502cd0 / 502e10. Not a widget: it wants its own
  file when u114 is written. u023 (39fe0, 3a800) also uses it.
- render/Sky.h: `HeadingToDegrees(int)` (heading * 360 / 2^32), next to GetHeadingFromVector.
  battle/BattleShipMotion.cpp has the same as a file static `AngleToDegrees`; switch it when that file is free.
- ui/MapScreen.h: rewritten (route views, path callbacks, map image, labels; ShowMap's parameters named from a
  skim: zoom rounding, inPauseMenu, focusCity; a4 unread). Someone else meanwhile moved MAP_HEIGHT to
  game/GameState.h and added that include: kept.
- buildcheck: ui/MapScreen.h, ui/FxWidgets.h, render/Sky.h; the failures left are EventLog.cpp (core
  consolidation), sailing/MoveShip.cpp and FleetAndLandmarks.cpp (sailing lane in flight), none from these headers.

### For off-limits files (in ui/MapScreen.h's "after consolidation" block)

- GameGlobals.h: `g_heightMap` is read with MOVSX (453b0): `short`, not `unsigned short`; MapRouteStepCost casts
  until then. 4ea008 has two names in the tree: `g_pInterfaceRoot` (platform/MovieAndGamepad.h, used here) and
  `g_pUnkOverlayNode` (menu/IntroScene.h, scene/PirateCaptainEncounter.h); one should go.
- town/Tavern.h (in progress) still declares `int FUN_00444e10`: it is ShowShipRouteOnMap here. Untouched.

### Bugs

Fixed under PIRATES_BUGFIX (NOTES.md 2026-11-13): ShowShipRouteOnMap's `g_cityStats[-1]` reads (centres on the ship
for a missing end) and its 2048-byte copy of g_strBuffer; DrawShipRouteOverlay's `g_ships[-1]` read; DrawCityPrices'
1024-byte copy of g_strBuffer. Left alone: DrawMapImage's first copied row is the one above `top` (bottom-up
bitmap, seek to row height - top); zoom 1 would index the bitmap table at -1.

### Engine / library code

None transcribed. The map image uses NiPixelFormat::PAL8 (3178c8), NiSourceTexture::ms_kDefaultPrefs (3179a4) and
NiSourceTexture's RTTI (327520): names rows in u030.tsv.

### Next in this lane

u031, ShowMap (461c0, 12.5 KB, 3560 instructions): not started. What is known: it news the map's SceneModels
(xMark.dds, mapTownIcon.nif, mapHeartIcon01.nif, mapEdgeMaskLarge.dds, mapEdgeMask.dds, mapPanel.dds, townIcon_0..5
as smart pointers), computes the origin per zoom, LoadMapLabels, on the pause menu page four FxCheckBox filters
(mapLogFilter / mapFrtFilter / mapRmnFilter / mapEcnFilter, ctor 106e60 then vtable FxCheckBox, +0x290 checked) and
ten fixed click regions, then the frame loop: DrawMapImage, per city icons / labels / click regions (labels from
s_mapLabels, the second set at 4722ec for another kind of label), the overlay with a MapView on the stack, the
description of focusCity (GetCityDescription) and DrawCityPrices; on leaving FreeMapImages, the widgets removed and
`delete s_mapRoutes[i]` (~PathFinder calls Free). Read it end to end before writing; it is one function.
