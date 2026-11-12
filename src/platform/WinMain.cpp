#include "platform/WinMain.h"

#include <float.h>
#include <NiShaderFactory.h>
#include <stdlib.h>
#include <string.h>

#include "audio/AudioManager.h"
#include "audio/AudioSystem.h"
#include "core/FileStream.h"
#include "core/Remarks.h"
#include "core/TextFormat.h"
#include "game/CityEconomy.h"
#include "input/Input.h"
#include "platform/MovieAndGamepad.h"
#include "quest/TreasureMaps.h"
#include "render/EffectManager.h"
#include "render/FShadowManager.h"
#include "render/HudDraw.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"
#include "render/ShipShaders.h"
#include "render/TimedEffects.h"
#include "render/Wake.h"
#include "sailing/SeaLife.h"
#include "sailing/ShipWakeFx.h"
#include "scene/TownScenery.h"
#include "terrain/FLandscapeCells.h"
#include "ui/FFont.h"
#include "ui/Fonts.h"

PiratesApp g_app;
char g_windowTitle[] = "Sid Meier's ~ Pirates!";
String g_audio3DDriverName;
String g_unkAppText;
String g_commandLineSaveFile;
int g_interfaceCameraDistance = 640;
FILETIME g_exeFileTime;
int g_watchdogLateMsTotal;
DWORD g_recentWatchdogWarnings[WATCHDOG_WARNING_CAPACITY];
int g_heapCheck;
char g_bDisableShadersActive;
bool g_bUnkPausedBeforeDeactivate;
void* g_pUnkFont;

NiCameraPtr g_spCamera;
NiCameraPtr g_spUnkCamera;
NiCameraPtr kUiCamera;
NiNodePtr g_spSceneRoot;
NiNodePtr g_spUnkWorldRoot;
NiNodePtr g_spBattleModelParent;
NiNodePtr g_spUnkLitNode;
NiNodePtr g_spUnkSceneNode1;
NiNodePtr g_spUnkSceneNode2;
NiNodePtr g_spUnkSceneNode3;
NiNodePtr g_spUnkSceneNode4;
NiNodePtr g_spInterfaceRoot;
NiNodePtr g_spUnkSceneNode5;
NiNodePtr g_spUnkSceneNode6;

static const float s_cameraTurnRadians = 0.785398163f;
static const float s_defaultFieldOfView = 45.0f;
static const float s_minGamma = 0.5f;
static const float s_maxGamma = 1.5f;
static const DWORD s_watchdogExitCode = 0x45;
static const int s_titleScreenWidth = 1024;
static const int s_titleScreenHeight = 768;
static char s_fileTimeText[64];

// ---- Config.ini

