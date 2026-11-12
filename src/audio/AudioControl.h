// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef AUDIO_AUDIOCONTROL_H
#define AUDIO_AUDIOCONTROL_H

#include "game/GameTypes.h"

class SceneModel;

extern char g_bMusicPlaying;  // 4c827f: set while FUN_004a2080's first channel plays
extern int g_musicSound;      // 4c8288: the first music channel's sound handle
extern char g_bMusic2Playing;  // 4c827e: the same for the second channel
extern int g_music2Sound;      // 4c8284
extern int g_unkSound6;        // 4c8280: a sound handle (script 0x44 in 2b660); the sixth one AudioManager::Init clears

// Starts music track on the first music channel and track2 on the second (-1: stop the channel).
void FUN_004a2080(int track, int track2, int a3, int a4);
// Waits for the music started by FUN_004a2080.
void FUN_004a21c0();
int FUN_004a22f0(char a1, char a2, float a3);
// Plays one of the interface sounds; the same sounds as PlayMenuSound (input/Input.h) numbered differently: 4 is the
// highlight sound.
void PlayUiSound(int sound);
char FUN_004a24b0();
int FUN_004a29c0();
void FUN_004a2c20();
char FUN_004a2d50(double a1, int a2, int shipSpeed);
void UnkHandleTurnRateChange(int prevTurnRate, int newTurnRate);
double FUN_004a39e0();
char FUN_004a3b20(int a1);
void FUN_004a3c40(ship* pShip, int xPosLo, int yPosLo);
char FUN_004a3db0(char a1);
char FUN_004a3f10(char a1, int a2);
void FUN_004a40a0(ship* pShip);
char FUN_004a4140();
char FUN_004a4340();
// The sneak game's town sounds, each frame, for the player's model in its cell (u063: model in EAX, x in ECX).
void FUN_004a44e0(SceneModel* playerModel, int cellX, int cellY);
char FUN_004a46f0();
char FUN_004a4880();
char FUN_004a4910();
// The sneak game tests the result as a bool (sneak/SneakSupport).
bool FUN_004a49c0();

#endif
