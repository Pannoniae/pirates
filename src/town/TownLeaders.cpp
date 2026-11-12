#include "town/TownLeaders.h"

#include <stdlib.h>

#include "audio/AudioControl.h"
#include "core/TextFormat.h"
#include "game/CityQueries.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "quest/DeliveryMissions.h"
#include "quest/Missions.h"
#include "quest/TreasureMaps.h"
#include "quest/VillainQuests.h"
#include "scene/PirateCaptainEncounter.h"
#include "scene/PlunderScene.h"
#include "town/Tavern.h"
#include "town/TownGossip.h"
#include "town/TownScene.h"
#include "ui/MessageBox.h"
#include "ui/StatusScreen.h"

// The leader's animations in g_leaderSceneAnimation.
enum eLeaderAnimation {
    LEADER_ANIM_CHIEF = 51,
    LEADER_ANIM_ABBOT_AMNESTY = 60,
    LEADER_ANIM_ABBOT = 101,
    LEADER_ANIM_CHIEF_RAID = 111,
    LEADER_ANIM_MAYOR = 903,
};

// The music each leader's offer starts (FUN_004a2080's track).
static const int s_leaderMusicChief = 14;
static const int s_leaderMusicAbbot = 18;
static const int s_leaderMusicAmnesty = 19;
static const int s_leaderMusicPirateCaptain = 24;

static const int s_leaderUnreachableCityFlags = CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort;
static const int s_leaderAnyDistance = 9999;
// A colony this close (GetRoughDistanceBetweenCities) can be raided or sent a ship.
static const int s_leaderColonyReach = 154;
static const int s_leaderColonyChoices = NAT_Pirate;  // one per colonial nation

// The mayor's new governor goes to the poorest nearby city of the nation: the lowest (distance + 3) * (wealth + 30),
// below this, and poorer than the "booming" wealth.
static const int s_mayorGovernorScoreLimit = 15400;
static const int s_mayorGovernorMaxWealth = 150;
static const int s_mayorDeliveryNearby = 115;

static const float s_daughterBoxAnchor = -0.5f;
static const int s_daughterTopY = 8;
static const int s_daughterFarewellTimeout = 9999;
static const int s_daughterMaxRelatives = 4;
static const int s_daughterMaxLostCities = 4;
// She offers scoreLevel + 1 items, at most this many, drawn from the first eight special items.
static const int s_daughterMaxItemIndex = 9;
static const int s_daughterItemKinds = 8;
static const int s_daughterItemTries = 100;
static const int s_daughterItemMaxLevel = 2;  // an item the player has at this level is not offered
// A criminal's reward in thousands: the score level, + 2 where his nation has a price on the player's head, + 1 when
// he is far, within 1..5.
static const int s_criminalRewardUnit = 1000;
static const int s_criminalMinLevel = 1;
static const int s_criminalMaxLevel = 5;
static const int s_criminalFarDistance = 115;
static const int s_criminalLetterCount = 26;

static const int s_leaderNoTimeout = -1;

unsigned int DrawLeaderScene()
{
    return FUN_004874e0(g_leaderSceneAnimation);
}

static __forceinline int ShowLeaderBox(int x, int y)
{
    return UnkShowMsgOrAskPlayer(x, y, "", 0, s_leaderNoTimeout, (void*)DrawLeaderScene, 0, -1, 0, 0);
}

static __forceinline int ShowDaughterBox(int x, int y, int timeout)
{
    g_unkMessageBoxAnchor = s_daughterBoxAnchor;
    return UnkShowMsgOrAskPlayer(x, y, "", 0, timeout, (void*)FUN_00484bd0, 0, -1, 0, 0);
}

static __forceinline void StopLeaderMusic()
{
    if (g_bMusicPlaying) {
        FUN_00489130(&g_musicSound);
        g_bMusicPlaying = 0;
    }
}

static __forceinline void PlayLeaderMusic(int track)
{
    StopLeaderMusic();
    FUN_004a2080(track, -1, -1, -1);
    FUN_004a21c0();
}

