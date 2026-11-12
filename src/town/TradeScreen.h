// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TOWN_TRADESCREEN_H
#define TOWN_TRADESCREEN_H

#include "game/GameTypes.h"

char FUN_004dcdb0();
shopData* FUN_004dcf20(char a1, int a2, shopData* pShop, int a4, int* shopStock, int* itemPrices, int a7);  // __fastcall
int FUN_004dd090(shopData* pShop);
char FUN_004dd0c0(shopData* pShop);  // __stdcall
int FUN_004dd5d0(shopData* pShop);
unsigned int FUN_004dd760(unsigned int a1, unsigned int a2, unsigned int a3);  // __stdcall
unsigned int FUN_004dd800(unsigned int a1, unsigned int a2, unsigned int a3);  // __stdcall
int FUN_004dd890();
int FUN_004dd8f0(shopData* pShopData);  // __stdcall
void FUN_004de1e0(shopData* pShop);  // __stdcall

#endif
