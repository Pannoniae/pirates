// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef UI_MESSAGEBOX_H
#define UI_MESSAGEBOX_H

#include "game/GameTypes.h"

unsigned int FUN_0042e900(unsigned int a1);
int FUN_0042f100(int a1, int a2);
int FUN_0042f7d0(int a1, int a2);  // __thiscall
int FUN_0042fc70();
void* FUN_0042fee0(int a1, char a2, int a3, int a4);
int UnkShowMsgOrAskPlayer(int a1, int a2, char* Str1, int a4, unsigned long a5, void* a6, void* a7, int a8, char a9, char a10);
int FUN_004311e0();
void stringint_map1_dispose(stringint_map* this_);  // __thiscall
void* FUN_00431360(void* this_, char a2);  // __thiscall
void stringint_map_dtor(stringint_map* this_, int a2);  // __thiscall
int FUN_004313c0(void* a1, char a2);  // __thiscall
char FUN_004313e0();
char FUN_004313f0();
int isdigit2(int c);
bool FUN_004314b0(int a1, int a2);

#endif
