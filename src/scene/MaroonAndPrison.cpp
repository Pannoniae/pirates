#include "scene/MaroonAndPrison.h"

#include <stdlib.h>
#include <windows.h>

#include <NiCamera.h>
#include <NiMain.h>

#include "audio/AudioControl.h"
#include "audio/AudioManager.h"
#include "audio/AudioQueue.h"
#include "audio/AudioSystem.h"
#include "battle/BattleReset.h"
#include "battle/BattleSetup.h"
#include "core/Remarks.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "game/CrewAllocation.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/MonthlyUpdate.h"
#include "game/SaveGame.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "quest/Missions.h"
#include "quest/TreasureMaps.h"
#include "quest/VillainQuests.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"
#include "render/ShipModelParts.h"
#include "render/ShipModelSetup.h"
#include "render/Sky.h"
#include "render/Water.h"
#include "sailing/WorldLocations.h"
#include "scene/CrewModels.h"
#include "scene/Promotion.h"
#include "sneak/SneakAroundTown.h"
#include "town/Tavern.h"
#include "town/TownScene.h"
#include "ui/Fonts.h"
#include "ui/MessageBox.h"

static const int MONTHS_PER_YEAR = 12;
// A ship model is g_shipTypeModels[type % this].
static const int SHIP_MODEL_COUNT = sizeof(g_shipTypeModels) / sizeof(g_shipTypeModels[0]);
// The audio command the maroon and prison scenes post each frame for their sound, and the sound.
static const int AUDIO_COMMAND_UNK13 = 0x13;
static const int SOUND_SCENE_AMBIENT = 0x3e;
static const int SOUND_MONTH_PASSES = 0x39;
static const int SOUND_PRISON = 0x40;
// The music of the reunion: the first for the sister and the aunt, the next for the grandfather and the uncle.
static const int MUSIC_FOUND_WOMAN = 0x3b;
static const int MUSIC_TREASURE_DIG = 0x62;

// The screen ids of the scenes; the prison keeps the bits above the low ones, the island clears two bits.
static const int SCREEN_ID_LOW_MASK = 0xf;
static const int SCREEN_ID_PRISON = 0x80000020;
static const int SCREEN_ID_MAROON_CLEARED = 0xa;
static const int SCREEN_ID_FOUND_RELATIVE = 0x0ff7fff1;
static const int SCREEN_ID_TREASURE_DIG = 0x0ff7ffff;

static const unsigned int MODEL_WHITE = 0xffffffff;
// The scene models' load flags.
static const unsigned int SCENE_MODEL_FLAGS = 1;
static const unsigned int DIG_MODEL_FLAGS = 0;

// The message boxes' width argument (UnkDisplayMessage1).
static const int MESSAGE_WIDTH = 36;
// Before a scene's text is shown in the letterbox, and the island's prompt, in ms.
static const int SCENE_CAPTION_DELAY_MS = 4000;
static const int MAROON_PROMPT_DELAY_MS = 5000;
// 8:00 on the island.
static const int MAROON_TIME_OF_DAY = 800;
// The time passing after the scene (FUN_0046b790), as maroon and prison pass it.
static const int MAROON_TIME_UNK = 1500;

// The island camera's animations: 1 while the player looks around, 2 after it; the player's are the same.
static const int MAROON_ANIM_FIRST = 1;
static const int MAROON_ANIM_SECOND = 2;
// Headings and angles, 2^32 to a full turn.
static const int MAROON_SHIP_HEADING = 0xee38e391;
static const int MAROON_SHIP_ANGLE_X = 0x6e38e391;
static const int QUARTER_TURN = 0x40000000;
// The ship rocks 5 degrees either way, a step of 1.25 degrees every 1/80 s.
static const int MAROON_ROCK_STEP = 0xe38e38;
static const int MAROON_ROCK_AMPLITUDE = 0x38e38e3;
// The ship's animations while it sails off.
static const int SHIP_ANIM_UNK0 = 0;
static const int SHIP_ANIM_UNK9 = 9;
static const int SHIP_ANIM_UNK11 = 11;

// The prison camera's opening move and the animation it holds after.
static const int PRISON_CAMERA_INTRO = 0;
static const int PRISON_CAMERA_HOLD = 1;
// The rat: hidden (-1) for 15 to 30 seconds, then out (0), then 1..3 at random; 3 sends it back.
static const int PRISON_RAT_HIDDEN = -1;
static const int PRISON_RAT_OUT = 0;
static const int PRISON_RAT_GONE = 3;
// The bribe is 1000 gold for each point of disfavour with the city's nation, at least 500; on the easiest level the
// guard takes what the player has, in hundreds.
static const int PRISON_BRIBE_PER_DISFAVOR = -1000;
static const int PRISON_BRIBE_MIN = 500;
static const int PRISON_MIN_CREW = 40;

// The reunion's camera animations, 1 to 6.
static const int FOUND_ANIM_FIRST = 1;
static const int FOUND_ANIM_END = 7;
// The digging animations, 201 and 202; the background's texture set follows them.
static const int DIG_ANIM_FIRST = 201;
static const int DIG_ANIM_END = 203;
static const int DIG_ANIM_TEXTURE_SET_BASE = 200;
static const int DIG_CREW_COUNT = 5;
static const int DIG_CREW_KIND = 7;

