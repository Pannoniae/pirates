#ifndef PLATFORM_GAMEPAD_H
#define PLATFORM_GAMEPAD_H

#include "game/GameTypes.h"

// The Xbox controller interface, emulated over the WinMM joystick: the joystick stands in for the pad in port 0.

bool OpenGamepads();
void PollGamepads();
void UpdateGamepadChannels();
bool SetGamepadRumble(int port, float left, float right);

#ifdef PIRATES_MODERN
// The modern build reads the pads through SDL3's gamepad API (SDL3.dll beside the exe; docs/features/gamepad.md) in
// place of the WinMM joystick: up to the Xbox's four ports, filled in the order the pads come in, with hot-plugging.
// The Xbox's buttons are the pad's by position: A, B, X and Y the bottom, right, left and top face buttons, Black the
// right shoulder button and White the left one, Back and Start the pad's two middle buttons.

// Config.ini's [Modern] Gamepad (0: no pad is read, the original's) and Vibration.
extern bool g_bGamepadEnabled;
extern bool g_bGamepadVibration;
// Config.ini's [Modern] GamepadDeadZone: the thumbs' inner dead zone, a fraction of their travel (the original's
// 0.375), from 0 up to GAMEPAD_DEAD_ZONE_MAX.
const float GAMEPAD_DEAD_ZONE_MAX = 0.9f;
float GetGamepadDeadZone();
void SetGamepadDeadZone(float deadZone);
// Config.ini's [Modern] DuelChordTime: in a duel, how long a pad button waits for a direction, and how long a direction
// let go still counts with a button (input/Input.cpp's GetDuelGamepadKey), in ms up to DUEL_CHORD_MS_MAX; 0 is the
// original's (the direction held at the button's press only).
const int DUEL_CHORD_MS_DEFAULT = 70;
const int DUEL_CHORD_MS_MAX = 250;
extern int g_duelChordMs;
// Starts or stops reading the pads at once (the options page's row); the pads that are in come as insertions at the
// next poll, and stopping lets go of whatever they held.
void SetGamepadsEnabled(bool enabled);
// At shutdown.
void CloseGamepads();

// Which device the player used last, for the button prompts: a pad (a button pressed or a stick moved past its dead
// zone) or the keyboard and mouse (a key, a click, the wheel or the mouse moved). The keyboard's side is reported by
// input/Input.cpp's window message filter.
bool IsLastInputGamepad();
void NoteKeyboardMouseInput();
// A mouse move counts once it is a few pixels from where the last one that counted was (client pixels).
void NoteMouseMoveInput(int x, int y);
// The family of the pad used last (else the first pad in), for its button glyphs: PAD_FAMILY_Xbox with no pad.
enum eGamepadFamily {
    PAD_FAMILY_Xbox = 0,
    PAD_FAMILY_PlayStation = 1,
    PAD_FAMILY_Nintendo = 2,
    PAD_FAMILY_Generic = 3,
};
int GetActiveGamepadFamily();

// A pad pulled out while it was the device in use stops the game with a message box over a still of the screen,
// closed by the pad once it is back (or another) or by the keyboard and mouse. Shown by the next input read that has
// a frame to draw it on (GetRawInput): not during a movie or before the interface exists.
void RunGamepadDisconnectPause();
#endif

#endif
