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

// Not yet written: in render/Wake's address range (u100) but the trade screen's, called from FUN_004dd8f0 /
// FUN_004de1e0 with the shopData in a register. Prototypes are the earlier readings.
char FUN_004dfec0();
int FUN_004dff30();
char FUN_004dff80(char a1, int a2, int a3);
unsigned int FUN_004e0030(unsigned int a1);  // __stdcall
int FUN_004e00d0();
int FUN_004e01e0();
int FUN_004e02a0();
char FUN_004e0350();
unsigned int FUN_004e0460(unsigned int a1);  // __stdcall
char FUN_004e0700();
char FUN_004e0880();
// quest/VillainQuests.h's reading of e0390 (also called by the shipwright).
int GetShipHudModelPose(int* xOffset, int* size, int* angle, int* yOffset, eShipType type);

#endif
