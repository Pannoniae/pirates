#include "sailing/FleetAndLandmarks.h"

#include <NiCamera.h>
#include <NiFogProperty.h>
#include <NiFrustum.h>
#include <NiMatrix3.h>
#include <NiPoint3.h>
#include <stdlib.h>
#include <string.h>

#include "audio/AudioControl.h"
#include "audio/AudioManager.h"
#include "audio/AudioQueue.h"
#include "audio/AudioSystem.h"
#include "battle/BattleCannon.h"
#include "battle/BattleReset.h"
#include "core/Remarks.h"
#include "core/TextFormat.h"
#include "game/CityQueries.h"
#include "game/CrewAllocation.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/SaveGame.h"
#include "game/ShipSpawn.h"
#include "quest/VillainQuests.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/SceneLighting.h"
#include "render/ShipModelSetup.h"
#include "render/Sky.h"
#include "render/Water.h"
#include "sailing/MoveShip.h"
#include "sailing/OverworldHud.h"
#include "terrain/LandscapeConfig.h"
#include "town/MerchantAndLoot.h"
#include "town/TownScene.h"

// Headings are binary angles: a full turn is 2^32, 0 is north, clockwise.
static const int s_landmarkHeading20 = 0xe38e38e;
static const int s_landmarkHeading30 = 0x15555555;
static const int s_landmarkHeading45 = 0x20000000;
static const int s_landmarkHeading60 = 0x2aaaaaaa;
static const int s_landmarkHeading90 = 0x40000000;
static const int s_landmarkHeading180 = (int)0x80000000;
static const int s_landmarkHeading270 = (int)0xc0000000;
// World text angles are in degrees; this makes them binary angles.
#define LANDMARK_ANGLE_PER_DEGREE (4294967296.0 / 360.0)

static const int s_landmarkMapHeight = 293;  // map cells are indexed x * s_landmarkMapHeight + y
static const unsigned short s_unknownHeight = 0xffff;
static const int s_mapLegendCount = sizeof(g_mapLegends) / sizeof(g_mapLegends[0]);
// A map legend fades out between these distances from the flagship.
static const int s_legendFadeStart = 9000;
static const int s_legendFadeEnd = 10000;
static const int s_textBoxFlags = 12;

// g_landmarkModels: the features (eMapFeature) by their value, and these.
static const int s_questSiteModels = 4;  // + the map quest (eMapQuest)
static const int s_reefModel = 21;
static const int s_otherReefModel = 29;
static const int s_deadTreesBranchModel = 28;
static const int s_breakersModel = 30;
// A reef is put on about one in 17 cells three cells off the coast; more of them on the harder levels.
static const int s_reefSpacing = 17;
static const int s_reefDensity = 6;
static const int s_reefSoundId = 0x24;

static const int s_sinkingHull = 100;
static const int s_daysPerMonth = 30;
static const int s_shipRemovalDays = 200;
// More ships than this in view and a newly sighted trader is removed instead.
static const int s_maxShipsInView = 5;
static const int s_fadeSteps = 100;
static const int s_bobPerTick = 0x4444444;
static const int s_bobAmplitude = 0x4fa4fa4;
static const int s_sinkingListPerHull = 750;
static const int s_capturedSailSpread = 33;
static const int s_damageSmokeHull = 50;
static const int s_fadedForWake = 50;
// Ships of these kinds stay on the map however long they have been out of view.
static const int s_lastingShipFlags = SF_UnkFollowPlayer | SF_UnkToldPlayerAboutGold | SF_HasTopPirate
                                      | SF_UnkTreasureFleet | SF_UnkMission1;

static const int s_portWorldRate = 150;
static const int s_portSpeed = 1000;
static const int s_hunterGoneSound = 0x57;
static const int s_audioCommandPlaySound = 0x10;

static __forceinline int LandmarkCell(int xLo, int yLo)
{
    return xLo * s_landmarkMapHeight + yLo;
}

// A cell's terrain height is looked up when it is unknown, then again every 32 ticks, staggered by column.
static __forceinline void RefreshLandmarkCellHeight(int xLo, int yLo)
{
    if (g_heightMap[LandmarkCell(xLo, yLo)] == s_unknownHeight || ((xLo + kTick) & 31) == 0) {
        g_heightMap[LandmarkCell(xLo, yLo)] =
            (unsigned short)(int)g_pUnkCameraController->GetGroundHeight(true, (float)(xLo * 1000), (float)(yLo * 1000),
                                                                         true);
    }
}

static __forceinline int LandmarkCellHeight(int xLo, int yLo)
{
    return (short)g_heightMap[LandmarkCell(xLo, yLo)];
}

static __forceinline int ClampPercent(int value)
{
    if (value < 0) {
        return 0;
    } else if (value > 100) {
        return 100;
    }
    return value;
}

