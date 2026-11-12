#include "game/MonthlyUpdate.h"

#include "audio/AudioControl.h"
#include "core/TextFormat.h"
#include "game/CityEconomy.h"
#include "game/CityQueries.h"
#include "game/CrewAllocation.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/GameTypes.h"
#include "game/ShipSpawn.h"
#include "quest/DeliveryMissions.h"
#include "sailing/FleetAndLandmarks.h"
#include "sailing/MoveShip.h"
#include "town/TownScene.h"
#include "ui/MessageBox.h"

#include <stdlib.h>
#include <string.h>

// Globals the game uses here that GameGlobals.h does not declare yet.
extern cityStats g_cityStats[CITY_COUNT];
extern int kTick;
extern char NoticeText[];
extern int g_unkLandingPartyObjects[];

static const int s_shipCount = sizeof(g_ships) / sizeof(g_ships[0]);
static const int s_topPirateCount = sizeof(g_topPirates) / sizeof(g_topPirates[0]);
static const int s_deliveryMissionCount = sizeof(g_deliveryMissions) / sizeof(g_deliveryMissions[0]);
static const int s_landingPartySize = sizeof(g_landingParty.unkXPosHi) / sizeof(g_landingParty.unkXPosHi[0]);
static const int s_nationStride = 8;    // g_warPeace is [nation][nation], eight wide
static const int s_europeanNationCount = NAT_Pirate;
static const int s_noNation = -1;
static const int s_hiddenOrNoPort = CF_Invisible | CF_UnkWithoutPort;

// A random city near the player is one within this rough distance, unless 99 draws found none.
static const int s_nearbyCityDistance = 154;
static const int s_nearbyCityTries = 99;

// The city location types that the native artifacts make friendlier.
static const int s_locTypeIndianVillage = 1;
static const int s_locTypeMission = 6;

static const int s_hiPerMed = 1000;
static const int s_headingHalfTurn = (int)0x80000000;
static const int s_headingThreeQuarterTurn = (int)0xc0000000;

static void MarkDeliveryMissionShip(int missionIndex, int cityIndex)
{
    g_missions[missionIndex].city = cityIndex;
    ship& carrier = g_ships[g_missions[missionIndex].ship];
    carrier.flags = (eShipFlags)(carrier.flags | SF_UnkShipDescribedHasDeliveryMission);
}

