// Partly written (u101 wrote WaterSparkle and the two globals; u102 is not finished). The rest was seeded from the
// prototypes on record: earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_WATERSPARKLE_H
#define RENDER_WATERSPARKLE_H

#include <NiNode.h>
#include <NiPoint2.h>

#include "core/String.h"
#include "game/GameTypes.h"

// A sun sparkle drifting over the water, with the swirl model (SwirlModel) it sometimes leaves behind; render/Water
// keeps two. The settings are the WATERSPARKLE group of an ini file (FUN_004e4660).
class WaterSparkle {
public:
    WaterSparkle() : m_seed(7) {
        m_bShipBattle = false;
        m_bActive = false;
        m_lastTime = 0.0f;
        m_seed = (unsigned int)(size_t)this;
        m_direction = NiPoint2(0.7071f, 0.7071f);
        m_battleScale = 1.0f;
    }
    ~WaterSparkle();

    void Update(float time);
    // Builds the sparkle's geometry if it has none, and starts it over.
    void Reset();

    void Stop() {
        Reset();
        m_spSparkle->SetAppCulled(false);
        m_bActive = false;
        if (m_spSparkle != NULL) {
            m_spSparkle->SetAppCulled(true);
            m_spSwirl->SetAppCulled(true);
        }
    }

    bool m_bActive;
    NiNodePtr m_spSparkle;
    float m_lastTime;
    float m_speed;
    float m_distance;           // travelled, up to SparkleTravelDistance
    NiPoint2 m_direction;
    unsigned int m_seed;        // of its random numbers
    float m_scale;
    float m_battleScale;        // SparkleBattleScale in a ship battle, else 1
    unsigned int m_texture;     // of the SparkleTextures animation
    unsigned int m_textureFrames;
    float m_swirlStartTime;
    NiNodePtr m_spSwirl;
    bool m_bShipBattle;
};

extern float g_sparkleBattleScale;          // 3264b8: SparkleBattleScale
extern bool g_bSwirlDisableShipBattle;      // 3264bc: SwirlDisableShipBattle

// Reads the water sparkle settings from the ini file (the String is the callee's).
unsigned int FUN_004e4660(String iniFile);
// void * __thiscall _$_t31tlInstanceBankResourceDirectory2Z10nglTextureZ13tlFixedString_0(void * this, char a2)  (a member function or a name that is not a C++ identifier: declare it properly)
int FUN_004e4d30();
int FUN_004e4f70(int a1, float a2);  // __stdcall
char FUN_004e5240();
char FUN_004e52c0();
int FUN_004e5440(int a1, float a2);  // __stdcall
char FUN_004e54b0();
int FUN_004e5530(float a1);  // __stdcall
char FUN_004e6150();
char FUN_004e6260();
int FUN_004e6290(void* a1, char a2);  // __thiscall
char FUN_004e62b0();
int FUN_004e6300(void* a1, char a2);  // __thiscall
char FUN_004e6320();
int FUN_004e6360(void* a1, char a2);  // __thiscall
char FUN_004e63c0();
int FUN_004e63e0(void* a1, char a2);  // __thiscall
// e6420 is NiTMapBase::RemoveAll (engine; checks/names/core.tsv).
char FUN_004e6480();
int FUN_004e64f0(void* a1, char a2);  // __thiscall
int FUN_004e6540(void* a1, char a2);  // __thiscall
int FUN_004e6560(void* a1, char a2);  // __thiscall
int FUN_004e6580(void* a1, char a2);  // __thiscall
// FUN_004e65a0 and FUN_004e6770 are LandscapeManager's constructor and destructor (terrain/LandscapeConfig.h).

#endif
