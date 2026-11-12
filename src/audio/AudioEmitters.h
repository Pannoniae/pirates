// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef AUDIO_AUDIOEMITTERS_H
#define AUDIO_AUDIOEMITTERS_H

#include "game/GameTypes.h"

class SceneModel;

char FUN_004a4a40();
int FUN_004a5270();
unsigned int FUN_004a5740(unsigned int a1, unsigned int a2);
unsigned int FUN_004a60e0(unsigned int a1, unsigned int a2);
char FUN_004a6210();
int FUN_004a62f0(unsigned int a1, unsigned int a2);  // __fastcall
int FUN_004a6490(int a1, int a2, int a3);
void FUN_004a6500(battleShip* pBattleShip);
int FUN_004a6680();
// Duel calls it once its stage is chosen: the opponent's introduction (g_duelIntro), the stage, the nation.
void FUN_004a6710(int intro, int location, int nation, bool uberVillain);
// Takes the scene location (g_duelLocation) (game/CityEconomy's reading).
char FUN_004a68d0(int location);
// Duel calls it as (0, 1, -1, -1) when there is no introduction.
void FUN_004a69b0(int a0, int a1, int a2, int a3);
int FUN_004a6d50();
unsigned int FUN_004a6ec0(unsigned int a1);
int FUN_004a6f00();
// Duel calls it for the deck stages with the stage model and its placement (heading in degrees, position).
void FUN_004a6fc0(SceneModel* stage, int heading, int x, int y, int z);
int FUN_004a7220();
char FUN_004a72c0();
char FUN_004a73c0();
// Turns the model by heading (degrees) and puts it at (x, y, z), then updates its root.
void PlaceSceneModel(SceneModel* model, int heading, int x, int y, int z);
int FUN_004a7610();
int FUN_004a76c0();
// A sound of the daughter's on a missed step of the dance (score in EAX, beauty in ECX): from score 5 up, one of
// several at random (sound 0x93 down), on the sound handle 4c734c, given the beauty.
void FUN_004a77e0(int score, int beauty);

#endif