// The nearest colony of each colonial nation within reach that has a port, each listed with the line for its nation
// (evenLine for Spain and France, oddLine for England and Holland). Returns how many went into cities.
static __forceinline int ListNearbyColonies(int cityIndex, int* cities, const char* evenLine, const char* oddLine)
{
    int count = 0;
    for (int nation = 0; nation < s_leaderColonyChoices; ++nation) {
        int city = GetClosestCity(g_cityStats[cityIndex].xPosLo, g_cityStats[cityIndex].yPosLo, 1 << nation,
                                  s_leaderAnyDistance, s_leaderUnreachableCityFlags);
        if (city != -1 && GetRoughDistanceBetweenCities(city, cityIndex) < s_leaderColonyReach &&
            (g_cityStats[city].flags & CF_HasPort)) {
            cities[count++] = city;
            if (nation & 1) {
                g_struct1.AppendText(oddLine, g_cityNames[city]);
            } else {
                g_struct1.AppendText(evenLine, g_cityNames[city]);
            }
        }
    }
    return count;
}

static __forceinline int ShowPirateCaptainBox()
{
    return UnkShowMsgOrAskPlayer(g_windowWidth2 / 16, g_windowHeight2 / 12, "", 0, s_leaderNoTimeout,
                                 (void*)DrawPirateCaptainScene, 0, -1, 0, 0);
}

// The captain says the text: he starts speaking once his current animation has run, with his music.
static __forceinline int PirateCaptainSays()
{
    WordWrap(48, 0);
    g_pirateCaptainNextAnimation = PIRATE_CAPTAIN_ANIM_SPEAK;
    g_pirateCaptainAnimationMs =
        1 - (int)(g_spPirateCaptain->GetAnimationDuration(g_pirateCaptainAnimation) * -1000.0f);
    PlayLeaderMusic(s_leaderMusicPirateCaptain);
    return ShowPirateCaptainBox();
}

void SpeakToPirateCaptain(int cityIndex)
{
    g_bMusicPlaying = 0;
    g_bMusic2Playing = 0;
    int captain = -1;
    for (int pirate = 1; pirate < TOP_PIRATE_COUNT; ++pirate) {
        if (g_topPirates[pirate].goldPlundered != 0 && g_topPirates[pirate].baseCity == cityIndex) {
            captain = pirate;
        }
    }
    BeginPirateCaptainScene(cityIndex, captain - 1);
    if (captain == -1) {
        if (g_cityStats[cityIndex].flags & CF_VisitedRecently) {
            g_struct1.SetText("'Since you were last here the men have set out to sea seeking plunder. They should "
                              "return in a few months.'\n");
            PirateCaptainSays();
        } else {
            g_struct1.SetText("My men have gambled away their last golden doubloons. It is time to take to the seas to "
                              "plunder and pillage! ");
            g_struct1.AppendText("Which city is most weakly defended?\n");
            int cities[s_leaderColonyChoices];
            int count = ListNearbyColonies(cityIndex, cities, " @CITYNAME has very few soldiers.\n",
                                           " @CITYNAME needs plundering.\n");
            if (count != 0) {
                g_struct1.AppendText(" The time is not right, captain.\n");
                int choice = PirateCaptainSays();
                if (choice != -1 && choice < count) {
                    int mission = SpawnDeliveryMission(cityIndex, cities[choice], ST_Sloop,
                                                       (eNation)g_cityStats[cityIndex].nation, MT_PiratesAttackTown);
                    g_cities[cityIndex].escortOrAttackMission = mission;
                    g_struct1.SetText("Very well, plunder awaits!\n");
                    ShowPirateCaptainBox();
                    FUN_00444e10("", g_missions[mission].ship, 0);
                    g_cityStats[cityIndex].flags = (eCityFlags)(g_cityStats[cityIndex].flags | CF_VisitedRecently);
                }
            }
        }
        EndPirateCaptainScene();
        StopLeaderMusic();
        return;
    }
    if (g_topPirates[captain].ordinal > g_topPirates[0].ordinal) {
        g_struct1.SetText("I understand you are now the @ORDINAL ranked pirate in the Caribbean. Well, I am not "
                          "impressed.",
                          g_topPirates[0].ordinal);
    } else {
        g_struct1.SetText("I am @TOP10, the @ORDINAL ranked pirate in the Caribbean, and you are not!",
                          g_topPirateNames[captain], g_topPirates[captain].ordinal);
    }
    if (g_topPirates[captain].flags & TPF_PlayerGotTreasure) {
        g_struct1.SetText("You'll soon regret stealing my buried treasure.");
    }
    g_struct1.AppendText(" Now go away you little pile of dog poop or I'll give you the Black Spot.\n");
    PirateCaptainSays();
    StopLeaderMusic();
    EndPirateCaptainScene();
}

