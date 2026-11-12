#include "audio/AudioManager.h"

#include <new>

#include "audio/Audio3DScripts.h"
#include "audio/AudioControl.h"
#include "audio/AudioDefines.h"
#include "audio/SharedSoundData.h"
#include "audio/SoundStreams.h"
#include "core/AssetIndex.h"
#include "platform/WinMain.h"

// Whether a sound is the given 2D / 3D script's; any script for -1.
static __forceinline bool PlaysScript2D(Sound2D* sound, int script) {
    if (script != -1) {
        if (sound->GetScript2D() == NULL || script != sound->GetScript2D()->id) {
            return false;
        }
    }
    return true;
}

static __forceinline bool PlaysScript3D(Sound3D* sound, int script) {
    if (script != -1) {
        if (sound->GetScript3D() == NULL || script != sound->GetScript3D()->id) {
            return false;
        }
    }
    return true;
}

void AudioThread::Run() {
    while (!m_stopRequested) {
        if (g_audioManager.m_unk274E) {
            g_audioManager.m_unk274E = false;
            g_audioManager.m_unk274D = false;
        }
        g_audioManager.m_contextMutex.Lock();
        g_audioManager.m_queue.Process();
        GetAudioSystem().Update();
        ReleaseMutex(g_audioManager.m_contextMutex.m_handle);
        Thread* current = Thread::Current();
        if (current != NULL && current->m_state != TS_Created && current->m_state != TS_Exiting) {
            if (WaitForSingleObject(current->m_stopEvent, AUDIO_THREAD_PERIOD_MS) == WAIT_OBJECT_0) {
                current->ExitIfCurrent();
            }
        } else {
            SleepEx(AUDIO_THREAD_PERIOD_MS, FALSE);
        }
    }
}

static __forceinline void FreeCues(CueList& cues) {
    if (cues.points != NULL) {
        delete[] cues.points;
        cues.points = NULL;
    }
    cues.count = 0;
}

static void ReleaseContextVector(std::vector<int>& contexts) {
    std::vector<int>().swap(contexts);
}

// The sound handles the game keeps for the whole session; Init forgets them, Shutdown stops them.
static __forceinline void PostSessionSoundCommand(AudioQueue& queue, int type, int* handle) {
    AudioCommand command;
    command.type = type;
    command.objects[0] = handle;
    queue.Post(command);
}

AudioManager::AudioManager() {
    m_cues.count = 0;
    m_cues.points = NULL;
    m_3dDriverName = "";
    m_thread = NULL;
    m_pauseCount = 0;
    m_musicStartTime = -1;
}

AudioManager::~AudioManager() {
    FreeCues(m_cues);
}

bool AudioManager::Init() {
    ReleaseContextVector(m_loadedContexts);
    ReleaseContextVector(m_scenes);
    m_paused = false;
    m_unk274D = false;
    m_unk274E = false;
    m_queueDisabled = false;
    FreeCues(m_cues);
    m_pauseCount = 0;
    m_musicStartTime = -1;
    SetAudio3DDriver(g_audio3DDriverName);
    LoadAudioDefines();
    LoadAudio2DScripts();
    FUN_0049a010();
    FUN_0049aa50();
    if (!InitAudioSystem(true)) {
        g_audioSystem.FreeNameLists(false);
        return false;
    }
    g_audioSystem.FreeNameLists(false);
    LoadSoundContext(SC_Generic, -2);
    m_queue.m_write = 0;
    m_queue.m_read = 0;
    m_thread = new AudioThread;
    SetThreadPriority(m_thread->m_handle, THREAD_PRIORITY_HIGHEST);
    m_thread->Start(NULL);
    PostSessionSoundCommand(m_queue, AC_ForgetSound, &g_menuHighlightSound);
    PostSessionSoundCommand(m_queue, AC_ForgetSound, &g_menuUnkSound);
    PostSessionSoundCommand(m_queue, AC_ForgetSound, &g_menuSelectSound);
    PostSessionSoundCommand(m_queue, AC_ForgetSound, &g_musicSound);
    PostSessionSoundCommand(m_queue, AC_ForgetSound, &g_music2Sound);
    PostSessionSoundCommand(m_queue, AC_ForgetSound, &g_unkSound6);
    g_bMusicPlaying = false;
    g_bMusic2Playing = false;
    g_bOutOfPrison = false;
    g_bUnkHunterGoneCueFlag = true;
    g_bUnkHunterGoneCuePending = false;
    ApplyVolumeSettings();
    return true;
}

