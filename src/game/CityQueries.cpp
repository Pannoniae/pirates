#include "game/CityQueries.h"

#include <stdlib.h>
#include <string.h>

#include "audio/AudioControl.h"
#include "battle/BattleReset.h"
#include "battle/BattleSetup.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "game/CrewAllocation.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/SaveGame.h"
#include "game/ShipSpawn.h"
#include "quest/Missions.h"
#include "render/HudDraw.h"
#include "render/SceneLighting.h"
#include "sailing/MoveShip.h"
#include "sailing/OverworldHud.h"
#include "scene/MaroonAndPrison.h"
#include "scene/PirateCaptainEncounter.h"
#include "scene/PlunderScene.h"
#include "town/TownGossip.h"
#include "town/TownScene.h"
#include "ui/MessageBox.h"

// TODO(u042): globals and a type that game/GameGlobals.h does not have yet (listed in the u042 report).
// They move there when the lead takes them; nothing here defines them.
struct OverworldCamera {
    unsigned char unk0[8];
    void* pNode;  // NiAVObject*: the engine's headers do not compile beside game/GameTypes.h yet
    unsigned char unkC[32];
    float height;
};
extern cityStats g_cityStats[CITY_COUNT];
extern signed char g_nationWarshipTypes[6][5];
extern int g_screenId;
extern int g_screenDepth;
extern int g_screenStack[];
extern int g_bUnkShipBattleStarted;
extern int g_timeOfDay;
extern int g_unkBattleWindReset;
extern int g_bBattleActive;
extern char g_bUnkPirateHunterActive;
extern char g_bUnkHunterGoneCuePending;
extern char g_bUnkHunterGoneCueFlag;
extern char g_unkHunterGoneCue[];
extern int g_unkPendingMessageKind;
extern void* g_pssUnkPendingMessage;
extern int g_bUnkAfterShipBattle;
extern float g_unkMessageBoxAnchor;
extern int g_unkBadBattleOutcomeTimer;
extern int g_unkSpecialistChanceScale;
extern int g_unkCapturedPrices[7];
extern OverworldCamera* g_pOverworldCamera;
extern char g_noticeText[];

enum {
    CITY_FLAGS_UNREACHABLE = CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort,
    HUNTER_SPAWN_CITY_FLAGS = CF_Invisible | CF_UnkWithoutPort
};

static const stringp& CityName(int cityIndex)
{
    return g_cityNames[cityIndex];
}

static void PushScreenState(int screenId)
{
    g_screenStack[g_screenDepth] = g_screenId;
    g_screenDepth++;
    g_screenId = screenId;
}

static void PopScreenState()
{
    g_screenDepth--;
    g_screenId = g_screenStack[g_screenDepth];
}

static void ShowCenteredMessage()
{
    UnkShowMsgOrAskPlayer(g_windowWidth2 / 16, g_windowHeight2 / 16, aEmpty2, 0, (unsigned long)-1,
                          (void*)FUN_004862a0, 0, -1, 0, 0);
}

// The game's strings keep their length in a header in front of the characters.
static void AssignString(void** pssDest, const char* src)
{
    int length = (int)strlen(src);
    if (length < 0 || *pssDest == src) {
        return;
    }
    if (length == 0) {
        string* header = (string*)*pssDest - 1;
        if (header->length != 0) {
            *(char*)*pssDest = '\0';
            header->length = 0;
        }
    } else {
        string_setLength(pssDest, length);
        memmove(*pssDest, src, length);
        ((char*)*pssDest)[((string*)*pssDest - 1)->length] = '\0';
    }
}

// Sinking or damaging a nation's ship: that nation and its friends are offended, its enemies pleased.
static void ApplyAttackDiplomacy(int nation)
{
    logEntry& entry = g_eventLog[g_logEventCount - 1];
    if (g_difficulty != DIF_Apprentice) {
        g_player.favorWithNations[nation]--;
        if (g_player.favorWithNations[nation] > 0) {
            g_player.favorWithNations[nation]--;
        }
        entry.offended |= 1 << nation;
    }
    for (int other = 0; other < NAT_Pirate; other++) {
        eWarPeace relation = g_warPeace[other * 8 + nation];
        if (relation == WP_War) {
            g_player.favorWithNations[other]++;
            entry.pleased |= 1 << other;
        }
        if (relation == WP_PeaceTreaty && g_difficulty != DIF_Apprentice) {
            g_player.favorWithNations[other]--;
            entry.offended |= 1 << other;
        }
    }
}

