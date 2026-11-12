# Lane: sailing (handoff)

The world map: ships moving and turning, their AI, the fleet, the flagship's landfall, the overworld HUD.

## u047 sailing/MoveShip, 2026-11-13

State: 1 function, open (behaviour read against the asm end to end). No function left unwritten.

- `MoveShip` (67f90): every callee and global matches. Open on constants only, all read and explained: the original
  tests `GF_Unknown28` with `test ebx, 0x10000000` where cl 13.10 alone shifts; it stores the joystick rudder as
  16-bit immediates (`0xffff`, `0xfffe`) where ours keeps -2 in a register; `0x4c4b40` (5000000, the chase range) is
  read by the gate as an address on the original's side (`-c4b40`); `DAT_008610ec` is our city loop's end pointer
  (`&g_cityStats[44].yPosLo`) where the original counts. The original is one body with gotos to a shared clock
  tail; ours has the clock in `AdvanceWorldTime` (forceinline, two call sites) and the flagship's land check as a
  `blocked` flag: same paths, same order of calls.

Edges: the unit is exactly the one function; nothing of another subsystem in the range, no engine code.

Header changes outside the unit (buildcheck run; every failure it shows is the core consolidation in flight, none
from these):
- `game/CrewAllocation.h`: `FUN_0045b740` -> `void SendShipToNearestPort(int shipIndex)` (body: returning flag, start
  city = GetCityNearShip; MoveShip calls it three times and inlines it three more); `FUN_0045cab0()` takes a `char` (MoveShip pushes 1,
  the body reads it).
- `sailing/OverworldHud.h`: `FUN_004750c0` -> `ChooseSailingDirection(heading, shipIndex, destXLo, destYLo, xLo, yLo)`
  (heading in EAX).
- `render/HudDraw.h`: `DrawWorldText(const char* text, unsigned colour, x, y, height, unk4, tilt, camera, fade, unk8,
  void* labelManager)`: text in ECX, colour in EAX, nine stack arguments (was ten ints, fastcall).
- `ui/MessageBox.h`: the two `stringint_map*` parameters are `void*` (the type is gone from GameTypes.h; they are
  NiTMap template code, not called from game code).
- `input/Input.h`: I renamed FUN_0042d460 to `IsInputActive`; the input worker rewrote the header meanwhile with the
  same name, and `UnkGetGamepadInput` became `GetInputAxis`. MoveShip calls `GetInputAxis` directly, so the
  `UnkGetGamepadInput` forwarder there is no longer needed by this unit.

For the lead (after consolidation), in `sailing/MoveShip.h`:
- "For game/GameGlobals.h" block: `kTick`, `g_distFromLandMap`, `g_landCountMap` (signed char: the code compares it
  signed; ShipSpawn.cpp declares it `unsigned char` locally), `g_baseWorldRate`, `g_unkPlayerLandDistance`,
  `g_worldRate`, `g_joystickEnabled`, `g_unkBadBattleOutcomeTimer`, `g_fleetStragglerFlags`,
  `g_unkFlagshipMoveFlag`, `g_nearestShipDistance`, `g_unkShipSighted`, `g_worldTextCamera`,
  `g_unkSailSurfaceTypes`, with rvas.
- "For game/GameTypes.h": what ship.field_50 / 52 / 54 / 5E, SF_Unknown5 / SF_Unkown6 and unkBattlingShip are.
- `g_pUnkCameraController` (32cd78) is declared `LandscapeManager*` in battle/BattleShipMotion.h (what MoveShip uses:
  it calls `GetGroundHeight` / `IsSurfaceTypeAt` on it) but `UnkCameraController*` in land/LandBattle.h,
  render/Wake.h, town/Tavern.h: one of them has to win.
- names rows in `checks/names/u047.tsv` for e7510 `GetGroundHeight`, e7760 `IsSurfaceTypeAt` and 2d500
  `GetInputAxis` use the names other workers' headers already give; added so the gate resolves them.
