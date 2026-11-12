#ifndef TOWN_TAVERN_H
#define TOWN_TAVERN_H

#include "game/GameTypes.h"

class SceneModel;

// The tavern of a city, until the player leaves it (or a duel ends the visit): the bartender's gossip and the
// villains he points out, the barmaid's rumours (or the captain of the guard pestering her), the men who want to
// join the crew, and the mysterious traveler's maps, news and trinkets.
void VisitTavern(int cityIndex);

// For game/GameState.cpp (after consolidation): it calls the tavern as FUN_00406f60() without the city; the
// original passes the city index. TODO(handoff): remove when game/GameState.cpp calls VisitTavern(cityIndex).
char FUN_00406f60();

// For ui/StatusScreen.h (after consolidation): the ship card. The caption (EAX) is copied for the card, the ship is
// passed in ECX; mode 1 for a villain's ship whose quest has no summary, 3 for a ship the bartender or barmaid named.
int FUN_00444e10(const char* caption, int shipIndex, int mode);

// For game/GameGlobals.h (after consolidation):
extern int g_tavernMenuCursorY;            // 32c640
extern int g_tavernMenuCursorX;             // 32c644
extern int g_tavernRecruitResult;           // 32c64c: 1 the men joined, 2 they were turned down; -1, 0 reset
extern char g_unkTownSceneText[];           // 4bea80
extern int g_unkTownSceneTextSet;           // 4be9f4
extern int g_townSceneAnimation;            // 4be9f8: the animation FUN_004841b0 last started
extern int g_townSceneModelChoice;          // 4beb04
extern SceneModel* g_unkTownCameraModel;    // 4bebcc
extern SceneModel* g_townSceneModel1;       // 4bec1c
extern SceneModel* g_townSceneModel0;       // 4bec20
extern int g_unkAmbientSound;               // 4c732c: a sound handle
extern int g_unkDialogSound1;               // 4c7334: a sound handle, stopped after each dialog box
extern int g_unkDialogSound2;               // 4c7338: as g_unkDialogSound1
extern int g_unkTownSceneArg;               // 4c8200
extern int g_unkSceneWaitMode;              // 4ca900: 1 (2 after a whisper) while a box waits on the scene
extern float g_unkMessageBoxAnchor;         // 4cac44
extern char g_bUnkAudioDisabled;            // 4e8eff

#endif
