// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TOWN_MERCHANTANDLOOT_H
#define TOWN_MERCHANTANDLOOT_H

#include "game/GameTypes.h"

bool WillCityTradeWithPlayer(int cityIndex);
bool CanCityBuyPlayerGoods(int cityIndex);  // __fastcall
char VisitMerchant(int cityIndex);
bool VisitShipwright(int cityIndex);
int DivideLoot();
void FUN_004108a0(int cityIndex);
int FUN_00410a90();
void FUN_00410bf0(int cityIndex, void** a2);  // __fastcall
int ShowMessage(unsigned long a1, int a2, int cityIndex);
bool FUN_00410d30(int cityIndex);
int FUN_00412710();

#endif
