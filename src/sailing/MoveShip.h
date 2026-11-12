#ifndef SAILING_MOVESHIP_H
#define SAILING_MOVESHIP_H

#include "game/GameTypes.h"

// One tick of one ship on the world map: steering, speed and turning, movement, and for ships outside the player's
// fleet the AI (fights, raids, convoys, pirate hunters, arrival in port). Ship 0 also advances the game clock.
void MoveShip(int shipIndex);

// For game/GameGlobals.h (after consolidation):
extern int kTick;                                          // 45a154
extern signed char g_distFromLandMap[135366];              // 32cd80: by map cell, x * 293 + y
extern signed char g_landCountMap[135366];                 // 3b10a0: by map cell, x * 293 + y
extern int g_baseWorldRate;                                // 325604: the world rate the flagship eases towards
extern int g_unkPlayerLandDistance;                        // 32560c
extern int g_worldRate;                                    // 325684: game ticks per 100 calls of MoveShip(0)
extern int g_joystickEnabled;                              // 45a15c
extern int g_unkBadBattleOutcomeTimer;                     // 4b98c4
extern int g_fleetStragglerFlags;                          // 4b98c8: 1, 2: a fleet ship is far behind, farther
extern int g_unkFlagshipMoveFlag;                          // 4b997c
extern int g_nearestShipDistance;                          // 4b9984: of the ship in g_unkShipIndex1
extern int g_unkShipSighted;                               // 4ca9cc
extern int g_worldTextCamera;                              // 4b98d8
extern const char g_unkSailSurfaceTypes[];                 // 325618: the surface types the flagship cannot sail on

// For game/GameTypes.h (after consolidation): in ship, field_50 counts up from the frame time once a trader is
// near its port (at 100 the ship is removed), field_52 is the ship the AI last chose to watch (nearest, or the
// player), field_54 the nearest city, field_5E the broadside countdown of a ship in a fight; SF_Unknown5 is "in a
// fight" and SF_Unkown6 "started it", unkBattlingShip the opponent (-1 for a city being raided).

#endif
