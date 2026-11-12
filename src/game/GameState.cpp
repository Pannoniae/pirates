#include "game/GameState.h"

#include <stdlib.h>
#include <string.h>

#include "audio/AudioControl.h"
#include "audio/TimeOfDayAudio.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "duel/Duel.h"
#include "game/CityEconomy.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/NameTables.h"
#include "game/SaveGame.h"
#include "game/ShipSpawn.h"
#include "land/LandBattleInput.h"
#include "render/EffectManager.h"
#include "render/Wake.h"
#include "scene/MaroonAndPrison.h"
#include "scene/PlunderScene.h"
#include "sneak/SneakAroundTown.h"
#include "town/MerchantAndLoot.h"
#include "town/Tavern.h"
#include "town/TownLeaders.h"
#include "town/TownScene.h"
#include "town/TradeScreen.h"
#include "ui/MessageBox.h"

// Globals this unit uses that game/GameGlobals.h does not declare yet (listed in the unit's report).
class NiCamera;
struct UnkCameraController {
    unsigned char unk0[0x5c];
    int unkMode;
};
extern int kTick;
extern int ScreenId;
extern int ScreenDepth;
extern int g_screenStack[100];
extern unsigned char g_landCountMap[135366];
extern cityStats g_cityStats[CITY_COUNT];
extern void* g_shipWakes[256];
extern short g_shipWakeAges[256];
extern char g_unkSneakDestination;
extern int g_unkTownSceneArg;
extern UnkCameraController* g_pUnkCameraController;
extern NiCamera* g_pCamera;
extern int g_framesToSkip;
extern int g_unkHudModelVariant;
extern int g_unkHudModels[];
extern int g_unkHudModelOffsetX;
extern int g_unkHudModelOffsetY;

static const int s_mapHeight = 293;     // map cells are indexed x * s_mapHeight + y

static int RandomBelow(int n) {
    return n > 0 ? rand() % n : 0;
}

static void PopScreenId() {
    --ScreenDepth;
    ScreenId = g_screenStack[ScreenDepth];
}

static void ResetShipWake(int shipIndex) {
    void* wake = g_shipWakes[shipIndex];
    if (wake != 0) {
        FUN_004e1470(reinterpret_cast<int>(wake));
        operator delete(wake);
        g_shipWakes[shipIndex] = 0;
    }
    ++g_shipWakeAges[shipIndex];
}

// The game's string assignment, inlined where it is used: pssStr points at the characters and the string's
// header (capacity, length) sits just before them.
static __forceinline void AssignShipName(stringp& dst, const stringp& src) {
    const char* text = reinterpret_cast<const char*>(src.pssStr);
    if (text != 0) {
        int length = (int)strlen(text);
        if (length >= 0 && src.pssStr != dst.pssStr) {
            if (length == 0) {
                if (dst.pssStr[-1].length != 0) {
                    *reinterpret_cast<char*>(dst.pssStr) = 0;
                    dst.pssStr[-1].length = 0;
                }
            } else {
                string_setLength(reinterpret_cast<void**>(&dst.pssStr), length);
                memmove(dst.pssStr, text, length);
                reinterpret_cast<char*>(dst.pssStr)[dst.pssStr[-1].length] = 0;
            }
        }
    }
    dst.field_0 = src.field_0;
    dst.field_4 = src.field_4;
}