void SpawnDeliveryMissionsNearPlayer()
{
    int citiesPerNation[NAT_Pirate + 1] = { 0 };
    for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
        char nation = g_cityStats[i].nation;
        if (nation != -1) {
            ++citiesPerNation[nation];
        }
    }

    int tries = 0;
    int cityIndex;
    for (;;) {
        cityIndex = rand() % MAJOR_CITY_COUNT;
        if (++tries < s_nearbyCityTries
            && GetRoughDistanceFromComponents(g_playerXPosLo - g_cityStats[cityIndex].xPosLo,
                                              g_playerYPosLo - g_cityStats[cityIndex].yPosLo) > s_nearbyCityDistance) {
            continue;
        }
        if ((g_cityStats[cityIndex].flags & CF_HasPort)
            && !(g_cityStats[cityIndex].flags & (CF_Invisible | CF_UnkIgnored | CF_UnkRecentNews))) {
            break;
        }
    }

    cityStats& city = g_cityStats[cityIndex];
    city.flags = (eCityFlags)(city.flags | CF_UnkRecentNews);
    if (rand1(city.wealthLevel) > city.garrisonLevel * 5 && citiesPerNation[city.nation] > 2) {
        int attacker = FUN_0044ea50(city.nation);
        if (attacker < s_europeanNationCount) {
            int fromCity = GetClosestCity(city.xPosLo, city.yPosLo, 1 << attacker, 9999,
                                          CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort);
            if (fromCity != -1 && g_cityStats[fromCity].garrisonLevel > city.garrisonLevel * 2) {
                eShipType invader = g_cityStats[fromCity].nation != NAT_Spanish ? ST_Frigate : ST_WarGalleon;
                int mission = SpawnDeliveryMission(fromCity, cityIndex, invader, (eNation)s_noNation,
                                                   MT_NationAttacksTown);
                if (mission != -1) {
                    MarkDeliveryMissionShip(mission, cityIndex);
                }
            }
        }
    }

    int fromCity;
    eShipType shipType;
    eMissionType missionType;
    switch (rand() % 5) {
    case 0: {
        char nation = city.nation;
        fromCity = GetClosestCityEx(city.xPosLo, city.yPosLo, 1 << nation, 9999, CT_Settlement, s_hiddenOrNoPort);
        if (fromCity == -1) {
            fromCity = C_Europe2;
        }
        missionType = MT_DeliverTroops;
        shipType = nation != NAT_Spanish ? ST_BrigOfWar : ST_FastGalleon;
        break;
    }
    case 1: {
        char nation = city.nation;
        fromCity = GetClosestCityEx(city.xPosLo, city.yPosLo, 1 << nation, 9999, CT_Settlement, s_hiddenOrNoPort);
        if (fromCity == -1) {
            fromCity = C_Europe2;
        }
        missionType = MT_DeliverImmigrants;
        shipType = nation != NAT_Spanish ? ST_Merchantman : ST_TradeGalleon;
        break;
    }
    case 2:
        fromCity = GetClosestCityEx(city.xPosLo, city.yPosLo, NM_Indian, 9999, ANY_CITY_TYPE, s_hiddenOrNoPort);
        if (fromCity == -1) {
            fromCity = C_Europe2;
        }
        missionType = MT_IndiansAttackTown;
        shipType = ST_WarCanoe;
        break;
    case 3: {
        char nation = city.nation;
        fromCity = GetClosestCityEx(city.xPosLo, city.yPosLo, 1 << nation, 9999, CT_Settlement, s_hiddenOrNoPort);
        if (fromCity == -1) {
            fromCity = C_Europe2;
        }
        missionType = MT_DeliverNewGovernor;
        shipType = nation != NAT_Spanish ? ST_Brigantine : ST_Barque;
        break;
    }
    default:
        fromCity = GetClosestCityEx(city.xPosLo, city.yPosLo, NM_Pirate, 9999, ANY_CITY_TYPE, s_hiddenOrNoPort);
        if (fromCity == -1) {
            fromCity = C_Europe2;
        }
        missionType = MT_PiratesAttackTown;
        shipType = rand() % 2 != 0 ? ST_Sloop : ST_Brigantine;
        break;
    }
    int mission = SpawnDeliveryMission(fromCity, cityIndex, shipType, (eNation)s_noNation, missionType);
    if (mission != -1) {
        MarkDeliveryMissionShip(mission, cityIndex);
    }
}

