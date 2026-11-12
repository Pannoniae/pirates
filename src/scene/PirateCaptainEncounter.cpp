#include "scene/PirateCaptainEncounter.h"

#include <stdlib.h>
#include <string.h>

#include "audio/AudioControl.h"
#include "battle/BattleSetup.h"
#include "core/TextFormat.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "menu/PauseMenu.h"
#include "render/HudDraw.h"
#include "render/SceneLighting.h"
#include "render/ShipModelParts.h"
#include "render/ShipModelSetup.h"
#include "render/Sky.h"
#include "scene/TownScenery.h"
#include "town/TownScene.h"

// The top-ten list's columns after the name: gold plundered, ships captured, towns ransacked, promotions, treasures
// found, unique items.
static const int TOP_TEN_COLUMN_COUNT = 6;

// The low bits of a screen id; the captain's scene keeps the rest and sets its own.
static const int SCREEN_ID_LOW_MASK = 0xf;
static const int SCREEN_ID_PIRATE_CAPTAIN = 0x80000020;
static const int SCREEN_ID_UNK_1000 = 0x1000;

static const int HUD_TEXT_LEFT = 1;
static const int HUD_TEXT_RIGHT = 2;
static const int HUD_TEXT_CENTRED = 4;
static const unsigned int HUD_WHITE = 0xffffffff;
static const unsigned int HUD_PALE_YELLOW = 0xffffcc00;
static const int HUD_QUAD_UNK_200 = 0x200;

// The backdrop's picture is drawn from a 1024 x 768 screen to the window.
static const int BACKDROP_WIDTH = 1024;
static const int BACKDROP_HEIGHT = 768;

// The player's animation while he sits with the captain.
static const int PLAYER_ANIM_SEATED = 1001;
// The music played with the captain's animations 2 and 3.
static const int MUSIC_PIRATE_CAPTAIN_ANIM2 = 0x16;
static const int MUSIC_PIRATE_CAPTAIN_ANIM3 = 0x17;
// While idle the captain starts another animation with a chance of 2 in this many, each frame.
static const int PIRATE_CAPTAIN_ANIM_ODDS = 1000;
static const int PIRATE_CAPTAIN_ANIM_THRESHOLD = 998;

// GetPauseMenuInput's keys that close the list: a click on a tab, Escape, Space.
static const int TOP_TEN_KEY_TAB = 1;
static const int TOP_TEN_KEY_ESCAPE = 27;
static const int TOP_TEN_KEY_SPACE = ' ';

int g_pirateCaptainNextAnimation = -1;
// By the top pirate's index - 1; the last is the first mate's.
static const char* s_pirateCaptainModels[PIRATE_CAPTAIN_FIRST_MATE + 1] = {
    "pirate_haven_henry_morgan.kfm",
    "pirate_haven_blackbeard.kfm",
    "pirate_haven_william_kidd.kfm",
    "pirate_haven_jean_lafitte.kfm",
    "pirate_haven_stede_bonnet.kfm",
    "pirate_haven_lolonnais.kfm",
    "pirate_haven_roc_brasiliano.kfm",
    "pirate_haven_bart_roberts.kfm",
    "pirate_haven_jack_rackham.kfm",
    "pirate_haven_first_mate.kfm",
};
static int s_pirateCaptainSceneMs;  // the room's, the candles' and the player's animation time
int g_pirateCaptainAnimationMs;
int g_pirateCaptainAnimation;
SceneModelPtr g_spPirateCaptain;
static SceneModelPtr s_spPirateCaptainPlayer;
static SceneModelPtr s_spPirateCaptainRoom;
static NiTexturePtr s_spPirateCaptainBackdrop;
static SceneModelPtr s_spPirateCaptainCandle;

