// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef GAME_CREWALLOCATION_H
#define GAME_CREWALLOCATION_H

#include "game/GameTypes.h"

int GetCityNearShip(int shipIndex);
void SendShipToNearestPort(int shipIndex);
// shipKind is the ship type % 9 (the model kind); returns the ship's new sailing-animation time (ship.field_4E).
int FUN_0045b770(int shipIndex, int shipKind, int windFromHeading, int heading, int a5);
char kCardFn();
int CalculateCrewRequirement(int shipIndex);
int GetCrewSpaceAvailable();
void UpdateCrewAndCargoAllocation(int a1, int bUpdateCargo);
unsigned int FUN_0045c070(unsigned int a1);
char FUN_0045c270(char a1);
int FUN_0045cab0(char a1);

#endif
