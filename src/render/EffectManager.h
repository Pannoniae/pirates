// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_EFFECTMANAGER_H
#define RENDER_EFFECTMANAGER_H

#include "game/GameTypes.h"

bool OutputObject3DRemarksF(char* psFormat, ...);
char FUN_004b9800();
char FUN_004b9840();
char FUN_004b9a90();
char FUN_004b9c20();
char FUN_004b9f20();
unsigned int FUN_004ba190(unsigned int a1);  // __stdcall
char FUN_004ba2c0();
char FUN_004ba350();
int FUN_004ba450(unsigned int a1);  // __stdcall
char FUN_004ba4f0();
int FUN_004ba580(int a1, float a2);  // __stdcall
char FUN_004ba750();
double FUN_004ba7c0();
int FUN_004ba8c0(void* a1, char a2);  // __thiscall
char FUN_004ba8e0();
unsigned int FUN_004baa30(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8, unsigned int a9, unsigned int a10, unsigned int a11);  // __stdcall
int FUN_004baaa0(int a1);
unsigned int FUN_004baae0(unsigned int a1);  // __stdcall
int FUN_004baca0(int a1);
char FUN_004badc0();
char FUN_004baef0();
int FUN_004baf50(int a1, int a2);
int FUN_004bb2d0();
int FUN_004bb3e0();
int instance_pool(void* this_, int a2);  // __thiscall
int FUN_004bb500(unsigned char* pUnkCB, int a2);  // __thiscall
char FUN_004bb840(int a1, int pValue);  // __stdcall
int FUN_004bb980();
double FUN_004bba20();
int kHudModel(int a1, int a2, int a3, float a4, float a5);  // __stdcall
int FUN_004bbb80(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10);
int FUN_004bbc10(void* a1, int xPosMed, int yPosMed, int a4, int heading, int a6, int a7, int a8, int timeMs);  // __stdcall
int draw_call(void* this_, int xPosMed, int yPosMed, int a4, void* a5, int a6, int a7, int timeMs);  // __thiscall
int FUN_004bbe10(int this_, int a2, int a3);  // __thiscall
unsigned int FUN_004bbea0(unsigned int a1, unsigned int a2);  // __stdcall
char FUN_004bbf10();
int FUN_004bbf50();
int FUN_004bc0d0(char a1, int a2);
int FUN_004bc160(unsigned int a1);  // __thiscall
unsigned int FUN_004bc1b0(unsigned int a1, unsigned int a2);  // __stdcall
unsigned int FUN_004bc210(unsigned int a1, unsigned int a2);  // __stdcall
int FUN_004bc250(int this_, int a2);  // __thiscall

#endif
