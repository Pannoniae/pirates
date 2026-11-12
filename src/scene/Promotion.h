// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SCENE_PROMOTION_H
#define SCENE_PROMOTION_H

#include "game/GameTypes.h"

class SceneModel;

// A new model of the governor's daughter of the city: her looks ("plain", "attractive", "beautiful": beauty 0..2)
// and one of two variants (1, 2).
SceneModel* FUN_00482ca0(int cityIndex, int variant, int beauty, int a4);
int FUN_00482e60(int a1, int townIndex);  // returns HCURSOR
eRank UnkShowPromotion(int cityIndex, eNation nation);
int FUN_00483ca0();

#endif
