// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SAILING_OVERWORLDHUD_H
#define SAILING_OVERWORLDHUD_H

#include "game/GameTypes.h"

void OverworldHudDraw();
unsigned int FUN_00474f10(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);
int ChooseSailingDirection(int heading, int shipIndex, int destXLo, int destYLo, int xLo, int yLo);
void FUN_00475760(bool a1);
void FUN_004757c0(bool a1);
int FindActivePirateHunter();
int FUN_00475850();
int FUN_00475b00();
int FUN_00475bd0(unsigned int a1);  // __thiscall
unsigned int FUN_00475db0(unsigned int a1, unsigned int a2, unsigned int a3);

#endif
