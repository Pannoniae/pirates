// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TOWN_TOWNLEADERS_H
#define TOWN_TOWNLEADERS_H

#include "game/GameTypes.h"

void FUN_0040a610(int a1);
char SpeakToPirateCaptain(int cityIndex);
int FUN_0040ae00();
int SpeakToMayor(int cityIndex);
void SpeakToAbbot(int cityIndex);
char SpeakToIndianChief(int cityIndex);
int ReceiveGiftFromDaughter(int cityIndex, int scoreLevel);
bool SpeakToLeader(int cityIndex);

#endif
