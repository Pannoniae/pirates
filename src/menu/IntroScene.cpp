#include "menu/IntroScene.h"

#include <stdlib.h>
#include <string.h>

#include <NiCamera.h>

#include "audio/AudioControl.h"
#include "audio/TimeOfDayAudio.h"
#include "battle/BattleSetup.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "menu/NewGame.h"
#include "platform/MovieAndGamepad.h"
#include "render/HudDraw.h"
#include "render/SceneLighting.h"
#include "render/ShipModelParts.h"
#include "render/Sky.h"
#include "sailing/ShipWakeFx.h"
#include "scene/TownScenery.h"
#include "town/TownScene.h"
#include "ui/Fonts.h"
#include "ui/MessageBox.h"

static const int s_introScreenClear = 5;
static const int s_introScreenSet = 0x80002;
static const int s_introScreenFlag = 0x1000;
static const unsigned int s_introWhite = 0xffffffff;
static const unsigned int s_introBlack = 0xff000000;
static const int s_introBarHeight = 40;
static const int s_introFlameFadeMs = 100;
static const int s_introCandleState = 1;
static const int s_introLanternState = 2;
// The background is drawn under everything else, from a 1024 x 768 picture.
static const int s_introBackgroundFlags = 0x200;
static const int s_introBackgroundWidth = 1024;
static const int s_introBackgroundHeight = 768;

// The captions: size in percent, the bottom line's position, the line lengths.
static const int s_introCaptionSize = 80;
static const int s_introCaptionBottom = 408;
static const int s_introCaptionLineLength = 64;
static const int s_introSignAboardLineLength = 30;
static const int s_introScreenMargin = 8;
// A caption under an animation comes after this long, except in the first shot.
static const int s_introCaptionDelayMs = 1200;

// The candle effects at the captains' tables: their states and the fade between them.
static const int s_introCandleFadeMs = 250;
static const int s_introCandleDimming = 4;
static const int s_introCandleDim = 1;
static const int s_introCandleBrightening = 2;
static const int s_introCandleBright = 3;
static const float s_introCaptainLightDim = 1.0f;
static const float s_introCaptainLightBright = 2.0f;

// The animations of the shots; a captain's shot is the one of the nation whose captain was picked.
static const int s_introAnimArrival = 0;
static const int s_introAnimBartender = 1000;
static const int s_introAnimSignOn = 1001;
static const int s_introAnimSignOnWait = 1002;
static const int s_introAnimTables = 2000;
static const int s_introAnimDutchCaptain = 3100;
static const int s_introAnimEnglishCaptain = 3200;
static const int s_introAnimFrenchCaptain = 3300;
static const int s_introAnimSpanishCaptain = 3400;
// The music of the shots.
static const int s_introMusicArrival = 0x46;
static const int s_introMusicBartender = 0x45;
static const int s_introMusicSignOn = 0x47;
static const int s_introMusicCaptain = 0x48;
static const int s_introSoundChosen = 0x2d;
static const int s_introSoundHighlight = 0x36;
// After the sign-up the bartender's words stay this long unless a key is pressed.
static const int s_introSignOnWaitSecs = 8;

static const int s_introKeyEscape = 27;
static const int s_introKeyEnter = '\r';
static const int s_introKeySpace = ' ';
static const int s_introKeyLeft = INPUT_KEY_VIRTUAL + VK_LEFT;
static const int s_introKeyRight = INPUT_KEY_VIRTUAL + VK_RIGHT;

// A starting city: a large, prosperous colonial city of the nation, tried this many times before the size and the
// wealth stop mattering.
static const int s_introCityMinPopulation = 5;
static const int s_introCityMinWealth = 50;
static const int s_introCityTries = 100;

static const int INTRO_TABLE_COUNT = 4;

// The scene PlayIntroTavernShot set up, which DrawIntroTavernScene draws.
static IntroTavernScene* s_pIntroScene;

