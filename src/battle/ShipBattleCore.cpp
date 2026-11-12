#include "battle/ShipBattleCore.h"

#include <NiAVObject.h>
#include <NiNode.h>
#include <NiPoint3.h>
#include <stdlib.h>
#include <string.h>

#include "audio/AudioEmitters.h"
#include "audio/AudioManager.h"
#include "battle/BattleCannon.h"
#include "battle/BattleReset.h"
#include "battle/BattleSetup.h"
#include "battle/BattleShipMotion.h"
#include "core/TextFormat.h"
#include "duel/Duel.h"
#include "game/CrewAllocation.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "menu/PauseMenu.h"
#include "platform/MovieAndGamepad.h"
#include "quest/VillainQuests.h"
#include "render/BackgroundObjects.h"
#include "render/CameraOrbit.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/SceneLighting.h"
#include "render/ShipModelParts.h"
#include "render/ShipModelSetup.h"
#include "render/Sky.h"
#include "render/TimedEffects.h"
#include "render/Wake.h"
#include "render/Water.h"
#include "sailing/SailingHudText.h"
#include "sailing/ShipWakeFx.h"
#include "scene/PlunderScene.h"
#include "scene/TownScenery.h"
#include "terrain/LandscapeConfig.h"
#include "town/TownScene.h"
#include "ui/Fonts.h"
#include "ui/MapScreen.h"
#include "ui/MessageBox.h"

// Angles are the full circle in 2^32.
static const int s_battleQuarterTurn = 0x40000000;
static const int s_battleHalfTurn = (int)0x80000000;
static const int s_battleFiveDegrees = 0x38e38e3;
static const double s_battleDegreesToAngle = 4294967296.0 / 360.0;

// The simulator's battle is fought off this city.
static const int s_simulatorCity = 26;

// The battle's sounds (UnkPlaySound1 / UnkAudio1 ids).
enum {
    BSND_BallSplash = 41,
    BSND_DebrisSplash = 42,
    BSND_SailHit = 43,
    BSND_CrewmanRescued = 44,
    BSND_FullSails = 53,
    BSND_BattleSails = 54,
    BSND_HullHit = 40,
    BSND_HullHitIron = 65,
    BSND_PlunderPicked = 67,
    BSND_EnemyTaken = 74,
    BSND_ShipsCollide = 75,
    BSND_Reloaded = 77,
    BSND_ShipWrecked = 78,
    BSND_ShipSinking = 79,
    BSND_RoundShot = 80,
    BSND_ChainShot = 81,
    BSND_GrapeShot = 82,
};

// The battle's inputs (GetInput("Battle")): keys, the commands the gamepad buttons are turned into, the buttons.
enum {
    BIN_PrevShot = 0x0d,
    BIN_Escape = 0x1b,
    BIN_Fire = 0x20,
    BIN_ZoomIn = 0x2b,
    BIN_ZoomOut = 0x2d,
    BIN_Sails = 0x2f,
    BIN_ZoomInAlt = 0x3d,
    BIN_Pause = 0x50,
    BIN_PrevShotAlt = 0x51,
    BIN_ChainShot = 0x63,
    BIN_GrapeShot = 0x67,
    BIN_Keypad = 0x68,
    BIN_NextShot = 0x71,
    BIN_RoundShot = 0x72,
    BIN_View = 0x76,
    BIN_CmdFire = 0x10c,
    BIN_CmdPause = 0x113,
    BIN_CmdView = 0x121,
    BIN_CmdRoundShot = 0x122,
    BIN_CmdGrapeShot = 0x123,
    BIN_CmdChainShot = 0x124,
    BIN_CmdFullSails = 0x126,
    BIN_CmdBattleSails = 0x128,
    BIN_PadFirst = 0x2c8,
    BIN_PadKeypadOff = 0x2d2,
    BIN_PadKeypadOn = 0x2d3,
    BIN_PadLast = 0x2d4,
};

// selectedShotType 3 has no cannons to fire.
static const int s_noShot = 3;
static const int s_finePowderBit = 6;
// The boarding: frames of the ships locked together before the crews meet, and the fade to black over them.
static const int s_boardingFrames = 30;
static const int s_boardingFadeFrames = 27;
// Hull damage at which a ship burns, is wrecked, burns down and has sunk.
static const int s_burningDamage = 25;
static const int s_wreckedDamage = 100;
static const int s_wakeDamageLimit = 200;
static const int s_sunkDamage = 2000;
// A cannonball can hit a ship while its progress is below this (and not below 0).
static const int s_ballHitWindow = 20;
static const int s_englishFirst = 6;
static const int s_englishLast = 11;

// Battle coordinates (hundredths) to the scene's.
static __forceinline int SceneX(int battleX)
{
    return battleX / 100 / 4 + g_unkPlayerXMed;
}

static __forceinline int SceneY(int battleY)
{
    return battleY / 100 / 4 + g_unkPlayerYMed;
}

// The size in percent the ship's models are drawn at: larger by tier.
static __forceinline int ShipModelSize(int shipType)
{
    return (shipType / SHIP_KINDS * 7 + 75) / 4;
}

static __forceinline void RumblePad(float from, float to, unsigned int durationMs)
{
    GamepadRumbleRamp& ramp = g_rumbleRamps[0];
    ramp.fromLeft = from;
    ramp.fromRight = from;
    ramp.toLeft = to;
    ramp.toRight = to;
    ramp.durationMs = durationMs;
    ramp.startMs = g_currentScaledInputLogTimeMs;
    ramp.active = true;
}

// The light of the plunder scene by the time of day (hhmm): 0 by day, 1 in the evening, 2 at night.
static __forceinline int PlunderSceneLight()
{
    if (g_timeOfDay >= 1000 && g_timeOfDay < 1500) {
        return 0;
    }
    if (g_timeOfDay >= 1500 && g_timeOfDay < 2030) {
        return 1;
    }
    return 2;
}

static __forceinline void SelectShot(int shotType, int sound)
{
    g_battleShips[0].selectedShotType = shotType;
    UnkPlaySound1(0, -1, -1, sound, -1, -1, -1.0f);
}

