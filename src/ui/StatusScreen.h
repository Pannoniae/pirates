// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef UI_STATUSSCREEN_H
#define UI_STATUSSCREEN_H

#include "game/GameTypes.h"

char FUN_00443a00();
char FUN_00444600();
void FillInMinDistanceToCoastMap(int xPosLo, int yPosLo, int unkMap2);
void InitializeMinDistFromCoastMap();
int FUN_00444770();
void GetCityDescription(int cityIndex);
bool FUN_00444a90(int xPosMed, int* a2, int a3, int yPosMed, int a5, int a6, int a7);
int FUN_00444b70();
int FUN_00444e10(char* a1, int a2, int a3);

#endif