void AudioManager::Shutdown() {
    PostSessionSoundCommand(m_queue, AC_ReleaseSound, &g_menuHighlightSound);
    PostSessionSoundCommand(m_queue, AC_ReleaseSound, &g_menuUnkSound);
    PostSessionSoundCommand(m_queue, AC_ReleaseSound, &g_menuSelectSound);
    PostSessionSoundCommand(m_queue, AC_ReleaseSound, &g_musicSound);
    PostSessionSoundCommand(m_queue, AC_ReleaseSound, &g_music2Sound);
    PostSessionSoundCommand(m_queue, AC_ReleaseSound, &g_unkSound6);
    g_bMusicPlaying = false;
    g_bMusic2Playing = false;
    g_bUnkHunterGoneCueFlag = true;
    g_bUnkHunterGoneCuePending = false;
    while (m_queue.Pending() != 0) {
        Sleep(1);
    }
    if (m_thread != NULL) {
        delete m_thread;
        m_thread = NULL;
    }
    m_queue.Close();
    UnloadSoundContexts(0, NULL);
    GetAudioSystem().Unk2();
}

void AudioManager::Set3DAudioDriver(String name) {
    m_3dDriverName = name;
}

float GetMovieVolume() {
    if (!GetAudioSystem().IsInitialised()) {
        return 0.0f;
    }
    return g_audioSystem.GetChannel(VC_Sound)->m_volume * g_audioSystem.GetChannel(VC_Master)->m_volume;
}

bool AudioManager::InitAudioSystem(bool unk) {
    AudioSettings settings;
    settings.m_unk8 = unk;
    settings.m_3dDriverName = m_3dDriverName;
    settings.m_unk48 = 0;
    return GetAudioSystem().Init(&settings);
}

void AudioManager::Pause(bool queued, bool keepGeneric) {
    if (queued) {
        AudioCommand command;
        command.args[0] = keepGeneric;
        command.type = AC_Pause;
        m_queue.Post(command);
    } else {
        GetAudioSystem().Pause(keepGeneric);
        m_pauseCount++;
        m_paused = true;
    }
}

void AudioManager::Resume(bool queued) {
    if (queued) {
        AudioCommand command;
        command.type = AC_Resume;
        m_queue.Post(command);
    } else if (m_paused) {
        if (--m_pauseCount == 0) {
            GetAudioSystem().Resume();
            m_paused = false;
        }
    }
}

void AudioManager::AttachListener(bool queued, NiAVObjectPtr spNode) {
    if (queued) {
        AudioCommand command;
        command.type = AC_AttachListener;
        command.objects[0] = spNode;
        m_queue.Post(command);
    } else {
        NiAVObjectPtr spListenerNode = spNode;
        if (GetAudioSystem().GetListener() != NULL) {
            GetAudioSystem().GetListener()->SetNode(spListenerNode);
        }
    }
}

void AudioManager::SetListenerTransform(bool queued, NiPoint3 position, NiPoint3 direction) {
    if (queued) {
        AudioCommand command;
        command.points[0] = position;
        command.points[1] = direction;
        command.type = AC_SetListenerTransform;
        m_queue.Post(command);
    } else {
        GetAudioSystem().GetListener()->SetTransform(position, direction);
    }
}

void AudioManager::PushScene(int scene) {
    if (!IsAudioAvailable()) {
        return;
    }
    while (m_queue.Pending() != 0) {
        Sleep(AUDIO_QUEUE_POLL_MS);
    }
    m_scenes.push_back(scene);
    int context = GetSceneSoundContext(scene);
    if (context != -1) {
        g_audioManager.UnloadSoundContexts(g_audioSystem.m_contextMasks[SC_Generic], NULL);
        g_audioManager.LoadSoundContext(context, -2);
        if (scene >= AS_DuelDeck0 && scene <= AS_DuelRampart && g_duelOpponentSounds != -1) {
            g_audioManager.LoadSoundContext(SC_DuelCapt1 + g_duelOpponentSounds, -2);
        }
    }
}

