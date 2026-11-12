// The mouse wheel and the X buttons.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0500
#endif
#include "input/Input.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <NiCamera.h>
#include <NiStream.h>
#include <NiTStringMap.h>

#include "audio/AudioSystem.h"
#include "core/AssetIndex.h"
#include "core/FileStream.h"
#include "core/IniFile.h"
#include "core/Remarks.h"
#include "core/String.h"
#include "game/GameGlobals.h"
#include "pedia/Pedia.h"
#include "pedia/PediaNavigation.h"
#include "platform/MovieAndGamepad.h"
#include "quest/TreasureMaps.h"
#include "render/HudDraw.h"
#include "render/Renderer.h"
#include "render/ShipShaders.h"
#include "scene/TownScenery.h"
#include "town/TownScene.h"
#include "ui/FxWidgets.h"
#include "ui/MessageBox.h"

short kRegionY1[CLICK_REGION_MAX];
short kRegionX1[CLICK_REGION_MAX];
short kRegionY0[CLICK_REGION_MAX];
short kRegionX0[CLICK_REGION_MAX];
short kRegionId[CLICK_REGION_MAX];
short kRegionN;

int kCursorX;
int kCursorY;
int g_clickX;
int g_clickY;
int MOUSE_MODE;
int g_mouseButtons;
int g_clickShift;
int g_clickCtrl;

int g_freeCameraAngles[3];
NiPoint3 g_freeCameraPosition;

// The mouse as the message filter last saw it; GetRawInput latches it into the g_click* globals.
static int s_mouseDownX;
static int s_mouseDownY;
static int s_mouseClick;
static int s_mouseButtons;
static int s_mouseShift;
static int s_mouseCtrl;

// Never set: when it is, every input message reads as Esc.
static bool s_bForceEscape;

// Per gamepad, the input log timer tick of its last read.
static int s_gamepadReadTick[5];

// The last KEY_HISTORY_LENGTH gamepad keys, shown by the Menu remarks at detail level.
const int KEY_HISTORY_LENGTH = 20;
static unsigned char s_keyHistory[KEY_HISTORY_LENGTH];
static int s_keyHistoryEnd;

static int s_freeCameraLastX;
static int s_freeCameraLastY;

// KeyMap.ini's "numN" names, by N: the keys of the numeric keypad with Num Lock off.
static int s_numpadKeys[10] = {
    0,
    INPUT_KEY_VIRTUAL + VK_END,
    INPUT_KEY_VIRTUAL + VK_DOWN,
    INPUT_KEY_VIRTUAL + VK_NEXT,
    INPUT_KEY_VIRTUAL + VK_LEFT,
    INPUT_KEY_VIRTUAL + VK_CLEAR,
    INPUT_KEY_VIRTUAL + VK_RIGHT,
    INPUT_KEY_VIRTUAL + VK_HOME,
    INPUT_KEY_VIRTUAL + VK_UP,
    INPUT_KEY_VIRTUAL + VK_PRIOR,
};

// The on-screen keypad's click regions (a 3 x 3 grid, row by row) that GetInputAxis reads as arrows.
enum {
    KEYPAD_REGION_UP = 0xc9,
    KEYPAD_REGION_LEFT = 0xcb,
    KEYPAD_REGION_RIGHT = 0xcd,
    KEYPAD_REGION_DOWN = 0xcf,
};

// The debug keys (with g_bEnableDebugKeys): control characters, Ctrl + the letter.
enum {
    DEBUG_KEY_RELOAD_LIGHTING = 'A' - '@',
    DEBUG_KEY_LIST_TEXTURES = 'C' - '@',
    DEBUG_KEY_TEXTURE_STATS = 'D' - '@',
    DEBUG_KEY_MEMORY_STATS = 'E' - '@',
    DEBUG_KEY_FPS = 'F' - '@',
    DEBUG_KEY_LOAD_PEDIA_TITLES = 'O' - '@',
    DEBUG_KEY_VOICE_STATS = 'S' - '@',
    DEBUG_KEY_BUILD_VERSION = 'V' - '@',
};

const int DEBUG_TEXT_SIZE = 100;
// The free camera's angles are binary: the full circle is 2^32.
const double ANGLE_UNITS_PER_DEGREE = 4294967296.0 / 360.0;
const float FREE_CAMERA_STEP = 10.0f;

bool OutputMenuRemarksF(int level, const char* format, ...)
{
    if (!g_bOutputRemarks || (level != RL_Always && g_remarkLevels == 0)) {
        return false;
    }
    va_list args;
    va_start(args, format);
    return OutputRemarksVF(g_menuRemarkGroup, level, format, args);
}