void BeginPirateCaptainScene(int cityIndex, int captain)
{
    WaitCursor waitCursor;
    s_pirateCaptainSceneMs = 0;
    g_pirateCaptainAnimationMs = 0;
    g_pirateCaptainNextAnimation = -1;
    g_pirateCaptainAnimation = PIRATE_CAPTAIN_ANIM_IDLE;
    s_spPirateCaptainRoom = new SceneModel("pirate_capt_enc.nif", 0, g_pUnkSceneNode2, 0, 0, 0, 0, HUD_WHITE, 0, 0, 0,
                                           0);
    int width = 0;
    int height = 0;
    s_spPirateCaptainBackdrop = FUN_004cddf0("pce_back.dds", 0, 0, &width, &height);
    s_spPirateCaptainCandle = new SceneModel("fx_candle_flame.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, HUD_WHITE, 0, 0,
                                             0, 0);
    s_spPirateCaptainCandle->m_duration = -1.0f;
    FUN_004c1080(s_spPirateCaptainRoom, "fx_candle", s_spPirateCaptainCandle, 100, -1);
    FUN_004c12a0(s_spPirateCaptainRoom, "fx_candle", s_spPirateCaptainCandle, 3);
    if (captain < 0) {
        captain = PIRATE_CAPTAIN_FIRST_MATE;
    }
    g_spPirateCaptain = new SceneModel(s_pirateCaptainModels[captain], 0, g_pUnkSceneNode2, 0, 0, 0, 0, HUD_WHITE, 0, 0,
                                       0, 0);
    s_spPirateCaptainPlayer = FUN_004af680(g_pUnkSceneNode2, "pc_govm.kfm", 0, 0, 0, 0, HUD_WHITE, 0, 0, 0, 0, 0);

    // Dressed for the nation that holds the haven, in his rank with it; for a pirate or native haven as he started.
    eNation nation;
    eRank rank;
    if (cityIndex == -1 || g_cityStats[cityIndex].nation >= NAT_Pirate) {
        nation = (eNation)g_player.startingNation;
        rank = R_None;
    } else {
        nation = (eNation)g_cityStats[cityIndex].nation;
        int promotion = (unsigned char)g_player.promotions[nation];
        if (promotion < R_None) {
            rank = R_None;
        } else if (promotion > R_Duke) {
            rank = R_Duke;
        } else {
            rank = (eRank)promotion;
        }
    }
    DressPlayerModel(s_spPirateCaptainPlayer, rank, nation, g_player.aging);

    NiPoint3 shadowPoint;
    FUN_004c1000(s_spPirateCaptainRoom, "shadow_01", &shadowPoint);
    s_spPirateCaptainRoom->m_shadowPoint = shadowPoint;
    s_spPirateCaptainPlayer->m_shadowPoint = shadowPoint;
    g_spPirateCaptain->m_shadowPoint = shadowPoint;
    if (s_spPirateCaptainRoom == NULL) {
        PopCamera();
    } else {
        FUN_004ae5b0(s_spPirateCaptainRoom, "cam_myster");
    }
    SetCameraNearFar(g_pCamera, 1.0f, 1000000.0f);
    s_spPirateCaptainRoom->SetLitNode(g_pUnkSceneNode2);
    PushWorldLightsOff();
    PushScreenId((g_screenId & ~SCREEN_ID_LOW_MASK) | SCREEN_ID_PIRATE_CAPTAIN);
    g_bUnkSceneLightsAttached = 1;
}

void DrawPirateCaptainScene()
{
    int elapsedMs = (int)(g_elapsedScaledInputLogTimeSecs * 1000.0f);
    g_pirateCaptainAnimationMs += elapsedMs;
    s_pirateCaptainSceneMs += elapsedMs;
    kHudQuad(s_spPirateCaptainBackdrop, 0, 0, BACKDROP_WIDTH, BACKDROP_HEIGHT, 0, 0, g_windowWidth2, g_windowHeight2,
             HUD_WHITE, HUD_QUAD_UNK_200);
    g_screenId |= SCREEN_ID_UNK_1000;
    s_spPirateCaptainRoom->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, -1, s_pirateCaptainSceneMs);

    if (g_pirateCaptainAnimationMs >= (int)(g_spPirateCaptain->GetAnimationDuration(g_pirateCaptainAnimation) * 1000.0f)) {
        if (g_pirateCaptainNextAnimation != -1) {
            g_pirateCaptainAnimationMs = 0;
            g_pirateCaptainAnimation = g_pirateCaptainNextAnimation;
            g_pirateCaptainNextAnimation = -1;
        } else if (g_pirateCaptainAnimation != PIRATE_CAPTAIN_ANIM_IDLE) {
            g_pirateCaptainAnimation = PIRATE_CAPTAIN_ANIM_IDLE;
            g_pirateCaptainAnimationMs = 0;
        } else if (rand() % PIRATE_CAPTAIN_ANIM_ODDS >= PIRATE_CAPTAIN_ANIM_THRESHOLD) {
            g_pirateCaptainAnimationMs = 0;
            if (g_spPirateCaptain->GetAnimation(PIRATE_CAPTAIN_ANIM_UNK2) == NULL) {
                g_pirateCaptainAnimation = PIRATE_CAPTAIN_ANIM_UNK3;
            } else {
                g_pirateCaptainAnimation = rand() % 2 + PIRATE_CAPTAIN_ANIM_UNK2;
            }
            int music = g_pirateCaptainAnimation == PIRATE_CAPTAIN_ANIM_UNK2 ? MUSIC_PIRATE_CAPTAIN_ANIM2
                                                                              : MUSIC_PIRATE_CAPTAIN_ANIM3;
            if (g_bMusicPlaying) {
                FUN_00489130(&g_musicSound);
                g_bMusicPlaying = 0;
            }
            FUN_004a2080(music, -1, -1, -1);
            FUN_004a21c0();
        }
    }
    g_spPirateCaptain->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, g_pirateCaptainAnimation,
                            g_pirateCaptainAnimationMs);
    s_spPirateCaptainPlayer->Draw(20, -20, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, PLAYER_ANIM_SEATED,
                                  s_pirateCaptainSceneMs);
}