void AudioManager::PopScene(int scene) {
    if (!IsAudioAvailable()) {
        return;
    }
    while (m_queue.Pending() != 0) {
        Sleep(AUDIO_QUEUE_POLL_MS);
    }
    if (!m_scenes.empty()) {
        m_scenes.pop_back();
    }
    if (GetSceneSoundContext(scene) != -1) {
        g_audioManager.UnloadSoundContexts(g_audioSystem.m_contextMasks[SC_Generic], NULL);
#ifdef PIRATES_BUGFIX
        // Popping the last scene leaves the stack empty, and back() reads before its start.
        if (!m_scenes.empty()) {
            g_audioManager.LoadSoundContext(GetSceneSoundContext(m_scenes.back()), -2);
        }
#else
        g_audioManager.LoadSoundContext(GetSceneSoundContext(m_scenes.back()), -2);
#endif
    }
}

void AudioManager::PlaySound2D(bool queued, int script, int volume, int pan, int unk4, int unk5, Sound2D** handle,
                               float fadeIn) {
    if (!m_queueDisabled) {
        if (queued) {
            AudioCommand command;
            command.type = AC_PlaySound2D;
            command.args[0] = script;
            command.args[1] = volume;
            command.args[2] = pan;
            command.args[3] = unk4;
            command.args[4] = unk5;
            command.objects[0] = handle;
            command.values[0] = fadeIn;
            m_queue.Post(command);
            return;
        }
    } else if (queued) {
        return;
    }
    float soundVolume = PercentToVolume(volume);
    float soundPan = PercentToPan(pan);
    Sound2D* sound = g_audioSystem.PlayScript2D(script, false, false, soundVolume, soundPan, unk4, unk5, false);
    if (sound != NULL && handle != NULL) {
        *handle = sound;
        if (fadeIn > 0.0f) {
            sound->FadeIn(fadeIn, -1.0f, false, -1.0f);
        }
    }
}

void AudioManager::PlayStreamed2D(bool queued, int script, int volume, int pan, int unk4, int unk5,
                                  Sound2D** handle, float fadeIn) {
    if (m_queueDisabled && queued) {
        return;
    }
    g_audioSystem.m_startPosition = -1;
    if (queued) {
        AudioCommand command;
        command.type = AC_PlayStreamed2D;
        command.args[0] = script;
        command.args[1] = volume;
        command.args[2] = pan;
        command.args[3] = unk4;
        command.args[4] = unk5;
        command.objects[0] = handle;
        command.values[0] = fadeIn;
        m_queue.Post(command);
        return;
    }
    float soundVolume = PercentToVolume(volume);
    float soundPan = PercentToPan(pan);
    Sound2D* sound = g_audioSystem.PlayScript2D(script, true, false, soundVolume, soundPan, unk4, unk5, true);
    if (sound == NULL || handle == NULL) {
        g_audioSystem.m_startPosition = -2;
    } else {
        *handle = sound;
        if (fadeIn > 0.0f) {
            sound->FadeIn(fadeIn, -1.0f, false, -1.0f);
        }
    }
}

void AudioManager::PlayOrResume2D(bool queued, int script, int volume, int pan, int unk4, int unk5,
                                  Sound2D** handle, float fadeIn) {
    if (!m_queueDisabled) {
        if (queued) {
            AudioCommand command;
            command.type = AC_PlayOrResume2D;
            command.args[0] = script;
            command.args[1] = volume;
            command.args[2] = pan;
            command.args[3] = unk4;
            command.args[4] = unk5;
            command.objects[0] = handle;
            command.values[0] = fadeIn;
            m_queue.Post(command);
            return;
        }
    } else if (queued) {
        return;
    }
    if (script < 0 || script >= SCRIPT2D_COUNT) {
        return;
    }
    int soundId = g_audioSystem.m_scripts2D[script].soundId;
    bool same = handle != NULL && *handle != NULL && (*handle)->GetSoundId() == soundId;
    if (handle != NULL && *handle != NULL) {
        if ((*handle)->IsPlaying() && same) {
            return;
        }
        if (*handle != NULL && (*handle)->IsReady() && same) {
            (*handle)->Play();
            return;
        }
    }
    PlaySound2D(false, script, volume, pan, unk4, unk5, handle, fadeIn);
}

