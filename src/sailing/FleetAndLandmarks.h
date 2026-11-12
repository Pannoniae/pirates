#ifndef SAILING_FLEETANDLANDMARKS_H
#define SAILING_FLEETANDLANDMARKS_H

#include "game/GameTypes.h"

class SceneModel;

// Ships near a reef or rock at map cell (xLo, yLo) every eighth tick (every sixteenth for ships outside the fleet,
// staggered by ship): a fleet ship within fleetRange (north-south distances count double) is holed and slowed,
// another ship in view within otherRange turns away when steerAway is set and it is heading for it.
void CheckShipsOnReef(int xLo, int yLo, int fleetRange, int otherRange, bool steerAway);
// The landmarks and decorations of one map cell for this frame: the map legend texts, the treasure-quest sites,
// reefs, rocks and temples, and on land the scenery the landing party walks through. size is the cell's model size
// (a third of it on land); hideLabels leaves out the texts.
void DrawMapCellFeatures(const int* xLo, const int* yLo, int* size, bool hideLabels);
// The flagship enters the port of the city: the arrival save, the town menu, then back to sea facing away from it.
void EnterPort(int cityIndex);
// After a ship moves: whether it is in view of the player (SF_UnkMission2) and its fade in or out, removing ships that
// have been out of view too long or crowd the view; then its model, wake, smoke and flags for this frame.
void DrawMapShip(int shipIndex);
// A ship the player can sail up to: in view, at sea and afloat.
bool IsShipApproachable(int shipIndex);
// Takes the ship out of the player's fleet with its share of the cargo and its crew.
void RemoveShipAndCargoFromFleet(int shipIndex);

// For game/GameTypes.h (after consolidation): a text label the map draws over a map cell (g_mapLegends).
struct MapLegend {
    short xPosLo;
    short yPosLo;
    short angle;  // degrees
    short size;
};

// For game/GameGlobals.h (after consolidation):
extern int g_shipSightRange;            // 325610: a ship comes into view nearer than this - 20, leaves it beyond + 50
extern MapLegend g_mapLegends[11];      // 325620: "@MAPLEGEND" texts
extern int kDue;                        // 4b98d4
extern int g_unkQuestSiteCountdown;     // 4b9978: set to 499 at a treasure-quest site, counts down elsewhere
extern char g_bUnkInShipBattle;         // 4b9990: the reefs act on g_battleShips (FUN_00478410) instead
extern int g_unkReefSound;              // 4c824c: the sound handle of a ship striking a reef
extern SceneModel g_broadsideSmokeModel;  // 4cc6d8
extern SceneModel g_shipDamageSmokeModel; // 4cd5d8
extern SceneModel g_landmarkModels[31]; // 4dc980: by map feature; 4..7 the treasure-quest sites, 30 the breakers
extern int g_unkPortEntryTable[288];    // 477060: cleared when the flagship enters a port
extern char g_bUnkAudioDisabled;        // 4e8eff (town/Tavern.h)
// WorldLabelManager (4c9dd8) is the default Font (render/HudDraw.h), not void*.

// For game/GameTypes.h (after consolidation): SF_UnkMission2 is "in view of the player" (the ship has a model);
// SF_Unknown16 "beyond one and a half times the sight range". ship.field_50 is the ship's fade, -100 (invisible,
// fading in) through 0 (shown) to 100 (invisible, fading out); field_64 / field_66 the two values FUN_004ae850
// gives for its position; field_4E the time of its sailing animation. g_mapFlags' MF_UnkKnownShipwreck (2) is "a reef
// is drawn in this cell" (DrawMapCellFeatures clears and sets it; ChooseSailingDirection avoids such cells).

#endif