static bool s_bPrisonSceneUp;
static int s_prisonSceneMs;         // the cell's, the player's and the camera's animation time
static int s_prisonLastFrameMs;     // 0 before the first frame of DrawPrisonScene
static int s_prisonRatIdleUntilMs;  // when the hidden rat comes out
static int s_prisonRatMs;
static int s_prisonRatAnimation = PRISON_RAT_HIDDEN;
static NiColor s_prisonSavedBackground;
static SceneModelPtr s_spPrisonPlayer;
static SceneModelPtr s_spPrisonCamera;
static SceneModelPtr s_spPrisonRoom;
static SceneModelPtr s_spPrisonLetterbox;
static SceneModelPtr s_spPrisonRat;

// The player's model and the relative's, by eLostRelative.
struct LostRelativeModels {
    const char* player;
    const char* relative;
};
static const LostRelativeModels s_lostRelativeModels[LR_COUNT] = {
    { "pc_lost_rel_sis.kfm", "lost_sis.kfm" },
    { "lost_PC_men.kfm", "lost_grandfather.kfm" },
    { "pc_lost_rel_aunt.kfm", "lost_aunt.kfm" },
    { "lost_PC_men.kfm", "lost_uncle.kfm" },
};
// By g_player.aging.
static const char* s_agingCodes[3] = { "yng", "mid", "old" };

// Posts audio command 0x13 for the sound.
static __forceinline void PostSceneSound(int sound)
{
    if (!GetAudioSystem().IsInitialised()) {
        OutputSoundRemarksF(RL_Info, "The audio manager has not been properly initialized yet", 0);
    } else if (!g_bUnkAudioDisabled) {
        AudioCommand command;
        command.type = AUDIO_COMMAND_UNK13;
        command.args[0] = sound;
        command.args[1] = 0;
        command.args[2] = -1;
        command.args[3] = -1;
        command.args[4] = -1;
        command.args[5] = 0;
        command.args[6] = -1;
        command.values[0] = 1.0f;
        command.objects[0] = NULL;
        g_audioManager.m_queue.Post(command);
    }
}

// Poses the scene's camera at the animation's time.
static void PoseSceneCamera(SceneModel* camera, int animation, int timeMs)
{
    camera->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, -1, 0);
    camera->SetAnimationTime(animation, timeMs);
    camera->Animate();
    camera->m_bDrawn = false;
}

// The mission of that kind (1..63), -1 when there is none.
static int FindMission(int basicType, int detailedType)
{
    for (int i = 1; i < MISSION_COUNT; i++) {
        if (g_missions[i].basicType == basicType && g_missions[i].detailedType == detailedType) {
            return i;
        }
    }
    return -1;
}

