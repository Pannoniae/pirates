// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TOWN_TOWNGOSSIP_H
#define TOWN_TOWNGOSSIP_H

#include "game/GameTypes.h"

int GetRoughDistanceBetweenCities(int cityIndex1, int cityIndex2);
int GetRoughDistanceToCity(int cityIndex, int shipIndex);
int GetRoughDistanceBetweenShips(int shipIndex1, int shipIndex2);
int CommentAboutNearbyVillainQuests(int cityIndex);
int CommentAboutDaughterOrUpgradeOrGoods(int cityIndex);
bool CanTalkToPersonInBar(int a1);
int FUN_004068f0(int a1, int* a2);
unsigned int FUN_00406ab0(unsigned int a1);
int FUN_00406ce0(int a1);
unsigned int FUN_00406e80();

#endif
