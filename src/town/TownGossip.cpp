#include "town/TownGossip.h"

#include <NiLight.h>
#include <stdlib.h>

#include "core/TextFormat.h"
#include "game/CityQueries.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "input/Input.h"
#include "platform/MovieAndGamepad.h"
#include "quest/Missions.h"
#include "quest/VillainQuests.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/ShipModelParts.h"
#include "scene/PlunderScene.h"
#include "town/TownScene.h"
#include "ui/FFont.h"
#include "ui/Fonts.h"

// Not in GameGlobals.h yet (lead):
extern int kCursorX;                    // 4dc30c
extern int kCursorY;                    // 4dc310
extern int MOUSE_MODE;                  // 46c35c
extern void* WorldLabelManager;         // 4c9dd8
extern void* g_pCurrentFont;            // 4c9de0
extern int g_tavernMenuCursorX;         // 32c644
extern int g_tavernMenuCursorY;         // 32c640
extern int g_tavernHighlightMask;       // 32c648
extern int g_menuHighlightSound;        // 4c8278
extern int g_townSceneModelChoice;      // 4beb04
extern void* g_townSceneModel0;         // 4bec20
extern void* g_townSceneModel1;         // 4bec1c
extern void* g_fxLanternTemplate;       // 4caab8
extern void* g_fxCandleTemplate;        // 4caabc

// Wrong in render/ShipModelParts.h (lead): the effect `effect` attached at the model's dummy node
// "dummy_<name>_<index>", or 0.
void* FUN_004c1210(const char* name, int index, void* effect, void* model);
// Wrong in platform/MovieAndGamepad.h (lead): queues a state change on an attached effect.
void FUN_004ab0d0(void* effect, int state, int durationMs);
// Wrong in render/EffectManager.h (lead): a scene model's root node.
NiAVObject* FUN_004baaa0(void* model);
// Wrong in town/TownScene.h (lead): plays a sound; the sixth argument is a float.
unsigned int FUN_004889c0(int* sound, int a2, int a3, int a4, int a5, float a6, int a7);

// A city within this rough distance counts as nearby for gossip.
static const int s_gossipNearbyDistance = 154;
static const int s_gossipDaysPerMonth = 30;
// Cargo below this many tons is not worth a tip on where to sell it.
static const int s_gossipMinCargoTons = 10;
// Added to the distance when weighing a price against the trip, so that a near city does not win on distance alone.
static const int s_gossipPriceDistanceBias = 200;
static const int s_gossipUpgradeCount = 8;

static const int s_tavernMinRecruits = 3;
static const int s_tavernHudTextLeft = 1;
static const int s_tavernHoverSoundId = 0x36;
static const int s_tavernFxFadeMs = 250;
static const float s_tavernLightDim = 1.0f;
static const float s_tavernLightBright = 4.0f;
// The prompt's text size in percent; at the bottom of the screen it is also scaled with the window width.
static const int s_tavernPromptSize = 100;
static const int s_tavernPromptTop = 8;
static const int s_tavernPromptBottomMargin = 12;

// The "Menu" input map gives characters as they are and other keys as 0x100 + virtual key.
static const int s_tavernKeyLeft = 0x100 + VK_LEFT;
static const int s_tavernKeyRight = 0x100 + VK_RIGHT;
static const int s_tavernKeySelect = 0x100 + VK_CLEAR;
static const int s_tavernKeyEnter = '\r';
static const int s_tavernKeyEscape = 27;

// Per tavern slot: the index of the lantern and candle dummies by the person (-1: none) and their light.
static const int s_tavernLanternIndex[TAVERN_SLOT_COUNT] = { 1, -1, 4, 5 };
static const int s_tavernCandleIndex[TAVERN_SLOT_COUNT] = { -1, 1, -1, -1 };
static const char* const s_tavernLightNames[TAVERN_SLOT_COUNT] = {
    "cl_interface05", "cl_interface03", "cl_interface02", "cl_interface01"
};

static int RoughDistanceFromDeltas(int dx, int dy)
{
    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }
    if (dx > dy) {
        return (dy + dx * 2) / 2;
    }
    return (dx + dy * 2) / 2;
}

int GetRoughDistanceBetweenCities(int cityIndex1, int cityIndex2)
{
    return RoughDistanceFromDeltas(g_cityStats[cityIndex2].xPosLo - g_cityStats[cityIndex1].xPosLo,
                                   g_cityStats[cityIndex2].yPosLo - g_cityStats[cityIndex1].yPosLo);
}

