#ifndef INPUT_INPUT_H
#define INPUT_INPUT_H

#include <NiPoint3.h>

#include "game/GameTypes.h"

class NiCamera;
class NiStream;

// The input layer: the window's keyboard and mouse messages, the gamepad read through a key map per input type
// ("Shell", "Menu", "Map", "Duel", "Sail", "Sneak", "Dance", "Fight", "Battle"), the user's key bindings
// (KeyMap.ini), the click regions of the current screen, and the debug keys and debug text that ride on the input
// read.

// What GetRawInput returns, besides 0 for nothing: a typed character as it is, a gamepad channel 0x80 + the channel,
// a key 0x100 + its virtual key, a click on a click region 0x200 + the region's id.
const int INPUT_KEY_GAMEPAD = 0x80;
const int INPUT_KEY_VIRTUAL = 0x100;
const int INPUT_KEY_REGION = 0x200;
// GetInputAxis also reads two axes: the left stick's, or the arrow keys, or the on-screen keypad.
const int INPUT_AXIS_X = INPUT_KEY_VIRTUAL + 0x86;  // right is 1
const int INPUT_AXIS_Y = INPUT_KEY_VIRTUAL + 0x87;  // up is 1

// A gamepad's channels (g_gamepads): eight buttons, eight analog buttons, then the two sticks.
enum eGamepadChannel {
    GPAD_DPAD_UP = 0,
    GPAD_DPAD_DOWN = 1,
    GPAD_DPAD_LEFT = 2,
    GPAD_DPAD_RIGHT = 3,
    GPAD_START = 4,
    GPAD_BACK = 5,
    GPAD_LEFT_THUMB = 6,
    GPAD_RIGHT_THUMB = 7,
    GPAD_A = 8,
    GPAD_B = 9,
    GPAD_X = 10,
    GPAD_Y = 11,
    GPAD_BLACK = 12,
    GPAD_WHITE = 13,
    GPAD_LEFT_TRIGGER = 14,
    GPAD_RIGHT_TRIGGER = 15,
    GPAD_LEFT_X = 16,
    GPAD_LEFT_Y = 17,
    GPAD_RIGHT_X = 18,
    GPAD_RIGHT_Y = 19,
};

bool OutputMenuRemarksF(int level, const char* format, ...);

// The window procedure's input messages (keyboard and mouse); false for a message it does not take.
bool FilterInputMessage(UINT msg, WPARAM wParam, LPARAM lParam);

// Milliseconds since the first call.
unsigned int GetElapsedTimeMs();
// The next input (GetRawInput's codes), waiting at most timeoutMs for it; then throws away what else is waiting.
int WaitForKey(unsigned int timeoutMs);

// The click regions of the current screen: a region is [x0, x1) x [y0, y1) in the interface's 640 x 480 units, the
// units of kCursorX / kCursorY.
const int CLICK_REGION_MAX = 200;
extern short kRegionY1[CLICK_REGION_MAX];   // 46bb60
extern short kRegionX1[CLICK_REGION_MAX];   // 46bcf0
extern short kRegionY0[CLICK_REGION_MAX];   // 46be80
extern short kRegionX0[CLICK_REGION_MAX];   // 46c010
extern short kRegionId[CLICK_REGION_MAX];   // 46c1a0
extern short kRegionN;                      // 46c330

inline void AddClickRegion(int id, int x0, int y0, int x1, int y1)
{
    int i = kRegionN++;
    kRegionId[i] = (short)id;
    kRegionX0[i] = (short)x0;
    kRegionY0[i] = (short)y0;
    kRegionX1[i] = (short)x1;
    kRegionY1[i] = (short)y1;
}

void AddClickRegionSized(int id, int x, int y, int width, int height);
bool HasClickRegion(int id);
void RemoveClickRegion(int id);
// The id of the click region that holds (x, y), -1 for none.
int HitTestClickRegions(int x, int y);