void LoadConfigFile(const char* fileName) {
    IniFile ini;
    String path;
    path = GetUserGameDirectory();
    path += fileName;
    if (IniFile_Load(&ini, path.m_chars)) {
        int value;
        IniFile_SetGroup(&ini, "User Settings");
        IniFile_GetInt(&ini, "WindowWidth", &g_windowWidth);
        IniFile_GetInt(&ini, "WindowHeight", &g_windowHeight);
        if (IniFile_GetInt(&ini, "AudioSystem", &value)) {
            g_bEnableSound = value != 0;
        }
        if (IniFile_GetInt(&ini, "FullScreen", &value)) {
            g_bFullscreen = value != 0;
        } else {
            g_bFullscreen = true;
        }
        if (IniFile_GetInt(&ini, "GameSpy", &value)) {
            g_bUseGameSpy = value != 0;
        }
        IniFile_GetInt(&ini, "WatchDog", &g_watchdogPriority);
        IniFile_GetInt(&ini, "HeapCheck", &g_heapCheck);
        if (IniFile_GetInt(&ini, "DebugKeys", &value)) {
            g_bEnableDebugKeys = value != 0;
        }
        IniFile_GetFloat(&ini, "Gamma", &g_gamma);
        if (g_gamma < s_minGamma) {
            g_gamma = s_minGamma;
        } else if (g_gamma > s_maxGamma) {
            g_gamma = s_maxGamma;
        }
        if (IniFile_GetInt(&ini, "AllowScreenShots", &value)) {
            g_bAllowScreenshots = value != 0;
        }
        if (IniFile_GetInt(&ini, "DebugShaders", &value)) {
            g_bDebugShaders = value != 0;
        }
        if (IniFile_GetInt(&ini, "CreateFNT", &value)) {
            g_bCreateFNT = value != 0;
        }
        // In minutes.
        float timeInMenu = -1.0f;
        IniFile_GetFloat(&ini, "TimeInMenu", &timeInMenu);
        if (timeInMenu != -1.0f) {
            g_msInMenu = (int)(timeInMenu * 1000.0f * 60.0f);
        }
        // In percent.
        IniFile_GetFloat(&ini, "AttractAudioLevel", &g_attractAudioLevel);
        g_attractAudioLevel = g_attractAudioLevel * 0.01f;
        if (IniFile_GetInt(&ini, "TerrainShader", &value)) {
            g_bUseTerrainShader = value != 0;
        }
        if (IniFile_GetInt(&ini, "KeypadStatus", &value)) {
            g_bKeypadSomething = value != 0;
        } else {
            g_bKeypadSomething = true;
        }
        IniFile_GetString(&ini, "3DAudioDriver", &g_audio3DDriverName);
        SetAudio3DDriver(g_audio3DDriverName);
        IniFile_GetFloat(&ini, "MasterVolume", &MasterVolume());
        IniFile_GetFloat(&ini, "MusicVolume", &MusicVolume());
        IniFile_GetFloat(&ini, "SFXVolume", &SfxVolume());
        IniFile_GetFloat(&ini, "DanceVolume", &DanceVolume());
        IniFile_GetInt(&ini, "WaterDetail", &g_waterDetail);
        IniFile_GetInt(&ini, "WorldDetail", &g_worldDetail);
        IniFile_GetInt(&ini, "ObjectDetail", &g_objectDetail);
        String name;
        if (IniFile_GetString(&ini, "MyName", &name)) {
            g_playerName.text = name.m_chars;
        }
        String remarks;
        if (IniFile_GetString(&ini, "Remarks", &remarks)) {
            ParseRemarkOptions(remarks.m_chars);
        }
        if (IniFile_GetInt(&ini, "ShowMenuBox", &value)) {
            g_bShowMenuBox = value != 0;
        } else {
            g_bShowMenuBox = true;
        }
        if (IniFile_GetInt(&ini, "DisplayShadows", &value)) {
            g_bEnableShadows = value != 0;
        } else {
            g_bEnableShadows = true;
        }
        if (IniFile_GetInt(&ini, "TrilinearFiltering", &value)) {
            g_bTrilinearFiltering = value != 0;
        } else {
            g_bTrilinearFiltering = true;
        }
        FUN_004d05f0(g_bTrilinearFiltering != 0);
        if (IniFile_GetInt(&ini, "DisableShaders", &value)) {
            g_bDisableShaders = value != 0;
        } else {
            g_bDisableShadersActive = !AreShadersSupported();
        }
        if (IniFile_GetInt(&ini, "AdvancedLighting", &value)) {
            g_bEnableAdvLighting = value != 0;
        } else {
            g_bEnableAdvLighting = false;
        }
        IniFile_GetString(&ini, "CustomSail", &CustomSailName);
        IniFile_GetString(&ini, "CustomFlag", &CustomFlagName);
        if (IniFile_GetInt(&ini, "IsSlowMachine", &value)) {
            g_bIsSlowMachine = value != 0;
        }
        if (IniFile_GetInt(&ini, "SkipIntro", &value)) {
            g_bSkipIntro = value != 0;
        }
        if (IniFile_GetInt(&ini, "SkipMovie", &value)) {
            g_bSkipMovie = value != 0;
        }
        IniFile_GetInt(&ini, "MaxDolphinz", &g_maxDolphins);
        IniFile_GetInt(&ini, "DolphinzFreq", &g_dolphinFreq);
        IniFile_GetInt(&ini, "DolphinzStartAt", &g_dolphinsStartAt);
        IniFile_GetInt(&ini, "MaxGullz", &g_maxGulls);
        IniFile_GetInt(&ini, "GullzFreq", &g_gullFreq);
        IniFile_GetInt(&ini, "GullzEndAt", &g_gullsEndAt);
        if (IniFile_GetInt(&ini, "Canuck", &value)) {
            g_bCanadian = value != 0;
        }
    }
    if (g_windowWidth == 0) {
        g_bRecreateConfigFile = true;
        g_windowWidth = DEFAULT_WINDOW_WIDTH;
        g_windowHeight = DEFAULT_WINDOW_HEIGHT;
    }
    g_windowWidth4 = g_windowWidth;
}

