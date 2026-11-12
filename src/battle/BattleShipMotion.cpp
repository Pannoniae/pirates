#include "battle/BattleShipMotion.h"

#include <NiAVObject.h>
#include <NiPoint3.h>
#include <stdlib.h>

#include "core/String.h"
#include "core/TextFormat.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/ShipModelParts.h"
#include "render/ShipModelSetup.h"
#include "render/Sky.h"
#include "sailing/SailingLoop.h"
#include "terrain/LandscapeConfig.h"
#include "town/TownScene.h"

// Angles are the full circle in 2^32.
static const int s_angleQuarterTurn = 0x40000000;
static const int s_angleHalfTurn = (int)0x80000000;
static const int s_angleFiveDegrees = 0x38e38e3;

// Keypad buttons lit: the selected shot, and the sail setting.
static const unsigned int s_keypadRoundShot = 0x1000000;
static const unsigned int s_keypadChainShot = 0x10000;
static const unsigned int s_keypadGrapeShot = 0x400000;
static const int s_keypadFullSailsBit = 17;
static const int s_keypadBattleSailsBit = 23;

static const int s_battleButtonRadius = 10;
// Frames the cursor rests on the buttons before the label shows.
static const int s_battleButtonLabelDelay = 15;
static const float s_battleButtonScale = 25.0f;
static const int s_hudTextCentred = 4;
static const int s_compassTextSize = 50;
static const int s_buttonLabelTextSize = 67;

// The wake is drawn as quads between history samples s_wakeSegment apart, the last one ending at the oldest sample.
static const int s_wakeSegment = 15;
static const int s_wakeSegments = 7;

static const int s_splashSound = 45;
// A crewman's splash is placed this much lower (in tenths of the height's hundreds).
static const int s_crewmanSplashDepth = 40;

static __forceinline float AngleToDegrees(int angle)
{
    return (float)(angle * (360.0 / 4294967296.0));
}

static __forceinline unsigned int WakeColour(int age, int alpha)
{
    return (WAKE_LENGTH - age) * alpha / WAKE_LENGTH << 24 | 0xffffff;
}

bool IsLandAt(int x, int y)
{
    if ((int)g_pUnkCameraController->GetGroundHeight(true, (float)x, (float)y, true) != 0
        || g_pUnkCameraController->IsSurfaceTypeAt((float)x, (float)y, g_battleLandSurfaces, false)) {
        return true;
    }
    return false;
}

void DrawBattleButtons()
{
    unsigned int lit = 0;
    if (g_battleShips[0].selectedShotType == SHT_Round) {
        lit = s_keypadRoundShot;
    } else if (g_battleShips[0].selectedShotType == SHT_Chain) {
        lit = s_keypadChainShot;
    } else if (g_battleShips[0].selectedShotType == SHT_Grape) {
        lit = s_keypadGrapeShot;
    }
    if (HIWORD(g_battleShips[0].field_50) == 0) {
        lit |= 1 << ((g_battleShips[0].flags & BSF_FullSails) ? s_keypadFullSailsBit : s_keypadBattleSailsBit);
    }
    kKeypad(lit, 0, 2);

    String label;
    g_hoveredBattleButton = -1;
    int hoverFramesBefore = g_battleButtonHoverFrames;
    g_strBuffer[0] = '\0';
    int labelX;
    int labelY;
    for (BattleButton* button = g_battleButtons; button->id != -1; button++) {
        int id = button->id;
        int x = button->x / 4 + g_windowWidth2 / 2;
        int y = button->y / 4 - g_windowHeight2 / 4 + g_windowHeight2 / 2;
        bool hovered = false;
        if (GetRoughDistanceFromComponents(kCursorX - x + 1, kCursorY - y + 1) <= s_battleButtonRadius) {
            g_battleButtonHoverFrames++;
            hovered = true;
            g_hoveredBattleButton = id;
            labelX = x;
            labelY = y;
        }
        int windSpeed = g_unkWindSpeed;
        if (id == BB_Compass) {
            int left = g_windowWidth2 / 10 + 8;
            int top = g_windowHeight2 - g_windowHeight2 / 6;
            DrawSceneModelScaled(&g_battleCompassFrame, left - 79, top - 78, 62.5f);
            int windAngle;
            if (g_gameFlags & GF_Unknown6) {
                kHudModel(&g_battleCompassRose, left, top, 25.0f, AngleToDegrees(-g_battleShips[0].heading));
                windAngle = g_windFromHeading - g_battleShips[0].heading - s_angleHalfTurn;
            } else {
                kHudModel(&g_battleCompassRose, left, top, 25.0f, AngleToDegrees(1));
                windAngle = g_windFromHeading + s_angleHalfTurn;
            }
            kHudModel(&g_battleWindArrow, left, top, (float)(windSpeed / 2 + 10), AngleToDegrees(windAngle));
            g_struct1.SetText("@NUM knots", windSpeed);
            g_unkDisplayedMessage = s_compassTextSize;
            DrawHudText(NULL, g_strBuffer, left, g_windowHeight2 / 20 + top, g_unkDisplayedMessage, -1,
                        s_hudTextCentred, -1, 0);
        } else if (id == BB_Sails) {
            DrawSceneModelScaled(&g_sailButtonModels[g_player.gameFlags & PGF_FullSails][!hovered], x, y,
                                 s_battleButtonScale);
            if (hovered) {
                g_struct1.SetText((g_player.gameFlags & PGF_FullSails) ? "Full Sails" : "Battle Sails");
                label = g_strBuffer;
            }
        } else if (id == BB_Status) {
            DrawSceneModelScaled(&g_statusButtonModels[hovered], x, y, s_battleButtonScale);
            if (hovered) {
                g_struct1.SetText("Status");
                label = g_strBuffer;
            }
        } else {
            DrawSceneModelScaled(&g_battleButtonModels[id], x, y, s_battleButtonScale);
        }
    }
    if (g_battleButtonHoverFrames > hoverFramesBefore) {
        if (g_battleButtonHoverFrames > s_battleButtonLabelDelay && label.Length() != 0) {
            g_unkDisplayedMessage = s_buttonLabelTextSize;
            DrawHudText(NULL, label.m_chars, labelX, labelY - 16, g_unkDisplayedMessage, -1, s_hudTextCentred, -1, 0);
        }
    } else {
        g_battleButtonHoverFrames = 0;
    }
}