bool FilterInputMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    int button = 0;
    if (!g_bAppActive || g_bAppSuspended) {
        return false;
    }
    if (g_pFxWidgetLibrary != NULL && msg >= WM_MOUSEFIRST && msg <= WM_XBUTTONDBLCLK) {
        FUN_005025d0(g_pFxWidgetLibrary, msg, wParam, lParam);
    }
    switch (msg) {
    case WM_KEYDOWN:
        g_lastVKeyPressed = wParam;
        break;
    case WM_KEYUP:
        if (wParam == VK_SNAPSHOT) {
            g_bPrintScreenPressed = 1;
        }
        break;
    case WM_CHAR:
        g_lastCharTyped = wParam;
        break;
    case WM_SYSKEYDOWN:
        if (wParam != VK_F10) {
            return false;
        }
        g_lastVKeyPressed = wParam;
        break;
    case WM_SYSKEYUP:
        if (wParam == VK_SNAPSHOT) {
            g_bPrintScreenPressed = 1;
            g_pScreenShot->m_bUnkC = true;
        }
        break;
    case WM_MOUSEMOVE:
        kCursorX = LOWORD(lParam) * g_windowWidth3 / g_windowWidth;
        kCursorY = HIWORD(lParam) * g_windowHeight3 / g_windowHeight;
        break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        button = 1;
        g_mouseDown |= 1;
        break;
    case WM_LBUTTONUP:
        g_mouseDown &= ~1;
        break;
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
        button = 2;
        g_mouseDown |= 2;
        break;
    case WM_RBUTTONUP:
        g_mouseDown &= ~2;
        break;
    case WM_MBUTTONDOWN:
        button = 4;
        break;
    case WM_MOUSEWHEEL:
        // The wheel delta is the high word, signed: above 0x8000 the wheel turned towards the user.
        if (g_pedia.m_bOpen) {
            if (HIWORD(wParam) > 0x8000) {
                FUN_004c59b0(&g_pedia, 1);
            } else if (HIWORD(wParam) < 0x8000) {
                FUN_004c5a60(&g_pedia, 1);
            }
        } else if (HIWORD(wParam) > 0x8000) {
            if (++g_unkZoomLevel > 10) {
                g_unkZoomLevel = 10;
            }
        } else if (HIWORD(wParam) < 0x8000) {
            if (--g_unkZoomLevel < -13) {
                g_unkZoomLevel = -13;
            }
        }
        break;
    case WM_XBUTTONDOWN:
        if (g_pedia.m_bOpen) {
            if (LOWORD(wParam) == MK_XBUTTON1) {
                FUN_004c5960(&g_pedia);
            } else if (LOWORD(wParam) == MK_XBUTTON2) {
                FUN_004c5910(&g_pedia);
            }
        }
        break;
    default:
        return false;
    }
    if ((GetKeyState(VK_NUMLOCK) & 1) != 0 && GetAsyncKeyState(VK_NUMLOCK) == 0) {
        FUN_004b0560(false);
    }
    if (button != 0 || g_mouseDown != s_mouseButtons) {
        s_mouseButtons = g_mouseDown;
        s_mouseDownX = LOWORD(lParam) * g_windowWidth3 / g_windowWidth;
        s_mouseDownY = HIWORD(lParam) * g_windowHeight3 / g_windowHeight;
        g_lastVKeyPressed = button;
        s_mouseClick = button;
        s_mouseCtrl = HIBYTE(GetAsyncKeyState(VK_CONTROL));
        s_mouseShift = HIBYTE(GetAsyncKeyState(VK_SHIFT));
    }
    if (s_bForceEscape) {
        g_lastCharTyped = 0x1b;
        g_lastVKeyPressed = 0;
        return true;
    }
    if (g_lastCharTyped != 0) {
        g_lastVKeyPressed = 0;
    }
    return true;
}

unsigned int GetElapsedTimeMs()
{
    static DWORD s_startTime = timeGetTime();
    return timeGetTime() - s_startTime;
}

int WaitForKey(unsigned int timeoutMs)
{
    int key = 0;
    unsigned int start = GetElapsedTimeMs();
    if (!g_bQuitting) {
        while ((key = GetRawInput(NULL)) == 0 && GetElapsedTimeMs() - start < timeoutMs) {
            Sleep(10);
            if (g_bQuitting) {
                break;
            }
        }
    }
    FlushInput();
    return key;
}

void AddClickRegionSized(int id, int x, int y, int width, int height)
{
    AddClickRegion(id, x, y, x + width, y + height);
}

bool HasClickRegion(int id)
{
    for (int i = 0; i < kRegionN; i++) {
        if (kRegionId[i] == id) {
            return true;
        }
    }
    return false;
}

void RemoveClickRegion(int id)
{
    for (int i = 0; i < kRegionN; i++) {
        if (kRegionId[i] == id) {
            if (i < kRegionN - 1) {
                memmove(&kRegionId[i], &kRegionId[i + 1], (kRegionN - i - 1) * sizeof(short));
                memmove(&kRegionX0[i], &kRegionX0[i + 1], (kRegionN - i - 1) * sizeof(short));
                memmove(&kRegionY0[i], &kRegionY0[i + 1], (kRegionN - i - 1) * sizeof(short));
                memmove(&kRegionX1[i], &kRegionX1[i + 1], (kRegionN - i - 1) * sizeof(short));
                memmove(&kRegionY1[i], &kRegionY1[i + 1], (kRegionN - i - 1) * sizeof(short));
            }
            kRegionN--;
            return;
        }
    }
}

int HitTestClickRegions(int x, int y)
{
    for (int i = 0; i < kRegionN; i++) {
        if (x >= kRegionX0[i] && x < kRegionX1[i] && y >= kRegionY0[i] && y < kRegionY1[i]) {
            return kRegionId[i];
        }
    }
    return -1;
}

// ---- The gamepad's key maps

static bool IsInputType(const char* inputType, const char* name)
{
    if (inputType != NULL && name != NULL && _stricmp(inputType, name) == 0) {
        return true;
    }
    return false;
}

// Went down since the previous read.
static bool WasPressed(const gamepadChannel& channel)
{
    return (unsigned int)channel.field_4 > g_gamepadPrevTimeMs;
}

static int FirstPressedChannel(const gamepadState& pad)
{
    for (int i = 0; i < GAMEPAD_CHANNEL_COUNT; i++) {
        if (WasPressed(pad.channels[i])) {
            return INPUT_KEY_GAMEPAD + i;
        }
    }
    return 0;
}

// One trigger held and the other pressed.
static bool TriggerChordPressed(const gamepadState& pad)
{
    return (pad.channels[GPAD_LEFT_TRIGGER].value != 0.0f && WasPressed(pad.channels[GPAD_RIGHT_TRIGGER]))
        || (pad.channels[GPAD_RIGHT_TRIGGER].value != 0.0f && WasPressed(pad.channels[GPAD_LEFT_TRIGGER]));
}

bool GamepadButtonFired(int pad, int channel)
{
    if (pad == 0) {
        pad = g_activeGamepadPort;
    }
    gamepadChannel& state = g_gamepads.pads[pad].channels[channel];
    if (WasPressed(state)) {
        return true;
    }
    if (state.value == 0.0f || (unsigned int)state.field_C >= g_gamepadTimeMs) {
        return false;
    }
    state.field_C += g_gamepadRepeatIntervalMs;
    return state.field_C != 0;
}

