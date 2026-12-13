// What the game asks of the Miles replacement (linux/miles) beyond RAD's API (mss.h). The Windows builds link RAD's
// Miles 9.x, which has none of these: every call is under PIRATES_LINUX / PIRATES_MACOS.
#pragma once

#include <mss.h>

// Headphone audio, Config.ini's [Modern] HeadphoneAudio: 0 the plain stereo pan, 1 the best 3D back end the platform
// has, 2 our own HRTF only (where there is one; the Apple back end stands in for it until then). Before
// AIL_open_digital_driver: the back end is chosen as the driver opens.
void MilesSetHeadphoneMode(int mode);
// Whether mode 1 would give a 3D back end on this machine (an option row is offered only then).
bool MilesHeadphoneAudioAvailable();
// A line for the log: the back end the open driver mixes through, with its device where it has one.
const char* MilesActiveAudioBackend();

// The height of a 3D sample (the z the game's AIL_set_sample_3D_position leaves out: it passes (x, y, 0)). Only the
// direction a spatial back end renders it from uses it; the loudness is the position's.
void MilesSetSample3DHeight(HSAMPLE sample, float z);
// Renders a 3D sample from this elevation (degrees above the listener's horizon) whatever its height, for the sounds
// a script places level with the listener (gulls, creaks). Direction only, like the height.
void MilesSetSample3DElevation(HSAMPLE sample, float degrees);