void AttachCaptainCandleLights(IntroTavernScene* scene)
{
    for (int i = 0; i < 4; ++i) {
        String name;
        string_format(&name, "omni_light_myster_candle%02d", i + 1);
        NiLight* light = static_cast<NiLight*>(scene->tavern->GetRoot()->GetObjectByName(name.m_chars));
        scene->captainLights[i] = light;
        if (light != NULL) {
            light->DetachAffectedNode(g_pUnkSceneNode3);
            light->AttachAffectedNode(scene->captains[i]->GetRoot());
        }
    }
    g_bUnkSceneLightsAttached = 1;
}

void LoadIntroTavernScene(IntroTavernScene* scene)
{
    WaitCursor waitCursor;
    FUN_004a8420();
    PushScreenState((g_screenId & ~s_introScreenClear) | s_introScreenSet);
    scene->camera = new SceneModel("intro_camera.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->bartender =
        new SceneModel("intro_bartender.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->tavern = new SceneModel("intro_tav.nif", 0, g_pUnkWorldRoot, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->captains[0] =
        new SceneModel("intro_merch_cpt_f.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->captains[1] =
        new SceneModel("intro_merch_cpt_s.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->captains[2] =
        new SceneModel("inter_merch_cpt_d.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->captains[3] =
        new SceneModel("intro_merch_cpt_e.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    for (int i = 0; i < 4; ++i) {
        FUN_004afd20(scene->captains[i]->GetRoot());
    }
    scene->paper = new SceneModel("intro_paper.kfm", 0, g_pUnkWorldRoot, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->paper->SetUnk8000(true);
    scene->player = FUN_004af680(g_pUnkSceneNode3, "intro_player_character.kfm", 0, 0, 0, 0, s_introWhite, 0, 0, 0,
                                 0, 0);
    scene->candleFlame =
        new SceneModel("fx_candle_flame.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->candleFlame->m_duration = -1.0f;
    scene->lanternFlame =
        new SceneModel("fx_tav_e_lantern.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, s_introWhite, 0, 0, 0, 0);
    scene->lanternFlame->m_duration = -1.0f;
    if (scene->camera == NULL) {
        PopCamera();
    } else {
        FUN_004ae5b0(scene->camera, "Camera all");
    }
    SetCameraNearFar(g_pCamera, 0.01f, 100000.0f);
    scene->tavern->SetLitNode(g_pUnkSceneNode3);
    scene->tavern->SetLitNode(g_pUnkWorldRoot);
    scene->bar = new SceneModel(NULL, 0, g_pUnkOverlayNode, 0, 0, g_windowWidth2 + 2, s_introBarHeight, s_introBlack,
                                0, 0, 0, 0);
    FUN_004c1080(scene->tavern, "fx_candle", scene->candleFlame, s_introFlameFadeMs, -1);
    FUN_004c12a0(scene->tavern, "fx_candle", scene->candleFlame, s_introCandleState);
    FUN_004c1080(scene->tavern, "fx_lantern", scene->lanternFlame, s_introFlameFadeMs, -1);
    FUN_004c12a0(scene->tavern, "fx_lantern", scene->lanternFlame, s_introLanternState);
    scene->tavern->GetRoot()->Update(0.0f, true);
    NiPoint3 shadowPoint;
    FUN_004c1000(scene->tavern, "shadow_01", &shadowPoint);
    scene->bartender->m_shadowPoint = shadowPoint;
    scene->tavern->m_shadowPoint = shadowPoint;
    scene->captains[0]->m_shadowPoint = shadowPoint;
    scene->captains[1]->m_shadowPoint = shadowPoint;
    scene->captains[2]->m_shadowPoint = shadowPoint;
    scene->captains[3]->m_shadowPoint = shadowPoint;
    scene->paper->m_shadowPoint = shadowPoint;
    scene->player->m_shadowPoint = shadowPoint;
    AttachCaptainCandleLights(scene);
    PushWorldLightsOff();
    g_bUnkSceneLightsAttached = 1;
}

void UnloadIntroTavernScene(IntroTavernScene* scene)
{
    PopWorldLights();
    g_bUnkSceneLightsAttached = 1;
    FUN_004c1150(scene->tavern, "fx_candle", scene->candleFlame);
    scene->tavern->ClearLitNode(g_pUnkSceneNode3);
    PopCamera();
    scene->camera = NULL;
    scene->bartender = NULL;
    scene->tavern = NULL;
    for (int i = 0; i < 4; ++i) {
        scene->captains[i] = NULL;
    }
    scene->paper = NULL;
    scene->player = NULL;
    scene->background = NULL;
    scene->bar = NULL;
    scene->candleFlame = NULL;
    scene->lanternFlame = NULL;
    FUN_004a85a0();
    PopScreenState();
}

void DrawIntroTavernScene()
{
    kHudQuad(s_pIntroScene->background, 0, 0, s_introBackgroundWidth, s_introBackgroundHeight, 0, 0, g_windowWidth2,
             g_windowHeight2, s_introWhite, s_introBackgroundFlags);
    g_screenId |= s_introScreenFlag;
    s_pIntroScene->tavern->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, s_pIntroScene->animation,
                                s_pIntroScene->animationMs);
    s_pIntroScene->bartender->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, s_pIntroScene->animation,
                                   s_pIntroScene->animationMs);
    s_pIntroScene->player->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, s_pIntroScene->animation,
                                s_pIntroScene->animationMs);
    s_pIntroScene->paper->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, s_pIntroScene->animation,
                               s_pIntroScene->animationMs);
    for (int i = 0; i < 4; ++i) {
        s_pIntroScene->captains[i]->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, s_pIntroScene->animation,
                                         s_pIntroScene->animationMs);
    }
    SceneModel* camera = s_pIntroScene->camera;
    camera->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, -1, 0);
    camera->SetAnimationTime(s_pIntroScene->animation, s_pIntroScene->animationMs);
    camera->Animate();
    camera->m_bDrawn = false;
    s_pIntroScene->animationMs += g_elapsedScaledInputLogTimeMs;
}

// The text in g_strBuffer, centred above the bottom of the screen.
static __forceinline void DrawIntroCaption()
{
    g_unkDisplayedMessage = s_introCaptionSize;
    DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2, s_introCaptionBottom - (int)GetHudTextHeight(NULL, NULL),
                s_introCaptionSize, s_introWhite, HUD_ALIGN_CENTRED, -1, 0);
}

// The black bars at the top and the bottom of the screen.
static __forceinline void DrawIntroBars(IntroTavernScene* scene)
{
    DrawSceneModelScaled(scene->bar, -1, -1, 100.0f);
    DrawSceneModelScaled(scene->bar, -1, g_windowHeight2 - (s_introBarHeight - 2), 100.0f);
}

bool PlayIntroTavernShot(IntroTavernScene* scene, const char* background, int animation, int durationMs)
{
    int width = 0;
    int height = 0;
    scene->background = FUN_004cddf0(background, 0, 0, &width, &height);
    if (g_bQuitting) {
        return true;
    }
    scene->animationMs = 0;
    s_pIntroScene = scene;
    scene->animation = animation;
    int length = scene->player->GetAnimationDurationMs(animation);
    int startMs = (int)(g_currentScaledInputLogTimeSecs * 1000.0f);
    if (durationMs != -1) {
        length = durationMs;
    }
    if (g_strBuffer[0] != '\0') {
        WordWrap(s_introCaptionLineLength, 0);
        g_pCurrentFont = WorldLabelManager;
    }
    int nation = -1;
    int music = -1;
    switch (animation) {
        case s_introAnimArrival:
            music = s_introMusicArrival;
            break;
        case s_introAnimBartender:
            music = s_introMusicBartender;
            break;
        case s_introAnimSignOn:
            music = s_introMusicSignOn;
            break;
        case s_introAnimDutchCaptain:
            nation = NAT_Dutch;
            music = s_introMusicCaptain;
            break;
        case s_introAnimEnglishCaptain:
            nation = NAT_English;
            music = s_introMusicCaptain;
            break;
        case s_introAnimFrenchCaptain:
            nation = NAT_French;
            music = s_introMusicCaptain;
            break;
        case s_introAnimSpanishCaptain:
            nation = NAT_Spanish;
            music = s_introMusicCaptain;
            break;
    }
    FUN_004a2080(music, -1, nation, -1);
    FUN_004a21c0();
    int elapsedMs = 0;
    while (elapsedMs <= length) {
        int key = GetRawInput(NULL);
        if (key == s_introKeyEscape || key == s_introKeySpace || key == s_introKeyEnter || MOUSE_MODE != 0 ||
            g_bQuitting) {
            if (music != -1 && g_bMusicPlaying) {
                FUN_00489130(&g_musicSound);
                g_bMusicPlaying = 0;
            }
            return true;
        }
        DrawIntroTavernScene();
        if (g_strBuffer[0] != '\0' && (elapsedMs >= s_introCaptionDelayMs || animation == s_introAnimArrival)) {
            DrawIntroCaption();
        }
        DrawIntroBars(scene);
        FUN_004d0cd0(0, 0.0f, 0);
        Sleep(5);
        elapsedMs = -startMs - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
    }
    return false;
}

void HighlightIntroCaptain(IntroTavernScene* scene, int captain, int previous)
{
    if (captain < 0 || captain > 3) {
        captain = -1;
    }
    if (previous < 0 || previous > 3) {
        previous = -1;
    }
    if (captain == previous) {
        return;
    }
    if (previous != -1) {
        void* candle = FUN_004c1210("fx_candle", previous + 1, scene->candleFlame, scene->tavern);
        if (candle != NULL) {
            FUN_004ab0d0(candle, s_introCandleDimming, s_introCandleFadeMs);
            FUN_004ab0d0(candle, s_introCandleDim, -1);
        }
        NiLight* light = scene->captainLights[previous];
        if (light != NULL) {
            light->SetDimmer(s_introCaptainLightDim);
        }
    }
    if (captain != -1) {
        void* candle = FUN_004c1210("fx_candle", captain + 1, scene->candleFlame, scene->tavern);
        if (candle != NULL) {
            FUN_004ab0d0(candle, s_introCandleBrightening, s_introCandleFadeMs);
            FUN_004ab0d0(candle, s_introCandleBright, -1);
        }
        NiLight* light = scene->captainLights[captain];
        if (light != NULL) {
            light->SetDimmer(s_introCaptainLightBright);
        }
    }
}

// The four tables in the interface's 640 x 480 units: x, y, width, height.
struct IntroTable {
    int x;
    int y;
    int width;
    int height;
};

void PlayIntroTavern()
{
    IntroTavernScene scene;
    LoadIntroTavernScene(&scene);
    PushWorldLightsOff();
    g_playersInitialCity = -1;
    g_bUnkSceneLightsAttached = 1;
    FUN_004bed70(scene.tavern, 1);
    g_struct1.SetText("Seeking passage to the New\nWorld, you inquire at a public house.");
    if (!PlayIntroTavernShot(&scene, "intro_s.dds", s_introAnimArrival, -1)) {
        g_struct1.SetText("If ye be lookin' for passage\nto the Americas, ye can sign up here.");
        PlayIntroTavernShot(&scene, "intro_s1.dds", s_introAnimBartender, -1);
    }
    if (g_bQuitting) {
        UnloadIntroTavernScene(&scene);
        RestoreWorldLights();
        return;
    }
    PopCamera();
    RunSignupSheet();
    if (scene.camera == NULL) {
        PopCamera();
    } else {
        FUN_004ae5b0(scene.camera, "Camera all");
    }
    SetCameraNearFar(g_pCamera, 0.01f, 100000.0f);
    g_pCamera->Update(0.0f, true);
    g_struct1.SetText("Ye need to sign on as part of a crew.  The\ncaptains at yonder tables will gladly take ye aboard.");
    if (!PlayIntroTavernShot(&scene, "intro_s1.dds", s_introAnimSignOn, -1)) {
        scene.animation = s_introAnimSignOnWait;
        float endSecs = (float)g_currentScaledInputLogTimeSecs + s_introSignOnWaitSecs;
        g_pCurrentFont = WorldLabelManager;
        while (g_currentScaledInputLogTimeSecs < endSecs) {
            int key = GetRawInput(NULL);
            if (key == s_introKeyEscape || key == s_introKeySpace || key == s_introKeyEnter || MOUSE_MODE != 0 ||
                g_bQuitting) {
                break;
            }
            DrawIntroTavernScene();
            DrawIntroCaption();
            DrawIntroBars(&scene);
            FUN_0042fee0(g_windowHeight2 - g_windowHeight2 / 16, 0, g_windowWidth2 - g_windowWidth2 / 16, -1);
            FUN_004d0cd0(0, 0.0f, 0);
        }
    }
    FUN_004bed70(scene.tavern, 2);

    IntroTable tables[INTRO_TABLE_COUNT] = {
        {40, 112, 107, 132},
        {193, 77, 81, 91},
        {409, 91, 82, 101},
        {493, 151, 86, 151},
    };
    kRegionN = 0;
    for (int i = 0; i < INTRO_TABLE_COUNT; ++i) {
        AddClickRegion(i, tables[i].x, tables[i].y, tables[i].x + tables[i].width, tables[i].y + tables[i].height);
    }
    // The captains' nations, by table (the order of the captains' models).
    int tableNations[INTRO_TABLE_COUNT] = {NAT_French, NAT_Spanish, NAT_Dutch, NAT_English};
    int width = 0;
    int height = 0;
    scene.background = FUN_004cddf0("intro_s2", 0, 0, &width, &height);
    s_pIntroScene = &scene;
    scene.animation = s_introAnimTables;
    scene.animationMs = 0;
    int lastCursorX = -1;
    int lastCursorY = -1;
    scene.background = FUN_004cddf0("intro_s2.dds", 0, 0, &width, &height);
    int selected = 0;
    while (g_playersInitialCity == -1) {
        if (g_bQuitting) {
            break;
        }
        DrawIntroTavernScene();
        g_struct1.SetText("There be French, Spanish, Dutch and English ships a'\nlookin' for able-bodied lads such as "
                          "yerself.  Take yer pick!");
        WordWrap(s_introCaptionLineLength, 0);
        DrawIntroCaption();
        FUN_004d0cd0(0, 0.0f, 0);
        Sleep(5);
        int previous = selected;
        if (lastCursorX != kCursorX || lastCursorY != kCursorY) {
            lastCursorX = kCursorX;
            lastCursorY = kCursorY;
            int hovered = HitTestClickRegions(lastCursorX, lastCursorY);
            if (hovered != selected) {
                selected = hovered;
                if (hovered != -1) {
                    FUN_004889c0(&g_menuHighlightSound, s_introSoundHighlight, -1, -1, -1, -1.0f, -1);
                }
            }
        }
        if (selected != -1) {
            g_struct1.SetText("Sign aboard with the @NATIONALITY.", tableNations[selected]);
            WordWrap(s_introSignAboardLineLength, 0);
            g_unkDisplayedMessage = s_introCaptionSize;
            int textWidth = (int)MeasureTextScaled(NULL, g_strBuffer);
            while (textWidth >= g_windowWidth2 - 2 * s_introScreenMargin) {
                g_unkDisplayedMessage = g_unkDisplayedMessage * 9 / 10;
                textWidth = (int)MeasureTextScaled(NULL, g_strBuffer);
            }
            int x = tables[selected].x + tables[selected].width / 2 - textWidth / 2;
            if (x < s_introScreenMargin) {
                x = s_introScreenMargin;
            }
            if (x + textWidth >= g_windowWidth2 - s_introScreenMargin) {
                x = g_windowWidth2 - textWidth - s_introScreenMargin;
            }
            DrawHudText(NULL, g_strBuffer, x, tables[selected].y + tables[selected].height, g_unkDisplayedMessage,
                        s_introWhite, HUD_ALIGN_LEFT, -1, 0);
        }
        int key = GetInput("Menu");
        if (MOUSE_MODE != 0) {
            key = s_introKeyEnter;
        }
        if (key == s_introKeyEnter) {
            if (selected != -1) {
                int nation = tableNations[selected];
                int tries = 0;
                int city;
                do {
                    do {
                        city = rand() % MAJOR_CITY_COUNT;
                    } while (g_cityStats[city].nation != nation);
                } while (((unsigned char)g_cityStats[city].populationLevel < s_introCityMinPopulation ||
                          g_cityStats[city].wealthLevel < s_introCityMinWealth) &&
                             ++tries < s_introCityTries ||
                         (g_cityStats[city].flags & (CF_Invisible | CF_UnkIgnored)) != 0);
                g_playersInitialCity = city;
                UnkPlaySound1(0, -1, -1, s_introSoundChosen, -1, -1, -1.0f);
            }
        } else if (key == s_introKeyLeft) {
            selected = (selected + INTRO_TABLE_COUNT - 1) % INTRO_TABLE_COUNT;
        } else if (key == s_introKeyRight) {
            selected = (selected + 1) % INTRO_TABLE_COUNT;
        }
        if (previous != selected) {
            HighlightIntroCaptain(&scene, selected, previous);
        }
    }
    if (!g_bQuitting) {
        g_struct1.SetText("Welcome aboard Mr. @PCNAME.  We sail with the tide.", g_playerName);
        SceneModel* captain = scene.captains[selected];
        switch (tableNations[selected]) {
            case NAT_Spanish:
                PlayIntroTavernShot(&scene, "intro_s3_s.dds", s_introAnimSpanishCaptain,
                                    (int)(captain->GetAnimationDuration(s_introAnimSpanishCaptain) * 1000.0f));
                break;
            case NAT_English:
                PlayIntroTavernShot(&scene, "intro_s3_e.dds", s_introAnimEnglishCaptain,
                                    (int)(captain->GetAnimationDuration(s_introAnimEnglishCaptain) * 1000.0f));
                break;
            case NAT_French:
                PlayIntroTavernShot(&scene, "intro_s3_f.dds", s_introAnimFrenchCaptain,
                                    (int)(captain->GetAnimationDuration(s_introAnimFrenchCaptain) * 1000.0f));
                break;
            case NAT_Dutch:
                PlayIntroTavernShot(&scene, "intro_s3_d.dds", s_introAnimDutchCaptain,
                                    (int)(captain->GetAnimationDuration(s_introAnimDutchCaptain) * 1000.0f));
                break;
        }
    }
    UnloadIntroTavernScene(&scene);
    kRegionN = 0;
    RestoreWorldLights();
}

bool StartNewCareer()
{
    PlayBikMovie("PiratesOpening1.bik");
    FUN_0042c000();
    if (g_bQuitting) {
        return false;
    }
    g_gameFlags &= ~GF_UnkPaused;
    memset(g_eventLog, 0, sizeof(g_eventLog));
    g_logEventCount = 0;
    memcpy(g_cityStats, g_defaultCityStats, sizeof(g_cityStats));
    PlayIntroTavern();
    if (g_bQuitting) {
        return false;
    }
    PlayBikMovie("PiratesOpening2.bik");
    FUN_0042c000();
    return true;
}