void CheckShipsOnReef(int xLo, int yLo, int fleetRange, int otherRange, bool steerAway)
{
    for (int i = 0; i < SHIP_COUNT; i++) {
        ship& s = g_ships[i];
        if ((i >= FLEET_SIZE && !(s.flags & SF_UnkMission2)) || ((kTick + i) & (i >= FLEET_SIZE ? 15 : 7)) != 0) {
            continue;
        }
        int range = i < FLEET_SIZE ? fleetRange : otherRange;
        int reefX = xLo * 1000;
        int reefY = yLo * 1000;
        int shipY = s.yPosHi / 1000;
        int shipX = s.xPosHi / 1000;
        if (GetRoughDistanceFromComponents(shipX - reefX, (shipY - reefY) * (i < FLEET_SIZE ? 4 : 2)) >= range) {
            continue;
        }
        if (i < FLEET_SIZE) {
            int limit = (i != 0 ? 10 : 0) + 100 - s.hullDamage;
            int damage = limit > 0 ? rand() % limit : 0;
            NiPoint3 position(s.xPosHi * 0.001f, s.yPosHi * 0.001f, 0.0f);
            s.hullDamage += (short)(damage / (10 - g_shipTypes[s.type].size));
            FUN_00488b00(&g_unkReefSound, s_reefSoundId, position, -1, -1, -1, -1, -1.0f, -1);
            if (i == 0) {
                g_ships[0].speed -= g_ships[0].speed / 4;
            }
            int xMed = s.xPosHi / 1000;
            int yMed = s.yPosHi / 1000;
            FUN_0045ac90(0, xMed, yMed, xMed, yMed, -1, 1, -1, false);
        } else if (steerAway) {
            int heading = s.heading;
            int turn = GetHeadingFromVector(reefX - shipX, reefY - shipY) - heading;
            if (abs(turn) < s_landmarkHeading60) {
                s.targetHeading = turn > 0 ? heading - s_landmarkHeading45 : heading + s_landmarkHeading45;
            }
        }
    }
}

