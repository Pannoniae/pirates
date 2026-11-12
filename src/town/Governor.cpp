#include "town/Governor.h"

#include <stdlib.h>
#include <string.h>

#include "audio/TimeOfDayAudio.h"
#include "core/TextFormat.h"
#include "dance/Dance.h"
#include "duel/Duel.h"
#include "game/CrewAllocation.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/CityQueries.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "quest/DeliveryMissions.h"
#include "quest/Missions.h"
#include "quest/TreasureMaps.h"
#include "render/EffectManager.h"
#include "render/SceneLighting.h"
#include "render/Sky.h"
#include "sailing/MoveShip.h"
#include "scene/PlunderScene.h"
#include "scene/Promotion.h"
#include "terrain/LandscapeConfig.h"
#include "town/MerchantAndLoot.h"
#include "town/Tavern.h"
#include "town/TownGossip.h"
#include "town/TownLeaders.h"
#include "town/TownScene.h"
#include "ui/MapScreen.h"
#include "ui/MessageBox.h"

// The governor's animations (FUN_004841b0).
enum eGovernorAnimation {
    GOVERNOR_ANIM_GREETING = 1000,
    GOVERNOR_ANIM_RESCUED = 1005,
    GOVERNOR_ANIM_OFFER = 1010,       // a letter of marque, or a promotion up to captain
    GOVERNOR_ANIM_NEWS = 1020,
    GOVERNOR_ANIM_MAP = 1030,
    GOVERNOR_ANIM_SHIP = 1040,
    GOVERNOR_ANIM_PLEASED = 1060,
    GOVERNOR_ANIM_OFFER_HIGH = 1070,  // a promotion above captain
    GOVERNOR_ANIM_KIDNAPPED = 1080,
    GOVERNOR_ANIM_RESCUE_ACCEPTED = 1086,
    GOVERNOR_ANIM_RESCUE_REFUSED = 1088,
    GOVERNOR_ANIM_PAYMENT = 1090,     // a price named, or an estate granted
    GOVERNOR_ANIM_FAREWELL = 1478,
    GOVERNOR_ANIM_FAREWELL_BRIEF = 1498,
};

// How the visit ends: no farewell (the daughter or the governor has closed it already), a brief one (the daughter
// did not come in), or the governor's.
enum eGovernorFarewell {
    GOVERNOR_FAREWELL_NONE = -1,
    GOVERNOR_FAREWELL_BRIEF = 0,
    GOVERNOR_FAREWELL = 1,
};

static const float s_governorBoxAnchor = -0.5f;
static const int s_governorNoTimeout = -1;
static const int s_governorWaitTimeout = 9999;
static const int s_governorWeddingTimeout = 99999;
static const int s_governorDaughterTop = 8;
// In these languages (the English ones) the lists run on in a sentence; the others put each item on a line.
static const int s_governorRunOnLanguageFirst = LANGUAGE_ENGLISH_US;
static const int s_governorRunOnLanguageLast = 11;
// The log events the governor looks back over for the player's deeds (pleasing, then offending), at most two told.
static const int s_governorPleasedEvents = 15;
static const int s_governorOffendedEvents = 16;
static const int s_governorMaxEventsTold = 2;
// A letter of marque costs 250 gold, doubled for each other nation's commission the player holds, less 250 for
// each point of favor, at most 5000; with disfavor, 1000 for each point to be forgiven. Free on the easiest level.
static const int s_governorLetterBaseCost = 250;
static const int s_governorLetterCostPerFavor = 250;
static const int s_governorLetterMaxCost = 5000;
static const int s_governorPardonCostPerDisfavor = 1000;
static const int s_governorFavorForLetter = 3;  // the letter is given unasked
static const int s_governorAcresPerFavor = 50;
static const int s_governorPromotionSound = 65;
static const int s_governorMapReach = 250;
static const int s_governorShortDistance = 30;
static const int s_governorMapWaitMs = 500;
static const int s_governorBlockadeMinDistance = 8;
static const int s_governorShipClasses = 9;  // the ship types are three tiers of nine classes
static const int s_governorBrigManeuverability = 2;
static const int s_governorTraderManeuverability = 1;
static const int s_governorTraderCargo = 10;
static const int s_governorTraderGold = 500;
static const int s_governorTraderGoldSpread = 100;
static const int s_governorTraderHeadStart = 150;  // MoveShip calls
static const int s_governorShipHighlight = 0x1000;
static const int s_governorDeliveryReach = 154;
static const int s_governorAnyDistance = 9999;
static const int s_governorCameraModeTown = 10;
static const int s_governorDuelMusic = 9;
static const int s_governorWeddingMusic = 7;
static const float s_governorMusicFade = 2.0f;
static const float s_governorFirstWeddingFade = 1.0f;
static const float s_governorWeddingFade = 8.0f;
static const int s_daughterRescueDanceScore = 500;
static const int s_daughterJewelryDanceScore = 250;
static const int s_daughterGiftScorePerLevel = 100;
static const int s_daughterMinGift = 1;
static const int s_daughterMaxGift = 5;
static const int s_daughterMaxLostCityMaps = 4;

static __forceinline bool GovernorListsRunOn()
{
    return g_struct1.m_language >= s_governorRunOnLanguageFirst && g_struct1.m_language <= s_governorRunOnLanguageLast;
}

// The player's rank with the nation, as the governor reads it (a byte of the 16-bit entry).
static __forceinline unsigned char RankWith(int nation)
{
    return (unsigned char)g_player.promotions[nation];
}

// g_warPeace is by nation, then the other nation, eight of each.
static __forceinline eWarPeace RelationOf(int nation, int other)
{
    return g_warPeace[nation * 8 + other];
}

static __forceinline int ShowGovernorBox(int x, int y, int timeout)
{
    return UnkShowMsgOrAskPlayer(x, y, "", 0, timeout, (void*)FUN_00484bd0, 0, -1, 0, 0);
}

// The town scene's sounds for the city last visited, by its nation and its daughter's beauty.
static __forceinline void StartGovernorSceneSounds(int a3)
{
    FUN_004a7cd0(g_cityStats[g_lastCityVisited].nation, g_cities[g_lastCityVisited].daughterBeauty % 4, a3);
}

static __forceinline void RestoreTownCamera()
{
    if (g_unkTownCameraModel == 0) {
        PopCamera();
    } else {
        FUN_004ae5b0(g_unkTownCameraModel, "Camera All");
    }
}