void AudioManager::StopSound2D(bool queued, int script, Sound2D** handle, float fadeTime) {
    if (queued) {
        AudioCommand command;
        command.type = AC_StopSound2D;
        command.values[0] = fadeTime;
        command.objects[0] = handle;
        command.args[0] = script;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript2D(*handle, script)) {
        if (fadeTime > 0.0f) {
            (*handle)->FadeOut(fadeTime, -1.0f, false, -1.0f);
            *handle = NULL;
        } else {
            (*handle)->Stop(true);
            *handle = NULL;
        }
    }
}

void AudioManager::FadeOutSound2D(bool queued, int script, Sound2D** handle, float time) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.type = AC_FadeOutSound2D;
        command.objects[0] = handle;
        command.args[0] = script;
        command.values[0] = time;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript2D(*handle, script)) {
        (*handle)->FadeOut(time, -1.0f, false, -1.0f);
    }
}

void AudioManager::SetSound3DPitch(bool queued, int script, Sound3D** handle, float pitch) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.type = AC_SetSound3DPitch;
        command.objects[0] = handle;
        command.args[0] = script;
        command.values[0] = pitch;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript3D(*handle, script)) {
        (*handle)->SetPitch(pitch);
    }
}

void AudioManager::SetSound2DVolume(bool queued, int script, Sound2D** handle, float volume) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.type = AC_SetSound2DVolume;
        command.objects[0] = handle;
        command.args[0] = script;
        command.values[0] = volume;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript2D(*handle, script)) {
        (*handle)->SetVolume(volume, false);
    }
}

void AudioManager::SetSound2DPitch(bool queued, int script, Sound2D** handle, float pitch) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.type = AC_SetSound2DPitch;
        command.objects[0] = handle;
        command.args[0] = script;
        command.values[0] = pitch;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript2D(*handle, script)) {
        (*handle)->SetPitch(pitch);
    }
}

void AudioManager::SeekSound2D(bool queued, int script, Sound2D** handle, int offset) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.args[1] = offset;
        command.type = AC_SeekSound2D;
        command.objects[0] = handle;
        command.args[0] = script;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript2D(*handle, script)) {
        (*handle)->AddFlags(SOUND_FLAG_SEEK);
        (*handle)->SetOffset(offset);
    }
}

void AudioManager::SeekSound2DWithPitch(bool queued, int script, Sound2D** handle, int offset, float pitch) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.args[1] = offset;
        command.type = AC_SeekSound2DWithPitch;
        command.objects[0] = handle;
        command.args[0] = script;
        command.values[0] = pitch;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript2D(*handle, script)) {
        (*handle)->AddFlags(SOUND_FLAG_SEEK);
        (*handle)->SetPitch(pitch);
        (*handle)->SetOffset(offset);
    }
}

void AudioManager::PlaySound3D(bool queued, int script, NiAVObjectPtr spNode, NiPoint3 position, int volume,
                               int unk6, int unk7, int unk8, int unk9, Sound3D** handle, float fadeIn) {
    if (!m_queueDisabled) {
        if (queued) {
            AudioCommand command;
            command.args[2] = unk6;
            command.args[5] = unk9;
            command.args[3] = unk7;
            command.args[1] = volume;
            command.objects[1] = handle;
            command.points[0] = position;
            command.type = AC_PlaySound3D;
            command.args[0] = script;
            command.args[4] = unk8;
            command.objects[0] = spNode;
            command.values[0] = fadeIn;
            m_queue.Post(command);
            return;
        }
    } else if (queued) {
        return;
    }
    float soundVolume = PercentToVolume(volume);
    float unk8f = unk8 == -1 ? -1.0f : (float)unk8;
    float unk7f = unk7 == -1 ? -1.0f : (float)unk7;
    Sound3D* sound = g_audioSystem.PlayScript3D(script, false, spNode, position, soundVolume, unk6, unk7f, unk8f,
                                                unk9);
    if (sound != NULL && handle != NULL) {
        *handle = sound;
        if (fadeIn > 0.0f) {
            sound->FadeIn(fadeIn, -1.0f, false, -1.0f);
        }
    }
}

