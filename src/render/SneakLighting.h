// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
// SneakShadows below was written from its callers (u063).
#ifndef RENDER_SNEAKLIGHTING_H
#define RENDER_SNEAKLIGHTING_H

#include "game/GameTypes.h"

class SceneModel;

// The town sneaking game's shadows, one object (g_pSneakShadows, made by FUN_004914e0). The models of the town are
// added once; the lists are refilled each frame with what is drawn.
class SneakShadows {
public:
    // The light levels of sneak.ini's IntesityMod, RedGreenMod and Ambient.
    void SetLightLevels(float intensityMod, float redGreenMod, float ambient);
    // A model of the town, added once when the town is set up.
    void AddStaticModel(SceneModel* model);
    // Empties the lists of the frame.
    void ClearFrameLists();
    // On only with pixel shaders.
    void Enable(bool on);

    unsigned char m_unk000[0x24c];
    bool m_bEnabled;
    unsigned char m_unk24d[0x2f4 - 0x24d];
};
typedef char _check_size_SneakShadows[sizeof(SneakShadows) == 0x2f4 ? 1 : -1];

extern SneakShadows* g_pSneakShadows;  // 4cac58

unsigned int FUN_004db3d0(unsigned int a1, unsigned int a2, unsigned int a3);
char FUN_004db570();
char FUN_004db5d0();
char FUN_004db7e0();
char FUN_004db8b0();
// db9a0 is SneakShadows::SetLightLevels.
char FUN_004dba00();
char FUN_004dbba0();
char FUN_004dbda0();
char FUN_004dbec0();
char FUN_004dc090();
// dc190 is SneakShadows::AddStaticModel.
int FUN_004dc390();
char FUN_004dc3f0();
char FUN_004dc5a0();
// dcbf0 is SneakShadows::ClearFrameLists, dccd0 SneakShadows::Enable.
int FUN_004dcd30(void* a1, char a2);  // __thiscall
int FUN_004dcd50(void* a1, char a2);  // __thiscall
char FUN_004dcd70();

#endif