void SpeakToLeader(int cityIndex)
{
    FUN_004890c0(&g_unkDialogSound4);
    cityStats& stats = g_cityStats[cityIndex];
    city& town = g_cities[cityIndex];
    if (stats.type == CT_PirateHaven) {
        SpeakToPirateCaptain(cityIndex);
        return;
    }
    if (stats.type == CT_Settlement) {
        SpeakToMayor(cityIndex);
        return;
    }
    if (stats.nation == NAT_Jesuit) {
        SpeakToAbbot(cityIndex);
        return;
    }
    if (stats.nation == NAT_Indian) {
        SpeakToIndianChief(cityIndex);
        return;
    }
    if (stats.nation > NAT_Dutch) {
        return;
    }

    StartGovernorSceneSounds(0);
    g_gameFlags |= GF_Unknown24;
    int romance = town.romanceProgress;
    g_tavernHighlightMask = 0;
    FUN_004842d0("", 1);
    FUN_00482e60(1, cityIndex);
    int farewell;
    int atWarMask;
    int enemies;
    int enemyCity;
    int enemyDistance;
    // The player's deeds the governor praised; later what the daughter's gift returned. Either keeps the nation's
    // errand from being offered.
    int rewarded;
    int standing;
    int beauty;
    int danceRank;

    if (romance == RP_Rescued) {
        FUN_004841b0(GOVERNOR_ANIM_RESCUED);
        g_struct1.SetText("'Father, brave @RANK @PCNAME has rescued me from the evil Colonel Mendoza!'\n",
                          RankWith(stats.nation), g_playerName);
        WordWrap(48, 0);
        ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorNoTimeout);
        StopTownDialogSounds();
        town.totalDanceScore += s_daughterRescueDanceScore;
        town.romanceProgress++;
        town.playerFavor++;
        AddLogEvent(LE_PlayerRescuedDaughter, cityIndex, 0, 0);
        if (g_player.nLostCitiesFound < s_daughterMaxLostCityMaps) {
            g_struct1.SetText("'I have an amazing story to tell you, my love. ");
            g_struct1.AppendText("While held captive I managed to obtain this piece of a map to the legendary lost "
                                 "city of the @LOSTCITY! ",
                                 (int)g_player.nLostCitiesFound);
            g_struct1.AppendText("I will trust it to you for safekeeping.'\n");
            WordWrap(56, 0);
            g_unkMessageBoxAnchor = s_governorBoxAnchor;
            FUN_004841b0(DAUGHTER_ANIM);
            ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorNoTimeout);
            StopTownDialogSounds();
            GiveMapPiece(MQ_LostCity, stats.xPosLo, stats.yPosLo, 1, 0);
        }
        if (!(g_gameFlags & GF_Married)) {
            g_struct1.SetText("'Father, I have much to tell you. However, I believe when @RANK @PCNAME returns he will "
                              "have a very important question to ask you!'\n",
                              RankWith(stats.nation), g_playerName);
            WordWrap(48, 0);
            g_unkMessageBoxAnchor = s_governorBoxAnchor;
            FUN_004841b0(DAUGHTER_ANIM_CONFIDES);
            ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorNoTimeout);
            StopTownDialogSounds();
        }
        farewell = GOVERNOR_FAREWELL;
        goto sayFarewell;
    }

    FUN_004841b0(GOVERNOR_ANIM_GREETING);
    g_struct1.SetText("My dear @RANK @PCNAME, please come in...\n", RankWith(stats.nation), g_playerName);
    WordWrap(48, 0);
    g_unkMessageBoxAnchor = s_governorBoxAnchor;
    ShowGovernorBox(g_windowWidth2 / 8, g_windowHeight2 / 12, s_governorNoTimeout);
    StopTownDialogSounds();

    // The nation's wars and treaties.
    {
        const char* format;
        if (GovernorListsRunOn()) {
            if (RankWith(stats.nation) == 0) {
                format = "You may be interested to know that we are at War with ";
            } else {
                format = "As you know we are at War with ";
            }
        } else if (RankWith(stats.nation) == 0) {
            format = "You may be interested to know that we are at War with:";
        } else {
            format = "As you know we are at War with:";
        }
        g_struct1.SetText(format);
        atWarMask = 0;
        int warCount = 0;
        for (int other = 0; other < NAT_Pirate; ++other) {
            if (RelationOf(stats.nation, other) == WP_War) {
                atWarMask |= 1 << other;
                warCount++;
            }
        }
        enemies = 0;
        for (int other = 0; other < NAT_Pirate; ++other) {
            if (RelationOf(stats.nation, other) == WP_War) {
                if (!GovernorListsRunOn()) {
                    strcat(g_strBuffer, "\n- ");
                } else if (enemies != 0) {
                    if (enemies == warCount - 1) {
                        g_struct1.AppendText(" and ");
                    } else {
                        strcat(g_strBuffer, ", ");
                    }
                }
                switch (other) {
                    case NAT_Spanish:
                        g_struct1.AppendText("the evil Spanish");
                        break;
                    case NAT_English:
                        g_struct1.AppendText("the perfidious English");
                        break;
                    case NAT_French:
                        g_struct1.AppendText("the slimy French");
                        break;
                    case NAT_Dutch:
                        g_struct1.AppendText("the greedy Dutch");
                        break;
                }
                enemies++;
            }
        }
        if (enemies == 0) {
            if (RankWith(stats.nation) == 0) {
                g_struct1.SetText("You may be interested to know that we are at peace with our neighbors.");
            } else {
                g_struct1.SetText("As you know we are at peace with our neighbors.");
            }
        } else if (GovernorListsRunOn()) {
            strcat(g_strBuffer, ".");
        } else {
            strcat(g_strBuffer, "\n");
        }
        int treatyCount = 0;
        for (int other = 0; other < NAT_Pirate; ++other) {
            if (RelationOf(stats.nation, other) == WP_PeaceTreaty) {
                treatyCount++;
            }
        }
        int treaties = 0;
        for (int other = 0; other < NAT_Pirate; ++other) {
            if (RelationOf(stats.nation, other) == WP_PeaceTreaty) {
                if (GovernorListsRunOn()) {
                    if (treaties == 0) {
                        g_struct1.AppendText(" We have a peace treaty with ");
                    } else if (treaties == treatyCount - 1) {
                        g_struct1.AppendText(" and ");
                    } else {
                        strcat(g_strBuffer, ", ");
                    }
                } else {
                    if (treaties == 0) {
                        g_struct1.AppendText("We have a peace treaty with:");
                    }
                    strcat(g_strBuffer, "\n- ");
                }
                g_struct1.AppendText("the @NATIONALITY", other);
                treaties++;
            }
        }
        if (GovernorListsRunOn() && treaties != 0) {
            strcat(g_strBuffer, ".");
        }
        strcat(g_strBuffer, "\n");
        WordWrap(48, 0);
        FUN_004841b0(GOVERNOR_ANIM_NEWS);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        ShowGovernorBox(g_windowWidth2 / 12, g_windowHeight2 / 16, s_governorNoTimeout);
        StopTownDialogSounds();
    }

    // The nearest enemy port among the major cities.
    enemyCity = -1;
    enemyDistance = s_governorAnyDistance;
    for (int other = 0; other < MAJOR_CITY_COUNT; ++other) {
        if (!(g_cityStats[other].flags & (CF_Invisible | CF_UnkIgnored))) {
            int distance = GetRoughDistanceBetweenCities(cityIndex, other);
            if (distance < enemyDistance && RelationOf(stats.nation, g_cityStats[other].nation) == WP_War &&
                (g_cityStats[other].flags & CF_HasPort)) {
                enemyCity = other;
                enemyDistance = distance;
            }
        }
    }

    // What the player did lately that pleased the nation, and what offended it.
    {
        rewarded = 0;
        if (GovernorListsRunOn()) {
            g_struct1.SetText("I understand that recently ");
        } else {
            g_struct1.SetText("I understand that recently:\n");
        }
        int told = -1;
        for (int event = g_logEventCount - 1; event > g_logEventCount - s_governorPleasedEvents; --event) {
            if (event <= 0 || rewarded >= s_governorMaxEventsTold) {
                break;
            }
            if ((g_eventLog[event].pleased & (1 << stats.nation)) &&
                (told == -1 || g_eventLog[event].type != g_eventLog[told].type ||
                 g_eventLog[event].arg1 != g_eventLog[told].arg1)) {
                if (GovernorListsRunOn() && rewarded != 0) {
                    g_struct1.AppendText(" and ");
                }
                DescribeLogEvent(event);
                rewarded++;
                told = event;
            }
        }
        if (rewarded != 0 && GovernorListsRunOn()) {
            strcat(g_strBuffer, ". ");
        }
        unsigned char rank = RankWith(stats.nation);
        standing = g_player.favorWithNations[stats.nation] - (rank + 1) * (rank + 1) / 2 -
                   g_player.promotions[stats.nation] + town.playerFavor;
        farewell = GOVERNOR_FAREWELL_BRIEF;
        if (g_player.promotions[stats.nation] == R_Duke) {
            standing += R_Duke;
        }
        if (RankWith(stats.nation) == 0) {
            standing = 0;
        }
        if (rewarded != 0) {
            g_struct1.AppendText("Excellent! The King will be pleased.");
            rank = RankWith(stats.nation);
            if (rank < R_Duke && standing < 0) {
                if (standing < -5) {
                    g_struct1.AppendText(" Someday you might be promoted to @RANK.", rank + 1);
                } else if (standing < -2) {
                    g_struct1.AppendText(" You're well on your way to the rank of @RANK.", rank + 1);
                } else {
                    g_struct1.AppendText(" Soon you will be promoted to @RANK.", rank + 1);
                }
            }
            strcat(g_strBuffer, "\n");
            FUN_004841b0(GOVERNOR_ANIM_PLEASED);
            WordWrap(52, 0);
            g_unkMessageBoxAnchor = s_governorBoxAnchor;
            ShowGovernorBox(g_windowWidth2 / 12, g_windowHeight2 / 16, s_governorNoTimeout);
            StopTownDialogSounds();
        }
        if (standing <= 0) {
            const char* format;
            if (GovernorListsRunOn()) {
                if (rewarded != 0) {
                    format = "However, it has also come to my attention that ";
                } else {
                    format = "I am troubled to hear that recently ";
                }
            } else if (rewarded != 0) {
                format = "However, it has also come to my attention that:\n";
            } else {
                format = "I am troubled to hear that recently:\n";
            }
            g_struct1.SetText(format);
            int offences = 0;
            for (int event = g_logEventCount - 1; event > g_logEventCount - s_governorOffendedEvents; --event) {
                if (event <= 0 || offences >= s_governorMaxEventsTold) {
                    break;
                }
                if (g_eventLog[event].offended & (1 << stats.nation)) {
                    if (GovernorListsRunOn() && offences != 0) {
                        g_struct1.AppendText(" and ");
                    }
                    DescribeLogEvent(event);
                    offences++;
                }
            }
            if (offences != 0) {
                if (GovernorListsRunOn()) {
                    strcat(g_strBuffer, ". ");
                }
                g_struct1.AppendText(" Such offenses will not go unpunished!\n");
                WordWrap(52, 0);
                g_unkMessageBoxAnchor = s_governorBoxAnchor;
                ShowGovernorBox(g_windowWidth2 / 12, g_windowHeight2 / 16, s_governorNoTimeout);
                StopTownDialogSounds();
            }
        }
    }

    // A letter of marque, or a promotion and an estate.
    if (g_player.promotions[stats.nation] >= R_Duke) {
        goto grantEstate;
    }
    if (RankWith(stats.nation) == 0 && g_player.favorWithNations[stats.nation] >= s_governorFavorForLetter) {
        g_player.promotions[stats.nation]++;
    }
    if (standing < 0 && RankWith(stats.nation) != 0) {
        goto fencingMaster;
    }
    if (enemies == 0 && RankWith(stats.nation) == 0) {
        goto fencingMaster;
    }
    if (RankWith(stats.nation) == 0) {
        int cost = 0;
        for (int other = 0; other <= NAT_Dutch; ++other) {
            if (other != stats.nation && RankWith(other) != 0) {
                cost += cost == 0 ? s_governorLetterBaseCost : cost;
            }
        }
        if (g_difficulty == 0) {
            cost = 0;
        }
        g_struct1.SetText("I am pleased to offer a Letter of Marque which authorizes you to plunder and sink the ships "
                          "of our enemies!");
        short favor = g_player.favorWithNations[stats.nation];
        if (favor < 0) {
            cost = favor * -s_governorPardonCostPerDisfavor;
            g_struct1.AppendText(" A discreet payment of @NUM gold pieces will allow us to forgive your previous "
                                 "offenses against the @NATIONALITY crown.\n 'That seems reasonable.'\n 'I'll pass.'\n",
                                 cost, (int)stats.nation);
        } else {
            cost -= favor * s_governorLetterCostPerFavor;
            if (cost < 0) {
                cost = 0;
            } else if (cost > s_governorLetterMaxCost) {
                cost = s_governorLetterMaxCost;
            }
            if (cost != 0) {
                g_struct1.AppendText(" The cost of this valuable document is a mere @NUM gold pieces.\n 'That seems "
                                     "reasonable.'\n 'I'll pass.'",
                                     cost);
            }
            strcat(g_strBuffer, "\n");
        }
        if (cost != 0) {
            FUN_004841b0(GOVERNOR_ANIM_PAYMENT);
        } else {
            FUN_004841b0(RankWith(stats.nation) > R_LetterOfMarque ? GOVERNOR_ANIM_OFFER_HIGH : GOVERNOR_ANIM_OFFER);
        }
        WordWrap(48, 0);
        if (g_player.stock[GT_Gold] >= cost) {
            g_unkMessageBoxAnchor = s_governorBoxAnchor;
            int choice = ShowGovernorBox(g_windowWidth2 / 12, g_windowHeight2 / 16, s_governorNoTimeout);
            StopTownDialogSounds();
            if (choice != 1) {
                g_player.stock[GT_Gold] -= cost;
                g_player.promotions[stats.nation]++;
                if (g_difficulty == 0) {
                    g_player.favorWithNations[stats.nation]++;
                }
                if (atWarMask != 0) {
                    AddLogEvent(LE_PlayerGotPromoted, stats.nation << 4 | RankWith(stats.nation), atWarMask, 0);
                } else {
                    AddLogEvent(LE_PlayerGotPromoted, stats.nation << 4 | RankWith(stats.nation), 0, 0);
                }
            }
        }
        goto nearestEnemy;
    }
    {
        if (g_player.promotions[stats.nation] < R_Duke) {
            g_player.promotions[stats.nation]++;
            g_struct1.SetText("In recognition of your service to the @NATIONALITY crown, I am pleased to promote you "
                              "to the rank of @RANK, Congratulations! ",
                              (int)stats.nation, (int)g_player.promotions[stats.nation]);
            g_player.promotionCities[stats.nation] = (short)cityIndex;
            g_struct1.AppendText("(@RANKBONUS in @NATIONALITY ports)\n", RankWith(stats.nation), (int)stats.nation);
            town.playerFavor++;
            UnkShowPromotion(cityIndex, (eNation)-1);
            UnkPlaySound1(0, -1, -1, s_governorPromotionSound, -1, -1, -1.0f);
            g_topPirates[0].promotionsEarned++;
        }
        bool highest = true;
        for (int other = 0; other <= NAT_Dutch; ++other) {
            if (other != stats.nation && RankWith(other) >= RankWith(stats.nation)) {
                highest = false;
            }
        }
        if (highest) {
            g_player.startingNation = stats.nation;
        }
        stats.flags = (eCityFlags)(stats.flags | CF_UnkGavePromotion);
        FUN_004841b0(RankWith(stats.nation) > R_LetterOfMarque ? GOVERNOR_ANIM_OFFER_HIGH : GOVERNOR_ANIM_OFFER);
        WordWrap(48, 0);
        if (g_player.stock[GT_Gold] >= 0) {
            g_unkMessageBoxAnchor = s_governorBoxAnchor;
            ShowGovernorBox(g_windowWidth2 / 12, g_windowHeight2 / 16, s_governorNoTimeout);
            StopTownDialogSounds();
        }
        AddLogEvent(LE_PlayerGotPromoted, RankWith(stats.nation) | stats.nation << 4, 0, 0);
        g_player.morale++;
    }