static int GetShellGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    if (WasPressed(pad.channels[GPAD_A])) {
        return '\r';
    }
    if (WasPressed(pad.channels[GPAD_B])) {
        return '\x1b';
    }
    if (WasPressed(pad.channels[GPAD_START])) {
        return '\r';
    }
    if (GamepadButtonFired(0, GPAD_DPAD_UP)) {
        return INPUT_KEY_VIRTUAL + VK_UP;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_DOWN)) {
        return INPUT_KEY_VIRTUAL + VK_DOWN;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_LEFT)) {
        return INPUT_KEY_VIRTUAL + VK_LEFT;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_RIGHT)) {
        return INPUT_KEY_VIRTUAL + VK_RIGHT;
    }
    if (GamepadButtonFired(0, GPAD_LEFT_Y)) {
        return pad.channels[GPAD_LEFT_Y].value > 0.0f ? INPUT_KEY_VIRTUAL + VK_UP : INPUT_KEY_VIRTUAL + VK_DOWN;
    }
    if (GamepadButtonFired(0, GPAD_LEFT_X)) {
        return pad.channels[GPAD_LEFT_X].value > 0.0f ? INPUT_KEY_VIRTUAL + VK_RIGHT : INPUT_KEY_VIRTUAL + VK_LEFT;
    }
    return FirstPressedChannel(pad);
}

static int GetMenuGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    if (WasPressed(pad.channels[GPAD_A])) {
        return '\r';
    }
    if (WasPressed(pad.channels[GPAD_B])) {
        return '\x1b';
    }
    if (WasPressed(pad.channels[GPAD_START])) {
        return 'P';
    }
    if (GamepadButtonFired(0, GPAD_LEFT_TRIGGER)) {
        return INPUT_KEY_VIRTUAL + VK_END;
    }
    if (GamepadButtonFired(0, GPAD_RIGHT_TRIGGER)) {
        return INPUT_KEY_VIRTUAL + VK_NEXT;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_UP)) {
        return INPUT_KEY_VIRTUAL + VK_UP;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_DOWN)) {
        return INPUT_KEY_VIRTUAL + VK_DOWN;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_LEFT)) {
        return INPUT_KEY_VIRTUAL + VK_LEFT;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_RIGHT)) {
        return INPUT_KEY_VIRTUAL + VK_RIGHT;
    }
    if (GamepadButtonFired(0, GPAD_RIGHT_Y)) {
        if (pad.channels[GPAD_RIGHT_Y].value > 0.5) {
            return INPUT_KEY_VIRTUAL + VK_HOME;
        }
        if (pad.channels[GPAD_RIGHT_Y].value < -0.5) {
            return INPUT_KEY_VIRTUAL + VK_PRIOR;
        }
    }
    if (GamepadButtonFired(0, GPAD_LEFT_Y)) {
        if (pad.channels[GPAD_LEFT_Y].value > 0.5) {
            return INPUT_KEY_VIRTUAL + VK_UP;
        }
        if (pad.channels[GPAD_LEFT_Y].value < -0.5) {
            return INPUT_KEY_VIRTUAL + VK_DOWN;
        }
    }
    if (GamepadButtonFired(0, GPAD_LEFT_X)) {
        if (pad.channels[GPAD_LEFT_X].value > 0.5) {
            return INPUT_KEY_VIRTUAL + VK_RIGHT;
        }
        if (pad.channels[GPAD_LEFT_X].value < -0.5) {
            return INPUT_KEY_VIRTUAL + VK_LEFT;
        }
    }
    return FirstPressedChannel(pad);
}

static int GetMapGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    if (WasPressed(pad.channels[GPAD_A]) || WasPressed(pad.channels[GPAD_B])) {
        return '\x1b';
    }
    if (WasPressed(pad.channels[GPAD_START])) {
        return 'P';
    }
    if (GamepadButtonFired(0, GPAD_LEFT_TRIGGER)) {
        return INPUT_KEY_VIRTUAL + VK_END;
    }
    if (GamepadButtonFired(0, GPAD_RIGHT_TRIGGER)) {
        return INPUT_KEY_VIRTUAL + VK_NEXT;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_UP)) {
        return INPUT_KEY_VIRTUAL + VK_UP;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_DOWN)) {
        return INPUT_KEY_VIRTUAL + VK_DOWN;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_LEFT)) {
        return INPUT_KEY_VIRTUAL + VK_LEFT;
    }
    if (GamepadButtonFired(0, GPAD_DPAD_RIGHT)) {
        return INPUT_KEY_VIRTUAL + VK_RIGHT;
    }
    if (GamepadButtonFired(0, GPAD_LEFT_Y)) {
        return pad.channels[GPAD_LEFT_Y].value > 0.0f ? INPUT_KEY_VIRTUAL + VK_UP : INPUT_KEY_VIRTUAL + VK_DOWN;
    }
    if (GamepadButtonFired(0, GPAD_LEFT_X)) {
        return pad.channels[GPAD_LEFT_X].value > 0.0f ? INPUT_KEY_VIRTUAL + VK_RIGHT : INPUT_KEY_VIRTUAL + VK_LEFT;
    }
    return FirstPressedChannel(pad);
}

