// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef QUEST_TREASUREMAPS_H
#define QUEST_TREASUREMAPS_H

#include "game/GameTypes.h"

int FUN_00493380();
int GiveMapPiece(eMapQuestType questType, int xPosLo, int yPosLo, int a4, char a5);
int FUN_00494e80(int a1);
void CreateSinTable();
int GetAxisAlignedDistance(unsigned int heading, int distance);  // __fastcall
int FUN_004954c0();
int FUN_00495510();
int FUN_004955d0();
void FUN_004957c0(int a1, char* a2, char* a3);  // __stdcall
int FUN_00495850();
char FUN_004959b0();
char FUN_00495a10();
char FUN_00495dc0();
char FUN_00496170();

#endif
