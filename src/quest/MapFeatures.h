// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef QUEST_MAPFEATURES_H
#define QUEST_MAPFEATURES_H

#include "game/GameTypes.h"

int FUN_004914e0();
int FUN_004915a0();
int FUN_004917a0();
void FUN_00491940(int a1, int a2, int a3);
char FUN_00491f80(int xPosLo, int yPosLo);
void FUN_00491fd0(int xPosLo, int yPosLo);
int DescribeMapFeature(eMapFeature unkDefaultFeature, int xPosLo, int yPosLo, eMapQuestType mapQuestType);
int FUN_004923b0();

#endif