void DrawMapCellFeatures(const int* xLo, const int* yLo, int* size, bool hideLabels)
{
    if (!hideLabels) {
        for (unsigned int i = 0; i < s_mapLegendCount; i++) {
            const MapLegend& legend = g_mapLegends[i];
            if (*xLo != legend.xPosLo || *yLo != legend.yPosLo) {
                continue;
            }
            g_struct1.SetText("@MAPLEGEND", i);
            int distance = GetRoughDistanceFromComponents(g_ships[0].xPosHi / 1000 - *xLo * 1000,
                                                          g_ships[0].yPosHi / 1000 - *yLo * 1000);
            if (distance <= s_legendFadeEnd) {
                float fade = (distance - s_legendFadeStart) * 0.001f;
                if (fade < 0.0f) {
                    fade = 0.0f;
                }
                // TODO(u046): drop the cast when WorldLabelManager is declared a Font* (after consolidation).
                static_cast<Font*>(WorldLabelManager)->m_scale = 2.5f;
                unsigned int colour = (int)(64.0f - fade * 64.0f) << 24 | 0xffffff;
                DrawWorldText(g_strBuffer, colour, *xLo * 1000, *yLo * 1000 - 666, -10,
                              (int)(legend.angle * LANDMARK_ANGLE_PER_DEGREE), 0, 0, legend.size, s_textBoxFlags, NULL);
                static_cast<Font*>(WorldLabelManager)->m_scale = 1.0f;
            }
        }
    }

    if (g_featureMap[LandmarkCell(*xLo, *yLo)] == MFE_TreasureX && (g_gameFlags & GF_InLandingParty)) {
        RefreshLandmarkCellHeight(*xLo, *yLo);
        for (int quest = 0; quest < 4; quest++) {
            const mapQuest& site = g_mapQuests[quest];
            if (site.xPosLo != *xLo || site.yPosLo != *yLo) {
                continue;
            }
            int x = *xLo;
            int y = *yLo;
            if (quest == MQ_MontalbansHideout) {
                FUN_004bbc10(&g_landmarkModels[s_questSiteModels + quest], x * 1000 - 250, y * 1000, LandmarkCellHeight(x, y),
                             0, 0, 0, -1, 0, *size);
            } else {
                SceneModel* model = FUN_004bbc10(&g_landmarkModels[s_questSiteModels + quest], x * 1000, y * 1000,
                                                 LandmarkCellHeight(x, y), 0, 0, 0, -1, 0, *size);
                if (quest == MQ_BuriedTreasure) {
                    bool dug = *xLo == g_landExpedition_xPosLo && *yLo == g_landExpedition_yPosLo
                               && g_mapQuests[MQ_BuriedTreasure].flags >= 0;
                    model->SetAnimationTime(dug, g_currentScaledInputLogTimeMs);
                }
            }
            if (((*xLo == g_landExpedition_xPosLo && *yLo == g_landExpedition_yPosLo && g_unkFlagshipMoveFlag != 0)
                 || (quest == MQ_MontalbansHideout
                     && GetRoundedDistance(
                            g_landingParty.unkXPosHi[0] / 1000 - g_mapQuests[MQ_MontalbansHideout].xPosLo * 1000,
                            g_landingParty.unkYPosHi[0] / 1000 - g_mapQuests[MQ_MontalbansHideout].yPosLo * 1000)
                            < 500))
                && site.flags >= 0) {
                g_gameFlags |= GF_Unknown12;
                if (quest != MQ_BuriedTreasure && g_unkQuestSiteCountdown < 500) {
                    g_unkQuestSiteCountdown = 499;
                }
            } else if ((*xLo != g_landExpedition_xPosLo || *yLo != g_landExpedition_yPosLo)
                       && g_unkQuestSiteCountdown > 0) {
                g_unkQuestSiteCountdown--;
            }
        }
    }

    int x = *xLo;
    int y = *yLo;
    int nameSeed = (y * 47 + x * 33) % 1000;
    NiPoint3 top((float)(x * 1000), (float)(y * 1000), (float)(LandmarkCellHeight(x, y) + 250));
    float screenX;
    float screenY;
    g_pCamera->WorldPtToScreenPt(top, screenX, screenY);
    unsigned int gameFlags = g_gameFlags;
    x = *xLo;
    y = *yLo;
    screenY = 1.0f - screenY;
    int cell = LandmarkCell(x, y);
    // On land the landing party walks through scenery placed by the cell's position, away from the treasure.
    int feature = g_featureMap[cell];
    if (feature == MFE_None && g_landCountMap[cell] > 5 && (gameFlags & GF_InLandingParty) && g_difficulty != 0) {
        if (g_mapQuests[MQ_BuriedTreasure].xPosLo > 0
            && GetRoughDistanceFromComponents(x - g_mapQuests[MQ_BuriedTreasure].xPosLo,
                                              y - g_mapQuests[MQ_BuriedTreasure].yPosLo)
                   <= 8) {
            goto features;
        }
        if ((y * 3 + x * 2) % 5 == 0) {
            feature = (y * 5 + x * 7) % 9 + MFE_IncaTemple;
            if (g_landCountMap[cell] < 9 && feature == MFE_Geyser) {
                feature = (x & 1) ? MFE_DeadTrees : MFE_PalmTrees;
            }
        }
    }
features:
    g_mapFlags[cell] &= ~MF_UnkKnownShipwreck;

    x = *xLo;
    y = *yLo;
    if (g_distFromLandMap[LandmarkCell(x, y)] == 3
        && (y * 3 + (x + g_cities[0].daughterBeauty * 2) * 2) % s_reefSpacing == 0
        && (y + x * 2 + x) % s_reefDensity <= g_difficulty + 1) {
        // A reef, its breakers, and the ships it catches.
        int side = (x & 1) ? 0 : DIR_S;
        FUN_004bbc10(&g_landmarkModels[(x & 2) ? s_otherReefModel : s_reefModel], x * 1000, y * 1000,
                     -32 * ((gameFlags & GF_Unknown28) ? 1 : 2), (-2 - side) << 29, 0, 0, -1,
                     g_currentScaledInputLogTimeMs, *size / (g_bUnkInShipBattle ? 3 : 2));
        FUN_004a3c40(g_ships, *xLo, *yLo);
        if (g_dirToXOffset[side] == 0) {
            y = *yLo;
            x = *xLo;
            if ((y + x) & 1) {
                FUN_004bbc10(&g_landmarkModels[s_breakersModel], x * 1000 - 200, y * 1000, -30, x << 29,
                             s_landmarkHeading30 / ((y & 1) ? 2 : -2), 0, -1, 0,
                             (y % 3 + 2) * *size / (g_bUnkInShipBattle ? 5 : 3));
            } else {
                int breakersSize = (y % 3 + 2) * *size / (g_bUnkInShipBattle ? 5 : 3);
                FUN_004bbc10(&g_landmarkModels[s_breakersModel], x * 1000 - 200, y * 1000, -40, x << 29, 0,
                             SafeGetAxisAlignedDistance(kTick * 0x16c16c1, s_landmarkHeading30), -1, 0, breakersSize);
            }
        }
        g_mapFlags[LandmarkCell(*xLo, *yLo)] |= MF_UnkKnownShipwreck;
        gameFlags = g_gameFlags;
        if (!(g_gameFlags & GF_UnkPaused)) {
            if (!g_bUnkInShipBattle) {
                CheckShipsOnReef(*xLo, *yLo, 1000, 2000, true);
            } else {
                FUN_00478410(*xLo, *yLo);
            }
            gameFlags = g_gameFlags;
        }
    }
    if (feature > 0 && (gameFlags & GF_InLandingParty)) {
        *size /= 3;
        gameFlags = g_gameFlags;
    }

    x = *xLo;
    bool isTreasureLandmark = false;
    if (x == g_mapQuests[MQ_BuriedTreasure].landmarkXPosLo && *yLo == g_mapQuests[MQ_BuriedTreasure].landmarkYPosLo
        && g_difficulty <= 1) {
        isTreasureLandmark = true;
    }
    switch (feature) {
        case MFE_NamedLandmark: {
            y = *yLo;
            int lowest = 99;
            for (int direction = 0; direction < 8; direction++) {
                int count = g_landCountMap[(x + g_dirToXOffset[direction]) * s_landmarkMapHeight + y
                                           - g_dirToYOffset[direction]];
                if (count < lowest) {
                    lowest = count;
                }
            }
            NiMatrix3 upright = MakeEulerRotation(0.0f, 0.0f, 0.0f);
            g_landmarkModels[MFE_NamedLandmark].Draw(x * 1000, y * 1000, 10, upright, *size * 3 / 2, -1, 0);
            if (!(g_gameFlags & GF_UnkPaused)) {
                if (!g_bUnkInShipBattle) {
                    CheckShipsOnReef(*xLo, *yLo, 500, 1000, false);
                } else {
                    FUN_00478410(*xLo, *yLo);
                }
            }
            if (hideLabels) {
                break;
            }
            if (GetRoughDistanceFromComponents(*xLo - g_playerXPosLo, *yLo - g_playerYPosLo) >= gc_unkDistDivisor * 2) {
                break;
            }
            g_struct1.SetText("@NUM", nameSeed);
            g_struct1.SetText("@TREASURE @ROCK", nameSeed % 20, nameSeed / 20 % 7);
            if (isTreasureLandmark && (kTick & 0x20)) {
                g_struct1.SetText("Buried Treasure Landmark!");
            }
            if (g_gameFlags & GF_InLandingParty) {
                DrawWorldText(g_strBuffer, 0xc0000000, *xLo * 1000, *yLo * 1000, 125, 0,
                              (int)(-90 * LANDMARK_ANGLE_PER_DEGREE), (g_gameFlags & GF_Unknown6) ? g_unkHeading : 0,
                              200, s_textBoxFlags, NULL);
            } else if (g_gameFlags & GF_Unknown6) {
                DrawWorldText(g_strBuffer, 0xc0000000, *xLo * 1000, *yLo * 1000, 250, 0,
                              (int)(-90 * LANDMARK_ANGLE_PER_DEGREE), g_worldTextCamera, 700, s_textBoxFlags, NULL);
            } else {
                DrawWorldText(g_strBuffer, 0xc0000000, *xLo * 1000, *yLo * 1000 - 500, 125, 0,
                              (int)(-70 * LANDMARK_ANGLE_PER_DEGREE), g_worldTextCamera, 700, s_textBoxFlags, NULL);
            }
            break;
        }
        case MFE_TreasureTemple:
            RefreshLandmarkCellHeight(x, *yLo);
            FUN_004bbc10(&g_landmarkModels[MFE_TreasureTemple], *xLo * 1000, *yLo * 1000, LandmarkCellHeight(*xLo, *yLo), 0, 0,
                         0, -1, g_currentScaledInputLogTimeMs, *size / 2 + 60);
            if (!hideLabels) {
                g_struct1.SetText("@NUM", nameSeed);
                g_struct1.SetText("@TREASURE @TEMPLE", nameSeed % 20, nameSeed / 20 % 7);
                x = *xLo;
                y = *yLo;
                DrawWorldText(g_strBuffer, 0xffffffff, x * 1000, y * 1000 - 500, LandmarkCellHeight(x, y) + 500, 0,
                              (int)(((g_gameFlags & GF_Unknown6) ? -90 : -70) * LANDMARK_ANGLE_PER_DEGREE),
                              g_worldTextCamera, 700, s_textBoxFlags, NULL);
            }
            break;
        case MFE_IncaTemple:
        case MFE_DesertedCabin1:
        case MFE_DesertedCabin2:
        case MFE_ArchRock:
        case MFE_StoneHead: {
            if (!(gameFlags & GF_InLandingParty)) {
                break;
            }
            RefreshLandmarkCellHeight(x, *yLo);
            x = *xLo;
            y = *yLo;
            int model = g_featureMap[LandmarkCell(x, y)];
            int scale = 6;
            if (g_featureMap[LandmarkCell(x, y)] == MFE_ArchRock) {
                scale = 1;
            }
            if (g_featureMap[LandmarkCell(x, y)] == MFE_DesertedCabin2) {
                scale = 8;
                model = MFE_DesertedCabin1;
            }
            FUN_004bbc10(&g_landmarkModels[model], x * 1000, y * 1000, LandmarkCellHeight(x, y), x * -s_landmarkHeading30, 0,
                         0, -1, 0, *size * scale / 2);
            break;
        }
        case MFE_Geyser:
            if (!(gameFlags & GF_InLandingParty)) {
                break;
            }
            FUN_004bbc10(&g_landmarkModels[MFE_Geyser], x * 1000, *yLo * 1000, LandmarkCellHeight(x, *yLo), 0, 0, 0, 0,
                         kTick * 30, *size * 4);
            break;
        case MFE_DeadTrees: {
            if (!(gameFlags & GF_InLandingParty)) {
                break;
            }
            RefreshLandmarkCellHeight(x, *yLo);
            y = *yLo;
            int frame = 0;
            if (y % 3 != 0) {
                frame = y % 3 > 1 ? 66 : 33;
            }
            x = *xLo;
            FUN_004bbc10(&g_landmarkModels[MFE_DeadTrees], x * 1000, y * 1000, LandmarkCellHeight(x, y), 0, 0, 0, -1, frame,
                         *size * 4);
            x = *xLo;
            y = *yLo;
            FUN_004bbc10(&g_landmarkModels[s_deadTreesBranchModel], x * 1000, y * 1000, LandmarkCellHeight(x, y), 0, 0, 0, -1,
                         (unsigned int)g_currentScaledInputLogTimeMs / 2, *size * 4);
            break;
        }
        case MFE_PalmTrees:
            if (!(gameFlags & GF_InLandingParty)) {
                break;
            }
            RefreshLandmarkCellHeight(x, *yLo);
            x = *xLo;
            y = *yLo;
            FUN_004bbc10(&g_landmarkModels[MFE_PalmTrees], x * 1000, y * 1000, LandmarkCellHeight(x, y), 0, 0, 0, -1, 0,
                         *size * 4);
            y = *yLo;
            if (y % 3 == 0) {
                break;
            }
            x = *xLo;
            FUN_004bbc10(&g_landmarkModels[MFE_PalmTrees], x * 1000 + 166, y * 1000, LandmarkCellHeight(x, y),
                         s_landmarkHeading90, 0, 0, -1, 0, *size * 4);
            y = *yLo;
            if (y % 3 <= 1) {
                break;
            }
            x = *xLo;
            FUN_004bbc10(&g_landmarkModels[MFE_PalmTrees], x * 1000 - 166, y * 1000 + 166, LandmarkCellHeight(x, y),
                         s_landmarkHeading270, 0, 0, -1, 0, *size * 4);
            break;
        case MFE_TotemPole:
            if (!(gameFlags & GF_InLandingParty)) {
                break;
            }
            RefreshLandmarkCellHeight(x, *yLo);
            x = *xLo;
            y = *yLo;
            FUN_004bbc10(&g_landmarkModels[g_featureMap[LandmarkCell(x, y)]], x * 1000, y * 1000, LandmarkCellHeight(x, y), 0,
                         0, 0, -1, 0, *size * 5);
            break;
    }
    if (g_featureMap[LandmarkCell(*xLo, *yLo)] == MFE_Uncharted) {
        g_featureMap[LandmarkCell(*xLo, *yLo)] = MFE_None;
    }
}