void SpeakToMayor(int cityIndex)
{
    FUN_00486990(cityIndex, 0);
    FUN_004890c0(&g_unkDialogSound4);
    if (g_cities[cityIndex].escortOrAttackMission == 0 && !(g_cityStats[cityIndex].flags & CF_VisitedRecently)) {
        g_cityStats[cityIndex].flags = (eCityFlags)(g_cityStats[cityIndex].flags | CF_VisitedRecently);
        DescribeNearbyDeliveryMission(cityIndex, s_mayorDeliveryNearby, MT_DeliverNewGovernor);
        char nation = g_cityStats[cityIndex].nation;
        int governorCity = -1;
        int bestScore = s_mayorGovernorScoreLimit;
        for (int city = 0; city < MAJOR_CITY_COUNT; ++city) {
            if (g_cityStats[city].nation == nation && !(g_cityStats[city].flags & (CF_Invisible | CF_UnkIgnored))) {
                int score = (GetRoughDistanceBetweenCities(city, cityIndex) + 3) * (g_cityStats[city].wealthLevel + 30);
                if (score < bestScore) {
                    bestScore = score;
                    governorCity = city;
                }
            }
        }
        if (governorCity != -1 && g_cityStats[governorCity].wealthLevel < s_mayorGovernorMaxWealth) {
            g_struct1.SetText("'I have been appointed as the new governor of @CITYNAME. ", g_cityNames[governorCity]);
            g_struct1.AppendText("I have big plans for economic growth. ");
            g_struct1.AppendText("@PCNAME, I assume you will protect my ship from harm as I travel to assume my new "
                                 "duties.'\n",
                                 g_playerName);
            WordWrap(48, 0);
            g_leaderSceneAnimation = LEADER_ANIM_MAYOR;
            ShowLeaderBox(g_windowWidth2 / 12, g_windowHeight2 / 24);
            int enemy;
            do {
                enemy = rand() % (NAT_Pirate + 1);
            } while (g_warPeace[enemy * 8 + g_cityStats[cityIndex].nation] != WP_War);
            int mission = SpawnDeliveryMission(cityIndex, governorCity, ST_Sloop, (eNation)enemy,
                                               MT_DeliverNewGovernor);
            g_cities[cityIndex].escortOrAttackMission = mission;
            int ship = g_missions[mission].ship;
            g_ships[ship].flags = (eShipFlags)(g_ships[ship].flags | SF_UnkFollowPlayer);
            FUN_00444e10("", ship, 0);
            FUN_00489130(&g_unkDialogSound4);
            FUN_00487850();
            return;
        }
        g_struct1.SetText("Our farmers have developed a disease-resistant variety of sugar cane, which we gladly share "
                          "with our fellow colonists.\n");
        int cities[s_leaderColonyChoices];
        int count = ListNearbyColonies(cityIndex, cities, " @CITYNAME could use these plants.\n",
                                       " @CITYNAME could benefit from your discovery.\n");
        if (count != 0) {
            g_struct1.AppendText(" I care little for agriculture.\n");
            WordWrap(48, 0);
            g_leaderSceneAnimation = LEADER_ANIM_MAYOR;
            int choice = ShowLeaderBox(g_windowWidth2 / 12, g_windowHeight2 / 24);
            if (choice != -1 && choice < count) {
                int city = cities[choice];
                g_cities[cityIndex].escortOrAttackMission =
                    SpawnDeliveryMission(cityIndex, city, ST_Pinnace, FUN_0044ea50(g_cityStats[city].nation),
                                         MT_DeliverSeedlings);
                g_struct1.SetText("We will send them at once, @PCNAME.\n", g_playerName);
                ShowLeaderBox(g_windowWidth2 / 12, g_windowHeight2 / 24);
            }
        }
        FUN_00489130(&g_unkDialogSound4);
        FUN_00487850();
        return;
    }
    g_struct1.SetText("'So you have returned? Things here are much the same as last time you visited.'");
    WordWrap(32, 0);
    g_leaderSceneAnimation = LEADER_ANIM_MAYOR;
    ShowLeaderBox(g_windowWidth2 / 12, g_windowHeight2 / 12);
    FUN_00489130(&g_unkDialogSound4);
    FUN_00487850();
}

