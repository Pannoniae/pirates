// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef QUEST_MISSIONS_H
#define QUEST_MISSIONS_H

#include "game/GameTypes.h"

void RemoveExcessGoodsFoodAndCannon(int shipIndex);
int FUN_0044bfe0(int a1);
int CreateRaymondoQuest();
int GiveMontalbanMission(int bGivenByFamilyMember);
int DescribeNearbyDeliveryMission(int cityIndex, int maxDistance, int missionTypeFilter);
void AppendShipMissionDescription(int missionIndex);
int AddMission(int shipIndex, eBasicMissionType basicType, int startTown, eMissionType detailedType);
int GetClosestCityMission(int cityIndex, eBasicMissionType basicType, eMissionType missionTypeFilter);
void HandleMissionOutcome(int missionIndex, eMissionStatus missionStatus);

#endif