void AudioManager::PlayOrResume3D(bool queued, int script, NiAVObjectPtr spNode, NiPoint3 position, int volume,
                                  int unk6, int unk7, int unk8, int unk9, Sound3D** handle, float fadeIn) {
    if (!m_queueDisabled) {
        if (queued) {
            AudioCommand command;
            command.args[1] = volume;
            command.args[2] = unk6;
            command.args[3] = unk7;
            command.args[4] = unk8;
            command.objects[0] = handle;
            command.points[0] = position;
            command.args[5] = unk9;
            command.type = AC_PlayOrResume3D;
            command.args[0] = script;
            command.objects[1] = spNode;
            command.values[0] = fadeIn;
            m_queue.Post(command);
            return;
        }
    } else if (queued) {
        return;
    }
    if (script < 0 || script >= SCRIPT3D_COUNT) {
        return;
    }
    int soundId = g_audioSystem.m_scripts3D[script].soundId;
    bool same = handle != NULL && *handle != NULL && (*handle)->GetSoundId() == soundId;
    if (handle != NULL && *handle != NULL && (*handle)->IsPlaying() && same) {
        return;
    }
    PlaySound3D(false, script, spNode, position, volume, unk6, unk7, unk8, unk9, handle, fadeIn);
}

void AudioManager::PlaySoundFile3D(bool queued, const char* name, NiPoint3 position, int volume, int unk5,
                                   int unk6, int unk7, NiAVObjectPtr spNode, int unk9, Sound3D** handle) {
    if (!m_queueDisabled) {
        if (queued) {
            AudioCommand command;
            command.args[0] = volume;
            command.args[1] = unk5;
            command.type = AC_PlaySoundFile3D;
            command.args[2] = unk6;
            command.args[3] = unk7;
            command.args[4] = unk9;
            command.text = name;
            command.points[0] = position;
            command.objects[0] = spNode;
            command.objects[1] = handle;
            m_queue.Post(command);
            return;
        }
    } else if (queued) {
        return;
    }
    Sound3D* sound = g_audioSystem.PlaySoundFile3D(name, position, volume * 0.01f, unk5, (float)unk6, (float)unk7,
                                                   spNode);
    if (handle != NULL) {
        *handle = sound;
    }
}

void AudioManager::StopSound3D(bool queued, int script, Sound3D** handle, float fadeTime) {
    if (queued) {
        AudioCommand command;
        command.type = AC_StopSound3D;
        command.values[0] = fadeTime;
        command.objects[0] = handle;
        command.args[0] = script;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript3D(*handle, script)) {
        if (fadeTime > 0.0f) {
            (*handle)->FadeOut(fadeTime, -1.0f, false, -1.0f);
            *handle = NULL;
        } else {
            (*handle)->Stop(true);
            *handle = NULL;
        }
    }
}

void AudioManager::FadeOutSound3D(bool queued, int script, Sound3D** handle, float time) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.type = AC_FadeOutSound3D;
        command.objects[0] = handle;
        command.args[0] = script;
        command.values[0] = time;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript3D(*handle, script)) {
        (*handle)->FadeOut(time, -1.0f, false, -1.0f);
    }
}

void AudioManager::SetSound3DPosition(bool queued, int script, Sound3D** handle, NiPoint3 position) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.points[0] = position;
        command.type = AC_SetSound3DPosition;
        command.objects[0] = handle;
        command.args[0] = script;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL) {
        if (!PlaysScript3D(*handle, script)) {
            *handle = NULL;
            return;
        }
        (*handle)->SetPosition(position);
    }
}

void AudioManager::SetSound3DVolume(bool queued, int script, Sound3D** handle, float volume) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.type = AC_SetSound3DVolume;
        command.objects[0] = handle;
        command.args[0] = script;
        command.values[0] = volume;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript3D(*handle, script)) {
        (*handle)->SetVolume(volume, false);
    }
}

void AudioManager::SeekSound3D(bool queued, int script, Sound3D** handle, int offset) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.args[1] = offset;
        command.type = AC_SeekSound3D;
        command.objects[0] = handle;
        command.args[0] = script;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript3D(*handle, script)) {
        (*handle)->AddFlags(SOUND_FLAG_SEEK);
        (*handle)->SetOffset(offset);
    }
}