void EndPirateCaptainScene()
{
    PopScreenId();
    PopWorldLights();
    g_bUnkSceneLightsAttached = 1;
    FUN_004c1150(s_spPirateCaptainRoom, "fx_candle", s_spPirateCaptainCandle);
    s_spPirateCaptainRoom->ClearLitNode(g_pUnkSceneNode2);
    PopCamera();
    g_spPirateCaptain = NULL;
    s_spPirateCaptainPlayer = NULL;
    s_spPirateCaptainRoom = NULL;
    s_spPirateCaptainBackdrop = NULL;
    s_spPirateCaptainCandle = NULL;
}

void SortTopPirates()
{
    // Pirate indices, the most gold first: an insertion sort.
    int order[TOP_PIRATE_COUNT];
    for (int i = 0; i < TOP_PIRATE_COUNT; i++) {
        order[i] = -1;
    }
    order[0] = 0;
    for (int pirate = 1; pirate < TOP_PIRATE_COUNT; pirate++) {
        int at;
        for (at = 0; at < pirate; at++) {
            if (g_topPirates[pirate].goldPlundered > g_topPirates[order[at]].goldPlundered) {
                memmove(&order[at + 1], &order[at], (TOP_PIRATE_COUNT - 1 - at) * sizeof(order[0]));
                order[at] = pirate;
                goto inserted;
            }
        }
        order[pirate] = pirate;
    inserted:;
    }
    for (int rank = 0; rank < TOP_PIRATE_COUNT; rank++) {
        g_topPirates[order[rank]].ordinal = (short)(rank + 1);
    }
}

// The left edge of a column of the top-ten list and the top of a row, in screen units.
static int TopTenColumnX(int column)
{
    return g_windowWidth2 * column / 10 + g_windowWidth2 / 3;
}

static int TopTenRowY(int row)
{
    return g_windowHeight2 * row / 15 + g_windowHeight2 / 5;
}

static void DrawTopTenNumber(int column, int row, int value)
{
    g_struct1.SetText("@NUM", value);
    DrawHudText(NULL, g_strBuffer, TopTenColumnX(column) + 40, TopTenRowY(row) + 16, 68, HUD_WHITE, HUD_TEXT_RIGHT,
                -1, 0);
}