static void PleaseNearestPirateHaven()
{
    int haven = GetClosestCityEx(g_playerXPosLo, g_playerYPosLo, NM_Pirate, 9999, ANY_CITY_TYPE,
                                 HUNTER_SPAWN_CITY_FLAGS);
    if (haven != -1) {
        AddCityFavorAndUpdateLog(haven, 1);
    }
}

static void RecordTopPirateDefeated(int topPirateIndex)
{
    topPirate& pirate = g_topPirates[topPirateIndex];
    pirate.goldPlundered = 0;
    AddLogEvent(LE_PlayerDefeatedTopPirate, topPirateIndex, 0, 0);
    g_mostRecentTopPirateDefeatedOrdinal = pirate.ordinal;
    g_mostRecentTopPirateDefeatedCountdown = 2;
    g_mostRecentTopPirateDefeated = topPirateIndex;
    if (pirate.flags & TPF_HasVillainQuest) {
        g_villainQuests[pirate.villainQuestIndex].type = 0;
    }
}

static void PassTimeAtSea(int shipIndex)
{
    g_gameFlags |= GF_UnkTimePassingRapidly;
    for (int i = 500; i != 0; i--) {
        MoveShip(shipIndex);
    }
    g_gameFlags &= ~GF_UnkTimePassingRapidly;
}

int GetOverallCityAnger(int cityIndex)
{
    return (g_cities[cityIndex].angerAtPlayer / 50 - g_player.favorWithNations[g_cityStats[cityIndex].nation])
        * (g_difficulty + 2) / 2;
}