void AudioManager::SeekSound3DWithPitch(bool queued, int script, Sound3D** handle, int offset, float pitch) {
    if (!GetAudioSystem().IsInitialised()) {
        return;
    }
    if (queued) {
        AudioCommand command;
        command.args[1] = offset;
        command.type = AC_SeekSound3DWithPitch;
        command.objects[0] = handle;
        command.args[0] = script;
        command.values[0] = pitch;
        m_queue.Post(command);
        return;
    }
    if (handle != NULL && *handle != NULL && PlaysScript3D(*handle, script)) {
        (*handle)->AddFlags(SOUND_FLAG_SEEK);
        (*handle)->SetPitch(pitch);
        (*handle)->SetOffset(offset);
    }
}

void AudioManager::StopSoundGroup(bool queued, SoundGroup** group, float fadeTime) {
    if (queued) {
        AudioCommand command;
        command.objects[0] = group;
        command.type = AC_StopSoundGroup;
        command.values[0] = fadeTime;
        m_queue.Post(command);
        return;
    }
    if (group != NULL && *group != NULL && (*group)->m_unk32) {
        if (fadeTime > 0.0f) {
            (*group)->FadeOut(fadeTime);
        } else {
            (*group)->StopAll();
        }
    }
}

void AudioManager::SetSoundGroupVolume(bool queued, SoundGroup** group, int volume) {
    if (queued) {
        AudioCommand command;
        command.objects[0] = group;
        command.type = AC_SetSoundGroupVolume;
        command.args[0] = volume;
        m_queue.Post(command);
        return;
    }
    float groupVolume = PercentToVolume(volume);
    if (group != NULL && *group != NULL) {
        (*group)->SetVolume(groupVolume);
    }
}

void AudioManager::PlayMusic(bool queued, int script, int volume, int pan, int unk4, bool unk5, float fadeTime,
                             bool unk7, void* unk8, int unk9) {
    if (!m_queueDisabled) {
        if (queued) {
            AudioCommand command;
            command.args[1] = unk7;
            command.args[2] = volume;
            command.args[6] = unk9;
            command.args[3] = pan;
            command.values[0] = fadeTime;
            command.type = AC_PlayMusic;
            command.args[0] = script;
            command.args[4] = unk4;
            command.args[5] = unk5;
            command.objects[0] = unk8;
            m_queue.Post(command);
            return;
        }
    } else if (queued) {
        return;
    }
    float musicVolume = PercentToVolume(volume);
    float musicPan = PercentToPan(pan);
    g_audioSystem.PlayMusic(script, musicVolume, musicPan, unk4, unk5, fadeTime, unk7, unk8, unk9);
    m_unk274E = true;
}

void AudioManager::StartMusicTrack(bool queued, int script, int volume, void* unk8, int unk9) {
    if (m_queueDisabled && queued) {
        return;
    }
    m_musicStartTime = -1;
    if (queued) {
        AudioCommand command;
        command.args[1] = unk9;
        command.type = AC_StartMusicTrack;
        command.args[0] = script;
        command.objects[0] = unk8;
        command.args[2] = volume;
        m_queue.Post(command);
        return;
    }
    float musicVolume = PercentToVolume(volume);
    if (!CheckAudioSystem()) {
        return;
    }
    g_audioSystem.m_music.Play(script, musicVolume, 0.5f, 0, false, 0.0f, false, unk8, unk9, true, 1);
}

void AudioManager::QueueMusicTrack(bool queued, int script, int volume, void* unk8, int unk9) {
    if (!m_queueDisabled) {
        if (queued) {
            AudioCommand command;
            command.args[1] = unk9;
            command.type = AC_QueueMusicTrack;
            command.args[0] = script;
            command.objects[0] = unk8;
            command.args[2] = volume;
            m_queue.Post(command);
            return;
        }
    } else if (queued) {
        return;
    }
    float musicVolume = PercentToVolume(volume);
    if (!CheckAudioSystem()) {
        return;
    }
    g_audioSystem.m_music.Play(script, musicVolume, 0.5f, 0, false, 0.0f, false, unk8, unk9, true, 0);
}

