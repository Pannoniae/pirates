// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_RENDERER_H
#define RENDER_RENDERER_H

#include "game/GameTypes.h"

int FUN_004ff360(float a1);  // __stdcall
int FUN_004ff450(unsigned int a1);  // __thiscall
char FUN_004ff4c0();
int FUN_004ff510(float a1, float a2);  // __stdcall
int FUN_004ff590(int a1, int a2, int a3);
int FUN_004ff5f0(float a1);  // __stdcall
int FUN_004ff650(float a1, float a2);
int FUN_004ff6b0(float a1);  // __stdcall
int FUN_004ff810();
char FUN_004ff890();
char FUN_004ff930();
char FUN_004ff9a0();
int FUN_004ffa00();
bool OutputFAxisRemarksF(char* psFormat, ...);
int FUN_004ffac0(char* Str2, int a2);  // __stdcall
unsigned int FUN_004ffbc0(char a1, unsigned int a2, unsigned int a3);  // __stdcall
char FUN_004ffd80();
char FUN_004ffe50();
int FUN_004ffe70();
int FUN_004fffb0();
int FUN_00500060(void* a1, char a2);  // __thiscall
int FUN_00500080(int a1, int a2, int a3, int a4, int a5, char a6);
int FUN_005002b0(void* a1, char a2);  // __thiscall
int FUN_005002d0();
bool GetSupportedShaderVersions(int* pVertexShaderVersion, int* pPixelShaderVersion);
bool AreShadersSupported();
int FUN_00500460();
int FUN_005004e0(char* a1, char* a2, char* a3);
int FUN_00500600();
char FUN_005006e0();
char FUN_00500730();
int FUN_005007e0();
int LoadTexture();
unsigned int FUN_00500920(unsigned int a1, unsigned int a2, unsigned int a3);
int FUN_00500950(float a1);
int FUN_005009f0(int a1);
char FUN_00500b10();
int FUN_00500b50();
int FUN_00500ba0(void* a1, char a2);  // __thiscall
unsigned int FUN_00500bf0();
char FUN_00500c60();
char FUN_00500ce0();
char FUN_00500ea0();
char FUN_00500f70();
char FUN_00501040();
char FUN_00501140();
char FUN_005012b0();
char FUN_00501370();
char FUN_00501490();
char FUN_005015e0();
unsigned int FUN_005016d0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7);
char FUN_005017e0();
char FUN_00501b40();
int FUN_00501cc0(int a1, char* Str, size_t MaxCount);
int FUN_00501d90(int a1, char* Str, size_t MaxCount, int a4);
unsigned int FUN_00501e50(unsigned int a1);
unsigned int FUN_00501f40(unsigned int a1, unsigned int a2);
char FUN_00502080();
int FUN_005021b0(void* a1, char a2);  // __thiscall
char FUN_005021e0();
char FUN_00502220();

#endif