void SpeakToAbbot(int cityIndex)
{
    FUN_00486990(cityIndex, 0);
    g_bMusicPlaying = 0;
    g_bMusic2Playing = 0;
    if (g_cityStats[cityIndex].flags & CF_VisitedRecently) {
        g_struct1.SetText("'Back so soon? Not much has happened since your last visit.'");
        WordWrap(32, 0);
        g_leaderSceneAnimation = LEADER_ANIM_ABBOT;
        PlayLeaderMusic(s_leaderMusicAbbot);
        ShowLeaderBox(g_windowWidth2 / 12, g_windowHeight2 / 12);
    } else {
        g_cityStats[cityIndex].flags = (eCityFlags)(g_cityStats[cityIndex].flags | CF_VisitedRecently);
        if (GetClosestCityMission(-1, BMT_VillainRoaming, MT_DefeatRaymondo) <= 0 &&
            g_player.nRelativesFound < s_daughterMaxRelatives &&
            (g_mapQuests[MQ_LostRelative].xPosLo == 0 ||
             (g_mapQuests[MQ_LostRelative].flags & MAP_QUEST_MISSING_PIECES))) {
            int ship = CreateRaymondoQuest();
            WordWrap(48, 0);
            FUN_0042f7d0(g_player.nRelativesFound + PIC_RELATIVE, 4);
            g_leaderSceneAnimation = LEADER_ANIM_ABBOT;
            PlayLeaderMusic(s_leaderMusicAbbot);
            ShowLeaderBox(g_windowWidth2 / 5, g_windowHeight2 / 16);
            int quest = g_missions[g_ships[ship].missionIndex].villainQuestIndex;
            if (quest > 0) {
                UpdateVillainQuestInfo(quest);
                ShowVillainQuestSummary(quest);
            } else {
                FUN_00444e10("", ship, 1);
            }
            kRegionN = 0;
        } else if (g_cities[cityIndex].escortOrAttackMission == 0) {
            int city = GetClosestCity(g_cityStats[cityIndex].xPosLo, g_cityStats[cityIndex].yPosLo, -1,
                                      s_leaderAnyDistance, s_leaderUnreachableCityFlags);
            if (g_player.favorWithNations[g_cityStats[city].nation] >= -1) {
                g_struct1.SetText("A ship carrying refugees from Europe has arrived at our mission. ");
                g_struct1.AppendText("These hard-working immigrants seek a home in the New World, can you help "
                                     "them?\n");
                int cities[s_leaderColonyChoices];
                int count = ListNearbyColonies(cityIndex, cities, " I will deliver them to @CITYNAME.\n",
                                               " I will escort them to @CITYNAME.\n");
                if (count != 0) {
                    g_struct1.AppendText(" Their problems do not concern me.\n");
                    WordWrap(32, 0);
                    g_leaderSceneAnimation = LEADER_ANIM_ABBOT;
                    PlayLeaderMusic(s_leaderMusicAbbot);
                    int choice = ShowLeaderBox(g_windowWidth2 / 16, g_windowHeight2 / 12);
                    if (choice != -1 && choice < count) {
                        int target = cities[choice];
                        int mission = SpawnDeliveryMission(cityIndex, target, ST_Merchantman,
                                                           FUN_0044ea50(g_cityStats[target].nation),
                                                           MT_DeliverImmigrants);
                        g_cities[cityIndex].escortOrAttackMission = mission;
                        int ship = g_missions[mission].ship;
                        g_ships[ship].nation = g_cityStats[target].nation;
                        g_ships[ship].flags = (eShipFlags)(g_ships[ship].flags | SF_UnkFollowPlayer);
                        g_struct1.SetText("Godspeed, good captain @PCNAME.\n", g_playerName);
                        ShowLeaderBox(g_windowWidth2 / 16, g_windowHeight2 / 8);
                    }
                }
                StopLeaderMusic();
                FUN_00487850();
                return;
            }
            g_struct1.SetText("'I see that the @NATIONALITY have put a price on your head, yet I sense that you are a "
                              "basically good person. ",
                              g_cityStats[city].nation);
            g_struct1.AppendText("If you wish I will send Brother Paolo to my friend, the Governor of @CITYNAME, and he "
                                 "will grant you amnesty upon my recommendation.'\n",
                                 g_cityNames[city]);
            WordWrap(44, 0);
            g_struct1.AppendText(" I will escort Brother Paolo personally.\n No, I despise the @NATIONALITY.\n",
                                 g_cityStats[city].nation);
            g_leaderSceneAnimation = LEADER_ANIM_ABBOT_AMNESTY;
            PlayLeaderMusic(s_leaderMusicAmnesty);
            if (ShowLeaderBox(g_windowWidth2 / 16, g_windowHeight2 / 8) == 0) {
                int mission = SpawnDeliveryMission(cityIndex, city, ST_Pinnace, NAT_Pirate, MT_DeliverAmnestyProposal);
                g_cities[cityIndex].escortOrAttackMission = mission;
                int ship = g_missions[mission].ship;
                g_ships[ship].flags = (eShipFlags)(g_ships[ship].flags | SF_UnkFollowPlayer);
                FUN_00444e10("", ship, 0);
                g_struct1.SetText("Godspeed, good captain @PCNAME.\n", g_playerName);
                ShowLeaderBox(g_windowWidth2 / 16, g_windowHeight2 / 8);
            } else {
                g_struct1.SetText("As you wish captain @PCNAME.\n", g_playerName);
                ShowLeaderBox(g_windowWidth2 / 16, g_windowHeight2 / 12);
            }
        }
    }
    FUN_00487850();
    StopLeaderMusic();
}

