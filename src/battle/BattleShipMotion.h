// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef BATTLE_BATTLESHIPMOTION_H
#define BATTLE_BATTLESHIPMOTION_H

#include "game/GameTypes.h"

void** string_appendChar(void** this_, char c);
int FUN_00476050(unsigned int a1);  // __thiscall
int FUN_00476130(float a1, float a2);
void FUN_00476190();
char FUN_00476630(int this_, int a2, int a3);  // __thiscall
int FUN_00476790(int a1, int a2, int a3, int a4);
unsigned int FUN_00476ea0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7);
void BlastOverboard(int a1, int a2, int a3, int a4, int a5, int a6);
int UnkSpeedVsWind(int shipHeading, int windFromHeading, eShipType shipType);

#endif