void DoShipBattle(int shipIndex)
{
    FUN_004a2c20();
    if (g_ships[shipIndex].type == -1) {
        return;
    }
    struct1_setF(&g_struct1, "battle");
    SaveGame(g_strBuffer, 0, false);
    bool wasFlag6 = (g_gameFlags >> 6 & 1) != 0;
    g_bUnkShipBattleStarted = 1;
    int savedZoomLevel = g_unkZoomLevel;
    g_unkZoomLevel = 0;
    UnkResetDataBeforeShipBattle();
    int savedCameraHeight = (int)g_pOverworldCamera->height;
    int nearestCity = GetClosestCity(g_playerXPosLo, g_playerYPosLo, ALL_NATIONS, 9999, CITY_FLAGS_UNREACHABLE);
    g_ships[0].speed /= 2;
    short escorted = g_ships[shipIndex].escortEscorting;
    if (escorted < 0 && g_ships[-escorted].type != -1 && g_ships[-escorted].hullDamage < 100) {
        shipIndex = -escorted;
    }
    bool bRichPrize;
    if (shipIndex == -1) {
        bRichPrize = false;
    } else {
        bRichPrize = g_ships[shipIndex].stock.normal.gold / 500 >= 2;
    }
    g_gameFlags &= ~GF_Unknown15;
    FUN_004a29c0();
    PopScreenState();
    int outcome = CreateBattleShipsAndDoBattle(shipIndex);
    if (g_gameFlags & GF_InLandingParty) {
        PushScreenState(g_screenId | 0x20);
    } else {
        PushScreenState(g_screenId & ~0x20);
    }
    FUN_004a24b0();
    FUN_004af990(1);
    ship& enemy = g_ships[shipIndex];
    short missionIndex = enemy.missionIndex;
    int missionType = -1;
    if (missionIndex > 0) {
        missionType = g_missions[missionIndex].detailedType;
    }
    if (wasFlag6) {
        g_gameFlags |= GF_Unknown6;
    }
    g_unkZoomLevel = savedZoomLevel;
    PushScreenState(g_screenId | 0x20);

    switch (outcome) {
    case SBO_PlayerShipSunk:
        g_player.morale--;
        g_ships[0].sailDamage = 100;
        g_ships[0].hullDamage = 100;
        break;
    case SBO_MaroonedOrImprisoned:
        if (enemy.nation < NAT_Pirate) {
            int prison = GetClosestCity(g_playerXPosLo, g_playerYPosLo, 1 << enemy.nation, 9999,
                                        CITY_FLAGS_UNREACHABLE);
            if (prison == -1) {
                prison = GetClosestCity(g_playerXPosLo, g_playerYPosLo, ALL_NATIONS, 9999, CITY_FLAGS_UNREACHABLE);
            }
            struct1_setF(&g_struct1, "You are captured and locked away in the @CITYNAME prison.\n", CityName(prison));
            WordWrap(32, 0);
            FUN_004757c0(false);
            SpendTimeInPrison(prison);
            FUN_00475760(false);
        } else {
            struct1_setF(&g_struct1,
                         "You are captured and put ashore on a deserted island. Many months pass before you are "
                         "rescued by a passing pirate ship. ");
            struct1_appendF(&g_struct1, "The men elect you as captain.\n");
            UnkDisplayMessage1(36);
            FUN_004a3db0(1);
            UnkOnDesertIsland(shipIndex);
            g_gameFlags |= GF_UnkLostMostRecentShipBattle;
            FUN_004a3f10(1, g_gameFlags);
            PassTimeAtSea(shipIndex);
        }
        FUN_004add70(1200);
        g_timeOfDay = 1200;
        break;
    case SBO_SunkShip: {
        int nation = enemy.nation;
        enemy.speed = 0;
        AddLogEvent(LE_PlayerSunkShip, enemy.type | nation << 8, nearestCity, missionType);
        g_player.morale++;
        ApplyAttackDiplomacy(nation);
        if (enemy.nation != NAT_Pirate && enemy.maneuverability > 2) {
            PleaseNearestPirateHaven();
        }
        if (enemy.hullDamage > 200) {
            EndShipGroupMission(shipIndex, 0);
        }
        if (enemy.flags & SF_HasTopPirate) {
            SortTopPirates();
            RecordTopPirateDefeated(enemy.stock.topPirate.topPirateOwner);
        }
        goto checkPirateHunter;
    }
    case SBO_PlayerCapturedShip:
    case SBO_PlayerCapturedShip2: {
        g_hintFlags |= HF_UnkGaveAttackHint;
        if (missionIndex > 0) {
            HandleMissionOutcome(missionIndex, MS_ShipCaptured);
            if (g_gameFlags & GF_UnkLostMostRecentShipBattle) {
                break;
            }
        }
        UpdateCrewAndCargoAllocation(0, 1);
        UnkPlaySound1(0, -1, -1, 85, -1, -1, -1.0f);
        int specialist = shipIndex % 8;
        FUN_00485380(bRichPrize + 8, specialist, 0);
        short enemyCrew = enemy.crewCount;
        if ((rand1((g_player.specialists != 0) * 4 + 4) + 1 < enemyCrew * g_unkSpecialistChanceScale / 50
                 + enemy.maneuverability
             || (enemy.flags & SF_UnkHasSpecialist) || missionType == MT_DeliverImmigrants)
            && enemyCrew != 0) {
            int bit = 1 << specialist;
            if (!(g_player.specialists & bit) && enemy.nation != NAT_Indian) {
                struct1_setF(&g_struct1, "One of the @NATIONALITY crewman is a skilled @SPEC who can @SPECED. ",
                             enemy.nation, specialist, specialist);
                struct1_appendF(&g_struct1, "He is quickly persuaded to join our crew.\n");
                WordWrap(40, 0);
                g_unkMessageBoxAnchor = -0.5f;
                ShowCenteredMessage();
                g_player.specialists |= bit;
                AddLogEvent(LE_PlayerGotSpecialist, specialist, 0, 0);
            }
        } else {
            g_strBuffer[0] = '\0';
            if (CommentAboutNearbyVillainQuests(enemy.startingCity)
                || CommentAboutNearbyVillainQuests(enemy.destinationCity)) {
                WordWrap(44, 0);
                ShowCenteredMessage();
            }
        }
        int volunteers;
        if (enemy.nation == NAT_Indian) {
            volunteers = 0;
        } else {
            int crew = enemy.crewCount;
            if (crew < 0) {
                crew = 0;
            } else if (crew > 50) {
                crew = 50;
            }
            volunteers = rand1(GetCrewHappiness() * (4 - g_difficulty) * crew / 16);
        }
        int space = GetCrewSpaceAvailable();
        if (volunteers > space) {
            volunteers = space;
        }
        if (volunteers != 0 && volunteers >= g_player.crew / 10) {
            FUN_004867b0();
            FUN_00485380(bRichPrize + 10, -1, 0);
            struct1_setF(&g_struct1,
                         "Your courage has impressed the enemy; an eager group of @NUM sailors volunteer to join your "
                         "crew of @NUM.\n Welcome aboard lads.\n We've got enough men.\n",
                         volunteers, g_player.crew);
            WordWrap(40, 0);
            g_unkMessageBoxAnchor = -0.5f;
            if (UnkShowMsgOrAskPlayer(g_windowWidth2 / 16, g_windowHeight2 / 16, aEmpty2, 0, (unsigned long)-1,
                                      (void*)FUN_004862a0, 0, -1, 0, 0) == 0) {
                g_player.crew += volunteers;
                UpdateCrewAndCargoAllocation(0, 1);
            }
        }
        FUN_004867b0();
        bool bKept = CaptureShip(shipIndex);
        for (int i = 0; i < 7; i++) {
            g_unkCapturedPrices[i] = 0;
        }
        enemy.hullDamage = 999;
        const short* cargo = &enemy.stock.normal.gold;
        for (int i = 0; i < 7; i++) {
            g_unkCapturedStock[i] = cargo[i];
        }
        if (enemy.flags & SF_HasTopPirate) {
            g_unkCapturedStock[0] = (g_topPirates[enemy.stock.topPirate.topPirateOwner].goldPlundered / 1000 + 1) * 100;
        }
        g_unkCapturedStock[6] = enemy.cannon;
        int fleetSize = g_player.nShips;
        if (bKept) {
            fleetSize--;
        }
        ShowCapturedLootScreen(1, g_unkCapturedStock, g_unkCapturedPrices, g_windowHeight2 / 8, -1, fleetSize, bKept);
        UpdateCrewAndCargoAllocation(0, 1);
        short nation = enemy.nation;
        AddLogEvent(LE_PlayerCapturedShip + (enemy.hullDamage != 999), enemy.type | nation << 8, nearestCity,
                    missionType);
        int homeCity = enemy.startingCity;
        if (nation == g_cityStats[homeCity].nation) {
            g_cities[homeCity].playerFavor--;
            g_cities[homeCity].angerAtPlayer += 100;
        }
        int city = GetClosestCity(g_playerXPosLo, g_playerYPosLo, ALL_NATIONS, 57, CITY_FLAGS_UNREACHABLE);
        if (city != -1) {
            if ((enemy.career == CAR_Smuggler && g_cityStats[city].nation != nation)
                || missionType == MT_DefeatRaymondo) {
                AdjustFavorAfterAttack(enemy.maneuverability <= 2 || nation == NAT_Pirate ? 1 : 2, 0,
                                       (eNation)nation);
            } else {
                AdjustFavorAfterAttack(enemy.maneuverability <= 2 || nation == NAT_Pirate ? 1 : 2, 1,
                                       (eNation)nation);
            }
        }
        if (nation != NAT_Pirate && enemy.maneuverability > 2) {
            PleaseNearestPirateHaven();
        }
        if (city != -1) {
            char cityNation = g_cityStats[city].nation;
            if ((city != homeCity && nation == cityNation) || g_warPeace[nation * 8 + cityNation] == WP_PeaceTreaty
                || (city == enemy.destinationCity && enemy.career == CAR_NothingSpecial)) {
                g_cities[city].playerFavor--;
                g_cities[city].angerAtPlayer += 100;
            }
            if (city == enemy.startingCity || city == enemy.destinationCity) {
                g_cityStats[city].wealthLevel -= g_cityStats[city].wealthLevel / 8;
            }
            if (nation == cityNation || g_warPeace[nation * 8 + cityNation] == WP_PeaceTreaty
                || (city == enemy.destinationCity && enemy.career == CAR_NothingSpecial
                    && g_warPeace[nation * 8 + cityNation] != WP_War)) {
                int reach = GetOverallCityAnger(city) / 2;
                if (GetRoughDistanceToCity(city, 0) <= reach && g_difficulty != DIF_Apprentice
                    && !(g_cityStats[city].flags & CF_UnkHoldsGrudgeSpawedPirateHunter)) {
                    short hunter = g_cities[city].unkShipIndex;
                    if (hunter > 0) {
                        g_ships[hunter].flags = (eShipFlags)(g_ships[hunter].flags & ~SF_UnkReturningToStartCity);
                    } else {
                        int fleet = cityNation;
                        if (fleet < 0) {
                            fleet = 0;
                        } else if (fleet > 4) {
                            fleet = 4;
                        }
                        int strength = (g_cities[city].angerAtPlayer + g_cityStats[city].wealthLevel) / 150;
                        int minStrength = g_player.favorWithNations[cityNation] / -10;
                        if (strength < minStrength) {
                            strength = minStrength;
                        }
                        if (strength > 3) {
                            strength = 3;
                        }
                        int pick = rand1(strength + 1);
                        if (pick < 0) {
                            pick = 0;
                        } else if (pick > 4) {
                            pick = 4;
                        }
                        int hunterShip = SpawnShip(city, (eShipType)g_nationWarshipTypes[fleet][pick]);
                        int skill = 2 - g_player.favorWithNations[g_cityStats[city].nation] / 5;
                        g_ships[hunterShip].career = CAR_PirateHunter;
                        if (skill < 2) {
                            skill = 2;
                        } else if (skill > 4) {
                            skill = 4;
                        }
                        g_cities[city].unkShipIndex = (short)hunterShip;
                        g_ships[hunterShip].maneuverability = (short)skill;
                        g_cityStats[city].flags =
                            (eCityFlags)(g_cityStats[city].flags | CF_UnkHoldsGrudgeSpawedPirateHunter);
                        AddLogEvent(LE_PirateHunterFromCity, city, 0, 0);
                    }
                }
            }
        }
        for (int i = 8; i < 256; i++) {
            ship& other = g_ships[i];
            if (other.type == -1 || other.hullDamage > 50 || other.sailDamage > 50 || other.nation != enemy.nation) {
                continue;
            }
            short otherEscort = other.escortEscorting;
            if (-otherEscort == shipIndex || (other.career != CAR_Raider && other.career != CAR_Escort)
                || enemy.career == CAR_PirateHunter) {
                continue;
            }
            int distance = GetRoughDistanceFromComponents(other.yPosHi - g_ships[0].yPosHi,
                                                          other.xPosHi - g_ships[0].xPosHi);
            if (distance * 2 / 1000 / 10 / gc_unkDistDivisor >= 300) {
                continue;
            }
            other.career = CAR_PirateHunter;
            if (otherEscort < 0) {
                g_ships[-otherEscort].escortEscorting = 0;
                other.flags = (eShipFlags)(other.flags & ~SF_UnkIsEscort);
                other.escortEscorting = 0;
                int home = GetClosestCity(g_playerXPosLo, g_playerYPosLo, 1 << other.nation, 9999,
                                          CITY_FLAGS_UNREACHABLE);
                if (home != -1) {
                    other.startingCity = (short)home;
                }
            }
            if (other.flags & SF_UnkTreasureFleet) {
                g_ships[i].flags = (eShipFlags)(g_ships[i].flags & ~SF_UnkTreasureFleet);
                break;
            }
        }
        if (enemy.flags & SF_HasTopPirate) {
            SortTopPirates();
            int topPirateIndex = enemy.stock.topPirate.topPirateOwner;
            g_topPirates[topPirateIndex].goldPlundered = 0;
            AddLogEvent(LE_PlayerDefeatedTopPirate, topPirateIndex, 0, 0);
            AdjustFavorAfterAttack(2, 1, NAT_Pirate);
            g_mostRecentTopPirateDefeatedOrdinal = g_topPirates[topPirateIndex].ordinal;
            g_mostRecentTopPirateDefeatedCountdown = 2;
            g_mostRecentTopPirateDefeated = topPirateIndex;
            if (g_topPirates[topPirateIndex].flags & TPF_HasVillainQuest) {
                g_villainQuests[g_topPirates[topPirateIndex].villainQuestIndex].type = 0;
            }
        }
        g_player.morale++;
        g_topPirates[0].shipsCaptured++;
    }
    checkPirateHunter:
        if (g_bUnkPirateHunterActive && FindActivePirateHunter() == -1) {
            g_bUnkHunterGoneCuePending = 1;
            g_bUnkHunterGoneCueFlag = 0;
        }
        break;
    case SBO_Draw:
        if (enemy.sailDamage != 0 || enemy.hullDamage != 0) {
            int nation = enemy.nation;
            AddLogEvent(LE_PlayerAttackedShip, enemy.type | nation << 8, nearestCity, 0);
            ApplyAttackDiplomacy(nation);
        }
        if (!(enemy.flags & (SF_HasTopPirate | SF_UnkMission1)) && missionIndex <= 0) {
            EndShipGroupMission(shipIndex, 1);
        } else {
            PassTimeAtSea(shipIndex);
        }
        break;
    case SBO_UnkBadOutcome:
        FUN_0045c270(1);
        g_player.morale--;
        g_unkBadBattleOutcomeTimer = 20;
        return;
    }

    g_strBuffer[0] = '\0';
    for (int nation = 0; nation < NAT_Pirate; nation++) {
        if (g_difficulty != DIF_Apprentice || (unsigned char)g_player.promotions[nation] >= R_Captain) {
            continue;
        }
        int hint = HF_GaveSpanishPromotionHint << nation;
        if (g_hintFlags & hint) {
            continue;
        }
        int city = GetClosestCity(g_playerXPosLo, g_playerYPosLo, 1 << nation, 9999, CITY_FLAGS_UNREACHABLE);
        if (city == -1
            || g_cities[city].playerFavor - g_player.promotions[g_cityStats[city].nation]
                       + g_player.favorWithNations[nation] - 2 < 0) {
            continue;
        }
        if (g_strBuffer[0] == '\0') {
            struct1_appendF(&g_struct1, "News of your victory spreads quickly...\n\n");
        }
        struct1_appendF(&g_struct1,
                        "The @NATIONALITY Governor of @CITYNAME may be inclined to give you a promotion the next time "
                        "you're in town. \n",
                        nation, CityName(city));
        g_hintFlags |= hint;
    }
    if (g_strBuffer[0] != '\0') {
        WordWrap(40, 0);
        g_unkPendingMessageKind = 3;
        AssignString(&g_pssUnkPendingMessage, g_strBuffer);
    }
    PopScreenState();
    if (g_timeOfDay > 1200) {
        g_timeOfDay = 2400 - g_timeOfDay;
    }
    g_gameFlags &= ~GF_UnkLostMostRecentShipBattle;
    g_ships[0].speed = 0;
    g_bBattleActive = 0;
    g_defaultWindFromHeading = 0x40000000;
    g_unkBattleWindReset = -1;
    float cameraHeight = (float)savedCameraHeight;
    if (cameraHeight != g_pOverworldCamera->height) {
        g_pOverworldCamera->height = cameraHeight;
        // TODO(u042): not transcribed from 5f9b8: the node's local translation gets z = cameraHeight (x and y
        // kept), then pNode->Update(0.0f, false). Needs NiAVObject, whose headers clash with game/GameTypes.h.
    }
    UpdateCrewAndCargoAllocation(0, 1);
    FUN_00488e50(41, 0x3f800000);
    if (g_bUnkHunterGoneCuePending) {
        UnkPlaySound1((int)g_unkHunterGoneCue, -1, -1, 104, -1, -1, -1.0f);
        g_bUnkHunterGoneCuePending = 0;
    }
    g_bUnkAfterShipBattle = 1;
}