void MaroonOnDesertIsland(int shipIndex)
{
    if (g_bQuitting) {
        return;
    }
    WaitCursor waitCursor;
    if (g_player.specialItems[IT_ShipSignal]) {
        g_struct1.SetText("You are marooned on a deserted island. ");
        if (g_player.specialItems[IT_ShipSignal] == 1) {
            g_struct1.AppendText(
                "With the help of your handy @PROP1, you quickly signal a passing vessel and are rescued!\n",
                IT_ShipSignal);
        }
        if (g_player.specialItems[IT_ShipSignal] == 2) {
            g_struct1.AppendText(
                "With the help of your handy @PROP2, you quickly signal a passing vessel and are rescued!\n",
                IT_ShipSignal);
        }
        UnkDisplayMessage1(MESSAGE_WIDTH);
    }
    SceneModelPtr spIsland = new SceneModel("marrooned.nif", SCENE_MODEL_FLAGS, g_battleModelParent, 0, 0, 0, 0,
                                            MODEL_WHITE, 0, 0, 0, 0);
    SceneModelPtr spPlayer = FUN_004af680(g_pUnkSceneNode2, "maroon_pc.kfm", 0, 0, 0, 0, MODEL_WHITE, 1, 0, 0, 0, 0);
    SceneModelPtr spCamera = new SceneModel("maroon_cam.kfm", SCENE_MODEL_FLAGS, g_pUnkSceneNode2, 0, 0, 0, 0,
                                            MODEL_WHITE, 0, 0, 0, 0);
    SceneModelPtr spLetterbox = CreateLetterbox();
    spIsland->SetUnk8000(true);
    spPlayer->SetUnk8000(true);
    int lastMs = (int)(g_currentScaledInputLogTimeSecs * 1000.0f);
    int sceneMs = 0;
    int savedTimeOfDay = g_timeOfDay;
    FUN_004add70(MAROON_TIME_OF_DAY);
    PushScreenState(g_screenId & ~SCREEN_ID_MAROON_CLEARED);
    if (spCamera == NULL) {
        PopCamera();
    } else {
        FUN_004ae5b0(spCamera, "Camera All");
    }
    int firstAnimationMs = (int)(spCamera->GetAnimationDuration(MAROON_ANIM_FIRST) * 1000.0f);
    SetCameraNearFar(g_pCamera, 0.1f, 100000.0f);
    NiCameraPtr spWaterCamera = g_pWater->SetCamera(g_pCamera);
    int captionMs = 0;
    String caption;
    if (g_strBuffer[0] != '\0') {
        captionMs = SCENE_CAPTION_DELAY_MS - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
        caption = g_strBuffer;
    }
    spIsland->GetRoot()->Update(0.0f, true);
    NiPoint3 shadowPoint;
    FUN_004c1000(spIsland, "shadow_01", &shadowPoint);
    spIsland->m_shadowPoint = shadowPoint;
    spPlayer->m_shadowPoint = shadowPoint;
    int promptMs = MAROON_PROMPT_DELAY_MS - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);

    SceneModelPtr spShip;
    int savedHeading;
    float shipX;
    float shipY;
    if (shipIndex != -1) {
        ship& marooner = g_ships[shipIndex];
        spShip = g_shipTypeModels[marooner.type % SHIP_MODEL_COUNT].Clone(0);
        spShip->SetSailDamage(marooner.sailDamage);
        spShip->SetUnk4c(marooner.type % SHIP_MODEL_COUNT != 0);
        spShip->SetHullDamage(marooner.hullDamage);
        FUN_004bc7e0(spShip, g_nationCodes[marooner.nation], (char)FUN_0045a120(shipIndex), shipIndex < FLEET_SIZE);
        if (marooner.upgrades & SU_CopperPlating) {
            spShip->SetCopperPlating(1);
        }
        // A top pirate's index is his villain number.
        String captain;
        if (marooner.flags & SF_HasTopPirate) {
            switch (marooner.stock.topPirate.topPirateOwner) {
            case V_HenryMorgan:
                captain = "henrymorgan";
                break;
            case V_Blackbeard:
                captain = "blackbeard";
                break;
            case V_CaptainKidd:
                captain = "williamkidd";
                break;
            case V_JeanLafitte:
                captain = "jeanlafitte";
                break;
            case V_StedeBonnet:
                captain = "stedebonnet";
                break;
            case V_LOlonnais:
                captain = "l'ollonnais";
                break;
            case V_RocBrasiliano:
                captain = "rocbrasiliano";
                break;
            case V_BartRoberts:
                captain = "bartroberts";
                break;
            case V_JackRackham:
                captain = "jackrackham";
                break;
            }
        }
        if (marooner.flags & SF_UnkHasVillain) {
            captain = "ubervillain";
        }
        if (captain.Length() != 0) {
            spShip->FUN_004bc950(captain.m_chars, -1);
        }
        savedHeading = marooner.heading;
        // The ship sails away from (-2882, 5265) at 50 and 100 units a second until y is 41265, fading out over its
        // last 10000 units.
        shipX = -2882.0f;
        shipY = 5265.0f;
    }

    int key;
    do {
        PostSceneSound(SOUND_SCENE_AMBIENT);
        int elapsedMs = -lastMs - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
        lastMs += elapsedMs;
        sceneMs += elapsedMs;
        spIsland->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, -1, 0);
        int playerAnimation;
        if (sceneMs < firstAnimationMs) {
            PoseSceneCamera(spCamera, MAROON_ANIM_FIRST, sceneMs);
            playerAnimation = MAROON_ANIM_FIRST;
        } else {
            PoseSceneCamera(spCamera, MAROON_ANIM_SECOND, sceneMs - firstAnimationMs);
            playerAnimation = MAROON_ANIM_SECOND;
        }
        spPlayer->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, playerAnimation, sceneMs);
        if (shipIndex != -1 && spShip != NULL && shipY < 41265.0f) {
            shipY += g_elapsedScaledInputLogTimeSecs * 100.0f;
            g_ships[shipIndex].heading = MAROON_SHIP_HEADING;
            shipX -= g_elapsedScaledInputLogTimeSecs * 50.0f;
            int rock = SafeGetAxisAlignedDistance((int)(g_currentScaledInputLogTimeSecs * 80.0f) * MAROON_ROCK_STEP,
                                                  MAROON_ROCK_AMPLITUDE);
            int angleZ = SafeGetAxisAlignedDistance(QUARTER_TURN, rock);
            int angleY = SafeGetAxisAlignedDistance(0, rock * 4 / g_shipTypes[g_ships[shipIndex].type].size);
            SceneModel* placed = FUN_004bbc10(spShip, (int)shipX, (int)shipY, 0, MAROON_SHIP_ANGLE_X, angleY, angleZ,
                                              -1, g_currentScaledInputLogTimeMs,
                                              g_ships[shipIndex].type / SHIP_MODEL_COUNT * 7 + 75);
            placed->SetAnimationTime(SHIP_ANIM_UNK0, 1000);
            placed->SetAnimationTime(SHIP_ANIM_UNK9, (unsigned int)g_currentScaledInputLogTimeMs / 2);
            placed->SetAnimationTime(SHIP_ANIM_UNK11, (unsigned int)g_currentScaledInputLogTimeMs / 3);
            placed->SetZRotation(QUARTER_TURN);
            if (shipY >= 31265.0f) {
                int opacity = (int)((41265.0f - shipY) * 0.0001f * 100.0f);
                if (opacity < 0) {
                    opacity = 0;
                } else if (opacity > 100) {
                    opacity = 100;
                }
                placed->SetOpacity(opacity, 1);
            }
            FUN_0045a7c0(placed, shipIndex);
        }
        DrawLetterbox(spLetterbox);
        if (captionMs != 0 && captionMs <= (int)(g_currentScaledInputLogTimeSecs * 1000.0f)) {
            g_unkDisplayedMessage = 100;
            DrawLetterboxCaption(caption.m_chars);
        }
        if (promptMs <= (int)(g_currentScaledInputLogTimeSecs * 1000.0f)) {
            FUN_0042fee0(g_windowHeight2 - 78, 0, g_windowWidth2 - 48, -1);
        }
        FUN_004d0cd0(0, 0.0f, 0);
        Sleep(5);
        key = GetRawInput(NULL);
    } while (key != VK_ESCAPE && key != VK_SPACE && key != VK_RETURN && MOUSE_MODE == 0 && !g_bQuitting);

    if (shipIndex != -1) {
        g_ships[shipIndex].heading = savedHeading;
    }
    AddLogEvent(LE_PlayerMaroonedOrImprisoned, -1, 0, 0);
    FUN_0046b790(MAROON_TIME_UNK);
    g_gameFlags |= GF_UnkTimePassingRapidly;
    for (int month = 0; month < (rand() % 6 + 6) / (g_player.specialItems[IT_ShipSignal] + 1); month++) {
        g_elapsedGameTicks += TICKS_PER_MONTH;
        OnNewMonth();
        g_struct1.SetText("@MONTH @NUM\n", g_elapsedGameTicks / TICKS_PER_MONTH % MONTHS_PER_YEAR,
                          g_elapsedYears + g_eraStartYear);
    }
    g_gameFlags &= ~GF_UnkTimePassingRapidly;
    UnkPlaySound1(NULL, -1, -1, SOUND_MONTH_PASSES, -1, -1, -1.0f);
    // The player starts over where he was marooned.
    int playerX = g_ships[0].xPosHi;
    int playerY = g_ships[0].yPosHi;
    ResetPlayer(false, RP_PlayerLostEverything);
    g_pWater->SetCamera(spWaterCamera);
    PopCamera();
    PopScreenState();
    FUN_004add70(savedTimeOfDay);
    g_ships[0].yPosHi = playerY;
    g_ships[0].xPosHi = playerX;
    FUN_00488e50(SOUND_SCENE_AMBIENT, 1.0f);
}

