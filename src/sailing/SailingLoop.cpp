#include "sailing/SailingLoop.h"

#include <string.h>

#include "audio/AudioControl.h"
#include "audio/AudioManager.h"
#include "battle/BattleReset.h"
#include "game/CityQueries.h"
#include "game/CrewAllocation.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "quest/MapFeatures.h"
#include "render/Wake.h"
#include "sailing/FleetAndLandmarks.h"
#include "sailing/MoveShip.h"
#include "sailing/SeaLife.h"
#include "terrain/LandscapeConfig.h"
#include "terrain/LandscapeShader.h"

// Positions: 1000 hi units make a med unit, 1000 med units a lo (map) unit.
static const int s_sailingUnitsPerMed = 1000;
static const int s_sailingNearestCityRange = 9999;
// g_unkPlayerLandDistance is in these units of the rough distance (med units).
static const int s_sailingLandDistanceUnit = 20;
static const int s_sailingStreamingFrames = 10;
static const int s_sailingState = 2;

void PrepareSailing(signed char mode, bool screenPushed)
{
    WaitCursor waitCursor;
    int yMed = g_ships[0].yPosHi / s_sailingUnitsPerMed;
    int yLo = yMed / s_sailingUnitsPerMed;
    int xMed = g_ships[0].xPosHi / s_sailingUnitsPerMed;
    int xLo = xMed / s_sailingUnitsPerMed;
    g_unkBadBattleOutcomeTimer = 0;
    g_unkSailingState = s_sailingState;
    g_unkCityIndex1 = GetClosestCity(xLo, yLo, -1, s_sailingNearestCityRange,
                                     CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort);
    int dy = yMed - g_cityStats[g_unkCityIndex1].yPosLo * s_sailingUnitsPerMed;
    int dx = xMed - g_cityStats[g_unkCityIndex1].xPosLo * s_sailingUnitsPerMed;
    g_unkPlayerLandDistance = GetRoughDistanceFromComponents(dx, dy) / s_sailingLandDistanceUnit;
    g_playerXPosLo = xLo;
    g_playerYPosLo = yLo;
    FUN_004ed490(g_pUnkCameraController, (g_gameFlags & GF_InLandingParty) != 0);
    if ((g_gameFlags & GF_InLandingParty) && mode >= 0) {
        int screenId;
        if (screenPushed) {
            PopScreenState();
            screenId = g_screenId;
        }
        FUN_0045c270(0);
        if (screenPushed) {
            PushScreenState(screenId);
        }
    }
    if (!(g_gameFlags & GF_InLandingParty) && mode < 0) {
        FUN_0045cab0(0);
    }
    ResetStormPositions();
    g_pUnkCameraController->m_framesSinceStreaming = s_sailingStreamingFrames;
    g_pUnkCameraController->m_bForceStreaming = true;
    kDue = kTick;
    UnkResetDataBeforeShipBattle();
    DestroyShipWakes();
    memset(g_unkPortEntryTable, 0, sizeof(g_unkPortEntryTable));
    g_mostRecentTopPirateDefeated = -1;
    FUN_004917a0();
    for (int i = 0; i < CITY_COUNT; ++i) {
        char garrison = g_cityStats[i].garrisonLevel;
        if (garrison < 0) {
            garrison = 0;
        }
        g_cityStats[i].garrisonLevel = garrison;
    }
    for (int i = 0; i < SHIP_COUNT; ++i) {
        ship* pShip = &g_ships[i];
        if (pShip->type != -1 && (pShip->career == CAR_Privateer || pShip->career == CAR_Raider)) {
            pShip->startingCity = (short)GetCityNearShip(i);
        }
    }
    if (g_bEnableSound) {
        FUN_00498260(&g_audioManager);
        FUN_00497fd0(&g_audioManager);
        FUN_004a24b0();
        g_bUnkSeaSoundsStarted = 0;
    }
}
