#include "town/Tavern.h"

#include "terrain/LandscapeConfig.h"

#include <stdlib.h>
#include <string.h>

#include "audio/AudioManager.h"
#include "audio/AudioQueue.h"
#include "audio/TimeOfDayAudio.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "duel/Duel.h"
#include "game/CityEconomy.h"
#include "game/CityQueries.h"
#include "game/CrewAllocation.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "quest/Missions.h"
#include "quest/TreasureMaps.h"
#include "quest/VillainQuests.h"
#include "render/Wake.h"
#include "render/SceneLighting.h"
#include "scene/MaroonAndPrison.h"
#include "scene/PirateCaptainEncounter.h"
#include "scene/PlunderScene.h"
#include "scene/Promotion.h"
#include "town/MerchantAndLoot.h"
#include "town/TownGossip.h"
#include "town/TownLeaders.h"
#include "town/TownScene.h"
#include "ui/MapScreen.h"
#include "ui/MessageBox.h"
#include "ui/StatusScreen.h"

// The scene's animations by number (the hundreds are the person, the units the step); each conversation ends
// with an idle one.
enum eTavernAnimation {
    TAVERN_ANIM_IDLE = 5000,
    TAVERN_ANIM_AFTER_BARTENDER = 5011,
    TAVERN_ANIM_AFTER_BARMAID = 5021,
    TAVERN_ANIM_AFTER_RECRUITS = 5031,
    TAVERN_ANIM_AFTER_TRAVELER = 5041,
    TAVERN_ANIM_BARTENDER = 5110,
    TAVERN_ANIM_BARTENDER_END = 5118,
    TAVERN_ANIM_BARTENDER_TIP = 5120,
    TAVERN_ANIM_BARTENDER_WHISPER = 5123,
    TAVERN_ANIM_BARTENDER_WHISPER_END = 5124,
    TAVERN_ANIM_BARTENDER_TIP_END = 5128,
    TAVERN_ANIM_BARMAID = 5210,
    TAVERN_ANIM_BARMAID_NEWS = 5220,
    TAVERN_ANIM_BARMAID_PLEASED = 5230,
    TAVERN_ANIM_END_OFFSET = 8,     // a barmaid animation's closing one
    TAVERN_ANIM_RECRUITS = 5310,
    TAVERN_ANIM_RECRUITS_JOIN = 5316,
    TAVERN_ANIM_RECRUITS_DECLINE = 5318,
    TAVERN_ANIM_TRAVELER = 5410,
    TAVERN_ANIM_TRAVELER_SOLD = 5416,
    TAVERN_ANIM_TRAVELER_REFUSED = 5418,
    TAVERN_ANIM_TRAVELER_MAP = 5420,
    TAVERN_ANIM_TRAVELER_MAP_SOLD = 5426,
    TAVERN_ANIM_TRAVELER_MAP_REFUSED = 5428,
    TAVERN_ANIM_TRAVELER_NEWS = 5430,
    TAVERN_ANIM_TRAVELER_NEWS_TOLD = 5431,
    TAVERN_ANIM_TRAVELER_FAMILY = 5436,
    TAVERN_ANIM_TRAVELER_DECLINED = 5438,
    TAVERN_ANIM_CAPTAIN = 5510,
    TAVERN_ANIM_CAPTAIN_DUEL = 5516,
};

enum {
    SPECIAL_ITEM_JEWELRY = 12,
    SPECIAL_ITEM_MAX_LEVEL = 2,
    SHIP_CLASS_COUNT = 9,
    SPECIALIST_COUNT = 8,
    CRIMINAL_LETTER_COUNT = 26,
    TOWN_CITY_FLAGS_UNREACHABLE = CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort,
};

static const int s_tavernNearbyDistance = 115;
static const int s_tavernShipNearbyDistance = 20;
static const int s_tavernPirateHideoutDistance = 92;
static const int s_tavernDaysPerMonth = 30;
static const int s_tavernMinRecruits = 3;
static const int s_tavernCaptainRecruits = 10;
static const int s_tavernFamilyNewsPrice = 1000;
static const int s_tavernRichFolkGold = 1000;
static const int s_tavernMaxRelatives = 4;
static const int s_tavernNewsTries = 100;
static const int s_tavernPoorWealth = 60;
static const int s_tavernRichWealth = 140;
static const int s_tavernRichWealthSpread = 50;
static const int s_tavernWealthPerBand = 50;
static const int s_tavernMinShipGold = 1000;
static const int s_tavernTopPirateVisibleOrdinal = 5;
static const int s_tavernNoTimeout = -1;
static const int s_tavernWaitTimeout = 9999;
static const int s_tavernNewsWaitTimeout = 500;
static const int s_tavernLeaveTimeout = 100;
// In these languages (the English ones) the evening's news runs on in the same sentence as the greeting.
static const int s_tavernRunOnLanguageFirst = LANGUAGE_ENGLISH_US;
static const int s_tavernRunOnLanguageLast = 11;
// The player's events in the log; for these the citizens discuss "the fact that" he did it.
static const int s_tavernPlayerEventFirst = LE_PlayerAttackedShip;
static const int s_tavernPlayerEventLast = 63;
// The screen flags a duel's screen clears, and the one it sets in a landing party.
static const int s_tavernDuelScreenCleared = 5;
static const int s_tavernDuelScreenLanding = 0x20;
static const int s_tavernCameraModeTown = 10;
static const float s_tavernMessageBoxRaised = -0.5f;
static const float s_tavernMusicVolumeDefault = -1.0f;
static const int s_tavernMusicCommand = 0x23;
static const int s_tavernMusicStartCommand = 0x22;
static const int s_tavernMusicStartArg = 9;

// The traveler's special move per rand() % 6 for a pirate's new villain quest.
static const short s_tavernPirateSpecialMoves[] = { 8, 1, 7, 2, 4, 6 };

static int TavernRandomBelow(int n)
{
    return n > 0 ? rand() % n : 0;
}

// TODO(handoff): drop the casts when game/GameGlobals.h declares the two models as SceneModel* (u011).
static SceneModel* DuelSceneModel()
{
    switch (g_townSceneModelChoice) {
        case 0:
            return static_cast<SceneModel*>(g_townSceneModel0);
        case 1:
            return static_cast<SceneModel*>(g_townSceneModel1);
        default:
            return 0;
    }
}

static void TavernPopScreen()
{
    PopScreenState();
    g_pUnkCameraController->m_framesSinceStreaming = s_tavernCameraModeTown;
}

static void StopDialogSounds()
{
    FUN_00489130(&g_unkDialogSound1);
    FUN_00489130(&g_unkDialogSound2);
}

static void PostTavernMusic(int type)
{
    AudioCommand command;
    command.type = type;
    command.objects[0] = &g_unkAmbientSound;
    command.values[0] = s_tavernMusicVolumeDefault;
    g_audioManager.m_queue.Post(command);
}

static int ShowTavernBox(int x, int y, int timeout)
{
    return UnkShowMsgOrAskPlayer(x, y, "", 0, timeout, (void*)FUN_00484bd0, 0, -1, 0, 0);
}

// The bartender's or barmaid's line about a villain, by the kind of villain: the evil captains by name, the criminals
// by adjective, letter and name, the pirates by name.
static int VillainKind(int villain)
{
    if (villain >= V_Mendoza) {
        return 2;
    }
    if (villain >= V_Chatterly) {
        return 1;
    }
    return 0;
}