int GetRoughDistanceToCity(int cityIndex, int shipIndex)
{
    const ship& s = g_ships[shipIndex];
    int distanceMed = RoughDistanceFromDeltas(s.xPosHi / 1000 - g_cityStats[cityIndex].xPosLo * 1000,
                                              s.yPosHi / 1000 - g_cityStats[cityIndex].yPosLo * 1000);
    return distanceMed / 1000;
}

int GetRoughDistanceBetweenShips(int shipIndex1, int shipIndex2)
{
    int distanceHi = RoughDistanceFromDeltas(g_ships[shipIndex1].xPosHi - g_ships[shipIndex2].xPosHi,
                                             g_ships[shipIndex1].yPosHi - g_ships[shipIndex2].yPosHi);
    return distanceHi / 1000 / 1000;
}

int CommentAboutNearbyVillainQuests(int cityIndex)
{
    int missionIndex = GetClosestCityMission(cityIndex, BMT_VillainRoaming, (eMissionType)-1);
    if (missionIndex <= 0) {
        return 0;
    }
    int shipIndex = g_missions[missionIndex].ship;
    if (cityIndex > MAJOR_CITY_COUNT) {
        cityIndex = GetClosestCity(g_cityStats[cityIndex].xPosLo, g_cityStats[cityIndex].yPosLo, ALL_NATIONS, 9999,
                                   CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort);
    }
    const ship& villainShip = g_ships[shipIndex];
    if (villainShip.type < 0) {
        return 0;
    }
    if (villainShip.flags & SF_Unknown9) {
        return 0;
    }
    int loggedCity;
    if (villainShip.destinationCity == cityIndex) {
        int daysAgo = (g_elapsedGameTicks - villainShip.createdTime) * s_gossipDaysPerMonth / TICKS_PER_MONTH + 2;
        int villain = g_villainQuests[g_missions[missionIndex].villainQuestIndex].villain;
        const char* format;
        const stringp* name;
        if (villain >= V_Mendoza) {
            name = &g_evilNames[villain - V_Mendoza];
            format = "The evil @EVILNAME is on his way to @CITYNAME, he set sail from @CITYNAME @NUM days ago.\n";
        } else if (villain >= V_Chatterly) {
            name = &g_criminalNames[villain - V_Chatterly];
            format = "The evil Mr. @NPCNAME is on his way to @CITYNAME, he set sail from @CITYNAME @NUM days ago.\n";
        } else {
            name = &g_topPirateNames[villain];
            format = "The evil @TOP10 is on his way to @CITYNAME, he set sail from @CITYNAME @NUM days ago.\n";
        }
        struct1_appendF(&g_struct1, (char*)format, *name, g_cityNames[cityIndex],
                        g_cityNames[villainShip.startingCity], daysAgo);
        loggedCity = villainShip.startingCity;
    } else {
        if (villainShip.startingCity != cityIndex) {
            return 0;
        }
        int daysAgo = (g_elapsedGameTicks - villainShip.createdTime) * s_gossipDaysPerMonth / TICKS_PER_MONTH + 2;
        int villain = g_villainQuests[g_missions[missionIndex].villainQuestIndex].villain;
        const char* format;
        const stringp* name;
        if (villain >= V_Mendoza) {
            name = &g_evilNames[villain - V_Mendoza];
            format = "The evil @EVILNAME was seen in @CITYNAME, but set sail @NUM days ago in the direction of "
                     "@CITYNAME.\n";
        } else if (villain >= V_Chatterly) {
            name = &g_criminalNames[villain - V_Chatterly];
            format = "The evil Mr. @NPCNAME was seen in @CITYNAME, but set sail @NUM days ago in the direction of "
                     "@CITYNAME.\n";
        } else {
            name = &g_topPirateNames[villain];
            format = "The evil @TOP10 was seen in @CITYNAME, but set sail @NUM days ago in the direction of "
                     "@CITYNAME.\n";
        }
        struct1_appendF(&g_struct1, (char*)format, *name, g_cityNames[cityIndex], daysAgo,
                        g_cityNames[villainShip.destinationCity]);
        loggedCity = villainShip.destinationCity;
    }
    struct1_appendF(&g_struct1, " Hmmmm, I'll note that in my log.\n");
    int questIndex = g_missions[missionIndex].villainQuestIndex;
    AddLogEvent(LE_VillainSeenInCity, loggedCity, g_villainQuests[questIndex].villain, 0);
    if (questIndex > 0) {
        UpdateVillainQuestInfo(questIndex);
    }
    return 1;
}