bool DrawBowFroth(SceneModel* model, int side, int slot)
{
    NiPoint3 froth;
    FUN_004c1000(model, "Dummy_bowfroth", &froth);
    if (froth == NiPoint3::ZERO) {
        return false;
    }
    float scale = model->GetRoot()->GetScale();
    const battleShip& ship = g_battleShips[side * BATTLE_SIDE_SLOTS + slot];
    int z = (int)froth.z;
    int y = (int)froth.y;
    int x = (int)froth.x;
    FUN_004bbc10(&g_bowFrothModel, x, y, z, ship.heading - s_angleHalfTurn, 0, 0, -1, g_currentScaledInputLogTimeMs,
                 (int)(scale * g_bowFrothScales[ship.type % SHIP_KINDS] * 100.0f));
    FUN_004bbc10(&g_bowWaveModels[ship.type % SHIP_KINDS], x, y, z, ship.heading - s_angleHalfTurn, 0, 0, -1,
                 g_currentScaledInputLogTimeMs, (int)(scale * g_bowWaveScales[ship.type % SHIP_KINDS] * 100.0f));
    return true;
}

void DrawShipWake(SceneModel* model, int side, int slot, int frame)
{
    if (model != NULL) {
        DrawBowFroth(model, side, slot);
    }
    if (!(g_gameFlags & GF_UnkPaused)) {
        battleShip& ship = g_battleShips[side * BATTLE_SIDE_SLOTS + slot];
        for (int i = WAKE_LENGTH - 1; i > 0; i--) {
            ship.field_70[i] = ship.field_70[i - 1];
            ship.field_1D8[i] = ship.field_1D8[i - 1];
            ship.field_340[i] = ship.field_340[i - 1];
        }
        int heading = ship.heading;
        int offset = g_shipTypes[ship.type].size * 1000 / 25 / 4;
        ship.field_70[0] = ship.xPos / 100 / 4 + SafeGetAxisAlignedDistance(heading, offset) + g_unkPlayerXMed;
        ship.field_1D8[0] =
            ship.yPos / 100 / 4 + SafeGetAxisAlignedDistance(heading + s_angleQuarterTurn, offset) + g_unkPlayerYMed;
        ship.field_340[0] = heading;
    }

    int phase = frame % s_wakeSegment;
    int shipIndex = side * BATTLE_SIDE_SLOTS + slot;
    int prevX = g_battleShips[shipIndex].field_70[0];
    int prevY = g_battleShips[shipIndex].field_1D8[0];
    int prevHeading = g_battleShips[shipIndex].field_340[0];
    int v = 0;
    for (int segment = 0; segment < s_wakeSegments; segment++) {
        int age = segment * s_wakeSegment + phase;
        int prevAge = age - s_wakeSegment;
        int z = segment + 2;
        if (segment == s_wakeSegments - 1) {
            v = phase * 1000 / s_wakeSegment;
            age = WAKE_LENGTH - 1;
        }
        int heading = g_battleShips[shipIndex].field_340[age];
        int x = g_battleShips[shipIndex].field_70[age];
        int y = g_battleShips[shipIndex].field_1D8[age];

        int prevHalfWidth = (g_shipTypes[g_battleShips[shipIndex].type].size + prevAge) * 1000 / 12 / 15 / 4;
        int halfWidth = (g_shipTypes[g_battleShips[shipIndex].type].size + age) * 1000 / 12 / 15 / 4;
        if (segment == 0) {
            prevHalfWidth = halfWidth / 2;
            prevAge = 0;
        }
        int prevLeft = prevHeading - s_angleQuarterTurn;
        int x0 = SafeGetAxisAlignedDistance(prevLeft, prevHalfWidth) + prevX;
        int y0 = SafeGetAxisAlignedDistance(prevLeft + s_angleQuarterTurn, prevHalfWidth) + prevY;
        int prevRight = prevHeading + s_angleQuarterTurn;
        int x1 = SafeGetAxisAlignedDistance(prevRight, prevHalfWidth) + prevX;
        int y1 = SafeGetAxisAlignedDistance(prevRight + s_angleQuarterTurn, prevHalfWidth) + prevY;
        int right = heading + s_angleQuarterTurn;
        int x2 = SafeGetAxisAlignedDistance(right, halfWidth) + x;
        int y2 = SafeGetAxisAlignedDistance(right + s_angleQuarterTurn, halfWidth) + y;
        int left = heading - s_angleQuarterTurn;
        int x3 = SafeGetAxisAlignedDistance(left, halfWidth) + x;
        int y3 = SafeGetAxisAlignedDistance(left + s_angleQuarterTurn, halfWidth) + y;
        unsigned int colour = WakeColour(age, 160);
        unsigned int prevColour = WakeColour(prevAge, 160);
        FUN_004be9c0(g_wakeMaterial, x3, y3, z, x0, y0, z, x1, y1, z, x2, y2, z, 0, v, 0, 1000, 1000, 1000, 1000, v,
                     colour, prevColour, prevColour, colour);
        colour = WakeColour(age, 255);
        prevColour = WakeColour(prevAge, 255);
        FUN_004be9c0(g_wakeFoamMaterial, x3, y3, z, x0, y0, z, x1, y1, z, x2, y2, z, 0, v, 0, 1000, 1000, 1000, 1000,
                     v, colour, prevColour, prevColour, colour);

        int prevFoamWidth = (prevAge / 2 + g_shipTypes[g_battleShips[shipIndex].type].size + 8) * 1000 / 20 / 15 / 4;
        int foamWidth = (age / 2 + g_shipTypes[g_battleShips[shipIndex].type].size + 8) * 1000 / 20 / 15 / 4;
        if (segment == 0) {
            prevFoamWidth = foamWidth;
            prevAge = 0;
        }
        x0 = SafeGetAxisAlignedDistance(prevLeft, prevFoamWidth) + prevX;
        y0 = SafeGetAxisAlignedDistance(prevLeft + s_angleQuarterTurn, prevFoamWidth) + prevY;
        x1 = SafeGetAxisAlignedDistance(prevRight, prevFoamWidth) + prevX;
        y1 = SafeGetAxisAlignedDistance(prevRight + s_angleQuarterTurn, prevFoamWidth) + prevY;
        x2 = SafeGetAxisAlignedDistance(right, foamWidth) + x;
        y2 = SafeGetAxisAlignedDistance(right + s_angleQuarterTurn, foamWidth) + y;
        x3 = SafeGetAxisAlignedDistance(left, foamWidth) + x;
        y3 = SafeGetAxisAlignedDistance(left + s_angleQuarterTurn, foamWidth) + y;
        prevColour = WakeColour(prevAge, 255);
        FUN_004be9c0(g_wakeFoamMaterial, x3, y3, z, x0, y0, z, x1, y1, z, x2, y2, z, 0, v, 0, 1000, 1000, 1000, 1000,
                     v, colour, prevColour, prevColour, colour);

        prevX = x;
        prevY = y;
        prevHeading = heading;
    }
}

