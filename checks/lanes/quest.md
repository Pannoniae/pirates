# Lane: quest (handoff)

Missions, villain quests, treasure maps, delivery missions: the game's quest data (g_missions, g_villainQuests,
g_mapQuests, g_deliveryMissions) and the screens that show it.

## u032 quest/VillainQuests, 2026-11-13 (wave 3)

State: 10 claimed (0 identical, 7 match, 0 inlined, 3 open); 1 function of the range not written (49320, below).

Open:
- `ShowVillainQuestSummary` (4a710): open only on inlining. The original inlines TurnOnWorldLights /
  TurnOffWorldLights in the lights pop (`-AttachAffectedNode -DetachAffectedNode -INT_008c97c0/4`); ours calls them
  through battle/BattleSetup.h's PopWorldLights (`+FUN_00481100` is TurnOffWorldLights, unnamed in the names files).
- `ShowDefeatedTopPirateAnimation` (4b8a0): open only on inlining: the original inlines GetInputWithMap1("Duel")
  (sprintf "%s_%03X" + g_inputMap1 lookup, with NiTMap::GetAt inlined too); ours calls it.
- `SummarizeVillainQuest` (4a3b0): same code; the `+0x...0505` "constants" are our jump table's index bytes, which
  the gate reads as constants. The cases are in the original's layout order (41 before 40).

Edges: the dispatch range 49320..4bf2f. 49320 (FUN_00449320, 110 bytes) is ShowMap's cleanup (u031): it resets a
smart pointer at 4dc920, the first field of three 16-byte records at 4dc924, and deletes the object at 472bc4
without a reference count. It belongs in ui/MapScreen.cpp, which u029 is writing now: not written. 497d0..4a3b0
is one function (GetVillainQuestInfo, 3050 bytes); the corpus cut it at 49970 / 49b60 and had only the start of
its switch: the rest was disassembled from the image with capstone (build/scratch/u032_dis.py).
ShowDefeatedTopPirateAnimation (4b8a0) is a top-pirate screen rather than a villain quest one; kept here.

Header changes outside quest/VillainQuests.h (all provisional headers, no unit writing them):
- render/EffectManager.h: SceneModel gets `m_pParent` (+0x18), `m_shipOptions` (+0x3c), `m_bUnk4c` (+0x4c),
  members Clone (bb500), SetHullDamage (bcac0), SetSailDamage (bca60), SetCopperPlating (bc740), FUN_004bc950,
  inline SetUnk4c (bcd00); the free FUN_004bb500 is gone; FUN_004bbb80 typed (z, x, y, SceneModel*, three angles,
  size, animation, timeMs) and returns the model (callers chain ->SetAnimationTime).
- render/ShipModelSetup.h: bc740 bc950 bca60 bcac0 bcd00 removed (now SceneModel members); FUN_004bc7e0 typed
  (model, nation code, char, char).
- render/BackgroundObjects.h: FUN_004c2810 -> SetAlphaTestReference(NiAVObject*, unsigned char).
- render/HudDraw.h: `eHudTextAlign` (HUD_ALIGN_LEFT 1, RIGHT 2, CENTRED 4); the written files' file-static
  HUD_TEXT_* copies should become these.
- battle/BattleSetup.h: inline PushWorldLightsOn beside PushWorldLightsOff.
buildcheck: no failure involves these; the failing files fail on the core consolidation (struct1_*,
string_setLength) and on input/Input.cpp in progress.

