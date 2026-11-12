#include "quest/VillainQuests.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <NiD3DShaderFactory.h>
#include <NiTexture.h>

#include "battle/BattleReset.h"
#include "battle/BattleSetup.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "game/CityQueries.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "platform/MovieAndGamepad.h"
#include "render/BackgroundObjects.h"
#include "render/HudDraw.h"
#include "render/ShipModelSetup.h"
#include "scene/TownScenery.h"
#include "town/TownScene.h"
#include "ui/FFont.h"
#include "ui/Fonts.h"

// A hint is drawn at random among those not given yet; after this many draws of given ones there is none.
static const int s_villainHintTries = 100;
static const int s_villainUpgradeCount = 8;
// Every hint of a quest given (the VQF_ bits below the top bit).
static const int s_villainAllHints = (1 << VILLAIN_QUEST_HINT_COUNT) - 1;
// Farther than any two places on the map.
static const int s_villainFarDistance = 0xffff;
static const int s_villainHideoutSearchDistance = 9999;
static const int s_villainCityLetters = 26;

// The summary screen.
static const int s_villainSummaryScreenId = 0x500;
static const int s_villainSummaryScreenDrawn = 0x1000;
static const int s_villainSummaryBackgroundWidth = 1024;
static const int s_villainSummaryBackgroundHeight = 768;
static const int s_villainSummaryBackgroundFlags = 0x200;
// Angles of HUD models: 2^32 to a full turn.
static const int s_villainSummaryAngle10 = 0x071c71c7;
static const int s_villainSummaryAngle30 = 0x15555555;
static const int s_villainSummaryTextSize = 99;
static const int s_villainSummaryDetailsSize = 55;
static const int s_villainSummaryDetailsWrap = 52;
static const int s_villainSummaryUpgradeSize = 51;
static const int s_villainSummaryUpgradeSpacing = 16;
static const int s_villainSummaryMarkerTextSize = 51;
static const int s_villainSummaryExitTextSize = 68;
static const unsigned int s_villainSummaryMarkerColour = 0xffc00000;
static const int s_villainSummaryHoverSound = 0x36;
static const int s_villainSummaryClickSound = 0x35;
// The exit button's animations.
static const int s_villainSummaryExitIdle = 0;
static const int s_villainSummaryExitHighlighted = 7;
// A quest seen this recently is "last seen" without saying how long ago.
static const int s_villainSummaryRecentTicks = 2 * TICKS_PER_MONTH;
// How long a frame waits at least.
static const int s_villainSummaryFrameSleepMs = 5;

// The world map in lo units, and where pirateInfoBG.dds has it (screen units).
static const int s_villainMapWidth = 462;
static const int s_villainMapHeight = 293;
static const int s_villainMapLeft = 264;
static const int s_villainMapTop = 45;
static const int s_villainMapDrawWidth = 280;
static const int s_villainMapDrawHeight = 222;
static const int s_villainMapBlinkMs = 1000;

// The summary screen's click regions.
enum eVillainSummaryRegion {
    VSR_You = 0,
    VSR_City = 1,
    VSR_Exit = 2,
    VSR_Text = 3,
};

// The defeated top pirate's parchment.
static const int s_defeatedPirateWrap = 38;
static const int s_defeatedPirateTextSize = 75;
static const unsigned int s_defeatedPirateTextColour = 0xff8f661e;
static const int s_defeatedPirateSound = 0x6a;
static const int s_defeatedPirateFirstWaitMs = 1000;
static const int s_defeatedPirateSecondWaitMs = 500;

static __forceinline int RoundHalfTowardZero(double value)
{
    double whole;
    double fraction = modf(value, &whole);
    if (fraction < 0.0) {
        return (int)(whole - (fraction < -0.5 ? 1 : 0));
    }
    return (int)(whole + (fraction > 0.5 ? 1 : 0));
}

int GetRoundedDistance(double xDist, double yDist)
{
    return RoundHalfTowardZero(sqrt(xDist * xDist + yDist * yDist));
}

int AddVillainQuest(eVillainQuestType type, int targetShip, int missionIndex, eVillain villain)
{
    for (int i = 1; i < VILLAIN_QUEST_COUNT; ++i) {
        if (g_villainQuests[i].type <= VQ_None) {
            villianQuest& quest = g_villainQuests[i];
            memset(&quest, 0xff, sizeof(quest));
            quest.type = (short)type;
            quest.targetShip = (short)targetShip;
            quest.missionIndex = (short)missionIndex;
            quest.villain = villain;
            quest.flags = VQF_Active;
            quest.lastSeenTime = g_elapsedGameTicks;
            return i;
        }
    }
    return 0;
}

