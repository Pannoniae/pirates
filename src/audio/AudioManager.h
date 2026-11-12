#ifndef AUDIO_AUDIOMANAGER_H
#define AUDIO_AUDIOMANAGER_H

#include <NiAVObject.h>
#include <NiPoint3.h>
#include <vector>

#include "audio/AudioQueue.h"
#include "audio/AudioSystem.h"
#include "audio/Sound.h"
#include "core/CsvTable.h"
#include "core/String.h"
#include "core/Thread.h"
#include "game/GameGlobals.h"
#include "game/GameTypes.h"

class SoundGroup;

// What the game is showing, as the audio layer loads sounds for it. Each has a sound context (GetSceneSoundContext).
enum eAudioScene {
    AS_Town = 0,
    AS_ShipBattle = 1,
    AS_Sailing = 2,
    AS_DuelDeck0 = 3,
    AS_DuelDeck1 = 4,
    AS_DuelDeck2 = 5,
    AS_DuelPool0 = 6,
    AS_DuelPool1 = 7,
    AS_DuelTavern = 8,
    AS_DuelRampart = 9,
    AS_Dance = 10,
    AS_Carib = 11,
    AS_LandBattle = 12,
    AS_Mansion = 13,
    AS_Tavern = 14,
    AS_Opening = 15,
    AS_COUNT = 16,
};

enum {
    AUDIO_QUEUE_POLL_MS = 40,
};

// The audio thread: carries out the queued commands and updates the audio system, once every
// AUDIO_THREAD_PERIOD_MS.
class AudioThread : public Thread {
public:
    AudioThread() : Thread(0, 0) {}
    virtual ~AudioThread();
    virtual void Run();
};

// The game side of the audio layer, one object: g_audioManager. It starts the audio thread, posts commands to it
// (or carries them out at once when not queued), and loads the sounds of the current scene.
//
// The sound members take a script id (Audio2DScripts.csv / Audio3DScripts.csv) and the caller's handle, which they
// fill when the sound starts. Volumes are percent and pans -100 (left) .. 100 (right), -1 for the script's own.
// The members that act on a playing sound leave it alone unless the handle's sound plays that script (any script
// for -1).
class AudioManager {
public:
    AudioManager();
    ~AudioManager();

    // Loads the definition tables, starts the audio system and the audio thread; false when the system did not
    // start.
    bool Init();
    // Releases the shared sound handles, stops the audio thread and the audio system.
    void Shutdown();

    void Set3DAudioDriver(String name);
    bool InitAudioSystem(bool unk);
    void Pause(bool queued, bool keepGeneric);
    void Resume(bool queued);
    void AttachListener(bool queued, NiAVObjectPtr spNode);
    void SetListenerTransform(bool queued, NiPoint3 position, NiPoint3 direction);
    void PushScene(int scene);
    void PopScene(int scene);

    // Loads the sounds of a context; unk is passed through to the audio system (callers pass -2).
    bool LoadSoundContext(int context, int unk);
    // Unloads the loaded contexts except those in the -1-terminated list (all when it is NULL); keepMask is passed
    // to the audio system.
    bool UnloadSoundContexts(int keepMask, const int* keepContexts);

    void PlaySoundByName(bool queued, const char* name, NiPoint3 position);

    void PlaySound2D(bool queued, int script, int volume, int pan, int unk4, int unk5, Sound2D** handle,
                     float fadeIn);
    // PlaySound2D, reporting in g_audioSystem.m_startPosition when the sound starts.
    void PlayStreamed2D(bool queued, int script, int volume, int pan, int unk4, int unk5, Sound2D** handle,
                        float fadeIn);
    // PlaySound2D, unless the handle's sound is this script's and playing; a stopped one is played again.
    void PlayOrResume2D(bool queued, int script, int volume, int pan, int unk4, int unk5, Sound2D** handle,
                        float fadeIn);
    // Stops the sound (fading out over fadeTime seconds when it is positive) and clears the handle.
    void StopSound2D(bool queued, int script, Sound2D** handle, float fadeTime);
    void FadeOutSound2D(bool queued, int script, Sound2D** handle, float time);
    void SetSound2DVolume(bool queued, int script, Sound2D** handle, float volume);
    void SetSound2DPitch(bool queued, int script, Sound2D** handle, float pitch);
    void SeekSound2D(bool queued, int script, Sound2D** handle, int offset);
    void SeekSound2DWithPitch(bool queued, int script, Sound2D** handle, int offset, float pitch);