grantEstate:
    if (standing > 0) {
        if (town.playerEstate == 0) {
            g_struct1.SetText("I am also pleased to grant you an estate of @NUM acres on the outskirts of town.\n",
                              standing * s_governorAcresPerFavor);
        } else {
            g_struct1.SetText("I am happy to increase the size of your estate by @NUM acres.\n",
                              standing * s_governorAcresPerFavor);
        }
        town.playerEstate += standing;
        FUN_004841b0(GOVERNOR_ANIM_PAYMENT);
        WordWrap(48, 0);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        ShowGovernorBox(g_windowWidth2 / 12, g_windowHeight2 / 16, s_governorNoTimeout);
        g_player.favorWithNations[stats.nation] -= standing;
    }

nearestEnemy:
    // A new privateer is shown the nearest enemy port and, sailing for his first nation, a ship to follow there.
    if (enemyCity != -1 && RankWith(stats.nation) == R_LetterOfMarque && enemyDistance < s_governorMapReach) {
        FUN_004841b0(GOVERNOR_ANIM_MAP);
        const cityStats& enemy = g_cityStats[enemyCity];
        int direction = GetDirectionFromVector(enemy.xPosLo - stats.xPosLo, enemy.yPosLo - stats.yPosLo);
        if (enemyDistance < s_governorShortDistance) {
            g_struct1.SetText("As this map will show, the nearest enemy city is the @NATIONALITY city of @CITYNAME, "
                              "which lies a short distance to the @DIRECTION.\n",
                              (int)enemy.nation, g_cityNames[enemyCity], direction);
        } else {
            g_struct1.SetText("As this map will show, the nearest enemy city is the @NATIONALITY city of @CITYNAME, "
                              "which lies a long distance to the @DIRECTION.\n",
                              (int)enemy.nation, g_cityNames[enemyCity], direction);
        }
        WordWrap(48, 0);
        ShowGovernorBox(g_windowWidth2 / 12, g_windowHeight2 / 16, s_governorNoTimeout);
        StopTownDialogSounds();
        g_struct1.SetText("Nearest Enemy City: @CITYNAME", g_cityNames[enemyCity]);
        ShowCityRouteOnMap(g_strBuffer, cityIndex, enemyCity);
        Sleep(s_governorMapWaitMs);
        FlushInput();
        if (g_player.startingNation == stats.nation &&
            GetRoughDistanceBetweenCities(enemyCity, cityIndex) > s_governorBlockadeMinDistance &&
            (stats.flags & CF_HasPort)) {
            if (g_difficulty >= 2) {
                int shipIndex = SpawnShip(cityIndex, ST_Brig);
#ifdef PIRATES_BUGFIX
                // SpawnShip returns -1 when every ship slot is taken; the original fills in g_ships[-1] first.
                if (shipIndex == -1) {
                    goto fencingMaster;
                }
#endif
                ship& brig = g_ships[shipIndex];
                brig.destinationCity = (short)enemyCity;
                brig.flags = (eShipFlags)(brig.flags | SF_UnkToldPlayerAboutGold);
                brig.career = CAR_Raider;
                brig.maneuverability = s_governorBrigManeuverability;
                brig.startingCity = (short)GetCityNearShip(shipIndex);
                if (shipIndex == -1) {
                    goto fencingMaster;
                }
                GetShipName(shipIndex);
                g_struct1.SetText("I am about to send the Brig '@SHIPNAME' to blockade @CITYNAME. Perhaps you would "
                                  "like to tag along and pluck a few @NATIONALITY prizes!\n",
                                  g_sTmpShipName, g_cityNames[enemyCity], (int)enemy.nation);
                FUN_0042f7d0(PIC_SHIP_CLASS + ST_Brig % s_governorShipClasses, stats.nation);
            } else {
                int shipIndex = SpawnTradeShip(cityIndex);
                if (shipIndex == -1) {
                    goto fencingMaster;
                }
                ship& trader = g_ships[shipIndex];
                trader.nation = enemy.nation;
                trader.type = (short)(rand() % 3 * s_governorShipClasses + ST_CoastalBarque);
                trader.destinationCity = (short)enemyCity;
                trader.flags = (eShipFlags)(trader.flags | SF_UnkToldPlayerAboutGold);
                int quarter = g_shipTypes[trader.type].maxCrew / 4;
                int extra = quarter > 0 ? rand() % quarter : 0;
                trader.crewCount = (short)(g_shipTypes[trader.type].maxCrew / 4 + extra);
                quarter = g_shipTypes[trader.type].maxCannons / 4;
                extra = quarter > 0 ? rand() % quarter : 0;
                // an even number of cannon
                trader.cannon = (short)((g_shipTypes[trader.type].maxCannons / 4 + extra + 1) & 0xfe);
                int gold = rand() % s_governorTraderGoldSpread;
                trader.stock.normal.spice = s_governorTraderCargo;
                trader.stock.normal.goods = s_governorTraderCargo;
                trader.maneuverability = s_governorTraderManeuverability;
                trader.stock.normal.gold += (short)(gold + s_governorTraderGold);
                g_struct1.SetText("In fact a juicy @NATIONALITY @SHIPTYPE was seen this morning headed in that "
                                  "direction!\n",
                                  (int)trader.nation, (int)trader.type);
                g_unkCityTimes[cityIndex] = g_elapsedGameTicks;
                FUN_0042f7d0(PIC_SHIP_CLASS + ST_CoastalBarque, enemy.nation);
                g_gameFlags |= GF_UnkTimePassingRapidly;
                for (int move = 0; move < s_governorTraderHeadStart; ++move) {
                    MoveShip(shipIndex);
                }
                g_gameFlags &= ~GF_UnkTimePassingRapidly;
            }
            FUN_004841b0(GOVERNOR_ANIM_SHIP);
            g_unkMessageBoxAnchor = s_governorBoxAnchor;
            WordWrap(40, 0);
            ShowGovernorBox(g_windowWidth2 / 4, g_windowHeight2 / 16, s_governorNoTimeout);
            StopTownDialogSounds();
            g_tavernHighlightMask = s_governorShipHighlight;
        }
    }