// Replaces the key's value, or adds the key.
__declspec(noinline) void WriteConfigString(IniFile* ini, const char* key, String value) {
    String existing;
    if (IniFile_GetString(ini, key, &existing)) {
        IniFile_SetString(ini, key, value.m_chars);
    } else {
        IniFile_PutString(ini, key, value.m_chars);
    }
}

static inline void WriteConfigInt(IniFile* ini, const char* key, int value) {
    int existing;
    if (IniFile_GetInt(ini, key, &existing)) {
        IniFile_SetInt(ini, key, &value);
    } else {
        IniFile_PutInt(ini, key, &value);
    }
}

static inline void WriteConfigBool(IniFile* ini, const char* key, bool value) {
    int intValue;
    if (IniFile_GetInt(ini, key, &intValue)) {
        intValue = value;
        IniFile_SetInt(ini, key, &intValue);
    } else {
        intValue = value;
        IniFile_PutInt(ini, key, &intValue);
    }
}

static inline void WriteConfigFloat(IniFile* ini, const char* key, float value) {
    float existing;
    if (IniFile_GetFloat(ini, key, &existing)) {
        IniFile_SetFloat(ini, key, &value);
    } else {
        IniFile_PutFloat(ini, key, &value);
    }
}

// Writes the settings the game changes (the options screens, the benchmark) into the file, keeping its other keys.
void WriteConfigFile(const char* fileName) {
    IniFile ini;
    String path;
    path = GetUserGameDirectory();
    path += fileName;
    if (IniFile_Load(&ini, path.m_chars)) {
        IniFile_SetGroup(&ini, "User Settings");
    } else {
        IniFile_AddGroup(&ini, "User Settings");
    }
    WriteConfigString(&ini, "MyName", g_playerName.text);
    WriteConfigFloat(&ini, "Gamma", g_gamma);
    WriteConfigBool(&ini, "KeypadStatus", g_bKeypadSomething != 0);
    WriteConfigBool(&ini, "DisplayShadows", g_bEnableShadows != 0);
    WriteConfigBool(&ini, "TrilinearFiltering", g_bTrilinearFiltering != 0);
    WriteConfigBool(&ini, "DisableShaders", g_bDisableShaders != 0);
    WriteConfigBool(&ini, "AdvancedLighting", g_bEnableAdvLighting != 0);
    WriteConfigInt(&ini, "WindowWidth", g_windowWidth);
    WriteConfigInt(&ini, "WindowHeight", g_windowHeight);
    WriteConfigInt(&ini, "WaterDetail", g_waterDetail);
    WriteConfigInt(&ini, "WorldDetail", g_worldDetail);
    WriteConfigInt(&ini, "ObjectDetail", g_objectDetail);
    WriteConfigString(&ini, "3DAudioDriver", g_audioManager.m_3dDriverName);
    WriteConfigFloat(&ini, "MasterVolume", MasterVolume());
    WriteConfigFloat(&ini, "MusicVolume", MusicVolume());
    WriteConfigFloat(&ini, "SFXVolume", SfxVolume());
    WriteConfigFloat(&ini, "DanceVolume", DanceVolume());
    WriteConfigString(&ini, "CustomSail", CustomSailName);
    WriteConfigString(&ini, "CustomFlag", CustomFlagName);
    WriteConfigBool(&ini, "IsSlowMachine", g_bIsSlowMachine != 0);
    IniFile_Save(&ini, path.m_chars, false);
}

// ---- Start-up and shut-down

