#ifndef GAME_GAMESTATE_H
#define GAME_GAMESTATE_H

#include "game/GameGlobals.h"
#include "game/GameTypes.h"

enum {
    FLEET_SIZE = 8,              // the player's ships are g_ships[0 .. FLEET_SIZE - 1], the flagship first
    CITY_COUNT = 128,
    MAJOR_CITY_COUNT = 44,       // the cities with fixed data; the rest are placed per game
    TICKS_PER_MONTH = 6000,
    SOLDIERS_PER_GARRISON_LEVEL = 20,
    MAP_HEIGHT = 293,            // map cells are indexed x * MAP_HEIGHT + y
};

// A screen pushes the screen id it replaces and pops it back when it closes. Inline in the original.
inline void PushScreenState(int screenId) {
    g_screenStack[g_screenDepth] = g_screenId;
    g_screenDepth++;
    g_screenId = screenId;
}

inline void PopScreenState() {
    g_screenDepth--;
    g_screenId = g_screenStack[g_screenDepth];
}

void InitializeGameData();
int GetDayOfMonth(int ticks);
int GetCrewHappiness();
int GetAgeLevel();
int GetAvailableCargoSpace(bool bIncludeLastShip);
int GetCrewCapacity(bool bIncludeLastShip);
bool CaptureShip(int shipIndex);
void RemoveShipFromFleet(int shipIndex);
void MakeFlagship(int shipIndex);
void AdjustFavorAfterAttack(int favorPoints, int bAngerNations, eNation attackedNation);
void AddCityFavorAndUpdateLog(int cityIndex, int favorPoints);
void DrawGoldPile(int shownGold, int totalGold, int x, int y);
void ShowCapturedLootScreen(int unkMode, int* capturedStock, int* itemPrices, int unused, int unkKind, int shipIndex,
                            bool unkFlag);
void DumpExtraCargo();
int ApproachTown(int cityIndex);

#endif
