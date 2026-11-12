// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef CORE_VIRTUALSTREAM_H
#define CORE_VIRTUALSTREAM_H

#include "game/GameTypes.h"

int FUN_004fcbe0();
unsigned int virtualStream1_unk1(virtualStream* this_, int a1, int a2, unsigned int a3);
void* virtualStream1_cloneBuffer(virtualStream* this_);  // __thiscall
void virtualStream1_flushBuffer(virtualStream* this_);
unsigned long virtualStream1_read(virtualStream* this_, void* pBuffer, unsigned long byteCount);  // __thiscall
int virtualStream1_write(virtualStream* this_, void* pData, unsigned long byteCount);  // __thiscall
unsigned int virtualStream1_seek(virtualStream* this_, int a2, int a3);  // __thiscall
int FUN_004fd020(int a1, int a2, char a3, char a4);
int FUN_004fd180();
unsigned int FUN_004fd260(unsigned int a1);  // __stdcall
int FUN_004fd340(int a1);
bool FUN_004fd440(int a1, int a2, void** a3);
unsigned int FUN_004fd4c0(unsigned int a1, unsigned int a2);  // __stdcall
unsigned int FUN_004fd5e0(void** a1);  // __stdcall
unsigned int FUN_004fd630(unsigned int a1);  // __stdcall
char FUN_004fd6c0();
char FUN_004fd730();
int FUN_004fd780(void* a1, char a2);  // __thiscall
unsigned int FUN_004fd7b0(unsigned int a1, unsigned int a2, void** a3);  // __stdcall
unsigned int FUN_004fd810(unsigned int a1, unsigned int a2);  // __stdcall
unsigned int struct2_4C3730(struct2* this_, int* a2, void*** ppssStr);
int FUN_004fd930(void* Src, int a2, int a3);  // __thiscall
char FUN_004fda70();
int FUN_004fdbe0(const char* lpWindowName, int a2);  // __thiscall
int FUN_004fdc60(unsigned int a1);  // __stdcall
void FUN_004fdca0(char* eax0, int a2);
char FUN_004fdf40();
char FUN_004fe030();
char FUN_004fe080();
int FUN_004fe190(int a1, void* a2, int a3, int a4);
char FUN_004fe220();
int FUN_004fe2a0(void* a1, char a2);  // __thiscall
char FUN_004fe2d0();
char FUN_004fe360();
char FUN_004fe3a0();
int FUN_004fe510(int a1, int a2, int a3);
char FUN_004fe5e0();
char FUN_004fe720();
int FUN_004fe7f0(int a1, void* Src);  // __stdcall
int FUN_004fe9c0(void* lpData, int a2);  // __stdcall
int FUN_004ff020(const char* lpFileName, int a2);  // __stdcall
char FUN_004ff0d0();
unsigned long ProgressRoutine(LARGE_INTEGER a1, LARGE_INTEGER a2, LARGE_INTEGER a3, LARGE_INTEGER a4, unsigned long a5, unsigned long a6, void* a7, void* a8, void* a9);  // __stdcall
int FUN_004ff290(void* a1, char a2);  // __thiscall
char FUN_004ff2b0();
char FUN_004ff350();

#endif