void SpeakToIndianChief(int cityIndex)
{
    FUN_00486990(cityIndex, 0);
    g_leaderSceneAnimation = LEADER_ANIM_CHIEF;
    g_bMusicPlaying = 0;
    g_bMusic2Playing = 0;
    if (g_cities[cityIndex].escortOrAttackMission == 0 && !(g_cityStats[cityIndex].flags & CF_VisitedRecently)) {
        g_cityStats[cityIndex].flags = (eCityFlags)(g_cityStats[cityIndex].flags | CF_VisitedRecently);
        g_struct1.SetText("Our warriors grow tired of the presence of the European colonists. Our war canoe is "
                          "prepared.");
        g_struct1.AppendText("Which city is weak and ripe for destruction?\n");
        int cities[s_leaderColonyChoices];
        int count = ListNearbyColonies(cityIndex, cities, " @CITYNAME is corrupt and weak.\n",
                                       " @CITYNAME is weak and corrupt.\n");
        if (count != 0) {
            g_struct1.AppendText(" The time is not yet right, chief.\n");
            WordWrap(48, 0);
            PlayLeaderMusic(s_leaderMusicChief);
            g_leaderSceneAnimation = LEADER_ANIM_CHIEF_RAID;
            int choice = ShowLeaderBox(g_windowWidth2 / 16, g_windowHeight2 / 16);
            if (choice != -1 && choice < count) {
                g_cities[cityIndex].escortOrAttackMission =
                    SpawnDeliveryMission(cityIndex, cities[choice], ST_WarCanoe, NAT_Pirate, MT_IndiansAttackTown);
                g_struct1.SetText("We will crush the weaklings, @PCNAME.\n", g_playerName);
                ShowLeaderBox(g_windowWidth2 / 16, g_windowHeight2 / 16);
            }
        }
    } else {
        g_struct1.SetText("'Your face looks very familiar. Our war canoe is presently under repair.'");
        WordWrap(32, 0);
        StopLeaderMusic();
        ShowLeaderBox(g_windowWidth2 / 12, g_windowHeight2 / 12);
    }
    FUN_00487850();
    StopLeaderMusic();
}

