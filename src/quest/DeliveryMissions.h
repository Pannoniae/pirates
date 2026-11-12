// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef QUEST_DELIVERYMISSIONS_H
#define QUEST_DELIVERYMISSIONS_H

#include "game/GameTypes.h"

int FUN_0044ea50(int nation);
void UnkPlaceShipNear(int shipIndex, int xPosLo, int yPosLo);
int SpawnDeliveryMission(int startTown, int targetTown, eShipType shipType, eNation targetNation, eMissionType missionType);
char FUN_0044f150(int a1, int a2, int a3);
char FUN_0044fa40(int a1);

#endif