static int GetDanceGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    if (WasPressed(pad.channels[GPAD_A])) {
        return INPUT_KEY_VIRTUAL + VK_DOWN;
    }
    if (WasPressed(pad.channels[GPAD_B])) {
        return INPUT_KEY_VIRTUAL + VK_RIGHT;
    }
    if (WasPressed(pad.channels[GPAD_X])) {
        return INPUT_KEY_VIRTUAL + VK_LEFT;
    }
    if (WasPressed(pad.channels[GPAD_Y])) {
        return INPUT_KEY_VIRTUAL + VK_UP;
    }
    if (WasPressed(pad.channels[GPAD_START])) {
        return 'P';
    }
    if (WasPressed(pad.channels[GPAD_DPAD_UP])) {
        return INPUT_KEY_VIRTUAL + VK_UP;
    }
    if (WasPressed(pad.channels[GPAD_DPAD_DOWN])) {
        return INPUT_KEY_VIRTUAL + VK_DOWN;
    }
    if (WasPressed(pad.channels[GPAD_DPAD_LEFT])) {
        return INPUT_KEY_VIRTUAL + VK_LEFT;
    }
    if (WasPressed(pad.channels[GPAD_DPAD_RIGHT])) {
        return INPUT_KEY_VIRTUAL + VK_RIGHT;
    }
    if (WasPressed(pad.channels[GPAD_LEFT_TRIGGER])) {
        return INPUT_KEY_VIRTUAL + VK_END;
    }
    if (WasPressed(pad.channels[GPAD_RIGHT_TRIGGER])) {
        return INPUT_KEY_VIRTUAL + VK_NEXT;
    }
    return FirstPressedChannel(pad);
}

// Also moves the cursor with the right stick and zooms with the triggers.
static int GetSailGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    kCursorX += (int)(pad.channels[GPAD_RIGHT_X].value * 7.0f);
    kCursorY += (int)(pad.channels[GPAD_RIGHT_Y].value * -7.0f);
    if (kCursorX < 0) {
        kCursorX = 0;
    }
    if (kCursorY < 0) {
        kCursorY = 0;
    }
    if (kCursorX > g_windowWidth3) {
        kCursorX = g_windowWidth3;
    }
    if (kCursorY > g_windowHeight3) {
        kCursorY = g_windowHeight3;
    }
    if (pad.channels[GPAD_LEFT_TRIGGER].value != 0.0f && --g_unkZoomLevel < -18) {
        g_unkZoomLevel = -18;
    }
    if (pad.channels[GPAD_RIGHT_TRIGGER].value != 0.0f && ++g_unkZoomLevel > 10) {
        g_unkZoomLevel = 10;
    }
    if (WasPressed(pad.channels[GPAD_START])) {
        return 'P';
    }
    bool trigger = pad.channels[GPAD_LEFT_TRIGGER].value != 0.0f || pad.channels[GPAD_RIGHT_TRIGGER].value != 0.0f;
    if (WasPressed(pad.channels[GPAD_A])) {
        return trigger ? 'v' : ' ';
    }
    if (WasPressed(pad.channels[GPAD_B])) {
        return trigger ? INPUT_KEY_VIRTUAL + VK_F6 : 'p';
    }
    if (WasPressed(pad.channels[GPAD_X])) {
        return trigger ? 'x' : 'a';
    }
    if (g_gameFlags & GF_InLandingParty) {
        if (WasPressed(pad.channels[GPAD_Y])) {
            return 'r';
        }
    } else if (WasPressed(pad.channels[GPAD_Y])) {
        return '\t';
    }
    if (WasPressed(pad.channels[GPAD_BLACK])) {
        return INPUT_KEY_VIRTUAL + VK_F6;
    }
    if (WasPressed(pad.channels[GPAD_WHITE])) {
        return INPUT_KEY_VIRTUAL + VK_F3;
    }
    if (WasPressed(pad.channels[GPAD_DPAD_UP])) {
        return INPUT_KEY_VIRTUAL + VK_UP;
    }
    if (WasPressed(pad.channels[GPAD_DPAD_DOWN])) {
        return INPUT_KEY_VIRTUAL + VK_DOWN;
    }
    if (WasPressed(pad.channels[GPAD_RIGHT_THUMB])) {
        return 's';
    }
    if (TriggerChordPressed(pad)) {
        return 'w';
    }
    return FirstPressedChannel(pad);
}

static int GetBattleGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    if (WasPressed(pad.channels[GPAD_START])) {
        return 'P';
    }
    if (WasPressed(pad.channels[GPAD_A])) {
        return ' ';
    }
    if (WasPressed(pad.channels[GPAD_B])) {
        return 'Q';
    }
    if (WasPressed(pad.channels[GPAD_X])) {
        return 'q';
    }
    if (WasPressed(pad.channels[GPAD_Y])) {
        return '/';
    }
    if (WasPressed(pad.channels[GPAD_BLACK])) {
        return 'v';
    }
    if (WasPressed(pad.channels[GPAD_WHITE])) {
        return 'x';
    }
    if (TriggerChordPressed(pad)) {
        return 'w';
    }
    return FirstPressedChannel(pad);
}

// A with the left stick pushed: the numeric keypad's direction keys, by the stick's octant.
static int GetFightGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    if (WasPressed(pad.channels[GPAD_START])) {
        return 'P';
    }
    if (WasPressed(pad.channels[GPAD_A])
        && (fabs(pad.channels[GPAD_LEFT_X].value) > 0.5f || fabs(pad.channels[GPAD_LEFT_Y].value) > 0.5f)) {
        float x = pad.channels[GPAD_LEFT_X].value;
        float y = pad.channels[GPAD_LEFT_Y].value;
        if (x > 0.35f) {
            if (y > 0.35f) {
                return INPUT_KEY_VIRTUAL + VK_PRIOR;
            }
            if (y < -0.35f) {
                return INPUT_KEY_VIRTUAL + VK_NEXT;
            }
            return INPUT_KEY_VIRTUAL + VK_RIGHT;
        }
        if (x < -0.35f) {
            if (y > 0.35f) {
                return INPUT_KEY_VIRTUAL + VK_HOME;
            }
            if (y < -0.35f) {
                return INPUT_KEY_VIRTUAL + VK_END;
            }
            return INPUT_KEY_VIRTUAL + VK_LEFT;
        }
        if (y > 0.35f) {
            return INPUT_KEY_VIRTUAL + VK_UP;
        }
        if (y < -0.35f) {
            return INPUT_KEY_VIRTUAL + VK_DOWN;
        }
        return INPUT_KEY_VIRTUAL + VK_UP;
    }
    if (WasPressed(pad.channels[GPAD_X])) {
        return 'f';
    }
    if (WasPressed(pad.channels[GPAD_Y])) {
        return ' ';
    }
    if (TriggerChordPressed(pad)) {
        return 'w';
    }
    return FirstPressedChannel(pad);
}

