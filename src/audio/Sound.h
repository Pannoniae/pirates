// Partly provisional: the sound classes and MusicPlayer below were written from their callers in the audio queue
// (u071); their bodies (u133, u134) are not written. The FUN_ lines are still the prototypes on record.
#ifndef AUDIO_SOUND_H
#define AUDIO_SOUND_H

#include <NiPoint3.h>

#include "game/GameTypes.h"

struct Script2D;
struct Script3D;

// A playing sound, as the game holds it: callers keep a Sound* in a handle of their own (a Sound** goes into the
// audio commands). The slots are the ones Sound2D (vtable 313280) and Sound3D (vtable 3133d4) have in common as
// far as the callers show; the unnamed ones are placeholders in vtable order.
class Sound {
public:
    virtual void Unk0();
    virtual void Unk1();
    virtual void Unk2();
    virtual void Unk3();
    virtual void Unk4();
    virtual ~Sound();
    virtual void Unk6();
    virtual void Play();
    virtual void Pause();
    virtual void Unk9();
    virtual void Unk10();
    virtual void Unk11();
    virtual void Unk12();
    virtual void Unk13();
    // Fades from start to target over time seconds; -1 for either is the current volume.
    virtual void FadeOut(float time, float target, bool unk, float start);
    virtual void FadeIn(float time, float target, bool unk, float start);
    virtual bool IsPlaying();
    virtual bool IsReady();
    virtual void Unk18();
    virtual void Unk19();
    virtual void Unk20();
    virtual void Unk21();
    virtual void Unk22();
    virtual void Stop(bool release);
    virtual void SetVolume(float volume, bool unk);
    virtual void Unk25();
    virtual void SetOffset(int offset);
    virtual void Unk27();
    virtual void Unk28();
    virtual void Unk29();
    virtual void SetPitch(float pitch);
    virtual int GetSoundId();
    virtual void Unk32();
    virtual void Unk33();
    virtual void Unk34();
    virtual void Unk35();
    virtual void Unk36();
    virtual void Unk37();
    virtual void AddFlags(int flags);
    virtual void Unk39();
    virtual void Unk40();
    virtual void Unk41();
    virtual void Unk42();
    virtual void Unk43();
    virtual void Unk44();
    virtual void Unk45();
    virtual void Unk46();
    virtual void Unk47();
};

// The flag SetOffset needs set first (AddFlags) when the commands seek.
enum {
    SOUND_FLAG_SEEK = 2,
};

// A sound played from a 2D script (Audio2DScripts.csv).
class Sound2D : public Sound {
public:
    virtual void Unk48();
    virtual void Unk49();
    virtual void Unk50();
    virtual Script2D* GetScript2D();
};

// A sound played from a 3D script (Audio3DScripts.csv), at a position.
class Sound3D : public Sound {
public:
    virtual void SetPosition(const NiPoint3& position);
    virtual void Unk49();
    virtual void Unk50();
    virtual void Unk51();
    virtual void Unk52();
    virtual void Unk53();
    virtual void Unk54();
    virtual void Unk55();
    virtual void Unk56();
    virtual void Unk57();
    virtual void Unk58();
    virtual void Unk59();
    virtual Script3D* GetScript3D();
};

// One track of the music player: the sound and the sound id it was started with (the sound is still the track's
// while its GetSoundId agrees).
struct MusicTrack {
    Sound2D* sound;
    int soundId;
    int unk8;
};

// The music player inside the audio system (AudioSystem::m_music): the current track and the next one.
class MusicPlayer {
public:
    bool Play(int script, float volume, float pan, int unk4, bool unk5, float fadeTime, bool unk7, void* unk8,
              int unk9, bool unk10, int unk11);
    // Stops both tracks, fading over fadeTime seconds when it is positive.
    bool Stop(float fadeTime);
    // Stops the music if it is playing soundId.
    bool StopSound(int soundId, float fadeTime);
    void SetVolume(float volume);

    MusicTrack m_current;
    MusicTrack m_next;
    void* m_unk18;
    int m_unk1C;
    bool m_unk20;
    unsigned char m_unk21[0xb];
    float m_unk2C;
};

char FUN_0052f5d0();
char FUN_0052f640();
char FUN_0052fc20();
char FUN_0052fc80();
char FUN_0052fd00();
char FUN_0052fd30();
int FUN_0052fe10(float a1);  // __stdcall
char FUN_0052fe60();
char FUN_0052fee0();
int FUN_0052ff60(char* Format, char ArgList);
int FUN_0052ffc0(char* Format, char ArgList);
char FUN_00530090();
char FUN_005300d0();
// undefined Catch@0053013f()  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_00530160();
// undefined Catch@005301d2()  (a member function or a name that is not a C++ identifier: declare it properly)
char FUN_005301f0();
char FUN_00530260();
int FUN_005302e0(void* a1, char a2);  // __thiscall
char FUN_00530300();
char FUN_00530370();
char FUN_005303c0();
char FUN_00530410();
char FUN_00530450();
char FUN_00530470();
char FUN_005304f0();
char FUN_00530520();
char FUN_00530540();
char FUN_00530590();
char FUN_005305b0();
char FUN_00530630();
int FUN_00530670(float a1);  // __stdcall
int FUN_00530730(void* a1, char a2);  // __thiscall
char FUN_00530790();
char FUN_00530810();
char FUN_00530890();
char FUN_005308d0();
char FUN_00530910();
char FUN_00530940();
char FUN_00530980();
char FUN_00530b90();
char FUN_00530c10();
char FUN_00530cf0();
char FUN_00530d50();
char FUN_00530dc0();
char FUN_00530de0();
char FUN_00530e30();
char FUN_00530e60();
char FUN_00530ea0();
char FUN_00530ee0();
char FUN_00530ef0();
char FUN_00530f50();
char FUN_00530f70();
char FUN_00530fb0();
char FUN_00530fd0();
int FUN_00530ff0(float a1, char a2);  // __stdcall
char FUN_00531060();
char FUN_00531070();
char FUN_005310c0();
int FUN_00531110(float a1);  // __stdcall
char FUN_005311a0();
char FUN_005311b0();
char FUN_00531200();
char FUN_00531210();
char FUN_00531220();
char FUN_00531250();
char FUN_005313d0();
char FUN_00531460();
char FUN_005314e0();
int FUN_00531690(float a1);  // __stdcall
int FUN_005316b0(int a1, float a2, int a3, float a4);  // __stdcall
char FUN_005317b0();
char FUN_00531800();
char FUN_00531810();
char FUN_00531820();
char FUN_00531830();
char FUN_00531840();
char FUN_00531880();
char FUN_005318c0();
char FUN_005318d0();
char FUN_005318e0();
char FUN_005318f0();
char FUN_00531900();
char FUN_00531920();
char FUN_00531940();
char FUN_005319d0();
char FUN_005319e0();
char FUN_005319f0();
char FUN_00531a00();

#endif
