#include "platform/Gamepad.h"

#include <math.h>
#include <mmsystem.h>
#include <stdarg.h>
#include <string.h>

#include "core/Remarks.h"
#include "game/GameGlobals.h"
#include "platform/MovieAndGamepad.h"

enum {
    GAMEPAD_PORT_COUNT = 4,
    GAMEPAD_PORTS_PRESENT = 1,  // the joystick stands in for the pad in port 0
    GAMEPAD_PLAYER_COUNT = 2,
    GAMEPAD_CHANNEL_BUTTONS = 0,
    GAMEPAD_CHANNEL_ANALOG = 8,
    GAMEPAD_CHANNEL_THUMBS = 16,
    GAMEPAD_DIGITAL_BUTTON_COUNT = 8,
    GAMEPAD_ANALOG_BUTTON_COUNT = 8,
    GAMEPAD_THUMB_AXIS_COUNT = 4,
};

enum eGamepadButton {
    GPB_DPadUp = 0x01,
    GPB_DPadDown = 0x02,
    GPB_DPadLeft = 0x04,
    GPB_DPadRight = 0x08,
    GPB_Start = 0x10,
    GPB_Back = 0x20,
    GPB_LeftThumb = 0x40,
    GPB_RightThumb = 0x80,
};

enum eGamepadAnalogButton {
    GPA_A = 0,
    GPA_B = 1,
    GPA_X = 2,
    GPA_Y = 3,
    GPA_Black = 4,
    GPA_White = 5,
    GPA_LeftTrigger = 6,
    GPA_RightTrigger = 7,
};

enum eGamepadThumbAxis {
    GPT_LeftX = 0,
    GPT_LeftY = 1,
    GPT_RightX = 2,
    GPT_RightY = 3,
};

// The Xbox gamepad's input and rumble records; the PC build fills them from the WinMM joystick.
struct Gamepad {
    WORD buttons;
    BYTE analogButtons[GAMEPAD_ANALOG_BUTTON_COUNT];
    SHORT thumbs[GAMEPAD_THUMB_AXIS_COUNT];
};

struct GamepadState {
    DWORD packetNumber;
    Gamepad gamepad;
};

struct GamepadFeedbackHeader {
    DWORD status;
    HANDLE event;
    BYTE reserved[58];
};

struct GamepadRumble {
    WORD leftMotorSpeed;
    WORD rightMotorSpeed;
};

struct GamepadFeedback {
    GamepadFeedbackHeader header;
    GamepadRumble rumble;
};

struct GamepadPort {
    HANDLE device;
    GamepadState state;
    GamepadFeedback feedback;
};

char g_bGamepadReconnectActive;

static const char* s_gamepadRemarksGroup = "GamePad";
static float s_gamepadThumbDeadZone = 0.375f;
static MMRESULT s_gamepadJoystickStatus = JOYERR_UNPLUGGED;
static GamepadPort s_gamepadPorts[GAMEPAD_PORT_COUNT];
static int s_openGamepadCount;
static DWORD s_connectedGamepadPorts;
static bool s_gamepadConnected[GAMEPAD_PORT_COUNT];
static bool s_bGamepadReconnectScreenEnabled;

static bool OutputGamepadRemarksF(int level, const char* format, ...) {
    if (!g_bOutputRemarks || (level != 0 && g_remarkLevels == 0)) {
        return false;
    }
    va_list args;
    va_start(args, format);
    return OutputRemarksVF(s_gamepadRemarksGroup, level, format, args);
}

static HANDLE OpenGamepadDevice() {
    ++s_openGamepadCount;
    return (HANDLE)1;
}

static void CloseGamepadDevice() {
    --s_openGamepadCount;
}

// The PC has no notification of pads being plugged in or pulled out.
static void GetGamepadChanges(DWORD* insertions, DWORD* removals) {
    *insertions = 0;
    *removals = 0;
}