void InitializeGameData() {
    g_elapsedGameTicks = 0;
    kTick = 0;
    g_logEventCount = 0;
    memset(g_warPeace, 0, sizeof(g_warPeace));

    int a, b;
    do {
        a = rand() % 4;
        b = rand() % 4;
    } while (a == b);
    if (g_difficulty != 0) {
        g_warPeace[a + b * 8] = WP_PeaceTreaty;
        g_warPeace[b + a * 8] = WP_PeaceTreaty;
    }
    // Pirates and Indians are at war with the four crowns; each crown starts at war with one other, more
    // often than not with Spain.
    for (int nation = 0; nation < 4; ++nation) {
        do {
            a = RandomBelow(rand() % 2 ? 1 : 4);
            b = rand() % 4;
        } while (a == b);
        if (g_warPeace[b + a * 8] != WP_War) {
            g_warPeace[a + b * 8] = WP_War;
            g_warPeace[b + a * 8] = WP_War;
        }
        g_warPeace[NAT_Pirate * 8 + nation] = WP_War;
        g_warPeace[NAT_Indian * 8 + nation] = WP_War;
        g_warPeace[nation * 8 + NAT_Pirate] = WP_War;
        g_warPeace[nation * 8 + NAT_Indian] = WP_War;
    }

    memset(g_cities, 0, sizeof(g_cities));
    memset(g_unkCityTimes, 0, sizeof(g_unkCityTimes));
    memset(g_ships, 0, sizeof(g_ships));
    for (ship* s = g_ships; s < g_ships + 256; ++s) {
        s->type = -1;
    }
    LoadShipNames();
    LoadCityNames();
    LoadPirateNames();
    NamePlayerShipsRevenge();

    for (city* c = g_cities; c < g_cities + MAJOR_CITY_COUNT; ++c) {
        int beauty = rand() % 3;
        c->escortOrAttackMission = -1;
        c->unkMissionIndex = -1;
        c->daughterBeauty = beauty;
    }
    for (int i = 0; i < CITY_COUNT; ++i) {
        city& c = g_cities[i];
        cityStats& stats = g_cityStats[i];
        cityLocation& loc = g_cityLocations[i];
        memset(&c.field_54, 0xff, sizeof(c.field_54) + sizeof(c.gap56));
        if ((unsigned char)stats.populationLevel < 5) {
            stats.populationLevel = 5;
        }
        int population = (unsigned char)stats.populationLevel;
        stats.populationLevel = (char)(((unsigned char)stats.populationLevel + 1) / 2 + RandomBelow(population));
        int wealth = stats.wealthLevel;
        int swing = wealth < 100 ? wealth : 200 - wealth;
        stats.wealthLevel += RandomBelow(swing * 2) - swing;
        stats.garrisonLevel = (char)(RandomBelow(stats.wealthLevel / 5 + (unsigned char)stats.populationLevel) + 1);
        if (stats.nation == NAT_Spanish || stats.nation == NAT_Dutch) {
            c.sophistication = (short)stats.wealthLevel;
        } else {
            c.sophistication = (short)(stats.wealthLevel / 2);
        }
        short dir;
        if (i < MAJOR_CITY_COUNT) {
            dir = (short)(((loc.pierDirection16[3] + 16) >> 5) & 7);
        } else {
            dir = (short)UnkGetDirection1(i);
            loc.pierDirection16[0] = 0;
            loc.pierDirection16[1] = 0;
            loc.pierDirection16[2] = 0;
            loc.pierDirection16[3] = (unsigned char)(dir * 32 - 16);
        }
        c.shipLaunchDirection = dir;
        g_landCountMap[(g_dirToXOffset[dir] + stats.xPosLo) * s_mapHeight + g_dirToYOffset[dir] + stats.yPosLo] = 0;
    }
    UpdateAllCityAveragesAndGoodStatsAndReduceAnger(1);

    memset(&g_topPirates[0], 0, sizeof(topPirate));
    for (int i = 1; i < 10; ++i) {
        topPirate& tp = g_topPirates[i];
        tp.flags = (eTopPirateFlags)0;
        tp.goldPlundered = (28000 / (i + 1) + rand() % 100 + 36000 - 4000 * i) * 2;
        tp.shipsCaptured = (short)(50 / (i + 1));
        tp.citiesRansacked = (short)(6 / (i + 1));
        tp.promotionsEarned = (short)(30 / (i + 2));
        tp.treasuresFound = (short)(12 / (i + 2));
        tp.ordinal = (short)i;
        tp.uniqueItems = (short)(30 / (i + 3));
        switch (i) {
            case 1:
                tp.shipType = ST_LargeFrigate;
                break;
            case 2:
                tp.shipType = ST_Frigate;
                break;
            case 3:
                tp.shipType = ST_BrigOfWar;
                break;
            case 4:
                tp.shipType = ST_Brig;
                break;
            case 5:
            case 6:
                tp.shipType = ST_Brigantine;
                break;
            case 7:
                tp.shipType = ST_RoyalSloop;
                break;
            case 8:
            case 9:
                tp.shipType = ST_SloopOfWar;
                break;
        }
    }
    memset(g_mapQuests, 0, sizeof(g_mapQuests));
    memset(&g_player, 0, sizeof(g_player));
    ResetPlayer(true, RP_PlayerLostEverything);
    g_player.topPirateOrdinalNoticed = 10;
    g_topPirates[0].ordinal = 10;
    for (int i = 1; i < 10; ++i) {
        topPirate& tp = g_topPirates[i];
        if (tp.goldPlundered == 0) {
            continue;
        }
        short shipIndex = (short)CreateVillainShip(tp.baseCity, tp.shipType);
        tp.shipIndex = shipIndex;
        ship& s = g_ships[shipIndex];
        s.nameIndex = (short)i;
        if (i == 1) {
            s.nameIndex = 28;
        } else if (i == 3) {
            s.nameIndex = 1;
        } else if (i == 5) {
            s.nameIndex = 30;
        }
        s.stock.topPirate.topPirateOwner = (short)i;
        s.stock.topPirate.gold = (short)(rand() % 100 + tp.goldPlundered / 10);
        s.flags = (eShipFlags)(s.flags | SF_HasTopPirate | SF_UnkMission1);
        for (int k = 0; k <= i; ++k) {
            s.upgrades &= ~(1 << rand() % 8);
        }
    }
}

