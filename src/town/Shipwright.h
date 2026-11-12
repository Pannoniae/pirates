// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef TOWN_SHIPWRIGHT_H
#define TOWN_SHIPWRIGHT_H

#include "game/GameTypes.h"

bool InteractWithShipwright(shipwright* pShipwright);  // __stdcall
unsigned int FUN_004d8090(char a1);  // __stdcall
unsigned int FUN_004d8270(char a1);  // __stdcall
int FUN_004d84c0();
char FUN_004d8570(shipwright* pShipwright, int shipIndex);
void FUN_004d86d0(shipwright* pShipwright);  // __stdcall
int GetShipRepairCost(int cityIndex, int shipIndex);
int GetShipSalePrice(int cityIndex, int shipIndex);
int GetShipUpgradeCost(int cityIndex, int shipIndex);
unsigned int FUN_004d8ba0(unsigned int a1);
int FUN_004d8c30(unsigned int a1);  // __thiscall
char FUN_004d8cb0();
char FUN_004d8da0();
char FUN_004d8e70();
int FUN_004d9040();
char FUN_004d93f0();

#endif