// A, B and X are the numeric keypad's three columns; up or down (the d-pad or the left stick) picks the row.
static int GetDuelGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    if (WasPressed(pad.channels[GPAD_START])) {
        return 'P';
    }
    bool up = pad.channels[GPAD_DPAD_UP].value != 0.0f || pad.channels[GPAD_LEFT_Y].value > 0.0f;
    bool down = pad.channels[GPAD_DPAD_DOWN].value != 0.0f || pad.channels[GPAD_LEFT_Y].value < 0.0f;
    if (WasPressed(pad.channels[GPAD_A])) {
        if (up) {
            return INPUT_KEY_VIRTUAL + VK_HOME;
        }
        return down ? INPUT_KEY_VIRTUAL + VK_END : INPUT_KEY_VIRTUAL + VK_LEFT;
    }
    if (WasPressed(pad.channels[GPAD_B])) {
        if (up) {
            return INPUT_KEY_VIRTUAL + VK_UP;
        }
        return down ? INPUT_KEY_VIRTUAL + VK_DOWN : INPUT_KEY_VIRTUAL + VK_CLEAR;
    }
    if (WasPressed(pad.channels[GPAD_X])) {
        if (up) {
            return INPUT_KEY_VIRTUAL + VK_PRIOR;
        }
        return down ? INPUT_KEY_VIRTUAL + VK_NEXT : INPUT_KEY_VIRTUAL + VK_RIGHT;
    }
    if (TriggerChordPressed(pad)) {
        return INPUT_KEY_VIRTUAL + VK_RIGHT;
    }
    return FirstPressedChannel(pad);
}

static int GetSneakGamepadKey()
{
    const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
    if (WasPressed(pad.channels[GPAD_A])) {
        return ' ';
    }
    if (WasPressed(pad.channels[GPAD_BLACK])) {
        return 'F';
    }
    if (WasPressed(pad.channels[GPAD_WHITE])) {
        return 'z';
    }
    if (WasPressed(pad.channels[GPAD_START])) {
        return 'P';
    }
    if (TriggerChordPressed(pad)) {
        return 'w';
    }
    return FirstPressedChannel(pad);
}

static int GetGamepadKey(const char* inputType)
{
    // A second read in the same tick polls the pads again.
    int port = g_activeGamepadPort;
    if (s_gamepadReadTick[port] == g_inputLogTimerCounter) {
        UpdateGamepads(false);
        g_activeGamepadPort = port;
    }
    s_gamepadReadTick[port] = g_inputLogTimerCounter;
    if (inputType != NULL) {
        if (_stricmp(inputType, "Shell") == 0) {
            return GetShellGamepadKey();
        }
        if (_stricmp(inputType, "Menu") == 0) {
            return GetMenuGamepadKey();
        }
        if (_stricmp(inputType, "Map") == 0) {
            return GetMapGamepadKey();
        }
        if (_stricmp(inputType, "Duel") == 0) {
            return GetDuelGamepadKey();
        }
    }
    if (IsInputType(inputType, "Sail")) {
        return GetSailGamepadKey();
    }
    if (IsInputType(inputType, "Sneak")) {
        return GetSneakGamepadKey();
    }
    if (IsInputType(inputType, "Dance")) {
        return GetDanceGamepadKey();
    }
    if (IsInputType(inputType, "Fight")) {
        return GetFightGamepadKey();
    }
    if (IsInputType(inputType, "Battle")) {
        return GetBattleGamepadKey();
    }
    return FirstPressedChannel(g_gamepads.pads[g_activeGamepadPort]);
}

// ---- Axes

bool IsInputActive(int key, const char* inputType)
{
    return GetInputAxis(key, inputType) != 0.0f;
}

// The virtual key the user bound to key for inputType.
static int GetBoundKey(int key, const char* inputType)
{
    if (inputType != NULL && g_inputMap2 != NULL) {
        char name[256];
        sprintf(name, "%s_%03X", inputType, key);
        g_inputMap2->GetAt(name, key);
    }
    if (key < INPUT_KEY_VIRTUAL) {
        key = VkKeyScanA((CHAR)key);
    }
    return key & 0xff;
}