fencingMaster:
    if ((g_gameFlags & GF_UnkLostDuel) && g_difficulty < 2) {
        g_struct1.SetText("I see by the scar on your cheek that you have been wounded in battle. Perhaps a brief "
                          "session with my fencing master will sharpen your skills.");
        g_struct1.AppendText("\n No, it is but a scratch.\n Well, practice makes perfect.\n");
        FUN_004841b0(GOVERNOR_ANIM_SHIP);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        WordWrap(48, 0);
        int choice = ShowGovernorBox(g_windowWidth2 / 12, g_windowHeight2 / 16, s_governorNoTimeout);
        StopTownDialogSounds();
        if (choice == 1) {
            g_gameFlags |= GF_Unknown16;
            FUN_004a7ee0(1);
            PopCamera();
            g_struct1.SetText("Instructor");
            duelOutcome result;
            duelOutcome outcome =
                *Duel(DST_GardenPool, &result, -1, 4, -1, 2, stats.nation, (eVillain)-1, -1, 0, 0);
            if (outcome.wonLost == DO_Won) {
                g_gameFlags &= ~GF_UnkLostDuel;
            }
            RestoreTownCamera();
            StartGovernorSceneSounds(1);
            FUN_00488d90(s_governorDuelMusic, 1, s_governorMusicFade, 1, -1, -1, -1, 0, g_unkTownSceneArg);
            g_gameFlags &= ~GF_Unknown16;
        }
        g_gameFlags &= ~GF_UnkLostDuel;
    }

    // The governor's daughter: she comes in once a visit, to a player of rank enough for her beauty (less for a
    // romancer), or one with a stylish hat, or one she knows.
    beauty = town.daughterBeauty % 4;
    danceRank = ((g_playerSkill != PS_Romance) + 1) * beauty + 2;
    if (stats.flags & (CF_UnkDeclinedMarriage | CF_Unknown5)) {
        goto governorBusiness;
    }
    if (town.romanceProgress == RP_None && !(stats.flags & CF_UnkGavePromotion) &&
        RankWith(stats.nation) < danceRank) {
        goto governorBusiness;
    }
    stats.flags = (eCityFlags)(stats.flags | CF_Unknown5);
    if (RankWith(stats.nation) != R_Captain && RankWith(stats.nation) < danceRank - 1 &&
        g_player.specialItems[IT_StylishHat] < beauty) {
        goto governorBusiness;
    }
    FUN_004841b0(DAUGHTER_ANIM_ENTERS);
    if (romance == RP_None || romance == RP_DancedWellAgain || (stats.flags & CF_UnkDaughterDanceSomething)) {
        // The ball.
        int animation;
        int needed;
        if (RankWith(stats.nation) < danceRank) {
            needed = beauty;
            if (needed < 1) {
                needed = 1;
            } else if (needed > 2) {
                needed = 2;
            }
            if (g_player.specialItems[IT_StylishHat] < needed) {
                g_struct1.SetText("The governor's @BEAUTY daughter enters the room, 'My Mr. @PCNAME, you are quite a "
                                  "handsome young ruffian. Perhaps when you have achieved the rank of @RANK, you could "
                                  "escort me to the grand ball!'\n",
                                  beauty, g_playerName, danceRank);
                animation = DAUGHTER_ANIM_ENTERS;
                goto inviteShown;
            }
        }
        if (g_player.specialItems[IT_StylishHat] != 0) {
            g_struct1.SetText("The governor's @BEAUTY daughter enters the room, she admires your stylish clothing and "
                              "invites you to this evening's grand ball. Do you...\n Accept her invitation.\n Beat a "
                              "hasty retreat.\n",
                              beauty);
        } else {
            g_struct1.SetText("The governor's @BEAUTY daughter enters the room, she seems quite taken with you and "
                              "invites you to this evening's grand ball. Do you...\n Accept her invitation.\n Beat a "
                              "hasty retreat.\n",
                              beauty);
        }
        animation = DAUGHTER_ANIM_INVITES;
    inviteShown:
        FUN_004841b0(animation);
        if (stats.flags & CF_UnkDaughterDanceSomething) {
            g_struct1.SetText("'Darling! How wonderful to see you again. Surely you will accompany me to this evening's "
                              "grand ball.' Do you...\n Accept her invitation.\n Beat a hasty retreat.\n",
                              beauty);
        }
        WordWrap(48, 0);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        int choice = ShowGovernorBox(g_windowWidth2 / 4 + 16, 12, s_governorNoTimeout);
        StopTownDialogSounds();
        if (romance == RP_None && !(stats.flags & CF_UnkDaughterAvailable)) {
            AddLogEvent(LE_PlayerMetDaughter, cityIndex, 0, 0);
            stats.flags = (eCityFlags)(stats.flags | CF_UnkDaughterAvailable);
        }
        if (choice == 0) {
            if (g_difficulty == 0) {
                FUN_004841b0(DAUGHTER_ANIM_LESSON);
                g_struct1.SetText("Excellent! Just follow my hand gestures and you'll do just fine.\n");
                g_unkMessageBoxAnchor = s_governorBoxAnchor;
                WordWrap(48, 0);
                ShowGovernorBox(g_windowWidth2 / 4 + 16, 12, s_governorNoTimeout);
                StopTownDialogSounds();
            }
            FUN_004841b0(DAUGHTER_ANIM_TO_BALL);
            g_unkSceneWaitMode = 1;
            g_strBuffer[0] = '\0';
            ShowGovernorBox(g_windowWidth2 / 8, g_windowHeight2 / 16, s_governorWaitTimeout);
            StopTownDialogSounds();
            g_unkSceneWaitMode = 0;
            FUN_00483ca0();
            if (g_townSceneModelChoice == 0) {
                g_townSceneModel0->ClearLitNode(g_pUnkSceneNode3);
            }
            FUN_004a7ee0(1);
            int score = Dance(beauty, TRUE, cityIndex);
            StartGovernorSceneSounds(1);
            if (g_townSceneModelChoice == 0) {
                g_townSceneModel0->SetLitNode(g_pUnkSceneNode3);
            }
            FUN_00482e60(1, cityIndex);
            if (score < DS_PassThreshold) {
                g_struct1.SetText("Why, @RANK @PCNAME you are so witty and charming. However, I hope your seamanship "
                                  "is better than your terpsichory!\n",
                                  RankWith(stats.nation), g_playerName);
                FUN_004841b0(DAUGHTER_ANIM);
            } else {
                if (!(stats.flags & CF_UnkDaughterDanceSomething)) {
                    town.romanceProgress++;
                }
                town.playerFavor++;
                town.totalDanceScore += score;
                // Her gift's level by the dance's score.
                int level = score > 50;
                if (score >= 100) {
                    level = 2;
                }
                if (score >= 150) {
                    level = 3;
                }
                if (score >= 250) {
                    level = 4;
                }
                if (score >= 500) {
                    level = 5;
                }
                if (level < 0) {
                    level = 0;
                } else if (level > s_daughterMaxGift) {
                    level = s_daughterMaxGift;
                }
                rewarded = ReceiveGiftFromDaughter(cityIndex, level);
                farewell = GOVERNOR_FAREWELL_NONE;
                if (g_townSceneAnimation == DAUGHTER_ANIM_FAREWELL) {
                    goto sayFarewell;
                }
            }
            if (g_strBuffer[0] != '\0') {
                WordWrap(56, 0);
                g_unkMessageBoxAnchor = s_governorBoxAnchor;
                ShowGovernorBox(g_windowWidth2 / 4, s_governorDaughterTop, s_governorNoTimeout);
                StopTownDialogSounds();
            }
        } else if (choice == 1) {
            FUN_004841b0(DAUGHTER_ANIM_BALL_REFUSED);
            g_strBuffer[0] = '\0';
            g_unkSceneWaitMode = 1;
            ShowGovernorBox(g_windowWidth2 / 8, g_windowHeight2 / 16, s_governorWaitTimeout);
            StopTownDialogSounds();
            g_unkSceneWaitMode = 0;
            farewell = GOVERNOR_FAREWELL_NONE;
            goto sayFarewell;
        }
    } else if (romance != RP_Kidnapped) {
        g_struct1.SetText("The governor's @BEAUTY daughter enters the room, '@RANK @PCNAME, how nice to see you "
                          "again.'\n",
                          beauty, RankWith(stats.nation), g_playerName);
        if (romance > RP_Rescued) {
            g_struct1.SetText("The governor's @BEAUTY daughter enters the room, 'Darling! How wonderful to see you "
                              "again.'\n",
                              beauty);
        }
        WordWrap(40, 0);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        ShowGovernorBox(g_windowWidth2 / 6, 16, s_governorNoTimeout);
        StopTownDialogSounds();
    }

    if (romance == RP_DancedWell) {
        // The jewelry she dreams of.
        g_struct1.SetText("'@RANK @PCNAME, I understand you are quite a successful young swashbuckler. ",
                          RankWith(stats.nation), g_playerName);
        g_struct1.AppendText("I have always dreamt of wearing a flashing ruby ring or sparkling diamond necklace. "
                             "Perhaps you shall come upon one in your travels.'");
        if (g_player.specialItems[IT_Jewelry] == 0) {
            g_struct1.AppendText("\n I hope that I shall, madam.\n");
        } else {
            if (g_player.specialItems[IT_Jewelry] == 1) {
                g_struct1.AppendText("\n I just happen to have @APROP1!\n", IT_Jewelry);
            }
            if (g_player.specialItems[IT_Jewelry] == 2) {
                g_struct1.AppendText("\n I just happen to have @APROP2!\n", IT_Jewelry);
            }
            g_struct1.AppendText(" Ummm, I wouldn't know where to look.\n");
        }
        WordWrap(56, 0);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        FUN_004841b0(DAUGHTER_ANIM_CONFIDES);
        int choice = ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorNoTimeout);
        StopTownDialogSounds();
        if (choice == 0 && g_player.specialItems[IT_Jewelry] != 0) {
            g_struct1.SetText("Oh my goodness, you shouldn't.\nWell OK. I'm overwhelmed!\n");
            char jewelry = g_player.specialItems[IT_Jewelry];
            town.romanceProgress++;
            town.playerFavor++;
            town.totalDanceScore += jewelry * s_daughterJewelryDanceScore;
            g_player.specialItems[IT_Jewelry] = jewelry - 1;
            FUN_004841b0(DAUGHTER_ANIM_JEWELRY_GIVEN);
            ShowGovernorBox(g_windowWidth2 / 4, 16, s_governorNoTimeout);
            StopTownDialogSounds();
        } else {
            FUN_004841b0(g_player.specialItems[IT_Jewelry] == 0 ? DAUGHTER_ANIM_HOPEFUL : DAUGHTER_ANIM_JEWELRY_KEPT);
            g_strBuffer[0] = '\0';
            g_unkSceneWaitMode = 1;
            ShowGovernorBox(g_windowWidth2 / 4, 16, s_governorWaitTimeout);
            StopTownDialogSounds();
            town.totalDanceScore -= town.totalDanceScore / 10;
            g_unkSceneWaitMode = 0;
        }
    } else if (romance == RP_GaveJewelry) {
        // The jealous fiance's challenge.
        g_struct1.SetText("'@RANK @PCNAME, I was so hoping you would return. ", RankWith(stats.nation), g_playerName);
        g_struct1.AppendText("However, your generous gift has come to the attention of my fiance, a very jealous senior "
                             "lieutenant. ");
        g_struct1.AppendText("In fact, he has challenged you to a duel upon your next visit!\n");
        WordWrap(56, 0);
        FUN_004841b0(DAUGHTER_ANIM_FIANCE);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorNoTimeout);
        StopTownDialogSounds();
        g_struct1.SetText("As much as I detest the thought of bloodshed, I do hope that you will prove yourself to be "
                          "a fearless swordsman upon your return.\n");
        WordWrap(48, 0);
        ShowGovernorBox(g_windowWidth2 / 6, 16, s_governorNoTimeout);
        StopTownDialogSounds();
        stats.flags = (eCityFlags)(stats.flags & ~CF_Unknown5);
        town.romanceProgress++;
    } else if (romance == RP_WonDuel) {
        // The duel with the fiance.
        g_struct1.SetText("'@RANK @PCNAME, I knew that your courage would not desert you. ", RankWith(stats.nation),
                          g_playerName);
        g_struct1.AppendText("My jealous fiance awaits you by the fountain. ");
        g_struct1.AppendText("I pray no harm will come to you.'\n");
        g_struct1.AppendText(" Have no fear madam, I will deal with him quickly.\n");
        g_struct1.AppendText(" Oh darn, I forgot my sword.\n");
        WordWrap(56, 0);
        FUN_004841b0(DAUGHTER_ANIM_DUEL);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        int choice = ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorNoTimeout);
        StopTownDialogSounds();
        if (choice != 0) {
            FUN_004841b0(DAUGHTER_ANIM_DUEL_REFUSED);
            g_strBuffer[0] = '\0';
            g_unkSceneWaitMode = 1;
            ShowGovernorBox(g_windowWidth2 / 4, 16, s_governorWaitTimeout);
            StopTownDialogSounds();
            g_unkSceneWaitMode = 0;
            farewell = GOVERNOR_FAREWELL_NONE;
            goto sayFarewell;
        }
        FUN_004841b0(DAUGHTER_ANIM_DUEL_ACCEPTED);
        g_strBuffer[0] = '\0';
        g_unkSceneWaitMode = 1;
        ShowGovernorBox(g_windowWidth2 / 4, 16, s_governorWaitTimeout);
        StopTownDialogSounds();
        PopScreenState();
        g_unkSceneWaitMode = 0;
        g_pUnkCameraController->m_framesSinceStreaming = s_governorCameraModeTown;
        FUN_004a7ee0(1);
        PopCamera();
        g_struct1.SetText("Fiance");
        duelOutcome result;
        duelOutcome outcome =
            *Duel(DST_GardenFountain, &result, -1, 4, -1, beauty + 3, stats.nation, (eVillain)-1, -1, 0, 0);
        RestoreTownCamera();
        FUN_00412710();
        StartGovernorSceneSounds(1);
        FUN_00488d90(s_governorDuelMusic, 1, s_governorMusicFade, 1, -1, -1, -1, 0, g_unkTownSceneArg);
        AddLogEvent(LE_PlayerDueledSuitor, cityIndex, 0, 0);
        if (outcome.wonLost != DO_Won) {
            g_struct1.SetText("'My my, @RANK @PCNAME, I trust you are not seriously injured. ", RankWith(stats.nation),
                              g_playerName);
            g_struct1.AppendText("Perhaps you would do well to meet my younger sister. Good bye.'\n");
            WordWrap(48, 0);
            FUN_004841b0(DAUGHTER_ANIM_DUEL);
            ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorNoTimeout);
            StopTownDialogSounds();
            town.romanceProgress = RP_None;
            town.totalDanceScore = 0;
            farewell = GOVERNOR_FAREWELL_NONE;
            goto sayFarewell;
        }
        town.romanceProgress++;
        town.playerFavor++;
    } else if (romance == RP_Kidnapped) {
        // Mendoza has taken her: the plea is in g_strBuffer.
        CreateMendozaQuest(cityIndex);
        FUN_004841b0(GOVERNOR_ANIM_KIDNAPPED);
        WordWrap(48, 0);
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        FUN_0042f7d0(PIC_MENDOZA, 4);
        int animation;
        if (ShowGovernorBox(g_windowWidth2 / 5, s_governorDaughterTop, s_governorNoTimeout) == 1) {
            StopTownDialogSounds();
            animation = GOVERNOR_ANIM_RESCUE_ACCEPTED;
        } else {
            StopTownDialogSounds();
            animation = GOVERNOR_ANIM_RESCUE_REFUSED;
        }
        FUN_004841b0(animation);
        g_strBuffer[0] = '\0';
        g_unkSceneWaitMode = 1;
        ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorWaitTimeout);
        StopTownDialogSounds();
        g_unkSceneWaitMode = 0;
        farewell = GOVERNOR_FAREWELL_NONE;
        g_strBuffer[0] = '\0';
        goto sayFarewell;
    }

    // Her gift when the romance went on this visit (the jewelry taken, the fiance beaten).
    {
        int progress = town.romanceProgress;
        if (progress > romance && romance != RP_None && romance != RP_DancedWellAgain && romance < RP_Rescued &&
            romance != RP_GaveJewelry) {
            int level = town.totalDanceScore / s_daughterGiftScorePerLevel / progress;
            g_strBuffer[0] = '\0';
            if (level < s_daughterMinGift) {
                level = s_daughterMinGift;
            } else if (level > s_daughterMaxGift) {
                level = s_daughterMaxGift;
            }
            rewarded = ReceiveGiftFromDaughter(cityIndex, level);
            if (g_strBuffer[0] != '\0') {
                WordWrap(48, 0);
                g_unkMessageBoxAnchor = s_governorBoxAnchor;
                ShowGovernorBox(g_windowWidth2 / 4, s_governorDaughterTop, s_governorNoTimeout);
                StopTownDialogSounds();
            } else {
                farewell = GOVERNOR_FAREWELL_NONE;
                if (g_townSceneAnimation == DAUGHTER_ANIM_FAREWELL) {
                    goto sayFarewell;
                }
            }
        }
    }

    if (romance == RP_GotRescueReward && !(g_gameFlags & GF_Married)) {
        // The proposal.
        FUN_004841b0(DAUGHTER_ANIM_HOPEFUL);
        g_struct1.SetText("'@RANK @PCNAME, I believe you have a very important question to ask my father...'\n Sir, "
                          "I ask for your daughter's hand in marriage.\n Sorry, got to run.\n",
                          RankWith(stats.nation), g_playerName);
        WordWrap(48, 0);
        if (ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorNoTimeout) == 0) {
            StopTownDialogSounds();
            FUN_004841b0(DAUGHTER_ANIM_PROPOSAL_ACCEPTED);
            g_struct1.SetText("'Oh @RANK @PCNAME, I am the luckiest woman in the Western Hemisphere!'\n",
                              RankWith(stats.nation), g_playerName);
            WordWrap(48, 0);
            g_unkSceneWaitMode = 1;
            ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorWeddingTimeout);
            StopTownDialogSounds();
            g_struct1.SetText("'I now pronounce you man and wife - you may kiss the bride.'\n");
            WordWrap(40, 0);
            g_unkSceneWaitMode = 0;
            FUN_0044f150(g_lastCityVisited, 0, 0);
            float fade;
            if (!g_bUnkWeddingSeen) {
                fade = s_governorFirstWeddingFade;
                g_bUnkWeddingSeen = 1;
            } else {
                fade = s_governorWeddingFade;
            }
            FUN_00488d90(s_governorWeddingMusic, 1, fade, 1, -1, -1, -1, 0, g_unkTownSceneArg);
            g_gameFlags |= GF_Married;
            town.romanceProgress++;
            stats.flags = (eCityFlags)(stats.flags | CF_UnkDaughterDanceSomething);
            AddLogEvent(LE_PlayerMarried, cityIndex, 0, 0);
        } else {
            StopTownDialogSounds();
            FUN_004841b0(DAUGHTER_ANIM_PROPOSAL_DECLINED);
            g_unkMessageBoxAnchor = s_governorBoxAnchor;
            g_unkSceneWaitMode = 1;
            g_strBuffer[0] = '\0';
            ShowGovernorBox(g_windowWidth2 / 8, s_governorDaughterTop, s_governorWeddingTimeout);
            StopTownDialogSounds();
            stats.flags = (eCityFlags)(stats.flags | CF_UnkDeclinedMarriage);
            g_unkSceneWaitMode = 0;
        }
        farewell = GOVERNOR_FAREWELL_NONE;
        goto sayFarewell;
    }

    DescribeNearbyDeliveryMission(cityIndex, s_governorDeliveryReach, -1);
    strcpy(g_unkTownSceneText, "");
    g_unkTownSceneTextSet = 1;
    farewell = GOVERNOR_FAREWELL;

