#ifndef PLATFORM_MOVIEANDGAMEPAD_H
#define PLATFORM_MOVIEANDGAMEPAD_H

#include <NiCamera.h>
#include <NiTArray.h>

#include "core/String.h"
#include "game/GameTypes.h"

class NiNode;

// ---------------------------------------------------------------------------------------------------------------
// The game clock. GetInputLogTime is the wall clock, or the recorded one when an input log is played back (/Si);
// UpdateInputLogTime advances the scaled game time from it once a frame.

double GetElapsedSeconds();
double GetInputLogTime();
void ResetInputLogTime(double currentScaledTimeSecs);
void UpdateInputLogTime(bool paused);

// ---------------------------------------------------------------------------------------------------------------
// Gamepad channels: g_gamepads.pads[0] is all pads together, pads[1..4] the ports. The ports are read by the device
// layer in core/FileStream (OpenGamepads, PollGamepads, UpdateGamepadChannels, SetGamepadRumble).

enum {
    GAMEPAD_CHANNEL_COUNT = 20,
    GAMEPAD_ALL = 0,  // the pads[] entry that sums the ports
    GAMEPAD_FIRST_PORT = 1,
    GAMEPAD_LAST_PORT = 4,
};

// A rumble that goes from one strength to another over a time, on the scaled game clock.
struct GamepadRumbleRamp {
    float fromLeft;
    float fromRight;
    float toLeft;
    float toRight;
    int startMs;
    unsigned int durationMs;
    bool active;
};

void SetGamepadChannelState(int gamepadIndex, int channelIndex, float value);
void UpdateGamepads(bool logInput);
void RumbleGamepads(int port, float left, float right);
void UpdateGamepadRumble();

// ---------------------------------------------------------------------------------------------------------------
// Bink movies, with optional subtitles from <movie>_<LANGUAGE>.txt.

// One subtitle line: "start, end, fade in, fade out, text", times in milliseconds from the start of the movie.
class Subtitle {
public:
    explicit Subtitle(const String& line);

    String m_text;
    unsigned int m_endMs;
    unsigned int m_fadeInMs;
    unsigned int m_fadeOutMs;
    unsigned int m_startMs;
};

enum eSubtitlePhase {
    SP_None = 0,
    SP_FadeIn = 1,
    SP_FadeOut = 2,
};

class MovieSubtitles {
public:
    MovieSubtitles() {
        Clear();
    }
    ~MovieSubtitles() {
        Clear();
    }

    void Clear();
    void Load(String moviePath);
    void Start();
    void Next();
    void Update();
    void Draw(int alpha);

    bool m_bStarted;
    int m_phase;  // eSubtitlePhase
    NiTArray<Subtitle*> m_lines;
    void* m_font;
    int m_current;  // index into m_lines, -1 after the last
    int m_textScale;
    unsigned int m_colour;
    unsigned int m_phaseEndMs;
    unsigned int m_startMs;
};

struct BINK;
struct IDirect3DSurface9;
struct IDirect3DTexture9;
struct IUnknown;

class BinkMovie {
public:
    BinkMovie()
        : m_bink(NULL), m_bStretch(false), m_bYuvSurface(false), m_surface(NULL), m_texture(NULL), m_unk10(NULL),
          m_unk14(NULL), m_bLinearFilter(true) {
    }
    ~BinkMovie() {
        Close();
    }

    static void UseDirectSound();
    bool Open(const char* path, float volume);
    bool ShowFrame();
    void Close();

    BINK* m_bink;
    bool m_bStretch;       // the device can stretch the frame from a surface to the back buffer
    bool m_bYuvSurface;    // the frame surface is YUY2, else X8R8G8B8
    bool m_bLinearFilter;  // cleared when a filtered stretch fails
    IDirect3DSurface9* m_surface;
    IDirect3DTexture9* m_texture;
    IUnknown* m_unk10;
    IUnknown* m_unk14;
    MovieSubtitles m_subtitles;
};

// Hides the cursor for its lifetime, however many ShowCursor(TRUE) calls are outstanding.
class CursorHider {
public:
    CursorHider() : m_hideCount(0) {
        do {
            ++m_hideCount;
        } while (ShowCursor(FALSE) >= 0);
    }
    ~CursorHider();

    unsigned int m_hideCount;
};

// Plays the movie to its end, or until "Menu" or the window losing focus (false then). Every caller passes 1 for
// volume, which is not read (the movie plays at GetMovieVolume).
bool PlayBikMovie(const char* path, float volume);
// TODO(handoff): remove when menu/IntroScene.cpp is updated
inline bool PlayBikMovie(const char* path) {
    return PlayBikMovie(path, 1.0f);
}

// ---------------------------------------------------------------------------------------------------------------
// For game/GameGlobals.h (after consolidation):
extern bool g_bAppActive;                          // 326b3c
extern double g_inputLogTimeStamps[64];            // 4c8290
extern int g_inputLogTimerCounter;                 // 4c84b8
extern int g_gameFrameCount;                       // 4cab68
extern unsigned int g_gamepadTimeMs;               // 4c84d4
extern unsigned int g_gamepadPrevTimeMs;           // 4c84d8
extern int g_activeGamepadPort;                    // 4c84dc
extern gamepads g_previousGamepads;                // 4c84e0
extern int g_playerGamepadPorts[2];                // 4caba8
extern GamepadRumbleRamp g_rumbleRamps[2];         // 4cab70
extern NiCameraPtr kUiCamera;                      // 4e9fe0 (as platform/WinMain.h has it)
extern NiNode* g_pInterfaceRoot;                   // 4ea008

// For audio/AudioDefines.h (after consolidation):
// The movie volume, 0..1, from the sound settings; 0 with the sound off.
float GetMovieVolume();                            // 98450

// Releases the input device at shutdown (its address in ESI).
int FUN_004ab230(void** device);

// Queues a state change on an attached effect (the effect in ESI).
void FUN_004ab0d0(void* effect, int state, int durationMs);

#endif
