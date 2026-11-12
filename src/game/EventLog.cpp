#include "game/EventLog.h"

#include <new>
#include <string.h>

#include "core/String.h"
#include "core/TextFormat.h"
#include "game/CityQueries.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "menu/PauseMenu.h"
#include "render/HudDraw.h"
#include "scene/TownScenery.h"
#include "town/TownScene.h"
#include "ui/FFont.h"

// Set in logEntry::type on an entry the logbook does not show (yet).
static const int LOG_ENTRY_HIDDEN = 0x80;

// LE_BountyOfferedForCharacter's arg1 is either this or MT_ApprehendCriminal.
static const int BOUNTY_PRIVATEER_ANNOYS_GOVERNOR = 2;

// One line of a logbook page; an entry that wraps fills several, and its last line carries the entry.
struct LogbookLine
{
    String text;
    int importance;
    int eventIndex;
};

// Lines of text on a logbook page, top to bottom.
static const int LOGBOOK_LINES = 23;
static const int LOGBOOK_WRAP_COLUMNS = 72;
static const int LOGBOOK_WRAP_MAX_LINES = 8;
static const int LOGBOOK_TOP = 65;
static const int LOGBOOK_LINE_HEIGHT = 15;
static const int LOGBOOK_TEXT_SIZE = 75;
static const int LOGBOOK_BACKDROP_PAUSE_MENU = 2;

// What the pause menu's input poll returns for the inputs that close the logbook.
static const int MENU_INPUT_CLICK = 1;
static const int MENU_INPUT_ESCAPE = 27;
static const int MENU_INPUT_SPACE = 32;

// The text formatter's @CITYNAME, @TOP10, @EVILNAME and @NPCNAME tokens each take a whole name record, by value.
// g_cityNames is one record per city; game/GameGlobals.h still declares a single one (reported).
static const stringp& CityNameRecord(int city)
{
    return g_cityNames[city];
}

// A language from 6 to 11 leaves news lines without the leading dash and the line break.
static bool LogLinesAreDashed()
{
    return g_struct1.m_language < 6 || g_struct1.m_language > 11;
}

void DrawHudTextRight(const char* text, int x, int y, int colour, void* font)
{
    DrawHudText(font, text, x, y, g_unkDisplayedMessage, colour, HUD_ALIGN_RIGHT, -1, 0);
}

int AddLogEvent(char eventType, int arg1, int arg2, int arg3)
{
    int index = g_logEventCount;
    memset(&g_eventLog[index], 0, sizeof(logEntry));
    g_eventLog[index].type = eventType;
    g_eventLog[index].arg1 = arg1;
    g_eventLog[index].arg2 = arg2;
    g_eventLog[index].arg3 = arg3;
    g_eventLog[index].unkId = g_elapsedGameTicks;
    g_eventLog[index].xPosHi = g_ships[0].xPosHi;
    g_eventLog[index].yPosHi = g_ships[0].yPosHi;
    if (index < EVENT_LOG_CAPACITY - 1) {
        g_logEventCount = index + 1;
    } else {
        memcpy(&g_eventLog[0], &g_eventLog[1], (EVENT_LOG_CAPACITY - 1) * sizeof(logEntry));
    }
    return index;
}

