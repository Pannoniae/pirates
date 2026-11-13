#include "platform/Gamepad.h"

#include <math.h>
#include <mmsystem.h>
#include <stdarg.h>
#include <string.h>

#include "core/Remarks.h"
#include "core/TextFormat.h"
#include "game/GameGlobals.h"
#include "input/Input.h"
#include "platform/MovieAndGamepad.h"
#include "render/FShadowManager.h"
#include "render/FrameRender.h"
#include "render/HudDraw.h"
#include "render/SceneModel.h"
#include "render/SceneModelSetup.h"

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
// Registered when the program starts, as the original's static initialiser does (the id is not used).
static const char* s_gamepadRemarksGroupId = RegisterRemarkGroup(s_gamepadRemarksGroup);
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

// The reconnect screen's layout, in interface units: the flag picture and the texts of player 1 (player 2's are
// at s_reconnectPlayer2X); with one player the texts are centred.
static const int s_reconnectCaptureSize = 1024;
static const int s_reconnectFlagWidth = 320;
static const int s_reconnectFlagHeight = 240;
static const int s_reconnectFlagTexels = 128;
static const unsigned int s_reconnectShade = 0x80ffffff;
static const float s_reconnectModelScale = 100.0f;
static const int s_reconnectCentreX = 320;
static const int s_reconnectPlayer1X = 160;
static const int s_reconnectPlayer2X = 480;
static const float s_reconnectFlagOffsetY = 120.0f;
static const int s_reconnectTextY = 200;
static const int s_reconnectStartTextY = 220;
static const int s_reconnectTextSize = 150;
static const unsigned int s_reconnectWarningColour = 0xffff4040;
static const unsigned int s_reconnectTextColour = 0xff000000;
static const DWORD s_reconnectFrameSleepMs = 10;

