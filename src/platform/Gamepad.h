#ifndef PLATFORM_GAMEPAD_H
#define PLATFORM_GAMEPAD_H

#include "game/GameTypes.h"

// The Xbox controller interface, emulated over the WinMM joystick: the joystick stands in for the pad in port 0.

bool OpenGamepads();
void PollGamepads();
void UpdateGamepadChannels();
bool SetGamepadRumble(int port, float left, float right);

#endif