int GetDayOfMonth(int ticks) {
    int year = g_eraStartYear + g_elapsedYears;
    bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    int month = ticks / TICKS_PER_MONTH % 12;
    int days = g_daysPerMonth[month];
    if (leapYear && month == 1) {
        ++days;
    }
    return ticks % TICKS_PER_MONTH * days / TICKS_PER_MONTH + 1;
}

int GetCrewHappiness() {
    int n = g_player.weariness - 4 + g_difficulty;
    n = n * n / 4 - g_player.specialItems[7] * 4;
    if (n < 1) {
        n = 1;
    } else if (n > 999) {
        n = 999;
    }
    int crew = g_player.crew + ((g_player.specialists & SP_Cook) ? 1 : 20);
    int level = (g_player.stock[GT_Gold] + 500) / crew / n;
    if (level < 0) {
        return 0;
    }
    if (level > 4) {
        level = 4;
    }
    return level;
}

// 0 (young) to 7; also sets the player's portrait age, 0 to 2.
int GetAgeLevel() {
    int level = g_elapsedYears * 2 / ((g_playerSkill == PS_Medicine) * 2 + 6 + g_player.specialItems[9]);
    if (level < 0) {
        level = 0;
    } else if (level > 7) {
        level = 7;
    }
    int aging = level / ((g_playerSkill == PS_Medicine) + 2);
    if (aging < 0) {
        g_player.aging = 0;
        return level;
    }
    if (aging > 2) {
        aging = 2;
    }
    g_player.aging = (char)aging;
    return level;
}

int GetAvailableCargoSpace(bool bIncludeLastShip) {
    int space = 0;
    int lastShipCargo = 0;
    for (int i = 0; i < FLEET_SIZE; ++i) {
        if (g_ships[i].type != -1) {
            space += g_shipTypes[g_ships[i].type].maxCargo;
            lastShipCargo = g_shipTypes[g_ships[i].type].maxCargo;
        }
    }
    space -= g_player.stock[GT_Food] + g_player.stock[GT_Luxuries] + g_player.stock[GT_Goods] +
             g_player.stock[GT_Spice] + g_player.stock[GT_Sugar] + g_player.stock[GT_Cannons];
    if (!bIncludeLastShip) {
        space -= lastShipCargo;
    }
    return space;
}

int GetCrewCapacity(bool bIncludeLastShip) {
    int capacity = 0;
    int lastShipCrew = 0;
    for (int i = 0; i < FLEET_SIZE; ++i) {
        if (g_ships[i].type != -1) {
            lastShipCrew = g_shipTypes[g_ships[i].type].maxCrew;
            capacity += lastShipCrew;
            if (g_ships[i].upgrades & SU_TripleHammocks) {
                capacity += lastShipCrew / 2;
            }
        }
    }
    if (!bIncludeLastShip) {
        capacity -= lastShipCrew;
    }
    return capacity;
}

