#ifndef SCENE_PIRATECAPTAINENCOUNTER_H
#define SCENE_PIRATECAPTAINENCOUNTER_H

#include <NiNode.h>
#include <NiTexture.h>

#include "game/GameState.h"
#include "game/GameTypes.h"
#include "render/EffectManager.h"

class NiCamera;
class PauseMenu;

// ---- Talking to the captain in a pirate haven (town/TownLeaders' SpeakToPirateCaptain): his room, him and the player
// at the candle-lit table, behind the dialog.

// The model shown when no captain is home: the first mate.
const int PIRATE_CAPTAIN_FIRST_MATE = 9;

// The captain's animations: 0 the idle one he returns to, 2 and 3 now and then while idle; the dialog queues others
// (1 with each line he says).
enum {
    PIRATE_CAPTAIN_ANIM_IDLE = 0,
    PIRATE_CAPTAIN_ANIM_SPEAK = 1,
    PIRATE_CAPTAIN_ANIM_UNK2 = 2,
    PIRATE_CAPTAIN_ANIM_UNK3 = 3,
};

// captain: the top pirate's index - 1, or negative for the first mate. The models load under the wait cursor; the
// scene's lights replace the world's until EndPirateCaptainScene.
void BeginPirateCaptainScene(int cityIndex, int captain);
// The dialog's draw callback while the scene is up.
void DrawPirateCaptainScene();
void EndPirateCaptainScene();

// The animation the captain plays next, when the one playing has run (-1: none queued).
extern int g_pirateCaptainNextAnimation;  // 3255c0
// The captain's animation and how far into it, in milliseconds.
extern int g_pirateCaptainAnimationMs;    // 4ca9b0
extern int g_pirateCaptainAnimation;      // 4ca9b4
extern SceneModelPtr g_spPirateCaptain;   // 4dc96c

// ---- The top ten pirates

// g_topPirates: the player first, then the nine pirate captains.
const int TOP_PIRATE_COUNT = 10;

// Gives the top pirates their ordinals (1 to 10) by gold plundered, the most first; ties keep the lower index first.
void SortTopPirates();
// The top-ten list of the pause menu: the player and the nine pirate captains by gold plundered, with their ships
// captured, towns ransacked, promotions, treasures found and unique items. Until a click, Escape or Space.
void ShowTopTenPirates();

// For game/GameGlobals.h (after consolidation):
extern int g_screenId;                    // 3263bc
extern int g_screenDepth;                 // 326a84
extern int g_screenStack[100];            // 3268f4
extern PauseMenu* g_pPauseMenu;           // 4cabe8
extern SceneModel g_topPiratePortraits[10];  // 4d4658: by top-pirate index, loaded with the other HUD models
// A screen pushes the screen id it replaces and pops it back when it closes.
// TODO(handoff): remove when scene/PirateCaptainEncounter.cpp calls game/GameState.h's PushScreenState / PopScreenState.
inline void PushScreenId(int screenId) { PushScreenState(screenId); }
inline void PopScreenId() { PopScreenState(); }
// For game/CityEconomy.h (after consolidation), u015's names (and u049's for 4ea008):
extern NiCamera* g_pCamera;               // 4e9fd8
extern NiNode* g_pUnkSceneNode2;          // 4e9ffc
extern NiNode* g_pUnkSceneNode3;          // 4ea000
extern NiNode* g_pUnkOverlayNode;         // 4ea008: where 2D quads in the scene go
extern char g_bUnkSceneLightsAttached;    // 4c9df4

#endif
