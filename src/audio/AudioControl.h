// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef AUDIO_AUDIOCONTROL_H
#define AUDIO_AUDIOCONTROL_H

#include "game/GameTypes.h"

unsigned int FUN_004a2080(unsigned int a1, unsigned int a2, unsigned int a3);
char FUN_004a21c0(void* this_);  // __thiscall
int FUN_004a22f0(char a1, char a2, float a3);
int FUN_004a2380(unsigned int a1);  // __thiscall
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
unsigned int FUN_004a44e0(unsigned int a1);
char FUN_004a46f0();
char FUN_004a4880();
char FUN_004a4910();
int FUN_004a49c0();

#endif
