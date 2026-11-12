#ifndef UI_STATUSSCREEN_H
#define UI_STATUSSCREEN_H

#include "game/GameTypes.h"
#include "render/EffectManager.h"

class PauseMenu;

// The pause menu's status page: the captain's career, the fleet's stores and the special items, five at a time
// with a scrollbar when there are more. Runs until the page is left.
void ShowStatusScreen();

// For game/GameTypes.h (after consolidation):
enum {
    SPECIAL_ITEM_COUNT = 17,  // playerData::specialItems
    GOOD_TYPE_COUNT = GT_Cannons + 1,
};

// For game/GameGlobals.h (after consolidation):
extern void* g_fonts[3];                          // 4c9568: capt_kidd_30pt.fnt, ...
extern int g_infoColumnX[3];                      // 3261dc: the pause menu pages' column lefts (60, 238, 420)
extern int g_infoRowY[3];                         // 3261e8: and row tops (60, 90, 147)
extern SceneModel g_goodIcons[GOOD_TYPE_COUNT];  // 4cdc98: goldIcon.dds, foodIcon.dds, ..., by eGoodType
extern int g_menuHighlightSound;                  // 4c8278
extern PauseMenu* g_pPauseMenu;                   // 4cabe8

#endif
