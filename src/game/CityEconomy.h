#ifndef GAME_CITYECONOMY_H
#define GAME_CITYECONOMY_H

#include "game/GameTypes.h"

// Three ints swapped in and out as a unit by SwapUnkSceneTriple; what they hold is not known.
struct UnkSceneTriple {
    int a;
    int b;
    int c;
};

// Scene helpers used by the duel and the other land scenes.
void UnkAddNodesToEffects(int firstEffect, int endEffect, const int* nodePair, int node, const int* extraNodes);
void UnkHideWorldScene();
void UnkShowWorldScene();
void UnkAttachSceneLights(int sceneId);
void UnkDetachSceneLights(int sceneId);
void DrawHudTextCentred(const char* text, int x, int y, int colour, void* font);
UnkSceneTriple SwapUnkSceneTriple(const UnkSceneTriple& value);

// The town economy: prices, stock, shop gold and recruits.
void SetGoodPrices(int cityIndex);
eCityRank GetCityRank(int cityIndex);
int GetCityProsperity(int cityIndex);
void UpdateAllCityAveragesAndGoodStatsAndReduceAnger(int mode);

// The world scene that lives for the whole session.
bool CreateWorldScene();
void DestroyWorldScene();

#endif
