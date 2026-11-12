// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef GAME_CITYQUERIES_H
#define GAME_CITYQUERIES_H

#include "game/GameTypes.h"

int GetOverallCityAnger(int cityIndex);
void DoShipBattle(int shipIndex);
int UnkCalculateWindSpeed(int xPosHi, int yPosHi, int bUnkSetGlobalSpeed);
void FUN_0045fbf0();
int GetCityAtPosition(int xPosLo, int yPosLo);
int GetClosestCity(int xPosLo, int yPosLo, eNationMask nationMask, int maxDistance, eCityFlags unwantedFlags);
unsigned int FindNearestCity(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5);
int GetClosestCityEx(int xPosLo, int yPosLo, eNationMask nationMask, int maxDistance, eCityType typeFilter, eCityFlags unwantedFlags);
int ShowTransientPopupMessage();

#endif
