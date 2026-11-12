// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_SHIPSHADERS_H
#define RENDER_SHIPSHADERS_H

#include "game/GameTypes.h"

int FUN_004d45c0(void* a1, char a2);  // __thiscall
int FUN_004d45e0(void* a1, char a2);  // __thiscall
char FUN_004d4600();
int FUN_004d4620(void* a1, char a2);  // __thiscall
int FUN_004d4660(void* a1, char a2);  // __thiscall
int FUN_004d46a0(void* a1, char a2);  // __thiscall
int FUN_004d46e0(void* a1, char a2);  // __thiscall
int FUN_004d4720();
char FUN_004d4790();
char FUN_004d47c0();
char FUN_004d47f0();
char FUN_004d4870();
int FUN_004d4890();
int FUN_004d48e0();
int FUN_004d4950();
char FUN_004d4a10();
char FUN_004d4a20();
int FUN_004d4a30();
char FUN_004d4aa0();
unsigned int FUN_004d4b00(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5);  // __stdcall
char FUN_004d4bb0();
char FUN_004d4be0();
int FUN_004d4c60(void* a1, char a2);  // __thiscall
int FUN_004d4cb0(int this_);  // __thiscall
void* FUN_004d4d80(void* this_, char a2);  // __thiscall
int FUN_004d4da0();
int FUN_004d4e00();
char FUN_004d4e60();
unsigned int FUN_004d4eb0(unsigned int a1);  // __stdcall
char FUN_004d4f10();
int FUN_004d4fe0(float a1);  // __stdcall
char FUN_004d51c0();
char FUN_004d5270();
char FUN_004d5330();
char FUN_004d5480();
char FUN_004d5590();
int FUN_004d5810(void* a1, char a2);  // __thiscall
char FUN_004d5840();
char FUN_004d5850();
int FUN_004d5860(void* Src);  // __fastcall
char FUN_004d58b0();
char FUN_004d5910();
void* VisitShipwrightCore(int upgrade, shipwright* pShipwright, int cityIndex);
void FUN_004d5b90(shipwright* pShipwright);
int FUN_004d5bd0(shipwright* pShipwright);  // returns HCURSOR
int FUN_004d6330(shipwright* pShipwright);  // returns HCURSOR; __stdcall
char FUN_004d65b4();

#endif