void SpawnBattleEffect(int x, int y, int z, int angleX, int angleY, int angleZ, int kind)
{
    for (int i = 0; i < BATTLE_EFFECT_COUNT; i++) {
        BattleEffect& effect = g_battleEffects[i];
        if (effect.x == 0) {
            effect.x = x;
            effect.y = y;
            effect.z = z;
            effect.angleX = angleX;
            effect.angleY = angleY;
            effect.angleZ = angleZ;
            effect.age = 1;
            effect.kind = kind;
            return;
        }
    }
}

void BlastOverboard(int type, int x, int y, int height, int slow, int splashSometimes)
{
    int i = rand() % DEBRIS_COUNT;
    BattleDebris& debris = g_debris[i];
    if (debris.x != 0) {
        return;
    }
    if (g_debrisModels[i] != NULL) {
        delete g_debrisModels[i];
        g_debrisModels[i] = NULL;
    }
    switch (type) {
        case DBT_PlayerCrewman:
            g_debrisModels[i] =
                new SceneModel(g_battleModelParent, "crewman_in_water_a.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            FUN_004bc9c0(g_debrisModels[i], g_nationCodes[NAT_Pirate]);
            break;
        case DBT_EnemyCrewman:
            g_debrisModels[i] =
                new SceneModel(g_battleModelParent, "crewman_in_water_a.kfm", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            FUN_004bc9c0(g_debrisModels[i], g_nationCodes[g_battleShips[BATTLE_SIDE_SLOTS].nation]);
            break;
        case DBT_CannonBarrel:
            g_debrisModels[i] = new SceneModel(g_battleModelParent, "cannon_barrel.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DBT_CannonTruck:
            g_debrisModels[i] = new SceneModel(g_battleModelParent, "cannon_truck.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
        case DBT_Barrel:
            g_debrisModels[i] = new SceneModel(g_battleModelParent, "barrel_01.nif", 0, 0, 0, 0, -1, 0, 0, 0, 0);
            break;
    }
    debris.type = type;
    g_unkDebrisThrownCount++;
    debris.x = x;
    debris.y = y;
    debris.height = height;
    debris.velocity[0] = rand() % 300 - 150;
    debris.velocity[1] = -50 - rand() % 100;
    debris.velocity[2] = rand() % 100 + 250;
    debris.rotation[0] = 0;
    debris.rotation[1] = 0;
    debris.rotation[2] = 0;
    debris.rotation[2] = rand() % 72 * s_angleFiveDegrees;
    debris.spin[1] = rand() % 10 * s_angleFiveDegrees / 2;
    debris.spin[0] = rand() % 10 * s_angleFiveDegrees / 2;
    debris.spin[2] = rand() % 10 * s_angleFiveDegrees / 3;
    debris.ticksInWater = 0;
    if (debris.type == DBT_CannonBarrel) {
        debris.velocity[2] /= 2;
        debris.velocity[0] /= 2;
        debris.velocity[1] /= 2;
    }
    if (slow) {
        debris.spin[2] = 0;
        debris.velocity[2] /= 2;
    }
    int splashDepth = 0;
    if (debris.type == DBT_PlayerCrewman || debris.type == DBT_EnemyCrewman) {
        splashDepth = s_crewmanSplashDepth;
    }
    if (type == DBT_PlayerCrewman || debris.type == DBT_EnemyCrewman) {
        if (!splashSometimes || rand() % 2 != 0) {
            NiPoint3 splash((float)(debris.x / 100 / 4 + g_unkPlayerXMed),
                            (float)(debris.y / 100 / 4 + g_unkPlayerYMed),
                            ((debris.height / 100 + 1) * 10 - splashDepth) * 0.25f);
            FUN_00488b00(&debris.splashSound, s_splashSound, splash, -1, -1, -1, -1, -1.0f, -1);
        }
    }
}

int GetPointOfSailSpeed(int shipHeading, int windFromHeading, eShipType shipType)
{
    int angle = shipHeading - windFromHeading;
    if (angle < 0) {
        angle = -angle;
    }
    angle = (angle >> 20) + 128;
    if (angle < 0) {
        angle = 0;
    }
    int fraction = angle & 0xff;
    const signed char* speeds = &g_pointsOfSail[shipType % SHIP_KINDS][angle >> 8];
    int speed0 = speeds[0];
    int speed1 = speeds[1];
    if (Sign(speed0) != Sign(speed1)) {
        if (fraction >= 128) {
            return speed1 * 100;
        }
        return speed0 * 100;
    }
    return ((256 - fraction) * speed0 + speed1 * fraction) * 100 / 256;
}