// Measures how late the thread's 10 ms sleeps wake: a debugging aid, started when Config.ini sets "WatchDog" (the
// thread's priority).
DWORD WINAPI WatchdogThreadFunc(LPVOID context) {
    while (!g_bQuitting) {
        if ((g_bWatchdogInitialized & 1) == 0) {
            g_bWatchdogInitialized |= 1;
            g_lastWatchdogTime = timeGetTime();
        }
        DWORD now = timeGetTime();
        DWORD elapsed = now - g_lastWatchdogTime;
        if (elapsed > WATCHDOG_LATE_MS) {
            g_watchdogLateMsTotal += elapsed - WATCHDOG_PERIOD_MS;
            OutputMainRemarksF(RL_Detail, "thread: %d", elapsed);
            if (g_watchdogWarningIndex < WATCHDOG_WARNING_CAPACITY) {
                g_recentWatchdogWarnings[g_watchdogWarningIndex] = elapsed;
                g_watchdogWarningIndex++;
            }
        }
        g_nWatchdogChecks++;
        g_lastWatchdogTime = now;
        Sleep(WATCHDOG_PERIOD_MS);
    }
    return s_watchdogExitCode;
}

// The animated wait cursor, from a loose file (LoadCursorFromFile cannot read the archives); Windows 95 / 98 get a
// simpler one.
void LoadWaitCursor() {
    OSVERSIONINFOA version;
    memset(&version, 0, sizeof(version));
    String path;
    version.dwOSVersionInfoSize = sizeof(version);
    GetVersionExA(&version);
    const char* name;
    if (version.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS && version.dwMajorVersion <= 4) {
        name = "wait_lowend.ani";
    } else {
        name = "Wait.ani";
    }
    path = name;
    AssetEntry* entry = FindAsset(path.m_chars, NULL);
    if (entry != NULL) {
        String* folder = entry->container;
        if (folder == NULL || folder->m_chars[folder->Length() - 1] == '\\') {
            if (folder == NULL) {
                folder = &g_emptyString;
            }
            path = folder->m_chars + entry->name;
        }
    }
    g_hWaitCursor = LoadCursorFromFileA(path.m_chars);
}