float GetInputAxis(int key, const char* inputType)
{
    if (key == INPUT_AXIS_X) {
        if (GetAsyncKeyState(GetBoundKey(INPUT_KEY_VIRTUAL + VK_RIGHT, inputType)) < 0) {
            return 1.0f;
        }
        if (GetAsyncKeyState(GetBoundKey(INPUT_KEY_VIRTUAL + VK_LEFT, inputType)) < 0) {
            return -1.0f;
        }
        if (s_mouseButtons != 0) {
            int region = HitTestClickRegions(g_clickX, g_clickY);
            if (region == KEYPAD_REGION_LEFT) {
                return -1.0f;
            }
            if (region == KEYPAD_REGION_RIGHT) {
                return 1.0f;
            }
        }
        return g_gamepads.pads[g_activeGamepadPort].channels[GPAD_LEFT_X].value;
    }
    if (key == INPUT_AXIS_Y) {
        if (GetAsyncKeyState(GetBoundKey(INPUT_KEY_VIRTUAL + VK_UP, inputType)) < 0) {
            return 1.0f;
        }
        if (GetAsyncKeyState(GetBoundKey(INPUT_KEY_VIRTUAL + VK_DOWN, inputType)) < 0) {
            return -1.0f;
        }
        if (s_mouseButtons != 0) {
            int region = HitTestClickRegions(g_clickX, g_clickY);
            if (region == KEYPAD_REGION_DOWN) {
                return -1.0f;
            }
            if (region == KEYPAD_REGION_UP) {
                return 1.0f;
            }
        }
        return g_gamepads.pads[g_activeGamepadPort].channels[GPAD_LEFT_Y].value;
    }
    if (key == INPUT_KEY_VIRTUAL + VK_UP) {
        float value = GetInputAxis(INPUT_AXIS_Y, inputType);
        return value > 0.0f ? value : 0.0f;
    }
    if (key == INPUT_KEY_VIRTUAL + VK_RIGHT) {
        float value = GetInputAxis(INPUT_AXIS_X, inputType);
        return value > 0.0f ? value : 0.0f;
    }
    if (key == INPUT_KEY_VIRTUAL + VK_DOWN) {
        float value = GetInputAxis(INPUT_AXIS_Y, inputType);
        return value < 0.0f ? -value : 0.0f;
    }
    if (key == INPUT_KEY_VIRTUAL + VK_LEFT) {
        float value = GetInputAxis(INPUT_AXIS_X, inputType);
        return value < 0.0f ? -value : 0.0f;
    }
    if (key == INPUT_KEY_VIRTUAL + VK_SHIFT) {
        const gamepadState& pad = g_gamepads.pads[g_activeGamepadPort];
        if (GetAsyncKeyState(VK_SHIFT) < 0 || pad.channels[GPAD_LEFT_TRIGGER].value != 0.0f
            || pad.channels[GPAD_RIGHT_TRIGGER].value != 0.0f) {
            return 1.0f;
        }
        return 0.0f;
    }
    if (key < INPUT_KEY_GAMEPAD) {
        return 0.0f;
    }
    if (key < INPUT_KEY_VIRTUAL) {
        return g_gamepads.pads[g_activeGamepadPort].channels[key - INPUT_KEY_GAMEPAD].value;
    }
    if (key > INPUT_KEY_VIRTUAL + 0xff) {
        return 0.0f;
    }
    if (GetAsyncKeyState(key - INPUT_KEY_VIRTUAL) < 0) {
        return 1.0f;
    }
    return 0.0f;
}

// ---- The input read

static void ShowKeyHistory(int key)
{
    if (!OutputMenuRemarksF(RL_Detail, NULL)) {
        return;
    }
    if (key != 0) {
        s_keyHistory[s_keyHistoryEnd] = (unsigned char)key;
        if (++s_keyHistoryEnd >= KEY_HISTORY_LENGTH) {
            s_keyHistoryEnd = 0;
        }
        s_keyHistory[s_keyHistoryEnd] = 0;
    }
    char line[99] = "";
    for (int i = 0; i < KEY_HISTORY_LENGTH; i++) {
        char hex[4] = "   ";
        if (s_keyHistory[i] > 15) {
            _itoa(s_keyHistory[i], hex, 16);
            hex[2] = ' ';
        }
        strcat(line + i * 3, hex);
    }
    g_unkHudModelVariant = DEBUG_TEXT_SIZE;
    DrawHudText(NULL, line, 20, 20, DEBUG_TEXT_SIZE, -1, HUD_ALIGN_LEFT, -1, 0);
    g_unkHudModelVariant = 0;
}

// The arrow keys (Shift + up or down: up), the left mouse button (turns) and the right one (forward and back) move
// the free camera.
static void UpdateFreeCamera()
{
    if (GetAsyncKeyState(VK_LBUTTON) != 0) {
        g_freeCameraAngles[0] += (int)((kCursorX - s_freeCameraLastX) / 2 * ANGLE_UNITS_PER_DEGREE);
        g_freeCameraAngles[1] += (int)((kCursorY - s_freeCameraLastY) / 2 * ANGLE_UNITS_PER_DEGREE);
    }
    if (GetAsyncKeyState(VK_RBUTTON) != 0) {
        NiPoint3 forward;
        g_pCamera->GetRotate().GetCol(0, forward);
        float dy = (float)(kCursorY - s_freeCameraLastY);
        g_freeCameraPosition -= forward * dy * 2.0f;
    }
    if (GetAsyncKeyState(VK_UP) != 0) {
        if (GetAsyncKeyState(VK_SHIFT) != 0) {
            g_freeCameraPosition.z += FREE_CAMERA_STEP;
        } else {
            NiPoint3 forward;
            g_pCamera->GetRotate().GetCol(0, forward);
            g_freeCameraPosition += forward * FREE_CAMERA_STEP * 2.0f;
        }
    } else if (GetAsyncKeyState(VK_DOWN) != 0) {
        if (GetAsyncKeyState(VK_SHIFT) != 0) {
            g_freeCameraPosition.z += FREE_CAMERA_STEP;
        } else {
            NiPoint3 forward;
            g_pCamera->GetRotate().GetCol(0, forward);
            g_freeCameraPosition -= forward * FREE_CAMERA_STEP * 2.0f;
        }
    } else if (GetAsyncKeyState(VK_LEFT) != 0) {
        NiPoint3 right;
        g_pCamera->GetRotate().GetCol(2, right);
        g_freeCameraPosition -= right * FREE_CAMERA_STEP * 2.0f;
    } else if (GetAsyncKeyState(VK_RIGHT) != 0) {
        NiPoint3 right;
        g_pCamera->GetRotate().GetCol(2, right);
        g_freeCameraPosition += right * FREE_CAMERA_STEP * 2.0f;
    }
    s_freeCameraLastX = kCursorX;
    s_freeCameraLastY = kCursorY;
}

