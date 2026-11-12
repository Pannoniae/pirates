#ifndef TOWN_TOWNGOSSIP_H
#define TOWN_TOWNGOSSIP_H

#include "game/GameTypes.h"

// The people who can be picked in the tavern.
enum eTavernSlot
{
    TS_Recruits = 0,
    TS_MysteriousTraveler = 1,
    TS_Barmaid = 2,
    TS_Bartender = 3,
};

enum {
    TAVERN_SLOT_COUNT = 4,
};

// What the tavern menu returns: TC_Person + slot for a person picked, TC_Leave to leave, TC_None while nothing has
// been chosen.
enum eTavernCommand
{
    TC_None = -1,
    TC_Person = 0x200,
    TC_Leave = 0x209,
};

// Rough (octagonal) distances: the larger axis delta plus half the smaller one, in lo units.
int GetRoughDistanceBetweenCities(int cityIndex1, int cityIndex2);
int GetRoughDistanceToCity(int cityIndex, int shipIndex);
int GetRoughDistanceBetweenShips(int shipIndex1, int shipIndex2);

// Gossip: each sets or appends its line in g_struct1 and returns 1 when it had something to say.
int CommentAboutNearbyVillainQuests(int cityIndex);
int CommentAboutDaughterOrUpgradeOrGoods(int cityIndex);

bool CanTalkToPersonInBar(int slot);
int HandleTavernMenuInput(int selected, int* pHovered);
void HighlightTavernPerson(int previous, int current);
int ChooseTavernPerson(int command);
int GetRoomForMoreCrew();

#endif
