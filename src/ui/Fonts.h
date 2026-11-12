// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef UI_FONTS_H
#define UI_FONTS_H

#include "game/GameTypes.h"

class NiColor;

int FUN_004cff30();
int FUN_004d0080();
// Reads "r,g,b" (0..255 each) into a colour (0..1 each); the commas in text are overwritten.
void ParseColorText(char* text, NiColor* color);
int FUN_004d0340(const char* iniFile);
int FUN_004d05f0(bool bUseTrilinearFiltering);
unsigned int FUN_004d0650(unsigned int a1);
int FUN_004d0880(void* a1, char a2);  // __thiscall
int FUN_004d08a0();
unsigned int FUN_004d0ab0(unsigned int a1, char a2);
void FUN_004d0cd0(char a1, float a2, int a3);
unsigned int FUN_004d1130(unsigned int a1);
int FUN_004d1240();

#endif
