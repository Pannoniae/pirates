#ifndef PLATFORM_WINMAIN_H
#define PLATFORM_WINMAIN_H

#include <NiCamera.h>
#include <NiNode.h>

#include "core/AssetIndex.h"
#include "core/IniFile.h"
#include "core/String.h"
#include "game/GameGlobals.h"
#include "game/GameTypes.h"
#include "platform/Application.h"

// The program: WinMain, the start-up and shut-down of the engine, the settings file (Config.ini) and the game's
// application object.

// The game's application (vtable 70de80): the frame loop runs inside Idle, which returns only when the game ends.
class PiratesApp : public GameApp {
public:
    virtual ~PiratesApp() {
        Quit(0);
    }
    virtual bool Idle();
    virtual bool HandleMessage(LRESULT* result, HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    // Losing and regaining the window pauses and resumes the game and its sound.
    virtual void OnActivate();
    virtual void OnDeactivate();
    virtual void OnSessionLogoff();
    virtual void OnSessionLogon();
};

extern PiratesApp g_app;  // 326b38

void LoadConfigFile(const char* fileName);
void WriteConfigFile(const char* fileName);
DWORD WINAPI WatchdogThreadFunc(LPVOID context);
void LoadWaitCursor();
// Makes the renderer, the scene roots and cameras, the fonts and the shared scene objects. False (after a message
// box) when Direct3D cannot be started.
bool InitEngine(HWND hWnd, int width, int height, bool fullscreen, bool unk);
// Undoes InitEngine, and stops the sound.
void ShutdownEngine();
// The options screen's resolution switch: the window, the interface camera and the device.
void SetResolution(int width, int height);
// Deletes the cached text drawings not drawn since the last call and marks the rest unused.
void PurgeTextCache();
// Appends the local date and time of the file time to buffer (a static buffer for NULL), which it returns.
char* FormatFileTime(const FILETIME* time, char* buffer);
// Copies the four volume settings into the audio system's volume channels.
void ApplyVolumeSettings();
void SetAudio3DDriver(String name);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd);

enum {
    // The window when Config.ini sets no width (the file is then written again after a benchmark), and with /SAFEMODE.
    DEFAULT_WINDOW_WIDTH = 800,
    DEFAULT_WINDOW_HEIGHT = 600,
    // DirectX 9.0c, as GetDirectXVersion reports it.
    DIRECTX_VERSION_9_0C = 0x90003,
    // The watchdog thread wakes this often and reports a wake this much later than that.
    WATCHDOG_PERIOD_MS = 10,
    WATCHDOG_LATE_MS = 20,
    WATCHDOG_WARNING_CAPACITY = 100,
    // g_unkHudModelVariant while OnActivate draws its black quad.
    BLANK_SCREEN_HUD_LAYER = 200,
};

// ---------------------------------------------------------------------------------------------------------------
// This unit's globals.
extern char g_windowTitle[];                 // 326364: "Sid Meier's ~ Pirates!"
extern String g_audio3DDriverName;           // 326b30: Config.ini's "3DAudioDriver"
extern String g_unkAppText;                  // 326ba0: a copy of g_app.m_unk48, made by WinMain
extern String g_commandLineSaveFile;         // 32680c: the saved game named by /FXSLOAD=
extern int g_interfaceCameraDistance;        // 326384: the interface camera's distance from its plane (640)
extern FILETIME g_exeFileTime;               // 4c9df8: the executable's last write time
extern int g_watchdogLateMsTotal;            // 4c9790
extern DWORD g_recentWatchdogWarnings[WATCHDOG_WARNING_CAPACITY];  // 4c9600
extern int g_heapCheck;                      // 4cac2c: Config.ini's "HeapCheck", read and not used here
extern char g_bDisableShadersActive;         // 4cad10: g_bDisableShaders as InitEngine found it (the database's
                                             // g_bDisableShaders2)
extern bool g_bUnkPausedBeforeDeactivate;    // 4cac25: GF_UnkPaused as OnDeactivate found it

// The scene: smart pointers made by InitEngine and released by ShutdownEngine.
extern NiCameraPtr g_spCamera;               // 4e9fd8: the world camera
extern NiCameraPtr g_spUnkCamera;            // 4e9fdc: the world camera again
extern NiCameraPtr kUiCamera;                // 4e9fe0: the interface camera
extern NiNodePtr g_spSceneRoot;              // 4e9fe8: the world camera's scene
extern NiNodePtr g_spUnkWorldRoot;           // 4e9fec
extern NiNodePtr g_spBattleModelParent;      // 4e9ff0
extern NiNodePtr g_spUnkLitNode;             // 4e9ff4
extern NiNodePtr g_spUnkSceneNode1;          // 4e9ff8
extern NiNodePtr g_spUnkSceneNode2;          // 4e9ffc
extern NiNodePtr g_spUnkSceneNode3;          // 4ea000
extern NiNodePtr g_spUnkSceneNode4;          // 4ea004
extern NiNodePtr g_spInterfaceRoot;          // 4ea008: the interface camera's scene
extern NiNodePtr g_spUnkSceneNode5;          // 4ea00c
extern NiNodePtr g_spUnkSceneNode6;          // 4ea010: not attached to either root

// ---------------------------------------------------------------------------------------------------------------
// For game/GameGlobals.h (after consolidation):
// - the four volumes (326388..326394) are float, 0..1: Config.ini reads and writes them as floats and the volume
//   channels take them as they are. Until then they are reached through these:
// TODO(handoff): remove when game/GameGlobals.h declares g_masterVolume .. g_danceVolume float
inline float& MasterVolume() {
    return reinterpret_cast<float&>(g_masterVolume);
}
inline float& MusicVolume() {
    return reinterpret_cast<float&>(g_musicVolume);
}
inline float& SfxVolume() {
    return reinterpret_cast<float&>(g_sfxVolume);
}
inline float& DanceVolume() {
    return reinterpret_cast<float&>(g_danceVolume);
}
// - the camera and scene node globals above are smart pointers (GameGlobals has g_pCamera, g_pUnkWaterArg (=
//   g_spSceneRoot), g_pUnkWorldRoot, g_pUnkLitNode, g_pUnkSceneNode2, g_pUnkSceneNode3 as raw pointers).
// - g_lastWatchdogTime / g_bWatchdogInitialized (4ed624 / 4ed628) are WatchdogThreadFunc's function-local static and
//   its guard.
// - WorldLabelManager (4c9dd8) is an FFont*; 4c9ddc is a second FFont* set to it with g_pCurrentFont.
extern void* g_pUnkFont;                     // 4c9ddc

// For core/TextFormat.h (after consolidation): TextFormatter::Reset (f74e0) empties the names, strings and numbers.
void TextFormatter_Reset(TextFormatter* formatter);
// For core/AssetIndex.h (after consolidation): the constructor (d4b00) takes the folder ("Assets") and four more
// arguments the start-up passes as 0; MountAssetIndex (f5290) takes a folder path and one more argument (0 here).
// TODO(handoff): remove both when core/AssetIndex.h takes const char*
inline AssetIndex* NewAssetIndex(const char* dir) {
    return new AssetIndex(reinterpret_cast<unsigned int>(dir), 0, 0, 0, 0);
}
inline AssetIndex* MountAssetIndexDir(const char* dir) {
    return MountAssetIndex(reinterpret_cast<unsigned int>(dir), 0);
}

#endif