// Adds g_ships[shipIndex] to the player's fleet; false when the fleet is full.
bool CaptureShip(int shipIndex) {
    for (int i = 0; i < FLEET_SIZE; ++i) {
        if (g_ships[i].type == -1) {
            ++g_player.nShips;
            ship& s = g_ships[i];
            s = g_ships[shipIndex];
            s.flags = (eShipFlags)(SF_UnkMission1 | SF_UnkMission2);
            s.career = 0;
            s.heading = g_ships[0].heading;
            s.escortEscorting = 0;
            s.unkBattlingShip = 0;
            s.maneuverability = 3;
            GetShipName(shipIndex);
            AssignShipName(g_playerShipNames[i], g_sTmpShipName);
            return true;
        }
    }
    UnkPlaySound1(0, -1, -1, 5, -1, -1, -1.0f);
    return false;
}

void RemoveShipFromFleet(int shipIndex) {
    if (shipIndex == 0 && g_player.nShips > 1) {
        int x = g_ships[0].xPosHi;
        g_ships[0].xPosHi = g_ships[1].xPosHi;
        g_ships[1].xPosHi = x;
        int y = g_ships[0].yPosHi;
        g_ships[0].yPosHi = g_ships[1].yPosHi;
        g_ships[1].yPosHi = y;
        int heading = g_ships[0].heading;
        g_ships[0].heading = g_ships[1].heading;
        g_ships[1].heading = heading;
    }
    stringp* names = g_playerShipNames;
    for (int i = shipIndex; i < FLEET_SIZE - 1; ++i) {
        g_ships[i] = g_ships[i + 1];
        ResetShipWake(i);
        AssignShipName(names[i], names[i + 1]);
    }
    ResetShipWake(3);
    --g_player.nShips;
    g_ships[FLEET_SIZE - 1].type = -1;
}

// Makes the fleet's ship shipIndex the flagship; the old flagship goes to the end of the fleet.
void MakeFlagship(int shipIndex) {
    stringp* names = g_playerShipNames;
    ship oldFlagship = g_ships[0];
    int nameField0 = names[0].field_0;
    int nameField4 = names[0].field_4;
    string* oldName;
    string_setS2(reinterpret_cast<void**>(&oldName), reinterpret_cast<void**>(&names[0].pssStr));
    g_ships[0].type = -1;
    CaptureShip(shipIndex);
    RemoveShipFromFleet(shipIndex);

    int last = g_player.nShips - 1;
    g_ships[last] = oldFlagship;
    string_set(reinterpret_cast<void**>(&names[last].pssStr), reinterpret_cast<char*>(oldName));
    names[last].field_0 = nameField0;
    names[last].field_4 = nameField4;
    ship& moved = g_ships[g_player.nShips - 1];
    int x = moved.xPosHi;
    moved.xPosHi = g_ships[0].xPosHi;
    g_ships[0].xPosHi = x;
    int y = moved.yPosHi;
    moved.yPosHi = g_ships[0].yPosHi;
    g_ships[0].yPosHi = y;
    int heading = moved.heading;
    moved.heading = g_ships[0].heading;
    g_ships[0].heading = heading;
    int speed = moved.speed;
    moved.speed = g_ships[0].speed;
    g_ships[0].speed = speed;
    ResetShipWake(0);
    ResetShipWake(g_player.nShips - 1);
    g_ships[g_player.nShips - 1].flags = (eShipFlags)(SF_UnkMission1 | SF_UnkMission2);

    string* header = oldName - 1;
    if (header != 0 && header != &g_emptysStr) {
        delete[] header;
    }
}

// Angers attackedNation (and, on harder levels, its allies) and pleases its enemies, noting both in the newest
// event log entry. Sacking a town costs the victim's favour twice while it is still positive.
void AdjustFavorAfterAttack(int favorPoints, int bAngerNations, eNation attackedNation) {
    logEntry& entry = g_eventLog[g_logEventCount - 1];
    if (bAngerNations != 0 && (g_difficulty != 0 || favorPoints > 1)) {
        g_player.favorWithNations[attackedNation] -= (short)favorPoints;
        if (g_player.favorWithNations[attackedNation] > 0) {
            g_player.favorWithNations[attackedNation] -= (short)favorPoints;
        }
        entry.offended |= 1 << attackedNation;
    }
    for (int nation = 0; nation < 4; ++nation) {
        eWarPeace relation = g_warPeace[attackedNation + nation * 8];
        if (relation == WP_War) {
            g_player.favorWithNations[nation] += (short)favorPoints;
            entry.pleased |= 1 << nation;
            if (favorPoints > 1) {
                entry.pleased |= 0x80;
            }
        }
        if (bAngerNations != 0 && relation == WP_PeaceTreaty && g_difficulty != 0) {
            g_player.favorWithNations[nation] -= (short)favorPoints;
            entry.offended |= 1 << nation;
        }
    }
}