void BeginPrisonScene()
{
    if (s_bPrisonSceneUp) {
        return;
    }
    PushWorldLightsOff();
    g_bUnkSceneLightsAttached = 1;
    s_prisonSavedBackground = g_backgroundColor;
    SetBackgroundColor(g_tavernBackgroundColor);
    PushScreenState((g_screenId & ~SCREEN_ID_LOW_MASK) | SCREEN_ID_PRISON);
    s_bPrisonSceneUp = true;
    s_spPrisonCamera = new SceneModel("jailed_cam.kfm", SCENE_MODEL_FLAGS, g_pUnkSceneNode2, 0, 0, 0, 0, MODEL_WHITE,
                                      0, 0, 0, 0);
    s_spPrisonPlayer = FUN_004af680(g_pUnkSceneNode2, "jailed_pc.kfm", 0, 0, 0, 0, MODEL_WHITE, 1, 0, 0, 0, 0);
    s_spPrisonRoom = new SceneModel("jail_scene.nif", SCENE_MODEL_FLAGS, g_battleModelParent, 0, 0, 0, 0, MODEL_WHITE,
                                    0, 0, 0, 0);
    s_spPrisonRat = new SceneModel("jail_rat.kfm", SCENE_MODEL_FLAGS, g_pUnkSceneNode2, 0, 0, 0, 0, MODEL_WHITE, 0, 0,
                                   0, 0);
    s_spPrisonLetterbox = CreateLetterbox();
    s_prisonRatIdleUntilMs = (rand() % 15 + 15) * 1000 - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
    // GetRoot waits for the background load.
    s_spPrisonCamera->GetRoot();
    if (s_spPrisonCamera == NULL) {
        PopCamera();
    } else {
        FUN_004ae5b0(s_spPrisonCamera, "Camera All");
    }
    s_spPrisonRoom->GetRoot();
    s_spPrisonRoom->SetLitNode(g_pUnkSceneNode2);
    s_spPrisonRoom->GetRoot()->Update(0.0f, true);
    NiPoint3 shadowPoint;
    FUN_004c1000(s_spPrisonRoom, "shadow_01", &shadowPoint);
    s_spPrisonRoom->m_shadowPoint = shadowPoint;
    s_spPrisonPlayer->m_shadowPoint = shadowPoint;
    SetCameraNearFar(g_pCamera, 0.1f, 100000.0f);
    s_spPrisonRat->GetRoot();
    FUN_004890c0(&g_musicSound);
    UnkPlaySound1(&g_musicSound, -1, -1, SOUND_PRISON, -1, -1, -1.0f);
}

void EndPrisonScene()
{
    if (!s_bPrisonSceneUp) {
        return;
    }
    s_bPrisonSceneUp = false;
    s_spPrisonRoom->ClearLitNode(g_pUnkSceneNode2);
    PopScreenState();
    SetBackgroundColor(s_prisonSavedBackground);
    PopCamera();
    s_prisonSceneMs = 0;
    s_spPrisonPlayer = NULL;
    s_spPrisonCamera = NULL;
    s_spPrisonRoom = NULL;
    s_spPrisonLetterbox = NULL;
    s_spPrisonRat = NULL;
    RestoreWorldLights();
    FUN_00488e50(SOUND_SCENE_AMBIENT, 1.0f);
    FUN_00489130(&g_musicSound);
}