For the lead (after consolidation), in quest/VillainQuests.h's block: g_screenId / g_screenDepth / g_screenStack,
WorldLabelManager, g_pCurrentFont, g_menuSelectSound / g_menuHighlightSound, g_bUnkSceneLightsAttached,
g_nationCodes (also in battle/BattleShipMotion.h), g_topPiratePortraitNames (325574, char*[10] of
"Portrait_*.dds" names: renamed from g_topPiratePortraits so scene/PirateCaptainEncounter.h's 4d4658 keeps its
name), g_f4DepthsDefault / g_f4DepthsOverlay, g_shipTypeModels[9] (4cba18), g_upgradeIconModels[8] (4d74d8). Also
GetShipHudModelPose (e0390, u100's; render/Wake.h no longer declares it) is declared there.

Forwarder: `FUN_0044a670` -> ScaleToRange in quest/VillainQuests.h, `TODO(handoff): remove when
ui/StatusScreen.cpp is updated`. Signatures changed: GetRoundedDistance returns int; SummarizeVillainQuest and
ShowVillainQuestSummary return void (the original leaves EAX as garbage); FUN_0044a4e0 -> CreateVillainModel.

Bugs fixed under PIRATES_BUGFIX (NOTES.md, 2026-11-13): GetClosestVillainQuestInfo divides a city's lo position by
a million (distance from the map corner); ShowVillainQuestSummary reads g_cityStats[-1] when no city is known.
Left alone: AddVillainQuest fills the new slot with -1 by memset first; UpdateVillainQuestInfo tests targetShip > 0
twice; GetVillainQuestInfo's ShipUpgradeKnown hint reads g_ships[targetShip] without the targetShip > 0 test the
ShipNameKnown hint has (only reached after that hint was given, so harmless in practice).

Names unsure: in checks/provisional_names.tsv (SceneModel's new members, GetShipHudModelPose, the f4Depths pair,
the model arrays). 4ea008 is g_pInterfaceRoot (platform/MovieAndGamepad.h) = menu/IntroScene.h's
g_pUnkOverlayNode; 46c360 has two names (Input.h g_unkMouseInput, MovieAndGamepad.h g_mouseModeAux).

Next in this lane: u033 quest/Missions (CreateRaymondoQuest, GiveMontalbanMission call AddVillainQuest /
UpdateVillainQuestInfo). Text formatter calls: g_struct1.SetText / AppendText with stringp records by value
(g_playerName for @PCNAME, g_cityNames[i], g_evilNames / g_criminalNames / g_topPirateNames); villain ranges
V_Mendoza.. evil, V_Chatterly.. criminal, else top pirate.

## u033 quest/Missions, 2026-11-13 (wave 3)

State: 9 claimed (0 identical, 3 match, 2 inlined, 4 open); nothing of the range left unwritten.

Open:
- `CreateMendozaQuest` (4bfe0, was FUN_0044bfe0), `CreateRaymondoQuest` (4c280), `GiveMontalbanMission` (4c4a0):
  `+0x2400` only: the original ORs the ship flags in memory (`OR [EAX+g_ships.flags],0x2400`), ours loads, ORs and
  stores (the enum needs the `(eShipFlags)(flags | ...)` form). Mendoza also `+GetRandomDuelingSkill`: the original
  inlines GetRandomDuelingSkill(false) (rand() % 6 through the six-entry table).
- `HandleMissionOutcome` (4d2e0): `-UnkOnDesertIsland +MaroonOnDesertIsland` is u035's rename in flight (its names
  row has not landed); `+0x800000` is the TEST of SF_UnkShipDescribedHasDeliveryMission in register vs memory form.
  Ours has one SetText more: the original shares one call site for the three "The evil ... emerges" lines. Same calls
  in the same order otherwise (checked from --diff).

Edges: the range 4bf30..4e9e3 is one group (mission table, villain-quest starters, mission outcome), no foreign
code in it. GetClosestCityMission(-1, ...) is the "find the mission of this type" loop the three villain starters
inline. The fallback start city of a delivery ship is C_Europe2.

Header changes outside quest/Missions.h: none. buildcheck quest/Missions.h: 8 files, the 2 failures (SaveGame,
MoveShip) are the core consolidation and other units' missing names, not this header.

