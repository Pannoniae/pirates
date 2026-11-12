// Partly provisional: the AudioSystem class below was written from its callers (the audio lane's u068 and u071).
// The FUN_ lines are still the prototypes on record for this unit's functions; nobody has written them yet.
#ifndef AUDIO_AUDIOSYSTEM_H
#define AUDIO_AUDIOSYSTEM_H

#include <NiAVObject.h>
#include <NiPoint3.h>

#include "audio/AudioDefines.h"
#include "audio/Sound.h"
#include "core/Remarks.h"
#include "core/String.h"
#include "game/GameTypes.h"

class SoundGroup;

// What AudioSystem::Init takes. Reset sets the defaults (22050 Hz, 2 channels, ...).
struct AudioSettings {
    AudioSettings() {
        Reset();
    }

    void Reset();

    int m_unk0;
    int m_unk4;
    bool m_unk8;  // when set, Init calls the system's second virtual
    bool m_unk9;
    bool m_unkA;
    bool m_unkB;
    bool m_unkC;
    bool m_unkD;
    bool m_unkE;
    bool m_unkF;
    int m_unk10;
    int m_unk14;
    int m_unk18;
    int m_unk1C;
    int m_unk20;
    int m_unk24;
    int m_unk28;
    int m_unk2C;
    int m_sampleRate;
    int m_channels;
    int m_unk38;
    float m_unk3C;
    float m_unk40;
    String m_3dDriverName;  // the config file's 3DAudioDriver
    int m_unk48;
    bool m_unk4C;
};

// A volume level; its effective volume is its own times its parent's (and so on up the chain).
struct VolumeChannel {
    VolumeChannel() : m_volume(1.0f), m_parent(NULL) {}
    ~VolumeChannel() {}

    // Puts parent at the end of this channel's chain of parents.
    void Chain(VolumeChannel* parent) {
        if (parent != NULL) {
            if (m_parent == NULL) {
                m_parent = parent;
            } else {
                m_parent->Chain(parent);
            }
        }
    }

    float m_volume;
    VolumeChannel* m_parent;
};

// The volume channels, in the order the options screen sets them.
enum eVolumeChannel {
    VC_Master = 0,
    VC_Music = 1,
    VC_Sound = 2,
    VC_Dance = 3,
    VC_Unk4 = 4,
    VC_COUNT = 5,
};

// The listener (vtable 313238, u133). Unnamed slots: signatures unknown.
class AudioListener {
public:
    virtual void Unk0();
    virtual void Unk1();
    virtual void SetNode(NiAVObjectPtr spNode);
    virtual void Unk3();
    virtual void Unk4();
    virtual void Unk5();
    virtual void Unk6();
    virtual void SetPosition(const NiPoint3& position);
    virtual void Unk8();
    virtual void SetTransform(const NiPoint3& position, const NiPoint3& direction);
    virtual void Unk10();
    virtual ~AudioListener();
};

// What AudioSystem::GetVoiceStats fills; the debug key Ctrl+S shows "2D = count2D 3D = count3D Streams = streams".
struct AudioVoiceStats {
    AudioVoiceStats()
        : m_unk0(false), m_unk1(false), m_unk4(0), m_unk8(0), m_count2D(0), m_count3D(0), m_unk14(0), m_unk18(0),
          m_streams(0), m_unk20(0), m_unk24(0) {}

    bool m_unk0;
    bool m_unk1;
    int m_unk4;
    int m_unk8;
    int m_count2D;
    int m_count3D;
    int m_unk14;
    int m_unk18;
    int m_streams;
    int m_unk20;
    int m_unk24;
};

// The game's sound layer over Miles (vtable 312e08), one object: g_audioSystem. Unnamed slots: signatures unknown.
class AudioSystem {
public:
    virtual bool Init(const AudioSettings* settings);
    virtual void Unk1();
    virtual void Unk2();
    virtual void Unk3();
    virtual void Update();
    virtual float GetTime();
    virtual bool IsInitialised();
    virtual void GetVoiceStats(AudioVoiceStats* stats);
    virtual void Unk8();
    virtual void Unk9();
    virtual void Unk10();
    virtual void Unk11();
    virtual void Unk12();
    virtual void Unk13();
    virtual AudioListener* GetListener();
    virtual void Unk15();
    virtual void Unk16();
    virtual void Unk17();
    virtual bool Unk18(float* out);
    virtual void Unk19();
    // Pauses the playing sounds; with keepGeneric set, not those of the generic context.
    virtual bool Pause(bool keepGeneric);
    virtual bool Resume();
    virtual void Unk22();
    // Store the value and hand it to the low-level layer (its slots 8 and 6); what it sets is not read.
    virtual void Unk23(float value);
    virtual void Unk24();
    virtual void Unk25(float value);
    virtual ~AudioSystem();

    VolumeChannel* GetChannel(int index) {
        return index < m_channelCount ? &m_channels[index] : NULL;
    }
    SoundDefine* GetSoundDefine(int soundId) {
        return soundId >= 0 && soundId < m_soundDefineCount ? &m_soundDefines[soundId] : NULL;
    }