void UpdateVillainQuestInfo(int questIndex)
{
    villianQuest& quest = g_villainQuests[questIndex];
    if (quest.targetShip > 0) {
        int shipIndex = quest.targetShip;
        quest.lastSeenTime = g_elapsedGameTicks;
        if (shipIndex > 0) {
            const ship& villainShip = g_ships[shipIndex];
            quest.flags |= VQF_LastLocationKnown;
            quest.startingCity = villainShip.startingCity;
            quest.destinationCity = villainShip.destinationCity;
            quest.xPosHi = villainShip.xPosHi;
            quest.yPosHi = villainShip.yPosHi;
        }
    }
}

int GetClosestVillainQuestInfo(int xPosLo, int yPosLo)
{
    int closest = -1;
    int closestDistance = s_villainFarDistance;
    for (int i = 1; i < VILLAIN_QUEST_COUNT; ++i) {
        const villianQuest& quest = g_villainQuests[i];
        if (quest.type == VQ_None || quest.flags < 0 || (quest.flags & s_villainAllHints) == s_villainAllHints) {
            continue;
        }
        int distance;
        if (quest.targetShip != -1) {
            const ship& villainShip = g_ships[quest.targetShip];
            distance = GetRoughDistanceFromComponents(villainShip.yPosHi / 1000 / 1000 - yPosLo,
                                                      villainShip.xPosHi / 1000 / 1000 - xPosLo);
        } else {
            if (quest.missionIndex == -1) {
                continue;
            }
            const mission& questMission = g_missions[quest.missionIndex];
            if (questMission.ship != -1) {
                const ship& villainShip = g_ships[questMission.ship];
                distance = GetRoughDistanceFromComponents(villainShip.yPosHi / 1000 / 1000 - yPosLo,
                                                          villainShip.xPosHi / 1000 / 1000 - xPosLo);
            } else {
                if (questMission.city == -1) {
                    continue;
                }
                const cityStats& city = g_cityStats[questMission.city];
#ifdef PIRATES_BUGFIX
                // The city's position is in lo units already; converting it from hi again leaves 0.
                distance = GetRoughDistanceFromComponents(city.yPosLo - yPosLo, city.xPosLo - xPosLo);
#else
                distance = GetRoughDistanceFromComponents(city.yPosLo / 1000 / 1000 - yPosLo,
                                                          city.xPosLo / 1000 / 1000 - xPosLo);
#endif
            }
        }
        if (distance < closestDistance) {
            closest = i;
            closestDistance = distance;
        }
    }
    if (closest == -1) {
        return 0;
    }
    return GetVillainQuestInfo(closest, -1) != 0 ? closest : 0;
}

