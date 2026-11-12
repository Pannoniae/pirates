// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef QUEST_TREASUREMAPS_H
#define QUEST_TREASUREMAPS_H

#include "game/GameTypes.h"

// A map quest with any of these set still has pieces to find.
const int MAP_QUEST_MISSING_PIECES = MQF_MissingNWCorner | MQF_MissingNECorner | MQF_MissingSECorner |
                                     MQF_MissingSWCorner;

int FUN_00493380();
int GiveMapPiece(eMapQuestType questType, int xPosLo, int yPosLo, int a4, char a5);
int FUN_00494e80(int a1);
void CreateSinTable();
int GetAxisAlignedDistance(unsigned int heading, int distance);  // __fastcall
// What Data\AdvancedLighting.ini configures (g_pAdvancedLighting). Only what ShutdownEngine needs.
class AdvancedLighting {
public:
    ~AdvancedLighting();  // 954c0
};
int FUN_00495510();
int FUN_004955d0();
// The debug key Ctrl+A calls it as (g_pAdvancedLighting, "Data\\AdvancedLighting.ini", "GLOBAL").
void FUN_004957c0(void* a1, const char* path, const char* group);
int FUN_00495850();
char FUN_004959b0();
char FUN_00495a10();
char FUN_00495dc0();
char FUN_00496170();

#endif
