// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
// GetLandPathDirection and the prototypes of 3a240 / 3a350 / 3a800 are u020's reading of its calls.
#ifndef LAND_LANDBATTLEINPUT_H
#define LAND_LANDBATTLEINPUT_H

#include "game/GameTypes.h"

int FUN_00438e30(int a1, int a2);
int FUN_00439f10(int a1, int a2);
int FUN_00439f50(int a1, int* pPosLo);
// The direction (0..7) of the first step of a path over the grid from one cell to another; -1 when they are the
// same cell or there is no path. fromX in EAX, toX in EBX, then toY and fromY on the stack.
int GetLandPathDirection(int fromX, int fromY, int toX, int toY);
int FUN_0043a0c0(unsigned int a1);  // __thiscall
// Makes g_pLandGround (and pushes a screen); FUN_0043a350 deletes it (and pops it).
void FUN_0043a240();
void FUN_0043a350();
char FUN_0043a3b0();
int FUN_0043a3e0();
char FUN_0043a420();
void FUN_0043a800(bool a1);

#endif
