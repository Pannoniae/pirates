// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef GAME_GAMESTATE_H
#define GAME_GAMESTATE_H

#include "game/GameTypes.h"

void InitializeGameData();
int GetDayOfMonth(int ticks);
int GetCrewHappiness();
int GetAgeLevel();
int GetAvailableCargoSpace(bool bIncludeLastShip);
unsigned int FUN_00404a80(char a1);
bool CaptureShip(int shipIndex);
void RemoveShipFromFleet(int shipIndex);
void FUN_00404e50(int a1);
void AdjustFavorAfterAttack(int favorPoints, int bAngerNations, eNation attackedNation);
void AddCityFavorAndUpdateLog(int cityIndex, int favorPoints);
unsigned int FUN_00405230(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);
void UnkLetPlayerChooseLoot(int a1, int* pCapturedStock, int* a3, int a4, int a5, int shipIndex, bool a7);
void DumpExtraCargo();
int FUN_004054a0(int cityIndex);

#endif