int GetRawInput(const char* inputType)
{
    int messages = 1;
    int reads = 0;
    for (;;) {
        if (g_bQuitting) {
            return 0;
        }
        MSG msg;
        for (;;) {
            if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) {
                    PostQuitMessage(msg.wParam);
                    return 0;
                }
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
                messages++;
            }
            if (!g_bAppSuspended) {
                break;
            }
            if (!g_bQuitting) {
                WaitMessage();
            }
            if (!g_bAppSuspended || g_bQuitting) {
                break;
            }
        }
        g_clickX = s_mouseDownX;
        g_clickY = s_mouseDownY;
        MOUSE_MODE = s_mouseClick;
        g_mouseButtons = s_mouseButtons;
        g_clickShift = s_mouseShift;
        g_clickCtrl = s_mouseCtrl;
        s_mouseClick = 0;
        int gamepadKey = GetGamepadKey(inputType);
        int typed = g_lastCharTyped;
        int pressed = g_lastVKeyPressed;
        g_lastCharTyped = 0;
        g_lastVKeyPressed = 0;
        int region = 0;
        if (MOUSE_MODE & 3) {
            region = HitTestClickRegions(g_clickX, g_clickY) + 1;
        }
        UpdateFreeCamera();
        ShowKeyHistory(gamepadKey);
        if (g_bEnableDebugKeys) {
            if (typed == DEBUG_KEY_LIST_TEXTURES) {
                if (g_pBackgroundStream != NULL) {
                    g_pBackgroundStream->GetTexturePalette();
                    FUN_004ffbc0(true, NULL, NULL);
                }
            } else if (typed == DEBUG_KEY_TEXTURE_STATS) {
                g_bShowTextureStats = !g_bShowTextureStats;
            } else if (typed == DEBUG_KEY_MEMORY_STATS) {
                g_bShowMemoryStats = !g_bShowMemoryStats;
            } else if (typed == DEBUG_KEY_FPS) {
                g_bShowFPS = !g_bShowFPS;
            } else if (typed == DEBUG_KEY_BUILD_VERSION) {
                g_bShowBuildVersion = !g_bShowBuildVersion;
            } else if (typed == DEBUG_KEY_VOICE_STATS) {
                g_bShow2D3DStreamStats = !g_bShow2D3DStreamStats;
            } else if (typed == DEBUG_KEY_RELOAD_LIGHTING) {
                FUN_004957c0(g_pAdvancedLighting, "Data\\AdvancedLighting.ini", "GLOBAL");
            } else if (typed == DEBUG_KEY_LOAD_PEDIA_TITLES) {
                g_pedia.LoadTitles();
            }
        }
        if (gamepadKey != 0) {
            return gamepadKey;
        }
        if (typed != 0) {
            return typed;
        }
        if (region != 0) {
            return INPUT_KEY_REGION + region - 1;
        }
        if (pressed != 0) {
            return INPUT_KEY_VIRTUAL + pressed;
        }
        if (++reads >= messages) {
            return 0;
        }
    }
}

int GetInput(const char* inputType)
{
    int key = GetRawInput(inputType);
    if (inputType != NULL && g_inputMap1 != NULL) {
        char name[256];
        sprintf(name, "%s_%03X", inputType, key);
        g_inputMap1->GetAt(name, key);
    }
    return key;
}

// ---- KeyMap.ini

static bool IsSpaceOrNul(int c)
{
    if (c == 0) {
        return true;
    }
    if (c >= -128 && c < 256 && isspace(c & 0xff)) {
        return true;
    }
    return false;
}

// A key name: a printable character, "space", "numN" (the numeric keypad with Num Lock off) or "keyN" (GetRawInput's
// code N). 0 for anything else.
static int ParseKeyName(const char* name)
{
    if (name == NULL || name[0] == '\0') {
        return 0;
    }
    int c = name[0];
    if (c >= -128 && c < 256 && isprint(c & 0xff) && IsSpaceOrNul(name[1])) {
        return name[0];
    }
    if (_strnicmp(name, "space", 5) == 0 && IsSpaceOrNul(name[5])) {
        return ' ';
    }
    if (_strnicmp(name, "num", 3) == 0 && isdigit2(name[3]) && IsSpaceOrNul(name[4])) {
        return s_numpadKeys[name[3] - '0'];
    }
    if (_strnicmp(name, "key", 3) == 0 && isdigit2(name[3])) {
        return atoi(name + 3);
    }
    return 0;
}

// Each [group] is an input type; a line <anything>_<key> = <bound key> binds the bound key to the game's key.
// g_inputMap1 takes "<group>_<bound key>" to the game's key, g_inputMap2 "<group>_<game's key>" to the bound key.
static void LoadKeyMapFile(const char* path)
{
    g_inputMap1 = new NiTStringMap<int>(61);
    g_inputMap2 = new NiTStringMap<int>(61);
    IniFile ini;
    if (IniFile_Load(&ini, path)) {
        int groupCount = ini.groups.GetSize();
        for (int i = 0; i < groupCount; i++) {
            char group[512];
            if (i >= 0 && i < (int)ini.groups.GetSize()) {
                strcpy(group, ini.groups.GetAt(i)->name.m_chars);
            }
            NiTArray<IniKey*>* keys = IniFile_SetGroup(&ini, group) ? &ini.current->keys : NULL;
            for (unsigned int k = 0; k < keys->GetSize(); k++) {
                IniKey* key = keys->GetAt(k);
                const char* bound = key->value.m_chars;
                const char* separator = strrchr(key->name.m_chars, '_');
                if (separator != NULL) {
                    int gameKey = ParseKeyName(separator + 1);
                    int boundKey = ParseKeyName(bound);
                    if (gameKey != 0 && boundKey != 0) {
                        char name[64];
                        sprintf(name, "%s_%03X", group, boundKey);
                        g_inputMap1->SetAt(name, gameKey);
                        sprintf(name, "%s_%03X", group, gameKey);
                        g_inputMap2->SetAt(name, boundKey);
                    }
                }
            }
        }
    }
}

