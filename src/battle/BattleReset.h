// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef BATTLE_BATTLERESET_H
#define BATTLE_BATTLERESET_H

#include "game/GameTypes.h"

int FUN_00459f80(int a1, char* Str, char a3);  // __stdcall
int FUN_0045a050(unsigned int a1);  // __thiscall
int FUN_0045a0b0();
int FUN_0045a100(void* a1, char a2);  // __thiscall
int FUN_0045a120(unsigned int a1);
int FUN_0045a160();
int FUN_0045a7c0(unsigned int a1);  // __thiscall
char FUN_0045a940(int a1, int a2, int a3, int a4);
int FUN_0045aa10(eShipType shipType, int shipIndex, int a3);
void UnkResetDataBeforeShipBattle();
int FUN_0045ac90(int a1, int xPosMed1, int yPosMed1, int xPosMed2, int yPosMed2, int a6, short a7, short a8, bool a9);  // __thiscall
char FUN_0045ae30();

#endif