bool InitEngine(HWND hWnd, int width, int height, bool fullscreen, bool unk) {
    g_bDisableShadersActive = g_bDisableShaders;
    if (g_watchdogPriority != 0) {
        HANDLE thread = CreateThread(NULL, 0, WatchdogThreadFunc, NULL, 0, NULL);
        SetThreadPriority(thread, g_watchdogPriority);
        CloseHandle(thread);
    }
    int error = CreateRenderer(NULL, fullscreen, hWnd, width, height, unk);
    ShutdownAssetIndexes();
    g_pBaseAssetIndex = NewAssetIndex("Assets");
    LoadWaitCursor();
    HCURSOR waitCursor = g_hWaitCursor;
    if (waitCursor == NULL) {
        waitCursor = LoadCursorA(NULL, IDC_WAIT);
    }
    HCURSOR previousCursor = GetCursor();
    SetCursor(waitCursor);
    if (g_struct1.LoadTokens("Text.INI")) {
        g_struct1.m_output = g_strBuffer;
        g_struct1.m_outputSize = sizeof(g_strBuffer);
        g_struct1.m_tokenPrefix = '@';
        g_struct1.SelectDefaultLanguage(true);
    }
    if (error != 0) {
        DWORD directXVersion;
        GetDirectXVersion(&directXVersion);
        if (directXVersion < DIRECTX_VERSION_9_0C) {
            MessageBoxA(g_app.m_hWnd,
                        g_struct1.SetText("Pirates! requires DirectX 9.0c.  Please Install and try again."), NULL,
                        MB_OK);
            SetCursor(previousCursor);
            return false;
        }
        {
            String caption;
            String text;
            g_struct1.SetText("Initialization Error");
            caption = g_strBuffer;
            g_struct1.SetText(
                "Unable to initialize DirectX.\n\nView the readme file for possible solutions to this error.");
            text = g_strBuffer;
            MessageBoxA(hWnd, text.m_chars, caption.m_chars, MB_OK);
            ShutdownAssetIndexes();
            DestroyRenderer();
        }
        SetCursor(previousCursor);
        return false;
    }
    SetGamma(g_gamma);
    g_screenStack[g_screenDepth] = g_screenId;
    g_screenDepth++;
    if (g_bEnableSound && !FUN_00497fd0(&g_audioManager)) {
        g_bEnableSound = false;
    }
    if (DoesPathExist("custom")) {
        MountAssetIndexDir("custom");
    }
    if (DoesPathExist((GetUserGameDirectory() + "custom").m_chars)) {
        MountAssetIndexDir((GetUserGameDirectory() + "custom").m_chars);
    }
    OutputMainRemarksF(RL_Info, "FPU is %s precision", (_control87(0, 0) & _MCW_PC) == _PC_24 ? "SINGLE" : "DOUBLE");
    LoadShaderLibrary("assets/shaders/lib", "assets/shaders/fx/", "NiD3DXEffectShaderLib.nl9");
    LoadShaderLibrary("assets/shaders/lib", "assets/shaders/fx/", "NSBShaderLib.nl9");
    NiShaderFactory::SetShaderProgramFileDirectory("assets/shaders/fx/DX9");
    g_spRenderer->SetBackgroundColor(NiColor(94 / 255.0f, 164 / 255.0f, 226 / 255.0f));
    g_pScreenFlash = new ScreenFlash;

    g_spSceneRoot = new NiNode;
    g_spUnkWorldRoot = new NiNode;
    g_spBattleModelParent = new NiNode;
    g_spUnkLitNode = new NiNode;
    g_spUnkSceneNode1 = new NiNode;
    g_spUnkSceneNode2 = new NiNode;
    g_spUnkSceneNode3 = new NiNode;
    g_spUnkSceneNode4 = new NiNode;
    g_spInterfaceRoot = new NiNode;
    g_spUnkSceneNode5 = new NiNode;
    g_spUnkSceneNode6 = new NiNode;
    g_spSceneRoot->AttachChild(g_spUnkWorldRoot, true);
    g_spSceneRoot->AttachChild(g_spBattleModelParent, true);
    g_spSceneRoot->AttachChild(g_spUnkSceneNode1, true);
    g_spSceneRoot->AttachChild(g_spUnkSceneNode2, true);
    g_spSceneRoot->AttachChild(g_spUnkLitNode, true);
    g_spSceneRoot->AttachChild(g_spUnkSceneNode3, true);
    g_spSceneRoot->AttachChild(g_spUnkSceneNode4, true);
    g_spSceneRoot->AttachChild(g_spUnkSceneNode5, true);
    g_spInterfaceRoot->AttachChild(new NiNode, true);

    g_spCamera = new GameCamera(s_defaultFieldOfView);
    g_spCamera->SetScene(g_spSceneRoot);
    g_spCamera->SetRenderer(g_spRenderer);
    g_spCamera->SetTranslate(NiPoint3(10000.0f, 10000.0f, 3000.0f));
    NiMatrix3 turn;
    turn.MakeYRotation(s_cameraTurnRadians);
    g_spCamera->SetRotate(g_spCamera->GetRotate() * turn);
    turn.MakeZRotation(s_cameraTurnRadians);
    g_spCamera->SetRotate(g_spCamera->GetRotate() * turn);
    g_spUnkCamera = g_spCamera;

    NiFogPropertyPtr spFog = new NiFogProperty;
    spFog->SetFogColor(NiColor(93 / 255.0f, 163 / 255.0f, 225 / 255.0f));
    spFog->SetFog(true);
    spFog->SetFogFunction(NiFogProperty::FOG_Z_LINEAR);
    spFog->SetDepth(0.99f);
    g_spSceneRoot->AttachProperty(spFog);
    FUN_004d0080();

    // The interface is a plane g_interfaceCameraDistance in front of its camera, as wide as the field of view; how
    // much of its height shows follows the window's shape.
    float halfWidth = ((float)g_windowWidth / (float)g_windowWidth4) * 0.5f;
    float halfHeight = ((float)g_windowHeight / (float)g_windowWidth4) * 0.5f;
    kUiCamera = new GameCamera(s_defaultFieldOfView);
    kUiCamera->SetScene(g_spInterfaceRoot);
    kUiCamera->SetRenderer(g_spRenderer);
    kUiCamera->SetRotate(NiMatrix3(NiPoint3::UNIT_Y, NiPoint3::UNIT_Z, NiPoint3::UNIT_X));
    float distance = (float)g_interfaceCameraDistance;
    kUiCamera->SetViewFrustum(
        NiFrustum(-halfWidth, halfWidth, halfHeight, -halfHeight, distance * 0.9f, distance * 1.5f, false));
    kUiCamera->SetTranslate(NiPoint3(0.0f, (float)-g_interfaceCameraDistance, 0.0f));
    kUiCamera->Update(0.0f, true);

    g_pShadowManager = new FShadowManager(g_spCamera, NiColorA(0.05f, 0.0f, 0.05f, 0.5f));
    g_pUnkNodeList = new UnkNodeList;
    if (g_bCreateFNT) {
        FUN_004cff30();
    }
    FFont* defaultFont = new FFont;
    WorldLabelManager = defaultFont;
    FUN_00508670(defaultFont, "NewFontWithButtons_150.fnt");
    defaultFont->m_unk64 = g_pUnkFontSource->Unk1(2, 0);
    g_pCurrentFont = WorldLabelManager;
    g_pUnkFont = WorldLabelManager;
    g_spSceneRoot->Update(0.0f, true);
    g_spSceneRoot->UpdateEffects();
    g_spSceneRoot->UpdateProperties();
    FUN_004ff6b0(g_spCamera, 0.0f);

    g_shaderChoices = new ShaderChoice*[SHADER_CHOICE_COUNT];
    g_shaderChoices[SHADER_CHOICE_SAIL] = new SailShaderChoice;
    g_shaderChoices[SHADER_CHOICE_OCEAN_WATER] = new OceanWaterShaderChoice;
    g_shaderChoices[SHADER_CHOICE_SHIP_HULL] = new ShipHullShaderChoice;
    g_shaderChoices[SHADER_CHOICE_ENVIRONMENT_MAP] = new EnvironmentMapShaderChoice;
    LoadWakeSettings("Wake.ini");
    spFog = NULL;
    SetCursor(previousCursor);
    return true;
}

