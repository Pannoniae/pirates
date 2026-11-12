// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef CORE_REMARKS_H
#define CORE_REMARKS_H

#include "game/GameTypes.h"

int FUN_004f74e0();
char FUN_004f7630();
char FUN_004f76e0();
char FUN_004f7730();
char FUN_004f7750();
char FUN_004f7780();
int FUN_004f77b0(void* Src, int a2, int a3);  // __thiscall
int FUN_004f7a30(void* Src, int a2, int a3, int a4);  // __thiscall
int FUN_004f7b60(unsigned int a1, unsigned int a2);  // __fastcall
unsigned int struct2_4F90B0(struct2* this_, unsigned int a1, void** pNewItem);
char FUN_004f7bc0();
char FUN_004f7be0();
int FUN_004f7c50(void* Src, int a2);  // __stdcall
char FUN_004f7cc0();
int FUN_004f7d20(void* a1, char a2);  // __thiscall
char FUN_004f7d60();
int FUN_004f7dc0(void* a1, char a2);  // __thiscall
unsigned int FUN_004f7e00(unsigned int a1);  // __stdcall
int FUN_004f7ed0();
int FUN_004f7f80();
char FUN_004f7fe0();
int PtFuncCompare(void* a1, void* a2);
char FUN_004f80b0();
int FUN_004f8110(int Buffer);  // __stdcall
int FUN_004f8250(unsigned long NumberOfBytesRead);  // __stdcall
int FUN_004f83a0(int lDistanceToMove, unsigned long dwMoveMethod);  // lDistanceToMove is LONG; __stdcall
int FUN_004f8460();
unsigned int FUN_004f84d0(unsigned int a1);  // __stdcall
int FUN_004f85e0(short Buffer, int a2);  // __stdcall
int FUN_004f8700(void* lpBuffer, int a2);  // __stdcall
int FUN_004f87c0(unsigned int a1);  // __thiscall
char FUN_004f8830();
char FUN_004f8880();
int FUN_004f88d0(int lpBuffer, int a2);  // lpBuffer is LPCVOID; __stdcall
char FUN_004f8900();
int FUN_004f8980(void* lpBuffer);  // __stdcall
int FUN_004f8a00(void* lpBuffer);  // __stdcall
char FUN_004f8a90();
void OutputDebugStringF(char* psFormat, ...);
int FUN_004f8b80(char* Format, ...);
void OutputDebugString(const char* lpOutputString);
bool OutputRemarksF2(char* psFormat, ...);
char FUN_004f8c10();
int FUN_004f8c70(char* a, char* b);
char FUN_004f8cf0();
char FUN_004f8dc0();
bool OutputRemarksVF(char* a1, int a2, char* a3, int args);  // args is va_list
bool OutputIniParserRemarksF(char* psFormat, ...);
void FUN_004f8f50(int a1);
char FUN_004f8fa0(int a1, char* arg4);  // __stdcall
int FUN_004f9230(char* Str, int a2);  // __thiscall
char FUN_004f96a0(char* a1, int a2);
unsigned int FUN_004f9710(struct2* result);  // __fastcall
char FUN_004f9790(int a1, int a2, int a3);
char FUN_004f9820(int a1, char* a2, int a3);
int FUN_004f98b0(char* Str2, int a2);  // __stdcall
char FUN_004f9950(int a1, char* Str2, void** a3);
char FUN_004f9a30(int a1, char* Str2, int* a3);
int FUN_004f9ac0(char* Str2, int a2);  // __stdcall
int FUN_004f9b60(char* Str2, int a2);  // __stdcall
char FUN_004f9c00(char* a1, int a2, int ppssStr);
int FUN_004f9cb0(unsigned int a1, unsigned int a2);  // __thiscall
char FUN_004f9d60();
char FUN_004f9e10(char* a1, int arg0, char a3);
char FUN_004fa440();
char FUN_004fa470();
int FUN_004fa4a0(void* a1, char a2);  // __thiscall
int FUN_004fa4d0(unsigned int a1);  // __thiscall
int FUN_004fa550(void* a1, char a2);  // __thiscall
int FUN_004fa570();
void FUN_004fa610(int a1);

#endif
