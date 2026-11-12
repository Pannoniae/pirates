// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_SKY_H
#define RENDER_SKY_H

#include <NiCamera.h>
#include <NiMatrix3.h>

#include "game/GameTypes.h"
#include "render/FEntity.h"
#include "render/Renderer.h"

class NiCamera;

// The sky dome model over the scene: a sky box (its constructor builds the SkyBox part first) with more.
struct UnkSkyDome : public SkyBox {
    UnkSkyDome(NiCamera* camera, const char* path, float a3, char a4, unsigned int a5);
    ~UnkSkyDome();

    // NULL while the model is not loaded.
    NiNode* GetRoot() const {
        if (m_pEntity == NULL) {
            return NULL;
        }
        return m_pEntity->GetRoot();
    }

    unsigned char unk18[0x10];
};

// A sky object made with the world scene (sun or clouds); its class is not known yet.
struct UnkSkyObject {
    explicit UnkSkyObject(NiPointer<NiCamera> camera);
    ~UnkSkyObject();

    unsigned char unk0[0x5c];
};

extern UnkSkyDome* g_pUnkSkyDome;  // 4c9dec

// d94f0 and d9630 are UnkSkyDome's constructor and destructor.
// Swaps the sky dome model for the .nif (the duel: "skydome_lateday.nif", "skydome_night.nif"); sky in EAX.
void FUN_004d96a0(UnkSkyDome* sky, const char* path, float a3);
unsigned int FUN_004d9730(unsigned int a1);  // __stdcall
char FUN_004d9850();
int FUN_004d9af0(int a1, float a2);  // __stdcall
char FUN_004d9bc0();
char FUN_004d9be0();
// d9bf0 and d9c80 are UnkSkyObject's constructor and destructor.
unsigned int FUN_004d9d40(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8);  // __stdcall
char FUN_004d9f50();
unsigned int FUN_004d9f90(unsigned int a1);  // __stdcall
char FUN_004da1e0();
char FUN_004da6a0();
char FUN_004da810();
char FUN_004da940();
char FUN_004daa10();
char FUN_004daa70();
int FUN_004dad10(int a1, char* Str2, size_t MaxCount, int a4, int a5);
// The rotation by three angles (radians), one about each axis.
NiMatrix3 MakeEulerRotation(float angle0, float angle1, float angle2);
char FUN_004dae80();
char FUN_004dafc0();
char FUN_004db0a0();
int GetDirectionFromVector(int xPosLo, int yPosLo);
int SafeGetAxisAlignedDistance(int heading, int distance);
int GetHeadingFromVector(int sxDist, int syDist);

// A heading (2^32 to a full turn) in degrees, for kHudModel's rotation.
inline float HeadingToDegrees(int heading)
{
    return (float)(heading * (360.0 / 4294967296.0));
}

#endif
