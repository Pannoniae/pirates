// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef UI_MESSAGEBOX_H
#define UI_MESSAGEBOX_H

#include "game/GameTypes.h"
#include "render/EffectManager.h"

// A new model of the special item (its .nif), for drawing on the HUD; item + SPECIAL_ITEM_COUNT is the item's
// second, better kind.
SceneModelPtr CreateSpecialItemModel(int item);
int FUN_0042f100(int a1, int a2);
// The pictures shown beside a dialog's text (FUN_0042f7d0), by number: a base plus the index of what is shown.
enum eMessagePicture {
    PIC_SHIP_CLASS = 100,
    PIC_TREASURE_FLEET = 126,
    PIC_VILLAIN = 200,
    PIC_ITEM = 300,         // + item + level * SPECIAL_ITEM_COUNT
    PIC_BOUNTY = 400,       // + nation
    PIC_NOTORIETY = 404,
    PIC_RANK = 500,
    PIC_TOP_PIRATE = 636,
    PIC_RELATIVE = 646,     // + the number of relatives found
    PIC_MENDOZA = 655,
    PIC_MONTALBAN = 657,
    PIC_SPECIALIST = 658,
};
// The picture (in ECX in the original) and a second number (4 for most; the ship's nation for a ship).
int FUN_0042f7d0(int picture, int a2);
int FUN_0042fc70();
void* FUN_0042fee0(int a1, char a2, int a3, int a4);
int UnkShowMsgOrAskPlayer(int a1, int a2, const char* Str1, int a4, unsigned long a5, void* a6, void* a7, int a8, char a9, char a10);
int FUN_004311e0();
// Members of a string map (stringint_map, now NiTMapBase: core/StringMap.h); the instantiation is not identified.
void stringint_map1_dispose(void* this_);  // __thiscall
void* FUN_00431360(void* this_, char a2);  // __thiscall
void stringint_map_dtor(void* this_, int a2);  // __thiscall
int FUN_004313c0(void* a1, char a2);  // __thiscall
char FUN_004313e0();
char FUN_004313f0();
int isdigit2(int c);
// 314b0 is GamepadButtonFired (input/Input).

#endif