void DescribeLogEvent(int eventIndex)
{
    int arg2 = g_eventLog[eventIndex].arg2;
    int arg3 = g_eventLog[eventIndex].arg3;
    int arg1 = g_eventLog[eventIndex].arg1;
    if (LogLinesAreDashed()) {
        strcat(g_strBuffer, "- ");
    }
    switch (g_eventLog[eventIndex].type) {
    case LE_ImmigrantsFlockingToCity:
        g_struct1.AppendText("immigrants are flocking to @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_MalariaStruckCity:
        g_struct1.AppendText("malaria's struck in @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_NewGovernorOutcome:
        if (arg2 == -1) {
            g_struct1.AppendText("you intercepted the new Governor of @CITYNAME", CityNameRecord(arg1));
        } else {
            g_struct1.AppendText("there's a new Governor in @CITYNAME", CityNameRecord(arg1));
        }
        break;
    case LE_PiratesAttackedCity:
        g_struct1.AppendText("pirates attacked @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_NationCapturedCity:
        g_struct1.AppendText("@NATION has captured the city of @CITYNAME", arg1, CityNameRecord(arg2));
        break;
    case LE_HealthySugarCrop:
        g_struct1.AppendText("there's a healthy sugar crop in @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_IndiansAttackedCity:
        g_struct1.AppendText("indians attacked @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_ReinforcementsArrive:
        g_struct1.AppendText("reinforcements arrive in @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_GoldDiscoveredInCity:
        g_struct1.AppendText("gold's been discovered in @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_BountyOnPlayerInCity:
        g_struct1.AppendText("there's a price on your head in @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_PirateHunterFromCity:
        g_struct1.AppendText("a pirate hunter sails from @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_WarDeclared:
        if (arg2 != 0) {
            g_struct1.AppendText("you delivered an ultimatum to the @NATIONALITY", arg1 >> 4);
        } else {
            g_struct1.AppendText("@NATION is at war with @NATION", arg1 & 0xf, arg1 >> 4);
        }
        break;
    case LE_TruceDeclared:
        g_struct1.AppendText("@NATION is no longer at war with @NATION", arg1 & 0xf, arg1 >> 4);
        break;
    case LE_PeaceTreatySigned:
        if (arg2 != 0) {
            g_struct1.AppendText("you delivered a peace treaty to the @NATIONALITY", arg1 >> 4);
        } else {
            g_struct1.AppendText("@NATION and @NATION have signed a Peace Treaty", arg1 & 0xf, arg1 >> 4);
        }
        break;
    case LE_PeaceTreatyCanceled:
        g_struct1.AppendText("@NATION and @NATION have canceled their Peace Treaty", arg1 & 0xf, arg1 >> 4);
        break;
    case LE_NationOfferingPirateAmnesty:
        g_struct1.AppendText("@NATION is offering Pirate Amnesty", arg1 & 0xf);
        break;
    case LE_NationCapturedSettlement:
        g_struct1.AppendText("@NATION has captured the settlement of @CITYNAME", arg1, CityNameRecord(arg2));
        break;
    case LE_PlayerAttackedShip:
        g_struct1.AppendText("you attacked @ANATIONALITY @SHIPTYPE", arg1 >> 8, arg1 & 0xff);
        break;
    case LE_PlayerCapturedShip:
        switch (arg3) {
        case MT_PiratesAttackTown:
            g_struct1.AppendText("you captured a band of Pirate raiders");
            break;
        case MT_NationAttacksTown:
            g_struct1.AppendText("you intercepted @ANATIONALITY invasion force", arg1 >> 8);
            break;
        case MT_IndiansAttackTown:
            g_struct1.AppendText("you captured an Indian war party");
            break;
        case MT_DeliverTreasure:
            g_struct1.AppendText("you captured @ANATIONALITY treasure ship", arg1 >> 8);
            break;
        case MT_DeliverMilitaryPayroll:
            g_struct1.AppendText("you captured @ANATIONALITY payroll courier", arg1 >> 8);
            break;
        case MT_DeliverGrain:
            g_struct1.AppendText("you captured @ANATIONALITY grain transport", arg1 >> 8);
            break;
        default:
            g_struct1.AppendText("you captured @ANATIONALITY @SHIPTYPE", arg1 >> 8, arg1 & 0xff);
            break;
        }
        break;
    case LE_PlayerSunkShip:
        switch (arg3) {
        case MT_PiratesAttackTown:
            g_struct1.AppendText("you intercepted some Pirate raiders");
            break;
        case MT_NationAttacksTown:
            g_struct1.AppendText("you intercepted @ANATIONALITY invasion force", arg1 >> 8);
            break;
        case MT_IndiansAttackTown:
            g_struct1.AppendText("you intercepted an Indian war party");
            break;
        case MT_DeliverTreasure:
            g_struct1.AppendText("you sank @ANATIONALITY treasure ship", arg1 >> 8);
            break;
        case MT_DeliverMilitaryPayroll:
            g_struct1.AppendText("you sank @ANATIONALITY payroll courier", arg1 >> 8);
            break;
        case MT_DeliverGrain:
            g_struct1.AppendText("you sank @ANATIONALITY grain transport", arg1 >> 8);
            break;
        default:
            g_struct1.AppendText("you sank @ANATIONALITY @SHIPTYPE", arg1 >> 8, arg1 & 0xff);
            break;
        }
        break;
    case LE_PlayerVisitedCity:
        switch (g_cityStats[arg1].type) {
        case CT_PirateHaven:
            g_struct1.AppendText("you visited the haven of @CITYNAME", CityNameRecord(arg1));
            break;
        case CT_IndianVillage:
            g_struct1.AppendText("you visited the village of @CITYNAME", CityNameRecord(arg1));
            break;
        case CT_JesuitMission:
            g_struct1.AppendText("you visited the mission of @CITYNAME", CityNameRecord(arg1));
            break;
        case CT_Settlement:
            g_struct1.AppendText("you visited the settlement of @CITYNAME", CityNameRecord(arg1));
            break;
        default:
            g_struct1.AppendText("you visited the town of @CITYNAME", CityNameRecord(arg1));
            break;
        }
        break;
    case LE_PlayerGotPromoted: {
        int rank = arg1 & 0xf;
        int nation = arg1 >> 4;
        if (rank > 1) {
            g_struct1.AppendText("you were promoted to @NATIONALITY @RANK", nation, rank);
        } else {
            g_struct1.AppendText("you received @ANATIONALITY Letter of Marque", nation);
        }
        break;
    }
    case LE_PlayerGotItem:
        if (arg2 == 0) {
            g_struct1.AppendText("you acquired @APROP1", arg1);
        } else if (arg2 == 1) {
            g_struct1.AppendText("you acquired @APROP2", arg1);
        }
        break;
    case LE_PlayerGotSpecialist:
        g_struct1.AppendText("you recruited a skilled @SPEC", arg1);
        break;
    case LE_PlayerCapturedVillain:
        switch (arg1) {
        case MT_ApprehendCriminal:
            g_struct1.AppendText("you captured a wanted criminal in @CITYNAME", CityNameRecord(arg2));
            break;
        case MT_DefeatRaymondo:
            g_struct1.AppendText("you captured the evil Baron Raymondo");
            break;
        case MT_DefeatMendoza:
            g_struct1.AppendText("you captured the evil Colonel Mendoza");
            break;
        case MT_DefeatMontalban:
            g_struct1.AppendText("you captured the Marquis de la Montalban");
            break;
        }
        break;
    case LE_PlayerMetDaughter:
        g_struct1.AppendText("you met the Governor of @CITYNAME's daughter", CityNameRecord(arg1));
        break;
    case LE_PlayerDueledSuitor:
        g_struct1.AppendText("you dueled a jealous suitor in @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_PlayerRescuedDaughter:
        g_struct1.AppendText("you rescued the governor of @CITYNAME's daughter", CityNameRecord(arg1));
        break;
    case LE_PlayerMarried:
        g_struct1.AppendText("you married the governor of @CITYNAME's @BEAUTY daughter", CityNameRecord(arg1),
                        g_cities[arg1].daughterBeauty & 3);
        break;
    case LE_PlayerFoundTreasure:
        g_struct1.AppendText("you found @TOP10's treasure worth @NUM gold!", g_topPirateNames[arg1], arg2);
        break;
    case LE_PlayerRescuedRelative:
        g_struct1.AppendText("you rescued your @RELATIVE", arg1);
        break;
    case LE_PlayerFoundLostCity:
        g_struct1.AppendText("you found a great lost treasure!");
        break;
    case LE_PlayerCapturedTown:
        if (arg2 == -1) {
            g_struct1.AppendText("you sacked the town of @CITYNAME", CityNameRecord(arg1));
        } else {
            g_struct1.AppendText("you installed @ANATIONALITY governor in @CITYNAME", arg2,
                            CityNameRecord(arg1));
        }
        break;
    case LE_PlayerDefeatedTopPirate:
        g_struct1.AppendText("you defeated the notorious pirate @TOP10", g_topPirateNames[arg1]);
        break;
    case LE_PlayerMaroonedOrImprisoned:
        if (arg1 == -1) {
            g_struct1.AppendText("you were marooned on an island");
        } else {
            g_struct1.AppendText("you were imprisoned in @CITYNAME", CityNameRecord(arg1));
        }
        break;
    case LE_PlayerDefeatedEvilCaptain:
        g_struct1.AppendText("you defeated an evil captain");
        break;
    case LE_PlayerDefeatedMontalban:
        g_struct1.AppendText("you vanquished the Marquis Montalban");
        break;
    case LE_SpanishTreasureFleetGoingToCity:
        g_struct1.AppendText("the Spanish Treasure fleet is headed for @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_SilverTrainInCity:
        g_struct1.AppendText("the Silver train is in @CITYNAME", CityNameRecord(arg1));
        break;
    case LE_SmugglerGoingToCity:
        g_struct1.AppendText("@ANATIONALITY smuggler is headed for @CITYNAME", arg1, CityNameRecord(arg2));
        break;
    case LE_TopPirateBasedInCity: {
        const cityStats& base = g_cityStats[g_topPirates[arg1].baseCity];
        int nearCity = GetClosestCity(base.xPosLo, base.yPosLo, (eNationMask)-1, 9999,
                                      (eCityFlags)(CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort));
        g_struct1.AppendText("@TOP10 sails out of @CITYNAME near @CITYNAME", g_topPirateNames[arg1],
                        CityNameRecord(g_topPirates[arg1].baseCity), CityNameRecord(nearCity));
        break;
    }
    case LE_VillainSeenInCity:
        if (arg2 >= MT_DefeatRaymondo) {
            g_struct1.AppendText("@EVILNAME was seen in @CITYNAME", g_evilNames[arg2 - MT_DefeatRaymondo],
                            CityNameRecord(arg1));
        } else if (arg2 >= MT_ApprehendCriminal) {
            if (arg3 != 0) {
                g_struct1.AppendText("Mr. @CHAR. @NPCNAME was seen in @CITYNAME", arg3,
                                g_criminalNames[arg2 - MT_ApprehendCriminal], CityNameRecord(arg1));
            } else {
                g_struct1.AppendText("Mr. @NPCNAME was seen in @CITYNAME",
                                g_criminalNames[arg2 - MT_ApprehendCriminal], CityNameRecord(arg1));
            }
        } else {
            g_struct1.AppendText("@TOP10 was seen in @CITYNAME", g_topPirateNames[arg2], CityNameRecord(arg1));
        }
        break;
    case LE_BountyOfferedForCharacter:
        if (arg1 == BOUNTY_PRIVATEER_ANNOYS_GOVERNOR) {
            g_struct1.AppendText("Gov. of @CITYNAME annoyed by @NATIONALITY privateer", CityNameRecord(arg2),
                            (arg3 >> 8) & 0xff);
        } else if (arg1 == MT_ApprehendCriminal) {
            g_struct1.AppendText("a wanted criminal is hiding in @CITYNAME", CityNameRecord(arg2));
        }
        break;
    }
    if (LogLinesAreDashed()) {
        strcat(g_strBuffer, "\n");
    }
}

void FormatLogbookEntry(int arg1, int eventIndex, int arg2, int arg3, int* pImportance)
{
    *pImportance = LI_News;
    int months = g_eventLog[eventIndex].unkId / TICKS_PER_MONTH;
    g_struct1.SetText("@MONTH @NUM: ", months % 12, months / 12 + g_eraStartYear);
    switch (g_eventLog[eventIndex].type) {
    case LE_ImmigrantsFlockingToCity:
        g_struct1.AppendText("Immigrants are flocking to @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_MalariaStruckCity:
        g_struct1.AppendText("Malaria strikes @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_NewGovernorOutcome:
        if (arg2 == -1) {
            g_struct1.AppendText("New Governor for @CITYNAME disappears.", CityNameRecord(arg1));
        } else {
            g_struct1.AppendText("New Governor in @CITYNAME.", CityNameRecord(arg1));
        }
        break;
    case LE_PiratesAttackedCity:
        g_struct1.AppendText("Pirates attack @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_NationCapturedCity:
        g_struct1.AppendText("@NATION captures the city of @CITYNAME.", arg1, CityNameRecord(arg2));
        break;
    case LE_HealthySugarCrop:
        g_struct1.AppendText("Healthy sugar crop in @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_IndiansAttackedCity:
        g_struct1.AppendText("Indians attack @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_ReinforcementsArrive:
        g_struct1.AppendText("Reinforcements arrive in @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_GoldDiscoveredInCity:
        g_struct1.AppendText("Gold discovered in @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_BountyOnPlayerInCity:
        g_struct1.AppendText("Price on your head in @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_PirateHunterFromCity:
        g_struct1.AppendText("Pirate hunter sails from @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_WarDeclared:
        g_struct1.AppendText("@NATION at war with @NATION.", arg1 & 0xf, arg1 >> 4);
        break;
    case LE_TruceDeclared:
        g_struct1.AppendText("@NATION no longer at war with @NATION.", arg1 & 0xf, arg1 >> 4);
        break;
    case LE_PeaceTreatySigned:
        g_struct1.AppendText("@NATION and @NATION sign Peace Treaty.", arg1 & 0xf, arg1 >> 4);
        break;
    case LE_PeaceTreatyCanceled:
        g_struct1.AppendText("@NATION and @NATION cancel Peace Treaty.", arg1 & 0xf, arg1 >> 4);
        break;
    case LE_NationOfferingPirateAmnesty:
        g_struct1.AppendText("@NATION offers Pirate Amnesty.", arg1 & 0xf);
        break;
    case LE_NationCapturedSettlement:
        g_struct1.AppendText("@NATION captures settlement of @CITYNAME.", arg1, CityNameRecord(arg2));
        break;
    case LE_PlayerAttackedShip:
        g_struct1.AppendText("Engaged @ANATIONALITY @SHIPTYPE near @CITYNAME.", arg1 >> 8, arg1 & 0xff,
                        CityNameRecord(arg2));
        break;
    case LE_PlayerCapturedShip:
        switch (arg3) {
        case MT_PiratesAttackTown:
            g_struct1.AppendText("Captured Pirate raiders near @CITYNAME.", CityNameRecord(arg2));
            break;
        case MT_NationAttacksTown:
            g_struct1.AppendText("Intercepted @ANATIONALITY invasion force.", arg1 >> 8);
            break;
        case MT_IndiansAttackTown:
            g_struct1.AppendText("Captured an Indian war canoe near @CITYNAME.", CityNameRecord(arg2));
            break;
        case MT_DeliverTreasure:
            g_struct1.AppendText("Captured @ANATIONALITY treasure ship near @CITYNAME.", arg1 >> 8,
                            CityNameRecord(arg2));
            break;
        case MT_DeliverMilitaryPayroll:
            g_struct1.AppendText("Captured @ANATIONALITY payroll courier near @CITYNAME.", arg1 >> 8,
                            CityNameRecord(arg2));
            break;
        case MT_DeliverGrain:
            g_struct1.AppendText("Captured @ANATIONALITY grain transport near @CITYNAME.", arg1 >> 8,
                            CityNameRecord(arg2));
            break;
        default:
            g_struct1.AppendText("Captured @ANATIONALITY @SHIPTYPE near @CITYNAME.", arg1 >> 8, arg1 & 0xff,
                            CityNameRecord(arg2));
            break;
        }
        break;
    case LE_PlayerSunkShip:
        switch (arg3) {
        case MT_PiratesAttackTown:
            g_struct1.AppendText("Sank Pirate raiders near @CITYNAME.", CityNameRecord(arg2));
            break;
        case MT_NationAttacksTown:
            g_struct1.AppendText("Intercepted @ANATIONALITY invasion force.", arg1 >> 8);
            break;
        case MT_IndiansAttackTown:
            g_struct1.AppendText("Sank an Indian war canoe near @CITYNAME.", CityNameRecord(arg2));
            break;
        case MT_DeliverTreasure:
            g_struct1.AppendText("Sank @ANATIONALITY treasure ship near @CITYNAME.", arg1 >> 8,
                            CityNameRecord(arg2));
            break;
        case MT_DeliverMilitaryPayroll:
            g_struct1.AppendText("Sank @ANATIONALITY payroll courier near @CITYNAME.", arg1 >> 8,
                            CityNameRecord(arg2));
            break;
        case MT_DeliverGrain:
            g_struct1.AppendText("Sank @ANATIONALITY grain transport near @CITYNAME.", arg1 >> 8,
                            CityNameRecord(arg2));
            break;
        default:
            g_struct1.AppendText("Sank @ANATIONALITY @SHIPTYPE near @CITYNAME.", arg1 >> 8, arg1 & 0xff,
                            CityNameRecord(arg2));
            break;
        }
        break;
    case LE_PlayerVisitedCity:
        switch (g_cityStats[arg1].type) {
        case CT_PirateHaven:
            g_struct1.AppendText("Visited the haven of @CITYNAME.", CityNameRecord(arg1));
            break;
        case CT_IndianVillage:
            g_struct1.AppendText("Visited the village of @CITYNAME.", CityNameRecord(arg1));
            break;
        case CT_JesuitMission:
            g_struct1.AppendText("Visited the mission of @CITYNAME.", CityNameRecord(arg1));
            break;
        case CT_Settlement:
            g_struct1.AppendText("Visited the settlement of @CITYNAME.", CityNameRecord(arg1));
            break;
        default:
            g_struct1.AppendText("Visited the town of @CITYNAME.", CityNameRecord(arg1));
            break;
        }
        break;
    case LE_PlayerGotPromoted: {
        int rank = arg1 & 0xf;
        if (rank > 1) {
            *pImportance = LI_PlayerDeed;
            g_struct1.AppendText("Promoted to @NATIONALITY @RANK.", arg1 >> 4, rank);
        } else if (arg2 == 0) {
            g_struct1.AppendText("Received @NATIONALITY Letter of Marque.", arg1 >> 4);
        } else {
            // arg2: the nations the governor wants plundered, one bit per nation
            int first = -1;
            int second = -1;
            int third = -1;
            for (int nation = NAT_Spanish; nation <= NAT_Dutch; nation++) {
                if (arg2 & (1 << nation)) {
                    if (first == -1) {
                        first = nation;
                    } else if (second == -1) {
                        second = nation;
                    } else {
                        third = nation;
                    }
                }
            }
            if (first == -1) {
                break;
            }
            if (second == -1) {
                g_struct1.AppendText("Governor encourages plundering @NATIONALITY ships.", first);
            } else if (third == -1) {
                g_struct1.AppendText("Governor encourages plundering @NATIONALITY and @NATIONALITY ships.",
                                first, second);
            } else {
                g_struct1.AppendText("Governor encourages plundering @NATIONALITY, @NATIONALITY and @NATIONALITY ships.",
                                first, second, third);
            }
        }
        break;
    }
    case LE_PlayerGotItem:
        if (arg2 == 0) {
            g_struct1.AppendText("Acquired @APROP1.", arg1);
        } else if (arg2 == 1) {
            g_struct1.AppendText("Acquired @APROP2.", arg1);
        }
        break;
    case LE_PlayerGotSpecialist:
        g_struct1.AppendText("Recruited a skilled @SPEC.", arg1);
        break;
    case LE_PlayerCapturedVillain:
        switch (arg1) {
        case MT_ApprehendCriminal:
            g_struct1.AppendText("Captured wanted criminal in @CITYNAME.", CityNameRecord(arg2));
            break;
        case MT_DefeatRaymondo:
            g_struct1.AppendText("Captured the evil Baron Raymondo.");
            *pImportance = LI_PlayerDeed;
            break;
        case MT_DefeatMendoza:
            g_struct1.AppendText("Captured the evil Colonel Mendoza.");
            *pImportance = LI_PlayerDeed;
            break;
        case MT_DefeatMontalban:
            g_struct1.AppendText("Captured the Marquis de la Montalban.");
            break;
        }
        break;
    case LE_PlayerMetDaughter:
        g_struct1.AppendText("Met Governor of @CITYNAME's @BEAUTY daughter.", CityNameRecord(arg1),
                        g_cities[arg1].daughterBeauty & 3);
        break;
    case LE_PlayerDueledSuitor:
        *pImportance = LI_PlayerDeed;
        g_struct1.AppendText("Dueled daughter's jealous suitor in @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_PlayerRescuedDaughter:
        *pImportance = LI_PlayerDeed;
        g_struct1.AppendText("Rescued Governor of @CITYNAME's @BEAUTY daughter.", CityNameRecord(arg1),
                        g_cities[arg1].daughterBeauty & 3);
        break;
    case LE_PlayerMarried:
        *pImportance = LI_PlayerDeed;
        g_struct1.AppendText("Married Governor of @CITYNAME's @BEAUTY daughter.", CityNameRecord(arg1),
                        g_cities[arg1].daughterBeauty & 3);
        break;
    case LE_PlayerFoundTreasure:
        *pImportance = LI_PlayerDeed;
        g_struct1.AppendText("Found @TOP10's treasure worth @NUM gold!", g_topPirateNames[arg1], arg2);
        break;
    case LE_PlayerRescuedRelative:
        *pImportance = LI_PlayerDeed;
        g_struct1.AppendText("Rescued my @RELATIVE.", arg1);
        break;
    case LE_PlayerFoundLostCity:
        *pImportance = LI_PlayerDeed;
        g_struct1.AppendText("Found great lost treasure!");
        break;
    case LE_PlayerCapturedTown:
        if (arg2 == -1) {
            g_struct1.AppendText("Sacked the town of @CITYNAME.", CityNameRecord(arg1));
        } else {
            g_struct1.AppendText("Installed @ANATIONALITY Governor in @CITYNAME.", arg2, CityNameRecord(arg1));
        }
        break;
    case LE_PlayerDefeatedTopPirate:
        *pImportance = LI_PlayerDeed;
        g_struct1.AppendText("Defeated notorious pirate @TOP10.", g_topPirateNames[arg1]);
        break;
    case LE_PlayerMaroonedOrImprisoned:
        if (arg1 == -1) {
            g_struct1.AppendText("Marooned on a deserted island.");
        } else {
            g_struct1.AppendText("Imprisoned in the city of @CITYNAME.", CityNameRecord(arg1));
        }
        break;
    case LE_PlayerDefeatedEvilCaptain:
        g_struct1.AppendText("Took command of a Pirate ship.");
        break;
    case LE_PlayerDefeatedMontalban:
        *pImportance = LI_Montalban;
        g_struct1.AppendText("Vanquished the Marquis Montalban!");
        break;
    case LE_SpanishTreasureFleetGoingToCity:
        g_struct1.AppendText("Treasure fleet headed for @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_SilverTrainInCity:
        g_struct1.AppendText("Silver train in @CITYNAME.", CityNameRecord(arg1));
        break;
    case LE_SmugglerGoingToCity:
        g_struct1.AppendText("@NATIONALITY smuggler headed for @CITYNAME.", arg1, CityNameRecord(arg2));
        break;
    case LE_TopPirateBasedInCity: {
        const cityStats& base = g_cityStats[g_topPirates[arg1].baseCity];
        int nearCity = GetClosestCity(base.xPosLo, base.yPosLo, (eNationMask)-1, 9999,
                                      (eCityFlags)(CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort));
        g_struct1.AppendText("@TOP10 sails out of @CITYNAME near @CITYNAME.", g_topPirateNames[arg1],
                        CityNameRecord(g_topPirates[arg1].baseCity), CityNameRecord(nearCity));
        break;
    }
    case LE_VillainSeenInCity:
        if (arg2 >= MT_DefeatRaymondo) {
            g_struct1.AppendText("@EVILNAME seen in @CITYNAME.", g_evilNames[arg2 - MT_DefeatRaymondo],
                            CityNameRecord(arg1));
        } else if (arg2 >= MT_ApprehendCriminal) {
            if (arg3 != 0) {
                g_struct1.AppendText("Mr. @CHAR. @NPCNAME seen in @CITYNAME.", arg3,
                                g_criminalNames[arg2 - MT_ApprehendCriminal], CityNameRecord(arg1));
            } else {
                g_struct1.AppendText("Mr. @NPCNAME seen in @CITYNAME.",
                                g_criminalNames[arg2 - MT_ApprehendCriminal], CityNameRecord(arg1));
            }
        } else {
            g_struct1.AppendText("@TOP10 seen in @CITYNAME.", g_topPirateNames[arg2], CityNameRecord(arg1));
        }
        break;
    case LE_BountyOfferedForCharacter:
        if (arg1 == BOUNTY_PRIVATEER_ANNOYS_GOVERNOR) {
            g_struct1.AppendText("Gov. of @CITYNAME annoyed by @NATIONALITY privateer.", CityNameRecord(arg2),
                            (arg3 >> 8) & 0xff);
        } else if (arg1 == MT_ApprehendCriminal) {
            g_struct1.AppendText("Wanted criminal hiding in @CITYNAME.", CityNameRecord(arg2));
        }
        break;
    }
}

void ShowLogbookPage(int backdrop, char* backgroundImage, int showTypes, int unhideTypes, int x)
{
    int importance = LI_News;
    bool quit = false;
    LogbookLine lines[LOGBOOK_LINES];
    for (int i = 0; i < LOGBOOK_LINES; i++) {
        lines[i].importance = LI_News;
        lines[i].eventIndex = -1;
    }

    // Fill the page bottom up, newest entry last; a negative x only formats the entry that many back from the
    // newest into g_strBuffer.
    int row = LOGBOOK_LINES - 1;
    for (int age = LOGBOOK_LINES - 1; age >= 0 && row >= 0; age--, row--) {
        if (x < 0) {
            age = x + LOGBOOK_LINES;
        }
        int index = (g_logEventCount + age + EVENT_LOG_CAPACITY - LOGBOOK_LINES) % EVENT_LOG_CAPACITY;
        if (x < 0) {
            age = 0;
        }
        if (unhideTypes & g_eventLog[index].type) {
            g_eventLog[index].type &= ~LOG_ENTRY_HIDDEN;
        }
        if (g_eventLog[index].type < 0 || !(showTypes & g_eventLog[index].type)) {
            continue;
        }
        FormatLogbookEntry(g_eventLog[index].arg1, index, g_eventLog[index].arg2, g_eventLog[index].arg3,
                           &importance);
        if (x < 0) {
            return;
        }
        int lineCount = WordWrap(LOGBOOK_WRAP_COLUMNS, LOGBOOK_WRAP_MAX_LINES);
        row += 1 - lineCount;
        if (row < 0) {
            break;
        }
        if (lineCount == 1) {
            lines[row].text = g_strBuffer;
            lines[row].importance = importance;
            lines[row].eventIndex = index;
        } else {
            String text;
            text = g_strBuffer;
            int pos = 0;
            LogbookLine* line = &lines[row];
            do {
                row++;
                line->text = string_tokenize(&text, &pos, '\n');
                line++;
            } while (pos >= 0);
            row--;
            lines[row].importance = importance;
            lines[row].eventIndex = index;
            row += 1 - lineCount;
        }
    }
    if (x < 0) {
        return;
    }

    int input;
    do {
        if (g_bQuitting) {
            quit = true;
        }
        if (backdrop == LOGBOOK_BACKDROP_PAUSE_MENU) {
            DrawPauseMenuBackdrop(g_pPauseMenu, false);
        } else {
            int screenWidth = g_windowWidth2;
            int screenHeight = g_windowHeight2;
            int width = screenWidth;
            int height = screenHeight;
            NiTexture* texture = FUN_004cddf0(backgroundImage, 0, 0, &width, &height);
            kHudQuad(texture, 0, 0, width, height, 0, 0, screenWidth, screenHeight, 0xffffffff, 0);
        }
        int y = LOGBOOK_TOP;
        for (int i = 0; i < LOGBOOK_LINES; i++) {
            if (lines[i].text.Length() != 0) {
                g_unkDisplayedMessage = LOGBOOK_TEXT_SIZE;
                g_pCurrentFont = WorldLabelManager;
                MeasureText(WorldLabelManager, lines[i].text.m_chars, false);
                DrawHudText(NULL, lines[i].text.m_chars, x, y, g_unkDisplayedMessage, -1, HUD_ALIGN_LEFT, -1, 0);
                y += LOGBOOK_LINE_HEIGHT;
            }
        }
        input = GetPauseMenuInput(g_pPauseMenu, false);
    } while (input != MENU_INPUT_CLICK && input != MENU_INPUT_ESCAPE && input != MENU_INPUT_SPACE && !quit);
}