bool OpenGamepads() {
    for (int port = 0; port < GAMEPAD_PORT_COUNT; ++port) {
        GamepadPort& pad = s_gamepadPorts[port];
        memset(&pad, 0, sizeof(pad));
        if ((1 << port) & GAMEPAD_PORTS_PRESENT) {
            pad.device = OpenGamepadDevice();
            OutputGamepadRemarksF(1, "Opening GamePad[%d] (0x%X)", port, pad.device);
        }
    }
    return true;
}

static bool ReadGamepadState(GamepadState* state);
static void ShowGamepadReconnectScreen(DWORD* connectedPorts);

void PollGamepads() {
    DWORD insertions;
    DWORD removals;
    GetGamepadChanges(&insertions, &removals);
    for (int port = 0; port < GAMEPAD_PORT_COUNT; ++port) {
        GamepadPort& pad = s_gamepadPorts[port];
        if (removals & (1 << port)) {
            CloseGamepadDevice();
            pad.device = NULL;
            OutputGamepadRemarksF(1, "Closing GamePad[%d]", port);
            s_connectedGamepadPorts &= ~removals;
            for (int player = 0; player < GAMEPAD_PLAYER_COUNT; ++player) {
                if (g_playerGamepadPorts[player] == port + 1 && s_bGamepadReconnectScreenEnabled) {
                    g_bGamepadReconnectActive = true;
                    ShowGamepadReconnectScreen(&s_connectedGamepadPorts);
                }
            }
        }
        if (insertions & (1 << port)) {
            pad.device = OpenGamepadDevice();
            OutputGamepadRemarksF(1, "Opening GamePad[%d] (0x%X)", port, pad.device);
            s_connectedGamepadPorts |= insertions;
        }
        if (pad.device != NULL) {
            ReadGamepadState(&pad.state);
        }
        s_gamepadConnected[port] = pad.device != NULL;
    }
}

void UpdateGamepadChannels() {
    for (int port = 0; port < GAMEPAD_PORT_COUNT; ++port) {
        const GamepadPort& pad = s_gamepadPorts[port];
        int gamepadIndex = port + 1;
        if (pad.device == NULL) {
            continue;
        }
        const Gamepad& gamepad = pad.state.gamepad;
        for (int i = 0; i < GAMEPAD_DIGITAL_BUTTON_COUNT; ++i) {
            SetGamepadChannelState(gamepadIndex, GAMEPAD_CHANNEL_BUTTONS + i,
                                   (float)((unsigned short)(gamepad.buttons >> i) & 1));
        }
        for (int i = 0; i < GAMEPAD_ANALOG_BUTTON_COUNT; ++i) {
            SetGamepadChannelState(gamepadIndex, GAMEPAD_CHANNEL_ANALOG + i,
                                   gamepad.analogButtons[i] * (1.0f / 255.0f));
        }
        for (int i = 0; i < GAMEPAD_THUMB_AXIS_COUNT; ++i) {
            float value = gamepad.thumbs[i] * (1.0f / 32767.0f);
            if (fabs((double)value) > s_gamepadThumbDeadZone) {
                if (value > 0.0f) {
                    value -= s_gamepadThumbDeadZone;
                } else {
                    value += s_gamepadThumbDeadZone;
                }
                value = value / (1.0f - s_gamepadThumbDeadZone);
            } else {
                value = 0.0f;
            }
            SetGamepadChannelState(gamepadIndex, GAMEPAD_CHANNEL_THUMBS + i, value);
        }
    }
}

// The "Player N, please reconnect the controller" screen. It is reached only when a pad is pulled out, which the PC
// build never reports (GetGamepadChanges).
static void ShowGamepadReconnectScreen(DWORD* connectedPorts) {
    // TODO(u107): not transcribed from f0560: it builds two of u083's HUD sprites (vtable 6fd14c, 0xc0 bytes,
    // inline constructor), which have no declaration in the tree yet.
}