int CalculateWindSpeed(int xPosHi, int yPosHi, int bSetGlobalWind)
{
    int xPosMed = xPosHi / 1000;
    int yPosMed = yPosHi / 1000;
    int nearest = 0xffff;
    for (int storm = 0; storm < STORM_COUNT; storm++) {
        int distance = GetRoughDistanceFromComponents(yPosMed - g_unkStormYMed[storm],
                                                      xPosMed - g_unkStormXMed[storm]);
        // only the first storm is a real one
        if (storm != 0) {
            distance += 2000;
        }
        if (distance < nearest) {
            nearest = distance;
        }
    }
    int speed = 128000 / (nearest + 4000);
    if (bSetGlobalWind) {
        float level = (speed - 10.0f) * (1.0f / 6.0f);
        if (level < 0.0f) {
            level = 0.0f;
        } else if (level > 1.0f) {
            level = 1.0f;
        }
        // TODO(u042): not transcribed from 5fb69: when the audio system at 8ecd78 reports ready (vtable slot 6),
        // a wind sound command (0x64-byte audio event: 0x2e, 0x61, volume speed * speed * 60 - 11000, level,
        // the cue at 8c8240, "") is posted to the queue at 8e67b4 through FUN_004985e0 / FUN_004a14b0. Needs the
        // audio units' (u068, u071) event type.
        g_unkWindSpeed = speed;
    }
    return speed;
}

