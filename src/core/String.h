// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef CORE_STRING_H
#define CORE_STRING_H

#include "game/GameTypes.h"

char FUN_004f17f0();
char FUN_004f1810();
void** string_setFromTrimmedSubstringS(void** ppssDest, void** ppssSrc, int index, int length);
void** string_setFromSubstringFromCharS(void** ppssDest, void** ppssSrc, int* pIndex, char c);
unsigned int FUN_004f1930(unsigned int a1, unsigned int a2, char a3);  // __stdcall
char FUN_004f1a10();
void string_trimEnd(void** ppssStr);  // __stdcall
int FUN_004f1b70(unsigned int a1, unsigned int a2);  // __fastcall
int FUN_004f1ba0(int a1, char* Str);  // __stdcall
int FUN_004f1c20();
int FUN_004f1c80(unsigned int a1, unsigned int a2);  // __fastcall
char FUN_004f1cc0();
char FUN_004f1d50();
int FUN_004f1dc0(char* SubStr);  // __stdcall
int FUN_004f1e40(unsigned int a1);  // __stdcall
int FUN_004f1ec0(int a1, void* Src);  // __stdcall
unsigned int FUN_004f1f80(char a1);  // __stdcall
char FUN_004f20a0();
int FUN_004f20d0(int a1, char* SubStr, void* Src);  // __stdcall
int FUN_004f22c0(char** a1, int a2);  // __stdcall
unsigned int FUN_004f24f0(unsigned int a1);  // __stdcall
int FUN_004f2530(int a1, char* SubStr);  // __stdcall
int string_format(void** this_, char* psFormat, ...);
int string_vsformat(void** this_, char* psFormat, int args);  // args is va_list; __stdcall
char FUN_004f2aa0();
char FUN_004f3050();
char FUN_004f30a0();
void string_setFromSubstringS(void** ppssDest, void* pssSrc, int index, int length);
char FUN_004f3130();
unsigned int FUN_004f31c0(unsigned int a1, unsigned int a2);  // __stdcall
int FUN_004f3270(unsigned int a1, unsigned int a2);  // __fastcall
int FUN_004f32b0(unsigned int a1, unsigned int a2);  // __fastcall
void string_resize(void** pssStr, int newCapacity);
void string_setLength(void** pssStr, int newLength);
int FUN_004f3390(unsigned int a1, unsigned int a2);  // __fastcall
char FUN_004f33d0();
int FUN_004f3450(unsigned short* Str);  // __stdcall
char FUN_004f34c0();
int FUN_004f3540(int a1, int a2, char* Count);  // __fastcall
int FUN_004f3560(int a1, size_t Count, int a3);  // __stdcall
char FUN_004f3a80();
char FUN_004f3ad0();
void FUN_004f3b00(int a1, int a2, int a3, int a4);
unsigned int FUN_004f3b90(unsigned int a1);  // __stdcall
char FUN_004f3bf0();
int FUN_004f3c60();
unsigned int FUN_004f3ca0(void** a1, void* Src);  // __thiscall
int FUN_004f3d30(short Src);  // __stdcall
char FUN_004f3d90();
int FUN_004f3e10(unsigned int a1);  // __thiscall
char FUN_004f3e30();
char FUN_004f3e90();
int FUN_004f3ee0(unsigned int a1);  // __thiscall
int FUN_004f3f40(int a1, void* a2, int a3, int hInstance, int a5, int a6, int a7, int a8, int a9);  // a2 is CHAR; hInstance is HINSTANCE
int FUN_004f4010(int a1);  // returns WPARAM
int FUN_004f40c0(int nExitCode);  // __stdcall
int FUN_004f40f0();
char FUN_004f4210();
char FUN_004f4260(int a1, int arg0, char* a3);
char RegisterSaveFileAssociation(char* a1);
void** FUN_004f46e0(void** a1);
char FUN_004f47b0();

#endif