void EnterPort(int cityIndex)
{
    int zoomLevel = g_unkZoomLevel;
    g_lastCityVisited = cityIndex;
    g_playerXPosLo = g_cityStats[cityIndex].xPosLo;
    g_playerYPosLo = g_cityStats[cityIndex].yPosLo;
    g_struct1.SetText("arrival");
    SaveGame(g_strBuffer, NULL, false);
    g_bUnkShipBattleStarted = 0;
    kDue = kTick;
    ResetStormPositions();
    if (!(g_gameFlags & GF_InLandingParty)) {
        for (int i = 0; i < FLEET_SIZE; i++) {
            g_ships[i].heading += s_landmarkHeading180;
        }
    }
    g_gameFlags &= ~GF_Unknown15;
    g_screenDepth--;
    g_screenId = g_screenStack[g_screenDepth];
    static_cast<NiFogProperty*>(g_pUnkWaterArg->GetProperty(NiProperty::FOG))->SetDepth(0.6f);
    FUN_004ad820();
    bool visited = FUN_00410d30(cityIndex);
    if (!visited) {
        g_framesToSkip++;
    }
    g_cityStats[cityIndex].flags = (eCityFlags)(g_cityStats[cityIndex].flags & ~CF_Unknown29);
    float fogDepth = (100 - ((g_gameFlags & GF_InLandingParty) ? 0 : 40)) * 0.01f;
    static_cast<NiFogProperty*>(g_pUnkWaterArg->GetProperty(NiProperty::FOG))->SetDepth(fogDepth);
    FUN_004ad820();
    g_screenStack[g_screenDepth] = g_screenId;
    g_screenDepth++;
    if (g_gameFlags & GF_InLandingParty) {
        g_screenId |= 0x20;
    } else {
        g_screenId &= ~0x20;
    }
    FUN_004af990(1);
    if (GetAvailableCargoSpace(true) < 0) {
        DumpExtraCargo();
    }
    const shipType& flagshipType = g_shipTypes[g_ships[0].type];
    int crew = g_player.crew;
    if (crew < 0) {
        crew = 0;
    }
    if (crew > flagshipType.maxCrew) {
        crew = flagshipType.maxCrew;
    }
    g_ships[0].crewCount = (short)crew;
    int cannons = g_player.stock[GT_Cannons];
    if (cannons < 0) {
        cannons = 0;
    }
    if (cannons > flagshipType.maxCannons) {
        cannons = flagshipType.maxCannons;
    }
    g_ships[0].cannon = (short)cannons;
    if (!(g_gameFlags & GF_InLandingParty)) {
        // Back out to sea: a cell's length at a time until the flagship is off the land and clear of the harbour.
        const cityLocation& harbour = g_cityLocations[cityIndex];
        int distance;
        int height;
        do {
            int heading = g_ships[0].heading;
            g_ships[0].xPosHi += SafeGetAxisAlignedDistance(heading, 1000);
            g_ships[0].yPosHi += SafeGetAxisAlignedDistance(heading + s_landmarkHeading90, 1000);
            int xMed = g_ships[0].xPosHi / 1000;
            int yMed = g_ships[0].yPosHi / 1000;
            distance = GetRoughDistanceFromComponents(xMed - harbour.unkXPosMed, yMed - harbour.unkYPosMed);
            height = (int)g_pUnkCameraController->GetGroundHeight(true, (float)xMed, (float)yMed, true);
        } while (height != 0 || distance / 20 < 60);
        g_ships[0].targetHeading = 0;
        g_ships[0].unkTurnRate = 0;
        g_ships[0].speed /= 2;
        if (g_ships[0].speed < s_portSpeed) {
            g_ships[0].speed = s_portSpeed;
        }
    }
    if (g_worldRate < s_portWorldRate) {
        g_worldRate = s_portWorldRate;
    }
    g_windOffsetChangeRate = 0;
    g_windOffset = 0;
    UpdateCrewAndCargoAllocation(1, 1);
    memset(g_unkPortEntryTable, 0, sizeof(g_unkPortEntryTable));
    g_gameFlags &= ~GF_UnkPaused;
    g_player.gameFlags = (eGameFlags2)(g_player.gameFlags | PGF_FullSails);
    if (FindActivePirateHunter() == -1 && visited && g_bUnkHunterGoneCueFlag) {
        if (!GetAudioSystem().IsInitialised()) {
            OutputSoundRemarksF(RL_Info, "The audio manager has not been properly initialized yet");
        } else if (!g_bUnkAudioDisabled) {
            AudioCommand command;
            command.args[1] = 0;
            command.args[5] = 0;
            command.objects[0] = NULL;
            command.type = s_audioCommandPlaySound;
            command.args[0] = s_hunterGoneSound;
            command.args[2] = -1;
            command.args[3] = -1;
            command.args[4] = -1;
            command.args[6] = -1;
            command.values[0] = 1.0f;
            g_audioManager.m_queue.Post(command);
        }
    }
    NiFrustum frustum = g_pCamera->GetViewFrustum();
    g_bUnkHunterGoneCueFlag = 1;
    if (frustum.m_fFar != 100000.0f || frustum.m_fNear != 1000.0f) {
        NiFrustum sailing = g_pCamera->GetViewFrustum();
        sailing.m_fNear = 1000.0f;
        sailing.m_fFar = 100000.0f;
        g_pCamera->SetViewFrustum(sailing);
        FUN_004ad820();
    }
    g_unkZoomLevel = zoomLevel;
}