static __forceinline int ClampDaughterItemIndex(int scoreLevel)
{
    if (scoreLevel < 0) {
        return 0;
    }
    if (scoreLevel > s_daughterMaxItemIndex) {
        return s_daughterMaxItemIndex;
    }
    return scoreLevel;
}

int ReceiveGiftFromDaughter(int cityIndex, int scoreLevel)
{
    FUN_004841b0(DAUGHTER_ANIM);
    // A plain or attractive daughter with a high score gives as the next more beautiful one would with less.
    int beauty = g_cities[cityIndex].daughterBeauty;
    if (scoreLevel > 3 && beauty < 2) {
        beauty++;
        scoreLevel -= 2;
    }
    int items[s_daughterMaxItemIndex + 1];
    switch (beauty % 3) {
        case 2:
            if (scoreLevel < 4 && g_player.nRelativesFound < s_daughterMaxRelatives) {
                int ship = CreateRaymondoQuest();
                WordWrap(56, 0);
                g_unkMessageBoxAnchor = s_daughterBoxAnchor;
                FUN_0042f7d0(g_player.nRelativesFound + PIC_RELATIVE, 4);
                UnkShowMsgOrAskPlayer(g_windowWidth2 / 5, s_daughterTopY, "", 0, s_leaderNoTimeout,
                                      (void*)FUN_00484bd0, 0, -1, 0, 0);
                StopTownDialogSounds();
                g_strBuffer[0] = '\0';
                if (ship != -1 && scoreLevel > 2) {
                    GetVillainQuestInfo(g_missions[g_ships[ship].missionIndex].villainQuestIndex, -1);
                }
                return 1;
            }
            if (GetClosestCityMission(-1, BMT_VillainRoaming, MT_DefeatMontalban) == -1 &&
                !(g_gameFlags & GF_DefeatedMontalban)) {
                if (GiveMontalbanMission(0) > 0) {
                    FUN_0042f7d0(PIC_MONTALBAN, 4);
                    return 1;
                }
            } else if (g_player.nLostCitiesFound < s_daughterMaxLostCities &&
                       ((g_mapQuests[MQ_LostCity].flags & MAP_QUEST_MISSING_PIECES) ||
                        g_mapQuests[MQ_LostCity].xPosLo == 0)) {
                g_struct1.SetText("'I almost forgot, a recent visitor told wondrous tales of the fabled Lost City of "
                                  "the @LOSTCITY. ",
                                  g_player.nLostCitiesFound);
                g_struct1.AppendText("I was able to make some quick notes - I will trust these to you for "
                                     "safekeeping.'\n");
                WordWrap(48, 0);
                ShowDaughterBox(g_windowWidth2 / 8, s_daughterTopY, s_leaderNoTimeout);
                StopTownDialogSounds();
                if (g_mapQuests[MQ_LostCity].xPosLo != 0) {
                    GiveMapPiece(MQ_LostCity, g_cityStats[cityIndex].xPosLo, g_cityStats[cityIndex].yPosLo, -1, 0);
                }
                GiveMapPiece(MQ_LostCity, g_cityStats[cityIndex].xPosLo, g_cityStats[cityIndex].yPosLo, 1, 0);
                g_strBuffer[0] = '\0';
                return 1;
            }
            // fall through
        case 1: {
            // scoreLevel + 1 different items she can still give; when there are not enough, the news of a criminal.
            unsigned int offered = 0;
            for (int i = 0; i <= ClampDaughterItemIndex(scoreLevel); ++i) {
                int item;
                int tries = 0;
                do {
                    item = rand() % s_daughterItemKinds;
                    if (g_player.specialItems[item] < s_daughterItemMaxLevel && !(offered & (1 << item))) {
                        break;
                    }
                } while (++tries < s_daughterItemTries);
                items[i] = item;
                offered |= 1 << item;
                if (tries >= s_daughterItemTries) {
                    goto criminal;
                }
            }
            char nation = g_cityStats[cityIndex].nation;
            int item;
            for (;;) {
                g_struct1.SetText("My, @RANK @PCNAME you are such a charming rogue. Perhaps you could use one of "
                                  "these items...\n ",
                                  (unsigned char)g_player.promotions[nation], g_playerName);
                for (int i = 0; i <= ClampDaughterItemIndex(scoreLevel); ++i) {
                    if (g_player.specialItems[items[i]] == 0) {
                        g_struct1.AppendText("@PROP1.\n ", items[i]);
                    } else {
                        g_struct1.AppendText("@PROP2.\n ", items[i]);
                    }
                }
                WordWrap(52, 0);
                FUN_004841b0(DAUGHTER_ANIM_ITEMS);
                int choice = ShowDaughterBox(g_windowWidth2 / 8, g_windowHeight2 / 16, s_leaderNoTimeout);
                g_strBuffer[0] = '\0';
                StopTownDialogSounds();
                if (choice == -1) {
                    return 1;
                }
                item = items[choice];
                if (g_player.specialItems[item] == 0) {
                    g_struct1.SetText("The @PROP1, apparently @PROP3.", item, item);
                } else {
                    g_struct1.SetText("The @PROP2, apparently @PROP3.", item, item);
                }
                g_struct1.AppendText("\n I'll take it.\n What else have you got?\n");
                FUN_0042f7d0(item + g_player.specialItems[item] * SPECIAL_ITEM_COUNT + PIC_ITEM, 4);
                WordWrap(48, 0);
                FUN_004841b0(DAUGHTER_ANIM_ITEM);
                if (ShowDaughterBox(g_windowWidth2 / 6, s_daughterTopY, s_leaderNoTimeout) != 1) {
                    break;
                }
                StopTownDialogSounds();
            }
            StopTownDialogSounds();
            char level = g_player.specialItems[item];
            AddLogEvent(LE_PlayerGotItem, item, level, 0);
            g_topPirates[0].uniqueItems++;
            g_player.specialItems[item] = level + 1;
            g_struct1.SetText("Please come back soon, I look forward to hearing more of your daring adventures.\n");
            FUN_004841b0(DAUGHTER_ANIM_FAREWELL);
            WordWrap(48, 0);
            g_unkMessageBoxAnchor = s_daughterBoxAnchor;
            g_unkSceneWaitMode = 1;
            UnkShowMsgOrAskPlayer(g_windowWidth2 / 4, s_daughterTopY, "", 0, s_daughterFarewellTimeout,
                                  (void*)FUN_00484bd0, 0, -1, 0, 0);
            StopTownDialogSounds();
            g_unkSceneWaitMode = 0;
            g_strBuffer[0] = '\0';
            return 1;
        }
        criminal:
        case 0: {
            char nation = g_cityStats[cityIndex].nation;
            int mission = g_cities[cityIndex].criminalMission;
            int reward;
            if (mission > 0) {
                reward = g_missions[mission].unkReward;
                g_struct1.SetText("My, @RANK @PCNAME you are such a charming rogue. ",
                                  (unsigned char)g_player.promotions[nation], g_playerName);
                g_struct1.AppendText("I believe I mentioned this to you earlier...\n");
            } else {
                int city;
                do {
                    city = rand() % MAJOR_CITY_COUNT;
                } while (city == cityIndex || (g_cityStats[city].flags & s_leaderUnreachableCityFlags) ||
                         GetRoughDistanceBetweenCities(city, cityIndex) > s_leaderColonyReach);
                if (g_player.favorWithNations[g_cityStats[city].nation] < -1) {
                    scoreLevel += 2;
                }
                if (GetRoughDistanceBetweenCities(city, cityIndex) > s_criminalFarDistance) {
                    scoreLevel++;
                }
                if (scoreLevel < s_criminalMinLevel) {
                    scoreLevel = s_criminalMinLevel;
                } else if (scoreLevel > s_criminalMaxLevel) {
                    scoreLevel = s_criminalMaxLevel;
                }
                reward = scoreLevel * s_criminalRewardUnit;
                mission = AddMission(-1, BMT_HuntPerson, city, MT_ApprehendCriminal);
                g_cities[cityIndex].criminalMission = mission;
                g_missions[mission].unkReward = reward;
                g_missions[mission].unkCity = cityIndex;
                eVillain villain;
                switch (reward / s_criminalRewardUnit) {
                    case 1:
                        villain = V_Chatterly;
                        break;
                    case 2:
                        villain = V_Farthingsworth;
                        break;
                    case 3:
                        villain = V_Connery;
                        break;
                    case 4:
                        villain = V_Shawshank;
                        break;
                    default:
                        villain = V_Faulkes;
                        break;
                }
                int quest = AddVillainQuest(VQ_ApprehendCriminal, -1, mission, villain);
                short hideout = (short)g_missions[mission].city;
                g_villainQuests[quest].startingCity = hideout;
                g_villainQuests[quest].destinationCity = hideout;
                g_villainQuests[quest].lastSeenTime = g_elapsedGameTicks;
                g_missions[mission].villainQuestIndex = quest;
                g_villainQuests[quest].flags = VQF_LastLocationKnown;
                g_struct1.SetText("My, @RANK @PCNAME you are such a charming rogue. ",
                                  (unsigned char)g_player.promotions[nation], g_playerName);
                g_struct1.AppendText("I have information that may interest you...\n");
            }
            WordWrap(52, 0);
            ShowDaughterBox(g_windowWidth2 / 8, g_windowHeight2 / 16, s_leaderNoTimeout);
            StopTownDialogSounds();
            char letter = (char)(mission % s_criminalLetterCount + 'A');
            switch (reward / s_criminalRewardUnit) {
                case 1:
                    g_struct1.SetText("A 1000 gold reward is offered for a certain Mr. @CHAR. Chatterley who is wanted "
                                      "by the crown for indecency. ",
                                      letter);
                    reward = 1000;
                    break;
                case 2:
                    g_struct1.SetText("A 2000 gold reward is offered for a certain Mr. @CHAR. Farthingsworth who is "
                                      "wanted by the crown for embezzlement. ",
                                      letter);
                    reward = 2000;
                    break;
                case 3:
                    g_struct1.SetText("A 3000 gold reward is offered for a certain Mr. @CHAR. Connery who is wanted by "
                                      "the crown for espionage. ",
                                      letter);
                    reward = 3000;
                    break;
                case 4:
                    g_struct1.SetText("A 4000 gold reward is offered for a certain Mr. @CHAR. Shawshank who is wanted "
                                      "by the crown for blackmail. ",
                                      letter);
                    reward = 4000;
                    break;
                default:
                    g_struct1.SetText("A 5000 gold reward is offered for a certain Mr. @CHAR. Faulkes who is wanted by "
                                      "the crown for treason. ",
                                      letter);
                    reward = 5000;
                    break;
            }
            g_struct1.AppendText("I have reason to believe he is hiding in the city of @CITYNAME, the tavernkeeper "
                                 "there will assist you.\n",
                                 g_cityNames[g_missions[mission].city]);
            g_struct1.AppendText(" Excellent, I'll note that in my log.\n");
            g_missions[mission].unkReward = reward;
            FUN_004841b0(DAUGHTER_ANIM);
            AddLogEvent(LE_BountyOfferedForCharacter, MT_ApprehendCriminal, g_missions[mission].city, 0);
            FUN_0042f7d0(g_villainQuests[g_missions[mission].villainQuestIndex].villain + PIC_VILLAIN, 4);
            return 1;
        }
    }
    return 1;
}
