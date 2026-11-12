# Lane: town (handoff)

The town's people and places: the tavern, the governor and the leaders, the merchant, the shipwright, the town
scene. u003 (`src/town/TownGossip`, the tavern's helpers and the bartender's gossip) was written in wave 2 without
a handoff; its source and header are the reference for the tavern's slots and commands.

## u004 `src/town/Tavern` (2026-11-13, wave 3)

**State:** 1 function claimed, open (0 identical / 0 match / 0 inlined / 1 open / 0 not written).

- `VisitTavern` (6f60, 13930 bytes, the whole unit): open, sim 0.386, 3697 / 3710 instructions. Every difference
  read and explained, none behavioural that I know of:
  - `-OutputSoundRemarksF`, `-INT_008ecd78`: the original inlines `FUN_00489130` (stop a sound: audio-manager ready
    check, else a 0x1f command); ours calls it (`StopDialogSounds`).
  - `+GetRoughDistanceBetweenCities` (inlined twice in the original: treasure fleet, pirate hideout),
    `+VillainKind`, `+PostTavernMusic` (file-static helpers the original has inline), `+1AudioCommand` (ours calls
    the compiler's `~AudioCommand`; the original's is inline).
  - consts `+0x28000 +0x190 +0xffffdfff +0xfffffdff +0x27c +0x292`: the original has the same values as memory-
    operand immediates or LEA displacements, which the gate does not list; `+0x1170`: cl unrolled the
    treasure-fleet flag loop by 4.

**Edges:** the dispatch range is right: 6f60..a5c9 is one function, nothing else in it. The duel's options object
is destroyed by the compiler-generated `~DuelOptions` at a610 (u005's range, first function there).

**What it is:** the tavern loop. Each turn: click regions for the four people and the door, the evening's news
from the last log event, `ChooseTavernPerson`, then the bartender (gossip, a delivery mission's ship, the villain
hiding in the back and the duel with him, villains on their way or seen), the barmaid (eight rumours in a
`rand() % 8` loop, or the captain of the guard and his duel), the recruits, the mysterious traveler (treasure map
pieces, a city's details, the family news that starts the Raymondo quest, the trinket seller), or the door.
Both duels can end the visit (prison or a lost duel with the captain).

**Header changes outside town/Tavern.h:**
- `town/TownScene.h`: `FUN_00488d90`'s a4 / a5 are ints (pushed 1 and -1; u002's `proto` row said so).
- `ui/MessageBox.h`: the two `stringint_map*` parameters to `void*` (raced with another worker making the same
  fix; their comment is the one there).
- `duel/Duel.h`: `#include "core/String.h"` (u012 / u010 added `DuelOptions` at the same time; I use theirs).
- `pirates.vcxproj`: `src\town\Tavern.cpp`.
- buildcheck town/Tavern.h, town/TownScene.h: the failures (GameState, MonthlyUpdate, SaveGame, TownGossip ...)
  are the consolidation's in-flight renames (`struct1_setF`, `stringp::pssStr`, `UnkCameraController` now in
  render/Wake.h); none names a declaration of mine.

**For the consolidation (blocks in town/Tavern.h):**
- `FUN_00406f60()` stays declared for game/GameState.cpp, which calls the tavern without the city; it must call
  `VisitTavern(cityIndex)` (54a0 pushes ESI, the city). TODO(handoff) on the line.
- `FUN_00444e10(const char* caption, int shipIndex, int mode)`: u029's StatusScreen.h dropped it; it is the ship
  card (text EAX, ship ECX, one stack argument).
- `SortTopPirates()`: scene/PirateCaptainEncounter.h and quest/VillainQuests.h both declare `g_topPiratePortraits`
  (4d4658 `SceneModel[10]` vs 325574 `const char*[10]`) and cannot be included together; one must be renamed.
- Globals for game/GameGlobals.h: the screen stack, the tavern cursor and recruit result, the town scene's text /
  animation / camera model, three sound handles, `g_unkTownSceneArg`, `g_unkSceneWaitMode`,
  `g_unkMessageBoxAnchor`, `g_bUnkAudioDisabled`.