void ShutdownEngine() {
    g_pBackgroundStream->BackgroundLoadFinish();
    if (g_pScreenFlash != NULL) {
        delete g_pScreenFlash;
        g_pScreenFlash = NULL;
    }
    // The first pass marks every text unused, the second deletes them all.
    PurgeTextCache();
    PurgeTextCache();
    FUN_004bb2d0();
    g_spUnkWorldRoot = NULL;
    g_spBattleModelParent = NULL;
    g_spUnkSceneNode1 = NULL;
    g_spUnkLitNode = NULL;
    g_spUnkSceneNode2 = NULL;
    g_spUnkSceneNode3 = NULL;
    g_spUnkSceneNode4 = NULL;
    g_spInterfaceRoot = NULL;
    g_spSceneRoot = NULL;
    g_spUnkSceneNode5 = NULL;
    g_spUnkCamera = NULL;
    g_spCamera = NULL;
    kUiCamera = NULL;
    g_spUnkSceneNode6 = NULL;
    // TODO(handoff): drop the cast when WorldLabelManager is an FFont* (game/GameGlobals.h)
    FFont* defaultFont = static_cast<FFont*>(WorldLabelManager);
    if (defaultFont != NULL) {
        delete defaultFont;
    }
    if (g_pShadowManager != NULL) {
        delete g_pShadowManager;
    }
    if (g_pUnkNodeList != NULL) {
        delete g_pUnkNodeList;
        g_pUnkNodeList = NULL;
    }
    // TODO(handoff): drop the cast when g_pAdvancedLighting is an AdvancedLighting* (input/Input.h)
    AdvancedLighting* advancedLighting = static_cast<AdvancedLighting*>(g_pAdvancedLighting);
    if (advancedLighting != NULL) {
        delete advancedLighting;
        g_pAdvancedLighting = NULL;
    }
    ShutdownWakes();
    for (int i = 0; i < SHADER_CHOICE_COUNT; i++) {
        delete g_shaderChoices[i];
    }
    if (g_shaderChoices != NULL) {
        delete[] g_shaderChoices;
        g_shaderChoices = NULL;
    }
    if (g_bEnableSound) {
        FUN_00498260(&g_audioManager);
    }
    TextFormatter_Reset(&g_struct1);
    ShutdownAssetIndexes();
    DestroyRenderer();
}