void DrawMapShip(int shipIndex)
{
    ship& s = g_ships[shipIndex];
    int windAngle = g_defaultWindFromHeading - s.heading;
    int windOffBow = abs(windAngle);
    if (windOffBow > s_landmarkHeading90) {
        windAngle = (s_landmarkHeading180 - windOffBow) * Sign(windAngle);
    }
    int windHeel = windAngle / 120 * g_unkWindSpeed;
    int xMed = s.xPosHi / 1000;
    int yMed = s.yPosHi / 1000;
    int playerDistance = GetRoughDistanceFromComponents(s.xPosHi - g_ships[0].xPosHi, s.yPosHi - g_ships[0].yPosHi)
                         * 2 / 1000 / 10 / gc_unkDistDivisor;
    if ((g_elapsedGameTicks - s.createdTime) * s_daysPerMonth / TICKS_PER_MONTH > s_shipRemovalDays
        && s.unkMsUntilThink <= 0 && !(s.flags & (s_lastingShipFlags | SF_UnkMission2))) {
        EndShipGroupMission(shipIndex, 1);
        return;
    }
    if (g_gameFlags & GF_UnkTimePassingRapidly) {
        return;
    }

    // In view, with a margin either way so that a ship at the edge does not flicker.
    int flags;
    if (playerDistance < g_shipSightRange * 3 / 2 || (g_gameFlags & GF_InLandingParty)) {
        flags = s.flags & ~SF_Unknown16;
    } else {
        flags = s.flags | SF_Unknown16;
    }
    int sightRange = ((flags & SF_UnkMission2) ? 50 : -20) + g_shipSightRange;
    s.flags = (eShipFlags)flags;
    bool inSight;
    if (playerDistance < sightRange || shipIndex < FLEET_SIZE) {
        inSight = true;
    } else {
        inSight = false;
        if (s.field_50 >= s_fadeSteps) {
            s.flags = (eShipFlags)(flags & ~SF_UnkMission2);
            return;
        }
    }
    int modelSize = (s.type / 9 + 6) * gc_unkDistDivisor * 4 / 2 / (((g_gameFlags & GF_Unknown28) != 0) + 1);
    if (shipIndex >= FLEET_SIZE && inSight && !(flags & SF_UnkMission2)) {
        s.field_50 = -s_fadeSteps;
        if (s.unkMsUntilThink <= 0 && g_unkNVisible > s_maxShipsInView && !(flags & s_lastingShipFlags)
            && (s.career == CAR_NothingSpecial || s.career == CAR_Smuggler) && s.missionIndex <= 0) {
            EndShipGroupMission(shipIndex, 1);
            return;
        }
    }
    int fade = s.field_50;
    if (fade != 0 || !inSight) {
        if (fade < 0 && !inSight) {
            s.field_50 = (short)-fade;
        }
        if (s.field_50 > 0 && inSight && !(flags & (SF_Unknown9 | SF_Unknown8))) {
            s.field_50 = -s.field_50;
        }
        int step = g_unkTimeMs / 10;
        if (s.field_50 < 0) {
            fade = step + s.field_50;
            if (fade < -s_fadeSteps) {
                fade = -s_fadeSteps;
            } else if (fade > 0) {
                fade = 0;
            }
        } else {
            fade = step + s.field_50;
            if (fade < 0) {
                fade = 0;
            } else if (fade > s_fadeSteps) {
                fade = s_fadeSteps;
            }
        }
        s.field_50 = (short)fade;
    }
    if (!(flags & (SF_UnkMissionDescribed | SF_UnkMission2))) {
        s.speed /= 4;
    }
    s.flags = (eShipFlags)(flags | SF_UnkMission2);

    int screenX;
    int screenY;
    if (!FUN_004ae850(20, &screenX, &screenY, xMed, yMed, 500)) {
        return;
    }
    s.field_64 = (short)screenX;
    s.field_66 = (short)screenY;
    // The ship rocks on the swell, and a sinking one lists.
    int bob = SafeGetAxisAlignedDistance(kTick * s_bobPerTick + shipIndex * s_landmarkHeading90, s_bobAmplitude);
    int pitch = SafeGetAxisAlignedDistance(s.heading + s_landmarkHeading90, bob);
    int type = s.type;
    int roll = SafeGetAxisAlignedDistance(s.heading, bob * 4 / g_shipTypes[type].size);
    if (s.flags & SF_Unknown9) {
        pitch = 0;
        roll = 0;
    }
    if (s.hullDamage > s_sinkingHull) {
        pitch += ((type & 1) ? s_landmarkHeading270 : s_landmarkHeading90) / s_sinkingListPerHull
                 * (s.hullDamage - s_sinkingHull);
    }
    int seaLevel = (int)g_pWater->m_height;
    s.field_4E = (short)FUN_0045b770(shipIndex, type % 9, g_windFromHeading, s.heading, s.field_4E);
    SceneModel* model = GetShipModel(s.type, shipIndex, 1);
    FUN_004bbc10(model, xMed, yMed, seaLevel - s.hullDamage * g_shipTypes[s.type].size / 100,
                 s.heading - s_landmarkHeading180, roll, pitch - s.unkTurnRate * 8 - windHeel, -1,
                 g_currentScaledInputLogTimeMs, modelSize);
    model->SetPennant((s.maneuverability > 3 && shipIndex >= FLEET_SIZE) ? (s.maneuverability == 4 ? 80 : 100) : 0);
    FUN_004bc7e0(model, g_nationCodes[shipIndex < FLEET_SIZE ? NAT_Pirate : s.nation], (char)FUN_0045a120(shipIndex),
                 shipIndex < FLEET_SIZE);
    model->SetOpacity(s_fadeSteps - abs(s.field_50), 0);
    if (shipIndex < FLEET_SIZE) {
        RefreshPlayerSkin(model);
    }
    if (g_shipTypes[s.type].field_18 < 0) {
        model->SetUnk4c(s.type % 9 != 0);
        model->SetSailDamage(ClampPercent(s.sailDamage));
        model->SetHullDamage(ClampPercent(s.hullDamage));
        model->SetCottonSails((unsigned char)((unsigned char)s.upgrades >> 1 & 1));
        model->SetCopperPlating((unsigned char)s.upgrades & SU_CopperPlating);
        model->SetSailSpread(((s.flags & SF_UnkNoValuables) || s.hullDamage >= s_sinkingHull) ? s_capturedSailSpread
                                                                                                 : 100);
        model->SetAnimationTime(0, s.field_4E);
        model->SetAnimationTime(9, (unsigned int)g_currentScaledInputLogTimeMs / 2);
        model->SetAnimationTime(11, (unsigned int)g_currentScaledInputLogTimeMs / 3);
        model->SetZRotation(g_windFromHeading - s.heading - s_landmarkHeading180);
        // The captain's figure on the deck of a top pirate's or a villain's ship.
        int shipFlags = s.flags;
        g_strBuffer[0] = '\0';
        if (shipFlags & SF_HasTopPirate) {
            switch (s.stock.topPirate.topPirateOwner) {
                case 1:
                    strcpy(g_strBuffer, "henrymorgan");
                    break;
                case 2:
                    strcpy(g_strBuffer, "blackbeard");
                    break;
                case 3:
                    strcpy(g_strBuffer, "williamkidd");
                    break;
                case 4:
                    strcpy(g_strBuffer, "jeanlafitte");
                    break;
                case 5:
                    strcpy(g_strBuffer, "stedebonnet");
                    break;
                case 6:
                    strcpy(g_strBuffer, "l'ollonnais");
                    break;
                case 7:
                    strcpy(g_strBuffer, "rocbrasiliano");
                    break;
                case 8:
                    strcpy(g_strBuffer, "bartroberts");
                    break;
                case 9:
                    strcpy(g_strBuffer, "jackrackham");
                    break;
            }
        }
        if (shipFlags & SF_UnkHasVillain) {
            strcpy(g_strBuffer, "ubervillain");
        }
        if (g_strBuffer[0] != '\0') {
            model->FUN_004bc950(g_strBuffer, -1);
        }
    }
    if (s.hullDamage >= s_damageSmokeHull) {
        int shipSize = g_shipTypes[s.type].size;
        int timeMs = (int)(g_currentScaledInputLogTimeSecs * 1000.0f);
        modelSize = shipSize * 8 + 20;
        FUN_004bbc10(&g_shipDamageSmokeModel, xMed, yMed, (shipSize * 10 - 10) / 50, s.heading - s_landmarkHeading180,
                     s_landmarkHeading20, 0, -1, timeMs, modelSize);
    }
    if (s.field_5E > 0) {
        FUN_004bbc10(&g_broadsideSmokeModel, xMed, yMed, 10, s.heading - s_landmarkHeading180, 0, 100, -1,
                     rand() % 1000, g_shipTypes[s.type].size * 100);
    }
    if (s.field_50 <= s_fadedForWake) {
        UpdateShipWake(model, 1, shipIndex, g_elapsedGameTicks);
    }
}

