// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef PEDIA_PEDIANAVIGATION_H
#define PEDIA_PEDIANAVIGATION_H

#include "core/String.h"
#include "game/GameTypes.h"

class Pedia;

char FUN_004c4640();
int FUN_004c4860(int Src);  // __fastcall
int FUN_004c4980(unsigned int a1);  // __thiscall
char FUN_004c4aa0();
char FUN_004c5030();
void FUN_004c56d0(Pedia* pedia);
int FUN_004c5840();
// A title the index lists: not empty and not ending in PEDIA_TITLE_MARK.
bool IsListedTitle(String title);
// The input layer calls these four for the mouse's X buttons (5910 X2, 5960 X1) and wheel (59b0 towards the user,
// 5a60 away), count 1.
int FUN_004c5910(Pedia* pedia);
int FUN_004c5960(Pedia* pedia);
int FUN_004c59b0(Pedia* pedia, int count);
int FUN_004c5a60(Pedia* pedia, int count);

#endif
