// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SCENE_MAROONANDPRISON_H
#define SCENE_MAROONANDPRISON_H

#include "game/GameTypes.h"

char UnkOnDesertIsland(int a1);
char FUN_00450cf0();
char FUN_00451110();
int FUN_00451270();
int FUN_004514c0();
bool SpendTimeInPrison(int cityIndex);
int PlayFoundPersonAnimationAndUpdateState(int a1, int daughterCity, bool bOfferLostCityMap);  // returns HCURSOR
int FUN_00452890();

#endif
