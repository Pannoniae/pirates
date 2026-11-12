// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_SHIPSHADERS_H
#define RENDER_SHIPSHADERS_H

#include <NiCamera.h>
#include <NiNode.h>

#include "core/String.h"
#include "game/GameTypes.h"

// Renders the scene mirrored in a flat surface (water, a polished floor) into a texture the surface's shader reads.
class Reflection {
public:
    Reflection();
    ~Reflection();
    void Init(NiAVObject* surface, NiCamera* camera);
    void Release();
    // Draws m_spScene, seen from the mirrored camera, with the reflected object in it.
    void Render(NiAVObject* reflected);

    NiObjectPtr m_spUnk00;
    NiAVObject* m_pSurface;
    NiNodePtr m_spScene;
    NiCamera* m_pCamera;
    NiCameraPtr m_spCamera;     // the mirrored camera
    int m_unk14;
    NiAVObject* m_pReflected;
};

// The screenshot writer FUN_004d5860 makes at start-up (its constructors name "ScreenShot" and "PiratesScreenShot");
// after Print Screen the frame loop calls Take when screenshots are allowed.
class ScreenShot {
public:
    virtual ~ScreenShot();
    virtual void Take();

    String m_unk4;
    bool m_unk8;
};

class PiratesScreenShot : public ScreenShot {
public:
    PiratesScreenShot();  // d5860

    bool m_bUnkC;  // set by Alt+Print Screen
};

extern PiratesScreenShot* g_pScreenShot;  // 4c9de4

int FUN_004d45c0(void* a1, char a2);  // __thiscall
int FUN_004d45e0(void* a1, char a2);  // __thiscall
char FUN_004d4600();
int FUN_004d4620(void* a1, char a2);  // __thiscall
int FUN_004d4660(void* a1, char a2);  // __thiscall
int FUN_004d46a0(void* a1, char a2);  // __thiscall
int FUN_004d46e0(void* a1, char a2);  // __thiscall
// The shader a kind of surface uses, chosen by the device's capabilities when it is made (vtable 70df34, shared by the
// four kinds below; slots d4790, d47c0, d47f0, d4870 not read yet). InitEngine makes one of each into
// g_shaderChoices, in this order; deleted without a destructor.
class ShaderChoice {
public:
    virtual void UnkSlot0();
    virtual void UnkSlot1();
    virtual void UnkSlot2();
    virtual void UnkSlot3();

    const char* m_shaderName;
};
// "SailShaderNSF", or "SailShaderNSF_MultiPass" below 4 texture stages.
class SailShaderChoice : public ShaderChoice {
public:
    SailShaderChoice();  // d4950
};
// "TOceanWater_11" / "_14" / "_20" by the pixel shader version.
class OceanWaterShaderChoice : public ShaderChoice {
public:
    OceanWaterShaderChoice();  // d48e0
};
// "TShipHull_11", or none below pixel shader 1.0.
class ShipHullShaderChoice : public ShaderChoice {
public:
    ShipHullShaderChoice();  // d4890
};
// "EnvironmentMapNSF", or "EnvMapMultiPassNSF" below 3 texture stages.
class EnvironmentMapShaderChoice : public ShaderChoice {
public:
    EnvironmentMapShaderChoice();  // d4720
};
enum {
    SHADER_CHOICE_SAIL = 0,
    SHADER_CHOICE_OCEAN_WATER = 1,
    SHADER_CHOICE_SHIP_HULL = 2,
    SHADER_CHOICE_ENVIRONMENT_MAP = 3,
    SHADER_CHOICE_COUNT = 4,
};
extern ShaderChoice** g_shaderChoices;  // 4c97c8: new[SHADER_CHOICE_COUNT]

char FUN_004d4790();
char FUN_004d47c0();
char FUN_004d47f0();
char FUN_004d4870();
char FUN_004d4a10();
char FUN_004d4a20();
// Deletes g_pBaseAssetIndex and unmounts every other asset index.
void ShutdownAssetIndexes();
char FUN_004d4aa0();
// d4b00 is AssetIndex's constructor (core/AssetIndex.h).
char FUN_004d4bb0();
char FUN_004d4be0();
int FUN_004d4c60(void* a1, char a2);  // __thiscall
int FUN_004d4cb0(int this_);  // __thiscall
void* FUN_004d4d80(void* this_, char a2);  // __thiscall
int FUN_004d4da0();
int FUN_004d4e00();
char FUN_004d4f10();
char FUN_004d51c0();
char FUN_004d5270();
char FUN_004d5330();
char FUN_004d5480();
char FUN_004d5590();
int FUN_004d5810(void* a1, char a2);  // __thiscall
char FUN_004d5840();
char FUN_004d5850();
int FUN_004d5860(void* Src);  // __fastcall
char FUN_004d58b0();
char FUN_004d5910();
void* VisitShipwrightCore(int upgrade, shipwright* pShipwright, int cityIndex);
void FUN_004d5b90(shipwright* pShipwright);
int FUN_004d5bd0(shipwright* pShipwright);  // returns HCURSOR
int FUN_004d6330(shipwright* pShipwright);  // returns HCURSOR; __stdcall
char FUN_004d65b4();

#endif
