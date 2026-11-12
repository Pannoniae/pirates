// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef GAME_MONTHLYUPDATE_H
#define GAME_MONTHLYUPDATE_H

#include "game/GameTypes.h"

char* FUN_004600d0();
int OnNewMonth();
bool CheckIfOffTheMap(int xPosMed, int yPosMed, bool bForceLandingParty, bool bTurnAroundAndNotifyUser, bool bInLandingParty);

#endif
