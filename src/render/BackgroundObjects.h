// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_BACKGROUNDOBJECTS_H
#define RENDER_BACKGROUNDOBJECTS_H

#include "game/GameTypes.h"

class NiAVObject;
class SceneModel;

char FUN_004c1480();
class SceneModel;
// Whether the two models' roots collide (an NiCollisionGroup of the one as collider and the other as collidee).
bool ModelsCollide(SceneModel* collider, SceneModel* collidee);
// Lays the texture on the ground with the model (land/ passes "Projected.nif"), at a world position and heading
// (u020's reading of its callers; a7 in AL).
void FUN_004c1ac0(SceneModel* model, int x, int y, int heading, int size, const char* texture, bool a7);
unsigned int FUN_004c2120(unsigned int a1, unsigned int a2, unsigned int a3);  // __stdcall
// c2200 is SceneModel::SetOpacity (render/EffectManager.h).
int FUN_004c2380();
int FUN_004c23d0(void* a1, char a2);  // __thiscall
unsigned int FUN_004c2470(unsigned int a1);  // __stdcall
int FUN_004c24e0();
unsigned int FUN_004c2510(unsigned int a1, unsigned int a2);  // __stdcall
char FUN_004c2600();
char FUN_004c26f0();
char FUN_004c2770();
char FUN_004c27a0();
// Alpha testing (greater than the reference) on every alpha property of the object and the nodes below it.
void SetAlphaTestReference(NiAVObject* object, unsigned char reference);
int FUN_004c28b0(void* a1, char a2);  // __thiscall
int FUN_004c28f0(void* a1, char a2);  // __thiscall
int FUN_004c2930(void* a1, char a2);  // __thiscall
int FUN_004c2950(void* a1, char a2);  // __thiscall
// int __cdecl ?_Release@_NonReentrantLock@details@Concurrency@@QAEXXZ(void)  (a member function or a name that is not a C++ identifier: declare it properly)
int FUN_004c2980(void* a1, char a2);  // __thiscall
int FUN_004c29b0(void* a1, char a2);  // __thiscall
int FUN_004c29f0(void* a1, char a2);  // __thiscall
int FUN_004c2a30(void* a1, char a2);  // __thiscall
int FUN_004c2a60(void* a1, char a2);  // __thiscall
int FUN_004c2a90(void* a1, char a2);  // __thiscall
int FUN_004c2ac0(void* a1, char a2);  // __thiscall
int FUN_004c2af0(void* a1, char a2);  // __thiscall
char FUN_004c2b10();
int FUN_004c2b60(void* a1, char a2);  // __thiscall
char FUN_004c2cd0();
char FUN_004c2d20();
char FUN_004c2d70();
int FUN_004c2e10(void* a1, char a2);  // __thiscall
int FUN_004c2e40(void* a1, char a2);  // __thiscall
char FUN_004c2e80();
int FUN_004c2ea0(void* a1, char a2);  // __thiscall
unsigned int FUN_004c2f00(unsigned int a1, unsigned int ppssStr);  // __stdcall
int FUN_004c2f70();
char FUN_004c2fc0();
int FUN_004c3000(unsigned int a1, unsigned int a2);  // __fastcall

#endif
