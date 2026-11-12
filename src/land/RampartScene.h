// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
// The unit's functions that Duel calls are the duel's introduction scenes (Duel's reading, u011).
#ifndef LAND_RAMPARTSCENE_H
#define LAND_RAMPARTSCENE_H

#include "game/GameTypes.h"

class SceneModel;
template <class T> class NiPointer;

// Plays the parts (a bit per part, the animations anim + bit number) of an introduction with the camera model, the
// scene model and a prop (or NULL), the two fighters and the text (an empty string for none); intro is g_duelIntro
// for the first part played and -1 for the following ones. False at once when the game is quitting.
bool PlayDuelIntro(int anim, unsigned int parts, SceneModel* camera, SceneModel* scene, SceneModel* prop,
                   NiPointer<SceneModel>* fighters, int intro, const char* text);
char FUN_00425600();
char FUN_004259f0();
unsigned int FUN_00425ad0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8, unsigned int a9);
unsigned int FUN_00426f50(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8, unsigned int a9);
// Sleeps in 10 ms steps while the background loader has files pending.
void WaitForBackgroundLoads();
// Starts loading the animations of PlayDuelIntro's parts for the camera and both fighters (anims anim .. anim + 15,
// a bit each).
void PreloadDuelIntro(int anim, unsigned int parts, SceneModel* camera, NiPointer<SceneModel>* fighters);

#endif
