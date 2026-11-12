// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef QUEST_VILLAINQUESTS_H
#define QUEST_VILLAINQUESTS_H

#include "game/GameTypes.h"

int FUN_00449320();
double GetRoundedDistance(double xDist, double yDist);
int AddVillainQuest(eVillainQuestType type, int targetShip, int missionIndex, eVillain target);
void UpdateVillainQuestInfo(int villainQuestIndex);
int GetClosestVillainQuestInfo(int xPosLo, int yPosLo);
int GetVillainQuestInfo(int villainQuest, int pirateOrdinal);
//   (a member function or a name that is not a C++ identifier: declare it properly)
//   (a member function or a name that is not a C++ identifier: declare it properly)
int SummarizeVillainQuest(int villainQuestIndex);
int FUN_0044a4e0(eVillain villain);
int FUN_0044a670(int a1, int a2, int a3, int a4, int a5);
int ShowVillainQuestSummary(int villainQuestIndex);
void ShowDefeatedTopPirateAnimation(int topPirate);

#endif