void PlayPrisonIntro()
{
    int timeMs = 0;
    int durationMs = (int)(s_spPrisonCamera->GetAnimationDuration(PRISON_CAMERA_INTRO) * 1000.0f);
    int startMs = (int)(g_currentScaledInputLogTimeSecs * 1000.0f);
    if (durationMs > 0) {
        do {
            PostSceneSound(SOUND_SCENE_AMBIENT);
            int key = GetRawInput(NULL);
            if (key == VK_ESCAPE || key == VK_SPACE || key == VK_RETURN || MOUSE_MODE != 0 || g_bQuitting) {
                return;
            }
            s_spPrisonRoom->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, 0, timeMs);
            s_spPrisonPlayer->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, 0, s_prisonSceneMs);
            PoseSceneCamera(s_spPrisonCamera, PRISON_CAMERA_INTRO, timeMs);
            DrawLetterbox(s_spPrisonLetterbox);
            FUN_004d0cd0(0, 0.0f, 0);
            Sleep(5);
            int nowMs = -startMs - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
            s_prisonSceneMs += nowMs - timeMs;
            timeMs = nowMs;
        } while (timeMs < durationMs);
    }
}

void DrawPrisonScene()
{
    PostSceneSound(SOUND_SCENE_AMBIENT);
    int elapsedMs = -s_prisonLastFrameMs - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
    s_prisonRatMs += elapsedMs;
    if (s_prisonLastFrameMs != 0) {
        s_prisonSceneMs += elapsedMs;
    }
    s_prisonLastFrameMs = (int)(g_currentScaledInputLogTimeSecs * 1000.0f);
    switch (s_prisonRatAnimation) {
    case PRISON_RAT_HIDDEN:
        if (s_prisonLastFrameMs >= s_prisonRatIdleUntilMs) {
            s_prisonRatAnimation = PRISON_RAT_OUT;
            s_prisonRatMs = 0;
        }
        break;
    case PRISON_RAT_OUT:
        if (s_prisonRatMs >= s_spPrisonRat->GetAnimationKeyTimeMs(s_prisonRatAnimation, NULL)) {
            s_prisonRatAnimation = rand() % 2 + 1;
            s_prisonRatMs = 0;
        }
        break;
    case 1:
    case 2:
        if (s_prisonRatMs >= s_spPrisonRat->GetAnimationKeyTimeMs(s_prisonRatAnimation, NULL)) {
            s_prisonRatAnimation = rand() % 3 + 1;
            s_prisonRatMs = 0;
        }
        break;
    case PRISON_RAT_GONE:
        if (s_prisonRatMs >= s_spPrisonRat->GetAnimationKeyTimeMs(s_prisonRatAnimation, NULL)) {
            s_prisonRatAnimation = PRISON_RAT_HIDDEN;
            s_prisonRatIdleUntilMs = (rand() % 15 + 15) * 1000 - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
        }
        break;
    }
    s_spPrisonRoom->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, 0, s_prisonSceneMs);
    s_spPrisonPlayer->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, 0, s_prisonSceneMs);
    if (s_prisonRatAnimation != PRISON_RAT_HIDDEN) {
        FUN_004bbc10(s_spPrisonRat, 0, 0, 0, 0, 0, 0, s_prisonRatAnimation, s_prisonRatMs, 100);
    }
    if (g_gameFlags & GF_UnkTimePassingRapidly) {
        DrawLetterbox(s_spPrisonLetterbox);
    }
    PoseSceneCamera(s_spPrisonCamera, PRISON_CAMERA_HOLD, s_prisonSceneMs);
}

static __forceinline int ShowPrisonMessage()
{
    return UnkShowMsgOrAskPlayer(32, 32, "", 0, (unsigned long)-1, (void*)DrawPrisonScene, NULL, -1, 0, 0);
}

static __forceinline void PassPrisonMonth()
{
    g_elapsedGameTicks += TICKS_PER_MONTH;
    OnNewMonth();
    UnkPlaySound1(NULL, -1, -1, SOUND_MONTH_PASSES, -1, -1, -1.0f);
    g_struct1.SetText("@MONTH @NUM\n", g_elapsedGameTicks / TICKS_PER_MONTH % MONTHS_PER_YEAR,
                      g_elapsedYears + g_eraStartYear);
    UnkShowMsgOrAskPlayer(g_windowWidth2 / 16, g_windowHeight2 / 16, "", 0, 1000, (void*)DrawPrisonScene, NULL, -1, 0,
                          0);
}

// The player's head in rags, for his age.
static __forceinline void DressPrisonerInRags()
{
    String head;
    string_format(&head, "Player_head_%s_rags.dds", s_agingCodes[g_player.aging]);
    FUN_004bf760(s_spPrisonPlayer->GetRoot(), 0, "player_head_yng.dds", head.m_chars);
}