bool IsShipApproachable(int shipIndex)
{
    const ship& s = g_ships[shipIndex];
    if (s.type != -1 && (s.flags & SF_UnkMission2) && !(s.flags & (SF_UnkNoValuables | SF_Unknown9))
        && s.hullDamage < s_sinkingHull) {
        return true;
    }
    return false;
}

void RemoveShipAndCargoFromFleet(int shipIndex)
{
    int fleetCargo = 0;
    for (int i = 0; i < FLEET_SIZE; i++) {
        if (g_ships[i].type != -1) {
            fleetCargo += g_shipTypes[g_ships[i].type].maxCargo;
        }
    }
    if (fleetCargo != 0) {
        // The ship takes its share of the cargo hold's goods with it, and half its share of the cannons.
        int hold = g_shipTypes[g_ships[shipIndex].type].maxCargo;
        for (int good = GT_Food; good <= GT_Sugar; good++) {
            g_player.stock[good] -= hold * g_player.stock[good] / fleetCargo;
        }
        g_player.stock[GT_Cannons] -= hold * g_player.stock[GT_Cannons] / (fleetCargo * 2);
    }
    g_player.crew -= g_ships[shipIndex].crewCount;
    RemoveShipFromFleet(shipIndex);
    UpdateCrewAndCargoAllocation(0, 1);
}
