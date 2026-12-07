#ifndef AUDIO_AUDIOQUEUE_H
#define AUDIO_AUDIOQUEUE_H

#include <NiPoint3.h>

#include "core/String.h"
#include "game/GameTypes.h"

// The commands the audio thread carries out (ExecuteAudioCommand). Each is an AudioManager member called with
// queued set; the thread calls it again with queued clear. 2 is not handled.
enum eAudioCommand {
    AC_AttachListener = 0x00,
    AC_SetListenerPosition = 0x01,
    AC_SetListenerTransform = 0x03,
    AC_SetDopplerFactor = 0x04,
    AC_SetDistanceFactor = 0x05,  // AudioSystem::SetDistanceFactor
    AC_PushScene = 0x06,
    AC_PopScene = 0x07,
    AC_PlaySoundByName = 0x08,
    AC_PlaySound2D = 0x09,
    AC_PlayStreamed2D = 0x0a,
    AC_PlayOrResume2D = 0x0b,
    AC_PlaySoundFile2D = 0x0c,
    AC_PlaySound3D = 0x0d,
    AC_PlayOrResume3D = 0x0e,
    AC_PlaySoundFile3D = 0x0f,
    AC_PlayMusic = 0x10,
    AC_StartMusicTrack = 0x11,
    AC_QueueMusicTrack = 0x12,
    AC_PlayMusicIfIdle = 0x13,
    AC_StopMusic = 0x14,
    AC_StopAllMusic = 0x15,
    AC_SetMusicTaperVolume = 0x16,
    AC_SetMusicCues = 0x17,
    AC_ClearMusicCues = 0x18,
    AC_StopSound3D = 0x19,
    AC_StopSound2D = 0x1a,
    AC_PauseSound = 0x1b,
    AC_ResumeSound = 0x1c,
    AC_ResumeSoundB = 0x1d,
    AC_ForgetSound2D = 0x1e,
    AC_ReleaseSound2D = 0x1f,
    AC_ForgetSound3D = 0x20,
    AC_ReleaseSound3D = 0x21,
    AC_PlaySoundGroup = 0x22,
    AC_StopSoundGroup = 0x23,
    AC_SetMusicVolume = 0x24,
    AC_SetSound3DPosition = 0x25,
    AC_FadeOutSound2D = 0x26,
    AC_FadeOutSound3D = 0x27,
    AC_SetSound2DVolume = 0x28,
    AC_SetSound2DVolumeScale = 0x29,
    AC_SetSound3DVolume = 0x2a,
    AC_SetSound3DVolumeScale = 0x2b,
    AC_SetSoundGroupVolume = 0x2c,
    AC_SetSound2DPitchShift = 0x2d,
    AC_SetSound2DPitchShiftAndScale = 0x2e,
    AC_SetSound3DPitchShift = 0x2f,
    AC_SetSound3DPitchShiftAndScale = 0x30,
    AC_Pause = 0x31,
    AC_Resume = 0x32,
};

// One queued command. Copied with the compiler's copy constructor and assignment (the arrays are copied as
// blocks); what each slot holds depends on the type (the AudioManager member that posts it).
struct AudioCommand {
    int type;    // eAudioCommand
    DWORD time;  // timeGetTime when posted
    int args[8];
    float values[4];
    void* objects[4];
    NiPoint3 points[2];
    String text;
};

enum {
#ifdef PIRATES_MODERN
    // The game posts a few commands every frame (the listener, the wake's and the wind's positions and levels), and
    // the audio thread takes them every 30 ms. The original's 100 held its ~32 fps; uncapped, a few hundred frames a
    // second fill it within a round, and the full queue stops the game until the audio thread has emptied it (a stall
    // of up to 30 ms, again and again). 2048 holds about 3000 frames a second at ~20 commands a frame.
    AUDIO_QUEUE_SIZE = 2048,
#else
    AUDIO_QUEUE_SIZE = 100,
#endif
    AUDIO_QUEUE_NEARLY_FULL = AUDIO_QUEUE_SIZE - 3,  // past this, Post waits until the queue is empty
    AUDIO_THREAD_PERIOD_MS = 30,                      // the audio thread's wait between rounds
    AUDIO_DELAY_BUCKET_MS = 10,
    AUDIO_DELAY_BUCKETS = 51,  // the statistics' histogram of command delays; the last bucket takes the rest
};

// A ring of commands: the game thread posts at m_write, the audio thread takes them from m_read.
class AudioQueue {
public:
    AudioQueue();
    ~AudioQueue();

    // Copies the command in, waiting while the ring is nearly full; false when the audio system is not running.
    bool Post(AudioCommand command);
    // Carries out the commands posted since the last round (the audio thread).
    void Process();
    // Empties the queue and reports the statistics (remarks group "Sound").
    void Close();

    int Pending() const {
        int count = m_write - m_read;
        if (count < 0) {
            count += AUDIO_QUEUE_SIZE;
        }
        return count;
    }

    AudioCommand m_commands[AUDIO_QUEUE_SIZE];
    int m_write;
    int m_read;
};

void ExecuteAudioCommand(const AudioCommand& command);

// Remarks of the audio queue (group "Sound").
bool OutputAudioQueueRemarksF(int level, const char* format, ...);

#endif
