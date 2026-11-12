// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef AUDIO_TIMEOFDAYAUDIO_H
#define AUDIO_TIMEOFDAYAUDIO_H

#include "game/GameTypes.h"

struct LandUnit;

char FUN_004a7840();
unsigned int FUN_004a78a0(unsigned int a1);
unsigned int FUN_004a7a40(char a1);
int FUN_004a7bc0();
char FUN_004a7cd0(int nation, int a2, int a3);
unsigned int FUN_004a7ee0(char a1);
// int __cdecl ?UnregisterTimeOfDayManagerMessages@TimeOfDayManager@Modules@EARS@@SAXXZ(void)  (a member function or a name that is not a C++ identifier: declare it properly)
bool FUN_004a8050(int nation, int unkNation, int a3, bool a4);
char FUN_004a82b0(char a1, char a2);
char FUN_004a8420();
char FUN_004a85a0();
char FUN_004a86a0();
char FUN_004a88d0();
unsigned int FUN_004a8a70(unsigned int a1, unsigned int a2);
char FUN_004a8cc0();
char FUN_004a8ed0();
char FUN_004a8fb0();
char FUN_004a9020();
// Land battle sounds, each called from land/LandBattleCombat only.
void PlayLandUnitFireSound(LandUnit* unit, int figure, bool melee);
void PlayLandFigureDeathSound(LandUnit* unit, int figure);
void PlayLandUnitRoutSound(LandUnit* unit, bool defenders);
char FUN_004a92d0();
void PlayLandEnemySightedSound();
char FUN_004a95b0();
char FUN_004a9600();
char FUN_004a9630();
char FUN_004a96a0();
char FUN_004a9770();

#endif