void ShowTopTenPirates()
{
    bool quit = false;
    SceneModelPtr icons[TOP_TEN_COLUMN_COUNT];
    icons[0] = new SceneModel("top10_goldAccumulated.dds", 0, g_pUnkOverlayNode, 0, 0, 0, 0, HUD_WHITE, 0, 0, 0, 0);
    icons[1] = new SceneModel("top10_shipsCaptured.dds", 0, g_pUnkOverlayNode, 0, 0, 0, 0, HUD_WHITE, 0, 0, 0, 0);
    icons[2] = new SceneModel("top10_townsPlundered.dds", 0, g_pUnkOverlayNode, 0, 0, 0, 0, HUD_WHITE, 0, 0, 0, 0);
    icons[3] = new SceneModel("top10_Promotions.dds", 0, g_pUnkOverlayNode, 0, 0, 0, 0, HUD_WHITE, 0, 0, 0, 0);
    icons[4] = new SceneModel("top10_TreasuresFound.dds", 0, g_pUnkOverlayNode, 0, 0, 0, 0, HUD_WHITE, 0, 0, 0, 0);
    icons[5] = new SceneModel("top10_uniqueItems.dds", 0, g_pUnkOverlayNode, 0, 0, 0, 0, HUD_WHITE, 0, 0, 0, 0);
    for (;;) {
        if (g_bQuitting) {
            quit = true;
        }
        kRegionN = 0;
        DrawPauseMenuBackdrop(g_pPauseMenu, false);
        for (int column = 0; column < TOP_TEN_COLUMN_COUNT; column++) {
            kHudModel(icons[column], TopTenColumnX(column) + 32, g_windowHeight2 / 5 - 20, 60.0f, 0.0f);
            int left = TopTenColumnX(column) + 8;
            int top = g_windowHeight2 / 5 - 36;
            AddClickRegion(column, left, top, left + 48, top + g_windowHeight2 * 3 / 4);
        }
        int hovered = HitTestClickRegions(kCursorX, kCursorY);
        if (hovered != -1) {
            switch (hovered) {
            case 0:
                g_struct1.SetText("Gold Plundered");
                break;
            case 1:
                g_struct1.SetText("Ships Captured");
                break;
            case 2:
                g_struct1.SetText("Towns Ransacked");
                break;
            case 3:
                g_struct1.SetText("Promotions Earned");
                break;
            case 4:
                g_struct1.SetText("Treasures Found");
                break;
            case 5:
                g_struct1.SetText("Unique Items");
                break;
            }
            if (hovered >= 0 && hovered <= TOP_TEN_COLUMN_COUNT) {
                DrawHudText(NULL, g_strBuffer, TopTenColumnX(hovered) + 32, g_windowHeight2 / 5 + 1, 55,
                            HUD_PALE_YELLOW, HUD_TEXT_CENTRED, -1, 0);
            }
        }

        // Each row takes the richest pirate not listed yet: his gold is struck out for the rest of the frame, and
        // the ordinals found on the way are kept.
        topPirate saved[TOP_PIRATE_COUNT];
        memcpy(saved, g_topPirates, sizeof(saved));
        for (int row = 0; row < TOP_PIRATE_COUNT; row++) {
            int best = -1;
            int bestGold = -1;
            for (int pirate = 0; pirate < TOP_PIRATE_COUNT; pirate++) {
                if (g_topPirates[pirate].goldPlundered > bestGold) {
                    best = pirate;
                    bestGold = g_topPirates[pirate].goldPlundered;
                }
            }
            if (best == -1) {
                continue;
            }
            DrawSceneModelScaled(&g_topPiratePortraits[best], g_windowWidth2 / 20 - 16, TopTenRowY(row) + 8, 50.0f);
            if (best == 0) {
                g_struct1.SetText("@NUM. @PCNAME", row + 1, g_playerName);
            } else {
                g_struct1.SetText("@NUM. @TOP10", row + 1, g_topPirateNames[best]);
            }
            TruncateTextToWidth(g_windowWidth2 / 3 - 16, NULL);
            DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 20 + 16, TopTenRowY(row) + 16, 68, HUD_WHITE, HUD_TEXT_LEFT,
                        -1, 0);
            DrawTopTenNumber(0, row, g_topPirates[best].goldPlundered);
            DrawTopTenNumber(1, row, g_topPirates[best].shipsCaptured);
            DrawTopTenNumber(2, row, g_topPirates[best].citiesRansacked);
            DrawTopTenNumber(3, row, g_topPirates[best].promotionsEarned);
            DrawTopTenNumber(4, row, g_topPirates[best].treasuresFound);
            DrawTopTenNumber(5, row, g_topPirates[best].uniqueItems);
            g_topPirates[best].goldPlundered = -1;
            saved[best].ordinal = (short)(row + 1);
        }
        memcpy(g_topPirates, saved, sizeof(saved));

        int key = GetPauseMenuInput(g_pPauseMenu, false);
        if (key == TOP_TEN_KEY_TAB || key == TOP_TEN_KEY_ESCAPE || key == TOP_TEN_KEY_SPACE || quit) {
            break;
        }
    }
}