// The upgrade a city's shipwright offers, fixed per city for the game.
static int GossipUpgradeOfferedIn(int cityIndex)
{
    return (g_cities[cityIndex].daughterBeauty + cityIndex) % s_gossipUpgradeCount;
}

int CommentAboutDaughterOrUpgradeOrGoods(int cityIndex)
{
    int good = -1;
    int bestCity = -1;
    switch (rand() % 3) {
        case 0: {
            int mostTons = 0;
            for (int g = GT_Luxuries; g <= GT_Sugar; ++g) {
                if (g_player.stock[g] > mostTons) {
                    mostTons = g_player.stock[g];
                    good = g;
                }
            }
            if (mostTons < s_gossipMinCargoTons) {
                break;
            }
            int bestValue = 0;
            for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
                if (g_player.favorWithNations[g_cityStats[i].nation] >= 0 && !(g_cityStats[i].flags & CF_Invisible)) {
                    int value = g_cities[i].goodPrices[good] * 1000 /
                                (GetRoughDistanceBetweenCities(i, cityIndex) + s_gossipPriceDistanceBias);
                    if (value > bestValue) {
                        bestValue = value;
                        bestCity = i;
                    }
                }
            }
            if (bestValue == 0) {
                break;
            }
            const char* format;
            if (bestCity == cityIndex) {
                format = "'The best place to sell the @ITEM you're hauling is right here in @CITYNAME, the merchant's "
                         "paying @NUM \x01 per ton.'";
            } else {
                switch (good) {
                    case GT_Luxuries:
                        format = "'The best place to sell the @ITEM you're hauling is a small wealthy city like "
                                 "@CITYNAME, they're paying @NUM \x01 per ton.'";
                        break;
                    case GT_Goods:
                        format = "'The best place to sell the @ITEM you're hauling is a small but prosperous city like "
                                 "@CITYNAME, they're paying @NUM \x01 per ton.'";
                        break;
                    case GT_Spice:
                        format = "'The best place to sell the @ITEM you're hauling is a large wealthy city like "
                                 "@CITYNAME, they're paying @NUM \x01 per ton.'";
                        break;
                    case GT_Sugar:
                        format = "'The best place to sell the @ITEM you're hauling is a large prosperous city like "
                                 "@CITYNAME, they're paying @NUM \x01 per ton.'";
                        break;
                    default:
                        format = "'The best place to sell the @ITEM you're hauling is a city like @CITYNAME, they're "
                                 "paying @NUM \x01 per ton.'";
                        break;
                }
            }
            struct1_setF(&g_struct1, (char*)format, good, g_cityNames[bestCity], g_cities[bestCity].goodPrices[good]);
            return 1;
        }
        case 1: {
            int bestDistance = s_gossipNearbyDistance;
            for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
                if (g_player.favorWithNations[g_cityStats[i].nation] >= 0 && cityIndex != i &&
                    !(g_cityStats[i].flags & (CF_Invisible | CF_UnkIgnored))) {
                    g_curUpgradeOffered = GossipUpgradeOfferedIn(i);
                    if (!(g_ships[0].upgrades & (1 << g_curUpgradeOffered))) {
                        int distance = GetRoughDistanceBetweenCities(i, cityIndex);
                        if (distance < bestDistance) {
                            bestDistance = distance;
                            bestCity = i;
                        }
                    }
                }
            }
            if (bestCity == -1) {
                break;
            }
            struct1_setF(&g_struct1, "'The shipwright in @CITYNAME can upgrade your ship with @UPGRADE if you like. ",
                         g_cityNames[bestCity], GossipUpgradeOfferedIn(bestCity));
            struct1_appendF(&g_struct1, "Your ship will @UPGRADED.'\n", GossipUpgradeOfferedIn(bestCity));
            return 1;
        }
        case 2: {
            int bestDistance = s_gossipNearbyDistance;
            for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
                if (g_player.favorWithNations[g_cityStats[i].nation] >= 0 &&
                    (g_cities[i].daughterBeauty & 3) >= DB_Beautiful &&
                    g_cities[i].romanceProgress < RP_DancedWell && !(g_cityStats[i].flags & CF_Invisible)) {
                    int distance = GetRoughDistanceBetweenCities(i, cityIndex);
                    if (distance < bestDistance) {
                        bestDistance = distance;
                        bestCity = i;
                    }
                }
            }
            if (bestCity == -1) {
                break;
            }
            if (g_cities[bestCity].romanceProgress != RP_None) {
                if (bestCity == cityIndex) {
                    struct1_setF(&g_struct1,
                                 "'I hear you've been introduced to the governor's daughter. Ain't she a real beauty!'");
                    return 1;
                }
                struct1_setF(&g_struct1,
                             "'I hear you've been introduced to the governor of @CITYNAME's daughter? Ain't she a real "
                             "beauty!'",
                             g_cityNames[bestCity]);
                return 1;
            }
            if (bestCity == cityIndex) {
                struct1_setF(&g_struct1,
                             "'Have you been introduced to the governor's daughter? They say she's a real beauty.'");
                return 1;
            }
            struct1_setF(&g_struct1,
                         "'Have you been introduced to the governor of @CITYNAME's daughter? They say she's a real "
                         "beauty.'",
                         g_cityNames[bestCity]);
            return 1;
        }
    }
    return 0;
}

