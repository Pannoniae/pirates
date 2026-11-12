// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef INPUT_INPUT_H
#define INPUT_INPUT_H

#include "game/GameTypes.h"

int FUN_0042c0e0(void* a1, char a2);  // __thiscall
int FUN_0042c110(void* a1, char a2);  // __thiscall
bool OutputMenuRemarksF(char* psFormat, ...);
bool FilterInputMessage(unsigned int msg, int wParam, int lParam);  // wParam is WPARAM; lParam is LPARAM
int FUN_0042c4b0();
unsigned int FN_WAITKEY(unsigned int a1);
unsigned int FUN_0042c590(short a1, unsigned int a2, unsigned int a3);
char FUN_0042c5e0();
char FUN_0042c610();
int FUN_0042c6f0(int a1, int a2);
int FUN_0042c750(char* Str1);  // __fastcall
char FUN_0042c770();
char FUN_0042c880();
char FUN_0042ca40();
char FUN_0042cb80();
char FUN_0042cc60();
char FUN_0042ceb0();
char FUN_0042cf90();
char FUN_0042d120();
char FUN_0042d270();
int FUN_0042d320(char* psInputType);
int FUN_0042d460(unsigned int a1);  // __thiscall
unsigned int FUN_0042d490(unsigned int a1);
double UnkGetGamepadInput(unsigned int a1, unsigned int a2);
void FUN_0042d890(int a1);
int FUN_0042d9a0();
bool isSpaceOrNul(int c);
int FUN_0042dc50(char* pStr);
void FUN_0042dd40();
void FUN_0042df80(char* psFilePath);
int GetRawInput(char* psInputType);
int GetInputWithMap1(char* psInputType);
int FUN_0042e4a0(int a1, int a2, char* Format, char ArgList);
bool FUN_0042e4f0();
char FUN_0042e730(int a1);

#endif
