// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SAILING_FLEETANDLANDMARKS_H
#define SAILING_FLEETANDLANDMARKS_H

#include "game/GameTypes.h"

unsigned int FUN_00465b40(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, char a5);
void FUN_00465db0(double a1, int* pXPosLo, int* pYPosLo, int a3, char a4);
void FUN_00466f00(int a1);
void FUN_00467430(int shipIndex);
bool FUN_00467db0(int shipIndex);
void RemoveShipAndCargoFromFleet(int shipIndex);

#endif