For the lead (after consolidation), in quest/Missions.h's block: cityStats::populationLevel is unsigned char (MOVZX
divisions; HandleMissionOutcome and MonthlyUpdate cast it); mission::field_10 is the mission's start time;
CityQueries' file-static ApplyAttackDiplomacy is the same block HandleMissionOutcome inlines for a governor's ship
sunk (written out in Missions.cpp for now; one shared definition should replace both); duel/Duel.h's DuelOptions
constructor should not store unk18 (HandleMissionOutcome's options get only the strings, villain 0, unk1C false),
and DuelOptions::villain holds the mission's eMissionType, not an eVillain.

Bugs fixed under PIRATES_BUGFIX (NOTES.md, 2026-11-13): HandleMissionOutcome, Mendoza beaten at sea: the "held
hostage in the forecastle" sentence is overwritten by a second SetText; the fix appends (as the tavern's copy does).
Left alone: DescribeNearbyDeliveryMission's invasion news passes the delivery's ship index as @NATIONALITY (needs
SpawnDeliveryMission to know what the fix is); HandleMissionOutcome maps a mission city of -1 to 0 and later tests
it against -1 (dead); a lost duel with a villain returns before the mission is freed (the villain stays at large,
probably deliberate); CreateMendozaQuest starts a second Mendoza mission when the one on is another city's;
AppendShipMissionDescription's criminal branch is only reached for villain mission types 40..42 (criminal missions,
MT_ApprehendCriminal, print "quest"); Duel gets the mission's ship index as its pirateCaptain argument;
FUN_004a3f10 is called with 0 for its second parameter (u042: probably not a parameter; audio/AudioControl.h is the
audio lane's).

Names: CreateMendozaQuest (checks/names/u033.tsv). Constants named in the file only.

Next in this lane: u034 quest/DeliveryMissions (SpawnDeliveryMission 4eb10 and what follows; FUN_0044ea50, used by
MonthlyUpdate to pick an invasion's attacker). Settle there what an invasion's delivery `ship` holds and fix the
@NATIONALITY argument above if it is a bug. GetRoughDistanceFromComponents and GetClosestCityMission are inlined
all over this lane: call them.

## u034 quest/DeliveryMissions, 2026-11-13 (wave 3)

State: 3 claimed (0 identical, 1 match, 0 inlined, 2 open); 2 functions of the range not written (not this unit's).

Open:
- `PickNationAtWarWith` (4ea50, was FUN_0044ea50): open only on inlining: the original inlines rand1 (`-rand
  +rand1`); otherwise instruction for instruction.
- `SpawnDeliveryMission` (4eb10): `+rand1` the same (five inlined rand1s); `+0xfffffffc` is cl folding the hunters'
  `(direction ^ DIR_S) << 29` into `XOR -4` (the same bits after the shift; the original has `XOR 4`); `+0xffff` is
  the nameIndex store, counted on our side only because the original addresses g_ships absolutely. Calls and stores
  in the original's order (checked with --diff).
- `PlaceShipAtSea` (4ea90, was UnkPlaceShipNear): match.

Edges: 4ea50..4f14f is the delivery spawn. The rest of the range is two cutscenes, not quest code:
- 4f150 `FUN_0044f150(cityIndex, model, model)`: the wedding (wed_background.nif, wed_abbott.kfm,
  wed_swords_petals.kfm, fx_fountain_splashes.nif, wed_cam.kfm; when either model is not passed it makes both: the
  player from pc_govm.kfm with DressPlayerModel, the other from FUN_00482ca0(0), and releases them after). Callers: town/Governor (u006), ui/CareerScreen (u028),
  ui/RetirementScreen (u038).
- 4fa40 `FUN_0044fa40(playerModel)`: the lost city (pc_lost_city.kfm, firstmate_lost_city.kfm, lost_city.nif,
  cam_lost_city.kfm, "shadow_01"). Callers: u028, u038, scene/RescueAndRewards (u041).
Both belong in the scene lane (its handoff lists the marriage scene); scene/ was in progress, so not written here.
They are still declared in quest/DeliveryMissions.h for their callers. Note: decomp.c's FUN_0044fa40 tail (four
releases of local_110, `unaff_ESI`) is the decompiler losing track: read it from asm.txt.

Settled (NOTES.md 2026-11-13, u034): **g_deliveryMissions is never filled.** No code in either compile writes a
type other than -1 or any targetCity (scan of the image for the table's addresses: build/scratch/u034_rawscan.py).
SpawnDeliveryMission fills g_missions only. So DescribeNearbyDeliveryMission's invasion @NATIONALITY (`delivery.ship`)
is unreachable, and since nothing stores the invader's nation in the entry (and `ship` may be -1 for an invasion),
the fix would be invented: left alone. Every other reader takes `ship` as a ship index.

Header changes outside quest/DeliveryMissions.h: none. buildcheck quest/DeliveryMissions.h: 4 files, 0 fail.
Forwarder: `FUN_0044ea50` -> PickNationAtWarWith in quest/DeliveryMissions.h, `TODO(handoff): remove when
town/TownLeaders.cpp and game/MonthlyUpdate.cpp are updated`. `targetNation` renamed `hunterNation`: the ships it
spawns are privateers (CAR_Privateer) of that nation whose targetShip is the delivery ship, placed off the target
city facing back along the route, 1 + g_difficulty / 2 of them; none for a peace proposal.

Bugs fixed: none. Left alone: the random upgrades are `+=` rather than `|=` (a bit drawn twice carries; NOTES).
For the lead: nothing for off-limits files. GetDirectionFromVector takes x in ESI, y in EAX: render/Sky.h's order
is right (sneak/SneakSupport.cpp calls it (dy, dx), unchecked).

Names: PickNationAtWarWith, PlaceShipAtSea (checks/names/u034.tsv); constants named in the file.
