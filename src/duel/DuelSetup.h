#ifndef DUEL_DUELSETUP_H
#define DUEL_DUELSETUP_H

#include "game/GameTypes.h"

class NiAVObject;
class NiNode;
class Reflection;
class SceneModel;
template <class T> class NiPointer;

// The light of a duel stage, by the time of day.
enum eDuelLight {
    DL_Noon = 0,
    DL_Sunset = 1,
    DL_Night = 2,
};

// The times of day (hhmm) the lighting is set to for each.
enum {
    DUEL_NOON_TIME = 1200,
    DUEL_SUNSET_TIME = 1930,
    DUEL_NIGHT_TIME = 2300,
};

extern bool g_bNotInDuelTest;               // 323880: false while the duel-test menu's duel runs
extern const char* g_swordModels[11];       // 323890: the duel swords' .nif files
extern const char* g_crewSwordModels[3][3]; // 3238d4
extern int g_duelSwordModel;                // 3238f8: index into g_swordModels, -1 for none
extern bool g_bSwordsAttached;              // 4c9df4
extern int g_crewSwordSet;                  // 4ca920: first index into g_crewSwordModels
extern int g_crewSwordIndex;                // 4ca924: second index
extern bool g_bTavernInterfaceLoaded;       // 4ca928

// A villain's special move: one of the first three (firstThree) or of all six.
eDuelingSkill GetRandomDuelingSkill(bool firstThree);
// The developer's duel test: stage, difficulty, time, nationality and opponent from menus, then the duel.
void DuelTestMenu();
void RandomlyClearDuelCells();
bool IsSpecialDuelAnim(int anim);
// 1 when the game is not paused and neither fighter is in a special animation.
int DuelFightersFree();
// Hangs the crew's swords (g_crewSwordModels) at the model's sword nodes.
void AttachCrewSwords(SceneModel* model);
// Hangs g_duelSwordModel's sword at the model's sword nodes.
void AttachDuelSword(SceneModel* model);
// The tavern stage's interior for the nation (Spanish, English, French; any other: Dutch).
SceneModel* LoadTavernInterface(int nation);
void FreeTavernInterface(SceneModel* model);
// With pixel shaders (version above 1.0): hides the stage's plain water, shows the shader water and reflects into it.
void InitDuelWaterReflection(NiNode* stage, Reflection* reflection);
void ReleaseDuelWaterReflection(Reflection* reflection);
void RenderDuelWaterReflection(Reflection* reflection, NiAVObject* reflected);
// Sets the shadow point of the two fighters and of the extra models (three each, either list may be NULL) to the
// stage's node "shadow_<shadow>".
void SetDuelShadowPoints(int shadow, NiPointer<SceneModel>* fighters, SceneModel* stage,
                         NiPointer<SceneModel>* extras1, NiPointer<SceneModel>* extras2);
// The keypad, the key of the player's current move highlighted.
unsigned int DrawDuelKeypad(unsigned int flags, int a2);
// eDuelLight for the time (hhmm); with apply, also sets the scene's lighting for it.
int SetDuelTimeOfDay(int time, bool apply);

#endif