void AddCityFavorAndUpdateLog(int cityIndex, int favorPoints) {
    g_cities[cityIndex].playerFavor += (short)favorPoints;
    char nation = g_cityStats[cityIndex].nation;
    g_player.favorWithNations[nation] += (short)favorPoints;
    logEntry& entry = g_eventLog[g_logEventCount - 1];
    if (entry.unkId == g_elapsedGameTicks) {
        entry.pleased |= 1 << nation;
        if (favorPoints > 1) {
            entry.pleased |= 0x80;
        }
    }
}

// Draws the plunder screen's coins: one stack for every 20 of shownGold's share of totalGold.
void DrawGoldPile(int shownGold, int totalGold, int x, int y) {
    float shownFraction = (float)shownGold / totalGold;
    int savedVariant = g_unkHudModelVariant;
    if (totalGold < 0) {
        totalGold = 0;
    } else if (totalGold > 1500) {
        totalGold = 1500;
    }
    int coins = (int)(totalGold * shownFraction);
    int spacing;
    while ((spacing = g_windowWidth2 * 28 / (totalGold + 2000)) == 0) {
        totalGold /= 2;
        coins /= 2;
    }
    int stacks = coins / 20;
    if (stacks > 0) {
        int stackHeight = totalGold / 2000 + 3;
        x -= totalGold / 20 * spacing / 2;
        g_unkHudModelVariant = 2;
        for (int i = 0; i < stacks; ++i) {
            g_unkHudModelVariant = (unsigned int)(g_unkHudModelVariant - 2) % 50 + 2;
            kHudModel(reinterpret_cast<int>(g_unkHudModels), (int)(x + g_unkHudModelOffsetX * 0.25f),
                      (int)(y - i * 5 % 8 * stackHeight - 12 + g_unkHudModelOffsetY * 0.25f), 50.0f, 0.0f);
            x += spacing;
        }
    }
    g_unkHudModelVariant = savedVariant;
}

void ShowCapturedLootScreen(int unkMode, int* capturedStock, int* itemPrices, int unused, int unkKind, int shipIndex,
                            bool unkFlag) {
    void* memory = operator new(sizeof(shopData));
    if (memory != 0) {
        shopData* screen = FUN_004dcf20(unkFlag, unkKind, static_cast<shopData*>(memory), unkMode, capturedStock,
                                        itemPrices, shipIndex);
        if (screen != 0) {
            FUN_004dd090(screen);
            operator delete(screen);
        }
    }
    g_framesToSkip = 1;
}

// Throws cargo overboard, one unit at a time in a fixed order of goods, until the fleet's holds suffice.
void DumpExtraCargo() {
    int dumpOrder[6] = {GT_Sugar, GT_Goods, GT_Spice, GT_Luxuries, GT_Food, GT_Cannons};
    while (GetAvailableCargoSpace(true) < 0) {
        for (int i = 0; i < 6; ++i) {
            if (g_player.stock[dumpOrder[i]] > 0) {
                --g_player.stock[dumpOrder[i]];
                break;
            }
        }
    }
}

