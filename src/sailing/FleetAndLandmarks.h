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
// After a ship moves: whether it is in view of the player (SF_InView) and its fade in or out, removing ships that
// have been out of view too long or crowd the view; then its model, wake, smoke and flags for this frame.
void DrawMapShip(int shipIndex);
// A ship the player can sail up to: in view, at sea and afloat.
bool IsShipApproachable(int shipIndex);
// Takes the ship out of the player's fleet with its share of the cargo and its crew.
void RemoveShipAndCargoFromFleet(int shipIndex);
// The time into the sails' trim animation of the hull kind's model (shipType % SHIP_KINDS) for a ship heading with
// the wind from windFromHeading: eased a sixteenth of the way from timeMs towards the point of sail; with the wind from
// ahead the sails flap at random (and for the flagship at sea g_bSailsLuffing is set). Unchanged while paused.
int GetSailTrimTime(int shipIndex, int shipType, int windFromHeading, int heading, int timeMs);

#endif