bool CanTalkToPersonInBar(int slot)
{
    switch (slot) {
        case TS_Recruits:
            return g_curRecruitableMen >= s_tavernMinRecruits;
        case TS_MysteriousTraveler:
            return !(g_talkedToInTavern & TP_MysteriousTraveler);
        case TS_Barmaid:
            return !(g_talkedToInTavern & TP_Barmaid);
        case TS_Bartender:
            return !(g_talkedToInTavern & TP_Bartender);
        default:
            return false;
    }
}

int HandleTavernMenuInput(int selected, int* pHovered)
{
    int cursorX = kCursorX;
    int cursorY = kCursorY;
    *pHovered = selected;
    if (cursorX != g_tavernMenuCursorX || cursorY != g_tavernMenuCursorY) {
        *pHovered = FUN_0042c6f0(cursorX, cursorY);
        g_tavernMenuCursorX = cursorX;
        g_tavernMenuCursorY = cursorY;
    }
    if (MOUSE_MODE != 0 && *pHovered != -1) {
        MOUSE_MODE = 0;
        return TC_Person + *pHovered;
    }
    int key = GetInputWithMap1("Menu");
    if (g_bQuitting) {
        return TC_Leave;
    }
    if (key == s_tavernKeyLeft) {
        if (selected < 0 || selected >= TAVERN_SLOT_COUNT) {
            selected = TAVERN_SLOT_COUNT - 1;
            *pHovered = TAVERN_SLOT_COUNT - 1;
        } else {
            *pHovered = selected - 1;
            if (*pHovered < 0) {
                *pHovered = TAVERN_SLOT_COUNT - 1;
            }
        }
        do {
            if (CanTalkToPersonInBar(*pHovered)) {
                break;
            }
            *pHovered = (*pHovered + TAVERN_SLOT_COUNT - 1) % TAVERN_SLOT_COUNT;
        } while (*pHovered != selected);
        if (!CanTalkToPersonInBar(*pHovered)) {
            *pHovered = -1;
        }
    } else if (key == s_tavernKeyRight) {
        if (selected < 0 || selected >= TAVERN_SLOT_COUNT) {
            selected = 0;
            *pHovered = 0;
        } else {
            *pHovered = selected + 1;
            if (*pHovered >= TAVERN_SLOT_COUNT) {
                *pHovered = 0;
            }
        }
        do {
            if (CanTalkToPersonInBar(*pHovered)) {
                break;
            }
            *pHovered = (*pHovered + 1) % TAVERN_SLOT_COUNT;
        } while (*pHovered != selected);
        if (!CanTalkToPersonInBar(*pHovered)) {
            *pHovered = -1;
        }
    } else if (key == s_tavernKeyEnter || key == s_tavernKeySelect) {
        return TC_Person + *pHovered;
    } else if (key == s_tavernKeyEscape) {
        return TC_Leave;
    }
    return TC_None;
}

static void* TavernSceneModel()
{
    switch (g_townSceneModelChoice) {
        case 0:
            return g_townSceneModel0;
        case 1:
            return g_townSceneModel1;
        default:
            return 0;
    }
}

