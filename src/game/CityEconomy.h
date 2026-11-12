// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef GAME_CITYECONOMY_H
#define GAME_CITYECONOMY_H

#include "game/GameTypes.h"

char FUN_00427e70();
int FUN_00427ee0();
int FUN_00427f40();
unsigned int FUN_00427f80(unsigned int a1);
int FUN_00428140();
unsigned int FUN_004282e0(unsigned int a1);  // __stdcall
unsigned int FUN_00428500(unsigned int a1, unsigned int a2, unsigned int a3);
int FUN_00428530(unsigned int a1, unsigned int a2);  // __fastcall
void SetGoodPrices(int cityIndex);
eCityRank GetCityRank(int cityIndex);
int UnkCalculateEconomySmth(int cityIndex);
void UpdateAllCityAveragesAndGoodStatsAndReduceAnger(unsigned int a1);
char FUN_00428fd0();
int FUN_004294c0(int a1);  // __fastcall

#endif