void SpendTimeInPrison(int cityIndex)
{
    if (g_bQuitting) {
        return;
    }
    {
        WaitCursor waitCursor;
        BeginPrisonScene();
        PlayPrisonIntro();
    }
    if (g_strBuffer[0] != '\0') {
        ShowPrisonMessage();
    }
    AddLogEvent(LE_PlayerMaroonedOrImprisoned, cityIndex, 0, 0);
    FUN_0046b790(MAROON_TIME_UNK);
    FUN_0045c070(cityIndex);
    if (g_gameFlags & GF_InLandingParty) {
        PopScreenState();
    }
    int nation = g_cityStats[cityIndex].nation;
    int bribe = g_player.favorWithNations[nation] * PRISON_BRIBE_PER_DISFAVOR;
    if (bribe < PRISON_BRIBE_MIN) {
        bribe = PRISON_BRIBE_MIN;
    }
    if (g_difficulty == 0 && bribe > g_player.stock[GT_Gold] && g_player.stock[GT_Gold] >= 100) {
        bribe = g_player.stock[GT_Gold] / 100 * 100;
    }
    if (g_player.stock[GT_Gold] >= bribe) {
        g_struct1.SetText("A greedy guard offers to let you escape in exchange for a bribe of @NUM gold pieces.\n"
                          " I'll pay.\n I'll stay.\n",
                          bribe);
        WordWrap(32, 0);
        if (ShowPrisonMessage() == 0) {
            EndPrisonScene();
            g_player.stock[GT_Gold] -= bribe;
            return;
        }
    }
    if (rand() % 2 < g_player.specialItems[IT_Lockpicks]) {
        if (g_player.specialItems[IT_Lockpicks] == 1) {
            g_struct1.SetText(
                "As soon as the guard falls asleep you pick the lock of your cell with your handy @PROP1. ",
                IT_Lockpicks);
        }
        if (g_player.specialItems[IT_Lockpicks] == 2) {
            g_struct1.SetText(
                "As soon as the guard falls asleep you pick the lock of your cell with your handy @PROP2. ",
                IT_Lockpicks);
        }
        g_struct1.AppendText("Quietly avoiding the town guards, you attempt to sneak out of town!\n");
        WordWrap(32, 0);
        ShowPrisonMessage();
        EndPrisonScene();
        if (SneakAroundTown(cityIndex, (eNation)g_cityStats[cityIndex].nation, 0, 1)) {
            g_bOutOfPrison = 1;
            return;
        }
        BeginPrisonScene();
        ShowPrisonMessage();
    }

    g_gameFlags |= GF_UnkTimePassingRapidly;
    for (int month = 0; month < rand() % 3 + 3; month++) {
        PassPrisonMonth();
    }
    g_gameFlags &= ~GF_UnkTimePassingRapidly;
    g_struct1.SetText("The months pass slowly in @CITYNAME prison. ", g_cityNames[cityIndex]);
    g_struct1.AppendText("Late one night you manage to pry loose the bars of your prison window. ");
    g_struct1.AppendText(
        "By avoiding the town guards, you may be able to sneak out of town!\n Sounds dangerous.\n I'll try it.\n");
    WordWrap(32, 0);
    int deserting = g_player.crew / 2;
    g_player.crew -= deserting > 0 ? rand() % deserting : 0;
    if (ShowPrisonMessage() == 1) {
        EndPrisonScene();
        if (SneakAroundTown(cityIndex, (eNation)g_cityStats[cityIndex].nation, 0, 1)) {
            g_bOutOfPrison = 1;
            goto out;
        }
        BeginPrisonScene();
        DressPrisonerInRags();
        ShowPrisonMessage();
    } else {
        DressPrisonerInRags();
    }

    g_gameFlags |= GF_UnkTimePassingRapidly;
    for (int month = 0; month < rand() % 6 + 6; month++) {
        PassPrisonMonth();
    }
    g_gameFlags &= ~GF_UnkTimePassingRapidly;
    g_struct1.SetText(
        "The months pass even more slowly in @CITYNAME prison, but finally your sentence is completed. ",
        g_cityNames[cityIndex]);
    g_struct1.AppendText("Many of your old crew are still in town and you head off for further adventures!\n");
    WordWrap(44, 0);
    ShowPrisonMessage();
    deserting = g_player.crew / 2;
    g_player.crew -= deserting > 0 ? rand() % deserting : 0;
out:
    if (g_player.crew < PRISON_MIN_CREW) {
        g_player.crew = PRISON_MIN_CREW;
    }
    UpdateCrewAndCargoAllocation(0, 1);
    EndPrisonScene();
    g_framesToSkip = 1;
}