void OnNewMonth()
{
    g_elapsedYears = g_elapsedGameTicks / TC_TicksPerYear;

    int treasureShips = 0;
    for (int i = 0; i < s_shipCount; ++i) {
        if (g_ships[i].type != -1 && (g_ships[i].flags & SF_UnkTreasureFleet)) {
            ++treasureShips;
        }
    }
    if (treasureShips == 0) {
        g_treasureShipCity = -1;
    }
    if (g_treasureShipCity == -1 && g_elapsedGameTicks / TC_TicksPerMonth % 12 == MON_February) {
        SpawnTreasureFleet();
    }

    // The second lieutenant complains first (GF_Unknown9 records it); if he has reason to come back the
    // month after, he leaves with one of the fleet's ships.
    int shipIndex = rand1(FLEET_SIZE - ((g_player.specialists & SP_Quartermaster) ? 1 : 4)) + 1;
    if ((GetCrewHappiness() == 0
         || (g_player.stock[GT_Food] == 0 && (g_gameFlags & GF_Unknown9) && g_ships[shipIndex].type != -1))
        && g_player.monthsAtSea > 1 && !(g_gameFlags & (GF_InLandingParty | GF_UnkTimePassingRapidly))
        && g_player.crew > 10) {
        UnkPlaySound1(0, -1, -1, 0x54, -1, -1, -1.0f);
        struct1_setF(&g_struct1, "Your second lieutenant approaches you on the quarterdeck. ");
        if ((g_gameFlags & GF_Unknown9) && g_ships[shipIndex].type != -1) {
            struct1_appendF(&g_struct1,
                            "'Captain, we've been sailing for @NUM long months. I'm taking the '@SHIPNAME' and "
                            "heading back to port with some of the boys.' 'Good riddance, you slackers', you reply.\n",
                            (int)g_player.monthsAtSea, g_playerShipNames[shipIndex]);
        } else {
            struct1_appendF(&g_struct1,
                            "'Captain, we've been sailing over @NUM months with only @NUM gold pieces to show for "
                            "it. Perhaps we should return to port and divide up the plunder.'\n",
                            (int)g_player.monthsAtSea, g_player.stock[GT_Gold]);
        }
        WordWrap(32, 0);
        UnkShowMsgOrAskPlayer(g_windowWidth2 / 20, g_windowHeight2 / 4 + 1, "snap", 0, (unsigned long)-1, 0, 0, -1,
                              0, 0);
        if ((g_gameFlags & GF_Unknown9) && g_ships[shipIndex].type != -1) {
            for (int slot = FLEET_SIZE; slot < s_shipCount; ++slot) {
                if (g_ships[slot].type == -1) {
                    ship& deserter = g_ships[slot];
                    deserter = g_ships[shipIndex];
                    deserter.career = CAR_NothingSpecial;
                    deserter.nation = NAT_Pirate;
                    int haven = GetClosestCityEx(g_playerXPosLo, g_playerYPosLo, NM_Pirate, 9999, ANY_CITY_TYPE,
                                                 s_hiddenOrNoPort);
                    deserter.destinationCity = (short)haven;
                    deserter.startingCity = (short)haven;
                    deserter.crewCount = (short)(g_player.crew / 4);
                    deserter.stock.normal.gold = (short)(g_player.stock[GT_Gold] / 8);
                    deserter.flags = (eShipFlags)(deserter.flags & ~SF_UnkMission1);
                    g_gameFlags |= GF_UnkTimePassingRapidly;
                    for (int step = 0; step < 100; ++step) {
                        MoveShip(slot);
                    }
                    g_gameFlags &= ~GF_UnkTimePassingRapidly;
                    break;
                }
            }
            RemoveShipAndCargoFromFleet(shipIndex);
            g_player.crew -= g_player.crew / 4;
            UpdateCrewAndCargoAllocation(0, 1);
            g_player.weariness -= 3;
            g_player.stock[GT_Gold] -= g_player.stock[GT_Gold] / 8;
            g_gameFlags &= ~GF_Unknown9;
        } else {
            g_gameFlags |= GF_Unknown9;
        }
    } else {
        g_gameFlags &= ~GF_Unknown9;
    }

    if (kTick != 0) {
        ++g_player.weariness;
        ++g_player.monthsAtSea;
    }

    // Food is counted in tenths of a ton: whole tons in the stock, the rest in g_nFoodTenthTonsExtra.
    if (!(g_player.specialists & SP_Cooper)) {
        g_player.stock[GT_Food] += g_player.stock[GT_Food] / -10;
    }
    int eaten = (g_player.crew + 1) / (((g_player.specialists & SP_Cooper) | 8) >> 2);
    int tenths = g_nFoodTenthTonsExtra + g_player.stock[GT_Food] * 10;
    int monthsOfFood;
    if (eaten == 0) {
        monthsOfFood = 12;
    } else {
        monthsOfFood = tenths / eaten;
    }
    tenths -= eaten;
    g_player.stock[GT_Food] = tenths / 10;
    g_nFoodTenthTonsExtra = tenths % 10;
    if (tenths < 0) {
        g_nFoodTenthTonsExtra = 0;
        g_player.stock[GT_Food] = 0;
        if (!(g_gameFlags & GF_UnkTimePassingRapidly)) {
            struct1_setF(&g_struct1, "Captain, the men are starving.");
            --g_player.morale;
            ++g_player.weariness;
            WordWrap(32, 0);
            strcpy(NoticeText, g_strBuffer);
            g_transientMessageLife = 100;
            UnkPlaySound1(0, -1, -1, 0x3f, -1, -1, -1.0f);
            g_gameFlags |= GF_Unknown9;
        }
    } else {
        struct1_setF(&g_struct1,
                     monthsOfFood > 3 ? "@NUM months food." : "Captain, we only have food for @NUM months.",
                     monthsOfFood);
    }

    int carpenter = g_player.specialists & SP_Carpenter;
    int sailmaker = g_player.specialists & SP_Sailmaker;
    for (int i = 0; i < FLEET_SIZE; ++i) {
        if (carpenter) {
            g_ships[i].hullDamage -= g_ships[i].hullDamage / 4;
        }
        if (sailmaker) {
            g_ships[i].sailDamage -= g_ships[i].sailDamage / 4;
        }
    }

    // Four times in five, a delivery that has no ship takes effect on its own.
    for (int i = 0; i < s_deliveryMissionCount; ++i) {
        deliveryMission& delivery = g_deliveryMissions[i];
        if (delivery.type <= 0 || rand() % 5 == 0 || delivery.ship != -1) {
            continue;
        }
        int target = delivery.targetCity;
        switch (delivery.type) {
        case MT_DeliverImmigrants:
            AddLogEvent(LE_ImmigrantsFlockingToCity, target, 0, 0);
            g_cityStats[target].populationLevel += 10;
            break;
        case MT_DeliverMedicineMan:
            AddLogEvent(LE_MalariaStruckCity, target, 0, 0);
            g_cityStats[target].populationLevel -= (unsigned char)g_cityStats[target].populationLevel / 3;
            break;
        case MT_DeliverNewGovernor:
            AddLogEvent(LE_NewGovernorOutcome, target, 0, 0);
            g_cityStats[target].wealthLevel += (200 - g_cityStats[target].wealthLevel) / 3;
            g_cities[target].playerFavor = 0;
            break;
        case MT_PiratesAttackTown:
            AddLogEvent(LE_PiratesAttackedCity, target, 0, 0);
            g_cityStats[target].wealthLevel -= g_cityStats[target].wealthLevel / 2;
            break;
        case MT_DeliverSeedlings:
            AddLogEvent(LE_HealthySugarCrop, target, 0, 0);
            g_cityStats[target].wealthLevel -= g_cityStats[target].wealthLevel / 3;
            break;
        }
        delivery.type = -1;
    }

    // Three random cities near the player move their opinion of him one step towards neutral.
    for (int n = 3; n != 0; --n) {
        int tries = 0;
        int cityIndex;
        for (;;) {
            cityIndex = rand() % MAJOR_CITY_COUNT;
            if (++tries < s_nearbyCityTries
                && GetRoughDistanceFromComponents(g_playerXPosLo - g_cityStats[cityIndex].xPosLo,
                                                  g_playerYPosLo - g_cityStats[cityIndex].yPosLo)
                       > s_nearbyCityDistance) {
                continue;
            }
            if (!(g_cityStats[cityIndex].flags & (CF_Invisible | CF_UnkIgnored))) {
                break;
            }
        }
        short favor = g_cities[cityIndex].playerFavor;
        short step;
        if (favor > 0) {
            step = 1;
        } else {
            step = (favor >= 0) - 1;
        }
        g_cities[cityIndex].playerFavor = favor - step;
        g_cityStats[cityIndex].flags = (eCityFlags)(g_cityStats[cityIndex].flags & ~(CF_DetailsKnown | CF_Unknown7));
    }

    for (int i = 1; i < s_topPirateCount; ++i) {
        if (g_topPirates[i].goldPlundered != 0) {
            while (rand() % 13 > i + 1) {
                ++g_topPirates[i].shipsCaptured;
                g_topPirates[i].goldPlundered += rand() % 1000;
            }
        }
    }

    UpdateAllCityAveragesAndGoodStatsAndReduceAnger(kTick != 0 ? 0 : -1);

    for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
        if (rand() % 2 == 0) {
            g_cityStats[i].flags = (eCityFlags)(g_cityStats[i].flags & ~CF_UnkHoldsGrudgeSpawedPirateHunter);
        }
        g_cityStats[i].flags = (eCityFlags)(g_cityStats[i].flags & ~CF_UnkRecentNews);
    }

    for (int i = 0; i < CITY_COUNT; ++i) {
        int odds;
        switch (g_cityStats[i].type) {
        case s_locTypeIndianVillage:
            odds = 12 / (g_player.specialItems[IT_IndianArtifact] + 1) + g_difficulty;
            break;
        case s_locTypeMission:
            odds = 12 / (g_player.specialItems[IT_JesuitArtifact] + 1) + g_difficulty;
            break;
        default:
            odds = g_difficulty + 6;
            break;
        }
        if (rand1(odds) == 0) {
            g_cityStats[i].flags = (eCityFlags)(g_cityStats[i].flags & ~CF_VisitedRecently);
        }
        if (rand1(g_difficulty + 4) == 0) {
            g_cityStats[i].flags = (eCityFlags)(g_cityStats[i].flags & ~CF_VisitedRecently);
        }
    }

    // Two European nations may change their relation: neutral nations go to war, or sign a treaty when
    // between them they already fight four wars; nations at war make a truce when both fight more than one;
    // a treaty is cancelled.
    int a = rand() % s_europeanNationCount;
    int b = rand() % s_europeanNationCount;
    if (a != b && rand() % 3 == 0) {
        int warsA = 0;
        int warsB = 0;
        for (int j = 0; j < s_europeanNationCount; ++j) {
            if (g_warPeace[a * s_nationStride + j] == WP_War) {
                ++warsA;
            }
            if (g_warPeace[b * s_nationStride + j] == WP_War) {
                ++warsB;
            }
        }
        int pair = b << 4 | a;
        eWarPeace relation = g_warPeace[a * s_nationStride + b];
        if (relation == WP_PeaceTreaty) {
            AddLogEvent(LE_PeaceTreatyCanceled, pair, 0, 0);
            g_warPeace[b * s_nationStride + a] = WP_Neutral;
            g_warPeace[a * s_nationStride + b] = WP_Neutral;
        } else if (relation == WP_Neutral) {
            if (warsA + warsB >= 4) {
                AddLogEvent(LE_PeaceTreatySigned, pair, 0, 0);
                g_warPeace[b * s_nationStride + a] = WP_PeaceTreaty;
                g_warPeace[a * s_nationStride + b] = WP_PeaceTreaty;
            } else {
                AddLogEvent(LE_WarDeclared, pair, 0, 0);
                g_warPeace[b * s_nationStride + a] = WP_War;
                g_warPeace[a * s_nationStride + b] = WP_War;
            }
        } else if (relation == WP_War && warsA > 1 && warsB > 1) {
            AddLogEvent(LE_TruceDeclared, pair, 0, 0);
            g_warPeace[b * s_nationStride + a] = WP_Neutral;
            g_warPeace[a * s_nationStride + b] = WP_Neutral;
        }
    }
}