    void PlaySound3D(bool queued, int script, NiAVObjectPtr spNode, NiPoint3 position, int volume, int unk6,
                     int unk7, int unk8, int unk9, Sound3D** handle, float fadeIn);
    // PlaySound3D, unless the handle's sound is this script's and playing.
    void PlayOrResume3D(bool queued, int script, NiAVObjectPtr spNode, NiPoint3 position, int volume, int unk6,
                        int unk7, int unk8, int unk9, Sound3D** handle, float fadeIn);
    void PlaySoundFile3D(bool queued, const char* name, NiPoint3 position, int volume, int unk5, int unk6, int unk7,
                         NiAVObjectPtr spNode, int unk9, Sound3D** handle);
    void StopSound3D(bool queued, int script, Sound3D** handle, float fadeTime);
    void FadeOutSound3D(bool queued, int script, Sound3D** handle, float time);
    // Moves the sound; a handle whose sound plays another script is cleared.
    void SetSound3DPosition(bool queued, int script, Sound3D** handle, NiPoint3 position);
    void SetSound3DVolume(bool queued, int script, Sound3D** handle, float volume);
    void SetSound3DPitch(bool queued, int script, Sound3D** handle, float pitch);
    void SeekSound3D(bool queued, int script, Sound3D** handle, int offset);
    void SeekSound3DWithPitch(bool queued, int script, Sound3D** handle, int offset, float pitch);

    // Stops the group, fading out over fadeTime seconds when it is positive.
    void StopSoundGroup(bool queued, SoundGroup** group, float fadeTime);
    void SetSoundGroupVolume(bool queued, SoundGroup** group, int volume);

    void PlayMusic(bool queued, int script, int volume, int pan, int unk4, bool unk5, float fadeTime, bool unk7,
                   void* unk8, int unk9);
    void PlayMusicIfIdle(bool queued, int script, int volume, int pan, int unk4, bool unk5, float fadeTime, bool unk7,
                         void* unk8, int unk9);
    void StartMusicTrack(bool queued, int script, int volume, void* unk8, int unk9);
    void QueueMusicTrack(bool queued, int script, int volume, void* unk8, int unk9);
    // Stops the music if it plays this script's sound.
    void StopMusic(bool queued, int script, float fadeTime);
    // Sets the music player's volume, if the handle's sound is this script's.
    void SetMusicVolume(bool queued, int script, Sound2D** handle, int volume);

    // Loads m_cues for a 2D script's sound: its .cue file, made again from the .wav's cue points when the .wav is
    // newer. variant picks the "-%03d" file of the sound when there is one.
    bool LoadDanceCues(int script, int variant);

    Thread* m_thread;
    AudioQueue m_queue;
    Mutex m_contextMutex;
    String m_3dDriverName;
    std::vector<int> m_loadedContexts;
    std::vector<int> m_scenes;  // eAudioScene, the current one last
    int m_pauseCount;
    bool m_paused;
    bool m_unk274D;
    bool m_unk274E;       // set by PlayMusic; the audio thread clears it with m_unk274D
    bool m_queueDisabled;  // queued calls are dropped; direct ones still run
    int m_musicStartTime;  // ms of game time, -1 after StartMusicTrack until a resumed sound sets it
    CueList m_cues;
};

extern AudioManager g_audioManager;

// For game/GameGlobals.h (after consolidation):
extern int g_menuSelectSound;  // 4c8270 (also declared in input/Input.h)
extern int g_menuUnkSound;     // 4c8274 (also declared in input/Input.h)
extern int g_duelOpponentSounds;  // 4c7354: which DuelCapt / DuelPir / DuelUber context the opponent uses, -1 none
extern char g_bAudioDuringQuit;   // 4cac26: set with g_bQuitting where the game quits; audio keeps running

// Whether commands can go to the audio system now.
inline bool IsAudioAvailable() {
    return GetAudioSystem().IsInitialised() && (!g_bQuitting || g_bAudioDuringQuit);
}

// A percent volume, or a pan of -100 (left) .. 100 (right), as the audio system takes it (0..1); -1 stays -1.
__forceinline float PercentToVolume(int volume) {
    return volume == -1 ? -1.0f : volume * 0.01f;
}
__forceinline float PercentToPan(int pan) {
    return pan == -1 ? -1.0f : (pan + 100.0f) * 0.005f;
}

// The sound context (eSoundContext) of a scene (eAudioScene), -1 for none.
int GetSceneSoundContext(int scene);

// The volume a movie plays at.
float GetMovieVolume();

#endif