// The "Player N, please reconnect the controller" screen, over a still of the scene: waits until every player's pad
// is in and Start (or A) has been pressed on it. It is reached only when a pad is pulled out, which the PC build never
// reports (GetGamepadChanges), so it never runs.
static void ShowGamepadReconnectScreen(DWORD* connectedPorts) {
    RenderTexture* capture = new RenderTexture;
    bool player1Connected = (*connectedPorts & (1 << (g_playerGamepadPorts[0] - 1))) != 0;
    bool player2Connected =
        g_playerGamepadPorts[1] != 0 && (*connectedPorts & (1 << (g_playerGamepadPorts[1] - 1))) != 0;
#ifdef PIRATES_BUGFIX
    // The original starts the player whose pad is out as answered and the one whose pad is in as missing.
    bool player1Missing = !player1Connected;
    bool player1Done = false;
    bool player2Missing = !player2Connected;
    bool player2Done = g_playerGamepadPorts[1] == 0;
#else
    bool player1Missing = player1Connected;
    bool player1Done = !player1Connected;
    bool player2Missing = player2Connected;
    bool player2Done = !player2Connected;
#endif
    SceneModel* flag = new SceneModel("flag_pir.dds", 0, g_spInterfaceRoot, 0, 0, s_reconnectFlagWidth,
                                      s_reconnectFlagHeight, 0xffffffff, 0, 0, s_reconnectFlagTexels,
                                      s_reconnectFlagTexels);
#ifdef PIRATES_MODERN
    // Widescreen: the still is a capture of the whole screen, so it covers the whole screen; over the 4:3 interface
    // only it was the wide view squeezed into the box. Vanilla's is 640 x 480 HUD units, the whole screen at 4:3.
    int screenX;
    int screenY;
    int screenWidth;
    int screenHeight;
    GetHudScreenRect(&screenX, &screenY, &screenWidth, &screenHeight);
    SceneModel* still = new SceneModel(NULL, 0, g_spInterfaceRoot, 0, 0, screenWidth, screenHeight, s_reconnectShade,
                                       0, 0, 0, 0);
#else
    SceneModel* still = new SceneModel(NULL, 0, g_spInterfaceRoot, 0, 0, g_interfaceWidth, g_interfaceHeight,
                                       s_reconnectShade, 0, 0, 0, 0);
#endif
    g_spBackdropRoot->Update(0.0f, true);
    g_spBackdropRoot->UpdateEffects();
    g_spBackdropRoot->UpdateProperties();
    capture->Create(DrawScene, s_reconnectCaptureSize, s_reconnectCaptureSize);
    SetQuadTexture(still, NiTexturePtr(capture->GetTexture()));
    for (;;) {
        capture->Render(0.0f);
        if (player1Done && player2Done) {
            break;
        }
        // PollGamepads' device pass, keeping track of the players' pads.
        DWORD insertions;
        DWORD removals;
        GetGamepadChanges(&insertions, &removals);
        for (int port = 0; port < GAMEPAD_PORT_COUNT; ++port) {
            GamepadPort& pad = s_gamepadPorts[port];
            if (removals & (1 << port)) {
                CloseGamepadDevice();
                pad.device = NULL;
                OutputGamepadRemarksF(1, "Closing GamePad[%d]", port);
                *connectedPorts &= ~removals;
                if (g_playerGamepadPorts[0] == port + 1) {
                    player1Missing = true;
                    player1Done = false;
                }
                if (g_playerGamepadPorts[1] == port + 1) {
                    player2Missing = true;
                    player2Done = false;
                }
            }
            if (insertions & (1 << port)) {
                pad.device = OpenGamepadDevice();
                OutputGamepadRemarksF(1, "Opening GamePad[%d] (0x%X)", port, pad.device);
                *connectedPorts |= insertions;
                if (g_playerGamepadPorts[0] == port + 1) {
                    player1Missing = false;
                }
                if (g_playerGamepadPorts[1] == port + 1) {
                    player2Missing = false;
                }
            }
            if (pad.device != NULL) {
                ReadGamepadState(&pad.state);
            }
        }
        int player1X = g_playerGamepadPorts[1] != 0 ? s_reconnectPlayer1X : s_reconnectCentreX;
        if (still != NULL) {
#ifdef PIRATES_MODERN
            DrawHudModel(still, (int)(screenX + still->m_width * 0.5f), (int)(screenY + still->m_height * 0.5f),
                         s_reconnectModelScale, 0.0f);
#else
            DrawHudModel(still, (int)(still->m_width * 0.5f), (int)(still->m_height * 0.5f), s_reconnectModelScale,
                         0.0f);
#endif
        }
        if (!player1Done) {
            if (player1Missing) {
                if (flag != NULL) {
                    DrawHudModel(flag, (int)(flag->m_width * 0.5f + (player1X - s_reconnectPlayer1X)),
                                 (int)(flag->m_height * 0.5f + s_reconnectFlagOffsetY), s_reconnectModelScale, 0.0f);
                }
                g_textFormatter.SetText("Player 1,\nPlease reconnect the\ncontroller to port @NUM.",
                                        g_playerGamepadPorts[0]);
                DrawHudText(NULL, g_strBuffer, player1X, s_reconnectTextY, s_reconnectTextSize,
                            s_reconnectWarningColour, HUD_ALIGN_CENTRED, -1, 0);
            } else {
                g_textFormatter.SetText("Player 1,\nPress Start to continue");
                DrawHudText(NULL, g_strBuffer, player1X, s_reconnectStartTextY, s_reconnectTextSize,
                            s_reconnectTextColour, HUD_ALIGN_CENTRED, -1, 0);
                UpdateGamepadChannels();
                GetRawInput(NULL);
                const GamepadInput& pressed = g_gamepads.pads[g_activeGamepadPort];
                if (WasPressed(pressed.channels[GPAD_START]) || WasPressed(pressed.channels[GPAD_A])) {
                    player1Done = true;
                }
            }
        }
        if (g_playerGamepadPorts[1] != 0 && !player2Done) {
            if (player2Missing) {
                if (flag != NULL) {
                    DrawHudModel(flag, (int)(flag->m_width * 0.5f + s_reconnectCentreX),
                                 (int)(flag->m_height * 0.5f + s_reconnectFlagOffsetY), s_reconnectModelScale, 0.0f);
                }
#ifdef PIRATES_BUGFIX
                // The original shows player 1's port in player 2's message.
                g_textFormatter.SetText("Player 2,\nPlease reconnect the\ncontroller to port @NUM.",
                                        g_playerGamepadPorts[1]);
#else
                g_textFormatter.SetText("Player 2,\nPlease reconnect the\ncontroller to port @NUM.",
                                        g_playerGamepadPorts[0]);
#endif
                DrawHudText(NULL, g_strBuffer, s_reconnectPlayer2X, s_reconnectTextY, s_reconnectTextSize,
                            s_reconnectWarningColour, HUD_ALIGN_CENTRED, -1, 0);
            } else {
                g_textFormatter.SetText("Player 2,\nPress Start to continue");
                DrawHudText(NULL, g_strBuffer, s_reconnectPlayer2X, s_reconnectStartTextY, s_reconnectTextSize,
                            s_reconnectTextColour, HUD_ALIGN_CENTRED, -1, 0);
                UpdateGamepadChannels();
                GetRawInput(NULL);
                const GamepadInput& pressed = g_gamepads.pads[g_activeGamepadPort];
                if (WasPressed(pressed.channels[GPAD_START]) || WasPressed(pressed.channels[GPAD_A])) {
                    player2Done = true;
                }
            }
        }
        RenderFrame(false, 0.0f, NULL);
        Sleep(s_reconnectFrameSleepMs);
    }
    delete capture;
    still->Unload();
    delete still;
    flag->Unload();
    delete flag;
    g_bGamepadReconnectActive = false;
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
