// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef PLATFORM_WINMAIN_H
#define PLATFORM_WINMAIN_H

#include "game/GameTypes.h"

void LoadConfigFile(char* Src);
int FUN_004d2100(unsigned int a1);
void WriteConfigFile(char* Src);
unsigned long WatchdogThreadFunc(void* pContext);  // __stdcall
int FUN_004d2860();
char InitEngine(void* hWnd, int a2, int a3, int lpCaption, char a5);
int FUN_004d3720();
int SetResolution(int a1, int a2);  // a2 is LONG
void FUN_004d3c60();
int FUN_004d3d70(FILETIME* lpFileTime);  // __fastcall
char FUN_004d3df0();
bool FilterWindowMessage(void* pLParam, void* hWnd, unsigned int msg, int wParam, int lParam);  // pLParam is LPARAM; wParam is WPARAM; lParam is LPARAM; __stdcall
char FUN_004d3e50();
char FUN_004d3ef0();
char FUN_004d3f50();
char FUN_004d3f90();
// int __stdcall _WinMain@16(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)  (a member function or a name that is not a C++ identifier: declare it properly)
int ApplyFn();
void FUN_004d4500(void* Src, void* a2, void* Srca);  // __fastcall
char FUN_004d4580();

#endif
