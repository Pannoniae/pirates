// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef CORE_TEXTFORMAT_H
#define CORE_TEXTFORMAT_H

#include "game/GameTypes.h"

int FUN_004f48a0(int a1, int hInstance, const char* lpWindowName, int a4, int a5, int a6, int a7);  // hInstance is HINSTANCE; __stdcall
int WndProc(void* hWnd, unsigned int Msg, int wParam, int lParam);  // returns LPARAM; wParam is WPARAM; lParam is LPARAM; __stdcall
int FUN_004f4b20(stream* this_, char* Str, eFileMode fileMode, eFileFlags fileFlags, int a5);  // __thiscall
int FUN_004f4c70(int a1, int ecx0, char* a3, eFileMode a4, eFileFlags a5, int a6, char a7);
int FUN_004f4de0(stream* this_);  // __thiscall
char FUN_004f4e50();
char FUN_004f4e60();
char FUN_004f4e80();
unsigned long FUN_004f4ea0(stream* this_, int pBuffer, unsigned long byteCount);  // __thiscall
bool AssetExists(char* psFilePath);
void* FUN_004f4f50(char* psFilePath, eFileFlags fileFlags);
int CopyFileTo(char* psSrcPath, char* psDestPath, bool bOverwrite);
unsigned int FUN_004f5290(unsigned int a1, unsigned int a2);
int FUN_004f5330(unsigned int a1);
char FUN_004f53b0();
int FUN_004f5480(char* psFilePath, int a2);
int FUN_004f5550();
char FUN_004f55a0();
int FUN_004f5640(void* a1, char a2);  // __thiscall
void struct2_resize(struct2* this_, unsigned int newCapacity);
void* struct2_4FBA30(struct2* this_, int index, void** pNewItem);
char FUN_004f5780();
unsigned int TextLoadTokens(unsigned int a1);  // __stdcall
char FUN_004f5bd0();
void FUN_004f5ce0(int a1, int* a2, int a3, char a4);
void* FUN_004f5db0(int a1, void** a2);  // __stdcall
void** FUN_004f5ef0(int this_, void** a2);  // __thiscall
bool FUN_004f5fe0(void* this_, int a2);  // __thiscall
int struct1_GetVariableIndex(struct1* this_, char* psVarName);
int struct1_setF(struct1* this_, char* psFormat, ...);
int struct1_appendF(struct1* a1, char* psFormat, ...);
int struct1_vsformat(struct1* this_, char* psFormat, int args, bool bAppend);  // args is va_list
void** struct1_formatCore(struct1* this_, char*** ppssFormat, int num2, int args);  // args is va_list; __stdcall
char FUN_004f6f40(int a1, void*** a2, void*** a3);
void** FUN_004f6fa0(struct1* pStruct1, void* a1, void*** a3);  // __stdcall

#endif
