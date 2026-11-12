// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SAILING_SAILINGLOOP_H
#define SAILING_SAILINGLOOP_H

#include "game/GameTypes.h"

// Gets the world ready for sailing from the flagship's position: the nearest city, the landscape, the storms, the ship wakes, the ships' home cities, the sea sounds. With the
// landing party ashore and mode >= 0, or at sea and mode < 0, it also calls FUN_0045c270 / FUN_0045cab0;
// screenPushed: the caller has pushed a screen state, which FUN_0045c270 runs without.
void PrepareSailing(signed char mode, bool screenPushed);
int FUN_00471e00(int a1);  // returns HCURSOR
char FUN_00473aa0();
// kKeypad's flags: the keypad key drawn highlighted (the duel's moves are keypad directions).
enum eKeypadHighlight {
    KPH_1 = 0x10000,
    KPH_2 = 0x20000,
    KPH_8 = 0x80000,
    KPH_4 = 0x100000,
    KPH_9 = 0x200000,
    KPH_7 = 0x400000,
    KPH_6 = 0x800000,
};

unsigned int kKeypad(unsigned int a1, unsigned int a2, unsigned int a3);

// For game/GameGlobals.h (after consolidation):
extern int g_unkSailingState;             // 4ca9c0: PrepareSailing sets it to 2
extern char g_bUnkSeaSoundsStarted;       // 4b9991: PrepareSailing clears it after restarting the sea sounds

#endif