governorBusiness:
    // The nation's errand under way, or a new one: an ultimatum or an offer of peace to a nearby colony.
    FUN_004841b0(GOVERNOR_ANIM_MAP);
    if (town.escortOrAttackMission > 0) {
        int shipIndex = g_missions[town.escortOrAttackMission].ship;
        GetShipName(shipIndex);
        if (g_missions[town.escortOrAttackMission].detailedType == MT_DeliverUltimatum) {
            g_struct1.SetText("I trust you will tend to the @SHIPTYPE '@SHIPNAME' which is delivering an ultimatum to "
                              "@CITYNAME.\n",
                              (int)g_ships[shipIndex].type, g_sTmpShipName,
                              g_cityNames[g_ships[shipIndex].destinationCity]);
        }
        if (g_missions[town.escortOrAttackMission].detailedType == MT_DeliverPeaceProposal) {
            g_struct1.SetText("I trust you will tend to the @SHIPTYPE '@SHIPNAME' which is delivering a peace treaty to "
                              "@CITYNAME.\n",
                              (int)g_ships[shipIndex].type, g_sTmpShipName,
                              g_cityNames[g_ships[shipIndex].destinationCity]);
        }
        WordWrap(48, 0);
        ShowGovernorBox(g_windowWidth2 / 8, g_windowHeight2 / 12, s_governorNoTimeout);
        StopTownDialogSounds();
        ShowShipRouteOnMap("", shipIndex, SRK_ShipName);
    }
    if (rewarded == 0 && town.escortOrAttackMission <= 0 &&
        g_player.favorWithNations[stats.nation] + town.playerFavor >= 0 && (stats.flags & CF_HasPort) &&
        (RankWith(stats.nation) > R_LetterOfMarque || enemies == 0) && town.romanceProgress != RP_Kidnapped) {
        int recipient;
        do {
            if (rand() % 3 == 0) {
                recipient = NAT_Spanish;
            } else {
                recipient = rand() % 4;
            }
        } while (recipient == stats.nation);
        int hunter;
        do {
            hunter = rand() % (NAT_Pirate + 1);
        } while (RelationOf(hunter, stats.nation) != WP_War);
        int target = GetClosestCity(stats.xPosLo, stats.yPosLo, 1 << recipient, s_governorAnyDistance,
                                    CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort);
        if (target != -1 && town.escortOrAttackMission <= 0) {
            int mission = SpawnDeliveryMission(cityIndex, target, rand() % 2 != 0 ? ST_MailRunner : ST_RoyalSloop,
                                               (eNation)hunter, (eMissionType)-1);
            town.escortOrAttackMission = mission;
            int shipIndex = g_missions[mission].ship;
            GetShipName(shipIndex);
            if (RelationOf(stats.nation, g_cityStats[target].nation) == WP_War) {
                g_struct1.SetText("The King has ordered me to dispatch an offer of peace to the @NATIONALITY city of "
                                  "@CITYNAME.",
                                  recipient, g_cityNames[target]);
                g_struct1.AppendText(" The offer will be carried by the @SHIPTYPE '@SHIPNAME'.",
                                     (int)g_ships[shipIndex].type, g_sTmpShipName);
                g_missions[mission].detailedType = MT_DeliverPeaceProposal;
            } else {
                g_struct1.SetText("The King has ordered me to dispatch an ultimatum to the @NATIONALITY city of "
                                  "@CITYNAME which will surely lead to war with @NATION.",
                                  recipient, g_cityNames[target], recipient);
                g_struct1.AppendText(" The ultimatum will be carried by the @SHIPTYPE '@SHIPNAME'.",
                                     (int)g_ships[shipIndex].type, g_sTmpShipName);
                g_missions[mission].detailedType = MT_DeliverUltimatum;
            }
            g_struct1.AppendText(" Please insure that this vessel arrives safely at it's destination.\n");
            g_struct1.AppendText(" I will escort it personally.\n I doubt an escort is necessary.\n");
            WordWrap(58, 0);
            g_unkMessageBoxAnchor = s_governorBoxAnchor;
            if (ShowGovernorBox(g_windowWidth2 / 5, s_governorDaughterTop, s_governorNoTimeout) == 0) {
                g_ships[shipIndex].flags = (eShipFlags)(g_ships[shipIndex].flags | SF_UnkFollowPlayer);
            }
            StopTownDialogSounds();
        }
    }

