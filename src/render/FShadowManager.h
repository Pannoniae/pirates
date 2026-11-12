// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_FSHADOWMANAGER_H
#define RENDER_FSHADOWMANAGER_H

#include <NiCamera.h>
#include <NiColor.h>

#include "game/GameTypes.h"

// The shadow manager (0x24 bytes) InitEngine makes for the world camera. Only what InitEngine needs.
class FShadowManager {
public:
    FShadowManager(NiCamera* camera, const NiColorA& unkColour);  // 50b1d0
    ~FShadowManager();                                            // 50b630

    // Sets the colour the shadows are drawn in and hands it to the shadow materials (u063).
    void SetShadowColor(NiColorA colour);                         // 50b690

    unsigned char m_unk00[0x10];
    NiColorA m_shadowColor;
    unsigned char m_unk20[0x24 - 0x20];
};
extern FShadowManager* g_pShadowManager;  // 4c97d0

// A texture the scene is drawn into (0x14 bytes; the screen flash's capture). Only what ShutdownEngine needs.
class RenderTexture {
public:
    ~RenderTexture();  // 50ba80: releases both and zeroes the rest

    NiObjectPtr m_spUnk00;
    NiObjectPtr m_spUnk04;
    int m_unk08;
    int m_unk0C;
    int m_unk10;
};

unsigned int FUN_0050b760(char a1);  // __stdcall
char FUN_0050b980();
unsigned int FUN_0050baf0(unsigned int a1, unsigned int a2);  // __stdcall
int FUN_0050bbc0(float a1);  // __stdcall
char FUN_0050bc90();
char FUN_0050be00();
char FUN_0050bef0();
char FUN_0050bf50();
char FUN_0050c1d0();
char FUN_0050c4a0();
char FUN_0050c4d0();
int FUN_0050c650();
int FUN_0050c680();
char FUN_0050c6b0();
int FUN_0050c6d0(float a1);  // __stdcall
int FUN_0050c740(float a1);  // __stdcall

#endif
