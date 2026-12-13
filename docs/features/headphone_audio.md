# 3D headphone audio

**Status: PR 1 (macOS, Apple Spatial Audio) implemented 2026-12-13. Checked: the macOS build (0 warnings), `miles_test` (the
stereo output is byte-identical to before with the option off; the direction, bus and loudness checks of the spatial
seam), a headless menu run with the option on and the muted driver (stereo output, log line, row drawn, setting
saved). NOT checked: any sound through the Apple back end (no run opened an audio device), head tracking, the default-device
rebuild, the Linux build. Waiting for the user's listening test with AirPods; nothing is in the changelog yet.**

`[Modern] HeadphoneAudio` in `Config.ini`: 0 (default) the stereo mix the game always had; 1 the best 3D back end the
platform has (macOS: Apple Spatial Audio); 2 our own HRTF only (not written yet: it means 1 on the Mac for now). Options,
Audio Settings, "3D Headphone Audio" (On/Off): shown only when `MilesHeadphoneAudioAvailable()`, applied at the next
start because the back end is chosen when the audio driver opens. Linux (no back end yet) never shows the row.

## What it does

- **Without it** `linux/miles/src/miles.cpp` pans each 3D voice with a constant-power law and sums everything into one
  stereo stream (SDL). That gives left and right, no front/back and no height; and the game removes the height anyway:
  `AudioDriver::SetPosition3D` passes z = 0.
- **With it (macOS)** `macos/miles_spatial.cpp` builds `AUSpatialMixer` -> DefaultOutput (joined with
  `kAudioUnitProperty_MakeConnection`; algorithm `UseOutputType`, output type from the default device: headphones,
  built-in speakers or external speakers; head tracking on for headphones when macOS 12.3 has it). 32 mono buses are
  point sources, one per positioned voice (a voice keeps its bus while it plays; a 33rd voice is panned); one stereo bus
  is bypassed (2D voices, streams, the music, the interface and the Bink movies' sound: never rotated by head tracking).
  The mix stays at the game's 22050 Hz and the output unit converts to the device (the offline check of the mixer at
  22050 Hz worked); one cycle of `Mix()` per mixer render fills the buses, run from the mixer's pre-render notify (so
  directions apply before the render; the bus callbacks only copy). What leaves the mixer is clamped to full scale in the
  post-render notify, as the stereo output's clamp does. The whole mix runs on Core Audio's IO thread, so the device buffer
  is raised to at least 1024 frames (best effort, logged when refused). A panned overflow voice (all 32 buses taken) moves
  onto a bus once one frees.
- **Distance falloff, cones and doppler are the game's** (`Attenuate3D` / `DopplerPitch`, the code the pan uses; the
  mixer's own distance is held at its reference; unity gain, a bus carries the same energy as the panned voice, checked
  in `miles_test`). The level still changes with direction, because that is what the HRTF does. Measured offline with white
  noise against the mixer's input: straight ahead about -0.9 dB, the near ear to the side about +1.3 dB, behind about
  -3.5 dB, -30 degrees elevation about -2.1 dB (so the overhead battle should come out about 2 dB quieter).
- **Direction** (`SpatialDirection` in `miles.cpp`, shared by every spatial back end): the listener's frame is `listenerFace`
  and the right axis `Gains3D` already uses (the game passes `-up`, a flipped up; the real up is derived from the same
  cross product). Azimuth is 0 ahead, positive to the right; elevation positive above. The source's z is the height
  the game now passes (`MilesSetSample3DHeight`, called after the position in `AudioDriver::SetPosition3D`); the
  listener's z is its own, so a raised listener hears a sea-level sound below it. Elevation is clamped to -30..+60 degrees
  (an overhead battle camera would otherwise put everything far below). Height never changes the distance falloff (distance still
  uses z = 0).
- **Elevation table** (`s_scriptElevations`, `src/audio/Sound3D.cpp`): script-placed sounds are put level with the listener
  (`GetPlacement`), so a gull would come from the horizon. A row gives a script an elevation (a fixed one, or a random one
  in a range, drawn per play from a generator of its own, never the game's `g_audioRandomSeed` or `rand`, so a seeded run
  plays the same). It is applied through `MilesSetSample3DElevation`, overrides the height, is direction-only, and is used only when
  `HeadphoneAudio` is not 0. The table is the one the user approved on 2026-12-13 (birds above, thunder, owl, sails and
  pulleys above, wake, splashes, reef, crickets, mice, creaks and farm animals below; the ship battle's splashes and sail
  up/down are explicit 0 rows, because without a row they would take the height path and sound below a raised battle
  listener). The wake, the sails and the reef are placed by the caller; they get theirs by id too (`ApplyScript`).
- **Muted runs stay muted.** `SDL_AUDIO_DRIVER=dummy` (or `disk`), and manual mixing (the tests), always use the SDL stereo
  output whatever the setting. If Apple Spatial Audio cannot open or start, the stereo output is used. The log line
  `pirates64: audio back end: <name> (<detail>)` names what is in use (the Apple one names the device, headphones or
  speakers, and whether head tracking is on: that is the property read back from the mixer, not proof that tracking is
  running).
- The default output device changing (headphones plugged, AirPods connected) rebuilds the units on a private queue, so the
  mixer's output type and head tracking follow the device; a failed rebuild is logged and leaves silence until the next one
  succeeds.

## Seams for the HRTF work (PR 2)

`linux/miles/src/spatial_backend.h` is the interface: a `Block` per cycle (stereo plus 32 mono voice buses with azimuth and
elevation) filled by `Mix()`. A second back end (our HRTF, for Linux and mode 2 on the Mac) implements the same functions
or consumes the same block; `MilesHeadphoneAudioAvailable()`, `MilesSetHeadphoneMode` and `MilesActiveAudioBackend` are the
public side (`linux/miles/include/miles_ext.h`, outside `mss.h`, gated `PIRATES_LINUX || PIRATES_MACOS` in the game because
Windows links RAD's Miles 9.3). `MilesMixSpatialForTest` runs a block offline.

## Checks

- `cmake --build build/macos --target miles_test && SDL_AUDIO_DRIVER=dummy build/macos/miles/miles_test <game folder>`:
  "off path unchanged" hashes a fixed scene of moving, turning, cone, doppler, stereo and 2D voices against the value taken
  from the mixer before the seam was cut; "spatial seam" checks azimuth and elevation (signs, the turned listener, the
  clamp, the override), the energy, and the bus assignment.
- Muted headless run with the option on: `HOME_DIR=<home with HeadphoneAudio = 1 and AudioSystem = 1> macos/tests/headless/run.sh menus <tag>`
  (the runner already sets `SDL_AUDIO_DRIVER=dummy`) logs `audio back end: SDL stereo (dummy, the SDL audio driver is muted)`.

## Open

- The listening test (sailing, a ship battle close and overhead, a duel, a land battle; front and back, cannonballs arcing
  over, gulls above, the wake below, head tracking, the music and interface not rotating, level changes within the figures above), and the
  comparison with AirPods' "Spatialize Stereo" with the option off: if it is not clearly better it is dropped.
- One cycle of delay in a new voice's direction (the mixer reads a parameter set during a render on its next render);
  whether it is audible is for the listening test.
- Linux and the HRTF mode (PR 2); the changelog bullet.
