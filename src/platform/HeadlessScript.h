#ifndef PLATFORM_HEADLESSSCRIPT_H
#define PLATFORM_HEADLESSSCRIPT_H

#ifdef PIRATES_MODERN
#include <windows.h>

// Test-harness input for /headlesstest runs (checks/lanes/build.md): /script=<file> names a text file of timed
// actions that a thread posts to the game's window as window messages, so a run can be driven without a person.
// One action per line, '#' starts a comment:
//     <ms> key <name>        WM_KEYDOWN then WM_KEYUP (names: enter escape space up down left right tab f1..f12,
//                            numpad0..numpad9, or one letter / digit)
//     <ms> hold <name> <ms>  WM_KEYDOWN, the key held for the time, WM_KEYUP
//     <ms> repeat <name> <ms> a key held since before: auto-repeat WM_KEYDOWNs (previous-state bit set) every 33 ms
//                            for the time, then WM_KEYUP ("clear" names numpad 5 with Num Lock off)
//     <ms> char <c>          WM_CHAR
//     <ms> click <x> <y>     WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_LBUTTONUP at client pixel (x, y)
//     <ms> move <x> <y>      WM_MOUSEMOVE alone to client pixel (x, y) (to park the cursor off the menus' lines)
//     <ms> wheel <n> <x> <y> |n| WM_MOUSEWHEEL notches at client pixel (x, y): n < 0 towards the user (scrolls
//                            down), n > 0 away
//     <ms> quit              WM_CLOSE
//     <ms> shot <file>       the next frame's back buffer, before Present, saved as a 24-bit .bmp (relative to
//                            the working directory)
//     <ms> wait <n> [<ms>]   until signal n (0..15) has been raised once more than at the previous wait on it, or
//                            the timeout (default 120 s); the script's clock restarts at this action's time
//     <ms> cmd <line>        the rest of the line run through the cheats' command layer (cheats/CheatCommands.h),
//                            as the console runs it, at the game's next input read; its output lines are written as
//                            "headless: cmd> ..."
//     <ms> pad <button> [<ms>] a button of the script's gamepad pressed, held for the time (default 100 ms), let go
//                            (names, by position as the game reads them: a b x y (bottom, right, left, top),
//                            black white (the right and left shoulder buttons), start back, lthumb rthumb (the
//                            sticks' clicks), up down left right (the d-pad))
//     <ms> pad unplug|plug   the script's gamepad pulled out / plugged in again
//     <ms> stick <left|right> <x> <y> <ms>  a stick held at (x, y), each -1..1 with y up, for the time, then centred
//     <ms> trigger <left|right> <v> <ms>    a trigger held at v (0..1) for the time, then let go
// The script's gamepad is an SDL virtual pad, attached when the pads start (platform/Gamepad.cpp) and the only pad a
// /headlesstest run reads (none of the machine's own); its rumble is written as "headless: pad rumble <low> <high>".
// Key names also take "console" (the console's key, VK_OEM_3).
// <ms> is the time since the script started; "+<ms>" is the time after the previous action. Each action is
// written to the debugger output ("headless: ...").
// The signals are raised from outside, by a debugger breakpoint at the event waited for, e.g.
//     bp pirates64!ShowMessageBox "ed pirates64!g_headlessSignals dwo(pirates64!g_headlessSignals)+1; gc"
#define HEADLESS_SIGNAL_COUNT 16
extern volatile LONG g_headlessSignals[HEADLESS_SIGNAL_COUNT];
void StartHeadlessScript(HWND window, const char* commandLine);
// A key the script holds down at the moment (for code that polls GetAsyncKeyState).
bool HeadlessKeyHeld(int virtualKey);
// /mode=<name> on a /headlesstest command line: the main menu's action (menu/MainMenu.h) to take instead of the
// first choice made, once; -1 otherwise. Names: duel, sneak, shipbattle, dance, landbattle, quickstart, pedia.
int HeadlessMainMenuAction();
// Called by RenderFrame before Present: saves the back buffer when a `shot` action asked for it.
void HeadlessCaptureFrame();
// Runs the `cmd` lines the script has queued, on the game's thread (cheats/Console.h's RunConsoleIfRequested, from
// GetRawInput). True when one ran.
bool RunHeadlessCommands();
// The script's gamepad as the actions left it: SDL_GamepadButton bits (the first HEADLESS_PAD_BUTTONS, SOUTH to
// DPAD_RIGHT), SDL_GamepadAxis values (SDL's ranges: y down, a trigger at rest -32768), and whether it is plugged in.
#define HEADLESS_PAD_BUTTONS 15
#define HEADLESS_PAD_AXES 6
// The family the script's pad passes for (its USB vendor and product: an Xbox Series, a DualSense, a Switch Pro
// pad); a change plugs it out and in again as the other.
enum eHeadlessPadFamily {
    HEADLESS_PAD_FAMILY_Xbox = 0,
    HEADLESS_PAD_FAMILY_PlayStation = 1,
    HEADLESS_PAD_FAMILY_Nintendo = 2,
};
struct HeadlessPadState {
    unsigned int buttons;
    short axes[HEADLESS_PAD_AXES];
    bool plugged;
    int family;  // eHeadlessPadFamily
};
void GetHeadlessPad(HeadlessPadState* state);
#endif

#endif