void ResetStormPositions()
{
    for (int storm = 0; storm < STORM_COUNT; storm++) {
        g_unkStormXMed[storm] = (rand() % 21 + g_playerXPosLo - 10) * 1000;
        g_unkStormYMed[storm] = (rand() % 21 + g_playerYPosLo - 10) * 1000;
        if (storm == 0) {
            g_unkStormXMed[0] = (g_playerXPosLo + 10) * 1000;
        }
    }
}

int GetCityAtPosition(int xPosLo, int yPosLo)
{
    for (int city = 0; city < CITY_COUNT; city++) {
        const cityStats& stats = g_cityStats[city];
        if (!(stats.flags & CF_Invisible) && stats.xPosLo == xPosLo && stats.yPosLo == yPosLo) {
            return city;
        }
    }
    return -1;
}

int GetClosestCity(int xPosLo, int yPosLo, int nationMask, int maxDistance, int unwantedFlags)
{
    int closest = -1;
    int count = nationMask == NM_Pirate ? CITY_COUNT : MAJOR_CITY_COUNT;
    for (int city = 0; city < count; city++) {
        const cityStats& stats = g_cityStats[city];
        if ((nationMask & 1 << stats.nation) && !(stats.flags & unwantedFlags)) {
            int distance = GetRoughDistanceFromComponents(stats.yPosLo - yPosLo, stats.xPosLo - xPosLo);
            if (distance < maxDistance) {
                maxDistance = distance;
                closest = city;
            }
        }
    }
    return closest;
}

