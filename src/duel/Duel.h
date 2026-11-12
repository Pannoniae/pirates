// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef DUEL_DUEL_H
#define DUEL_DUEL_H

#include "game/GameTypes.h"

int FUN_0041a280();
void** FUN_0041a300(int eax0, char dl0, int a3, void** a4, int a5, eVillain villain, char a7);
int FUN_0041a9f0(int result, int a2, int a3, int a4);
duelOutcome* Duel(int a1, duelOutcome* pOutcome, int playerCrew, int basePlayerSpeed, int enemyCrew, int enemySpeed, int enemyNation, eVillain villain, int a9, void* a10, int a11);  // __thiscall

#endif