- ship stock: `town.shopGoods[1..5] += food, goods, luxuries, spice, sugar` in that field order; ShipSpawn indexes
  the stock by eGoodType (Luxuries = 2, Goods = 3), so normalShipStock's `goods` / `luxuries` names look swapped
  against the enum.

No PIRATES_BUGFIX. Oddities left alone:
- The fleeing trader passes the compass direction (0-7) it flees in as ChooseSailingDirection's heading argument,
  which wants a binary angle (it becomes direction 0). Looks like a bug, but the argument is only a preference.
- A top pirate that sails off the map rolls `rand() % 44` until it equals the city GetClosestCity gives for the
  player's cell; if that city is 44 or above the loop never ends.
- The nearest-city scan covers cities 0..43 and adds the destination only when it is above 44 (city 44 is never a
  candidate); the raider's settlement capture also uses `> 44`. Consistent, so left.
- `if (direction == DIR_E) targetHeading = direction` (a no-op), createdTime stored twice, a fleet max-handling loop
  whose result is never used, privateer returns home on `hull >= 50 || sail > 50`, a pirate hunter is called off by
  the player's flagship's hull damage (pemf noted this too), a raider's bombardment adds 50 to the city's anger at
  the player.

Names I am unsure of (in checks/provisional_names.tsv): `ChooseSailingDirection`, `SendShipToNearestPort`,
`g_worldRate`, `g_baseWorldRate`, `g_unkPlayerLandDistance`, `g_fleetStragglerFlags`, `g_nearestShipDistance`,
`g_joystickEnabled`, `g_unkSailSurfaceTypes`, DrawWorldText's parameter names.

Next in this lane: u046 sailing/FleetAndLandmarks (FUN_00467430 runs right after every move, FUN_00467db0 picks the
HUD's nearest ship, FUN_00466f00 enters a port) and u052 sailing/OverworldHud (ChooseSailingDirection, the pathing
every AI ship uses; FUN_00475850 decides whether the flagship can land).

## u046 sailing/FleetAndLandmarks, 2026-11-13

State: 6 functions: 1 match, 1 inlined, 4 open (all read against the asm end to end; calls, order and arguments
match). None unwritten.