void SetResolution(int width, int height) {
    if (g_windowWidth != width || g_windowHeight != height) {
        g_windowWidth = width;
        g_windowHeight = height;
        g_windowWidth4 = width;
        g_windowWidth2 = g_windowWidth3;
        g_windowHeight2 = g_windowHeight3;
        if (kUiCamera != NULL) {
            float halfWidth = ((float)g_windowWidth / (float)g_windowWidth4) * 0.5f;
            float halfHeight = ((float)g_windowHeight / (float)g_windowWidth4) * 0.5f;
            float distance = (float)g_interfaceCameraDistance;
            kUiCamera->SetViewFrustum(
                NiFrustum(-halfWidth, halfWidth, halfHeight, -halfHeight, distance * 0.9f, distance * 1.5f, false));
            kUiCamera->SetTranslate(NiPoint3(0.0f, (float)-g_interfaceCameraDistance, 0.0f));
            kUiCamera->Update(0.0f, true);
        }
        RECT window;
        window.left = 0;
        window.top = 0;
        window.right = width;
        window.bottom = height;
        AdjustWindowRectEx(&window, g_app.m_windowStyle, FALSE, g_app.m_windowExStyle);
        MoveWindow(g_app.m_hWnd, g_windowWidth / 8, g_windowHeight / 8, window.right - window.left,
                   window.bottom - window.top, TRUE);
        g_spRenderer->Recreate(g_windowWidth, g_windowHeight);
    }
}

void PurgeTextCache() {
    NiTMapIterator pos = g_textCache.GetFirstPos();
    while (pos != NULL) {
        const char* key;
        TextCacheEntry* entry;
        g_textCache.GetNext(pos, key, entry);
        if (entry->used) {
            entry->used = false;
        } else {
            g_textCache.RemoveAt(key);
            delete entry->text;
            delete entry;
        }
    }
}

char* FormatFileTime(const FILETIME* time, char* buffer) {
    FILETIME localTime;
    SYSTEMTIME systemTime;
    FileTimeToLocalFileTime(time, &localTime);
    FileTimeToSystemTime(&localTime, &systemTime);
    s_fileTimeText[0] = '\0';
    if (buffer == NULL) {
        buffer = s_fileTimeText;
    }
    GetDateFormatA(LOCALE_NEUTRAL, 0, &systemTime, "ddd',' MMM dd yyyy  --  ", strchr(buffer, '\0'), 32);
    GetTimeFormatA(LOCALE_NEUTRAL, 0, &systemTime, "hh':'mm':'ss tt", strchr(buffer, '\0'), 32);
    return buffer;
}

// ---- The application

bool PiratesApp::Idle() {
    FUN_0042b810();
    return false;
}

bool PiratesApp::HandleMessage(LRESULT* result, HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (FilterInputMessage(msg, wParam, lParam)) {
        *result = 0;
        return true;
    }
    if (msg == WM_CLOSE) {
        g_bQuitting = true;
    }
    return false;
}

void PiratesApp::OnActivate() {
    if (!g_bUnkPausedBeforeDeactivate) {
        g_gameFlags &= ~GF_UnkPaused;
    }
    g_audioManager.Resume(true);
    if (g_spSceneRoot != NULL) {
        int savedVariant = g_unkHudModelVariant;
        g_unkHudModelVariant = BLANK_SCREEN_HUD_LAYER;
        kHudQuad(NULL, 0, 0, 0, 0, 0, 0, g_windowWidth2, g_windowHeight2, 0xff000000, 0);
        g_unkHudModelVariant = savedVariant;
    }
}

void PiratesApp::OnDeactivate() {
    g_audioManager.Pause(true, false);
    g_bUnkPausedBeforeDeactivate = (g_gameFlags & GF_UnkPaused) != 0;
    g_gameFlags |= GF_UnkPaused;
}

void PiratesApp::OnSessionLogoff() {
    g_audioManager.Pause(true, false);
}

void PiratesApp::OnSessionLogon() {
    g_audioManager.Resume(true);
}

