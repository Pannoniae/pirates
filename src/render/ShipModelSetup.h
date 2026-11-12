// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_SHIPMODELSETUP_H
#define RENDER_SHIPMODELSETUP_H

#include "game/GameTypes.h"

char FUN_004bc450();
unsigned int FUN_004bc5c0(unsigned int a1);  // __stdcall
void FUN_004bc740(int this_, int bUnkHasCopperPlating);  // __thiscall
int FUN_004bc790(int this_, int a2);  // __thiscall
unsigned long FUN_004bc7e0(char* a1, int a2, char a3, char a4);
int FUN_004bc950(int this_, int a2, int a3);  // __thiscall
unsigned int FUN_004bc990(unsigned int a1);  // __stdcall
unsigned int FUN_004bc9c0(unsigned int a1);  // __stdcall
unsigned int FUN_004bc9f0(unsigned int a1);  // __stdcall
unsigned int FUN_004bca20(unsigned int a1);  // __stdcall
int FUN_004bca60(int a1, int a2);
int FUN_004bcac0(unsigned int a1);  // __thiscall
char FUN_004bcb20();
void FUN_004bcb60(int a1, int a2);
int FUN_004bcc10();
char FUN_004bcd00(int this_, int a2);  // __thiscall
int FUN_004bcd30(int this_, int a2);  // __thiscall
eRank UnkSetUpPlayerNicelyDressedModel(int a1, eRank rank, eNation nation, int healthLevel);
int FUN_004bd520();
char FUN_004bd600();
unsigned int FUN_004bd640(unsigned int a1);  // __stdcall
unsigned int FUN_004bd700(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);  // __stdcall
int FUN_004bd7a0(float a1);  // __stdcall
unsigned int FUN_004bd880(unsigned int a1);  // __stdcall
char FUN_004bd940();
unsigned int FUN_004bdaa0(unsigned int ppssStr);  // __stdcall
int FUN_004bdb30(unsigned int a1, unsigned int a2);  // __fastcall
unsigned int FUN_004bdbc0(unsigned int a1);  // __stdcall
char FUN_004bdc40();
char FUN_004bdca0(char* a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int a10, int a11, int a12, int a13);
unsigned int FUN_004bdd90(unsigned int a1, unsigned int a2);  // __stdcall
unsigned int FUN_004bde20(unsigned int a1);  // __stdcall
char FUN_004bdf20();
int FUN_004bdfc0();
unsigned int FUN_004be0c0(unsigned int a1);  // __stdcall
unsigned int FUN_004be140(unsigned int a1, unsigned int a2, char a3);
unsigned int FUN_004be3f0(unsigned int a1, char* Str1, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, char a8, unsigned int a9, unsigned int a10, unsigned int a11, unsigned int a12);  // __stdcall

#endif