int GetClosestCityMed(int xPosMed, int yPosMed, int nationMask, int maxDistance, int unwantedFlags)
{
    int closest = -1;
    for (int city = 0; city < CITY_COUNT; city++) {
        const cityStats& stats = g_cityStats[city];
        if ((nationMask & 1 << stats.nation) && !(stats.flags & unwantedFlags)) {
            const cityLocation& location = g_cityLocations[city];
            int distance = GetRoughDistanceFromComponents(location.unkYPosMed - yPosMed,
                                                          location.unkXPosMed - xPosMed);
            if (distance < maxDistance) {
                maxDistance = distance;
                closest = city;
            }
        }
    }
    return closest;
}

int GetClosestCityEx(int xPosLo, int yPosLo, int nationMask, int maxDistance, int typeFilter, int unwantedFlags)
{
    int closest = -1;
    for (int city = 0; city < CITY_COUNT; city++) {
        const cityStats& stats = g_cityStats[city];
        if ((nationMask & 1 << stats.nation) && (typeFilter == ANY_CITY_TYPE || stats.type == typeFilter)
            && !(stats.flags & unwantedFlags)) {
            int distance = GetRoughDistanceFromComponents(stats.yPosLo - yPosLo, stats.xPosLo - xPosLo);
            if (distance < maxDistance) {
                maxDistance = distance;
                closest = city;
            }
        }
    }
    return closest;
}

void ShowTransientPopupMessage()
{
    WordWrap(32, 0);
    strcpy(g_noticeText, g_strBuffer);
    g_transientMessageLife = 100;
}
