// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef PLATFORM_MOVIEANDGAMEPAD_H
#define PLATFORM_MOVIEANDGAMEPAD_H

#include "game/GameTypes.h"

double GetElapsedSeconds();
int ResetInputLogTime(double currentScaledTimeSecs);
void FUN_004aafd0(bool a1);
char FUN_004ab0b0();
char FUN_004ab0d0();
int FUN_004ab180(unsigned int a1);  // __stdcall
char FUN_004ab1c0();
char FUN_004ab200();
int FUN_004ab230(int a1);
unsigned int FUN_004ab290(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8, unsigned int a9, unsigned int a10, unsigned int a11, unsigned int a12);  // __stdcall
char FUN_004ab380();
void FUN_004ab3c0(int a1, char* a2);  // __stdcall
int FUN_004ab440();
unsigned int FUN_004ab530(unsigned int a1, unsigned int a2);  // __stdcall
int FUN_004ab7a0(void* a1, char a2);  // __thiscall
char FUN_004ab7c0();
unsigned int FUN_004ab800(unsigned int a1, unsigned int a2);  // __stdcall
int FUN_004ab9e0(float a1);  // __stdcall
char FUN_004aba90();
// int __thiscall ?Init@CComCriticalSection@ATL@@QAEJXZ(LPCRITICAL_SECTION lpCriticalSection)  (a member function or a name that is not a C++ identifier: declare it properly)
char PlayBikMovie(char* psMovieFile);
int FUN_004abc50();
int FUN_004abca0();
int FUN_004abce0(int a1, int a2, float a3);
int FUN_004abf10();
int FUN_004ac130();
int FUN_004ac1a0(void* a1, char a2);  // __thiscall
int FUN_004ac1d0();
int FUN_004ac200();
char FUN_004ac2b0();
char FUN_004ac340();
int FUN_004ac4b0(int a1, char* Str);  // __stdcall
char FUN_004ac660();
char FUN_004ac860();
char FUN_004ac880();
bool OutputGamepadRemarksF(char* psFormat, ...);
void SetGamepadChannelState(int gamepadIndex, int channelIndex, float value);
void FUN_004aca20(bool a1, char a2);
void* OpenInputLog(char* psSwitch, char* psFileMode);  // returns FILE
void FUN_004acb90();
double GetInputLogTime();
int FUN_004acd50(float a1, float a2);
int FUN_004acda0();

#endif
