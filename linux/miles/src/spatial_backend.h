// A 3D back end that renders the mixer's positioned voices itself (Apple's spatial mixer on macOS, the Linux HRTF
// mixer after it), in place of the stereo pan. miles.cpp fills a block per cycle; the back end owns the output device.
// Plain C++ with no Miles or Windows types: the Apple half is built without the game's compatibility headers.
#pragma once

namespace milesspatial {

const int VOICE_BUSES = 32;

// One cycle's audio. The back end sets frames and zeroes every buffer; the mixer adds to them and marks the voices.
struct Block {
    int frames;
    float* stereo;                 // interleaved L R, rendered unrotated: the 2D voices and the Bink movies' sound
    float* voice[VOICE_BUSES];     // mono, frames each: a positioned voice at the game's loudness
    bool active[VOICE_BUSES];
    float azimuth[VOICE_BUSES];    // degrees, 0 ahead of the listener, positive to its right
    float elevation[VOICE_BUSES];  // degrees, positive above its horizon
};

// Called on the back end's own audio thread once per cycle.
typedef void (*RenderFn)(void* user, Block* block);

struct Backend;

// Whether Open can be expected to work here (the components exist), without opening a device.
bool Available();
// Builds the output at the given mixing rate; null when it cannot. description names what was opened. The cycles
// start with Start.
Backend* Open(int rate, RenderFn render, void* user, char* description, int descriptionSize);
bool Start(Backend* backend);
// Stops, waits for a cycle in progress to finish, and frees.
void Close(Backend* backend);
// Milliseconds from mixing a frame to hearing it.
int LatencyMs(Backend* backend);

}  // namespace milesspatial
