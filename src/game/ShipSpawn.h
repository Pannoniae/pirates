// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef GAME_SHIPSPAWN_H
#define GAME_SHIPSPAWN_H

#include "game/GameTypes.h"

char FUN_004127e0();
int GetRoughDistanceFromComponents(int xDist, int yDist);
void FUN_00412840(int a1, float a2, float a3);
int FUN_004128a0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);  // __stdcall
int kKeypadIcon(unsigned int a1, unsigned int a2, unsigned int a3);  // __stdcall
int rand1(int max);
int FUN_00412970(unsigned int a1);  // __thiscall
void** FUN_004129c0(char* eax0, void** a2, void** a3);
void** FUN_00412a60(void** a1, void** a2, char* Src);
int FUN_00412b40(unsigned int a1);  // __thiscall
int FUN_00412be0(unsigned short* Str, int a2, int a3, int a4);  // __stdcall
char FUN_00412c50();
int FUN_00412c90();
void** FUN_00412cb0(void** a1, char* a2);
int FUN_00412d10(unsigned int a1);  // __thiscall
int FUN_00412d50(void* a1, char a2);  // __thiscall
int FUN_00412da0();
int FUN_00412db0();
void** string_setS2(void** ppssDest, void** ppssSrc);
void** string_append(void** this_, char* psStr);
void** string_setS(void** ppssDest, void** ppssSrc);
void** string_set(void** pssStr, char* psNewValue);
int FUN_00412f70();
void* string_clear(void** this_);  // __thiscall
void string_delete(void** this_);  // __thiscall
int FUN_00412fe0();
void stream_dtor(stream* this_);  // __thiscall
int FUN_00413020(void* a1, char a2);  // __thiscall
char FUN_00413070();
void GetShipName(int shipIndex);
int UnkGetDirection1(int cityIndex);  // returns eDirection
void ZeroTradeGoods(int shipIndex);
void InitShipGoodsFromCities(int shipIndex);
int CreateEmptyShip(int cityIndex);
int SpawnCareerShip(int startCity, eCareer career, int destinationCity);
void EndShipGroupMission(int shipIndex, int missionStatus);
unsigned int FUN_00414d00(unsigned int a1);
int SpawnShip(int cityIndex, eShipType shipType);
int CreateVillainShip(int startingCity, int shipType);
int CreateTreasureFleetShip(int shipType, int xPosLo, int yPosLo);
void SpawnTreasureFleet();
void SelectNewTreasureShipCity();

#endif