- `RemoveShipAndCargoFromFleet` (67df0): match.
- `CheckShipsOnReef` (65b40): inlined (GetRoughDistanceFromComponents).
- `DrawMapCellFeatures` (65db0): open on GetRoughDistanceFromComponents (inlined in the original) and the switch's
  `-16` base (the original's jump table is laid out differently). Every call and its arguments match in order.
- `EnterPort` (66f00): open: FindActivePirateHunter and GetRoughDistanceFromComponents inlined in the original; our
  AudioCommand's String destructor (operator delete) that the original optimised away; constants differ only in
  addressing (`and [mem], imm` against `and reg, imm`).
- `DrawMapShip` (67430): open: Sign and GetRoughDistanceFromComponents inlined in the original; the rest is the
  gate reading `test [ebp + 0x814350], imm` (global plus offset) against our register-based field accesses, and
  `test ebx, 0x10000000` against our shift.
- `IsShipApproachable` (67db0): open on `cmp word, -1` against our 32-bit -1 compare only.

Edges: the range is exactly the unit (the flagship's ship model, port entry and the map cell drawing that u045
SailingHudText calls; no engine code). In other units: cce40 (u091, pedia/PediaScreen.h's `SetViewFrustum`) is
NiCamera::SetViewFrustum, an engine inline the image has out of line; EnterPort calls the SDK member.

Header changes outside the unit (buildcheck run on each; the only failure, `FUN_004d3c60` in
platform/MovieAndGamepad.cpp, comes from another lane's header change, not these):
- `render/EffectManager.h`: `FUN_004bbc10` returns the `SceneModel*` it placed; new SceneModel members
  `SetCottonSails` (bc790), `SetPennant` (bc250), `SetSailSpread` (bcb60); `SetZRotation` (bcd30) and `SetOpacity`
  (c2200) are the scene lane's names, written at the same time (we raced on the file; check it reads right).
  `render/ShipModelSetup.h`: the free bc790 / bcb60 / bcd30 declarations replaced by the member note.
- `render/HudDraw.h`: `class Font` (+0x10 `m_scale`), WorldLabelManager's type; `RefreshPlayerSkin(SceneModel*)`
  (the model in EDI).
- `battle/BattleReset.h`: `FUN_0045a120(int shipIndex)`; 5a940 `UpdateShipWake(SceneModel*, a2, shipIndex,
  timeMs)`; 5aa10 `SceneModel* GetShipModel(shipType, shipIndex, assign)` (type in EAX).
- `game/CrewAllocation.h`: `FUN_0045b770(shipIndex, shipKind (type % 9), windFromHeading, heading, a5)`, returns
  the new field_4E.
- `town/TownScene.h`: `OutputSoundRemarksF(int level, const char* format, ...)` (the level is in EAX, like
  OutputMainRemarksF).
- `sailing/MoveShip.cpp`: FUN_00466f00 / 67430 / 67db0 renamed to EnterPort / DrawMapShip / IsShipApproachable.

For the lead (after consolidation), in `sailing/FleetAndLandmarks.h`:
- "For game/GameGlobals.h": `g_shipSightRange` 325610, `g_mapLegends` 325620 (type `MapLegend`, for GameTypes.h),
  `kDue` 4b98d4, `g_unkQuestSiteCountdown` 4b9978, `g_bUnkInShipBattle` 4b9990, `g_unkReefSound` 4c824c,
  `g_broadsideSmokeModel` 4cc6d8, `g_shipDamageSmokeModel` 4cd5d8, `g_landmarkModels[31]` 4dc980,
  `g_unkPortEntryTable[288]` 477060, `g_bUnkAudioDisabled` 4e8eff (as town/Tavern.h has it).
- `WorldLabelManager` (4c9dd8) should be `Font*`: DrawMapCellFeatures sets its scale through a `static_cast` marked
  `TODO(u046)` until GameGlobals.h changes.
- "For game/GameTypes.h": SF_UnkMission2 is "in view of the player", SF_Unknown16 "beyond 1.5 sight ranges",
  ship.field_50 the fade (-100 fading in .. 0 shown .. 100 fading out; MoveShip's arrival code starts the fade-out),
  field_4E the sailing-animation time; g_mapFlags bit 2 (MF_UnkKnownShipwreck) is "a reef is drawn here".
- 4cac38 is now GameGlobals' `g_framesToSkip`; EnterPort increments it when the town menu returns false.

Bugs fixed under PIRATES_BUGFIX (both in MoveShip.cpp; NOTES.md 2026-11-13):
- the top pirate off the map: the `rand() % 44` loop ends: the original rolls when the nearest port is 0..43, the
  port itself when it is 44 or above, one roll of any major city when GetClosestCity finds none (-1, which is the
  only hanging case reachable with the all-nations mask, as GetClosestCity then scans 0..43 only).
- the fleeing trader passes `direction << 29` to ChooseSailingDirection (750c0 converts its first argument as a
  heading, so the 0-7 direction always read as north).
Left alone: the `> 44` city tests (the same `> MAJOR_CITY_COUNT` is in ShipSpawn and CityEconomy; may be a
convention); the land scenery placed by position draws `g_landmarkModels[g_featureMap[cell]]` (model 0) for features
19/20/21/24/26/27 while the trees and geysers use fixed models; the 8-neighbour land-count minimum computed and never
used in the named-landmark case; `g_cities[0].daughterBeauty` as the reef layout seed (a random int per game, so it
works as one); `@NUM` set then overwritten by the `@TREASURE` text; WorldPtToScreenPt's result unused.

Names I am unsure of: in checks/provisional_names.tsv (DrawMapShip, IsShipApproachable, CheckShipsOnReef,
DrawMapCellFeatures, GetShipModel, UpdateShipWake, SetPennant, SetSailSpread, and the globals above).

Next in this lane: u052 sailing/OverworldHud (ChooseSailingDirection, FindActivePirateHunter, FUN_00475850) and
u045 sailing/SailingHudText (63cd0, the caller of DrawMapCellFeatures and EnterPort; its cell loop passes the
cell and size by pointer).