int GetVillainQuestInfo(int questIndex, int pirateOrdinal)
{
    villianQuest& quest = g_villainQuests[questIndex];
    int tries = 0;
    int hint;
    for (;;) {
        do {
            hint = rand() % VILLAIN_QUEST_HINT_COUNT;
            if (!(quest.flags & (1 << hint))) {
                break;
            }
        } while (++tries < s_villainHintTries);
        if (tries >= s_villainHintTries) {
            return 0;
        }
        int shipIndex = quest.targetShip;
        g_strBuffer[0] = '\0';
        switch (1 << hint) {
            case VQF_ShipNameKnown: {
                if (shipIndex <= 0 || g_ships[shipIndex].type == -1) {
                    continue;
                }
                GetShipName(shipIndex);
                int villain = quest.villain;
                g_strBuffer[0] = '\0';
                const ship& villainShip = g_ships[shipIndex];
                if (villain >= V_Mendoza) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @EVILNAME sails in the "
                                      "@NATIONALITY @SHIPTYPE '@SHIPNAME'.\n",
                                      g_playerName, g_evilNames[villain - V_Mendoza], villainShip.nation,
                                      villainShip.type, g_sTmpShipName);
                } else if (villain >= V_Chatterly) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that Mr. @NPCNAME sails in the "
                                      "@NATIONALITY @SHIPTYPE '@SHIPNAME'.\n",
                                      g_playerName, g_criminalNames[villain - V_Chatterly], villainShip.nation,
                                      villainShip.type, g_sTmpShipName);
                } else {
                    if (pirateOrdinal != -1) {
                        g_struct1.SetText("@PCNAME, you may be interested in some information about the "
                                          "@ORDINAL most notorious pirate @TOP10:",
                                          g_playerName, pirateOrdinal, g_topPirateNames[villain]);
                    } else {
                        g_struct1.SetText("@PCNAME, you may be interested in some information about @TOP10:",
                                          g_playerName, g_topPirateNames[villain]);
                    }
                    g_struct1.AppendText(" @TOP10 sails in the Pirate @SHIPTYPE '@SHIPNAME'.\n",
                                         g_topPirateNames[quest.villain], villainShip.type, g_sTmpShipName);
                }
                break;
            }
            case VQF_ShipUpgradeKnown: {
                if (!(quest.flags & VQF_ShipNameKnown)) {
                    continue;
                }
                short upgrades = g_ships[shipIndex].upgrades;
                g_strBuffer[0] = '\0';
                int villain = quest.villain;
                if (upgrades != 0) {
                    int upgrade;
                    for (upgrade = 0; upgrade < s_villainUpgradeCount; ++upgrade) {
                        if (upgrades & (1 << upgrade)) {
                            break;
                        }
                    }
                    if (villain >= V_Mendoza) {
                        g_struct1.SetText("@PCNAME, you may be interested to know that @EVILNAME's ship has "
                                          "been upgraded with @UPGRADE.\n",
                                          g_playerName, g_evilNames[villain - V_Mendoza], upgrade);
                    } else if (villain >= V_Chatterly) {
                        g_struct1.SetText("@PCNAME, you may be interested to know that Mr. @NPCNAME's ship has "
                                          "been upgraded with @UPGRADE.\n",
                                          g_playerName, g_criminalNames[villain - V_Chatterly], upgrade);
                    } else if (pirateOrdinal != -1) {
                        g_struct1.SetText("@PCNAME, you may be interested to know that the @ORDINAL most "
                                          "notorious pirate @TOP10's ship has been upgraded with @UPGRADE.\n",
                                          g_playerName, pirateOrdinal, g_topPirateNames[villain], upgrade);
                    } else {
                        g_struct1.SetText("@PCNAME, you may be interested to know that @TOP10's ship has been "
                                          "upgraded with @UPGRADE.\n",
                                          g_playerName, g_topPirateNames[villain], upgrade);
                    }
                } else if (villain >= V_Mendoza) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @EVILNAME's ship has no "
                                      "special upgrades.\n",
                                      g_playerName, g_evilNames[villain - V_Mendoza]);
                } else if (villain >= V_Chatterly) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that Mr. @NPCNAME's ship has no "
                                      "special upgrades.\n",
                                      g_playerName, g_criminalNames[villain - V_Chatterly]);
                } else if (pirateOrdinal != -1) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that the @ORDINAL most notorious "
                                      "pirate @TOP10's ship has no special upgrades.\n",
                                      g_playerName, pirateOrdinal, g_topPirateNames[villain]);
                } else {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @TOP10's ship has no "
                                      "special upgrades.\n",
                                      g_playerName, g_topPirateNames[villain]);
                }
                break;
            }
            case VQF_BaseCityKnown: {
                if (quest.baseCity == -1) {
                    quest.flags |= VQF_BaseCityKnown;
                    continue;
                }
                int villain = quest.villain;
                int city = quest.baseCity;
                g_strBuffer[0] = '\0';
                if (villain >= V_Mendoza) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @EVILNAME is based in the "
                                      "city of @CITYNAME.\n",
                                      g_playerName, g_evilNames[villain - V_Mendoza], g_cityNames[city]);
                } else if (villain >= V_Chatterly) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that Mr. @NPCNAME is based in the "
                                      "city of @CITYNAME.\n",
                                      g_playerName, g_criminalNames[villain - V_Chatterly], g_cityNames[city]);
                } else if (pirateOrdinal != -1) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that the @ORDINAL most notorious "
                                      "pirate @TOP10 is based in the city of @CITYNAME.\n",
                                      g_playerName, pirateOrdinal, g_topPirateNames[villain], g_cityNames[city]);
                } else {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @TOP10 is based in the city "
                                      "of @CITYNAME.\n",
                                      g_playerName, g_topPirateNames[villain], g_cityNames[city]);
                }
                g_cityStats[quest.baseCity].flags = (eCityFlags)(g_cityStats[quest.baseCity].flags | CF_Unknown8);
                break;
            }
            case VQF_SpecialMoveKnown: {
                if (quest.specialMove == -1) {
                    quest.flags |= VQF_SpecialMoveKnown;
                    continue;
                }
                int villain = quest.villain;
                g_strBuffer[0] = '\0';
                if (villain >= V_Mendoza) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @EVILNAME has a "
                                      "lightning-quick @DUELINGSKILL dueling skill.\n",
                                      g_playerName, g_evilNames[villain - V_Mendoza], quest.specialMove);
                } else if (villain >= V_Chatterly) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that Mr. @NPCNAME has a "
                                      "lightning-quick @DUELINGSKILL dueling skill.\n",
                                      g_playerName, g_criminalNames[villain - V_Chatterly], quest.specialMove);
                } else if (pirateOrdinal != -1) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that the @ORDINAL most notorious "
                                      "pirate @TOP10 has a lightning-quick @DUELINGSKILL dueling skill.\n",
                                      g_playerName, pirateOrdinal, g_topPirateNames[villain], quest.specialMove);
                } else {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @TOP10 has a lightning-quick "
                                      "@DUELINGSKILL dueling skill.\n",
                                      g_playerName, g_topPirateNames[villain], quest.specialMove);
                }
                break;
            }
            case VQF_HideoutLocationKnown: {
                if (quest.hideoutXPosLo == -1) {
                    quest.flags |= VQF_HideoutLocationKnown;
                    continue;
                }
                int city = GetClosestCity(quest.hideoutXPosLo, quest.hideoutYPosLo, ALL_NATIONS,
                                          s_villainHideoutSearchDistance,
                                          CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort);
                int villain = quest.villain;
                g_strBuffer[0] = '\0';
                if (villain >= V_Mendoza) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @EVILNAME has a hideout "
                                      "near the city of @CITYNAME.\n",
                                      g_playerName, g_evilNames[villain - V_Mendoza], g_cityNames[city]);
                } else if (villain >= V_Chatterly) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that Mr. @NPCNAME has a hideout "
                                      "near the city of @CITYNAME.\n",
                                      g_playerName, g_criminalNames[villain - V_Chatterly], g_cityNames[city]);
                } else if (pirateOrdinal != -1) {
                    g_struct1.SetText("@PCNAME, you may be interested to know that the @ORDINAL most notorious "
                                      "pirate @TOP10 has a hideout near the city of @CITYNAME.\n",
                                      g_playerName, pirateOrdinal, g_topPirateNames[villain], g_cityNames[city]);
                } else {
                    g_struct1.SetText("@PCNAME, you may be interested to know that @TOP10 has a hideout near "
                                      "the city of @CITYNAME.\n",
                                      g_playerName, g_topPirateNames[villain], g_cityNames[city]);
                }
                break;
            }
            case VQF_LastLocationKnown:
                quest.flags |= VQF_LastLocationKnown;
                continue;
        }
        break;
    }
    quest.flags |= 1 << hint;
    return g_strBuffer[0] != '\0' ? questIndex : 0;
}