void VisitTavern(int cityIndex)
{
    int nation = g_cityStats[g_lastCityVisited].nation % 4;
    int musicNation = nation;
    if (g_cityStats[g_lastCityVisited].flags & CF_Unknown29) {
        musicNation = NAT_Pirate;
    }
    FUN_004a8050(nation, musicNation, 0, true);
    int command = 0;
    strcpy(g_unkTownSceneText, "");
    g_unkTownSceneTextSet = 1;
    FUN_00482e60(0, cityIndex);
    int animation = TAVERN_ANIM_IDLE;
    g_tavernMenuCursorX = -1;
    g_tavernMenuCursorY = -1;
    for (;;) {
        SortTopPirates();
        FUN_004841b0(animation);
        FUN_004840f0(5);

        // The four people, a fifth of the screen each from the second fifth, and the door along the bottom.
        int regionWidth = g_windowWidth2 / 5;
        int regionHeight = g_windowHeight2 / 3;
        int widths = g_windowWidth2;
        short region = 0;
        for (int slot = 0; slot < TAVERN_SLOT_COUNT; ++slot) {
            kRegionX0[region] = (short)(widths / 5);
            kRegionY1[region] = (short)(regionHeight * 2);
            kRegionX1[region] = (short)(widths / 5 + regionWidth);
            kRegionId[region] = (short)slot;
            kRegionY0[region] = (short)regionHeight;
            region++;
            widths += g_windowWidth2;
        }
        int doorTop = g_windowHeight2 * 5 / 6;
        kRegionX1[region] = (short)g_windowWidth2;
        kRegionN = region + 1;
        kRegionY1[region] = (short)(g_windowHeight2 / 6 + doorTop);
        kRegionId[region] = TC_Leave - TC_Person;
        kRegionX0[region] = 0;
        kRegionY0[region] = (short)doorTop;

        int eventIndex = g_logEventCount - 1;
        if (g_eventLog[eventIndex].type == LE_PlayerVisitedCity) {
            eventIndex = g_logEventCount - 2;
        }
        if (eventIndex == -1) {
            g_struct1.SetText("A motley collection of @CITYNAME's finest have gathered at the tavern this evening.",
                              g_cityNames[cityIndex]);
        } else {
            const char* format;
            int language = g_struct1.m_language;
            bool playerEvent = g_eventLog[eventIndex].type >= s_tavernPlayerEventFirst &&
                               g_eventLog[eventIndex].type <= s_tavernPlayerEventLast;
            if (language >= s_tavernRunOnLanguageFirst && language <= s_tavernRunOnLanguageLast) {
                if (playerEvent) {
                    format = "The citizens of @CITYNAME have gathered at the tavern this evening to discuss the latest "
                             "happenings - including the fact that ";
                } else {
                    format = "A motley collection of @CITYNAME's finest have gathered at the tavern this evening to "
                             "discuss the latest happenings - apparently ";
                }
            } else if (playerEvent) {
                format = "The citizens of @CITYNAME have gathered at the tavern this evening to discuss the latest "
                         "happenings - including the fact that:\n";
            } else {
                format = "A motley collection of @CITYNAME's finest have gathered at the tavern this evening to discuss "
                         "the latest happenings - apparently:\n";
            }
            g_struct1.SetText(format, g_cityNames[cityIndex]);
            DescribeLogEvent(eventIndex);
            if (g_struct1.m_language >= s_tavernRunOnLanguageFirst && g_struct1.m_language <= s_tavernRunOnLanguageLast) {
                strcat(g_strBuffer, "! ");
            }
        }
        if ((g_talkedToInTavern & (TP_Bartender | TP_Barmaid | TP_MysteriousTraveler)) ==
                (TP_Bartender | TP_Barmaid | TP_MysteriousTraveler) &&
            g_curRecruitableMen == 0) {
            g_struct1.AppendText(" Your inquiries here are completed.\n");
        } else {
            g_struct1.AppendText(" Who would you like to talk to?\n");
        }
        WordWrap(56, 0);
        command = ChooseTavernPerson(command);
        kRegionN = 0;
        if (g_gameFlags & GF_Unknown5) {
            g_talkedToInTavern = 0;
        }
        if (g_tavernRecruitResult == 1) {
            g_tavernRecruitResult = -1;
        }

        if (command == TC_Person + TS_Bartender) {
            if (!(g_talkedToInTavern & TP_Bartender)) {
                FUN_004841b0(TAVERN_ANIM_BARTENDER);
                FUN_004840f0(3);
                if (g_cityStats[cityIndex].flags & CF_HasAnnoyingCaptainInTavern) {
                    g_struct1.SetText("'Shhh, can't talk now. The captain of the guard'll lock me up for loose talk.'\n");
                    WordWrap(40, 0);
                    FUN_004841b0(TAVERN_ANIM_BARTENDER_WHISPER);
                    ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, s_tavernNoTimeout);
                    StopDialogSounds();
                } else {
                    g_talkedToInTavern |= TP_Bartender;
                    g_struct1.SetText("The bartender motions you over, ");
                    int deliveryShip = 0;
                    int delivery;
                    if (rand() % 3 != 0 ||
                        (delivery = DescribeNearbyDeliveryMission(cityIndex, s_tavernNearbyDistance, -1)) <= 0 ||
                        (deliveryShip = g_deliveryMissions[delivery].ship) == 0) {
                        if (CommentAboutDaughterOrUpgradeOrGoods(cityIndex) ||
                            CommentAboutDaughterOrUpgradeOrGoods(cityIndex)) {
                            if (rand() % 2) {
                                FUN_004841b0(TAVERN_ANIM_BARTENDER_TIP);
                            }
                            strcat(g_strBuffer, "\n");
                        } else {
                            const cityStats& stats = g_cityStats[cityIndex];
                            const char* remark;
                            if (stats.nation == NAT_Pirate || stats.type > CT_DutchCity) {
                                remark = "'Where's your parrot?' he asks.\n";
                            } else if (stats.wealthLevel < s_tavernPoorWealth) {
                                remark = "'The economy here stinks, I'll bet if we got a new governor from a nearby "
                                         "settlement things would really pick up.'\n";
                            } else if (stats.wealthLevel > rand() % s_tavernRichWealthSpread + s_tavernRichWealth) {
                                remark = "'There's a whole lot of stinkin' rich folks in this town. A pirate attack "
                                         "might put the fear of God in 'em!'\n";
                            } else if ((unsigned char)stats.populationLevel < g_avgMajorCityPopulationLevel) {
                                remark = "'This town needs some fresh blood. I understand some European immigrants "
                                         "have arrived at the nearest Jesuit Mission.'\n";
                            } else {
                                remark = "'This town is bustin' at the seams. An indian attack might run off some of "
                                         "the riff-raff.'\n";
                            }
                            g_struct1.AppendText(remark);
                        }
                    }
                    bool tellGossip = true;
                    int mission = GetClosestCityMission(cityIndex, BMT_HuntPerson, (eMissionType)-1);
                    if (mission <= 0 || g_missions[mission].city != cityIndex) {
                        mission = GetClosestCityMission(cityIndex, BMT_VillainRoaming, (eMissionType)-1);
                    }
                    if (mission > 0) {
                        FUN_004841b0(TAVERN_ANIM_BARTENDER_WHISPER);
                        int villainShip = g_missions[mission].ship;
                        if ((villainShip != -1 && g_ships[villainShip].type >= 0 &&
                             g_ships[villainShip].destinationCity == cityIndex &&
                             (g_ships[villainShip].flags & SF_Unknown9)) ||
                            (g_missions[mission].basicType == BMT_HuntPerson && g_missions[mission].city == cityIndex)) {
                            tellGossip = false;
                            int villain = g_villainQuests[g_missions[mission].villainQuestIndex].villain;
                            switch (VillainKind(villain)) {
                                case 2:
                                    g_struct1.SetText("The bartender motions you over, 'The @EVILNAME is hiding in the "
                                                      "back. If you wish, I will take you to him.'\n",
                                                      g_evilNames[villain - V_Mendoza]);
                                    break;
                                case 1:
                                    g_struct1.SetText("The bartender motions you over, 'The @NPCADJECTIVE @CHAR. "
                                                      "@NPCNAME is hiding in the back. If you wish, I will take you to "
                                                      "him.'\n",
                                                      villain - V_Chatterly,
                                                      (char)(mission % CRIMINAL_LETTER_COUNT + 'A'),
                                                      g_criminalNames[villain - V_Chatterly]);
                                    break;
                                default:
                                    g_struct1.SetText("The bartender motions you over, 'The @TOP10 is hiding in the "
                                                      "back. If you wish, I will take you to him.'\n",
                                                      g_topPirateNames[villain]);
                                    break;
                            }
                            g_struct1.AppendText(" Yes, he must answer to me.\n No, the time is not right.\n");
                            FUN_0042f7d0(g_villainQuests[g_missions[mission].villainQuestIndex].villain +
                                             PIC_VILLAIN,
                                         4);
                            WordWrap(48, 0);
                            if (ShowTavernBox(g_windowWidth2 / 5, g_windowHeight2 / 16, s_tavernNoTimeout) == 0) {
                                StopDialogSounds();
                                DuelOptions options;
                                options.unk18 = cityIndex;
                                g_struct1.SetText("'You have found me at last Mr. @PCNAME, but you will regret crossing "
                                                  "swords with me! En Garde!'\n",
                                                  g_playerName);
                                UnkDisplayMessage1(48);
                                options.text0 = g_strBuffer;
                                g_struct1.SetText("'Guards, take this pathetic creature and escort him to the prison. ");
                                g_struct1.AppendText("Perhaps he will think twice before challenging a master swordsman "
                                                     "such as myself!'\n");
                                UnkDisplayMessage1(48);
                                options.text2 = g_strBuffer;
                                switch (g_missions[mission].detailedType) {
                                    case MT_ApprehendCriminal: {
                                        g_struct1.SetText("'You are a master swordsman, sir. ");
                                        g_struct1.AppendText("I will return to face justice in @CITYNAME. ",
                                                             g_cityNames[g_missions[mission].unkCity]);
                                        int item = rand() % SPECIAL_ITEM_COUNT;
                                        if (g_player.specialItems[SPECIAL_ITEM_JEWELRY] == 0 && rand() % 3 == 0) {
                                            item = SPECIAL_ITEM_JEWELRY;
                                        }
                                        if (g_player.specialItems[item] < SPECIAL_ITEM_MAX_LEVEL) {
                                            g_struct1.AppendText("You have certainly earned your reward. (@NUM \x01)",
                                                                 g_missions[mission].unkReward);
                                            if (g_player.specialItems[item] == 0) {
                                                g_struct1.AppendText(" But perhaps a gift of @RAREPROP1 will encourage "
                                                                     "you to overlook the overblown charges against "
                                                                     "me.'\n",
                                                                     item);
                                            } else {
                                                g_struct1.AppendText(" But perhaps a gift of @RAREPROP2 will encourage "
                                                                     "you to overlook the overblown charges against "
                                                                     "me.'\n",
                                                                     item);
                                            }
                                            g_struct1.AppendText(" No, you must stand trial.\n Excellent, I'll take "
                                                                 "it.\n");
                                        } else {
                                            g_struct1.AppendText("You have certainly earned your reward.' (@NUM \x01)",
                                                                 g_missions[mission].unkReward);
                                            strcat(g_strBuffer, "\n");
                                        }
                                        UnkDisplayMessage1(72);
                                        options.text1 = g_strBuffer;
                                        options.unk10 = item;
                                        options.villain = MT_ApprehendCriminal;
                                        break;
                                    }
                                    case MT_DefeatRaymondo:
                                        g_struct1.SetText("'You are a master swordsman, sir. I will reveal to you the "
                                                          "truth that you seek. ");
                                        g_struct1.AppendText("Your @RELATIVE is held captive in a remote location. ",
                                                             g_player.nRelativesFound);
                                        g_struct1.AppendText("This map should help you in your quest to restore your "
                                                             "family.'\n");
                                        UnkDisplayMessage1(48);
                                        options.text1 = g_strBuffer;
                                        options.villain = MT_DefeatRaymondo;
                                        break;
                                    case MT_DefeatMontalban:
                                        g_struct1.SetText("The evil Marquis leaps out of the window and disappears. ");
                                        g_struct1.AppendText("Among the papers in his room is a fragment of a map "
                                                             "showing the location of his secret hideout, deep in "
                                                             "indian territory.");
                                        UnkDisplayMessage1(48);
                                        options.text1 = g_strBuffer;
                                        options.villain = MT_DefeatMontalban;
                                        break;
                                }
                                PostTavernMusic(s_tavernMusicCommand);
                                TavernPopScreen();
                                FUN_004a7a40(0);
                                eVillain opponent = (eVillain)-1;
                                int opponentLevel = 5;
                                int questIndex = g_missions[mission].villainQuestIndex;
                                if (questIndex > 0) {
                                    int villainHere = g_villainQuests[questIndex].villain;
                                    if (villainHere >= V_Mendoza) {
                                        g_struct1.SetText("@EVILNAME", g_evilNames[villainHere - V_Mendoza]);
                                    } else if (villainHere >= V_Chatterly) {
                                        g_struct1.SetText("Mr. @CHAR. @NPCNAME",
                                                          (char)(mission % CRIMINAL_LETTER_COUNT + 'A'),
                                                          g_criminalNames[villainHere - V_Chatterly]);
                                        opponentLevel = 3;
                                    } else {
                                        g_struct1.SetText("@TOP10", g_topPirateNames[villainHere]);
                                    }
                                    opponent = (eVillain)g_villainQuests[g_missions[mission].villainQuestIndex].villain;
                                } else {
                                    g_struct1.SetText("Mendoza");
                                }
                                duelOutcome result;
                                duelOutcome outcome = *Duel(DST_Tavern, &result, -1, 4, -1, opponentLevel,
                                                            g_cityStats[cityIndex].nation, opponent, -1,
                                                            DuelSceneModel(), &options);
                                FUN_00412710();
                                FUN_004a8050(nation, musicNation, 1, false);
                                if (outcome.wonLost == DO_Won) {
                                    if (g_missions[mission].detailedType == MT_ApprehendCriminal) {
                                        StopDialogSounds();
                                        if (options.unk14 == 1) {
                                            g_player.specialItems[options.unk10]++;
                                            g_topPirates[0].uniqueItems++;
                                        } else {
                                            g_player.stock[0] += g_missions[mission].unkReward;
                                            AddLogEvent(LE_PlayerCapturedVillain, MT_ApprehendCriminal,
                                                        g_missions[mission].city, 0);
                                            AddCityFavorAndUpdateLog(g_missions[mission].unkCity, 2);
                                        }
                                    } else {
                                        AddLogEvent(LE_PlayerCapturedVillain, g_missions[mission].detailedType, 0, 0);
                                    }
                                    if (g_missions[mission].detailedType == MT_DefeatRaymondo) {
                                        StopDialogSounds();
                                        GiveMapPiece(MQ_LostRelative, g_cityStats[cityIndex].xPosLo,
                                                     g_cityStats[cityIndex].yPosLo, 1, 0);
                                    }
                                    if (g_missions[mission].detailedType == MT_DefeatMendoza) {
                                        int daughterCity = g_missions[mission].city;
                                        g_struct1.SetText("The governor's daughter is held hostage in a back room. ");
                                        g_struct1.AppendText("'Oh dear @RANK @PCNAME, I dreamt every night that you "
                                                             "would come to rescue me! ",
                                                             (unsigned char)g_player.promotions[g_cityStats[daughterCity]
                                                                                                    .nation],
                                                             g_playerName);
                                        g_struct1.AppendText("Let us return to my father in @CITYNAME and speak of our "
                                                             "future together.'\n",
                                                             g_cityNames[daughterCity]);
                                        UnkDisplayMessage1(32);
                                        FUN_00488ed0(0);
                                        PostTavernMusic(s_tavernMusicCommand);
                                        StopDialogSounds();
                                        PlayFoundPersonAnimationAndUpdateState(4, daughterCity, false);
                                        FUN_00488d90(8, 1, 2.0f, 1, -1, -1, -1, 0, g_unkTownSceneArg);
                                        if (!g_bUnkAudioDisabled) {
                                            AudioCommand music;
                                            music.type = s_tavernMusicStartCommand;
                                            music.args[0] = s_tavernMusicStartArg;
                                            music.args[1] = -1;
                                            music.values[0] = s_tavernMusicVolumeDefault;
                                            music.objects[0] = &g_unkAmbientSound;
                                            g_audioManager.m_queue.Post(music);
                                        }
                                        g_cities[g_missions[mission].city].romanceProgress++;
                                    }
                                    if (g_missions[mission].detailedType == MT_DefeatMontalban) {
                                        StopDialogSounds();
                                        GiveMapPiece(MQ_MontalbansHideout, g_cityStats[cityIndex].xPosLo,
                                                     g_cityStats[cityIndex].yPosLo, 1, 0);
                                    }
                                    HandleMissionOutcome(mission, MS_Dismiss);
                                    if (villainShip != -1) {
                                        g_ships[villainShip].type = -1;
                                    }
                                    FUN_00483ca0();
                                    FUN_004a82b0(0, 1);
                                    return;
                                }
                                g_player.morale--;
                                g_struct1.SetText("You are arrested and locked away in the @CITYNAME prison.\n",
                                                  g_cityNames[cityIndex]);
                                UnkDisplayMessage1(32);
                                TavernPopScreen();
                                FUN_00483ca0();
                                FUN_004a82b0(1, 0);
                                SpendTimeInPrison(cityIndex);
                                g_bOutOfPrison = 0;
                                FUN_00412710();
                                FUN_004a78a0(0);
                                FUN_00488d90(7, 1, 2.0f, 1, -1, -1, -1, 0, g_unkTownSceneArg);
                                HandleMissionOutcome(mission, MS_Dismiss);
                                if (villainShip != -1) {
                                    g_ships[villainShip].type = -1;
                                }
                                return;
                            }
                            StopDialogSounds();
                        }
                        if (villainShip != -1 && g_ships[villainShip].type >= 0) {
                            ship& s = g_ships[villainShip];
                            if (!(s.flags & SF_Unknown9)) {
                                int villain = g_villainQuests[g_missions[mission].villainQuestIndex].villain;
                                if (s.destinationCity == cityIndex) {
                                    int daysAgo = (g_elapsedGameTicks - s.createdTime) * s_tavernDaysPerMonth /
                                                      TICKS_PER_MONTH +
                                                  2;
                                    switch (VillainKind(villain)) {
                                        case 2:
                                            g_struct1.SetText("The bartender motions you over, 'The evil @EVILNAME is "
                                                              "on his way here, he set sail from @CITYNAME @NUM days "
                                                              "ago.'\n",
                                                              g_evilNames[villain - V_Mendoza],
                                                              g_cityNames[s.startingCity], daysAgo);
                                            break;
                                        case 1:
                                            g_struct1.SetText("The bartender motions you over, 'The evil @NPCADJECTIVE "
                                                              "@CHAR. @NPCNAME is on his way here, he set sail from "
                                                              "@CITYNAME @NUM days ago.'\n",
                                                              villain - V_Chatterly,
                                                              (char)(mission % CRIMINAL_LETTER_COUNT + 'A'),
                                                              g_criminalNames[villain - V_Chatterly],
                                                              g_cityNames[s.startingCity], daysAgo);
                                            break;
                                        default:
                                            g_struct1.SetText("The bartender motions you over, 'The evil @TOP10 is on "
                                                              "his way here, he set sail from @CITYNAME @NUM days "
                                                              "ago.'\n",
                                                              g_topPirateNames[villain], g_cityNames[s.startingCity],
                                                              daysAgo);
                                            break;
                                    }
                                    g_struct1.AppendText(" I see. I'll note that in my log.\n");
                                    WordWrap(48, 0);
                                    FUN_0042f7d0(g_villainQuests[g_missions[mission].villainQuestIndex].villain +
                                                     PIC_VILLAIN,
                                                 4);
                                    ShowTavernBox(g_windowWidth2 / 5, g_windowHeight2 / 16, s_tavernNoTimeout);
                                    StopDialogSounds();
                                    int questIndex = g_missions[mission].villainQuestIndex;
                                    AddLogEvent(LE_VillainSeenInCity, s.startingCity,
                                                g_villainQuests[questIndex].villain,
                                                villainShip % CRIMINAL_LETTER_COUNT + 'A');
                                    tellGossip = false;
                                    if (questIndex > 0) {
                                        UpdateVillainQuestInfo(questIndex);
                                        ShowVillainQuestSummary(questIndex);
                                    } else {
                                        FUN_00444e10("", villainShip, 1);
                                    }
                                } else if (s.startingCity == cityIndex) {
                                    int daysAgo = (g_elapsedGameTicks - s.createdTime) * s_tavernDaysPerMonth /
                                                      TICKS_PER_MONTH +
                                                  2;
                                    switch (VillainKind(villain)) {
                                        case 2:
                                            g_struct1.SetText("The bartender motions you over, 'The evil @EVILNAME was "
                                                              "seen in town, but set sail @NUM days ago in the "
                                                              "direction of @CITYNAME.'\n",
                                                              g_evilNames[villain - V_Mendoza], daysAgo,
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                        case 1:
                                            g_struct1.SetText("The bartender motions you over, 'The evil @NPCADJECTIVE "
                                                              "@NPCNAME was seen in town, but set sail @NUM days ago "
                                                              "in the direction of @CITYNAME.'\n",
                                                              villain - V_Chatterly,
                                                              g_criminalNames[villain - V_Chatterly], daysAgo,
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                        default:
                                            g_struct1.SetText("The bartender motions you over, 'The evil @TOP10 was "
                                                              "seen in town, but set sail @NUM days ago in the "
                                                              "direction of @CITYNAME.'\n",
                                                              g_topPirateNames[villain], daysAgo,
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                    }
                                    g_struct1.AppendText(" Hmmmm, I'll note that in my log.\n");
                                    WordWrap(48, 0);
                                    FUN_0042f7d0(g_villainQuests[g_missions[mission].villainQuestIndex].villain +
                                                     PIC_VILLAIN,
                                                 4);
                                    ShowTavernBox(g_windowWidth2 / 5, g_windowHeight2 / 16, s_tavernNoTimeout);
                                    StopDialogSounds();
                                    int questIndex = g_missions[mission].villainQuestIndex;
                                    AddLogEvent(LE_VillainSeenInCity, s.destinationCity,
                                                g_villainQuests[questIndex].villain, 0);
                                    tellGossip = false;
                                    if (questIndex > 0) {
                                        UpdateVillainQuestInfo(questIndex);
                                        ShowVillainQuestSummary(questIndex);
                                    } else {
                                        FUN_00444e10("", villainShip, 1);
                                    }
                                }
                            }
                            if (s.type >= 0 && GetRoughDistanceToCity(cityIndex, villainShip) < s_tavernNearbyDistance &&
                                g_eventLog[g_logEventCount - 1].type != LE_VillainSeenInCity) {
                                int villain = g_villainQuests[g_missions[mission].villainQuestIndex].villain;
                                if (!(s.flags & SF_Unknown9)) {
                                    switch (VillainKind(villain)) {
                                        case 2:
                                            g_struct1.SetText("The bartender scratches his head, 'The evil @EVILNAME? "
                                                              "Last I heard he had left @CITYNAME and was headed in "
                                                              "the direction of @CITYNAME.'\n",
                                                              g_evilNames[villain - V_Mendoza],
                                                              g_cityNames[s.startingCity],
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                        case 1:
                                            g_struct1.SetText("The bartender scratches his head, 'The evil "
                                                              "@NPCADJECTIVE @NPCNAME? Last I heard he had left "
                                                              "@CITYNAME and was headed in the direction of "
                                                              "@CITYNAME.'\n",
                                                              villain - V_Chatterly,
                                                              g_criminalNames[villain - V_Chatterly],
                                                              g_cityNames[s.startingCity],
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                        default:
                                            g_struct1.SetText("The bartender scratches his head, 'The evil @TOP10? "
                                                              "Last I heard he had left @CITYNAME and was headed in "
                                                              "the direction of @CITYNAME.'\n",
                                                              g_topPirateNames[villain], g_cityNames[s.startingCity],
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                    }
                                } else {
                                    switch (VillainKind(villain)) {
                                        case 2:
                                            g_struct1.SetText("The bartender scratches his head, 'The evil @EVILNAME? "
                                                              "Last I heard he was holed up in @CITYNAME.'\n",
                                                              g_evilNames[villain - V_Mendoza],
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                        case 1:
                                            g_struct1.SetText("The bartender scratches his head, 'The evil "
                                                              "@NPCADJECTIVE @NPCNAME? Last I heard he was holed up "
                                                              "in @CITYNAME.'\n",
                                                              villain - V_Chatterly,
                                                              g_criminalNames[villain - V_Chatterly],
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                        default:
                                            g_struct1.SetText("The bartender scratches his head, 'The evil @TOP10? "
                                                              "Last I heard he was holed up in @CITYNAME.'\n",
                                                              g_topPirateNames[villain],
                                                              g_cityNames[s.destinationCity]);
                                            break;
                                    }
                                }
                                g_struct1.AppendText(" Well, I'll note that in my log.\n");
                                WordWrap(48, 0);
                                FUN_0042f7d0(g_villainQuests[g_missions[mission].villainQuestIndex].villain +
                                                 PIC_VILLAIN,
                                             4);
                                ShowTavernBox(g_windowWidth2 / 5, g_windowHeight2 / 16, s_tavernNoTimeout);
                                StopDialogSounds();
                                int questIndex = g_missions[mission].villainQuestIndex;
                                AddLogEvent(LE_VillainSeenInCity, s.destinationCity,
                                            g_villainQuests[questIndex].villain, 0);
                                if (questIndex > 0) {
                                    UpdateVillainQuestInfo(questIndex);
                                    ShowVillainQuestSummary(questIndex);
                                } else {
                                    FUN_00444e10("", villainShip, 1);
                                }
                                goto bartenderDone;
                            }
                        }
                        if (!tellGossip) {
                            goto bartenderDone;
                        }
                    }
                    g_unkMessageBoxAnchor = s_tavernMessageBoxRaised;
                    WordWrap(48, 0);
                    ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, s_tavernNoTimeout);
                    StopDialogSounds();
                    if (deliveryShip > 0) {
                        g_unkMessageBoxAnchor = 0;
                        GetShipName(deliveryShip);
                        FUN_00444e10("", deliveryShip, 3);
                    }
                }
                g_unkSceneWaitMode = 1;
                if (g_townSceneAnimation == TAVERN_ANIM_BARTENDER_WHISPER) {
                    FUN_004841b0(TAVERN_ANIM_BARTENDER_WHISPER_END);
                    g_unkSceneWaitMode = 2;
                } else {
                    int end = TAVERN_ANIM_BARTENDER_TIP_END;
                    if (g_townSceneAnimation != TAVERN_ANIM_BARTENDER_TIP) {
                        end = TAVERN_ANIM_BARTENDER_END;
                    }
                    FUN_004841b0(end);
                }
                g_strBuffer[0] = '\0';
                ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, s_tavernWaitTimeout);
                StopDialogSounds();
                g_unkSceneWaitMode = 0;
                animation = TAVERN_ANIM_AFTER_BARTENDER;
            bartenderDone:;
            }
        } else if (command == TC_Person + TS_Barmaid && !(g_talkedToInTavern & TP_Barmaid)) {
            bool waitedForKey = false;
            int shipToShow = -1;
            FUN_004840f0(2);
            cityStats& stats = g_cityStats[cityIndex];
            if (stats.flags & CF_HasAnnoyingCaptainInTavern) {
                FUN_004841b0(TAVERN_ANIM_CAPTAIN);
                g_struct1.SetText("The barmaid is annoyed by the pushy captain of the guard. 'Buzz off you young "
                                  "whippersnapper or I'll run you through,' he threatens. You reply...\n");
                g_struct1.AppendText(" Pardon my insolence, sir.\n I'll teach you some manners, knave!\n");
                WordWrap(48, 0);
                if (ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, s_tavernNoTimeout) == 1) {
                    StopDialogSounds();
                    FUN_004841b0(TAVERN_ANIM_CAPTAIN_DUEL);
                    g_unkSceneWaitMode = 1;
                    g_strBuffer[0] = '\0';
                    ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, s_tavernWaitTimeout);
                    StopDialogSounds();
                    g_unkSceneWaitMode = 0;
                    FUN_004ae210();
                    TavernPopScreen();
                    FUN_004a82b0(1, 0);
                    PopCamera();
                    g_struct1.SetText("Annoying Captain");
                    DuelOptions options;
                    options.unk18 = cityIndex;
                    duelOutcome result;
                    duelOutcome outcome = *Duel(DST_Tavern, &result, -1, 4, -1, 2, stats.nation, (eVillain)-1, -1, 0,
                                                &options);
                    if (g_unkTownCameraModel == 0) {
                        PopCamera();
                    } else {
                        FUN_004ae5b0(g_unkTownCameraModel, "Camera All");
                    }
                    if (g_gameFlags & GF_InLandingParty) {
                        PushScreenState((g_screenId & ~s_tavernDuelScreenCleared) | s_tavernDuelScreenLanding);
                    } else {
                        PushScreenState(g_screenId & ~s_tavernDuelScreenCleared);
                    }
                    FUN_004a8050(nation, musicNation, 1, false);
                    if (outcome.wonLost != DO_Won) {
                        goto leaveTavern;
                    }
                    stats.flags = (eCityFlags)(stats.flags & ~CF_HasAnnoyingCaptainInTavern);
                    FUN_004841b0(TAVERN_ANIM_BARMAID_PLEASED);
                    g_struct1.SetText("'My, but you're a bold one. That quick sword of yours will come in handy around "
                                      "these parts. Looks like more men are looking to join your crew.'\n");
                    WordWrap(48, 0);
                    ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, s_tavernNoTimeout);
                    StopDialogSounds();
                    g_cities[cityIndex].baseRecruitableMen += s_tavernCaptainRecruits;
                    g_curRecruitableMen += s_tavernCaptainRecruits;
                    g_tavernRecruitResult = 0;
                    FUN_004841b0(TAVERN_ANIM_BARMAID);
                    animation = TAVERN_ANIM_AFTER_BARMAID;
                } else {
                    StopDialogSounds();
                    animation = TAVERN_ANIM_IDLE;
                }
            } else {
                FUN_004841b0(TAVERN_ANIM_BARMAID);
                int questToShow = 0;
                if (rand() % 3 != 0 || (questToShow = GetClosestVillainQuestInfo(stats.xPosLo, stats.yPosLo)) == 0) {
                    do {
                        g_strBuffer[0] = '\0';
                        switch (rand() % 8) {
                            case 0:
                                if (stats.flags & CF_UnkGavePromotion) {
                                    if ((char)g_player.promotions[stats.nation] == R_LetterOfMarque) {
                                        g_struct1.SetText("The barmaid eyes you warmly, 'Congratulations @PCNAME, I "
                                                          "hear you've been given an @NATIONALITY Letter of Marque. ",
                                                          g_playerName, stats.nation);
                                        g_struct1.AppendText("I expect you'll be dripping in gold the next time you "
                                                             "visit this tavern.'\n");
                                    } else {
                                        g_struct1.SetText("The barmaid eyes you warmly, 'Congratulations @PCNAME, I "
                                                          "hear you've been promoted to @RANK.'\n",
                                                          g_playerName,
                                                          (unsigned char)g_player.promotions[stats.nation]);
                                        g_struct1.AppendText("'Well, shucks', you reply modestly.\n");
                                        FUN_0042f7d0((unsigned char)g_player.promotions[stats.nation] +
                                                         PIC_RANK,
                                                     4);
                                    }
                                    FUN_004841b0(TAVERN_ANIM_BARMAID_PLEASED);
                                    stats.flags = (eCityFlags)(stats.flags & ~CF_UnkGavePromotion);
                                }
                                break;
                            case 1: {
                                int bestDistance = s_tavernShipNearbyDistance;
                                for (int i = FLEET_SIZE; i < SHIP_COUNT; ++i) {
                                    const ship& s = g_ships[i];
                                    if (s.type != -1 && s.career == CAR_Smuggler && s.nation != stats.nation &&
                                        !(g_player.specialists & (1 << (i % SPECIALIST_COUNT)))) {
                                        int distance = GetRoughDistanceBetweenShips(i, 0);
                                        if (distance < bestDistance &&
                                            distance <= GetRoughDistanceToCity(s.destinationCity, i)) {
                                            bestDistance = distance;
                                            shipToShow = i;
                                        }
                                    }
                                }
                                if (shipToShow != -1) {
                                    g_talkedToInTavern |= TP_Barmaid;
                                    GetShipName(shipToShow);
                                    int specialist = shipToShow % SPECIALIST_COUNT;
                                    g_struct1.SetText("'It's rumored that there's a skilled @SPEC on board the "
                                                      "'@SHIPNAME'. ",
                                                      specialist, g_sTmpShipName);
                                    ship& s = g_ships[shipToShow];
                                    g_struct1.AppendText(" I believe she's @ANATIONALITY @SHIPTYPE bound for "
                                                         "@CITYNAME', the barmaid whispers.\n",
                                                         s.nation, s.type, g_cityNames[s.destinationCity]);
                                    s.flags = (eShipFlags)(s.flags | (SF_UnkHasSpecialist | SF_UnkMissionDescribed |
                                                                      SF_UnkToldPlayerAboutGold));
                                    s.speed = 0;
                                    AddLogEvent(LE_SmugglerGoingToCity, s.nation, s.destinationCity, specialist);
                                    FUN_0042f7d0(specialist + PIC_SPECIALIST, s.nation);
                                }
                                break;
                            }
                            case 2:
                                if (g_player.topPirateOrdinalNoticed > g_topPirates[0].ordinal) {
                                    g_struct1.SetText("The barmaid notices you immediately, 'I tremble with "
                                                      "apprehension @PCNAME. It's said you're now the @ORDINAL most "
                                                      "notorious pirate on the entire Spanish Main.'\n",
                                                      g_playerName, g_topPirates[0].ordinal);
                                    g_struct1.AppendText("'Fear not, madam', you reply graciously.\n");
                                    g_player.topPirateOrdinalNoticed = g_topPirates[0].ordinal;
                                    FUN_0042f7d0(PIC_NOTORIETY, 4);
                                    FUN_004841b0(TAVERN_ANIM_BARMAID_PLEASED);
                                }
                                break;
                            case 3:
                                if (g_treasureShipCity != -1 &&
                                    g_eventLog[g_logEventCount - 1].type != LE_SpanishTreasureFleetGoingToCity &&
                                    GetRoughDistanceBetweenCities(cityIndex, g_treasureShipCity) <
                                        s_tavernNearbyDistance) {
                                    g_struct1.SetText("'It's rumored that the Spanish Treasure Fleet is headed for "
                                                      "@CITYNAME with a fortune in gold bullion!'\n Indeed! I'll note "
                                                      "that in my log.\n",
                                                      g_cityNames[g_treasureShipCity]);
                                    AddLogEvent(LE_SpanishTreasureFleetGoingToCity, g_treasureShipCity, 0, 0);
                                    for (int i = FLEET_SIZE; i < SHIP_COUNT; ++i) {
                                        if (g_ships[i].flags & SF_UnkTreasureFleet) {
                                            g_ships[i].flags = (eShipFlags)(g_ships[i].flags | SF_UnkMissionDescribed);
                                        }
                                    }
                                    FUN_0042f7d0(PIC_TREASURE_FLEET, 0);
                                    g_talkedToInTavern |= TP_Barmaid;
                                    FUN_004841b0(TAVERN_ANIM_BARMAID_NEWS);
                                }
                                break;
                            case 4: {
                                int pirate = 0;
                                int bestDistance = s_tavernPirateHideoutDistance;
                                for (int p = 1; p < TOP_PIRATE_COUNT; ++p) {
                                    int distance = GetRoughDistanceBetweenCities(g_topPirates[p].baseCity, cityIndex);
                                    if (g_topPirates[p].goldPlundered != 0 && distance < bestDistance &&
                                        distance != 0) {
                                        bestDistance = distance;
                                        pirate = p;
                                    }
                                }
                                if (pirate == 0) {
                                    break;
                                }
                                topPirate& tp = g_topPirates[pirate];
                                int baseCity = tp.baseCity;
                                int nearCity = GetClosestCity(g_cityStats[baseCity].xPosLo, g_cityStats[baseCity].yPosLo,
                                                              ALL_NATIONS, 9999, TOWN_CITY_FLAGS_UNREACHABLE);
                                if (tp.shipIndex == 0) {
                                    short newShip = (short)CreateVillainShip(baseCity, tp.shipType);
                                    tp.shipIndex = newShip;
                                    ship& s = g_ships[newShip];
                                    s.nameIndex = (short)pirate;
                                    int extraGold = rand() % 100;
                                    s.stock.topPirate.topPirateOwner = (short)pirate;
                                    s.stock.normal.gold = (short)(extraGold + tp.goldPlundered / 10);
                                    s.flags = (eShipFlags)(s.flags | (SF_HasTopPirate | SF_UnkMission1));
                                    for (int k = 0; k <= pirate; ++k) {
                                        s.upgrades &= ~(1 << (rand() % 8));
                                    }
                                }
                                short pirateShip = tp.shipIndex;
                                if (!(tp.flags & TPF_HasVillainQuest)) {
                                    tp.flags = (eTopPirateFlags)(tp.flags | TPF_HasVillainQuest);
                                    int quest = (short)AddVillainQuest(VQ_HuntPirate, pirateShip, -1, (eVillain)pirate);
                                    tp.villainQuestIndex = (short)quest;
                                    g_villainQuests[quest].baseCity = tp.baseCity;
                                    short move;
                                    switch (rand() % 6) {
                                        case 0:
                                            move = s_tavernPirateSpecialMoves[0];
                                            break;
                                        case 1:
                                            move = s_tavernPirateSpecialMoves[1];
                                            break;
                                        case 2:
                                            move = s_tavernPirateSpecialMoves[2];
                                            break;
                                        case 3:
                                            move = s_tavernPirateSpecialMoves[3];
                                            break;
                                        case 4:
                                            move = s_tavernPirateSpecialMoves[4];
                                            break;
                                        case 5:
                                            move = s_tavernPirateSpecialMoves[5];
                                            break;
                                        default:
                                            move = -1;
                                            break;
                                    }
                                    g_villainQuests[quest].flags |= VQF_BaseCityKnown;
                                    g_villainQuests[quest].specialMove = move;
                                    UpdateVillainQuestInfo(quest);
                                    GetShipName(pirateShip);
                                    g_struct1.SetText("@TOP10, (the @ORDINAL most notorious pirate in the Caribbean), "
                                                      "sails out of the pirate haven '@CITYNAME' near the city of "
                                                      "@CITYNAME. ",
                                                      g_topPirateNames[pirate], tp.ordinal, g_cityNames[tp.baseCity],
                                                      g_cityNames[nearCity]);
                                    g_struct1.AppendText("He's known to carry over @NUM gold doubloons!\n",
                                                         g_ships[pirateShip].stock.normal.gold / 100 * 100);
                                    g_cityStats[tp.baseCity].flags =
                                        (eCityFlags)(g_cityStats[tp.baseCity].flags | CF_DetailsKnown | CF_Unknown8);
                                    questToShow = quest;
                                } else {
                                    questToShow = GetVillainQuestInfo(tp.villainQuestIndex, tp.ordinal);
                                }
                                g_talkedToInTavern |= TP_Barmaid;
                                shipToShow = -1;
                                if (questToShow != 0) {
                                    FUN_0042f7d0(pirate + PIC_TOP_PIRATE, 4);
                                    g_talkedToInTavern |= TP_Barmaid;
                                }
                                break;
                            }
                            case 5:
                                if (rand() % 3 == 0) {
                                    int leastFavor = 0;
                                    int bountyNation;
                                    for (int n = NAT_Spanish; n <= NAT_Dutch; ++n) {
                                        if (g_player.favorWithNations[n] < leastFavor) {
                                            leastFavor = g_player.favorWithNations[n];
                                            bountyNation = n;
                                        }
                                    }
                                    if (leastFavor != 0) {
                                        g_struct1.SetText("'It's rumored the @NATIONALITY have put a price on your head "
                                                          "of @NUM,000 gold pieces', the barmaid whispers.\n",
                                                          bountyNation, -leastFavor);
                                        FUN_0042f7d0(bountyNation + PIC_BOUNTY, 4);
                                        g_talkedToInTavern |= TP_Barmaid;
                                    }
                                }
                                break;
                            case 6:
                                if (rand() % 5 == 0) {
                                    g_struct1.SetText("It's pretty quiet around here, sweetie.\n");
                                    g_talkedToInTavern |= TP_Barmaid;
                                }
                                break;
                            case 7: {
                                int mostGold = 0;
                                for (int i = FLEET_SIZE; i < SHIP_COUNT; ++i) {
                                    const ship& s = g_ships[i];
                                    if (s.type != -1 && s.nation != NAT_Pirate && s.nation != stats.nation &&
                                        !(s.flags & SF_Unknown9) && s.career != CAR_Escort) {
                                        int distance = GetRoughDistanceBetweenShips(i, 0);
                                        if (distance < s_tavernShipNearbyDistance &&
                                            distance <= GetRoughDistanceToCity(s.destinationCity, i) &&
                                            s.stock.normal.gold > mostGold) {
                                            mostGold = s.stock.normal.gold;
                                            shipToShow = i;
                                        }
                                    }
                                }
                                if (shipToShow != -1) {
                                    g_talkedToInTavern |= TP_Barmaid;
                                    GetShipName(shipToShow);
                                    ship& s = g_ships[shipToShow];
                                    short gold = s.stock.normal.gold;
                                    if (gold <= s_tavernMinShipGold) {
                                        gold = s_tavernMinShipGold;
                                    }
                                    s.stock.normal.gold = gold;
                                    g_struct1.SetText("'It's rumored that the '@SHIPNAME' bound for @CITYNAME is "
                                                      "carrying over @NUM in gold!",
                                                      g_sTmpShipName, g_cityNames[s.destinationCity],
                                                      gold / 100 * 100);
                                    g_struct1.AppendText(" I believe she's @ANATIONALITY @SHIPTYPE', the barmaid "
                                                         "whispers.\n",
                                                         s.nation, s.type);
                                    s.flags = (eShipFlags)(s.flags | (SF_UnkMissionDescribed | SF_UnkToldPlayerAboutGold));
                                    s.speed = 0;
                                    FUN_0042f7d0(s.type % SHIP_CLASS_COUNT + PIC_SHIP_CLASS, s.nation);
                                    FUN_004841b0(TAVERN_ANIM_BARMAID_NEWS);
                                }
                                break;
                            }
                        }
                    } while (g_strBuffer[0] == '\0');
                }
                WordWrap(52, 0);
                if (g_strBuffer[0] != '\0') {
                    ShowTavernBox(g_windowWidth2 / 5, g_windowHeight2 / 16, s_tavernNoTimeout);
                    StopDialogSounds();
                }
                if (shipToShow >= 0) {
                    GetShipName(shipToShow);
                    const ship& s = g_ships[shipToShow];
                    g_struct1.SetText("@NATIONALITY @SHIPTYPE headed for @CITYNAME", s.nation, s.type,
                                      g_cityNames[s.destinationCity]);
                    FUN_00444e10(g_strBuffer, shipToShow, 3);
                    waitedForKey = true;
                    FlushInput();
                    g_talkedToInTavern |= TP_Barmaid;
                }
                if (questToShow != 0) {
                    ShowVillainQuestSummary(questToShow);
                    waitedForKey = true;
                    FlushInput();
                    g_talkedToInTavern |= TP_Barmaid;
                }
                animation = TAVERN_ANIM_AFTER_BARMAID;
            }
            FUN_004841b0(g_townSceneAnimation + TAVERN_ANIM_END_OFFSET);
            g_unkSceneWaitMode = 1;
            g_strBuffer[0] = '\0';
            if (!waitedForKey) {
                ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, s_tavernWaitTimeout);
            }
            StopDialogSounds();
            g_unkSceneWaitMode = 0;
        }

        if (command == TC_Person + TS_Recruits) {
            if (g_curRecruitableMen >= s_tavernMinRecruits) {
                int cheer = 0;
                int men = g_curRecruitableMen;
                switch (g_cityStats[cityIndex].wealthLevel / s_tavernWealthPerBand) {
                    case 0:
                        g_struct1.SetText("Times are tough in @CITYNAME. A hardy band of @NUM men offers to join your "
                                          "current crew of @NUM.\n Welcome aboard mates!\n Sorry lads, we're full.\n",
                                          g_cityNames[cityIndex], men, g_player.crew);
                        break;
                    case 1:
                        g_struct1.SetText("Jobs are scarce in @CITYNAME. An experienced band of @NUM men offers to join "
                                          "your current crew of @NUM.\n Welcome aboard mates!\n Sorry lads, we're "
                                          "full.\n",
                                          g_cityNames[cityIndex], men, g_player.crew);
                        break;
                    case 2:
                        g_struct1.SetText("The locals are mostly content, yet a eager band of @NUM men offers to join "
                                          "your current crew of @NUM.\n Welcome aboard mates!\n Sorry lads, we're "
                                          "full.\n",
                                          men, g_player.crew);
                        break;
                    default:
                        g_struct1.SetText("Despite the booming economy, an adventurous band of @NUM men offers to join "
                                          "your current crew of @NUM.\n Welcome aboard mates!\n Sorry lads, we're "
                                          "full.\n",
                                          men, g_player.crew);
                        break;
                }
                WordWrap(56, 0);
                FUN_004841b0(TAVERN_ANIM_RECRUITS);
                StopDialogSounds();
                UnkPlaySound1(&g_unkDialogSound1, -1, -1, 0x131, -1, -1, -1.0f);
                FUN_004840f0(4);
                if (UnkShowMsgOrAskPlayer(g_windowWidth2 / 6, 6, "", GetRoomForMoreCrew() == 0, s_tavernNoTimeout,
                                          (void*)FUN_00484bd0, 0, -1, 0, 0) == 0) {
                    g_player.crew += g_curRecruitableMen;
                    g_cities[cityIndex].baseRecruitableMen = 0;
                    g_curRecruitableMen = 0;
                    UpdateCrewAndCargoAllocation(0, 0);
                    FUN_004841b0(TAVERN_ANIM_RECRUITS_JOIN);
                    StopDialogSounds();
                    UnkPlaySound1(&g_unkDialogSound1, -1, -1, 0x12e, -1, -1, -1.0f);
                    g_tavernRecruitResult = 1;
                    cheer = 1;
                } else {
                    FUN_004841b0(TAVERN_ANIM_RECRUITS_DECLINE);
                    StopDialogSounds();
                    UnkPlaySound1(&g_unkDialogSound1, -1, -1, 0x12f, -1, -1, -1.0f);
                    g_tavernRecruitResult = 2;
                }
                g_unkSceneWaitMode = 1;
                g_strBuffer[0] = '\0';
                ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, s_tavernWaitTimeout);
                StopDialogSounds();
                g_unkSceneWaitMode = 0;
                animation = TAVERN_ANIM_AFTER_RECRUITS;
                if (cheer) {
                    StopDialogSounds();
                    UnkPlaySound1(&g_unkDialogSound1, -1, -1, 0x130, -1, -1, -1.0f);
                }
            }
        } else if (command == TC_Person + TS_MysteriousTraveler) {
            if (!(g_talkedToInTavern & TP_MysteriousTraveler)) {
                g_talkedToInTavern |= TP_MysteriousTraveler;
                int mapPrice = (g_difficulty + 2) * 100;
                if (g_mapQuests[0].xPosLo != 0 && g_mapQuests[0].topPirate > s_tavernTopPirateVisibleOrdinal) {
                    mapPrice /= 2;
                }
                int travelerAnimation;
                if (g_player.stock[0] >= mapPrice && !(g_cityStats[cityIndex].flags & CF_Unknown7) &&
                    ((g_mapQuests[0].flags & MAP_QUEST_MISSING_PIECES) || g_mapQuests[0].xPosLo == 0) &&
                    TavernRandomBelow((g_player.stock[0] < s_tavernRichFolkGold) + 2) != 0) {
                    if (g_mapQuests[0].xPosLo == 0) {
                        GiveMapPiece(MQ_BuriedTreasure, g_cityStats[cityIndex].xPosLo, g_cityStats[cityIndex].yPosLo,
                                     -1, 0);
                        if (g_mapQuests[0].topPirate == -1) {
                            g_mapQuests[0].xPosLo = 0;
                            goto travelerOffers;
                        }
                        g_struct1.SetText("A mysterious traveler offers to sell you part of a secret map showing the "
                                          "location of the pirate @TOP10's buried treasure for @NUM \x01.\n I'll take "
                                          "it.\n No, thanks.\n",
                                          g_topPirateNames[g_mapQuests[0].topPirate], mapPrice);
                    } else {
                        g_struct1.SetText("A mysterious traveler offers to sell you an additional part of a secret map "
                                          "showing the location of @TOP10's buried treasure for @NUM \x01.\n I'll take "
                                          "it.\n No, thanks.\n",
                                          g_topPirateNames[g_mapQuests[0].topPirate], mapPrice);
                    }
                    WordWrap(56, 0);
                    FUN_004841b0(TAVERN_ANIM_TRAVELER_MAP);
                    FUN_004840f0(1);
                    if (ShowTavernBox(g_windowWidth2 / 16, g_windowHeight2 / 16, s_tavernNoTimeout) == 0) {
                        StopDialogSounds();
                        g_player.stock[0] -= mapPrice;
                        GiveMapPiece(MQ_BuriedTreasure, g_cityStats[cityIndex].xPosLo, g_cityStats[cityIndex].yPosLo,
                                     1, 0);
                        g_cityStats[cityIndex].flags = (eCityFlags)(g_cityStats[cityIndex].flags | CF_Unknown7);
                        travelerAnimation = TAVERN_ANIM_TRAVELER_MAP_SOLD;
                    } else {
                        StopDialogSounds();
                        if (g_mapQuests[0].flags == MAP_QUEST_MISSING_PIECES) {
                            g_mapQuests[0].xPosLo = 0;
                        }
                        travelerAnimation = TAVERN_ANIM_TRAVELER_MAP_REFUSED;
                    }
                } else {
                    if (g_player.stock[0] < 0) {
                        goto travelerDone;
                    }
                travelerOffers:
                    int item;
                    int price;
                    do {
                        FUN_004841b0(TAVERN_ANIM_TRAVELER);
                        FUN_004840f0(1);
                        if (rand() % 3 == 0) {
                            goto travelerNews;
                        }
                        int raymondo = GetClosestCityMission(-1, BMT_VillainRoaming, MT_DefeatRaymondo);
                        if (rand() % 3 == 0 && raymondo <= 0 && g_player.stock[0] >= s_tavernFamilyNewsPrice &&
                            g_player.nRelativesFound < s_tavernMaxRelatives &&
                            (g_mapQuests[MQ_LostRelative].xPosLo == 0 ||
                             (g_mapQuests[MQ_LostRelative].flags & MAP_QUEST_MISSING_PIECES))) {
                            goto travelerFamily;
                        }
                        price = (GetCityProsperity(cityIndex) / 10 + 5) * (g_difficulty + 2) * 50;
                        item = g_curSpecialItemOffered;
                        while (g_player.specialItems[item] == SPECIAL_ITEM_MAX_LEVEL && rand() % 100 != 0) {
                            item = rand() % SPECIAL_ITEM_COUNT;
                        }
                        if (g_player.specialItems[SPECIAL_ITEM_JEWELRY] == 0 &&
                            (g_cities[cityIndex].romanceProgress == RP_DancedWell || rand() % 3 == 0)) {
                            item = SPECIAL_ITEM_JEWELRY;
                        }
                    } while (g_player.specialItems[item] >= SPECIAL_ITEM_MAX_LEVEL);
                    {
                        int cost = price * 3;
                        if (g_player.specialItems[item] == 0) {
                            cost = price;
                            g_struct1.SetText("A mysterious traveler offers to sell you @APROP1. '@PCNAME, @PROP3 and "
                                              "can be yours for only @NUM gold pieces.' ",
                                              item, g_playerName, item, cost);
                        } else {
                            g_struct1.SetText("A mysterious traveler offers to sell you @APROP2. '@PCNAME, @PROP3 and "
                                              "can be yours for only @NUM gold pieces.' ",
                                              item, g_playerName, item, cost);
                        }
                        if (g_player.stock[0] < cost) {
                            g_struct1.AppendText("Unfortunately you only have @NUM gold pieces.\n", g_player.stock[0]);
                        } else {
                            g_struct1.AppendText("(You currently have @NUM \x01.)\n", g_player.stock[0]);
                            g_struct1.AppendText(" I'll take it.\n That's too much for me.\n");
                        }
                        WordWrap(48, 0);
                        FUN_0042f7d0(item + g_player.specialItems[item] * SPECIAL_ITEM_COUNT + PIC_ITEM, 4);
                        FUN_004841b0(TAVERN_ANIM_TRAVELER);
                        if (ShowTavernBox(g_windowWidth2 / 6, 8, s_tavernNoTimeout) == 0) {
                            StopDialogSounds();
                            AddLogEvent(LE_PlayerGotItem, item, g_player.specialItems[item], 0);
                            g_player.stock[0] -= cost;
                            g_topPirates[0].uniqueItems++;
                            g_player.specialItems[item]++;
                            travelerAnimation = TAVERN_ANIM_TRAVELER_SOLD;
                        } else {
                            StopDialogSounds();
                            g_talkedToInTavern |= TP_MysteriousTraveler;
                            travelerAnimation = TAVERN_ANIM_TRAVELER_REFUSED;
                        }
                    }
                    goto travelerAnimate;
                travelerNews: {
                    int newsCity;
                    for (int tries = 0; tries < s_tavernNewsTries; ++tries) {
                        newsCity = rand() % MAJOR_CITY_COUNT;
                        if (!(g_cityStats[newsCity].flags & CF_DetailsKnown) &&
                            !(g_cityStats[newsCity].flags & CF_Invisible)) {
                            break;
                        }
                    }
                    g_struct1.SetText("A mysterious traveler offers to share with you information from his recent "
                                      "visit to @CITYNAME.\n Sure, tell me more.\n Not interested.\n",
                                      g_cityNames[newsCity]);
                    WordWrap(56, 0);
                    FUN_004841b0(TAVERN_ANIM_TRAVELER_NEWS);
                    if (ShowTavernBox(g_windowWidth2 / 16, 8, s_tavernNoTimeout) == 0) {
                        StopDialogSounds();
                        g_cityStats[newsCity].flags = (eCityFlags)(g_cityStats[newsCity].flags | CF_DetailsKnown);
                        ShowMap(g_cityStats[newsCity].xPosLo, g_cityStats[newsCity].yPosLo, 6, 0, 0, 0, newsCity);
                        FUN_004841b0(TAVERN_ANIM_TRAVELER_NEWS_TOLD);
                        g_talkedToInTavern |= TP_MysteriousTraveler;
                        goto travelerDone;
                    }
                    StopDialogSounds();
                    g_talkedToInTavern |= TP_MysteriousTraveler;
                    travelerAnimation = TAVERN_ANIM_TRAVELER_DECLINED;
                    goto travelerAnimate;
                }
                travelerFamily: {
                    g_struct1.SetText("I have heard amazing news of your family which I will reveal to you for 1000 "
                                      "\x01.\n Tell me more.\n I'm not interested.\n");
                    WordWrap(56, 0);
                    FUN_004841b0(TAVERN_ANIM_TRAVELER_NEWS);
                    if (ShowTavernBox(g_windowWidth2 / 16, 8, s_tavernNoTimeout) != 0) {
                        StopDialogSounds();
                        g_talkedToInTavern |= TP_MysteriousTraveler;
                        travelerAnimation = TAVERN_ANIM_TRAVELER_DECLINED;
                        goto travelerAnimate;
                    }
                    StopDialogSounds();
                    int raymondoShip = CreateRaymondoQuest();
                    WordWrap(56, 0);
                    FUN_0042f7d0(g_player.nRelativesFound + PIC_RELATIVE, 4);
                    ShowTavernBox(g_windowWidth2 / 5, 8, s_tavernNoTimeout);
                    FUN_004841b0(TAVERN_ANIM_TRAVELER_FAMILY);
                    StopDialogSounds();
                    int quest = g_missions[g_ships[raymondoShip].missionIndex].villainQuestIndex;
                    if (quest > 0) {
                        UpdateVillainQuestInfo(quest);
                        ShowVillainQuestSummary(quest);
                    }
                    g_player.stock[0] -= s_tavernFamilyNewsPrice;
                    goto travelerDone;
                }
                }
            travelerAnimate:
                FUN_004841b0(travelerAnimation);
            travelerDone:
                g_unkSceneWaitMode = 1;
                g_strBuffer[0] = '\0';
                int timeout = s_tavernWaitTimeout;
                if (g_townSceneAnimation == TAVERN_ANIM_TRAVELER_NEWS_TOLD) {
                    timeout = s_tavernNewsWaitTimeout;
                    g_unkMessageBoxAnchor = s_tavernMessageBoxRaised;
                }
                ShowTavernBox(g_windowWidth2 / 6, g_windowHeight2 / 16, timeout);
                StopDialogSounds();
                g_unkSceneWaitMode = 0;
                animation = TAVERN_ANIM_AFTER_TRAVELER;
            }
        } else if (command == TC_Leave) {
            PlayMenuSound(3);
            strcpy(g_unkTownSceneText, "");
            g_unkTownSceneTextSet = 1;
            kRegionN = 0;
            FUN_004841b0(-1);
            FUN_004841b0(animation);
            g_struct1.SetText("'Good day, lads.'\n");
            ShowTavernBox(g_windowWidth2 / 3, g_windowHeight2 / 12, s_tavernLeaveTimeout);
            StopDialogSounds();
        leaveTavern:
            FUN_00483ca0();
            kRegionN = 0;
            FUN_004a82b0(0, 1);
            return;
        }
        FUN_004841b0(TAVERN_ANIM_IDLE);
    }
}