sayFarewell:
    {
        g_unkMessageBoxAnchor = s_governorBoxAnchor;
        const char* format;
        switch (stats.nation) {
            case NAT_Spanish:
                format = "Good Bye, @RANK @PCNAME.\n";
                break;
            case NAT_French:
                format = "Au revoir, @RANK @PCNAME.\n";
                break;
            case NAT_Dutch:
                format = "'Till next time, @RANK @PCNAME.\n";
                break;
            default:
                format = "Good day @RANK @PCNAME.\n";
                break;
        }
        g_struct1.SetText(format, RankWith(stats.nation), g_playerName);
        if (farewell == GOVERNOR_FAREWELL) {
            g_unkSceneWaitMode = 1;
            FUN_004841b0(GOVERNOR_ANIM_FAREWELL);
            ShowGovernorBox(g_windowWidth2 / 4, g_windowHeight2 / 12, s_governorWaitTimeout);
            StopTownDialogSounds();
        } else if (farewell == GOVERNOR_FAREWELL_BRIEF) {
            g_unkSceneWaitMode = 1;
            FUN_004841b0(GOVERNOR_ANIM_FAREWELL_BRIEF);
            ShowGovernorBox(g_windowWidth2 / 4, g_windowHeight2 / 12, s_governorWaitTimeout);
            StopTownDialogSounds();
        }
        g_unkSceneWaitMode = 0;
        FUN_00483ca0();
        g_gameFlags &= ~GF_Unknown24;
        FUN_004a7ee0(0);
    }
}