// Map limits, in medium units (s_hiPerMed high units each).
static const int s_seaCornerXMed = 215000;
static const int s_seaCornerYMed = 270000;
static const int s_seaEdgeXMed = 451200;
static const int s_seaNotchXMed = 437300;
static const int s_seaNotchYMed = 34680;
static const int s_landMinMed = 15000;
static const int s_landMaxXMed = 437300;
static const int s_landMaxYMed = 280000;

static int ClampInt(int value, int lo, int hi)
{
    return __min(__max(value, lo), hi);
}

bool CheckIfOffTheMap(int xPosMed, int yPosMed, bool bForceLandingParty, bool bTurnAroundAndNotifyUser,
                      bool bInLandingParty)
{
    if (!bForceLandingParty) {
        bInLandingParty = (g_gameFlags & GF_InLandingParty) != 0;
    }
    if (!bInLandingParty) {
        ship& flagship = g_ships[0];
        if (yPosMed > s_seaCornerYMed && xPosMed > s_seaCornerXMed) {
            if (bTurnAroundAndNotifyUser) {
                flagship.heading = s_headingHalfTurn;
                if (abs(s_seaCornerXMed * s_hiPerMed - flagship.xPosHi)
                    < abs(s_seaCornerYMed * s_hiPerMed - flagship.yPosHi)) {
                    flagship.xPosHi = xPosMed * s_hiPerMed;
                    if (flagship.xPosHi >= s_seaCornerXMed * s_hiPerMed) {
                        flagship.xPosHi = s_seaCornerXMed * s_hiPerMed;
                    }
                } else {
                    flagship.yPosHi = yPosMed * s_hiPerMed;
                    if (flagship.yPosHi >= s_seaCornerYMed * s_hiPerMed) {
                        flagship.yPosHi = s_seaCornerYMed * s_hiPerMed;
                    }
                }
            }
        } else if (xPosMed > s_seaEdgeXMed) {
            if (bTurnAroundAndNotifyUser) {
                flagship.xPosHi = xPosMed * s_hiPerMed;
                flagship.heading = s_headingThreeQuarterTurn;
                if (flagship.xPosHi >= s_seaEdgeXMed * s_hiPerMed) {
                    flagship.xPosHi = s_seaEdgeXMed * s_hiPerMed;
                }
            }
        } else if (xPosMed > s_seaNotchXMed && yPosMed < s_seaNotchYMed) {
            if (bTurnAroundAndNotifyUser) {
                if (abs(s_seaNotchXMed * s_hiPerMed - flagship.xPosHi)
                    < abs(s_seaNotchYMed * s_hiPerMed - flagship.yPosHi)) {
                    flagship.xPosHi = xPosMed * s_hiPerMed;
                    if (flagship.xPosHi >= s_seaNotchXMed * s_hiPerMed) {
                        flagship.xPosHi = s_seaNotchXMed * s_hiPerMed;
                    }
                    flagship.heading = s_headingThreeQuarterTurn;
                } else {
                    flagship.yPosHi = yPosMed * s_hiPerMed;
                    if (flagship.yPosHi <= s_seaNotchYMed * s_hiPerMed) {
                        flagship.yPosHi = s_seaNotchYMed * s_hiPerMed;
                    }
                    flagship.heading = 0;
                }
            }
        } else {
            return false;
        }
        if (bTurnAroundAndNotifyUser) {
            struct1_setF(&g_struct1, "You have strayed too far from the action. You turn around and set sail for "
                                     "the heart of the Caribbean!\n");
            WordWrap(48, 0);
            UnkShowMsgOrAskPlayer(g_windowWidth2 / 6, g_windowHeight2 / 16, "SNAP", 0, (unsigned long)-1, 0, 0, -1, 0,
                                  0);
        }
        return true;
    }

    if (yPosMed >= s_landMinMed && xPosMed >= s_landMinMed && yPosMed <= s_landMaxYMed && xPosMed <= s_landMaxXMed) {
        return false;
    }
    if (bTurnAroundAndNotifyUser) {
        for (int i = 0; i < s_landingPartySize; ++i) {
            g_landingParty.unkXPosHi[i] =
                ClampInt(g_landingParty.unkXPosHi[i], s_landMinMed * s_hiPerMed, s_landMaxXMed * s_hiPerMed);
            g_landingParty.unkYPosHi[i] =
                ClampInt(g_landingParty.unkYPosHi[i], s_landMinMed * s_hiPerMed, s_landMaxYMed * s_hiPerMed);
            g_landingParty.field_80[i] += s_headingHalfTurn;
            g_landingParty.field_E0[i] = g_landingParty.unkXPosHi[i];
            g_landingParty.field_100[i] = g_landingParty.unkYPosHi[i];
            g_landingParty.field_A0[i] = 0;
        }
        FUN_004a2d50(0.0, g_unkLandingPartyObjects[g_landingParty.field_0[0]], -1);
    }
    if (bTurnAroundAndNotifyUser) {
        struct1_setF(&g_struct1,
                     "You have strayed too far from the action. You turn around and walk further inland.\n");
        WordWrap(48, 0);
        UnkShowMsgOrAskPlayer(g_windowWidth2 / 6, g_windowHeight2 / 16, "SNAP", 0, (unsigned long)-1, 0, 0, -1, 0, 0);
    }
    return true;
}
