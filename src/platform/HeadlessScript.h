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
#endif

#endif