void LoadKeyMaps()
{
    String path;
    path = GetUserGameDirectory() + "KeyMap.ini";
    if (!DoesPathExist(path.m_chars)) {
        FileStream file;
        String defaultPath;
        defaultPath = "KeyMap" + GetLanguageFileSuffix(&g_struct1) + ".ini";
        unsigned long* data = ReadAssetFile(defaultPath.m_chars, (eFileFlags)0);
#ifdef PIRATES_BUGFIX
        // The language's KeyMap file can be missing; the original writes through the NULL it gets back.
        if (data != NULL && file.Open(path.m_chars, FM_Write, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE) == FR_Ok) {
#else
        if (file.Open(path.m_chars, FM_Write, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE) == FR_Ok) {
#endif
            file.Write(data + 1, data[0]);
            file.Close();
        }
        if (data != NULL) {
            delete[] data;
        }
    }
    LoadKeyMapFile(path.m_chars);
}

// ---- Debug text

void DrawDebugTextF(int x, int y, const char* format, ...)
{
    char text[256];
    va_list args;
    va_start(args, format);
    _vsnprintf(text, 250, format, args);
    DrawHudText(NULL, text, x, y, DEBUG_TEXT_SIZE, -1, HUD_ALIGN_LEFT, -1, 0);
}

// The heap figures the memory line shows; nothing fills them in this build, so they read 0.
struct DebugMemoryStats {
    unsigned int freeBlocks;
    unsigned int normalBlocks;
    unsigned int crtBlocks;
    unsigned int unk0C;
    unsigned int unk10;
    unsigned int freeBytes;
    unsigned int normalBytes;
    unsigned int crtBytes;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int maxBytes;
    unsigned int allBytes;
};

// Frame rate over the last FPS_FRAMES frames of the input log's time stamps.
const unsigned int FPS_FRAMES = 10;
const int TIME_STAMP_COUNT = 64;

void DrawDebugStats()
{
    if (g_bShowBuildVersion) {
        DrawDebugTextF(180, 30, g_buildVersion);
    }
    if (g_bShowFPS) {
        double fps;
        unsigned int frames = FPS_FRAMES;
        if ((unsigned int)g_gameFrameCount < 2) {
            fps = 1.0f;
        } else {
            if ((unsigned int)g_gameFrameCount <= FPS_FRAMES) {
                frames = g_gameFrameCount - 1;
            }
            int last = g_inputLogTimeStampIndex - 1;
            if (last < 0) {
                last += TIME_STAMP_COUNT;
            }
            int first = last - frames;
            if (first < 0) {
                first += TIME_STAMP_COUNT;
            }
            fps = frames / (g_inputLogTimeStamps[last] - g_inputLogTimeStamps[first]);
        }
        DrawDebugTextF(200, 450, "Fps %5.1f", fps);
    }
    if (g_bShowTextureStats) {
        unsigned int count;
        unsigned int bytes;
        if (g_pBackgroundStream != NULL) {
            g_pBackgroundStream->GetTexturePalette();
            FUN_004ffbc0(false, &count, &bytes);
        }
        DrawDebugTextF(350, 450, "Tex used = %d : %5.1f Mb", count, (float)bytes / (1024.0f * 1024.0f));
    }
    if (g_bShow2D3DStreamStats) {
        AudioVoiceStats stats;
        GetAudioSystem().GetVoiceStats(&stats);
        DrawDebugTextF(100, 450, "2D = %d    3D = %d    Streams = %d", stats.m_count2D, stats.m_count3D,
                       stats.m_streams);
    }
    if (g_bShowMemoryStats) {
        DebugMemoryStats stats = {0};
        if (g_bShowFPS) {
            DrawDebugTextF(300, 450, "Mem %dMb", stats.normalBytes >> 20);
            return;
        }
        DrawDebugTextF(0, 100, "free:   %dKb / %d", stats.freeBytes >> 10, stats.freeBlocks);
        DrawDebugTextF(0, 120, "normal: %dMb / %d", stats.normalBytes >> 20, stats.normalBlocks);
        DrawDebugTextF(0, 140, "crt:    %dKb / %d", stats.crtBytes >> 10, stats.crtBlocks);
        DrawDebugTextF(0, 160, "max:    %dMb", stats.maxBytes >> 20);
        DrawDebugTextF(0, 180, "all:    %dMb", stats.allBytes >> 20);
    }
}

void PlayMenuSound(int sound)
{
    switch (sound) {
    case 0:
    case 1:
        UnkPlaySound1(0, -1, -1, 0x2c, -1, -1, -1.0f);
        break;
    case 2:
    case 12:
        UnkPlaySound1(0, -1, -1, 0x2d, -1, -1, -1.0f);
        break;
    case 3:
        UnkPlaySound1(0, -1, -1, 0x2e, -1, -1, -1.0f);
        break;
    case 4:
        FUN_004889c0(&g_menuSelectSound, 0x35, -1, -1, -1, -1.0f, -1);
        break;
    case 5:
        FUN_004889c0(&g_menuHighlightSound, 0x36, -1, -1, -1, -1.0f, -1);
        break;
    case 6:
        UnkPlaySound1(0, -1, -1, 0x31, -1, -1, -1.0f);
        break;
    case 7:
        UnkPlaySound1(0, -1, -1, 0x2f, -1, -1, -1.0f);
        break;
    case 8:
        FUN_004889c0(&g_menuHighlightSound, 0x30, -1, -1, -1, -1.0f, -1);
        break;
    case 9:
        UnkPlaySound1(0, -1, -1, 0x32, -1, -1, -1.0f);
        break;
    case 10:
        UnkPlaySound1(0, -1, -1, 0x34, -1, -1, -1.0f);
        break;
    case 11:
        UnkPlaySound1(0, -1, -1, 0x33, -1, -1, -1.0f);
        break;
    case 13:
        UnkPlaySound1(0, -1, -1, 0x37, -1, -1, -1.0f);
        break;
    case 14:
        FUN_004889c0(&g_menuUnkSound, 0x38, -1, -1, -1, -1.0f, -1);
        break;
    }
}