bool SetGamepadRumble(int port, float left, float right) {
    if (left > 1.0f) {
        left = 1.0f;
    }
    if (right > 1.0f) {
        right = 1.0f;
    }
    GamepadPort& pad = s_gamepadPorts[port];
    DWORD result = ERROR_INVALID_HANDLE;
    if (pad.device != NULL) {
        if (left >= 0.0f) {
            pad.feedback.rumble.leftMotorSpeed = (WORD)(left * 65535.0f);
        }
        if (right >= 0.0f) {
            pad.feedback.rumble.rightMotorSpeed = (WORD)(right * 65535.0f);
        }
        result = ERROR_IO_PENDING;
    }
    return result == ERROR_IO_PENDING;
}

static SHORT JoystickAxisToThumb(DWORD position) {
    return position == 0xffff ? 0x7fff : (SHORT)(position - 0x7fff);
}

static bool ReadGamepadState(GamepadState* state) {
    JOYINFOEX info;
    memset(&info, 0, sizeof(info));
    info.dwSize = sizeof(info);
    info.dwFlags = JOY_RETURNALL | JOY_USEDEADZONE;
    if (s_gamepadJoystickStatus != JOYERR_NOERROR || joyGetPosEx(JOYSTICKID1, &info) != JOYERR_NOERROR) {
        return false;
    }
    memset(state, 0, sizeof(*state));
    Gamepad& gamepad = state->gamepad;
    gamepad.thumbs[GPT_LeftX] = JoystickAxisToThumb(info.dwXpos);
    gamepad.thumbs[GPT_LeftY] = -JoystickAxisToThumb(info.dwYpos);
    gamepad.thumbs[GPT_RightX] = JoystickAxisToThumb(info.dwVpos);
    gamepad.thumbs[GPT_RightY] = -JoystickAxisToThumb(info.dwUpos);
    gamepad.analogButtons[GPA_LeftTrigger] = (BYTE)(info.dwZpos >> 8);
    gamepad.analogButtons[GPA_RightTrigger] = (BYTE)(info.dwRpos >> 8);
    if (info.dwButtons & JOY_BUTTON1) {
        gamepad.analogButtons[GPA_A] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON2) {
        gamepad.analogButtons[GPA_B] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON3) {
        gamepad.analogButtons[GPA_X] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON4) {
        gamepad.analogButtons[GPA_Y] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON5) {
        gamepad.analogButtons[GPA_Black] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON6) {
        gamepad.analogButtons[GPA_White] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON7) {
        gamepad.buttons |= GPB_Start;
    }
    if (info.dwButtons & JOY_BUTTON8) {
        gamepad.buttons |= GPB_Back;
    }
    if (info.dwButtons & JOY_BUTTON9) {
        gamepad.buttons |= GPB_LeftThumb;
    }
    if (info.dwButtons & JOY_BUTTON10) {
        gamepad.buttons |= GPB_RightThumb;
    }
    if (info.dwPOV == JOY_POVFORWARD) {
        gamepad.buttons |= GPB_DPadUp;
    } else if (info.dwPOV == JOY_POVFORWARD + 4500) {
        gamepad.buttons |= GPB_DPadUp | GPB_DPadRight;
    } else if (info.dwPOV == JOY_POVRIGHT) {
        gamepad.buttons |= GPB_DPadRight;
    } else if (info.dwPOV == JOY_POVRIGHT + 4500) {
        gamepad.buttons |= GPB_DPadDown | GPB_DPadRight;
    } else if (info.dwPOV == JOY_POVBACKWARD) {
        gamepad.buttons |= GPB_DPadDown;
    } else if (info.dwPOV == JOY_POVBACKWARD + 4500) {
        gamepad.buttons |= GPB_DPadDown | GPB_DPadLeft;
    } else if (info.dwPOV == JOY_POVLEFT) {
        gamepad.buttons |= GPB_DPadLeft;
    } else if (info.dwPOV == JOY_POVLEFT + 4500) {
        gamepad.buttons |= GPB_DPadUp | GPB_DPadLeft;
    }
    return true;
}
