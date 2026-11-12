// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TERRAIN_LANDSCAPESTREAMING_H
#define TERRAIN_LANDSCAPESTREAMING_H

#include "game/GameTypes.h"
#include "terrain/LandscapeTypes.h"

// Members declared in terrain/LandscapeTypes.h: FLandscapeStreamController::GetStreamController, Update,
// RefreshLandscape.

bool OutputBackgroundLoaderRemarksF(char* psFormat, ...);
char FUN_00515680();
char FUN_005163c0();
int FUN_00516880(int a1, void* hHandle, int a3);  // __stdcall
char FUN_00516c70();
char FUN_00517010(FLandscapeStreamController* controller);
char FUN_00517050(FLandscapeStreamController* controller);
char FUN_00517120();
char FUN_005171a0();
char FUN_00517320();
char FUN_00517530();
char FUN_00517710();
char FUN_005177d0();
int FUN_00517830(void* a1, char a2);  // __thiscall
char FUN_00517860();
char FUN_005179b0();
char FUN_00517b80();
char FUN_00517e90();
int FUN_00517f90(unsigned int a1);  // __thiscall
int FUN_00518050(void* a1, char a2);  // __thiscall
int FUN_00518090(void* a1, char a2);  // __thiscall
int FUN_005180b0(void* a1, char a2);  // __thiscall
char FUN_005180f0();

#endif