// The mouse, in the interface's 640 x 480 units. The cursor follows every move; a click is latched by GetRawInput:
// where the last button went down, which button (1 left, 2 right, 4 middle; 0 for no click in this read), the
// buttons held, and Shift / Ctrl at the time (0x80 when down).
extern int kCursorX;            // 4dc30c
extern int kCursorY;            // 4dc310
extern int g_clickX;            // 46c354
extern int g_clickY;            // 46c358
extern int MOUSE_MODE;          // 46c35c: the click's button
extern int g_mouseButtons;      // 46c360
extern int g_clickShift;        // 46c364
extern int g_clickCtrl;         // 46c368

// The free camera the input read moves (the arrow keys and the mouse buttons): three angles, the full circle 2^32
// (render/SceneLighting turns them about y, z and x), and the position.
extern int g_freeCameraAngles[3];          // 4cabc8
extern NiPoint3 g_freeCameraPosition;      // 4e8f7c

// The gamepad channel `channel` of pad `pad` (0: the active pad) went down since the last read, or is held and its
// repeat is due.
bool GamepadButtonFired(int pad, int channel);

// The value of an input as an axis: a key or gamepad channel (GetRawInput's codes) is 1 while down; the arrow keys
// follow INPUT_AXIS_X / INPUT_AXIS_Y; Shift is also either trigger. inputType selects the key bindings.
float GetInputAxis(int key, const char* inputType);
bool IsInputActive(int key, const char* inputType);

// Reads KeyMap.ini from the user's game directory, after writing it from the language's KeyMap_<LANG>.ini when there
// is none.
void LoadKeyMaps();

// Pumps the window's messages and returns the next input, 0 for none. inputType selects the gamepad's key map (NULL:
// the gamepad's channels only).
int GetRawInput(const char* inputType);
// GetRawInput, with the key passed through the user's key bindings for inputType.
int GetInput(const char* inputType);

// Throws away the input that is waiting.
inline void FlushInput()
{
    while (GetRawInput(NULL) != 0) {
    }
    MOUSE_MODE = 0;
    g_mouseButtons = 0;
}

void DrawDebugTextF(int x, int y, const char* format, ...);
// The statistics the debug keys switch on: build, frame rate, textures, sound voices, memory.
void DrawDebugStats();

// Plays one of the interface sounds (0..14); 5 is the highlight sound.
void PlayMenuSound(int sound);

// TODO(handoff): remove when town/TownGossip.cpp is updated
inline int FUN_0042c6f0(int x, int y) { return HitTestClickRegions(x, y); }
// TODO(handoff): remove when game/CityEconomy.cpp is updated
inline void FUN_0042dd40() { LoadKeyMaps(); }
// TODO(handoff): remove when town/TownGossip.cpp, menu/NewGame.cpp and platform/MovieAndGamepad.cpp are updated
inline int GetInputWithMap1(const char* inputType) { return GetInput(inputType); }
// TODO(handoff): remove when the callers written in wave 3 are updated
inline double UnkGetGamepadInput(unsigned int key, const char* inputType) { return GetInputAxis(key, inputType); }

// ---------------------------------------------------------------------------------------------------------------
// For game/GameGlobals.h (after consolidation):
extern const char* g_menuRemarkGroup;      // 325400: "Menu"
extern bool g_bAppSuspended;               // 326b3e: GetRawInput waits for messages while it is set
extern int g_unkHudModelVariant;           // 4cac00
extern char g_buildVersion[];              // 4c9e00: shown, as a format, by the debug key Ctrl+V
extern void* g_pAdvancedLighting;          // 4cab30: what Data\AdvancedLighting.ini configures
extern NiStream* g_pBackgroundStream;      // 4ca4e0
extern NiCamera* g_pCamera;                // 4e9fd8
extern int g_menuSelectSound;              // 4c8270
extern int g_menuUnkSound;                 // 4c8274
extern int g_menuHighlightSound;           // 4c8278
// For platform/MovieAndGamepad.h (after its unit lands):
extern int g_gamepadRepeatIntervalMs;      // 3260d0: after the first repeat (s_gamepadRepeatDelayMs)

#endif
