// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_FENTITY_H
#define RENDER_FENTITY_H

#include <NiNode.h>

#include "game/GameTypes.h"

// A loaded model in the world ("FEntity::Update"). Declared by render/Water (u101) as far as the sky boxes use it:
// the virtual functions in their slots, the root node. The unit's worker owns the rest.
class FEntity {
public:
    virtual ~FEntity();
    virtual void UnkVirtual04(void* a1, int a2);
    virtual void Load(const char* path, int a2, int a3);
    virtual void Update(float time);
    virtual void SetPosition(float x, float y, float z);
    virtual void SetScale(float scale, int a2);
    virtual void SetUnk30(bool on);

    NiNodePtr GetRoot() const { return m_spRoot; }

    unsigned char m_unk04[0x40];
    NiNodePtr m_spRoot;
    unsigned char m_unk48[0x38];
};

char FUN_0051dd80();
char FUN_0051e290();
char FUN_0051e2f0();
int FUN_0051e4d0(void* a1, char a2);  // __thiscall
char FUN_0051e4f0();
unsigned int FUN_0051e5e0(unsigned int a1);
void FUN_0051e6a0();
char FUN_0051e7d0();
char FUN_0051e870();
char FUN_0051ed00();
char FUN_0051ee00();
char FUN_0051eec0();
char FUN_0051eef0();
char FUN_0051ef70();
int FUN_0051efc0(void* a1, char a2);  // __thiscall
int FUN_0051f000(void* a1, char a2);  // __thiscall
int FUN_0051f040(void* a1, char a2);  // __thiscall
int FUN_0051f060(void* a1, char a2);  // __thiscall
char FUN_0051f090();
int FUN_0051f140(void* a1, char a2);  // __thiscall
char FUN_0051f160();
char FUN_0051f2f0();
char FUN_0051f330();
char FUN_0051f580();
char FUN_0051f6e0();
int FUN_0051f880(int a1, float a2);  // __stdcall
char FUN_0051fba0();
char FUN_0051fc70();
char FUN_0051fcf0();
char FUN_0051fd40();
char FUN_0051fd80();
int FUN_0051ff70(void* a1, char a2);  // __thiscall
int FUN_0051ffa0(void* a1, char a2);  // __thiscall
char FUN_0051ffd0();
char FUN_00520050();
char FUN_005200b0();
char FUN_00520190();
char FUN_005202b0();
int FUN_00520390(void* a1, char a2);  // __thiscall
char FUN_005203b0();
char FUN_00520490();
char FUN_00520670();
char FUN_005206a0();
int FUN_00520790(float a1, float a2, float a3);  // __stdcall
char FUN_00520800();
int FUN_00520810(float a1);  // __stdcall
char FUN_005208f0();
char FUN_005209b0();
char FUN_00520b00();
char FUN_00520bd0();
char FUN_00520cb0();
char FUN_00520cc0();
int FUN_00520cd0(float a1, int a2);  // __stdcall
int FUN_00520cf0(void* a1, char a2);  // __thiscall
int FUN_00520d20(void* a1, char a2);  // __thiscall
int FUN_00520e70(void* a1, char a2);  // __thiscall
char FUN_00520e90();

#endif
