#ifndef QUEST_VILLAINQUESTS_H
#define QUEST_VILLAINQUESTS_H

#include "game/GameTypes.h"
#include "render/EffectManager.h"

// The villain quests (g_villainQuests). Slot 0 is never used: a quest index of 0 means none.
enum {
    VILLAIN_QUEST_COUNT = 32,
    // The hints a quest can give, one per bit of its flags from VQF_Active up (a quest has VQF_Active, so that
    // one is never given).
    VILLAIN_QUEST_HINT_COUNT = 7,
};

// sqrt(x * x + y * y), rounded to the nearest integer (halves toward zero).
int GetRoundedDistance(double xDist, double yDist);
// Takes a free slot for a new quest; returns its index, or 0 when all are taken.
int AddVillainQuest(eVillainQuestType type, int targetShip, int missionIndex, eVillain villain);
// Records where the quest's villain ship is now and where it sails.
void UpdateVillainQuestInfo(int questIndex);
// A new hint (in g_strBuffer) on the quest nearest the position that still has one to give; returns the quest
// index, or 0 when there is none.
int GetClosestVillainQuestInfo(int xPosLo, int yPosLo);
// A random hint the quest has not given yet, in g_strBuffer, now marked as given; returns the quest index, or 0
// when no new hint could be found. pirateOrdinal: the top pirate's rank for the text, -1 to leave it out.
int GetVillainQuestInfo(int questIndex, int pirateOrdinal);
// Appends what the quest is about to the text ("Wanted Criminal", ...).
void SummarizeVillainQuest(int questIndex);
// A new model of the villain for the summary screen, or NULL for a villain without one.
SceneModel* CreateVillainModel(int villain);
// value - origin scaled from [0, range) to [0, size), rounded (halves toward zero), plus offset.
int ScaleToRange(int value, int origin, int range, int size, int offset);
// The screen with everything known about the quest's villain: name, home port, dueling skill, where last seen
// (with the map), ship and upgrades. Returns when it is left.
void ShowVillainQuestSummary(int questIndex);
// The parchment announcing a top pirate's defeat, until a key is pressed.
void ShowDefeatedTopPirateAnimation(int topPirate);

// TODO(handoff): remove when ui/StatusScreen.cpp is updated
inline int FUN_0044a670(int a1, int a2, int a3, int a4, int a5) { return ScaleToRange(a1, a2, a3, a4, a5); }

// u100's (render/Wake.h does not declare it): how a ship type's model is posed on the HUD; 0 / the size in
// percent / an angle (2^32 to a full turn) / a y offset.
int GetShipHudModelPose(int* xOffset, int* size, int* angle, int* yOffset, eShipType type);

// For game/GameGlobals.h (after consolidation):
extern int g_screenId;                          // 3263bc
extern int g_screenDepth;                       // 326a84
extern int g_screenStack[100];                  // 3268f4
extern void* WorldLabelManager;                 // 4c9dd8: the default font
extern void* g_pCurrentFont;                    // 4c9de0
extern int g_menuSelectSound;                   // 4c8270
extern int g_menuHighlightSound;                // 4c8278
extern char g_bUnkSceneLightsAttached;          // 4c9df4
extern const char* g_nationCodes[8];            // 325694: "spa" "eng" "fre" "dut" "pir" "ind" "mis" "set"
extern const char* g_topPiratePortraitNames[10];  // 325574: "Portrait_morgan.dds" ...; [0] is ""
// The shader constant f4Depths: the world's, and the one for a screen of HUD models drawn over it.
extern float g_f4DepthsDefault[4];              // 3270bc
extern float g_f4DepthsOverlay[4];              // 3270cc
// A ship type's model is g_shipTypeModels[type % 9]; each villain ship's model is a clone of it.
extern SceneModel g_shipTypeModels[9];          // 4cba18
// One per ship upgrade (bit of eShipUpgrades).
extern SceneModel g_upgradeIconModels[8];       // 4d74d8

#endif