// ---- The program

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
    bool numLockOn = (GetKeyState(VK_NUMLOCK) & 1) != 0 && GetAsyncKeyState(VK_NUMLOCK) == 0;
    HANDLE exe = CreateFileA(__argv[0], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    GetFileTime(exe, NULL, NULL, &g_exeFileTime);
    FormatFileTime(&g_exeFileTime, g_buildVersion);
    CloseHandle(exe);
    char* exeDir = __argv[0];
    char* lastSeparator = strrchr(exeDir, '\\');
    if (lastSeparator != NULL) {
        *lastSeparator = '\0';
        SetCurrentDirectoryA(exeDir);
    }
    LoadConfigFile("Config.ini");
    g_bSafeMode = strstr(lpCmdLine, "/SAFEMODE") != NULL;
    if (g_bSafeMode) {
        g_windowWidth = DEFAULT_WINDOW_WIDTH;
        g_windowWidth4 = DEFAULT_WINDOW_WIDTH;
        g_windowHeight = DEFAULT_WINDOW_HEIGHT;
        WriteConfigFile("Config.ini");
    }
    const char* breakOption = strstr(lpCmdLine, "/BREAK=");
    if (breakOption != NULL) {
        atoi(breakOption + 7);
    }
    HICON icon = LoadIconA(hInstance, "PiratesIcon");
    if (g_app.Create("Sid Meier's Pirates! 21031", g_windowTitle, hInstance, g_windowWidth, g_windowHeight,
                     g_bFullscreen, icon, icon) == NULL) {
        SetNumLock(numLockOn);
        return -1;
    }
    g_unkAppText = g_app.m_unk48;
    g_bUpdate = strstr(lpCmdLine, "/UPDATE") != NULL;
    if (!InitEngine(g_app.m_hWnd, g_windowWidth, g_windowHeight, g_bFullscreen, true)) {
        SetNumLock(numLockOn);
        return 100;
    }
    g_windowWidth2 = g_windowWidth3;
    g_windowHeight2 = g_windowHeight3;
    if (g_app.m_version[0] < 1) {
        RegisterSaveFileAssociation(".pirates_savegame");
    }
    CreateShortcut("Saves", GetUserGameDirectory().m_chars);
    CreateShortcut("Config", (GetUserGameDirectory() + "Config.ini").m_chars);
    CreateShortcut("KeyMap", (GetUserGameDirectory() + "KeyMap.ini").m_chars);
    if (!g_bSkipIntro) {
        PlayBikMovie("Firaxis_Logo.bik", 1.0f);
        PlayBikMovie("Logos.bik", 1.0f);
    }
    FUN_0042c000();
    if (g_bQuitting) {
        ShutdownEngine();
#ifdef PIRATES_BUGFIX
        // Every other way out puts Num Lock back as it was.
        SetNumLock(numLockOn);
#endif
        return 0;
    }
    if (g_struct1.m_language == LANGUAGE_ENGLISH_US || g_struct1.m_language == LANGUAGE_ENGLISH_CANADA) {
        int width = s_titleScreenWidth;
        int height = s_titleScreenHeight;
        NiTexture* titleScreen = FUN_004cddf0("titleScreen.dds", 0, 0, &width, &height);
        kHudQuad(titleScreen, 0, 0, width, height, 0, 0, g_windowWidth2, g_windowHeight2, 0xffffffff, 0);
    } else {
        DrawHudImage("titleScreen_Euro.dds", 0, 0, s_titleScreenWidth, s_titleScreenHeight, 0, 0, g_windowWidth2,
                     g_windowHeight2, 0xffffffff, 0);
    }
    FUN_004d0cd0(false, 0.0f, 0);
    if (g_bRecreateConfigFile) {
        BenchmarkSystem();
        WriteConfigFile("Config.ini");
    }
    CreateWorldScene();
    g_commandLineSaveFile = GetCommandLineSaveFile();
    int exitCode = g_app.Run();
    DestroyWorldScene();
    ShutdownEngine();
    SetNumLock(numLockOn);
    return exitCode;
}

// ---- Settings applied elsewhere

void ApplyVolumeSettings() {
    g_audioSystem.GetChannel(VC_Master)->m_volume = MasterVolume();
    g_audioSystem.GetChannel(VC_Music)->m_volume = MusicVolume();
    g_audioSystem.GetChannel(VC_Sound)->m_volume = SfxVolume();
    g_audioSystem.GetChannel(VC_Dance)->m_volume = DanceVolume();
}

__declspec(noinline) void SetAudio3DDriver(String name) {
    g_audio3DDriverName = name;
    g_audioManager.Set3DAudioDriver(g_audio3DDriverName);
}
