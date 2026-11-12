// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_HUDDRAW_H
#define RENDER_HUDDRAW_H

#include "game/GameTypes.h"

int FUN_004ae700(unsigned int a1, unsigned int a2);  // __fastcall
int FUN_004ae720();
char FUN_004ae740();
bool FUN_004ae7d0(int xPosMed, int yPosMed, int a3, int* a4, int* a5);
bool FUN_004ae850(int a1, int* a2, int* a3, int xPosMed, int yPosMed, int distMed);
unsigned int FUN_004ae900(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);
int FUN_004aea30();
int FUN_004aeb20(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5);
int DrawWorldText(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10);  // __fastcall
double FUN_004aef70(unsigned int a1);
char FUN_004aefd0();
int FUN_004af030(char* a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11);
unsigned int kHudQuad(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8, unsigned int a9, unsigned int a10, unsigned int a11);
char FUN_004af5f0();
unsigned int FUN_004af680(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8, unsigned int a9, unsigned int a10, unsigned int a11, unsigned int a12);
int RefreshPlayerSkin();
char FUN_004af8c0();
void FUN_004af990(int a1);
int FUN_004afaa0(int this_);  // __thiscall
unsigned int FUN_004afae0(unsigned int a1);
unsigned int FUN_004afb90(unsigned int a1);
int FUN_004afd20();
unsigned int FUN_004afdb0(unsigned int a1);
int FUN_004afe00();
int FUN_004afe30();
int FUN_004afee0();
unsigned int FUN_004aff70(unsigned int a1);
char EnumerateCustom();
char FUN_004b04e0();
unsigned int FUN_004b0560(char a1);
int FUN_004b0620(void* a1, char a2);  // __thiscall
char FUN_004b0650();
void DrawHudText(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9);
unsigned int FUN_004b0a90(unsigned int a1, unsigned int a2);
char FUN_004b0b20();
void FUN_004b0b90(unsigned int a1, int a2);
unsigned int FUN_004b0df0(void** a1);  // __stdcall
char FUN_004b0ea0();
char FUN_004b0f10();
int FUN_004b0f60(void* a1, char a2);  // __thiscall
char FUN_004b0fa0();
int FUN_004b0ff0(void* a1, char a2);  // __thiscall
int FUN_004b1030(void* a1, char a2);  // __thiscall
char FUN_004b1050();
unsigned int FUN_004b1130(void** a1, unsigned int a2);  // __stdcall
char FUN_004b1200();
char FUN_004b1250();
unsigned int FUN_004b1260(unsigned int a1);  // __stdcall
char FUN_004b12c0();
char FUN_004b12d0();

#endif
