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
//     <ms> char <c>          WM_CHAR
//     <ms> click <x> <y>     WM_MOUSEMOVE, WM_LBUTTONDOWN, WM_LBUTTONUP at client pixel (x, y)
//     <ms> quit              WM_CLOSE
//     <ms> shot <file>       the next frame's back buffer, before Present, saved as a 24-bit .bmp (relative to
//                            the working directory)
// <ms> is the time since the script started; "+<ms>" is the time after the previous action. Each action is
// written to the debugger output ("headless: ...").
void StartHeadlessScript(HWND window, const char* commandLine);
// A key the script holds down at the moment (for code that polls GetAsyncKeyState).
bool HeadlessKeyHeld(int virtualKey);
// /mode=<name> on a /headlesstest command line: the main menu's action (menu/MainMenu.h) to take instead of the
// first choice made, once; -1 otherwise. Names: duel, sneak, shipbattle, dance, landbattle, quickstart, pedia.
int HeadlessMainMenuAction();
// Called by RenderFrame before Present: saves the back buffer when a `shot` action asked for it.
void HeadlessCaptureFrame();
#endif

#endif