- File statics that duplicate helpers elsewhere: `TavernRandomBelow` (GameState `RandomBelow`, CityEconomy
  `CityRandomBelow`), `TavernPushScreen` / `TavernPopScreen` (menu/IntroScene.h `PushScreenState`, CityQueries,
  GameState; mine also sets the camera controller's mode 10, which every pop here does), `DuelSceneModel`
  (TownGossip's `TavernSceneModel`).
- Casts left because changing the provisional header would break written files: `UnkPlaySound1`'s first argument
  is a sound handle pointer (passed as `(int)&g_unkDialogSound1`; CityQueries passes `(int)` too); the message
  box's idle callback is `void*` (`(void*)FUN_00484bd0`, as everywhere).
- `DuelOptions` (duel/Duel.h, u010 / u012): from the tavern, +0x0C (`villain`) holds the mission type
  (MT_ApprehendCriminal / MT_DefeatRaymondo / MT_DefeatMontalban), +0x10 (`unk10`) the special item the criminal
  offers, +0x14 (`unk14`) is read back after a won duel (1: the bribe was taken), +0x18 (`unk18`) the city.

**Engine / library code in the range:** none.

**Bugs fixed:** none. **Oddities left alone:**
- A criminal's initial: the text's `@CHAR` is `missionIndex % 26 + 'A'`, the "on his way here" log event's arg3
  is `villainShip % 26 + 'A'`, the other two log events (and TownGossip's) pass 0. The log shows a different
  letter (or none) than the bartender said. Not clearly one intent, so not fixed.
- The barmaid's pirate-hideout rumour sets the ship to describe back to -1.
- The traveler's news picks up to 100 random cities; if all are known or invisible it tells about the last one.
- The trinket price `(GetCityProsperity / 10 + 5) * (difficulty + 2) * 50`, x3 for the second level.
- "a eager band" is in the shipped text.

**Names unsure:** the animation and picture enums, and every `g_unk*` above (checks/provisional_names.tsv).

**Next in this lane:** u005 `town/TownLeaders` starts with a610, which is `~DuelOptions` (compiler-generated: give
it a names row, do not transcribe it). TownGossip.cpp must move to `g_struct1.SetText` / `AppendText` (it calls
the removed `struct1_setF` / `struct1_appendF`).

## u005 `src/town/TownLeaders` (2026-11-13, wave 3)

**State:** 6 claimed: 0 identical / 2 match / 2 inlined / 2 open / 1 not written (`SpeakToLeader`). a610 is
`~DuelOptions` (u004's names row; not transcribed).

- `ReceiveGiftFromDaughter` (be00): open, 670/670 instructions, only inlining: the original inlines
  `GetClosestCityMission(-1, ...)` (the `-g_cityLocations` is its loop end) and, once, `StopTownDialogSounds` (the
  three FUN_00489130 and their handles).
- `SpeakToPirateCaptain` (a670): open, only inlining: the original inlines `FUN_004a2080` (the music start: the
  AudioCommand copy and post, `-0xbf800000`, `INT_008ed510`, `g_bUnkAudioDisabled`) and `GetRoughDistanceBetweenCities`;
  cl unrolls the 9-pirate loop (the `g_topPirates+..` items; `-g_oldEventLog` is its end address).
- `SpeakToLeader` (c730): **not written.** It does not end at d3f5: Ghidra cut it into u006's 13 "functions"
  (d400..fde5 are its continuation, reached by jumps; dd82 calls `ReceiveGiftFromDaughter`). After dispatching to the
  four leaders here (city type 4 / 7, nation 6 / 5, nothing for other nations above 3) the whole of c730..fde5 (about
  14 KB) is the governor's visit: the daughter's return from Mendoza, the wars and treaties, the nearest enemy city,
  letters of marque, promotions, the daughter. It is unit u006 (`town/Governor`) plus d3f5 bytes of mine; the
  declaration stays in town/TownLeaders.h with a TODO. Write it as one unit with `build/prep/u005` (c730..d3f5) and
  `build/prep/u006`.

**What it is:** each leader is seen once until CF_VisitedRecently is cleared; an offer picks among the nearest
colony of each colonial nation within 154 that has a port (`ListNearbyColonies`). The pirate captain (the haven's
top pirate, or the first mate): a raid (`MT_PiratesAttackTown`) or the rank taunt. The mayor: a new governor for the
poorest city of the nation among the 44 major ones (escorted through an enemy's waters), or seedlings. The abbot:
the Raymondo news, refugees, or amnesty where the nearest city's nation has a price on the player's head. The chief:
a war-canoe raid. The daughter: relative news, Montalban or a lost-city map (beauty 2), scoreLevel + 1 special items
(beauty 1, or 2 falling through), or a criminal and his reward (beauty 0, or when items run out).

**Header changes outside town/TownLeaders.h:**
- `town/TownScene.h`: `FUN_004890c0(int* sound)` (posts command 0x1e; no .cpp called it); the `UnkPlaySound1` int
  forwarder's TODO now names CityQueries.cpp (Tavern.cpp passes pointers).
- `scene/PirateCaptainEncounter.h`: `PIRATE_CAPTAIN_ANIM_SPEAK = 1`; `TOP_PIRATE_COUNT` moved here from
  PirateCaptainEncounter.cpp and Tavern.cpp (both defined it: a unity-build clash).
- `ui/MessageBox.h`: `eMessagePicture` (`PIC_*`, was Tavern.cpp's `eTavernPicture`; + `PIC_MONTALBAN` 657);
  `FUN_0042f7d0(int picture, int a2)`.
- `quest/TreasureMaps.h`: `MAP_QUEST_MISSING_PIECES` (was Tavern.cpp's).
- `quest/DeliveryMissions.h`: `FUN_0044ea50` returns `eNation` (a random nation at war with the argument).
- `ui/MapScreen.h`: dropped its `MAP_HEIGHT` (game/GameState.h has it now; Tavern.cpp includes both), includes
  game/GameState.h.
- `town/Tavern.h` / `Tavern.cpp`: the screen push / pop use GameState.h's `PushScreenState` / `PopScreenState`
  (`TavernPopScreen` keeps the camera mode); dropped the `SortTopPirates` and `g_screen*` stand-ins (it includes
  scene/PirateCaptainEncounter.h now that the portrait names no longer clash); `UnkPlaySound1(&g_unkDialogSound1, ...)`.
  Gate unchanged (the same open list as u004's).
- `pirates.vcxproj`: `src\town\TownLeaders.cpp`.
- buildcheck: town/TownLeaders.h, town/Tavern.h, scene/PirateCaptainEncounter.h, quest/TreasureMaps.h,
  quest/DeliveryMissions.h, ui/MapScreen.h pass; town/TownScene.h and ui/MessageBox.h fail only in
  game/SaveGame.cpp (consolidation in flight) and sailing/MoveShip.cpp (`FUN_00466f00` etc., in progress).

**For the consolidation (block in town/TownLeaders.h):** `g_leaderSceneAnimation` (322734), `g_unkDialogSound3`
(4c733c), `g_unkDialogSound4` (4c7340) for GameGlobals.h; `StopTownDialogSounds()` (a8020; Ghidra calls it a folded
EARS symbol) for audio/TimeOfDayAudio.h. Still from town/Tavern.h's block: `g_unkMessageBoxAnchor`,
`g_unkSceneWaitMode`, `FUN_00444e10`. The boxes' callbacks are still passed as `(void*)` (MessageBox.h's type).

**Engine / library code in the range:** none (a610 is compiler-generated).

**Bugs fixed:** none. **Oddities left alone:**
- Pirate captain: with no colony in reach the "My men have gambled away..." text is set and never shown; the scene
  opens and closes.
- Pirate captain: the stolen-treasure line replaces the rank line (SetText), the next line is appended to it.
- Daughter: scoreLevel is clamped to 9 for the item count, so 10 different items are wanted from 8 kinds; from
  scoreLevel 8 (and whenever fewer kinds are left below level 2) the item offer always gives way to the criminal.
- Daughter: anything but "What else have you got?" (Escape too) takes the item shown.
- Mayor: `DescribeNearbyDeliveryMission`'s text is overwritten unread.

**Names unsure:** `DrawLeaderScene`, `g_leaderSceneAnimation`, the leader and daughter animation enums,
`g_unkDialogSound3/4`, `StopTownDialogSounds`, `PIRATE_CAPTAIN_ANIM_SPEAK`, `PIC_MONTALBAN`
(checks/provisional_names.tsv). FUN_00486990 / FUN_00487850 (begin / end of the leader's scene) and FUN_004874e0
(draw it) are u060's and left as FUN.

**Next in this lane:** `SpeakToLeader` + u006 as one unit (above). `build/prep/u005/disasm_u005.py rva:len` is a
capstone dump of the GOG exe for callees outside the corpus.