void SummarizeVillainQuest(int questIndex)
{
    const villianQuest& quest = g_villainQuests[questIndex];
    switch (quest.type) {
        case VQ_HuntPirate:
            g_struct1.AppendText("@ORDINAL ranked pirate", g_topPirates[quest.villain].ordinal);
            break;
        case VQ_ApprehendCriminal:
            g_struct1.AppendText("Wanted Criminal");
            break;
        case VQ_HuntMendoza:
            g_struct1.AppendText("Kidnapped the Governor of @CITYNAME's Daughter",
                                 g_cityNames[g_missions[quest.missionIndex].city]);
            break;
        case VQ_HuntRaymondo:
            g_struct1.AppendText("Has information regarding your lost @RELATIVE", g_player.nRelativesFound);
            break;
        case VQ_HuntMontalban:
            g_struct1.AppendText("Evil villain who wronged your family");
            break;
        default:
            g_struct1.AppendText("Evil Spaniard");
            break;
    }
}

SceneModel* CreateVillainModel(int villain)
{
    String fileName;
    switch (villain) {
        case V_HenryMorgan:
            fileName = "henry_morgan.kfm";
            break;
        case V_Blackbeard:
            fileName = "blackbeard.kfm";
            break;
        case V_CaptainKidd:
            fileName = "william_kidd.kfm";
            break;
        case V_JeanLafitte:
            fileName = "jean_lafitte.kfm";
            break;
        case V_StedeBonnet:
            fileName = "stede_bonnet.kfm";
            break;
        case V_LOlonnais:
            fileName = "lolonnais.kfm";
            break;
        case V_RocBrasiliano:
            fileName = "roc_brasiliano.kfm";
            break;
        case V_BartRoberts:
            fileName = "bart_roberts.kfm";
            break;
        case V_JackRackham:
            fileName = "jack_rackham.kfm";
            break;
        case V_Chatterly:
            fileName = "quest_degenerate.kfm";
            break;
        case V_Farthingsworth:
            fileName = "quest_embezzler.kfm";
            break;
        case V_Connery:
            fileName = "quest_spy.kfm";
            break;
        case V_Shawshank:
            fileName = "quest_extortionist.kfm";
            break;
        case V_Faulkes:
            fileName = "quest_traitor.kfm";
            break;
        case V_Mendoza:
            fileName = "evil_foreigner_s04.kfm";
            break;
        case V_Raymondo:
            fileName = "evil_foreigner_s03.kfm";
            break;
        case V_Montalban:
            fileName = "uber_villain.kfm";
            break;
    }
    return new SceneModel(fileName.m_chars, 0, g_pInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
}

int ScaleToRange(int value, int origin, int range, int size, int offset)
{
    return RoundHalfTowardZero((double)(value - origin) / range * size) + offset;
}

void ShowVillainQuestSummary(int questIndex)
{
    villianQuest& quest = g_villainQuests[questIndex];
    int shipIndex = quest.targetShip;
    int mapCity = -1;
    int hovered = -1;
    bool wasPaused = (g_gameFlags & GF_UnkPaused) != 0;
    g_gameFlags &= ~GF_UnkPaused;
    SceneModelPtr spVillain;
    SceneModelPtr spXMark;
    SceneModelPtr spTownIcon;
    SceneModelPtr spShip;
    SceneModelPtr spExit;
    bool done = false;
    int exitAnimation = s_villainSummaryExitIdle;
    NiD3DShaderFactory::UpdateGlobalShaderConstant("f4Depths", sizeof(g_f4DepthsOverlay), g_f4DepthsOverlay);
    spVillain = CreateVillainModel(quest.villain);
    spXMark = new SceneModel("xMark.dds", 0, g_pInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    spTownIcon = new SceneModel("townIcon_0.dds", 0, g_pInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    spExit = new SceneModel("button_continueExit.kfm", 0, g_pInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_screenStack[g_screenDepth] = g_screenId;
    ++g_screenDepth;
    g_screenId = s_villainSummaryScreenId;
    if (shipIndex > 0 && g_ships[shipIndex].type != -1) {
        const ship& villainShip = g_ships[shipIndex];
        spShip = g_shipTypeModels[villainShip.type % 9].Clone(0);
        spShip->m_pParent = g_pInterfaceRoot;
        spShip->m_pLowDetail->m_pParent = g_pInterfaceRoot;
        spShip->SetLitNode(spShip->GetRoot());
        spShip->SetUnk4c(true);
        spShip->SetHullDamage(villainShip.hullDamage);
        spShip->SetSailDamage(villainShip.sailDamage);
        spShip->SetCopperPlating((unsigned char)(villainShip.upgrades & SU_CopperPlating));
        FUN_004bc7e0(spShip, g_nationCodes[villainShip.nation], (char)FUN_0045a120(shipIndex),
                     shipIndex < FLEET_SIZE);
        SetAlphaTestReference(spShip->GetRoot(), 0x80);
        int villain = quest.villain;
        g_strBuffer[0] = '\0';
        if (villain >= V_HenryMorgan && villain <= V_JackRackham) {
            switch (villain) {
                case V_HenryMorgan:
                    strcpy(g_strBuffer, "henrymorgan");
                    break;
                case V_Blackbeard:
                    strcpy(g_strBuffer, "blackbeard");
                    break;
                case V_CaptainKidd:
                    strcpy(g_strBuffer, "williamkidd");
                    break;
                case V_JeanLafitte:
                    strcpy(g_strBuffer, "jeanlafitte");
                    break;
                case V_StedeBonnet:
                    strcpy(g_strBuffer, "stedebonnet");
                    break;
                case V_LOlonnais:
                    strcpy(g_strBuffer, "l'ollonnais");
                    break;
                case V_RocBrasiliano:
                    strcpy(g_strBuffer, "rocbrasiliano");
                    break;
                case V_BartRoberts:
                    strcpy(g_strBuffer, "bartroberts");
                    break;
                case V_JackRackham:
                    strcpy(g_strBuffer, "jackrackham");
                    break;
            }
        } else if (villain >= V_Mendoza && villain <= V_Montalban) {
            strcpy(g_strBuffer, "ubervillain");
        }
        if (g_strBuffer[0] != '\0') {
            spShip->FUN_004bc950(g_strBuffer, -1);
        }
    }
    PushWorldLightsOn();
    g_bUnkSceneLightsAttached = 1;
    if (shipIndex != -1) {
        GetShipName(shipIndex);
    }
    do {
        kRegionN = 0;
        int backgroundWidth = s_villainSummaryBackgroundWidth;
        int backgroundHeight = s_villainSummaryBackgroundHeight;
        NiTexture* background = FUN_004cddf0("pirateInfoBG.dds", 0, 0, &backgroundWidth, &backgroundHeight);
        kHudQuad(background, 0, 0, backgroundWidth, backgroundHeight, 0, 0, g_windowWidth2, g_windowHeight2,
                 0xffffffff, s_villainSummaryBackgroundFlags);
        g_screenId |= s_villainSummaryScreenDrawn;
        FUN_004bbb80(-200, g_windowWidth2 / 8 - 10, g_windowHeight2 / 2 - 64, spVillain, s_villainSummaryAngle10, 0,
                     0, 280, 0, g_currentScaledInputLogTimeMs);
        int textLeft = g_windowWidth2 / 8 - 20;
        int textTop = g_windowHeight2 / 2 - g_windowHeight2 / 3 - 48;
        AddClickRegion(VSR_Text, textLeft, textTop, g_windowWidth2 / 4 - 32 + textLeft,
                       textTop + g_windowHeight2 / 3);
        int villain = quest.villain;
        if (villain >= V_Mendoza) {
            g_struct1.SetText("@EVILNAME", g_evilNames[villain - V_Mendoza]);
        } else if (villain >= V_Chatterly) {
            g_struct1.SetText("Mr. @CHAR. @NPCNAME", (char)('A' + quest.missionIndex % s_villainCityLetters),
                              g_criminalNames[villain - V_Chatterly]);
        } else {
            g_struct1.SetText("@TOP10", g_topPirateNames[villain]);
        }
        DrawHudText(NULL, g_strBuffer, 30, g_windowHeight2 / 2 - 40, s_villainSummaryTextSize, 0xffffffff,
                    HUD_ALIGN_LEFT, -1, 0);
        g_strBuffer[0] = '\0';
        SummarizeVillainQuest(questIndex);
        strcat(g_strBuffer, "\n");
        if ((quest.flags & VQF_BaseCityKnown) && quest.baseCity != -1) {
            g_struct1.AppendText("Home port: @CITYNAME", g_cityNames[quest.baseCity]);
            strcat(g_strBuffer, "\n");
            mapCity = quest.baseCity;
        }
        if ((quest.flags & VQF_SpecialMoveKnown) && quest.specialMove != -1) {
            g_struct1.AppendText("Special dueling skill: @DUELINGSKILL", quest.specialMove);
            strcat(g_strBuffer, "\n");
        }
        if ((quest.flags & VQF_LastLocationKnown) && quest.destinationCity != -1) {
            if (quest.startingCity == quest.destinationCity) {
                if (quest.lastSeenTime > g_elapsedGameTicks - s_villainSummaryRecentTicks) {
                    g_struct1.AppendText("Last seen in @CITYNAME.", g_cityNames[quest.destinationCity]);
                } else {
                    g_struct1.AppendText("Last seen in @CITYNAME, @NUM months ago.",
                                         g_cityNames[quest.destinationCity],
                                         (g_elapsedGameTicks - quest.lastSeenTime) / TICKS_PER_MONTH);
                }
            } else if (quest.lastSeenTime > g_elapsedGameTicks - s_villainSummaryRecentTicks) {
                g_struct1.AppendText("Last seen traveling from @CITYNAME to @CITYNAME.",
                                     g_cityNames[quest.startingCity], g_cityNames[quest.destinationCity]);
            } else {
                g_struct1.AppendText("Last seen traveling from @CITYNAME to @CITYNAME, @NUM months ago.",
                                     g_cityNames[quest.startingCity], g_cityNames[quest.destinationCity],
                                     (g_elapsedGameTicks - quest.lastSeenTime) / TICKS_PER_MONTH);
            }
            mapCity = quest.destinationCity;
        }
        WordWrap(s_villainSummaryDetailsWrap, 0);
        DrawHudText(NULL, g_strBuffer, 30, g_windowHeight2 / 2 - 8, s_villainSummaryDetailsSize, 0xffffffff,
                    HUD_ALIGN_LEFT, -1, 0);
        if (shipIndex > 0) {
            const ship& villainShip = g_ships[shipIndex];
            if (villainShip.type != -1 && (quest.flags & VQF_ShipNameKnown)) {
                int xOffset;
                int size;
                int angle;
                int yOffset;
                GetShipHudModelPose(&xOffset, &size, &angle, &yOffset, (eShipType)villainShip.type);
                FUN_004bbb80(-30, 75, g_windowHeight2 * 7 / 8 + yOffset, spShip, angle - s_villainSummaryAngle30,
                             -s_villainSummaryAngle10, 0, size, -1, 0)
                    ->SetAnimationTime(0, g_currentScaledInputLogTimeMs);
                g_struct1.SetText("Sails on the @SHIPTYPE: '@SHIPNAME'", villainShip.type, g_sTmpShipName);
                DrawHudText(NULL, g_strBuffer, 30, g_windowHeight2 * 7 / 8 - 120, s_villainSummaryTextSize,
                            0xffffffff, HUD_ALIGN_LEFT, -1, 0);
                if (quest.flags & VQF_ShipUpgradeKnown) {
                    int row = 0;
                    for (int upgrade = 0; upgrade < s_villainUpgradeCount; ++upgrade) {
                        if (villainShip.upgrades & (1 << upgrade)) {
                            DrawSceneModelScaled(&g_upgradeIconModels[upgrade], g_windowWidth2 / 4,
                                                 g_windowHeight2 * 7 / 8 - 90 + row, 60.0f);
                            g_struct1.SetText("@UPGRADE", upgrade);
                            DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 4 + 20, g_windowHeight2 * 7 / 8 - 88 + row,
                                        s_villainSummaryUpgradeSize, 0xffffffff, HUD_ALIGN_LEFT, -1, 0);
                            row += s_villainSummaryUpgradeSpacing;
                        }
                    }
                }
            }
        }
        int cityX;
        int cityY;
#ifdef PIRATES_BUGFIX
        // With no city known mapCity is -1, and the original marks whatever lies before g_cityStats.
        if (mapCity != -1)
#endif
        {
            const cityStats& city = g_cityStats[mapCity];
            cityX = ScaleToRange(city.xPosLo, 0, s_villainMapWidth, s_villainMapDrawWidth, s_villainMapLeft);
            cityY = ScaleToRange(s_villainMapHeight - 1 - city.yPosLo, 0, s_villainMapHeight, s_villainMapDrawHeight,
                                 s_villainMapTop);
            if ((unsigned int)g_currentScaledInputLogTimeMs % s_villainMapBlinkMs < s_villainMapBlinkMs / 2) {
                DrawSceneModelScaled(spXMark, cityX, cityY, 40.0f);
            }
            AddClickRegion(VSR_City, cityX, cityY, cityX + 10, cityY + 10);
        }
        int youX = ScaleToRange(g_ships[0].xPosHi / 1000, 0, s_villainMapWidth * 1000, s_villainMapDrawWidth,
                                s_villainMapLeft);
        int youY = ScaleToRange(s_villainMapHeight - 1 - g_ships[0].yPosHi / 1000000, 0, s_villainMapHeight,
                                s_villainMapDrawHeight, s_villainMapTop);
        DrawSceneModelScaled(spTownIcon, youX - 7, youY - 7, 40.0f);
        AddClickRegion(VSR_You, youX - 9, youY - 9, youX + 9, youY + 9);
        FUN_004bbb80(-10, g_windowWidth2 - 21, g_windowHeight2 - 21, spExit, 0, 0, 0, 60, exitAnimation,
                     g_currentScaledInputLogTimeMs);
        int exitLeft = g_windowWidth2 - 43;
        int exitTop = g_windowHeight2 - 35;
        AddClickRegion(VSR_Exit, exitLeft, exitTop, exitLeft + 38, exitTop + 28);
        if (kCursorX != -1 || kCursorY != -1) {
            int region = HitTestClickRegions(kCursorX, kCursorY);
            if (hovered != region) {
                if (hovered == VSR_Exit) {
                    exitAnimation = s_villainSummaryExitIdle;
                } else if (region == VSR_Exit) {
                    exitAnimation = s_villainSummaryExitHighlighted;
                }
                if (region != VSR_Text && hovered == -1) {
                    FUN_004889c0(&g_menuHighlightSound, s_villainSummaryHoverSound, -1, -1, -1, -1.0f, -1);
                }
            }
            hovered = region;
        }
        switch (hovered) {
            case VSR_You:
                g_struct1.SetText("You are here.");
                DrawHudText(NULL, g_strBuffer, youX + 3, youY - 10, s_villainSummaryMarkerTextSize,
                            s_villainSummaryMarkerColour, HUD_ALIGN_CENTRED, -1, 0);
                break;
            case VSR_City:
                g_struct1.SetText("@CITYNAME", g_cityNames[mapCity]);
                DrawHudText(NULL, g_strBuffer, cityX, cityY - 15, s_villainSummaryMarkerTextSize,
                            s_villainSummaryMarkerColour, HUD_ALIGN_CENTRED, -1, 0);
                break;
            case VSR_Exit:
                g_struct1.SetText("Exit");
                DrawHudText(NULL, g_strBuffer, g_windowWidth2 - 26, g_windowHeight2 - 46, s_villainSummaryExitTextSize,
                            0xffffffff, HUD_ALIGN_CENTRED, -1, 0);
                break;
        }
        FUN_004d0cd0(0, 0.0f, 0);
        Sleep(s_villainSummaryFrameSleepMs);
        int key = GetRawInput(NULL);
        if (key == VK_ESCAPE || key == INPUT_KEY_REGION + VSR_Exit) {
            FUN_004889c0(&g_menuSelectSound, s_villainSummaryClickSound, -1, -1, -1, -1.0f, -1);
            done = true;
        }
    } while (!g_bQuitting && !done);
    spVillain = 0;
    spXMark = 0;
    spTownIcon = 0;
    spShip = 0;
    NiD3DShaderFactory::UpdateGlobalShaderConstant("f4Depths", sizeof(g_f4DepthsDefault), g_f4DepthsDefault);
    if (wasPaused) {
        g_gameFlags |= GF_UnkPaused;
    }
    --g_screenDepth;
    g_screenId = g_screenStack[g_screenDepth];
    PopWorldLights();
    g_bUnkSceneLightsAttached = 1;
    FlushInput();
}

// The parchment with the portrait and the text, over the snapshot of the screen.
static __forceinline void DrawDefeatedTopPirateParchment(NiTexture* snapshot, int snapshotWidth, int snapshotHeight,
                                                         int topPirate, const char* text, int textY)
{
    kHudQuad(snapshot, 0, 0, snapshotWidth, snapshotHeight, 0, 0, g_windowWidth2, g_windowHeight2, 0xffffffff, 0);
    int width = 1024;
    int height = 512;
    NiTexture* parchment = FUN_004cddf0("bigParchment.dds", 0, 0, &width, &height);
    kHudQuad(parchment, 0, 0, width, height, 20, g_windowHeight2 / 7, 640, 320, 0xffffffff, 0);
    width = 256;
    height = 256;
    NiTexture* portrait = FUN_004cddf0(g_topPiratePortraitNames[topPirate], 0, 0, &width, &height);
    kHudQuad(portrait, 0, 0, width, height, 126, 128, 120, 122, 0xffffffff, 0);
    g_unkDisplayedMessage = s_defeatedPirateTextSize;
    DrawHudText(NULL, text, 242, textY, s_defeatedPirateTextSize, s_defeatedPirateTextColour, HUD_ALIGN_LEFT, -1, 0);
}

// One stroke of the cross over the portrait.
static __forceinline void DrawDefeatedTopPirateCross(const char* image)
{
    int width = 256;
    int height = 256;
    NiTexture* cross = FUN_004cddf0(image, 0, 0, &width, &height);
    kHudQuad(cross, 0, 0, width, height, 136, 128, 120, 122, 0xffffffff, 0);
}

void ShowDefeatedTopPirateAnimation(int topPirate)
{
    String text;
    g_struct1.SetText("The sordid career of the @ORDINAL most notorious pirate: @TOP10, has come to an end!\n",
                      g_mostRecentTopPirateDefeatedOrdinal, g_topPirateNames[topPirate]);
    WordWrap(s_defeatedPirateWrap, 0);
    text = g_strBuffer;
    int scale = g_windowWidth * g_unkDisplayedMessage / 1024;
    g_pCurrentFont = WorldLabelManager;
    int textHeight =
        (int)((MeasureTextHeight(text.m_chars, WorldLabelManager) * g_windowHeight3 / g_windowHeight + 2.0f) * scale *
              0.01f);
    FlushInput();
    int snapshotWidth = 0;
    int snapshotHeight = 0;
    NiPointer<NiTexture> spSnapshot = FUN_004cddf0("snap", 0, 0, &snapshotWidth, &snapshotHeight);
    int textY = 189 - textHeight / 2;
    g_pCurrentFont = WorldLabelManager;
    DrawDefeatedTopPirateParchment(spSnapshot, snapshotWidth, snapshotHeight, topPirate, text.m_chars, textY);
    FUN_004d0cd0(0, 0.0f, 0);
    int key = WaitForKey(s_defeatedPirateFirstWaitMs);
    UnkPlaySound1(0, -1, -1, s_defeatedPirateSound, -1, -1, -1.0f);
    DrawDefeatedTopPirateParchment(spSnapshot, snapshotWidth, snapshotHeight, topPirate, text.m_chars, textY);
    DrawDefeatedTopPirateCross("x_1.dds");
    FUN_004d0cd0(0, 0.0f, 0);
    if (key == 0 && WaitForKey(s_defeatedPirateSecondWaitMs) == 0) {
        int input;
        do {
            DrawDefeatedTopPirateParchment(spSnapshot, snapshotWidth, snapshotHeight, topPirate, text.m_chars, textY);
            DrawDefeatedTopPirateCross("x_1.dds");
            DrawDefeatedTopPirateCross("x_2.dds");
            FUN_004d0cd0(0, 0.0f, 0);
            input = GetInputWithMap1("Duel");
        } while (input == 0 && !g_bQuitting);
    }
}
