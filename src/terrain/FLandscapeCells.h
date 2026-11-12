// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TERRAIN_FLANDSCAPECELLS_H
#define TERRAIN_FLANDSCAPECELLS_H

#include <NiNode.h>

#include "game/GameTypes.h"

class NiPoint2;

char FUN_00513e20();
char FUN_00513e60();
char FUN_00513e90();
char FUN_00513ed0();
char FUN_00513f00();
// The 8-byte object InitEngine makes into g_pUnkNodeList (u122's): a list object (vtable 711994, deleted through
// its virtual destructor) and a node of its own. Only what InitEngine and ShutdownEngine need.
class UnkNodeListBase {
public:
    virtual ~UnkNodeListBase();
};
class UnkNodeList {
public:
    UnkNodeList();  // 513f40
    ~UnkNodeList() {
        if (m_pList != NULL) {
            delete m_pList;
            m_pList = NULL;
        }
        m_spNode = NULL;
    }

    UnkNodeListBase* m_pList;
    NiNodePtr m_spNode;
};
extern UnkNodeList* g_pUnkNodeList;  // 4c97cc
unsigned int FUN_00513fe0(unsigned int a1, unsigned int a2);  // __stdcall
int FUN_00514060(void* a1, char a2);  // __thiscall
int FUN_00514090(int a1, int a2, int a3, int a4, int a5, float a6, int a7, float a8, char a9);  // __thiscall
char FUN_005141c0();
char FUN_00514220();
char FUN_00514240();
char FUN_00514260();
char FUN_005142c0();
int FUN_00514310(size_t Size);  // __stdcall
unsigned int FUN_00514430(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);  // __stdcall
char FUN_00514520();
int FUN_00514780(float a1);  // __stdcall
char FUN_005147a0();
char FUN_00514960();
char FUN_00514a80();
// Segments a0-a1 and b0-b1 in the plane; where they cross goes to *hit.
bool IntersectSegments2D(NiPoint2 a0, NiPoint2 a1, NiPoint2 b0, NiPoint2 b1, NiPoint2* hit);
// The distance from point to the segment start-end, in the plane.
float DistanceToSegment2D(NiPoint2 point, NiPoint2 start, NiPoint2 end);
char FUN_00514f80();
char FUN_00515140();
char FUN_00515270();
char FUN_00515410();
char FUN_005154a0();
char FUN_005154e0();
char FUN_00515540();
char FUN_005155b0();

#endif