void AudioManager::PlayMusicIfIdle(bool queued, int script, int volume, int pan, int unk4, bool unk5,
                                   float fadeTime, bool unk7, void* unk8, int unk9) {
    if (!m_queueDisabled) {
        if (queued) {
            AudioCommand command;
            command.args[1] = unk7;
            command.args[2] = volume;
            command.args[6] = unk9;
            command.args[3] = pan;
            command.values[0] = fadeTime;
            command.type = AC_PlayMusicIfIdle;
            command.args[0] = script;
            command.args[4] = unk4;
            command.args[5] = unk5;
            command.objects[0] = unk8;
            m_queue.Post(command);
            return;
        }
    } else if (queued) {
        return;
    }
    float musicVolume = PercentToVolume(volume);
    float musicPan = PercentToPan(pan);
    g_audioSystem.PlayMusicIfIdle(script, musicVolume, musicPan, unk4, unk5, fadeTime, unk7, unk8, unk9);
}

void AudioManager::StopMusic(bool queued, int script, float fadeTime) {
    if (queued) {
        AudioCommand command;
        command.args[0] = script;
        command.type = AC_StopMusic;
        command.values[0] = fadeTime;
        m_queue.Post(command);
        return;
    }
    int soundId = g_audioSystem.m_scripts2D[script].soundId;
    if (soundId != -1 && CheckAudioSystem()) {
        g_audioSystem.m_music.StopSound(soundId, fadeTime);
    }
}

void AudioManager::SetMusicVolume(bool queued, int script, Sound2D** handle, int volume) {
    if (queued) {
        AudioCommand command;
        command.args[1] = volume;
        command.type = AC_SetMusicVolume;
        command.objects[0] = handle;
        command.args[0] = script;
        m_queue.Post(command);
        return;
    }
    if (handle == NULL || *handle == NULL || (*handle)->GetScript2D() == NULL) {
        return;
    }
    if ((*handle)->GetScript2D() != NULL && (*handle)->GetScript2D()->id != script) {
        return;
    }
    g_audioSystem.m_music.SetVolume(volume * 0.01f);
}

int GetSceneSoundContext(int scene) {
    switch (scene) {
    case AS_Town:
        return SC_Town;
    case AS_ShipBattle:
        return SC_ShipBattle;
    case AS_Sailing:
        return SC_Sailing;
    case AS_DuelDeck0:
    case AS_DuelDeck1:
    case AS_DuelDeck2:
    case AS_DuelPool0:
    case AS_DuelPool1:
    case AS_DuelTavern:
    case AS_DuelRampart:
        return SC_DuelDeck0 + (scene - AS_DuelDeck0);
    case AS_Dance:
        return SC_Dance;
    case AS_Carib:
        return SC_Carib;
    case AS_LandBattle:
        return SC_LandBattle;
    case AS_Mansion:
        return SC_MansionGeneric;
    case AS_Tavern:
        return SC_Tavern;
    case AS_Opening:
        return SC_Opening;
    default:
        return -1;
    }
}

bool AudioManager::LoadDanceCues(int script, int variant) {
    String filename;
    String cueName;
    String waveName;
#ifdef PIRATES_BUGFIX
    // The original lets script == the script count through, one past the table.
    if (script < 0 || script >= g_audioSystem.m_script2DCount) {
#else
    if (script < 0 || script > g_audioSystem.m_script2DCount) {
#endif
        return false;
    }
    if (m_cues.points != NULL) {
        delete[] m_cues.points;
        m_cues.points = NULL;
    }
    m_cues.count = 0;
    filename = g_audioSystem.GetSoundDefine(g_audioSystem.m_scripts2D[script].soundId)->filename;
    cueName = MakeSoundFileName(filename.m_chars, ".cue", variant);
    waveName = MakeSoundFileName(filename.m_chars, ".wav", variant);
    AssetEntry* cueFile = FindAsset(cueName.m_chars, NULL);
    AssetEntry* waveFile = FindAsset(waveName.m_chars, NULL);
    if (cueFile == NULL || CompareFileTime(&cueFile->time, &waveFile->time) < 0) {
        m_cues.LoadWaveCues(waveName.m_chars);
    }
    if (m_cues.count == 0 && m_cues.LoadCueFile(cueName.m_chars) != CLR_Ok) {
        return false;
    }
    return true;
}

AudioThread::~AudioThread() {
    StopAndWait();
}