    // Frees the name lists below (the definition tables keep their ids).
    void FreeNameLists(bool unk);

    // Index of name in a list below, by _stricmp.
    int FindSoundId(const char* name);    // 0 when not found
    int FindSoundType(const char* name);  // 0 when not found
    int FindLoadType(const char* name);   // -1 when not found or empty

    // Start a sound and return it (NULL when it did not start). Volumes are 0..1, pans 0 (left) .. 1 (right); -1
    // for either is the script's own. With reportStart, m_startPosition is -1 until the sound starts.
    Sound2D* PlayScript2D(int script, bool reportStart, bool unk2, float volume, float pan, int unk5, int unk6,
                          bool streamed);
    Sound2D* PlaySoundFile2D(const char* name, float volume, float pan, int unk4, bool unk5);
    Sound3D* PlayScript3D(int script, bool unk2, NiAVObjectPtr spNode, NiPoint3 position, float volume, int unk6,
                          float unk7, float unk8, int unk9);
    Sound3D* PlaySoundFile3D(const char* name, NiPoint3 position, float volume, int unk4, float unk5, float unk6,
                             NiAVObjectPtr spNode);
    SoundGroup* PlaySoundGroup(int id, float volume, float unk3);
    bool PlayMusic(int script, float volume, float pan, int unk4, bool unk5, float fadeTime, bool unk7, void* unk8,
                   int unk9);
    // PlayMusic, unless the music player is already playing.
    bool PlayMusicIfIdle(int script, float volume, float pan, int unk4, bool unk5, float fadeTime, bool unk7,
                         void* unk8, int unk9);

    void* m_unk004;  // the low-level (Miles) layer
    bool m_initialised;
    unsigned char m_unk009[0x50f];
    MusicPlayer m_music;
    SoundDefine* m_soundDefines;  // indexed by sound id
    int m_soundDefineCount;
    int* m_contextMasks;  // the bit of each sound context (eSoundContext)
    int m_contextCount;
    unsigned char m_unk558[0x1d0];
    Script2D* m_scripts2D;
    int m_script2DCount;
    Script3D* m_scripts3D;
    int m_script3DCount;
    unsigned char m_unk738[0xc];
    VolumeChannel* m_channels;  // eVolumeChannel
    int m_channelCount;
    // Names from the definition tables: NULL-terminated lists of 32-character buffers, the index is the id.
    char** m_soundIdNames;
    char** m_contextNames;
    char** m_soundTypeNames;
    char** m_script2DNames;
    char** m_unkNames75C;
    char** m_unkNames760;
    char** m_positionTypeNames;
    char** m_scriptTypeNames;
    char** m_loadTypeNames;
    unsigned char m_unk770[0x28];
    int m_startPosition;  // where a sound started with reportStart is: -1 not yet, -2 it did not start
};

extern AudioSystem g_audioSystem;

// The game reaches the system through a reference: its virtual calls on it are dispatched through the vtable.
inline AudioSystem& GetAudioSystem() {
    return g_audioSystem;
}

bool OutputSoundRemarksF3(int level, const char* format, ...);

// The audio system's calls report and do nothing while it is not running.
__forceinline bool CheckAudioSystem() {
    if (!GetAudioSystem().IsInitialised()) {
        OutputSoundRemarksF3(RL_Info, "The audio manager has not been properly initialized yet");
        return false;
    }
    return true;
}
char FUN_00527040();
int FUN_005271b0(void* a1, char a2);  // __thiscall
char FUN_005271d0();
char FUN_00527300();
int FUN_005276f0(void* Src);  // __stdcall
char FUN_005277f0();
char FUN_005278a0();
char FUN_00527950();
char FUN_00527980();
char FUN_00527a60();
char FUN_00527a70();
char FUN_00527a80();
char FUN_00527ac0();
char FUN_00527af0();
char FUN_00527cc0();
char FUN_00527d30();
char FUN_00527db0();
char FUN_00527eb0();
char FUN_00527f40(int a1, int a2, int a3);  // __stdcall
char FUN_005280d0();
char FUN_00528150();
int FUN_005289f0();
char FUN_00528f60();
char FUN_00528fe0();
char FUN_00529090();
char FUN_00529120();
char FUN_005291a0();
char FUN_00529200();
char FUN_00529260();
char FUN_005292e0();
char FUN_005293c0();
char FUN_005293e0();
char FUN_00529400();
char FUN_00529420();
char FUN_00529440();
char FUN_00529610();
char FUN_00529660();
char FUN_00529680();
char FUN_005296a0();
int FUN_005296e0(float a1);  // __stdcall
char FUN_005297c0();
int FUN_00529800(float a1);  // __stdcall
char FUN_00529880();
char FUN_005298c0();
char FUN_00529940();
char FUN_00529a10();
char FUN_00529aa0();
char FUN_00529ab0();
char FUN_00529ad0();
char FUN_00529ae0();
char FUN_00529b00();

#endif
