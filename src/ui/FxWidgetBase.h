// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef UI_FXWIDGETBASE_H
#define UI_FXWIDGETBASE_H

#include <NiNode.h>

#include "game/GameTypes.h"

// The game's UI element (the image names the class "FxWidget"): a scene node, optionally loaded from a .nif or a
// .kfm, registered by name with a FxWidgetManager while it is shown. Every Fx* control derives from it. The members
// below are only what the callers written so far needed (u029); the fields are not read yet.
class FxWidget : public NiNode {
public:
    // name: registered with the manager (-1: none, 0: generated); modelPath: .nif / .kfm / .dds or 0. unk7 is
    // passed through from the derived constructors (0 for the scrollbar).
    FxWidget(const char* name, const char* modelPath, float x, float y, float z, float scale, int unk7);

    unsigned char m_unkFields[420];
};

int FUN_00506c30(void* a1, char a2);  // __thiscall
char FUN_00506c60();
char FUN_00506cd0();
char FUN_00506d00();
char FUN_00506d50();
char FUN_00506db0();
char FUN_00506e50();
int FUN_005071d0(void* a1, char a2);  // __thiscall
char FUN_005071f0();
int FUN_00507250(int a1, float a2, int a3);  // __stdcall
char FUN_00507290();
char FUN_005072d0();
char FUN_00507400();
char FUN_00507480();
char FUN_005074d0();
char FUN_00507520();
int FUN_00507570();
char FUN_005075c0();
char FUN_00507640();
char FUN_005076a0();
char FUN_00507790();
char FUN_005077f0();
char FUN_005079e0();
char FUN_00507a10();
char FUN_00507ac0();
char FUN_00507b90();
char FUN_00507c00();
char FUN_00507c90();
char FUN_00507d20();
char FUN_00507e00();
char FUN_00507ef0();
char FUN_00507fa0();
char FUN_00508110();

#endif
