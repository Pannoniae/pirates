// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_ENGINETAIL_H
#define RENDER_ENGINETAIL_H

class NiAVObject;

#include "game/GameTypes.h"

char FUN_00533b70();
// int __thiscall NiAVObject::Update(void * this, int a2, int a3)  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_00533d50();
unsigned int FUN_00533e70(unsigned int a1);  // __stdcall
char FUN_005340b0();
char FUN_005340e0();
char FUN_00534120();
void FUN_00534130(void* this_);  // __thiscall
int FUN_00534350(NiAVObject* object);  // the object is the this pointer
int FUN_00534a70(void* a1, char a2);  // __thiscall
int FUN_00535350(void* a1, char a2);  // __thiscall
int FUN_00535370(void* a1, char a2);  // __thiscall

#endif