void PlayFoundPersonAnimationAndUpdateState(int relative, int daughterCity, bool bOfferLostCityMap)
{
    bool man = relative == LR_Grandfather || relative == LR_Uncle;
    FUN_00488ed0(1.0f);
    FUN_004a2080(man + MUSIC_FOUND_WOMAN, -1, -1, -1);
    WaitCursor waitCursor;
    SceneModelPtr spLetterbox = CreateLetterbox();
    PushWorldLightsOff();
    g_bUnkSceneLightsAttached = 1;
    SceneModelPtr spRoom = new SceneModel("lost_rel_room.nif", SCENE_MODEL_FLAGS, g_battleModelParent, 0, 0, 0, 0,
                                          MODEL_WHITE, 0, 0, 0, 0);
    SceneModelPtr spDoor = new SceneModel("lost_rel_door.kfm", SCENE_MODEL_FLAGS, g_battleModelParent, 0, 0, 0, 0,
                                          MODEL_WHITE, 0, 0, 0, 0);
    SceneModelPtr spPlayer;
    SceneModelPtr spRelative;
    SceneModelPtr spCamera;
    if (man) {
        spCamera = new SceneModel("lost_rel_cam_men.kfm", SCENE_MODEL_FLAGS, g_pUnkSceneNode2, 0, 0, 0, 0, MODEL_WHITE,
                                  0, 0, 0, 0);
    } else {
        spCamera = new SceneModel("lost_rel_cam_sis.kfm", SCENE_MODEL_FLAGS, g_pUnkSceneNode2, 0, 0, 0, 0, MODEL_WHITE,
                                  0, 0, 0, 0);
    }
    if (relative < LR_COUNT) {
        spPlayer = FUN_004af680(g_pUnkSceneNode2, s_lostRelativeModels[relative].player, 0, 0, 0, 0, MODEL_WHITE, 1, 0,
                                0, 0, 0);
        spRelative = new SceneModel(s_lostRelativeModels[relative].relative, SCENE_MODEL_FLAGS, g_pUnkSceneNode2, 0, 0,
                                    0, 0, MODEL_WHITE, 0, 0, 0, 0);
    } else {
        const char* looks[3] = { "plain", "attractive", "beautiful" };
        String path;
        string_format(&path, "pc_lost_daughter_%s_%d.kfm", looks[g_cities[daughterCity].daughterBeauty & 3],
                      (daughterCity & 1) + 1);
        spPlayer = FUN_004af680(g_pUnkSceneNode2, path.m_chars, 0, 0, 0, 0, MODEL_WHITE, 1, 0, 0, 0, 0);
        spRelative = FUN_00482ca0(daughterCity, (daughterCity & 1) + 1, g_cities[daughterCity].daughterBeauty & 3, 3);
    }
    spRoom->SetUnk8000(true);
    spDoor->SetUnk8000(true);
    spPlayer->SetUnk8000(true);
    spRelative->SetUnk8000(true);
    int captionMs = 0;
    if (g_strBuffer[0] != '\0') {
        captionMs = SCENE_CAPTION_DELAY_MS - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
    }
    PushScreenState(SCREEN_ID_FOUND_RELATIVE);
    if (spCamera == NULL) {
        PopCamera();
    } else {
        FUN_004ae5b0(spCamera, "Camera All");
    }
    SetCameraNearFar(g_pCamera, 0.1f, 100000.0f);
    spRoom->GetRoot();
    spRoom->SetLitNode(g_pUnkSceneNode2);
    spRoom->SetLitNode(g_pUnkSceneNode3);
    spRoom->SetLitNode(g_battleModelParent);
    spRelative->GetRoot();
    spRoom->GetRoot()->Update(0.0f, true);
    NiPoint3 shadowPoint;
    FUN_004c1000(spRoom, "shadow_01", &shadowPoint);
    spRoom->m_shadowPoint = shadowPoint;
    spDoor->m_shadowPoint = shadowPoint;
    spRelative->m_shadowPoint = shadowPoint;
    spPlayer->m_shadowPoint = shadowPoint;
    FUN_004a21c0();
    for (int animation = FOUND_ANIM_FIRST; animation < FOUND_ANIM_END; animation++) {
        int timeMs = 0;
        int durationMs = (int)(spCamera->GetAnimationDuration(animation) * 1000.0f);
        int startMs = (int)(g_currentScaledInputLogTimeSecs * 1000.0f);
        if (durationMs > 0) {
            do {
                int key = GetRawInput(NULL);
                if (key == VK_ESCAPE || key == VK_SPACE || key == VK_RETURN || MOUSE_MODE != 0 || g_bQuitting) {
                    if (g_bMusicPlaying) {
                        FUN_00489130(&g_musicSound);
                        g_bMusicPlaying = false;
                    }
                    animation = FOUND_ANIM_END;
                    break;
                }
                spRoom->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, 0, timeMs);
                spPlayer->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, animation, timeMs);
                spDoor->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, animation, timeMs);
                spRelative->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, animation, timeMs);
                PoseSceneCamera(spCamera, animation, timeMs);
                DrawLetterbox(spLetterbox);
                if (captionMs != 0 && captionMs <= (int)(g_currentScaledInputLogTimeSecs * 1000.0f)) {
                    DrawLetterboxCaption(g_strBuffer);
                }
                FUN_004d0cd0(0, 0.0f, 0);
                Sleep(5);
                timeMs = -startMs - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
            } while (timeMs < durationMs);
        }
    }

    if (bOfferLostCityMap) {
        g_struct1.AppendText((g_player.nRelativesFound & 1) ? "'I have an amazing story to tell you.' he says. "
                                                           : "'I have an amazing story to tell you.' she says. ");
        bool giveMapPiece = false;
        if (FindMission(BMT_VillainRoaming, MT_DefeatMontalban) > 0 || (g_gameFlags & GF_DefeatedMontalban)) {
            if (g_player.nLostCitiesFound < 4) {
                g_struct1.AppendText("'While held captive I managed to obtain this piece of a map to the legendary lost "
                                     "city of the @LOSTCITY! ",
                                     g_player.nLostCitiesFound);
                g_struct1.AppendText("I will trust this map to you for safekeeping.'\n");
                UnkDisplayMessage1(MESSAGE_WIDTH);
                giveMapPiece = true;
            } else {
                g_struct1.AppendText("'Well, maybe some other time.'\n");
            }
        } else {
            GiveMontalbanMission(1);
            UnkDisplayMessage1(MESSAGE_WIDTH);
        }
        int raymondo = FindMission(BMT_VillainRoaming, MT_DefeatRaymondo);
        if (raymondo > 0) {
            HandleMissionOutcome(raymondo, MS_Canceled);
        }
        UnkShowMsgOrAskPlayer(g_windowWidth2 / 16, g_windowHeight2 / 8, "SNAP", 0, (unsigned long)-1, NULL, NULL, -1, 0,
                              0);
        AddLogEvent(LE_PlayerRescuedRelative, g_player.nRelativesFound, 0, 0);
        g_player.nRelativesFound++;
        if (giveMapPiece) {
            GiveMapPiece(MQ_LostCity, g_mapQuests[MQ_LostRelative].xPosLo, g_mapQuests[MQ_LostRelative].yPosLo, 1, 0);
        }
    }
    spRoom->ClearLitNode(g_pUnkSceneNode3);
    spRoom->ClearLitNode(g_pUnkSceneNode2);
    spRoom->ClearLitNode(g_battleModelParent);
    PopWorldLights();
    g_bUnkSceneLightsAttached = 1;
    PopCamera();
    PopScreenState();
}