void HighlightTavernPerson(int previous, int current)
{
    if (current < 0 || current >= TAVERN_SLOT_COUNT) {
        current = -1;
    }
    if (previous < 0 || previous >= TAVERN_SLOT_COUNT) {
        previous = -1;
    }
    if (current == previous) {
        return;
    }
    void* lantern = g_fxLanternTemplate;
    void* candle = g_fxCandleTemplate;
    if (previous != -1) {
        void* fx = FUN_004c1210("fx_lantern", s_tavernLanternIndex[previous], lantern, TavernSceneModel());
        if (fx) {
            FUN_004ab0d0(fx, 3, s_tavernFxFadeMs);
            FUN_004ab0d0(fx, 0, -1);
        }
        fx = FUN_004c1210("fx_candle", s_tavernCandleIndex[previous], candle, TavernSceneModel());
        if (fx) {
            FUN_004ab0d0(fx, 4, s_tavernFxFadeMs);
            FUN_004ab0d0(fx, 1, -1);
        }
        NiLight* light =
            static_cast<NiLight*>(FUN_004baaa0(TavernSceneModel())->GetObjectByName(s_tavernLightNames[previous]));
        if (light) {
            light->SetDimmer(s_tavernLightDim);
        }
    }
    if (current != -1) {
        void* fx = FUN_004c1210("fx_lantern", s_tavernLanternIndex[current], lantern, TavernSceneModel());
        if (fx) {
            FUN_004ab0d0(fx, 1, s_tavernFxFadeMs);
            FUN_004ab0d0(fx, 2, -1);
        }
        fx = FUN_004c1210("fx_candle", s_tavernCandleIndex[current], candle, TavernSceneModel());
        if (fx) {
            FUN_004ab0d0(fx, 2, s_tavernFxFadeMs);
            FUN_004ab0d0(fx, 3, -1);
        }
        NiLight* light =
            static_cast<NiLight*>(FUN_004baaa0(TavernSceneModel())->GetObjectByName(s_tavernLightNames[current]));
        if (light) {
            light->SetDimmer(s_tavernLightBright);
        }
    }
}

int ChooseTavernPerson(int command)
{
    int selected = -1;
    if (command != TC_None) {
        selected = command - TC_Person;
    }
    int result;
    do {
        int hovered = -1;
        FUN_00484bd0();
        g_unkDisplayedMessage = s_tavernPromptSize;
        int y;
        if (g_gameFlags & GF_Unknown24) {
            int scale = g_windowWidth * s_tavernPromptSize / 1024;
            g_pCurrentFont = WorldLabelManager;
            float textHeight = (float)FUN_005096b0(g_strBuffer, (int)WorldLabelManager);
            int height = (int)((textHeight * g_windowHeight3 / g_windowHeight + 2.0f) * scale * 0.01f);
            y = g_windowHeight2 - (height & 0xfffe) - s_tavernPromptBottomMargin;
        } else {
            y = s_tavernPromptTop;
        }
        DrawHudText(0, (int)g_strBuffer, g_windowWidth2 / 8, y, s_tavernPromptSize, -1, s_tavernHudTextLeft, -1, 0);
        result = HandleTavernMenuInput(selected, &hovered);
        if (hovered >= 0 && hovered < TAVERN_SLOT_COUNT) {
            if (!CanTalkToPersonInBar(hovered)) {
                hovered = -1;
            } else if (selected != hovered) {
                FUN_004889c0(&g_menuHighlightSound, s_tavernHoverSoundId, -1, -1, -1, -1.0f, -1);
            }
        }
        HighlightTavernPerson(selected, hovered);
        selected = hovered;
        g_tavernHighlightMask = 0;
        if (hovered != -1) {
            g_tavernHighlightMask = 1 << hovered;
        }
        FUN_004d0cd0(0, 0.0f, 0);
    } while (result == TC_None);
    return result;
}

int GetRoomForMoreCrew()
{
    int berths = 0;
    for (int i = 0; i < FLEET_SIZE; ++i) {
        if (g_ships[i].type != -1) {
            int shipBerths = g_shipTypes[g_ships[i].type].maxCrew;
            if (g_ships[i].upgrades & SU_TripleHammocks) {
                shipBerths += shipBerths / 2;
            }
            berths += shipBerths;
        }
    }
    return berths - g_player.crew;
}
