// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef AUDIO_SOUNDSTREAMS_H
#define AUDIO_SOUNDSTREAMS_H

#include "game/GameTypes.h"

// The Miles digital driver (vtable 313068, constructed in audio/AudioSystem); g_pAudioDriver is the one instance.
// Only GetDirectSound is read so far; the other slots are placeholders in vtable order.
class AudioDriver {
public:
    virtual void Unk0();
    virtual bool Shutdown(int a1);
    virtual void Unk2();
    // Writes the DirectSound object Miles plays through to *directSound (nothing for NULL); returns NULL.
    virtual void* GetDirectSound(void** directSound);
    virtual void Unk4();
    virtual void Unk5();
};

extern AudioDriver* g_pAudioDriver;

// The file of a sound with the extension: "name-NNN.ext" (NNN the variant) when it exists, else "name.ext". The
// result is in a static buffer.
const char* MakeSoundFileName(const char* name, const char* extension, int variant);
char FUN_0052ca50();
char FUN_0052ccf0();
char FUN_0052cd80();
char FUN_0052cd90();
char FUN_0052cdc0();
char FUN_0052cf60();
char FUN_0052cf90();
char FUN_0052d450();
char FUN_0052d460();
char FUN_0052d470();
char FUN_0052d480();
char FUN_0052d490();
char FUN_0052d4a0();
char FUN_0052d4b0();
char FUN_0052d5e0();
char FUN_0052d6d0();
char FUN_0052d700();
char FUN_0052d730();
char FUN_0052d750();
char FUN_0052d780();
char FUN_0052d7a0();
char FUN_0052d7c0();
char FUN_0052d7e0();
char FUN_0052d810();
char FUN_0052d840();
char FUN_0052d880();
char FUN_0052d950();
char FUN_0052d9a0();
char FUN_0052d9c0();
char FUN_0052db30();
char FUN_0052dc30();
char FUN_0052dc50();
char FUN_0052dc70();
char FUN_0052dc90();
char FUN_0052dcb0();
char FUN_0052dce0();
char FUN_0052dcf0();
char FUN_0052dd30();
char FUN_0052df00();
char FUN_0052dfd0();
char FUN_0052e080();
char FUN_0052e0d0();
char FUN_0052e1a0();
char FUN_0052e270();
char FUN_0052e340();
char FUN_0052e410();
char FUN_0052e4f0();
char FUN_0052e600();
char FUN_0052e690();
char FUN_0052e730();
char FUN_0052e800();
char FUN_0052e8d0();
char FUN_0052e9e0();
char FUN_0052ea80();
char FUN_0052eb10();
char FUN_0052eb20();
char FUN_0052ebb0();
char FUN_0052ebc0();
char FUN_0052ee80();
char FUN_0052ef10();
char FUN_0052ef50();
char FUN_0052efe0();
char FUN_0052f020();
char FUN_0052f060();
char FUN_0052f070();
char FUN_0052f0b0();
char FUN_0052f0c0();
char FUN_0052f120();
char FUN_0052f180();
char FUN_0052f1e0();
char FUN_0052f230();
char FUN_0052f260();
char FUN_0052f290();
char FUN_0052f2c0();
char FUN_0052f2f0();
char FUN_0052f3a0();
char FUN_0052f3e0();
char FUN_0052f420();
char FUN_0052f460();
char FUN_0052f4a0();
char FUN_0052f4c0();
char FUN_0052f4e0();
char FUN_0052f4f0();
char FUN_0052f500();
char FUN_0052f570();

#endif