int DoShipBattleCore(int forReal)
{
    g_cameraTargetX = 16000;
    g_cameraTargetY = 16000;
    g_cameraFocusYMed = 16000;
    g_unkBattleCameraSetting = 128;
    g_unkDistToTargetInShipBattle = 128;
    g_bBattleActive = 1;
    g_cameraFocusXMed = 17000;
    HCURSOR waitCursor = g_hWaitCursor;
    if (waitCursor == NULL) {
        waitCursor = LoadCursorA(NULL, IDC_WAIT);
    }
    HCURSOR oldCursor = GetCursor();
    SetCursor(waitCursor);
    g_bRealShipBattle = forReal;
    if (!forReal) {
        g_windFromHeading = s_battleQuarterTurn;
        SetCursor(oldCursor);
        g_struct1.SetText("Pirates!! Console Ship Battle");
        g_unkDisplayedMessage = 150;
        DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2, g_windowHeight2 / 2, g_unkDisplayedMessage, -1,
                    HUD_ALIGN_CENTRED, -1, 0);
        int y = g_windowHeight2 / 2 + 32;
        g_struct1.SetText("Use L/R arrows to steer ship.");
        DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2, y, g_unkDisplayedMessage, -1, HUD_ALIGN_CENTRED, -1, 0);
        y += 16;
        g_struct1.SetText("Use U/D arrows for full/battle sails.");
        DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2, y, g_unkDisplayedMessage, -1, HUD_ALIGN_CENTRED, -1, 0);
        y += 16;
        g_struct1.SetText("Press 'space' to fire cannon.");
        DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2, y, g_unkDisplayedMessage, -1, HUD_ALIGN_CENTRED, -1, 0);
        y += 16;
        g_struct1.SetText("Wind is steady from the East.");
        DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2, y, g_unkDisplayedMessage, -1, HUD_ALIGN_CENTRED, -1, 0);
        y += 16;
        g_struct1.SetText("(right to left)");
        DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2, y, g_unkDisplayedMessage, -1, HUD_ALIGN_CENTRED, -1, 0);
        FUN_004d0cd0(0, 0.0f, 0);
        WaitForKey((unsigned int)-1);
        g_struct1.SetText(
            "Pirates!! Ship Battle Simulator.\nSelect Difficulty...\n Argh!\n Aaargh!!\n Aaaaaaaaaargh!\n");
        g_difficulty = 0;
        g_difficulty = UnkShowMsgOrAskPlayer(g_windowWidth2 / 4, g_windowHeight2 / 2, "outrun.pcx", 0, (unsigned long)-1,
                                             NULL, NULL, -1, 0, 0);
        if (g_difficulty == -1) {
            SetCursor(oldCursor);
            return 1;
        }
        g_pWater->Show();
        g_cameraFocusXMed = (g_cityStats[s_simulatorCity].xPosLo + 1) * 1000;
        g_cameraFocusYMed = (g_cityStats[s_simulatorCity].yPosLo - 4) * 1000;
        g_unkBattleCameraSetting = 128;
        g_unkDistToTargetInShipBattle = 128;
        g_battleShips[0].nation = NAT_Pirate;
        g_unkBattleCoordY = g_cameraFocusYMed;
        g_unkBattleCoordX = g_cameraFocusXMed;
        g_unkPlayerYMed = g_cameraFocusYMed;
        g_unkPlayerXMed = g_cameraFocusXMed;
    }

    int result;
    for (;;) {
        SceneModelPtr spBoardingFade;
        SetCursor(waitCursor);
        g_crewRescued = 0;
        g_boardingCounter = 0;
        FUN_00480a80();
        g_battleEndCode = BEC_Running;
        g_battleFrame = rand() % 1600;
        g_unkBattleTicks = -500;
        g_battleCloudY = g_cameraFocusYMed;
        g_battleCloudX = g_cameraFocusXMed;
        int startHeading = (rand() % 91 * s_battleFiveDegrees + 0x60000019) / 5;
        memset(g_cannonBalls, 0, sizeof(g_cannonBalls));
        memset(g_debris, 0, sizeof(g_debris));
        memset(g_battleEffects, 0, sizeof(g_battleEffects));
        if (!forReal) {
            battleShip& player = g_battleShips[0];
            battleShip& enemy = g_battleShips[BATTLE_SIDE_SLOTS];
            memset(g_battleShips, 0, sizeof(g_battleShips));
            player.upgrades = (eShipUpgrades)(player.upgrades | SU_ChainShot | SU_GrapeShot);
            player.flags = (eBattleShipFlags)(player.flags | BSF_InBattle);
            player.type = 1;
            player.xPos = 0;
            player.yPos = 0;
            player.heading = startHeading;
            player.speed = 300;
            player.tilt = 0;
            player.cannonsLoaded = 12;
            player.cannons = 12;
            player.hullDamage = 0;
            player.sailDamage = 0;
            player.maneuverability = 4;
            player.crewCount = 42;
            player.crewCount += rand() % 42;
            player.yPos *= 100;
            enemy.maneuverability = 2;
            player.xPos *= 100;
            g_cameraTargetX = player.xPos / 100;
            g_cameraTargetY = player.yPos / 100;
            g_cameraFocusYMed = g_cameraTargetY;
            g_cameraFocusXMed = g_cameraTargetX;
            enemy.nation = (eNation)(rand() % 4);
            int crew;
            switch (rand() % 5) {
                case 0:
                    enemy.type = 4;
                    enemy.cannonsLoaded = 8;
                    enemy.cannons = 8;
                    enemy.maneuverability = 1;
                    crew = 32;
                    break;
                case 1:
                    enemy.type = 0;
                    enemy.cannonsLoaded = 8;
                    enemy.cannons = 8;
                    enemy.maneuverability = 2;
                    crew = 48;
                    break;
                case 2:
                    enemy.type = 11;
                    enemy.cannonsLoaded = 12;
                    enemy.cannons = 12;
                    enemy.maneuverability = 3;
                    crew = 64;
                    break;
                case 3:
                case 4:
                    enemy.type = 7;
                    enemy.cannonsLoaded = 16;
                    enemy.cannons = 16;
                    enemy.maneuverability = 4;
                    crew = 96;
                    break;
                default:
                    crew = enemy.crewCount;
                    break;
            }
            enemy.xPos = SafeGetAxisAlignedDistance(startHeading, 6000);
            enemy.yPos = SafeGetAxisAlignedDistance(startHeading + s_battleQuarterTurn, 6000);
            enemy.flags = (eBattleShipFlags)(enemy.flags | BSF_InBattle);
            crew = (g_difficulty + 2) * crew / 3;
            enemy.heading = startHeading - s_battleHalfTurn;
            enemy.speed = 200;
            enemy.tilt = 0;
            enemy.sailDamage = 0;
            enemy.hullDamage = 0;
            enemy.crewCount = crew;
            int extraCrew = rand1(crew);
            enemy.xPos *= 100;
            enemy.crewCount += extraCrew;
            enemy.yPos *= 100;
            enemy.cannons += g_difficulty * 2;
        }

        for (int side = 0; side < BATTLE_SIDES; side++) {
            for (int slot = 0; slot < BATTLE_MODEL_SLOTS; slot++) {
                battleShip& ship = g_battleShips[side * BATTLE_SIDE_SLOTS + slot];
                if (ship.flags & BSF_InBattle) {
                    for (int i = 0; i < WAKE_LENGTH; i++) {
                        ship.field_340[i] = ship.heading;
                        ship.field_70[i] =
                            (SafeGetAxisAlignedDistance(ship.heading, ship.speed * 10 / 8) + ship.xPos) / 100 / 4 +
                            g_unkPlayerXMed;
                        ship.field_1D8[i] =
                            (SafeGetAxisAlignedDistance(ship.heading + s_battleQuarterTurn, ship.speed * 10 / 8) +
                             ship.yPos) / 100 / 4 + g_unkPlayerYMed;
                    }
                    if (side != 0) {
                        BattleShipSailChange(ship) = 100;
                    }
                }
            }
        }
        g_sinkingSmokeModel = new SceneModel("fx_burning_smoke_sinking.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0,
                                             0xffffffff, 0, 0, 0, 0);
        g_sinkingSmokeModel->m_duration = -1.0f;
        for (int side = 0; side < BATTLE_SIDES; side++) {
            for (int slot = 0; slot < BATTLE_MODEL_SLOTS; slot++) {
                battleShip& ship = g_battleShips[side * BATTLE_SIDE_SLOTS + slot];
                g_battleSmokeModels[side][slot][0] = g_burningSmokeModels[0].Clone(0);
                g_battleSmokeModels[side][slot][1] = g_burningSmokeModels[1].Clone(0);
                g_battleSmokeModels[side][slot][2] = g_burningSmokeModels[2].Clone(0);
                g_sinkingSmokeTimes[side][slot] = 3.3333f;
                if (ship.flags & BSF_InBattle) {
                    g_battleHullModels[side][slot] = g_shipTypeModels[ship.type % SHIP_KINDS].Clone(0);
                    g_battleDeckModels[side][slot] = g_shipBattleModels[ship.type % SHIP_KINDS].Clone(0);
                    FUN_004bc7e0(g_battleDeckModels[side][slot], side != 0 ? g_nationCodes[ship.nation] : "pir", 0,
                                 0);
                    ShowCrewOnDeck(g_battleDeckModels[side][slot], ship.crewCount, ship.type);
                    g_battleHullModels[side][slot]->SetPennant(side == 0 || ship.maneuverability > 3 ? 100 : 0);
                    g_battleHullModels[side][slot]->SetSailDamage(ship.sailDamage);
                    g_battleHullModels[side][slot]->SetUnk4c(ship.type % SHIP_KINDS != 0);
                    g_battleHullModels[side][slot]->SetHullDamage(ship.hullDamage);
                    const char* nationCode = side != 0 ? g_nationCodes[ship.nation] : "pir";
                    int targetIndex = side != 0 ? g_unkTargetShipIndex : 0;
                    FUN_004bc7e0(g_battleHullModels[side][slot], nationCode, (char)FUN_0045a120(targetIndex),
                                 targetIndex < FLEET_SIZE);
                    if (ship.upgrades & SU_CopperPlating) {
                        g_battleHullModels[side][slot]->SetCopperPlating(1);
                    }
                    if (side != 0) {
                        const struct ship& captain = g_ships[ship.shipIndex];
                        g_strBuffer[0] = '\0';
                        if (captain.flags & SF_HasTopPirate) {
                            switch (captain.stock.topPirate.topPirateOwner) {
                                case 1:
                                    strcpy(g_strBuffer, "henrymorgan");
                                    break;
                                case 2:
                                    strcpy(g_strBuffer, "blackbeard");
                                    break;
                                case 3:
                                    strcpy(g_strBuffer, "williamkidd");
                                    break;
                                case 4:
                                    strcpy(g_strBuffer, "jeanlafitte");
                                    break;
                                case 5:
                                    strcpy(g_strBuffer, "stedebonnet");
                                    break;
                                case 6:
                                    strcpy(g_strBuffer, "l'ollonnais");
                                    break;
                                case 7:
                                    strcpy(g_strBuffer, "rocbrasiliano");
                                    break;
                                case 8:
                                    strcpy(g_strBuffer, "bartroberts");
                                    break;
                                case 9:
                                    strcpy(g_strBuffer, "jackrackham");
                                    break;
                            }
                        }
                        if (captain.flags & SF_UnkHasVillain) {
                            strcpy(g_strBuffer, "ubervillain");
                        }
                        if (g_strBuffer[0] != '\0') {
                            g_battleHullModels[side][slot]->FUN_004bc950(g_strBuffer, -1);
                        }
                    } else {
                        RefreshPlayerSkin(g_battleHullModels[side][slot]);
                    }
                    const shipType& hullType = g_shipTypes[ship.type];
                    NiPoint3 centre((float)hullType.field_28, (float)hullType.field_2C, (float)hullType.field_30);
                    NiPoint3 extents((float)hullType.field_1C, (float)hullType.field_20, (float)hullType.field_24);
                    FUN_004c1360(g_battleHullModels[side][slot], 0, 1, &extents, &centre);
                }
            }
        }
        if (!(g_battleShips[0].flags & BSF_FullSails)) {
            g_battleHullModels[0][0]->SetSailSpread(50);
        }
        g_unkBattle99ac = 0;
        g_sinkingShipType = -1;
        SetCursor(oldCursor);
        g_shipBattleOutcome = SBO_Undecided;
        g_unkBattleCoordX = -1;

        for (;;) {
            int frameStart = GetElapsedTimeMs();
            g_unkBattleCoordX = 16;
            g_unkBattleCoordY = 16;
            kRegionN = 0;
            DrawBattleButtons();
            int shipDistance = GetRoughDistanceFromComponents(g_battleShips[BATTLE_SIDE_SLOTS].xPos - g_battleShips[0].xPos,
                                                              g_battleShips[BATTLE_SIDE_SLOTS].yPos - g_battleShips[0].yPos);
            g_unkDistToTargetInShipBattle = shipDistance / 600 + 100;
            if (g_unkDistToTargetInShipBattle < 500) {
                g_unkDistToTargetInShipBattle = 500;
            } else if (g_unkDistToTargetInShipBattle > 10000) {
                g_unkDistToTargetInShipBattle = 10000;
            }
            if (g_battleShips[BATTLE_SIDE_SLOTS + 1].flags & BSF_InBattle) {
                g_unkDistToTargetInShipBattle += 100;
            }

            // The camera.
            if (g_boardingCounter != 0) {
                SetCameraNearFar(g_pCamera, 50.0f, 100000.0f);
                int alpha = g_boardingCounter * 255 / s_boardingFadeFrames;
                if (alpha >= 255) {
                    alpha = 255;
                }
                g_unkHudModelVariant += 100;
                spBoardingFade = new SceneModel(g_pInterfaceRoot, NULL, 0, 0, g_windowWidth2, g_windowHeight2,
                                                alpha << 24, 0, 0, 0, 0);
                if (spBoardingFade != NULL) {
                    kHudModel(spBoardingFade, (int)(spBoardingFade->m_width * 0.5f),
                              (int)(spBoardingFade->m_height * 0.5f), 100.0f, 0.0f);
                }
                g_unkHudModelVariant -= 100;
                OrbitCamera(SceneX(g_battleShips[0].xPos), SceneY(g_battleShips[0].yPos), 50, g_battleShips[0].heading,
                            SafeGetAxisAlignedDistance(g_battleFrame * s_battleFiveDegrees, s_battleFiveDegrees) / 2 +
                                0x71c71c7,
                            500, 0, 0x238e38e3);
            } else {
                spBoardingFade = NULL;
                if (g_gameFlags & GF_Unknown11) {
                    SetCameraNearFar(g_pCamera, 100.0f, 10000.0f);
                    int pitch =
                        SafeGetAxisAlignedDistance(g_battleFrame * s_battleFiveDegrees, s_battleFiveDegrees) / 2 + 0x71c71c7;
                    int heading = GetHeadingFromVector(g_battleShips[BATTLE_SIDE_SLOTS].xPos - g_battleShips[0].xPos,
                                                       g_battleShips[BATTLE_SIDE_SLOTS].yPos - g_battleShips[0].yPos);
                    OrbitCamera(SceneX(g_battleShips[BATTLE_SIDE_SLOTS].xPos),
                                SceneY(g_battleShips[BATTLE_SIDE_SLOTS].yPos), 20, heading - 0x6aaaaaab, pitch, 600, 0,
                                0x31c71c71);
                } else if (g_gameFlags & GF_Unknown6) {
                    SetCameraNearFar(g_pCamera, 250.0f, 25000.0f);
                    int toEnemy = GetHeadingFromVector(g_battleShips[BATTLE_SIDE_SLOTS].xPos - g_battleShips[0].xPos,
                                                       g_battleShips[BATTLE_SIDE_SLOTS].yPos - g_battleShips[0].yPos);
                    int off = toEnemy - g_battleShips[0].heading;
                    int target;
                    if (abs(off) < 0x2aaaaaaa) {
                        target = (g_battleShips[0].heading - toEnemy) / 2 + toEnemy;
                    } else {
                        target = toEnemy - Sign(off) * 0x15555555;
                    }
                    g_chaseCameraTurnRate = StepTurnRate(g_chaseCameraHeading, target, g_chaseCameraTurnRate, 0x2d82d8,
                                                         s_battleFiveDegrees, 0);
                    g_chaseCameraHeading += g_chaseCameraTurnRate;
                    if (g_bChaseCameraLight) {
                        int distance = g_unkZoomLevel * 35 + 900;
                        FUN_004ad0c0(SceneX(g_battleShips[0].xPos) -
                                         SafeGetAxisAlignedDistance(g_chaseCameraHeading, distance),
                                     SceneY(g_battleShips[0].yPos) -
                                         SafeGetAxisAlignedDistance(g_chaseCameraHeading + s_battleQuarterTurn, distance),
                                     (g_unkZoomLevel * 3 + 75) * 4, g_chaseCameraHeading,
                                     (int)((g_unkZoomLevel / 5 + 10) * s_battleDegreesToAngle), 0, 0x31c71c71);
                    }
                    g_unkBattleCameraFlag = 0;
                } else {
                    SetCameraNearFar(g_pCamera, 10.0f, 100000.0f);
                    g_cameraTargetX = (g_battleShips[BATTLE_SIDE_SLOTS].xPos + g_battleShips[0].xPos) / 2 / 100;
                    g_cameraTargetY = (g_battleShips[BATTLE_SIDE_SLOTS].yPos + g_battleShips[0].yPos) / 2 / 100;
                    g_cameraFocusXMed = g_cameraTargetX / 4 + g_unkPlayerXMed;
                    g_cameraFocusYMed = g_cameraTargetY / 4 + g_unkPlayerYMed;
                    int distance = g_unkDistToTargetInShipBattle * 4;
                    if (g_bBattleCameraNear) {
                        distance /= 2;
                    }
                    g_unkDistToTargetInShipBattle = distance + g_unkZoomLevel * 50;
                    OrbitCamera(g_cameraFocusXMed, g_cameraFocusYMed, 0, 0, 0x15555555, g_unkDistToTargetInShipBattle, 0,
                                0x18e38e38);
                }
            }

            // The cloud drifts with the wind; one that is too far from the player is put upwind of the camera.
            if (!(g_gameFlags & GF_UnkPaused)) {
                g_battleCloudX -= SafeGetAxisAlignedDistance(g_battleWindFromHeading, 20);
                g_battleCloudY += SafeGetAxisAlignedDistance(g_battleWindFromHeading + s_battleQuarterTurn, 20);
            }
            FUN_004bbc10(&g_cloudModel, g_battleCloudX, g_battleCloudY, 100, 0, 0, 0, -1, 0, 1000);
            if (g_pWater->m_scale != 50) {
                g_pWater->m_scale = 50;
                g_pWater->m_center = NiPoint3(-1.0f, -1.0f, -1.0f);
            }
            g_pUnkCameraController->m_unk10 = g_pUnkCameraController->m_unk14;
            g_pUnkCameraController->UpdateStreaming(g_unkPlayerXMed, g_unkPlayerYMed);
            if (GetRoughDistanceFromComponents(g_battleCloudX - g_battleShips[0].xPos / 100,
                                               g_battleCloudY - g_battleShips[0].yPos / 100) > 8000) {
                g_battleCloudX = SafeGetAxisAlignedDistance(g_battleWindFromHeading, 4000) + g_cameraFocusXMed;
                g_battleCloudY = SafeGetAxisAlignedDistance(g_battleWindFromHeading + s_battleQuarterTurn, 4000) +
                                 g_cameraFocusYMed;
            }

            g_sidesFiring = 0;
            for (int side = 0; side < BATTLE_SIDES; side++) {
                if (side != 0) {
                    g_unkDistToTargetInShipBattle2 = 999999;
                }
                for (int slot = 0; slot < BATTLE_SIDE_SLOTS; slot++) {
                    int index = side * BATTLE_SIDE_SLOTS + slot;
                    battleShip& ship = g_battleShips[index];
                    if (!(ship.flags & BSF_InBattle)) {
                        continue;
                    }
                    g_struct1.SetText("Cannon:@NUM Crew:@NUM Damage sail:@NUM% / hull:@NUM%", ship.cannons,
                                      ship.crewCount, ship.sailDamage, ship.hullDamage);
                    if (side != 0) {
                        int turn = FUN_00478730(side, slot);
                        if (turn == -1) {
                            g_battleEndCode = BEC_Running;
                            goto leave;
                        }
                        if (turn == -2) {
                            g_battleEndCode = BEC_Escaped;
                            goto leave;
                        }
                    }

                    // The ship's panel: name, flag, guns / crew / speed and the upgrades, the player's at the left.
                    int top = slot != 0 ? 60 : 0;
                    int centreX = g_windowWidth2 / 4 + (side != 0 ? g_windowWidth2 / 2 : 0);
                    if (side != 0) {
                        g_struct1.SetText("@NATIONALITY @SHIPTYPE", ship.nation, ship.type);
                    } else {
                        g_struct1.SetText("Pirate @SHIPTYPE '@SHIPNAME'", ship.type, g_playerShipNames[0]);
                    }
                    g_unkDisplayedMessage = 100;
                    int titleWidth = (int)MeasureTextScaled(NULL, g_strBuffer);
                    while (titleWidth > g_windowWidth2 / 2 - 48) {
                        g_unkDisplayedMessage -= 5;
                        titleWidth = (int)MeasureTextScaled(NULL, g_strBuffer);
                    }
                    DrawHudText(NULL, g_strBuffer, centreX, top + 4, g_unkDisplayedMessage, -1, HUD_ALIGN_CENTRED, -1, 0);
                    kHudModel(&g_nationFlagIcons[side != 0 ? ship.nation : NAT_Pirate], centreX - titleWidth / 2 - 14,
                              top + 16, 62.0f, 0.0f);
                    g_struct1.SetText("@NUM guns, @NUM crew, @NUM knots", ship.cannons, ship.crewCount,
                                      (ship.speed + 50) / 100);
                    g_unkDisplayedMessage = 66;
                    DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 4 + (side != 0 ? g_windowWidth2 / 2 : 0), top + 28,
                                66, -1, HUD_ALIGN_CENTRED, -1, 0);
                    int upgrades = -1;
                    for (int bit = 0; bit < 8; bit++) {
                        if (ship.upgrades & (1 << bit)) {
                            upgrades++;
                        }
                    }
                    if (upgrades == -1) {
                        g_struct1.SetText("No Upgrades");
                        g_unkDisplayedMessage = 51;
                        int width = (int)MeasureTextScaled(NULL, g_strBuffer);
                        kHudPanel(g_windowWidth2 / 4 - (width + 12) / 2 + (side != 0 ? g_windowWidth2 / 2 : 0) - 4,
                                  top + 47, width + 12, 6, 2);
                        DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 4 + (side != 0 ? g_windowWidth2 / 2 : 0),
                                    top + 49, 51, -1, HUD_ALIGN_CENTRED, -1, 0);
                    } else {
                        int half = side != 0 ? g_windowWidth2 / 2 : 0;
                        kHudPanel(g_windowWidth2 / 4 - (upgrades + 3) * 16 / 2 + half, top + 47, (upgrades + 3) * 16, 6,
                                  2);
                        int iconX = 0;
                        for (int bit = 0; bit < 8; bit++) {
                            if (ship.upgrades & (1 << bit)) {
                                kHudModel(&g_upgradeIconModels[bit],
                                          iconX + (g_windowWidth2 / 4 - upgrades * 16 / 2) +
                                              (side != 0 ? g_windowWidth2 / 2 : 0),
                                          top + 56, 50.0f, 0.0f);
                                iconX += 16;
                            }
                        }
                    }
                    if (ship.reloadTimeLeft == 0) {
                        g_struct1.SetText("Broadside Ready");
                        ship.cannonsLoaded = ship.cannons;
                    } else {
                        int reloaded = ship.reloadTime - ship.reloadTimeLeft;
                        ship.cannonsLoaded = ship.cannons * reloaded * reloaded / ship.reloadTime / ship.reloadTime;
                    }
                    g_struct1.SetText("@NUM guns loaded", ship.cannonsLoaded);
                    if (side == 0) {
                        battleShip& own = g_battleShips[slot];
                        int bottom = g_windowHeight2 - 20;
                        if (own.cannons != 0) {
                            int loadedWidth = own.cannonsLoaded * 112 / own.cannons;
                            int barHeight = 0;
                            int barWidth = 0;
                            NiTexture* bar = FUN_004cddf0(NULL, 0, 0, &barWidth, &barHeight);
                            kHudQuad(bar, 0, 0, barWidth, barHeight, 14, bottom - 7, loadedWidth, 15, 0xffc00000, 0x100);
                        }
                        kHudModel(&g_loadBarModel, 70, bottom, 54.0f, 0.0f);
                        g_unkDisplayedMessage = 67;
                        if (g_shotRanges[own.selectedShotType + (own.upgrades >> s_finePowderBit & 1) * 4] * 100000 +
                                50000 <
                            g_unkDistToTargetInShipBattle2) {
                            if (g_struct1.m_language < s_englishFirst || g_struct1.m_language > s_englishLast) {
                                g_struct1.SetText("Out of range");
                            } else {
                                g_struct1.SetText("Out of @SHOT range", own.selectedShotType);
                            }
                            g_unkDisplayedMessage = 50;
                            DrawHudText(NULL, g_strBuffer, 70, bottom - 6, 50, -1, HUD_ALIGN_CENTRED, -1, 0);
                        } else {
                            DrawHudText(NULL, g_strBuffer, 70, bottom - 8, 67, -1, HUD_ALIGN_CENTRED, -1, 0);
                        }
                    }
                    if (!(g_gameFlags & GF_UnkPaused)) {
                        FUN_00477500(side, slot, 0);
                    }

                    // The ship heels with the wind on the beam and rides the swell.
                    int beam = s_battleQuarterTurn - ship.heading;
                    if (abs(beam) > s_battleQuarterTurn) {
                        beam = (s_battleHalfTurn - abs(beam)) * Sign(beam);
                    }
                    int hullSize = g_shipTypes[ship.type].size;
                    int heel = beam / 20 / hullSize * g_unkWindSpeed;
                    g_unkSwell = SafeGetAxisAlignedDistance(g_battleFrame * 0x1c71c71, s_battleFiveDegrees);
                    int roll = SafeGetAxisAlignedDistance(ship.heading + s_battleQuarterTurn, g_unkSwell);
                    int pitch = SafeGetAxisAlignedDistance(ship.heading, g_unkSwell * 4 / hullSize);
                    int modelIndex = side * BATTLE_MODEL_SLOTS + slot;
                    SceneModelPtr& hull = g_battleHullModels[side][slot];
                    int listLength = hull->GetAnimationKeyTimeMs(0, NULL);
                    SceneModel* wakeModel;
                    if (listLength == 0) {
                        int waterZ = (int)g_pWater->m_height;
                        if (ship.hullDamage > 100) {
                            roll += (((ship.type & 1) ? s_battleHalfTurn : 0) + s_battleQuarterTurn) / 1500 *
                                    (ship.hullDamage - 100);
                        }
                        SceneModel* placedHull = hull;
                        int z = waterZ - (g_shipTypes[ship.type].size - 1) * ship.hullDamage / 50;
                        placedHull = FUN_004bbc10(placedHull, SceneX(ship.xPos), SceneY(ship.yPos), z,
                                                  ship.heading - s_battleHalfTurn, pitch, roll - ship.tilt * 8 - heel, -1,
                                                  0, ShipModelSize(ship.type));
                        FUN_004bbc10(g_battleDeckModels[side][slot], SceneX(ship.xPos), SceneY(ship.yPos),
                                     waterZ - (g_shipTypes[ship.type].size - 1) * ship.hullDamage / 50,
                                     ship.heading - s_battleHalfTurn, pitch, roll - ship.tilt * 8 - heel, -1, 0,
                                     ShipModelSize(ship.type));
                        if (slot == 0) {
                            const battleShip& first = g_battleShips[side * BATTLE_SIDE_SLOTS];
                            g_battleSidePositions[side] =
                                NiPoint3((float)SceneX(first.xPos), (float)SceneY(first.yPos),
                                         (float)(waterZ - (g_shipTypes[first.type].size - 1) * first.hullDamage / 50));
                        }
                        wakeModel = placedHull;
                    } else {
                        ship.field_6C = FUN_0045b770(side, (eShipType)ship.type, g_battleWindFromHeading, ship.heading,
                                                     ship.field_6C);
                        int waterZ = (int)g_pWater->m_height;
                        if (ship.hullDamage > 110 && rand() % 20 == 0 && ship.hullDamage < 400) {
                            rand();
                        }
                        FUN_004bbc10(hull, SceneX(ship.xPos), SceneY(ship.yPos), waterZ, ship.heading - s_battleHalfTurn,
                                     pitch, roll - ship.tilt * 8 - heel, -1, g_currentScaledInputLogTimeMs,
                                     ShipModelSize(ship.type));
                        SceneModel* placedDeck =
                            FUN_004bbc10(g_battleDeckModels[side][slot], SceneX(ship.xPos), SceneY(ship.yPos), waterZ,
                                         ship.heading - s_battleHalfTurn, pitch, roll - ship.tilt * 8 - heel, -1, 0,
                                         ShipModelSize(ship.type));
                        unsigned int crewLength = placedDeck->GetAnimationKeyTimeMs(13, NULL);
                        unsigned int crewStep = crewLength / 12;
                        if (crewLength != 0) {
                            placedDeck->SetAnimationTime(
                                13, (unsigned int)g_currentScaledInputLogTimeMs % crewLength / crewStep * crewStep);
                        }
                        if (slot == 0) {
                            g_battleSidePositions[side] =
                                NiPoint3((float)SceneX(g_battleShips[side * BATTLE_SIDE_SLOTS].xPos),
                                         (float)SceneY(g_battleShips[side * BATTLE_SIDE_SLOTS].yPos), (float)waterZ);
                        }
                        if (!(g_gameFlags & GF_UnkPaused)) {
                            ship.field_34 += Sign(ship.field_30 * 16 - ship.field_34);
                        }
                        int listTime;
                        if (ship.field_34 < 0) {
                            listTime = listLength / 2 - listLength * ship.field_34 / 8 / 16;
                        } else {
                            listTime = listLength * ship.field_34 / 8 / 16;
                        }
                        hull->SetAnimationTime(12, listTime);
                        hull->SetAnimationTime(0, ship.field_6C);
                        placedDeck->SetAnimationTime(0, ship.field_6C);
                        hull->SetAnimationTime(9, (unsigned int)g_currentScaledInputLogTimeMs / 2);
                        hull->SetAnimationTime(11, (unsigned int)g_currentScaledInputLogTimeMs / 3);
                        hull->SetZRotation(g_windFromHeading - ship.heading - s_battleHalfTurn);
                        hull->FUN_004bcc10();

                        // The guns run out as they are loaded.
                        int gunLength = g_battleDeckModels[side][slot]->GetAnimationKeyTimeMs(3, NULL);
                        int gunTime;
                        if (ship.cannons == 0) {
                            g_battleDeckModels[side][slot]->SetAnimationTime(3, 0);
                            gunTime = 0;
                        } else {
                            if (ship.reloadTimeLeft == 0) {
                                gunTime = gunLength - 1;
                            } else {
                                int reloaded = ship.reloadTime - ship.reloadTimeLeft;
                                int t = gunLength * 11 / 10 * reloaded * reloaded / ship.reloadTime / ship.reloadTime - 1;
                                if (t < gunLength / 10) {
                                    gunTime = gunLength - t * 10;
                                } else {
                                    gunTime = t - gunLength / 10;
                                }
                            }
                            g_battleDeckModels[side][slot]->SetAnimationTime(3, gunTime);
                        }
                        g_battleDeckModels[side][slot]->SetAnimationTime(4, gunTime);

                        // Wrecked, then sinking.
                        g_gameFlags &= ~GF_Unknown11;
                        if (ship.sailDamage >= s_wreckedDamage || ship.hullDamage >= s_wreckedDamage) {
                            if (ship.field_56 == 0) {
                                UnkPlaySound1(0, -1, FUN_004a6680(ship.type), BSND_ShipWrecked, 80, -1, -1.0f);
                                hull->SetSailSpread(100);
                            }
                            hull->SetAnimationTime(1, ship.field_56);
                            placedDeck->SetAnimationTime(1, ship.field_56);
                            int wreckLength = hull->GetAnimationKeyTimeMs(1, NULL);
                            ship.field_56 += (int)(g_elapsedScaledInputLogTimeSecs * 1000.0f);
                            if (ship.field_56 < wreckLength - 1) {
                                if (ship.hullDamage > 100) {
                                    ship.hullDamage = 100;
                                }
                            } else {
                                ship.field_56 = wreckLength - 1;
                                if (ship.hullDamage >= s_wreckedDamage) {
                                    if (ship.field_58 == 0) {
                                        if (g_gameFlags & GF_UnkPaused) {
                                            ship.field_58 = 1;
                                        }
                                        ShowCrewOnDeck(hull, 0, ship.type);
                                        ShowCrewOnDeck(placedDeck, 0, ship.type);
                                        FUN_004bf760(hull->GetRoot(), 0, "ship_lantern_light*", "transparent.tga");
                                        FUN_004c0be0(hull, "dummy_fx_ship_sinking_froth", &g_sinkingFrothModel,
                                                     (int)(g_sinkingFrothModel.GetAnimationDuration(-1) * 1000.0f),
                                                     (int)(ShipModelSize(ship.type) *
                                                           g_bowFrothScales[ship.type % SHIP_KINDS]),
                                                     100);
                                        UnkPlaySound1(0, -1, FUN_004a6680(ship.type), BSND_ShipSinking, 80, -1, -1.0f);
                                    }
                                    ship.flags = (eBattleShipFlags)(ship.flags | BSF_Sinking);
                                    g_sinkingShipType = ship.type;
                                    int frothTime = hull->GetAnimationKeyTimeMs(
                                        2, "playeffect,fx_ship_sinking_froth,dummy_fx_ship_sinking_froth");
                                    int sunk = ship.field_58 - frothTime;
                                    int opacity = FUN_00480f90(g_sinkingShipType, sunk < 0 ? 0 : sunk);
                                    g_battleDeckModels[side][slot]->SetOpacity(opacity, 0);
                                    hull->SetOpacity(opacity, 0);
                                    hull->SetAnimationTime(2, ship.field_58);
                                    FUN_004bf070(hull, 0);
                                    placedDeck->SetAnimationTime(2, ship.field_58);
                                    int sinkLength = hull->GetAnimationKeyTimeMs(2, NULL);
                                    ship.field_58 += (int)(g_elapsedScaledInputLogTimeSecs * 1000.0f);
                                    if (ship.field_58 >= sinkLength) {
                                        ship.field_58 = sinkLength - 1;
                                        ship.hullDamage = 9999;
                                    }
                                }
                            }
                        }
                        wakeModel = placedDeck;
                    }
                    if (ship.hullDamage < s_wakeDamageLimit) {
                        DrawShipWake(wakeModel, side, slot, g_battleFrame);
                    }

                    // Smoke: from the fire once the hull is burning, then the sinking ship's.
                    if (ship.hullDamage >= s_burningDamage || (g_boardingCounter != 0 && side != 0)) {
                        if (!(ship.flags & BSF_Sinking)) {
                            if (!(g_gameFlags & GF_UnkPaused) && ship.hullDamage < s_wreckedDamage) {
                                BattleShipBurnFrames(ship)++;
                            }
                            int size = g_shipTypes[ship.type].size;
                            int offset = size * 1000 / 40;
                            int smokeX = SafeGetAxisAlignedDistance(ship.heading, offset) + ship.xPos / 100;
                            int smokeY = SafeGetAxisAlignedDistance(ship.heading + s_battleQuarterTurn, offset) +
                                         ship.yPos / 100;
                            int level = ship.hullDamage / 25 - 1;
                            if (level < 0) {
                                level = 0;
                            } else if (level > BURNING_SMOKE_LEVELS - 1) {
                                level = BURNING_SMOKE_LEVELS - 1;
                            }
                            FUN_004bbc10(g_battleSmokeModels[side][slot][level], smokeX / 4 + g_unkPlayerXMed,
                                         smokeY / 4 + g_unkPlayerYMed, size * 2 - (size - 1) * ship.hullDamage / 50,
                                         ship.heading + s_battleHalfTurn, 0xe38e38e, 0, -1,
                                         g_currentScaledInputLogTimeMs, ShipModelSize(ship.type));
                        } else {
                            int size = g_shipTypes[ship.type].size;
                            int offset = size * 1000 / 40;
                            FUN_004bbc10(g_sinkingSmokeModel,
                                         (SafeGetAxisAlignedDistance(ship.heading, offset) + ship.xPos / 100) / 4 +
                                             g_unkPlayerXMed,
                                         (SafeGetAxisAlignedDistance(ship.heading + s_battleQuarterTurn, offset) +
                                          ship.yPos / 100) / 4 + g_unkPlayerYMed,
                                         size * 2 - (size - 1) * ship.hullDamage / 50, ship.heading + s_battleHalfTurn,
                                         0xe38e38e, 0, -1, (int)(g_sinkingSmokeTimes[side][slot] * 1000.0f),
                                         ShipModelSize(ship.type));
                            g_sinkingSmokeTimes[side][slot] += g_elapsedScaledInputLogTimeSecs;
                        }
                    }

                    // A wreck burns down: crewmen jump overboard; past s_sunkDamage it is gone.
                    if (ship.hullDamage >= s_wreckedDamage) {
                        if (!(g_gameFlags & GF_UnkPaused)) {
                            if (!(ship.flags & BSF_Sinking)) {
                                ship.hullDamage += 10;
                            }
                            if (ship.crewCount != 0 && rand() % 6 == 0 && ship.hullDamage < 500) {
                                BlastOverboard(side, ship.xPos, ship.yPos, 1000, 1, 1);
                                ship.crewCount--;
                                ShowCrewOnDeck(g_battleDeckModels[side][slot], ship.crewCount, ship.type);
                            }
                        }
                        if (ship.hullDamage > s_sunkDamage) {
                            ship.flags = (eBattleShipFlags)(ship.flags & ~BSF_InBattle);
                            if (slot == 0) {
                                if (side != 0) {
                                    g_struct1.SetText("The enemy ship sinks beneath the waves.\n");
                                    g_shipBattleOutcome = SBO_SunkShip;
                                } else {
                                    g_struct1.SetText(g_player.nShips == 1
                                                          ? "Your ship sinks beneath the waves and\nyou are washed up "
                                                            "on a deserted island.\n"
                                                          : "Your ship sinks beneath the waves,\nyou are pulled from "
                                                            "the water\nby your comrades.\n");
                                    g_shipBattleOutcome = SBO_PlayerShipSunk;
                                }
                                int answer = 0;
                                if (!g_bRealShipBattle) {
                                    g_struct1.AppendText("Play again?\n Arghh, No.\n OK, Sail Ho!\n");
                                    answer = UnkShowMsgOrAskPlayer(0xae, 0x134, "sinking.pcx", 0, (unsigned long)-1, NULL,
                                                                   NULL, -1, 0, 0);
                                    g_boardingCounter = 0;
                                }
                                g_battleEndCode = answer == 1 ? BEC_PlayAgain : BEC_Quit;
                            }
                        }
                    }

                    // The effect pool.
                    for (int i = 0; i < BATTLE_EFFECT_COUNT; i++) {
                        BattleEffect& effect = g_battleEffects[i];
                        if (effect.x == 0) {
                            continue;
                        }
                        if (effect.kind == BEK_Explosion) {
                            FUN_004bbc10(&g_shipExplosionModel, SceneX(effect.x), SceneY(effect.y), effect.z,
                                         effect.angleX, effect.angleY, effect.angleZ, -1, effect.age * 50,
                                         (i % 3 + 3) * 10 / 4 * 10);
                            if (!(g_gameFlags & GF_UnkPaused) && ++effect.age > 40) {
                                effect.x = 0;
                            }
                        } else {
                            SceneModel* impact = &g_cannonHitImpactModels[i % 3];
                            if (impact != NULL) {
                                impact->m_bUnk25 = true;
                                FUN_004bbc10(impact, SceneX(effect.x), SceneY(effect.y), effect.z, effect.angleX,
                                             effect.angleY, effect.angleZ, -1, effect.age * 50, 12);
                            }
                            if (!(g_gameFlags & GF_UnkPaused) && ++effect.age > 50) {
                                effect.x = 0;
                            }
                        }
                    }
                    if (ship.shotsRemainingInSalvo > 0 || g_boardingCounter != 0) {
                        FUN_004bbc10(&g_smokeExplosionModel, SceneX(ship.xPos), SceneY(ship.yPos), 10,
                                     ship.heading - s_battleHalfTurn, 0, 0, -1, 0, g_shipTypes[ship.type].size * 5 / 4);
                    }

                    // The ship's cannonballs: the muzzle flash, the flight, the splash or the hit.
                    int muzzleLights = 0;
                    for (int i = 0; i < CANNONBALLS_PER_SHIP; i++) {
                        cannonBall& ball = g_cannonBalls[index * CANNONBALLS_PER_SHIP + i];
                        if (ball.xPos == 0) {
                            continue;
                        }
                        g_sidesFiring |= 1 << side;
                        int variant = i % 3;
                        SceneModel* ballModel = g_cannonBallModels[side][slot][i];
                        int fireTicks = (int)(g_cannonFireModels[variant].GetAnimationDuration(-1) * -1000.0f) / -100;
                        if (ball.progress > ball.maxProgress - fireTicks) {
                            int sinceFired = ball.maxProgress - ball.progress;
                            int muzzleX = SafeGetAxisAlignedDistance(ball.heading, 12500) + ball.unkOrigX * 8 / 8;
                            int muzzleY =
                                SafeGetAxisAlignedDistance(ball.heading + s_battleQuarterTurn, 12500) + ball.unkOrigY * 8 / 8;
                            int waterZ = (int)g_pWater->m_height;
                            if (sinceFired > 0 && muzzleLights < 2) {
                                g_cannonLightModel.m_bUnk25 = true;
                                FUN_004bbc10(&g_cannonLightModel, SceneX(muzzleX), SceneY(muzzleY), waterZ + 15,
                                             g_cannonBalls[index * CANNONBALLS_PER_SHIP].heading,
                                             s_battleQuarterTurn -
                                                 ((ball.shotType == SHT_Chain) * 4 + 4) * s_battleFiveDegrees,
                                             0, -1, sinceFired * 25, 1);
                                muzzleLights++;
                            }
                            FUN_004bbc10(&g_cannonFireModels[variant], SceneX(muzzleX), SceneY(muzzleY), waterZ + 15,
                                         g_cannonBalls[index * CANNONBALLS_PER_SHIP].heading, 0, 0, -1, sinceFired * 60,
                                         ShipModelSize(ship.type));
                        }
                        bool paused = (g_gameFlags & GF_UnkPaused) != 0;
                        if (!paused) {
                            ball.progress--;
                        }
                        if (ball.progress > 1) {
                            if (!paused) {
                                ball.xPos += SafeGetAxisAlignedDistance(ball.heading, g_unkShotSpeed[ball.shotType] * 4 / 8);
                                ball.yPos += SafeGetAxisAlignedDistance(ball.heading + s_battleQuarterTurn,
                                                                        g_unkShotSpeed[ball.shotType] * 4 / 8);
                            }
                            int waterZ = (int)g_pWater->m_height;
                            ball.altitude =
                                SafeGetAxisAlignedDistance((int)(0x80000000u / (unsigned int)ball.maxProgress) * ball.progress,
                                                           ball.maxProgress * 100) / 2;
                            int sizeDivisor = (g_gameFlags & GF_Unknown6 | 0x80) >> 6;
                            if (ball.shotType == SHT_Chain) {
                                ball.altitude *= 2;
                                int spinY = paused ? 0 : rand() % 72 * s_battleFiveDegrees;
                                int spinX = (g_gameFlags & GF_UnkPaused) ? 0 : rand() % 72 * s_battleFiveDegrees;
                                FUN_004bbc10(ballModel, SceneX(ball.xPos), SceneY(ball.yPos),
                                             (ball.altitude / 100 + waterZ) * 10 / 4, spinX, spinY, 0, -1, 0,
                                             (ball.shotType != SHT_Round ? 10000 : 6000) / 4 / sizeDivisor);
                            } else {
                                int spinX = paused ? 0 : rand() % 72 * ball.shotType * s_battleFiveDegrees;
                                FUN_004bbc10(ballModel, SceneX(ball.xPos), SceneY(ball.yPos),
                                             (ball.altitude / 100 + waterZ) * 10 / 4, spinX, 0, 0, -1, 0,
                                             (ball.shotType != SHT_Round ? 8000 : 5000) / 4 / sizeDivisor);
                            }
                            FUN_004bbc10(&g_smokeTrailModel, SceneX(ball.xPos), SceneY(ball.yPos),
                                         (ball.altitude / 100 + waterZ) * 10 / 4, 0, 0, 0, -1,
                                         (int)(g_currentScaledInputLogTimeSecs * 1000.0f),
                                         (ball.shotType != SHT_Round ? 1000 : 500) / 4);
                            int shadowSize;
                            if (ball.shotType == SHT_Round) {
                                shadowSize = 16;
                            } else if (g_gameFlags & GF_UnkPaused) {
                                shadowSize = 4;
                            } else {
                                shadowSize = rand() % 15 + 4;
                            }
                            FUN_004bbc10(&g_cannonBallShadowModel, SceneX(ball.xPos), SceneY(ball.yPos), waterZ + 10, 0,
                                         0, 0, -1, 0, shadowSize);
                        } else {
                            if (ball.progress <= -53) {
                                ball.xPos = 0;
                                continue;
                            }
                            int landed = 1 - ball.progress;
                            if (ball.hitState == -1) {
                                // In the water: the splash, the ball sinking and fading.
                                int splashTime = landed * 32;
                                if (splashTime <=
                                    (int)(g_cannonBallSplashModels[variant].GetAnimationDuration(-1) * 1000.0f)) {
                                    FUN_004bbc10(&g_cannonBallSplashModels[variant], SceneX(ball.xPos), SceneY(ball.yPos),
                                                 10, 0, 0, 0, -1, splashTime, 25);
                                }
                                if (!(g_gameFlags & GF_UnkPaused)) {
                                    int slowing = landed / 2 + 1;
                                    ball.xPos += SafeGetAxisAlignedDistance(
                                        ball.heading, g_unkShotSpeed[ball.shotType] * 4 / 8 / slowing);
                                    ball.yPos += SafeGetAxisAlignedDistance(
                                        ball.heading + s_battleQuarterTurn,
                                        g_unkShotSpeed[ball.shotType] * 4 / 8 / slowing);
                                }
                                FUN_004bbc10(ballModel, SceneX(ball.xPos), SceneY(ball.yPos), ball.progress * 2 + 4, 0,
                                             0, 0, -1, 0, 1250 / ((g_gameFlags & GF_Unknown6 | 0x80) >> 6));
                                int fade = -ball.progress * 2;
                                if (fade < 0) {
                                    fade = 0;
                                } else if (fade > 80) {
                                    fade = 80;
                                }
                                ballModel->SetOpacity(80 - fade, 0);
                                if (ball.progress == 0) {
                                    if (g_gameFlags & GF_UnkPaused) {
                                        ball.progress = -1;
                                    }
                                    CannonBallSound& sound = g_cannonBallSounds[side][slot][i];
                                    FUN_00489040(&sound, sound.handle, -1.0f);
                                    sound.handle = -1;
                                    UnkAudio1(BSND_BallSplash,
                                              NiPoint3((float)SceneX(ball.xPos), (float)SceneY(ball.yPos), 25.0f), -1, -1,
                                              -1, -1, 0, -1.0f, -1);
                                }
                            } else if (i & 1) {
                                // A hit: the flash on the ship.
                                const battleShip& hit = g_battleShips[(1 - side) * BATTLE_SIDE_SLOTS + ball.hitState];
                                FUN_004bbc10(&g_cannonFlashModel, SceneX(ball.xPos), SceneY(ball.yPos),
                                             ball.altitude / 100 / 4 + 50, 0, 0, 0, -1, landed * 99,
                                             g_shipTypes[hit.type].size * 40 / 4);
                                if (landed > 5) {
                                    ball.xPos = 0;
                                }
                            } else {
                                // A hit: the impact, drifting downwind.
                                if (!paused) {
                                    ball.xPos -= SafeGetAxisAlignedDistance(g_battleWindFromHeading,
                                                                            g_unkShotSpeed[ball.shotType] * 4 / 8 / 2);
                                    ball.yPos -= SafeGetAxisAlignedDistance(g_battleWindFromHeading + s_battleQuarterTurn,
                                                                            g_unkShotSpeed[ball.shotType] * 4 / 8 / 2);
                                }
                                int hitType = g_battleShips[(1 - side) * BATTLE_SIDE_SLOTS + ball.hitState].type;
                                int size = ((hitType / SHIP_KINDS + 3) * (g_shipTypes[hitType].size + 3) + 50) / 4;
                                SceneModel* impact = &g_cannonHitImpactModels[variant];
                                if (impact != NULL) {
                                    impact->m_bUnk25 = true;
                                    FUN_004bbc10(impact, SceneX(ball.xPos), SceneY(ball.yPos),
                                                 (ball.altitude / 100 + 150) / 4, ball.heading + s_battleQuarterTurn,
                                                 s_battleQuarterTurn, 0, -1, landed * 50, size);
                                }
                                if (landed > 50) {
                                    ball.xPos = 0;
                                }
                            }
                        }

                        // Low enough to hit the other side's ships.
                        if (!(g_gameFlags & GF_UnkPaused) && ball.progress < s_ballHitWindow && ball.progress >= 0) {
                            // What a hit does by shot type: 0 sails, 1 crew, 2 a cannon, 3 the hull, -1 nothing.
                            signed char hitEffects[3][5] = {
                                {0, 1, 2, 2, 3},
                                {-1, 0, 0, 0, 1},
                                {-1, 1, 1, 1, 0},
                            };
                            for (int target = 0; target < BATTLE_SIDE_SLOTS; target++) {
                                battleShip& hitShip = g_battleShips[(1 - side) * BATTLE_SIDE_SLOTS + target];
                                battleShip& enemy = g_battleShips[BATTLE_SIDE_SLOTS + target];
                                if (!(hitShip.flags & BSF_InBattle)) {
                                    continue;
                                }
                                int chance = ball.progress / 2;
                                if (chance > 0 && rand() % chance != 0) {
                                    continue;
                                }
                                if (!ModelsCollide(g_cannonBallModels[side][slot][i],
                                                   g_battleHullModels[1 - side][target])) {
                                    continue;
                                }
                                bool hitSound = true;
                                if ((side == 0 || (rand() % 4 <= g_unkBattleHandicap + g_difficulty &&
                                                   ((g_hintFlags & 1) || g_difficulty > 2))) &&
                                    g_boardingCounter == 0) {
                                    switch (hitEffects[ball.shotType][rand() % 5]) {
                                        case 0: {
                                            int sailHit = ((hitShip.flags & BSF_FullSails) ? 100 : 50) /
                                                          g_shipTypes[hitShip.type].size;
                                            hitShip.sailDamage += rand1(sailHit) + 1;
                                            if (side == 0 && g_difficulty == 0 && g_unkBattleHandicap == 0) {
                                                enemy.sailDamage = hitShip.sailDamage + 5;
                                            }
                                            int sail = hitShip.sailDamage;
                                            if (sail < 0) {
                                                sail = 0;
                                            } else if (sail > 100) {
                                                sail = 100;
                                            }
                                            hitShip.sailDamage = sail;
                                            if (sail < 0) {
                                                sail = 0;
                                            } else if (sail > 100) {
                                                sail = 100;
                                            }
                                            g_battleHullModels[1 - side][target]->SetSailDamage(sail);
                                            if (g_currentScaledInputLogTimeSecs > g_lastSailHitSoundTime) {
                                                UnkAudio1(BSND_SailHit, g_battleSidePositions[1 - side], -1, -1, -1, -1,
                                                          0, -1.0f, -1);
                                                g_lastSailHitSoundTime = (float)g_currentScaledInputLogTimeSecs;
                                            }
                                            hitSound = false;
                                            if (side != 0) {
                                                RumblePad(0.5f, 0.1f, 1000);
                                            }
                                            break;
                                        }
                                        case 1: {
                                            int crewHit;
                                            if (hitShip.upgrades & SU_IronScantlings) {
                                                crewHit = hitShip.crewCount / 24 + 2;
                                            } else {
                                                crewHit = hitShip.crewCount / 16 + 3;
                                            }
                                            hitShip.crewCount -= rand1(crewHit);
                                            hitShip.crewCount--;
                                            if (hitShip.crewCount < 1) {
                                                hitShip.crewCount = 1;
                                            } else if (hitShip.crewCount != 0 && rand() % 3 == 0) {
                                                BlastOverboard(1 - side, ball.xPos, ball.yPos, 2000, 0, 0);
                                            }
                                            ShowCrewOnDeck(g_battleHullModels[1 - side][target], hitShip.crewCount,
                                                           hitShip.type);
                                            break;
                                        }
                                        case 2:
                                            if (g_difficulty != 0 || side == 0) {
                                                if (hitShip.cannons != 0) {
                                                    hitShip.cannons--;
                                                    if (hitShip.cannons < 0) {
                                                        hitShip.cannons = 0;
                                                    }
                                                    if (hitShip.cannons != 0 && rand() % 2 != 0) {
                                                        BlastOverboard(DBT_CannonBarrel, ball.xPos, ball.yPos, 2000, 0, 0);
                                                    }
                                                }
                                                if (side == 0) {
                                                    break;
                                                }
                                            }
                                            RumblePad(1.0f, 1.0f, 500);
                                            break;
                                        case 3: {
                                            g_hullDamageBeforeHit[1 - side][target] = hitShip.hullDamage;
                                            int hullHit = (hitShip.upgrades & SU_IronScantlings) ? 100 : 150;
                                            hitShip.hullDamage += rand1(hullHit) / g_shipTypes[hitShip.type].size + 1;
                                            if (side == 0 && g_difficulty == 0 && g_unkBattleHandicap == 0) {
                                                enemy.hullDamage = hitShip.hullDamage + 3;
                                            }
                                            if (hitShip.hullDamage > 75) {
                                                SceneModel* blowout = g_blowoutModels[rand() % BLOWOUT_EFFECTS];
                                                TimedEffect* effect = AddTimedEffect(
                                                    &g_timedEffects, blowout, 0, SceneX(ball.xPos), SceneY(ball.yPos), 20,
                                                    ball.heading + s_battleQuarterTurn, 0, 0, ShipModelSize(hitShip.type),
                                                    (int)(blowout->GetAnimationDuration(-1) * 1000.0f), 100, -1);
                                                effect->ageMs = 0.5f;
                                            }
                                            if (side == 0 && enemy.hullDamage >= 100) {
                                                int mission = g_ships[enemy.shipIndex].missionIndex;
                                                if (mission > 0 && g_missions[mission].basicType == BMT_VillainRoaming) {
                                                    enemy.hullDamage = 99;
                                                }
                                            }
                                            SceneModel* hitHull = g_battleHullModels[1 - side][target];
                                            hitHull->SetUnk4c(hitShip.type % SHIP_KINDS != 0);
                                            int damage = hitShip.hullDamage;
                                            if (damage < 0) {
                                                damage = 0;
                                            } else if (damage > 100) {
                                                damage = 100;
                                            }
                                            hitHull->SetHullDamage(damage);
                                            if (rand() % 2 != 0) {
                                                BlastOverboard(DBT_Barrel, ball.xPos, ball.yPos, 2000, 0, 0);
                                            }
                                            if (side != 0) {
                                                RumblePad(0.8f, 0.2f, 2000);
                                            }
                                            break;
                                        }
                                    }
                                }
                                FUN_004a60e0(g_battleHullModels[1 - side][target], g_battleHullModels[0][0], 1 - side,
                                             target);
                                if (hitSound && g_currentScaledInputLogTimeSecs > g_lastHitSoundTime) {
                                    UnkAudio1((hitShip.upgrades & SU_IronScantlings) ? BSND_HullHitIron : BSND_HullHit,
                                              g_cannonBallModels[side][slot][i]->GetRoot()->GetWorldTranslate(), -1, -1,
                                              -1, -1, 0, -1.0f, -1);
                                    g_lastHitSoundTime = (float)g_currentScaledInputLogTimeSecs;
                                }
                                ball.progress = 0;
                                ball.hitState = target;
                                CannonBallSound& sound = g_cannonBallSounds[side][slot][i];
                                FUN_00489040(&sound, sound.handle, -1.0f);
                                sound.handle = -1;
                            }
                        }
                    }

                    // Sails being changed; guns being reloaded.
                    if (ship.hullDamage < s_wreckedDamage) {
                        if (ship.sailDamage < 100 && side == 0 && BattleShipSailChange(g_battleShips[slot]) != 0) {
                            battleShip& own = g_battleShips[slot];
                            if (!(g_gameFlags & GF_UnkPaused)) {
                                BattleShipSailChange(own)--;
                            }
                            int spread;
                            if (own.flags & BSF_FullSails) {
                                spread = BattleShipSailChange(own) * 50 / own.field_54 + 50;
                            } else {
                                spread = 100 - BattleShipSailChange(own) * 50 / own.field_54;
                            }
                            g_battleHullModels[0][slot]->SetSailSpread(spread);
                            if (BattleShipSailChange(own) == 0) {
                                own.flags = (eBattleShipFlags)(own.flags ^ BSF_FullSails);
                            }
                        } else {
                            if (ship.reloadTimeLeft != 0) {
                                if (!(g_gameFlags & GF_UnkPaused)) {
                                    ship.reloadTimeLeft--;
                                }
                                if (ship.reloadTimeLeft == 0 && side == 0) {
                                    UnkPlaySound1(0, -1, -1, BSND_Reloaded, -1, -1, -1.0f);
                                    RumblePad(1.0f, 1.0f, 200);
                                }
                            }
                            if (ship.sailDamage < 100 && side != 0) {
                                hull->SetSailSpread(BattleShipSailChange(ship));
                            }
                        }
                    }

                    // The broadside fires a gun at a time, from along the ship's length.
                    while (ship.shotsRemainingInSalvo > 0) {
                        if (rand() % ship.shotsRemainingInSalvo > ship.shotsRemainingInSalvo / 3) {
                            break;
                        }
                        ship.shotsRemainingInSalvo--;
                        int broadside = g_cannonBalls[index * CANNONBALLS_PER_SHIP].heading;
                        int gunX = ship.xPos / 100;
                        int gunY = ship.yPos / 100;
                        int along = (rand() % 11 - 5) * g_shipTypes[ship.type].size * 10;
                        gunX += SafeGetAxisAlignedDistance(ship.heading, along);
                        gunY += SafeGetAxisAlignedDistance(ship.heading + s_battleQuarterTurn, along);
                        FireCannon(side, slot, gunX * 100, gunY * 100);
                        int reach = (g_muzzleFlashOffset + g_shipTypes[ship.type].size * 2) * 10;
                        FUN_004bbc10(&g_cannonFlashModel,
                                     (SafeGetAxisAlignedDistance(broadside, reach) + gunX) / 4 + g_unkPlayerXMed,
                                     (SafeGetAxisAlignedDistance(broadside + s_battleQuarterTurn, reach) + gunY) / 4 +
                                         g_unkPlayerYMed,
                                     20, g_cannonBalls[index * CANNONBALLS_PER_SHIP].heading - s_battleHalfTurn,
                                     s_battleQuarterTurn, 0, -1, 100, 70);
                    }
                }
            }

            // Boarding: the ships touch with both crews alive; after s_boardingFrames the crews fight it out.
            {
                bool touching = ModelsCollide(g_battleHullModels[0][0], g_battleHullModels[1][0]);
                battleShip& player = g_battleShips[0];
                battleShip& enemy = g_battleShips[BATTLE_SIDE_SLOTS];
                if (((shipDistance < 200000 && touching && enemy.crewCount != 0 && player.crewCount != 0) ||
                     g_boardingCounter != 0) &&
                    enemy.hullDamage < s_wreckedDamage && player.hullDamage < s_wreckedDamage) {
                    if (!(g_gameFlags & GF_UnkPaused)) {
                        g_boardingCounter++;
                    }
                    if (g_boardingCounter > s_boardingFrames) {
                        UnkPlaySound1(0, -1, -1, BSND_ShipsCollide, -1, -1, -1.0f);
                        g_struct1.SetText("The ships collide with a mighty crash!\n");
                        if (g_bRealShipBattle) {
                            if (rand1(player.crewCount * player.maneuverability) >
                                    (g_difficulty / 2 + 4) * enemy.crewCount * enemy.maneuverability &&
                                enemy.nation != NAT_Pirate) {
                                goto surrender;
                            }
                        }
                        if (enemy.nation > NAT_Pirate) {
                            goto surrender;
                        }
                        if (!g_bRealShipBattle) {
                            g_struct1.AppendText("@NUM Pirates vs. @NUM @NATIONALITY crewmen.\n", player.crewCount,
                                                 enemy.crewCount, enemy.nation);
                            if (player.crewCount * player.maneuverability > enemy.crewCount * enemy.maneuverability) {
                                g_struct1.AppendText("After a desperate melee the enemy\nship is taken. ");
                                g_shipBattleOutcome = SBO_PlayerCapturedShip;
                                UnkPlaySound1(0, -1, -1, BSND_EnemyTaken, -1, -1, -1.0f);
                            } else {
                                g_struct1.AppendText("After a desperate melee you are\ncaptured and thrown in prison.\n");
                                g_shipBattleOutcome = SBO_MaroonedOrImprisoned;
                            }
                            g_struct1.AppendText("Play again?\n Arghh, No.\n OK, Sail Ho!\n");
                            g_battleEndCode = UnkShowMsgOrAskPlayer(0x11c, 0x13a, "snap", 0, (unsigned long)-1, NULL, NULL,
                                                                    -1, 0, 0) != 1
                                                  ? BEC_Quit
                                                  : BEC_PlayAgain;
                        } else {
                            goto melee;
                        }
                    }
                } else {
                    g_boardingCounter = 0;
                }
            }

            // The debris pool: things thrown overboard fly, fall into the water, float; crewmen and barrels near the
            // player's ship are picked up.
            for (int i = 0; i < DEBRIS_COUNT; i++) {
                BattleDebris& debris = g_debris[i];
                if (debris.x == 0) {
                    continue;
                }
                if (!(g_gameFlags & GF_UnkPaused)) {
                    if (debris.height > 0) {
                        debris.height += debris.velocity[2];
                        debris.velocity[2] -= 10;
                        if (debris.height <= 0) {
                            debris.rotation[1] = 0;
                            debris.rotation[0] = 0;
                            debris.height = -2;
                        } else {
                            debris.x += debris.velocity[0] * 10;
                            debris.y += debris.velocity[1] * 10;
                            if (debris.type != DBT_PlayerCrewman && debris.type != DBT_EnemyCrewman) {
                                debris.rotation[1] += debris.spin[1];
                                debris.rotation[0] += debris.spin[0];
                            }
                            debris.rotation[2] += debris.spin[2] / 2;
                        }
                    }
                    if (debris.height < 0) {
                        if (debris.velocity[2] < 0) {
                            debris.velocity[2] = debris.velocity[2] * 3 / 4;
                        } else {
                            debris.velocity[2]++;
                        }
                        if (debris.type == DBT_CannonBarrel || debris.type == DBT_CannonTruck) {
                            debris.velocity[2] = -150;
                            if (debris.height < -4000) {
                                debris.x = 0;
                            }
                        }
                        debris.height += debris.velocity[2];
                        if (debris.height >= 0) {
                            debris.height = 0;
                        }
                        if (debris.ticksInWater == 0) {
                            UnkAudio1(BSND_DebrisSplash,
                                      NiPoint3((float)SceneX(debris.x), (float)SceneY(debris.y), 10.0f), -1, -1, -1, -1,
                                      0, -1.0f, -1);
                        }
                        if (++debris.ticksInWater < 53) {
                            int splashTime = debris.ticksInWater * 32;
                            if (splashTime <=
                                (int)(g_cannonBallSplashModels[i % 3].GetAnimationDuration(-1) * 1000.0f)) {
                                FUN_004bbc10(&g_cannonBallSplashModels[i % 3], SceneX(debris.x), SceneY(debris.y), 10,
                                             0, 0, 0, -1, splashTime, 25);
                            }
                        }
                    }
                    if (debris.height == 0) {
                        debris.rotation[1] = 0;
                        debris.rotation[0] = 0;
                        if (GetRoughDistanceFromComponents(debris.x - g_battleShips[0].xPos,
                                                           debris.y - g_battleShips[0].yPos) / 100 < 200) {
                            if (debris.type == DBT_PlayerCrewman || debris.type == DBT_EnemyCrewman) {
                                UnkAudio1(BSND_CrewmanRescued,
                                          NiPoint3((float)SceneX(debris.x), (float)SceneY(debris.y), 10.0f), -1, -1, -1,
                                          -1, 0, -1.0f, -1);
                                g_battleShips[0].crewCount++;
                                g_crewRescued++;
                                debris.x = 0;
                                ShowCrewOnDeck(g_battleDeckModels[0][0], g_battleShips[0].crewCount,
                                               g_battleShips[0].type);
                            }
                            if (debris.type == DBT_Barrel) {
                                UnkAudio1(BSND_PlunderPicked,
                                          NiPoint3((float)SceneX(debris.x), (float)SceneY(debris.y), 10.0f), -1, -1, -1,
                                          -1, 0, -1.0f, -1);
                                g_player.stock[GT_Gold] += 50;
                                debris.x = 0;
                            }
                        }
                    }
                    int animation = debris.height == 0 ? (i & 1) + 1 : 0;
                    int length = g_debrisModels[i]->GetAnimationKeyTimeMs(animation, NULL);
                    debris.animationTimeMs += 20;
                    if (length != 0) {
                        debris.animationTimeMs %= length;
                    } else {
                        debris.animationTimeMs = 0;
                    }
                }
                int animation = debris.height == 0 ? (i & 1) + 1 : 0;
                if (debris.type == DBT_CannonBarrel && debris.height < 0) {
                    g_debrisModels[i]->SetOpacity(debris.height * 80 / 3500 + 80, 0);
                }
                int heightScale = 10;
                if ((debris.type == DBT_PlayerCrewman || debris.type == DBT_EnemyCrewman) && debris.height > 0) {
                    heightScale = 5;
                }
                FUN_004bbc10(g_debrisModels[i], SceneX(debris.x), SceneY(debris.y),
                             (debris.height / 100 * heightScale - 20) / 4, debris.rotation[2], debris.rotation[1],
                             debris.rotation[0], animation, debris.animationTimeMs, 30);
                if (debris.height > 10) {
                    FUN_004bbc10(&g_cannonBallShadowModel, SceneX(debris.x), SceneY(debris.y), 10, 0, 0, 0, -1, 0, 12);
                }
            }

            // The wind veers towards its offset (wider at higher difficulty), the offset wanders.
            if (!(g_gameFlags & GF_UnkPaused)) {
                g_windFromHeading += ((g_windOffset * g_difficulty + 0x15555540) * 3 - g_windFromHeading) / 32;
                if ((g_battleFrame & 31) == 0) {
                    g_windOffset += g_windOffsetChangeRate * 0x2d82d;
                    int change = rand() % 11;
                    g_windOffsetChangeRate = -(g_windOffsetChangeRate / 16) - g_windOffset / 0xb60b60 / 4 +
                                             g_windOffsetChangeRate + change - 5;
                    if (rand() % 4 == 0) {
                        g_unkWindSpeed = rand() % 3 - 1 + g_unkWindSpeed;
                        if (g_unkWindSpeed < 4) {
                            g_unkWindSpeed = 4;
                        } else if (g_unkWindSpeed > 20) {
                            g_unkWindSpeed = 20;
                        }
                    }
                }
                g_battleWindFromHeading = g_windFromHeading;
            }

            // Input.
            int key;
            do {
                g_activeGamepadPort = g_playerGamepadPorts[0];
                key = GetInput("Battle");
                if (key >= BIN_PadFirst && key <= BIN_PadLast) {
                    switch (key) {
                        case BIN_PadFirst:
                            key = BIN_CmdChainShot;
                            break;
                        case BIN_PadFirst + 1:
                            key = BIN_CmdFullSails;
                            break;
                        case BIN_PadFirst + 2:
                            key = BIN_CmdView;
                            break;
                        case BIN_PadFirst + 3:
                            key = 0x125;
                            break;
                        case BIN_PadFirst + 4:
                            key = BIN_CmdFire;
                            break;
                        case BIN_PadFirst + 5:
                            key = 0x127;
                            break;
                        case BIN_PadFirst + 6:
                            key = BIN_CmdGrapeShot;
                            break;
                        case BIN_PadFirst + 7:
                            key = BIN_CmdBattleSails;
                            break;
                        case BIN_PadFirst + 8:
                            key = BIN_CmdRoundShot;
                            break;
                    }
                    MOUSE_MODE = 0;
                } else {
                    if (MOUSE_MODE == 1) {
                        if (g_hoveredBattleButton != -1) {
                            if (g_hoveredBattleButton == BB_Sails) {
                                key = (g_battleShips[0].flags & BSF_FullSails) ? BIN_CmdBattleSails : BIN_CmdFullSails;
                            }
                            goto dispatch;
                        }
                        int worldX;
                        int worldY;
                        if (FUN_004ae900(g_clickX, g_clickY, &worldX, &worldY)) {
                            g_battleShips[0].field_38 =
                                GetHeadingFromVector(worldX - g_battleShips[0].xPos / 100 / 4 - g_unkPlayerXMed,
                                                     worldY - g_battleShips[0].yPos / 100 / 4 - g_unkPlayerYMed);
                        }
                    }
                    if (MOUSE_MODE == 2) {
                        key = BIN_Fire;
                        goto keys;
                    }
                }
            dispatch:
                if (key == BIN_Sails) {
                    key = (g_battleShips[0].flags & BSF_FullSails) ? BIN_CmdBattleSails : BIN_CmdFullSails;
                }
            keys:
                switch (key) {
                    case BIN_PrevShot:
                    case BIN_PrevShotAlt:
                        if (!(g_gameFlags & GF_UnkPaused)) {
                            int shot = g_battleShips[0].selectedShotType;
                            int upgrades = g_battleShips[0].upgrades;
                            if (shot == SHT_Round && (upgrades & SU_GrapeShot)) {
                                SelectShot(SHT_Grape, BSND_GrapeShot);
                            } else if (shot == SHT_Round && (upgrades & SU_ChainShot)) {
                                SelectShot(SHT_Chain, BSND_ChainShot);
                            } else if (shot == SHT_Grape && (upgrades & SU_ChainShot)) {
                                SelectShot(SHT_Chain, BSND_ChainShot);
                            } else if (shot == SHT_Grape || shot == SHT_Chain) {
                                SelectShot(SHT_Round, BSND_RoundShot);
                            }
                        }
                        break;
                    case BIN_NextShot:
                        if (!(g_gameFlags & GF_UnkPaused)) {
                            int shot = g_battleShips[0].selectedShotType;
                            int upgrades = g_battleShips[0].upgrades;
                            if (shot == SHT_Round && (upgrades & SU_ChainShot)) {
                                SelectShot(SHT_Chain, BSND_ChainShot);
                            } else if (shot == SHT_Round && (upgrades & SU_GrapeShot)) {
                                SelectShot(SHT_Grape, BSND_GrapeShot);
                            } else if (shot == SHT_Chain && (upgrades & SU_GrapeShot)) {
                                SelectShot(SHT_Grape, BSND_GrapeShot);
                            } else if (shot == SHT_Chain || shot == SHT_Grape) {
                                SelectShot(SHT_Round, BSND_RoundShot);
                            }
                        }
                        break;
                    case BIN_Escape:
                        FUN_004b21a0(g_pPauseMenu, 9, 0, 0, 1);
                        for (int side = 0; side < BATTLE_SIDES; side++) {
                            for (int slot = 0; slot < BATTLE_MODEL_SLOTS; slot++) {
                                if (g_battleDeckModels[side][slot] != NULL) {
                                    const battleShip& ship = g_battleShips[side * BATTLE_SIDE_SLOTS + slot];
                                    ShowCrewOnDeck(g_battleDeckModels[side][slot], ship.crewCount, ship.type);
                                }
                            }
                        }
                        break;
                    case BIN_Fire:
                    case BIN_CmdFire:
                        if (!(g_gameFlags & GF_UnkPaused) && g_battleShips[0].cannonsLoaded != 0 &&
                            g_battleShips[0].hullDamage < s_wreckedDamage && g_battleShips[0].selectedShotType != s_noShot) {
                            FireCannon(0, 0, -1, -1);
                            RumblePad(1.0f, 0.4f, 600);
                        }
                        break;
                    case BIN_ZoomIn:
                    case BIN_ZoomInAlt:
                        g_unkZoomLevel--;
                        if (g_unkZoomLevel < -13) {
                            g_unkZoomLevel = -13;
                        }
                        break;
                    case BIN_ZoomOut:
                        g_unkZoomLevel++;
                        if (g_unkZoomLevel > 10) {
                            g_unkZoomLevel = 10;
                        }
                        break;
                    case BIN_Pause:
                    case BIN_CmdPause:
                        g_gameFlags ^= GF_UnkPaused;
                        if (g_gameFlags & GF_UnkPaused) {
                            g_audioManager.Pause(true, true);
                        } else {
                            g_audioManager.Resume(true);
                        }
                        break;
                    case BIN_ChainShot:
                    case BIN_CmdChainShot:
                        if (!(g_gameFlags & GF_UnkPaused) && (g_battleShips[0].upgrades & SU_ChainShot) &&
                            g_battleShips[0].selectedShotType != SHT_Chain) {
                            SelectShot(SHT_Chain, BSND_ChainShot);
                        }
                        break;
                    case BIN_GrapeShot:
                    case BIN_CmdGrapeShot:
                        if (!(g_gameFlags & GF_UnkPaused) && (g_battleShips[0].upgrades & SU_GrapeShot) &&
                            g_battleShips[0].selectedShotType != SHT_Grape) {
                            SelectShot(SHT_Grape, BSND_GrapeShot);
                        }
                        break;
                    case BIN_Keypad:
                        g_bKeypadSomething = !g_bKeypadSomething;
                        break;
                    case BIN_RoundShot:
                    case BIN_CmdRoundShot:
                        if (!(g_gameFlags & GF_UnkPaused) && g_battleShips[0].selectedShotType != SHT_Round) {
                            SelectShot(SHT_Round, BSND_RoundShot);
                        }
                        break;
                    case BIN_View:
                    case BIN_CmdView:
                        if (!(g_gameFlags & GF_UnkPaused) && g_boardingCounter == 0) {
                            g_gameFlags ^= GF_Unknown6;
                            g_chaseCameraHeading = g_battleShips[0].heading;
                            g_boardingCounter = 0;
                            g_unkZoomLevel = 0;
                            g_chaseCameraTurnRate = 0;
                            if (g_gameFlags & GF_Unknown6) {
                                SetCameraNearFar(g_pCamera, 250.0f, 25000.0f);
                            } else {
                                SetCameraNearFar(g_pCamera, 1000.0f, 100000.0f);
                            }
                        }
                        break;
                    case BIN_CmdFullSails:
                        if (!(g_gameFlags & GF_UnkPaused) && !(g_battleShips[0].flags & BSF_FullSails) &&
                            BattleShipSailChange(g_battleShips[0]) == 0) {
                            UnkAudio1(BSND_FullSails,
                                      NiPoint3((float)SceneX(g_battleShips[0].xPos), (float)SceneY(g_battleShips[0].yPos),
                                               (float)(int)g_pWater->m_height),
                                      -1, -1, -1, -1, 0, -1.0f, -1);
                            BattleShipSailChange(g_battleShips[0]) =
                                (short)(g_shipTypes[g_battleShips[0].type].size * 1000 / (g_battleShips[0].crewCount + 1));
                            g_battleShips[0].field_54 = BattleShipSailChange(g_battleShips[0]);
                        }
                        break;
                    case BIN_CmdBattleSails:
                        if (!(g_gameFlags & GF_UnkPaused) && (g_battleShips[0].flags & BSF_FullSails) &&
                            BattleShipSailChange(g_battleShips[0]) == 0) {
                            UnkAudio1(BSND_BattleSails,
                                      NiPoint3((float)SceneX(g_battleShips[0].xPos), (float)SceneY(g_battleShips[0].yPos),
                                               (float)(int)g_pWater->m_height),
                                      -1, -1, -1, -1, 0, -1.0f, -1);
                            BattleShipSailChange(g_battleShips[0]) =
                                (short)(g_shipTypes[g_battleShips[0].type].size * 250 / (g_battleShips[0].crewCount + 1));
                            g_battleShips[0].field_54 = BattleShipSailChange(g_battleShips[0]);
                        }
                        break;
                    case BIN_PadKeypadOff:
                        g_bKeypadSomething = 0;
                        break;
                    case BIN_PadKeypadOn:
                        g_bKeypadSomething = 1;
                        break;
                }
            } while (key != 0 && g_battleEndCode == BEC_Running);

            // The frame: the player's ship's sounds, the sea, the present; at most a frame each 31 ms (100 with
            // GF_Unknown5).
            FUN_004a5740(g_battleShips[0].speed, g_battleHullModels[0][0]);
            if (g_gameFlags & GF_UnkPaused) {
                FUN_004afdb0(0xff000000);
            }
            {
                char unkA;
                char unkB;
                int unkC;
                FUN_00463cd0(&unkA, &unkB, &unkC, 1);
            }
            if (g_shipBattleOutcome == SBO_Undecided) {
                FUN_004d0cd0(0, 0.0f, 0);
            }
            while ((int)(GetElapsedTimeMs() - frameStart) < ((g_gameFlags & GF_Unknown5) ? 100 : 31)) {
                Sleep(2);
            }
            if (!(g_gameFlags & GF_UnkPaused)) {
                g_battleFrame++;
                g_unkBattleTicks++;
            }
            g_unkBattleTimeOfDay = (g_battleFrame / 4 + 1200) % 2400;
            FUN_004add70(g_unkBattleTimeOfDay);
            if (g_battleEndCode == BEC_PlayAgain && (!g_bRealShipBattle || g_shipBattleOutcome == SBO_Undecided)) {
                break;
            }
            if (key == BIN_Escape || g_battleEndCode == BEC_Quit ||
                (g_bRealShipBattle && g_shipBattleOutcome != SBO_Undecided) || g_bQuitting) {
                goto leave;
            }
        }

        // The simulator's "play again": the same battle set up afresh.
        g_pWater->SetHeight(0);
        FUN_00480cd0();
        continue;

    leave:
        if (g_bRealShipBattle && g_shipBattleOutcome == SBO_SunkShip && g_ships[g_unkTargetShipIndex].crewCount >= 10) {
            FUN_004a5270();
            g_struct1.SetText("You manage to rescue @NUM seamen from the water. Would you like to add them to your "
                              "crew?\n Welcome aboard lads.\n We've got enough men.\n",
                              g_ships[g_unkTargetShipIndex].crewCount / (6 - GetCrewHappiness()) + 5);
            WordWrap(32, 0);
        }
        FUN_00480cd0();
        g_sinkingShipType = -1;
        kRegionN = 0;
        g_pWater->SetHeight(0);
        g_spSceneRoot->Update(0.0f, true);
        result = g_battleEndCode;
        break;

    surrender:
        // The enemy gives up without a fight: the plunder.
        {
            g_struct1.AppendText("The demoralized crew quickly surrenders. ");
            int shipIndex = g_battleShips[BATTLE_SIDE_SLOTS].shipIndex;
            const ship& prize = g_ships[shipIndex];
            switch (prize.stock.normal.gold / 500) {
                case 0:
                    g_struct1.AppendText("A modest pile of gold and plunder are yours for the taking!\n");
                    break;
                case 1:
                    g_struct1.AppendText("A healthy haul of gold and plunder are yours for the taking!\n");
                    break;
                default:
                    g_struct1.AppendText("A king's ransom in gold and plunder are yours for the taking!\n");
                    break;
            }
            WordWrap(40, 0);
            if (prize.nation < NAT_Pirate) {
                bool rich = shipIndex == -1 ? false : prize.stock.normal.gold / 500 >= 2;
                FUN_00485380(rich + 14, g_battleShips[BATTLE_SIDE_SLOTS].nation, 0);
            } else {
                int scene;
                if (shipIndex == -1 || prize.stock.normal.gold / 500 < 2) {
                    scene = PlunderSceneLight();
                } else {
                    scene = PlunderSceneLight() + 3;
                }
                FUN_00485380(scene, -1, 0);
            }
            g_unkMessageBoxAnchor = -0.5f;
            UnkShowMsgOrAskPlayer(g_windowWidth2 / 16, g_windowHeight2 / 16, aEmpty2, 0, (unsigned long)-1,
                                  (void*)FUN_004862a0, NULL, -1, 0, 0);
            FUN_004867b0();
            g_shipBattleOutcome = SBO_PlayerCapturedShip2;
            FUN_00480cd0();
            result = 0;
            break;
        }

    melee:
        // The crews fight it out: a duel on deck, or the captive villain's ship is simply taken.
        {
            FUN_00480cd0();
            switch (g_battleShips[BATTLE_SIDE_SLOTS].nation) {
                case NAT_Spanish:
                    g_struct1.SetText("Spaniards");
                    break;
                case NAT_English:
                    g_struct1.SetText("Englishmen");
                    break;
                case NAT_French:
                    g_struct1.SetText("Frenchmen");
                    break;
                case NAT_Dutch:
                    g_struct1.SetText("Dutchmen");
                    break;
                case NAT_Pirate:
                    g_struct1.SetText("Buccaneers");
                    break;
                case NAT_Indian:
                    g_struct1.SetText("Indians");
                    break;
            }
            int villain = -1;
            const ship& enemyShip = g_ships[g_battleShips[BATTLE_SIDE_SLOTS].shipIndex];
            if (enemyShip.flags & SF_HasTopPirate) {
                villain = enemyShip.stock.topPirate.topPirateOwner;
                int quest = g_topPirates[villain].villainQuestIndex;
                if (quest > 0) {
                    g_enemySpecialMove = (eDuelingSkill)g_villainQuests[quest].specialMove;
                    if (g_villainQuests[quest].villain >= V_Mendoza) {
                        g_struct1.SetText("@EVILNAME's crew", g_evilNames[g_villainQuests[quest].villain - V_Mendoza]);
                    } else if (g_villainQuests[quest].villain >= V_Chatterly) {
                        g_struct1.SetText("Mr. @NPCNAME's crew",
                                          g_criminalNames[g_villainQuests[quest].villain - V_Chatterly]);
                    } else {
                        g_struct1.SetText("@TOP10's crew", g_topPirateNames[villain]);
                    }
                }
            } else if (enemyShip.missionIndex > 0 && g_missions[enemyShip.missionIndex].villainQuestIndex > 0) {
                g_shipBattleOutcome = SBO_PlayerCapturedShip;
                result = 0;
                break;
            }
            int stage = 0;
            if (g_player.nShips > 1 && villain == -1) {
                stage = rand() % 2 + 1;
            }
            duelOutcome outcome;
            const duelOutcome* fought =
                Duel(stage, &outcome, g_battleShips[0].crewCount, g_battleShips[0].maneuverability,
                     g_battleShips[BATTLE_SIDE_SLOTS].crewCount, g_battleShips[BATTLE_SIDE_SLOTS].maneuverability + 1,
                     g_battleShips[BATTLE_SIDE_SLOTS].nation, (eVillain)villain, g_unkTargetShipIndex, NULL, NULL);
            g_battleShips[0].crewCount = fought->playerCrew;
            g_battleShips[BATTLE_SIDE_SLOTS].crewCount = fought->enemyCrew;
            if (fought->wonLost == DO_Won) {
                g_shipBattleOutcome = SBO_PlayerCapturedShip;
            } else if (g_player.nShips > 1 && g_battleShips[0].crewCount > 1) {
                g_shipBattleOutcome = SBO_PlayerShipSunk;
            } else {
                g_shipBattleOutcome = SBO_MaroonedOrImprisoned;
            }
            result = 0;
            break;
        }
    }
    SetCursor(oldCursor);
    return result;
}
