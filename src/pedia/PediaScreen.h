// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef PEDIA_PEDIASCREEN_H
#define PEDIA_PEDIASCREEN_H

#include "core/String.h"
#include "game/GameTypes.h"

class Pedia;

// The page's input (GetRawInput's codes, through the "Menu" key map), once a frame (pedia/PediaPages' RunIndex).
void FUN_004cad00(Pedia* pedia, int input);
// Draws the page, once a frame.
void FUN_004cb470(Pedia* pedia);
char FUN_004cc0c0();
int FUN_004cc3c0();
int FUN_004cc4d0(unsigned int a1);  // __thiscall
int FUN_004cc5e0();
int FUN_004cc760(unsigned int a1);  // __thiscall
char FUN_004cc8f0();
char FUN_004cc990();
char FUN_004cc9d0();
char FUN_004cca20();
char FUN_004cca70();
// Looks for the link whose value is m_unkD2C (pedia in ESI); called when the index page opens.
void FUN_004ccab0(Pedia* pedia);
char FUN_004ccb10();
int FUN_004ccec0(void* a1, char a2);  // __thiscall
char FUN_004ccef0();
// Called by string_wordWrap with the string and ' ' (u108's reading of the registers).
void FUN_004ccf60(String* s, char c);
// String members in this unit's range (they belong in core/String.h): the text with one character appended, the
// character with the text appended, and assigning one character.
String operator+(const String& text, char c);
String operator+(char c, const String& text);
String* string_setFromChar(String* dest, char c);
int FUN_004cd150();

#endif
