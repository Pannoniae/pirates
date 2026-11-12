// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
// 9aed0 and 9af70 are AudioManager::LoadSoundContext / UnloadSoundContexts (audio/AudioManager.h).
#ifndef AUDIO_AUDIO3DSCRIPTS_H
#define AUDIO_AUDIO3DSCRIPTS_H

#include "game/GameTypes.h"

enum {
    SCRIPT3D_COUNT = 244,
};

// One row of Audio3DScripts.csv (0x58 bytes); the index is the script id. Only the leading fields are read so far.
struct Script3D {
    int id;
    int soundId;
    unsigned char unk08[0x50];
};

int FUN_0049a010();
int FUN_0049aa50();

#endif
