#ifndef QUEST_MAPFEATURES_H
#define QUEST_MAPFEATURES_H

#include "game/GameTypes.h"

// The treasure-map quests on the feature map (g_featureMap): where each quest's X, its landmark and the scenery
// drawn on its map lie, and what a feature is called on the map.

// Marks each quest's X on the feature map, drops the features of the quests' maps that are cities (marking them
// as cities), and marks every city cell as a city.
void RefreshMapQuestFeatures();
// Picks the site of the quest: an inland X with an existing landmark near it (for a buried treasure or a relative,
// within a distance of the near position that grows with the difficulty and the tries), and ten pieces of scenery
// around the two.
void ChooseMapQuestSite(int quest, int nearXPosLo, int nearYPosLo);
// Whether the cell is one of the features (other than the landmark) on the map of an active quest.
bool IsMapQuestFeature(int xPosLo, int yPosLo);
// Ends the quest whose X is at the cell (quest 0 when none is) and clears its features from the feature map.
void RemoveMapQuestAt(int xPosLo, int yPosLo);
// Sets the feature's name in g_struct1 (the cell's own feature, defaultFeature where it has none) and returns the
// feature's map icon.
int DescribeMapFeature(eMapFeature defaultFeature, int xPosLo, int yPosLo, eMapQuestType mapQuestType);

// Not this unit's: the sneak scene's set-up and tear-down (sneak lane), see checks/lanes/quest.md, u065.
int FUN_004914e0();
int FUN_004915a0();
// TODO(u065): not transcribed: the treasure map's art (treasureMapBG.dds and the rest), 923b0.
int FUN_004923b0();

// TODO(handoff): remove when sailing/SailingLoop.cpp is updated
inline int FUN_004917a0() {
    RefreshMapQuestFeatures();
    return 0;
}

#endif