// The player arrives at a town that fires on him, or at any town over land: leave, enter or sneak in, or attack.
// Returns 1 when the player enters the town openly or has sacked it, else 0.
int ApproachTown(int cityIndex) {
    stringp* cityNames = g_cityNames;
    cityStats& stats = g_cityStats[cityIndex];
    g_screenStack[ScreenDepth] = ScreenId;
    ScreenId |= ((g_gameFlags & GF_InLandingParty) | 0x14) >> 2;
    ++ScreenDepth;
    struct1_setF(&g_struct1,
                 "As you approach the town of @CITYNAME the harbor batteries open fire! Do you...\n Sail away.\n "
                 "Sneak into town.\n Attack the town. (@NUM pirates vs. @NUM soldiers)\n",
                 cityNames[cityIndex], g_player.crew, stats.garrisonLevel * SOLDIERS_PER_GARRISON_LEVEL);
    WordWrap(48, 0);
    int disabledChoices = 0;
    if (g_player.crew < stats.garrisonLevel * 7) {
        disabledChoices = 1 << 2;
    }
    int choice;
    if (g_gameFlags & GF_InLandingParty) {
        city& c = g_cities[cityIndex];
        if (g_player.favorWithNations[stats.nation] + c.playerFavor < g_difficulty - 4 ||
            c.angerAtPlayer >=
                ((unsigned char)g_player.promotions[stats.nation] - g_difficulty + 5 + c.playerFavor) * 50) {
            struct1_setF(&g_struct1, "As you approach the town of @CITYNAME the town batteries open fire! ",
                         cityNames[cityIndex]);
            struct1_appendF(&g_struct1,
                            "Do you...\n Leave town.\n Sneak into town.\n Attack the town. (@NUM pirates vs. @NUM "
                            "soldiers)\n",
                            g_player.crew, stats.garrisonLevel * SOLDIERS_PER_GARRISON_LEVEL);
            WordWrap(48, 0);
            choice = UnkShowMsgOrAskPlayer(g_windowWidth2 / 6, g_windowHeight2 / 16 + 1, "SNAP", disabledChoices, -1,
                                           0, 0, -1, 0, 0);
        } else {
            struct1_setF(&g_struct1, "You approach the town of @CITYNAME. ", cityNames[cityIndex]);
            struct1_appendF(&g_struct1,
                            "Do you...\n Leave town.\n Enter the town.\n Attack the town. (@NUM pirates vs. @NUM "
                            "soldiers)\n",
                            g_player.crew, stats.garrisonLevel * SOLDIERS_PER_GARRISON_LEVEL);
            WordWrap(48, 0);
            choice = UnkShowMsgOrAskPlayer(g_windowWidth2 / 6, g_windowHeight2 / 16 + 1, "SNAP", disabledChoices, -1,
                                           0, 0, -1, 0, 0);
            if (choice == 1) {
                PopScreenId();
                return 1;
            }
        }
    } else {
        choice = UnkShowMsgOrAskPlayer(g_windowWidth2 / 3, g_windowHeight2 / 16 + 1, "SNAP", disabledChoices, -1, 0,
                                       0, -1, 0, 0);
    }
    PopScreenId();

    if (choice == 2) {
        FUN_004a29c0();
        int soldiers = stats.garrisonLevel * SOLDIERS_PER_GARRISON_LEVEL;
        duelOutcome result;
        duelOutcome outcome;
        bool won;
        if (stats.garrisonLevel < 5) {
            struct1_setF(&g_struct1, "As your men storm the ramparts, the Captain of the Guard blocks your path.\n");
            WordWrap(40, 0);
            UnkShowMsgOrAskPlayer(g_windowWidth2 / 6, g_windowHeight2 / 16 + 1, "SNAP", 0, -1, 0, 0, -1, 0, 0);
            struct1_setF(&g_struct1, "Captain of the Guard");
            outcome = *Duel(6, &result, g_player.crew, 4, stats.garrisonLevel * SOLDIERS_PER_GARRISON_LEVEL, 4,
                            stats.nation, (eVillain)-1, -1, 0, 0);
            g_player.crew = outcome.playerCrew;
            won = outcome.wonLost == DO_Won;
        } else {
            outcome = *reinterpret_cast<duelOutcome*>(FUN_00438e30(cityIndex, reinterpret_cast<int>(&result)));
            if (outcome.playerCrew < g_player.crew) {
                g_player.crew = outcome.playerCrew;
            }
            won = outcome.wonLost == DO_Won;
            if (won) {
                stats.garrisonLevel /= 2;
            }
        }
        if (!won) {
            if (outcome.playerCrew <= 1) {
                struct1_setF(&g_struct1, "You are captured and locked away in the @CITYNAME prison.\n",
                             cityNames[cityIndex]);
                WordWrap(32, 0);
                SpendTimeInPrison(cityIndex);
            }
            FUN_004a24b0();
            return 0;
        }

        int ransom = UnkCalculateEconomySmth(cityIndex) * 50;
        ransom += RandomBelow(ransom * 2);
        ransom -= ransom % 100;
        FUN_00485380(7, -1, 0);
        struct1_setF(&g_struct1, "The sack of @CITYNAME yields a ransom of @NUM gold pieces!\n", cityNames[cityIndex],
                     ransom);
        WordWrap(48, 0);
        UnkShowMsgOrAskPlayer(g_windowWidth2 / 16, g_windowHeight2 / 16, "", 0, -1,
                              reinterpret_cast<void*>(FUN_004862a0), 0, -1, 0, 0);
        g_player.stock[GT_Gold] += ransom;
        g_topPirates[0].goldPlundered += ransom;
        AddLogEvent(LE_PlayerCapturedTown, cityIndex, -1, 0);
        AdjustFavorAfterAttack(2, 1, (eNation)stats.nation);
        if (g_player.crew > soldiers && !(stats.flags & CF_UnkDaughterDanceSomething)) {
            struct1_setF(&g_struct1, "Would you like to appoint a new governor?\n");
            struct1_appendF(&g_struct1, " Yes, a Spanish Viceroy.\n Yes, an English Lord.\n Yes, a French "
                                        "Nobleman.\n Yes, a Dutch Burgher.\n No thanks.\n");
            int governor = UnkShowMsgOrAskPlayer(g_windowWidth2 / 16, g_windowHeight2 / 16, "", 1 << stats.nation,
                                                 -1, reinterpret_cast<void*>(FUN_004862a0), 0, -1, 0, 0);
            g_framesToSkip = 1;
            if (governor != -1 && governor <= NAT_Dutch && governor != stats.nation) {
                char nation = (char)governor;
                stats.type = (eCityType)governor;
                stats.nation = nation;
                AddLogEvent(LE_PlayerCapturedTown, cityIndex, nation, 0);
                AddCityFavorAndUpdateLog(cityIndex, 2);
                if (g_player.favorWithNations[nation] <= 0) {
                    g_player.favorWithNations[nation] = 1;
                }
                g_cities[cityIndex].romanceProgress = 0;
                g_cities[cityIndex].angerAtPlayer = 0;
                stats.flags = (eCityFlags)(stats.flags | CF_UnkGratefulCapturedHideFlavor | CF_Unknown19);
            }
        }
        FUN_004867b0();
        FUN_00488e50(41, 1.0f);
        city& c = g_cities[cityIndex];
        if (c.playerFavor <= 0) {
            c.playerFavor = 1;
        }
        if (stats.nation != NAT_French) {
            stats.field_10 /= 4;
        }
        if (stats.nation != NAT_Dutch) {
            stats.populationLevel -= (char)RandomBelow((unsigned char)stats.populationLevel >> 1);
        }
        c.sophistication -= (short)RandomBelow(c.sophistication / 2);
        ++g_topPirates[0].citiesRansacked;
        stats.wealthLevel = 0;
        return 1;
    }
    if (choice != 1) {
        return 0;
    }

    FUN_004a29c0();
    unsigned int savedGameFlags = g_gameFlags;
    g_screenStack[ScreenDepth] = ScreenId;
    ++ScreenDepth;
    FUN_00412840(reinterpret_cast<int>(g_pCamera), 1000.0f, 100000.0f);
    if (SneakAroundTown(cityIndex, (eNation)stats.nation, 0, 0) == 0) {
        SpendTimeInPrison(cityIndex);
        PopScreenId();
        FUN_004a24b0();
        return 0;
    }
    if (g_bQuitting) {
        return 0;
    }
    FUN_00412710();
    FUN_004a78a0(0);
    switch (g_unkSneakDestination) {
        case 0:
            if (stats.nation < NAT_Indian || stats.nation > NAT_Jesuit) {
                FUN_00488d90(9, 1, 2.0f, 1, -1, -1, -1, 0, g_unkTownSceneArg);
            }
            SpeakToLeader(cityIndex);
            g_framesToSkip = 1;
            break;
        case 1:
            if (stats.nation < NAT_Indian || stats.nation > NAT_Jesuit) {
                FUN_00488d90(8, 1, 2.0f, 1, -1, -1, -1, 0, g_unkTownSceneArg);
            }
            g_gameFlags |= GF_Unknown24;
            g_talkedToInTavern = 0;
            FUN_00406f60();
            g_gameFlags &= ~GF_Unknown24;
            g_framesToSkip = 1;
            break;
    }
    PopScreenId();
    g_pUnkCameraController->unkMode = 10;
    FUN_004a7a40(0);
    PopScreenId();
    g_gameFlags = savedGameFlags;
    FUN_004a24b0();
    return 0;
}