void PlayTreasureDigScene()
{
    if (g_bQuitting) {
        return;
    }
    FUN_00488ed0(1.0f);
    FUN_004a2080(MUSIC_TREASURE_DIG, -1, -1, -1);
    WaitCursor waitCursor;
    SceneModelPtr spCamera;
    SceneModelPtr spPlayer;
    SceneModelPtr spCrew[DIG_CREW_COUNT];
    SceneModelPtr spChest;
    SceneModelPtr spBackground;
    spCamera = new SceneModel("hid_treas_cam.kfm", DIG_MODEL_FLAGS, g_pUnkSceneNode2, 0, 0, 0, 0, MODEL_WHITE, 0, 0, 0,
                              0);
    spPlayer = FUN_004af680(g_pUnkSceneNode2, "pc_hid_treas.kfm", 0, 0, 0, 0, MODEL_WHITE, 0, 0, 0, 0, 0);
    spChest = new SceneModel("hid_treas_chest.kfm", DIG_MODEL_FLAGS, g_pUnkSceneNode2, 0, 0, 0, 0, MODEL_WHITE, 0, 0,
                             0, 0);
    spCrew[0] = FUN_00481560(DIG_CREW_KIND, 0, (unsigned int)-1, NULL, NULL, NULL, -1, g_pUnkSceneNode2);
    spCrew[1] = FUN_00481560(DIG_CREW_KIND, 1, (unsigned int)-1, NULL, NULL, NULL, -1, g_pUnkSceneNode2);
    spCrew[2] = FUN_00481560(DIG_CREW_KIND, 2, (unsigned int)-1, NULL, NULL, NULL, -1, g_pUnkSceneNode2);
    spCrew[3] = FUN_00481560(DIG_CREW_KIND, 3, (unsigned int)-1, NULL, NULL, NULL, -1, g_pUnkSceneNode2);
    spCrew[4] = FUN_00481560(DIG_CREW_KIND, 4, (unsigned int)-1, NULL, NULL, NULL, -1, g_pUnkSceneNode2);
    spBackground = new SceneModel("reward_dig_background.nif", DIG_MODEL_FLAGS, g_battleModelParent, 0, 0, 0, 0,
                                  MODEL_WHITE, 0, 0, 0, 0);
    if (spCamera == NULL) {
        PopCamera();
    } else {
        FUN_004ae5b0(spCamera, "Camera All");
    }
    SetCameraNearFar(g_pCamera, 1.0f, 50000.0f);
    SceneModelPtr spLetterbox = CreateLetterbox();
    spBackground->SetLitNode(g_pUnkSceneNode2);
    PushWorldLightsOff();
    g_bUnkSceneLightsAttached = 1;
    PushScreenState(SCREEN_ID_TREASURE_DIG);
    int captionMs = 0;
    if (g_strBuffer[0] != '\0') {
        captionMs = SCENE_CAPTION_DELAY_MS - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
    }
    FUN_004a21c0();
    for (int animation = DIG_ANIM_FIRST; animation < DIG_ANIM_END; animation++) {
        int timeMs = 0;
        int durationMs = (int)(spCamera->GetAnimationDuration(animation) * 1000.0f);
        int startMs = (int)(g_currentScaledInputLogTimeSecs * 1000.0f);
        if (durationMs > 0) {
            do {
                int key = GetRawInput(NULL);
                if (key == VK_ESCAPE || key == VK_SPACE || key == VK_RETURN || MOUSE_MODE != 0 || g_bQuitting) {
                    if (g_bMusicPlaying) {
                        FUN_00489130(&g_musicSound);
                        g_bMusicPlaying = false;
                    }
                    animation = DIG_ANIM_END;
                    break;
                }
                FUN_004bed70(spBackground, animation - DIG_ANIM_TEXTURE_SET_BASE);
                spBackground->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, animation, timeMs);
                if (spPlayer->GetAnimation(animation) != NULL) {
                    spPlayer->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, animation, timeMs);
                }
                if (spChest->GetAnimation(animation) != NULL) {
                    spChest->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, animation, timeMs);
                }
                for (int i = 0; i < DIG_CREW_COUNT; i++) {
                    spCrew[i]->Draw(0, 0, 0, MakeEulerRotation(0.0f, 0.0f, 0.0f), 100, animation, timeMs);
                }
                PoseSceneCamera(spCamera, animation, timeMs);
                DrawLetterbox(spLetterbox);
                if (captionMs != 0 && captionMs <= (int)(g_currentScaledInputLogTimeSecs * 1000.0f)) {
                    DrawLetterboxCaption(g_strBuffer);
                }
                FUN_004d0cd0(0, 0.0f, 0);
                Sleep(5);
                timeMs = -startMs - (int)(g_currentScaledInputLogTimeSecs * -1000.0f);
            } while (timeMs < durationMs);
        }
    }
    PopScreenState();
    spBackground->ClearLitNode(g_pUnkSceneNode2);
    PopWorldLights();
    g_bUnkSceneLightsAttached = 1;
    PopCamera();
}
