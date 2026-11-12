// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TERRAIN_TERRAINSHADER_H
#define TERRAIN_TERRAINSHADER_H

#include <NiAVObject.h>
#include <NiTPointerList.h>

#include "game/GameTypes.h"
#include "terrain/LandscapeTypes.h"

// Declared in terrain/LandscapeTypes.h: the FLandscape virtuals of slots 1 to 5,
// FLandscapeStreamController::GetControlMode / SetControlMode / AddLandscape, GetFixedFunctionRenderMode,
// GetShaderRenderMode, UpdateSandColorConstants. NiTMap<unsigned char, String*>::SetAt and
// NiTPointerList<...>::~NiTPointerList are engine template code emitted here.

class UnkLandscapeCanopy;

void FUN_004ee4d0(UnkLandscapeCanopy* canopy);

// The canopy model (Landscape.ini [Canopy]) and its pool of instances (clones of the model) not in use.
class UnkLandscapeCanopy {
public:
    UnkLandscapeCanopy(NiAVObjectPtr spModel, unsigned int maxPoolSize);  // ee1c0
    ~UnkLandscapeCanopy() {
        FUN_004ee4d0(this);
    }

    // Clones the model into the pool until it holds count instances (at most m_maxPoolSize); returns how many
    // were added.
    int FillPool(unsigned int count);  // ee100
    NiAVObjectPtr GetModel() const {
        return m_spModel;
    }
    // Keeps an instance that is no longer drawn, while the pool has room (0: no limit).
    void ReturnInstance(NiAVObjectPtr spInstance) {
        if (m_pool.GetSize() < m_maxPoolSize || m_maxPoolSize == 0) {
            m_pool.AddHead(spInstance);
        }
    }

    NiAVObjectPtr m_spModel;
    unsigned int m_maxPoolSize;  // Landscape.ini CanopyPoolSize
    NiTPointerList<NiAVObjectPtr> m_pool;
};

unsigned int FUN_004ed8f0(unsigned int a1);  // __stdcall
char FUN_004ed9a0();
char FUN_004eda50();
char FUN_004edac0();
char FUN_004edb20();
char FUN_004edb40();
char FUN_004edb50();
char FUN_004edbe0();
int FUN_004edc00(void* a1, char a2);  // __thiscall
int FUN_004edc20(void* a1, char a2);  // __thiscall
int FUN_004edc40(void* a1, char a2);  // __thiscall
char FUN_004edc80();
char FUN_004edca0();
int FUN_004edcc0(void* a1, char a2);  // __thiscall
char FUN_004edd00();
char FUN_004edd10();
int FUN_004edd60(void* a1, char a2);  // __thiscall
int FUN_004edd90(void* a1, char a2);  // __thiscall
int FUN_004eddd0(void* a1, char a2);  // __thiscall
char FUN_004ede10();
char FUN_004edf70();
char FUN_004edfd0();
char FUN_004ee010();
int FUN_004ee230(void* a1, char a2);  // __thiscall
char FUN_004ee290();
// TODO(handoff): remove when game/CityEconomy.cpp is updated (FLandscapeStreamController::SetControlMode).
unsigned int FUN_004ee310(unsigned int a1);
char FUN_004ee3f0();
char FUN_004ee460();
void FUN_004ee510();
char FUN_004ee5d0();
char FUN_004ee610();
char FUN_004ee650();
char FUN_004ee9c0();
// Creates the shader objects that the fading shader render mode draws with.
void FUN_004eee00();
int FUN_004eefd0(void* a1, char a2);  // __thiscall
void FUN_004eeff0();
char FUN_004ef100();
char FUN_004ef750();
char FUN_004ef850();
char FUN_004ef9d0();
char FUN_004efc50();
char FUN_004efca0();
char FUN_004efcc0();
char FUN_004efcf0();
int FUN_004eff80(void* a1, char a2);  // __thiscall
char FUN_004f0040();
char FUN_004f0090();
int FUN_004f00d0(void* a1, char a2);  // __thiscall
int FUN_004f0110(void* a1, char a2);  // __thiscall
char FUN_004f0130();
char FUN_004f0160();
char FUN_004f0190();
char FUN_004f01c0();
char FUN_004f01f0();
char FUN_004f0210();
char FUN_004f0230();

#endif
