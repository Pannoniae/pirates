#ifndef GAME_SHIPSPAWN_H
#define GAME_SHIPSPAWN_H

#include "core/String.h"
#include "game/GameGlobals.h"
#include "game/GameTypes.h"

class NiCamera;
class SceneModel;

enum {
    SHIP_COUNT = 256,                // g_ships; slots below FLEET_SIZE are the player's fleet
    CAREER_SHIP_SLOTS = 120,         // career ships take a slot from FLEET_SIZE up to FLEET_SIZE + CAREER_SHIP_SLOTS
    PIRATE_HUNTER_FIRST_SHIP = 108,  // pirate hunters take one of four fixed slots from here
    PIRATE_HUNTER_SLOTS = 4,
};

// The eight compass directions, clockwise; a heading is direction << 29.
enum eDirection {
    DIR_N = 0,
    DIR_NE = 1,
    DIR_E = 2,
    DIR_SE = 3,
    DIR_S = 4,
    DIR_SW = 5,
    DIR_W = 6,
    DIR_NW = 7,
};

// Shows the wait cursor for as long as it lives.
class WaitCursor {
public:
    WaitCursor() {
        HCURSOR wait = g_hWaitCursor;
        if (wait == NULL) {
            wait = LoadCursorA(NULL, IDC_WAIT);
        }
        m_previous = GetCursor();
        m_wait = wait;
        SetCursor(wait);
    }
    ~WaitCursor() {
        SetCursor(m_previous);
    }

private:
    HCURSOR m_previous;
    HCURSOR m_wait;
};

void DrawHudTextLeft(const char* text, int x, int y, int colour, void* font);
int GetRoughDistanceFromComponents(int xDist, int yDist);
void SetCameraNearFar(NiCamera* camera, float nearPlane, float farPlane);
int DrawHudModelSized(SceneModel* model, int left, int top, int size, int fullSize);
int DrawHudModelAt(SceneModel* model, int left, int top, int scale);
int rand1(int max);
int Sign(int value);

void GetShipName(int shipIndex);
int GetShipLaunchDirection(int cityIndex);
void ZeroTradeGoods(int shipIndex);
void InitShipGoodsFromCities(int shipIndex);
int CreateEmptyShip(int cityIndex);
int SpawnCareerShip(int startCity, eCareer career, int destinationCity);
void EndShipGroupMission(int shipIndex, int missionStatus);
int SpawnTradeShip(int homeCity);
int SpawnShip(int cityIndex, eShipType shipType);
int CreateVillainShip(int startingCity, int shipType);
int CreateTreasureFleetShip(int shipType, int xPosLo, int yPosLo);
void SpawnTreasureFleet();
void SelectNewTreasureShipCity();

#endif
