// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_SKY_H
#define RENDER_SKY_H

#include "game/GameTypes.h"

unsigned int FUN_004d94f0(unsigned int a1, unsigned int a2, char a3, unsigned int a4);  // __stdcall
int FUN_004d9630();
unsigned int FUN_004d96a0(unsigned int a1, unsigned int a2);  // __stdcall
unsigned int FUN_004d9730(unsigned int a1);  // __stdcall
char FUN_004d9850();
int FUN_004d9af0(int a1, float a2);  // __stdcall
char FUN_004d9bc0();
char FUN_004d9be0();
unsigned int FUN_004d9bf0(unsigned int a1);  // __stdcall
int FUN_004d9c80();
unsigned int FUN_004d9d40(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8);  // __stdcall
char FUN_004d9f50();
unsigned int FUN_004d9f90(unsigned int a1);  // __stdcall
char FUN_004da1e0();
char FUN_004da6a0();
char FUN_004da810();
char FUN_004da940();
char FUN_004daa10();
char FUN_004daa70();
int FUN_004dad10(int a1, char* Str2, size_t MaxCount, int a4, int a5);
int FUN_004dadc0(int result, float a2, float a3, float a4);
char FUN_004dae80();
char FUN_004dafc0();
char FUN_004db0a0();
int GetDirectionFromVector(int xPosLo, int yPosLo);
int SafeGetAxisAlignedDistance(int heading, int distance);
int GetHeadingFromVector(int sxDist, int syDist);

#endif
