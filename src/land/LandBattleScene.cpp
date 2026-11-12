#include "land/LandBattleScene.h"

#include <math.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <NiMain.h>

#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "land/LandBattleGrid.h"
#include "land/LandBattleInput.h"
#include "land/LandBattleSetup.h"
#include "platform/MovieAndGamepad.h"
#include "render/BackgroundObjects.h"
#include "render/HudDraw.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"
#include "render/ShipModelParts.h"
#include "render/Sky.h"
#include "render/Water.h"
#include "terrain/LandscapeConfig.h"
#include "terrain/Terrain.h"
#include "town/TownScene.h"

static const int s_landBumpSound = 0xab;           // a player's unit walks into rocks or a cell it cannot take
static const int s_landVolleyMs = 5000;
static const float s_landStickThreshold = 0.35f;
static const int s_landArrowSize = 45;
static const unsigned int s_landTownFlagModelFlags = 0x20000;
static const int s_landMaxPlacementFailures = 1000;

void OrderLandUnit(int side, int index, int direction)
{
    ClearLandMoveSquares();
    if (g_landActiveSide == 0 && g_landSelectedUnit != -1 && g_landUnits[0][g_landSelectedUnit].destX > 0) {
        return;
    }
    LandUnit& unit = g_landUnits[side][index];
    if (side == 0) {
        g_cameraTargetX = unit.figureX[0];
        g_cameraTargetY = unit.figureY[0];
    } else if (unit.flags & (LUF_Visible | LUF_Charging)) {
        if (!(unit.flags & (LUF_Firing | LUF_Charging)) || unit.target == -1) {
            g_cameraTargetX = (unit.figureX[0] + g_landCameraX) / 2;
            g_cameraTargetY = (unit.figureY[0] + g_landCameraY) / 2;
        } else {
            const LandUnit& target = g_landUnits[1 - side][unit.target];
            g_cameraTargetX = (target.figureX[0] + unit.figureX[0]) / 2;
            g_cameraTargetY = (target.figureY[0] + unit.figureY[0]) / 2;
        }
    }
    unit.flags &= ~LUF_Unk80;

    if (direction == -1) {
        unit.flags |= LUF_Firing;
        for (int f = 0; f < LAND_FIGURES_PER_UNIT; f++) {
            unit.figureReload[f] = rand1(g_landUnitTypes[unit.type].reload * 10);
            unit.flags &= ~(LUF_FigureFired << f);
        }
        g_landSelectedUnit = -1;
        g_landCombatResolveTime = GetElapsedMs() + s_landVolleyMs;
        unit.flags |= LUF_Done;
        unit.movesLeft = 0;
        return;
    }
    if (side == 0 && GetAsyncKeyState(VK_CONTROL)) {
        unit.facing = direction;
        unit.figureHeading[0] = direction << 29;
        unit.heading = direction << 29;
        g_landSelectedUnit = -1;
        return;
    }

    int x = unit.gridX + g_dirToXOffset[direction];
    int y = unit.gridY + g_dirToYOffset[direction];
    if (FindLandUnitAt(x, y, -1) == -1 && x >= 0 && x < LAND_GRID_SIZE && y >= 0 && y < LAND_GRID_SIZE) {
        int cellX = x * LAND_CELL_SIZE + g_landOriginX;
        int cellY = y * LAND_CELL_SIZE + g_landOriginY;
        unit.destX = unit.x = cellX;
        unit.destY = unit.y = cellY;
        if (GetLandTerrainAtCell(x, y) == LT_Blocked) {
            if (side == 0) {
                UnkPlaySound1(0, -1, -1, s_landBumpSound, -1, -1, -1.0f);
            }
            unit.destX = 0;
            if (side == 0) {
                return;
            }
            unit.movesLeft = 0;
            unit.stepCounter = -99;
            unit.flags |= LUF_Done;
            return;
        }
        unit.gridX = x;
        unit.gridY = y;
        unit.facing = direction;
        if (side == 0) {
            g_cameraTargetX = cellX;
            g_cameraTargetY = cellY;
        }
        // Forest ends the move, except for the natives.
        if (GetLandTerrain(cellX, cellY) != LT_Forest || unit.type == LUT_NativeArchers
            || unit.type == LUT_NativeScouts) {
            unit.stepCounter--;
            unit.movesLeft--;
            if (unit.movesLeft <= 0) {
                unit.flags |= LUF_Done;
            }
        } else {
            unit.movesLeft = 0;
            unit.stepCounter = -99;
            unit.flags |= LUF_Done;
        }
    } else {
        int enemyIndex = FindLandUnitAt(x, y, 1 - side);
        if (enemyIndex != -1 && !(g_landUnits[1 - side][enemyIndex].flags & (LUF_Charging | LUF_Engaged))) {
            LandUnit& enemy = g_landUnits[1 - side][enemyIndex];
            unit.destX = enemy.x;
            unit.destY = enemy.y;
            unit.facing = direction;
            unit.flags |= LUF_Charging | LUF_Engaged;
            if (!(enemy.flags & LUF_Visible)) {
                enemy.flags |= LUF_Ambushed;
            }
            enemy.flags |= LUF_Charging | LUF_StayVisible | LUF_Visible;
            unit.target = enemyIndex;
            for (int f = 0; f < LAND_FIGURES_PER_UNIT; f++) {
                unit.figureReload[f] = rand() % 20;
                enemy.figureReload[f] = rand() % 20;
            }
            unit.stepCounter--;
            g_landCombatResolveTime = 0;
            unit.movesLeft -= 2 - (GetLandTerrain(enemy.x, enemy.y) != LT_Forest);
            if (side == 0) {
                g_cameraTargetX = unit.destX;
                g_cameraTargetY = unit.destY;
            }
        } else if (side == 0) {
            UnkPlaySound1(0, -1, -1, s_landBumpSound, -1, -1, -1.0f);
        } else {
            unit.movesLeft = 0;
            unit.stepCounter = -99;
            unit.flags |= LUF_Done;
        }
    }

    if (unit.destX > 0) {
        if (!(unit.flags & LUF_StayVisible)) {
            unit.flags &= ~LUF_Visible;
        }
        unit.flags &= ~LUF_StayVisible;
    }
    unit.flags &= ~LUF_UnderFire;
    if (side == 0 && unit.gridX >= g_landTownY - 4) {
        unit.flags |= LUF_Visible | LUF_StayVisible;
    }
    if (g_landActiveSide == 1 || (g_landActiveSide == 0 && g_landSelectedUnit != -1 && unit.movesLeft <= 0)) {
        g_landSelectedUnit = -1;
    }
    ClearLandMoveSquares();
}

void RunLandUnitAI(int side, int index)
{
    LandUnit& unit = g_landUnits[side][index];
    if (unit.movesLeft <= 0 || unit.panic >= LAND_ROUTED) {
        unit.flags |= LUF_Done;
        unit.movesLeft = 0;
        g_landSelectedUnit = -1;
        return;
    }

    // The target: the nearest enemy in sight (melee units shun the ones in forest and the ones steadier than they
    // are), else the nearest one last seen.
    unsigned int seen = 0;
    unit.targetDistance = 0x7fff;
    unit.target = -1;
    for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
        LandUnit& enemy = g_landUnits[1 - side][i];
        if (enemy.type == -1 || enemy.liveFigures == 0 || enemy.panic >= LAND_ROUTED) {
            continue;
        }
        int enemyX = enemy.figureX[0];
        int enemyY = enemy.figureY[0];
        if (HasLineOfSight(unit.figureX[0], unit.figureY[0], enemyX, enemyY, side, index)
            || (enemy.flags & LUF_Firing)) {
            enemy.flags |= LUF_Visible | LUF_StayVisible;
            enemy.lastSeenX = enemyX;
            enemy.lastSeenY = enemyY;
            seen |= 1 << i;
        }
        if (enemy.flags & LUF_Visible) {
            char range = g_landUnitTypes[unit.type].range;
            if (range == 0 || (seen & (1 << i))) {
                int distance = GetRoughDistanceFromComponents(enemyX - unit.figureX[0], enemyY - unit.figureY[0]);
                if (enemy.flags & LUF_ReachedGate) {
                    distance /= 2;
                }
                char melee = g_landUnitTypes[unit.type].melee;
                if (melee >= 5 && GetLandTerrain(enemy.lastSeenX, enemy.lastSeenY) == LT_Forest && distance > 1000) {
                    distance += 3000;
                }
                if (range == 0
                    && enemy.panic / 25 + melee < g_landUnitTypes[enemy.type].melee + unit.panic / 25) {
                    distance += 3000;
                }
                if (distance < unit.targetDistance) {
                    unit.target = i;
                    unit.targetDistance = distance;
                }
                continue;
            }
        }
        if (enemy.lastSeenX != 0) {
            int distance = GetRoughDistanceFromComponents(enemy.lastSeenX - unit.figureX[0],
                                                          enemy.lastSeenY - unit.figureY[0])
                           + 2000;
            if (distance < unit.targetDistance) {
                unit.target = i;
                unit.targetDistance = distance;
            }
            if (distance < 3000) {
                enemy.lastSeenX = 0;
            }
        }
    }
    // Computed and not used (u022 does the same).
    int nearestFriend = 0xffffff;
    for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
        const LandUnit& other = g_landUnits[side][i];
        if (other.type != -1 && other.liveFigures != 0 && other.panic < LAND_ROUTED && i != index) {
            int distance = GetRoughDistanceFromComponents(other.figureX[0] - unit.figureX[0],
                                                          other.figureY[0] - unit.figureY[0]);
            if (distance < nearestFriend) {
                nearestFriend = distance;
            }
        }
    }

    if (unit.target == -1) {
        if (unit.gridX > 4) {
            OrderLandUnit(side, index, 6);
        }
        unit.stepCounter = -99;
        unit.movesLeft = 0;
        return;
    }

    const LandUnit& enemy = g_landUnits[1 - side][unit.target];
    int dx = enemy.figureX[0] - unit.figureX[0];
    int dy = enemy.figureY[0] - unit.figureY[0];
    int heading = GetHeadingFromVector(dx, dy);
    unit.targetDistance = GetRoughDistanceFromComponents(dx, dy);
    char range = g_landUnitTypes[unit.type].range;
    const LandUnitType& enemyType = g_landUnitTypes[enemy.type];
    unit.destX = 0;
    if (unit.targetDistance < range * 1000 + 500 && (seen & (1 << unit.target))
        && (enemyType.range <= range || g_landUnitTypes[unit.type].melee <= enemyType.melee
            || unit.panic > enemy.panic + 20)) {
        // In range and seen: stand and fire, unless outranged by a weaker, steadier enemy.
        unit.destX = 0;
    } else {
        if (range == 0 || range < enemyType.range) {
            unit.destX = enemy.figureX[0];
            unit.destY = enemy.figureY[0];
            unit.aiGoalX = enemy.gridX;
            unit.aiGoalY = enemy.gridY;
        }
        if (range != 0
            && ((enemy.flags & LUF_ReachedGate) || !(seen & (1 << unit.target))
                || (range > enemyType.range && unit.panic < 20))) {
            unit.destX = enemy.figureX[0];
            unit.destY = enemy.figureY[0];
            unit.aiGoalX = enemy.gridX;
            unit.aiGoalY = enemy.gridY;
        }
        // Cavalry does not ride into forest at shooters that can reach it.
        if (unit.type == LUT_Cavalry && g_landTerrain[enemy.gridX][enemy.gridY] == LT_Forest
            && enemy.type != LUT_Gunmen && unit.targetDistance < (enemyType.range + 2) * 1000) {
            unit.destX = 0;
            unit.aiGoalX = 0;
        }
    }

    if (unit.destX == 0) {
        if (abs(heading - unit.figureHeading[0]) > 0x15555555) {
            unit.figureHeading[0] = heading;
        }
        OrderLandUnit(side, index, -1);
        return;
    }
    int direction = GetLandPathDirection(unit.gridX, unit.gridY, unit.aiGoalX, unit.aiGoalY);
    unit.destX = 0;
    if (side != 0 && direction == -1) {
        unit.stepCounter = -99;
        unit.movesLeft = 0;
    }
    OrderLandUnit(side, index, direction);
}

void ClearLandMoveSquares()
{
    for (int x = 0; x < LAND_GRID_SIZE; x++) {
        for (int y = 0; y < LAND_GRID_SIZE; y++) {
            g_pLandGround->SetCell(LGL_Move, x, y, false, 1.0f);
            g_pLandGround->SetCell(LGL_Attack, x, y, false, 1.0f);
        }
    }
}

void SelectNextLandUnit(bool force)
{
    if ((g_gameFlags & GF_UnkPaused) || g_landBattleOutcome != 0) {
        return;
    }
    if (!force && g_landActiveSide == 0 && g_landSelectedUnit != -1
        && g_landUnits[0][g_landSelectedUnit].movesLeft > 0) {
        return;
    }
    g_landMessageTimer = -1;
    g_landSelectedUnit = g_landNextUnit;
    g_landFireTargetIndex = -1;
    ClearLandMoveSquares();
    int side = g_landActiveSide;
    LandUnit& unit = g_landUnits[side][g_landSelectedUnit];
    if ((unit.panic < LAND_ROUTED && !(unit.flags & (LUF_Firing | LUF_Engaged))) || unit.movesLeft <= 0) {
        if (unit.movesLeft > 0) {
            if (side != 0) {
                RunLandUnitAI(side, g_landSelectedUnit);
            }
            return;
        }
        unit.flags |= LUF_Done;
    }
    for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
        int next = (g_landNextUnit + i) % LAND_UNITS_PER_SIDE;
        const LandUnit& candidate = g_landUnits[side][next];
        if (!(candidate.flags & LUF_Done) && candidate.movesLeft > 0 && candidate.figures > 0
            && candidate.panic < LAND_ROUTED) {
            g_landSelectedUnit = next;
            if (side != 0) {
                RunLandUnitAI(side, next);
                return;
            }
            if (next != -1) {
                g_cameraTargetX = g_landUnits[side][next].figureX[0];
                g_cameraTargetY = g_landUnits[side][next].figureY[0];
            }
            return;
        }
    }
    StartLandTurn(1 - side);
}

void DrawLandGamepadArrow()
{
    float stickX = g_gamepads.pads[g_activeGamepadPort].channels[GPAD_LEFT_X].value;
    float stickY = g_gamepads.pads[g_activeGamepadPort].channels[GPAD_LEFT_Y].value;
    unsigned int heading = 0;
    int offsetX = 0;
    int offsetY = 0;
    int direction = 0;
    if (stickX > s_landStickThreshold) {
        offsetY = -500;
        if (stickY > s_landStickThreshold) {
            heading = 0x20000000;
            offsetX = 500;
            direction = 3;
        } else if (stickY < -s_landStickThreshold) {
            heading = 0x60000000;
            offsetX = -500;
            direction = 5;
        } else {
            heading = 0x40000000;
            direction = 4;
        }
    } else if (stickX < -s_landStickThreshold) {
        offsetY = 500;
        if (stickY > s_landStickThreshold) {
            heading = 0xe0000000;
            offsetX = 500;
            direction = 1;
        } else if (stickY < -s_landStickThreshold) {
            heading = 0xa0000000;
            offsetX = -500;
            direction = 7;
        } else {
            heading = 0xc0000000;
            direction = 0;
        }
    } else if (stickY > s_landStickThreshold) {
        heading = 0;
        offsetX = 500;
        direction = 2;
    } else if (stickY < -s_landStickThreshold) {
        heading = 0x80000000;
        offsetX = -500;
        direction = 6;
    }
    if (fabs(stickX) + fabs(stickY) >= s_landStickThreshold) {
        const LandUnit& unit = g_landUnits[g_landPlayerSide][g_landSelectedUnit];
        if (FindLandUnitAt(unit.gridX + g_dirToXOffset[direction], unit.gridY + g_dirToYOffset[direction], -1)
            == -1) {
            const LandUnit& selected = g_landUnits[g_landActiveSide][g_landSelectedUnit];
            FUN_004c1ac0(g_landProjectedModel, selected.figureX[0] + offsetX, selected.figureY[0] + offsetY,
                         heading + 0x40000000, s_landArrowSize, "XLandBattleArrow.dds", false);
        }
    }
}

void GenerateLandTerrain()
{
    int x = -1;
    int y = -1;
    int kind = 0;
    memset(g_landTerrain, 0, sizeof(g_landTerrain));
    // Random walks that alternate between forest and rocks; the cells around the gate stay forest.
    for (int steps = 170; steps != 0; steps--) {
        if (x < 0 || y < 0 || x >= LAND_GRID_SIZE || y >= LAND_GRID_SIZE || rand() % 5 == 0) {
            x = rand() % LAND_GRID_SIZE;
            y = rand() % LAND_GRID_SIZE;
            kind ^= 1;
        } else {
            g_landTerrain[x][y] = (kind % 2 == 0) + LT_Forest;
            if (GetRoughDistanceFromComponents(x - LAND_GATE_GRID_X, y - LAND_GATE_GRID_Y) < 3) {
                g_landTerrain[x][y] = LT_Forest;
            }
            if (rand() % 2 != 0) {
                x += rand() % 2 != 0 ? 1 : -1;
            } else {
                y += rand() % 2 != 0 ? 1 : -1;
            }
        }
    }
    // The town at the right edge (wider at the native village), the wall beside the gate, and the sea.
    for (int gx = 0; gx < LAND_GRID_SIZE; gx++) {
        for (int gy = 0; gy < LAND_GRID_SIZE; gy++) {
            if (((gy >= 6 && gy <= 10) || (g_landNativeVillage && gy >= 4 && gy <= 10)) && gx >= 14) {
                g_landTerrain[gx][gy] = LT_BlockedBare;
            } else if (gx == LAND_GATE_GRID_X) {
                if (gy == 7 || gy == 8) {
                    g_landTerrain[LAND_GATE_GRID_X][gy] = LT_BlockedBare;
                } else if (gy == LAND_GATE_GRID_Y) {
                    g_landTerrain[LAND_GATE_GRID_X][LAND_GATE_GRID_Y] = LT_Open;
                }
            }
            if ((int)g_pUnkCameraController->GetGroundHeight(
                    true, (float)((g_landGridOriginX + gx - 8) * LAND_CELL_SIZE),
                    (float)((g_landGridOriginY + gy - 8) * LAND_CELL_SIZE), true)
                <= 0) {
                g_landTerrain[gx][gy] = LT_BlockedBare;
            }
        }
    }
}

void SetUpLandBattle(int city)
{
    WaitCursor waitCursor;
    FUN_0043a240();
    g_landSavedGameFlags = g_gameFlags;
    g_spUnkTimeOfDay = FUN_00500600("landbattle_light.nif");
    g_landShowGrid = g_difficulty == 0;
    g_landNativeVillage = city == LAND_NATIVE_VILLAGE;
    g_landReachedGate = false;
    g_timeOfDay = 1200;
    FUN_004add70(1200);
    g_landWaterWasShown = g_pWater->m_bShown;
    g_landOriginX = (g_landGridOriginX - 8) * LAND_CELL_SIZE;
    g_landOriginY = (g_landGridOriginY - 8) * LAND_CELL_SIZE;
    g_bUnkSceneLightsAttached = 1;
    g_pWater->Show();

    LandscapeManager* landscape = g_pUnkCameraController;
    landscape->m_unk10 = landscape->m_unk14;
    g_landGateX = (g_landTownX + g_landGridOriginX - 10) * LAND_CELL_SIZE;
    g_landGateY = (g_landTownY + g_landGridOriginY - 7) * LAND_CELL_SIZE;
    landscape->m_framesSinceStreaming = 10;
    landscape->m_bForceStreaming = true;
    if (g_gameFlags & GF_InLandingParty) {
        FUN_004e8ea0(landscape);
    }
    int townX = (g_landTownX + 1) * LAND_CELL_SIZE + g_landOriginX;
    int townY = g_landTownY * LAND_CELL_SIZE + 334 + g_landOriginY;
    float townZ = (float)(int)g_pUnkCameraController->GetGroundHeight(true, (float)townX, (float)townY, true);
    FUN_004ed370(g_pUnkCameraController, false, (float)townX, (float)townY, townZ, 2000.0f);
    if (g_landNativeVillage) {
        FUN_004ed370(g_pUnkCameraController, false, (float)(g_landTownX * LAND_CELL_SIZE + g_landOriginX),
                     ((float)g_landTownY - 2.75f) * 1000.0f + (float)g_landOriginY - 666.0f, townZ, 1000.0f);
    }
    FUN_004e8860(g_pUnkCameraController);
    g_pUnkCameraController->UpdateStreaming(g_landGridOriginX * LAND_CELL_SIZE, g_landGridOriginY * LAND_CELL_SIZE);
    landscape = g_pUnkCameraController;
    for (int i = 0; i < landscape->m_terrainCount; i++) {
        FUN_004e9740(&landscape->m_terrains[i], true);
    }
    SetCameraNearFar(g_pCamera, 500.0f, 50000.0f);

    g_landUnitModels[LUT_Swordsmen][0] =
        new SceneModel("land_battle_crew_1.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Swordsmen][1] =
        new SceneModel("land_battle_crew_2.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Swordsmen][2] =
        new SceneModel("land_battle_crew_3.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Gunmen][0] =
        new SceneModel("land_battle_crew_4.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Gunmen][1] =
        new SceneModel("land_battle_crew_6.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Gunmen][2] =
        new SceneModel("land_battle_crew_7.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Soldiers][0] =
        new SceneModel("musk_s.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Cavalry][0] =
        new SceneModel("cav_s.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Artillery][0] =
        new SceneModel("art_s.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_NativeArchers][0] =
        new SceneModel("indian_archer.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_NativeScouts][0] =
        new SceneModel("indian_scout.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landUnitModels[LUT_Officers][0] =
        new SceneModel("land_battle_cpt_grd_s.kfm", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    // The captain: one model and four copies, each in its own clothes.
    g_landUnitModels[LUT_Captain][0] =
        FUN_004af680(g_pUnkSceneNode3, "land_battle_pc.kfm", 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0, 0);
    g_landUnitModels[LUT_Captain][1] = g_landUnitModels[LUT_Captain][0]->Clone(0);
    g_landUnitModels[LUT_Captain][2] = g_landUnitModels[LUT_Captain][1]->Clone(0);
    g_landUnitModels[LUT_Captain][3] = g_landUnitModels[LUT_Captain][2]->Clone(0);
    g_landUnitModels[LUT_Captain][4] = g_landUnitModels[LUT_Captain][3]->Clone(0);
    FUN_004bf760(g_landUnitModels[LUT_Captain][1]->GetRoot(), 0, "player_character_low.dds",
                 "player_character_var01.dds");
    FUN_004bf760(g_landUnitModels[LUT_Captain][2]->GetRoot(), 0, "player_character_low.dds",
                 "player_character_var02.dds");
    FUN_004bf760(g_landUnitModels[LUT_Captain][3]->GetRoot(), 0, "player_character_low.dds",
                 "player_character_var03.dds");
    FUN_004bf760(g_landUnitModels[LUT_Captain][4]->GetRoot(), 0, "player_character_low.dds",
                 "player_character_var04.dds");
    for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
        for (int f = 0; f < LAND_FIGURES_PER_UNIT; f++) {
            g_landFigureModels[0][i][f] = NULL;
            g_landFigureModels[1][i][f] = NULL;
        }
    }
    for (int v = 0; v < LAND_TREE_VARIANTS; v++) {
        char path[256];
        for (int i = 0; i < LAND_TREE_FADE_STEPS; i++) {
            sprintf(path, "lb_tree_%02d.nif", v + 1);
            if (i == 0) {
                g_landTreeModels[v][0] =
                    new SceneModel(path, 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
            } else {
                g_landTreeModels[v][i] = g_landTreeModels[v][0]->Clone(0);
            }
        }
        for (int i = 0; i < LAND_TREE_FADE_STEPS; i++) {
            g_landTreeModels[v][i]->SetOpacity(i * 4, 0);
        }
    }
    g_landRockModels[0] =
        new SceneModel("lb_blockingrock_01.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landRockModels[1] =
        new SceneModel("lb_blockingrock_02.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    if (!g_landNativeVillage) {
        switch (g_cityStats[city].nation) {
        case NAT_English:
            g_landTownModel =
                new SceneModel("landbat_town_en.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
            break;
        case NAT_French:
            g_landTownModel =
                new SceneModel("landbat_town_fr.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
            break;
        case NAT_Dutch:
            g_landTownModel =
                new SceneModel("landbat_town_du.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
            break;
        default:
            g_landTownModel =
                new SceneModel("landbat_town_sp.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
            break;
        }
    } else {
        g_landTownModel =
            new SceneModel("landbat_town_uv.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    }
    g_landPirateFlagModel =
        new SceneModel("landbattle_flag_pirate.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landSpanishFlagModel =
        new SceneModel("landbattle_flag_span.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landTownFlagModel = new SceneModel("townflag.nif", 0, g_pUnkSceneNode3, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landTownFlagModel->m_flags |= s_landTownFlagModelFlags;
    // The ground textures are drawn over everything: no depth test or write.
    SceneModel* projected =
        new SceneModel("Projected.nif", 0, g_pUnkSceneNode2, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    g_landProjectedModel = projected;
    if (projected->m_pLoading == NULL || GetCurrentThreadId() != g_mainThreadId) {
        NiZBufferProperty* zbuffer =
            static_cast<NiZBufferProperty*>(projected->m_pRoot->GetProperty(NiProperty::ZBUFFER));
        if (zbuffer == NULL) {
            zbuffer = new NiZBufferProperty;
            projected->m_pRoot->AttachProperty(zbuffer);
            projected->m_pRoot->UpdateProperties();
        }
        zbuffer->SetZBufferTest(false);
        zbuffer->SetZBufferWrite(false);
    }

    GenerateLandTerrain();
    FUN_0043a800(true);
    memset(g_landSceneryX, 0, sizeof(g_landSceneryX));
    memset(g_landSceneryZ, 0, sizeof(g_landSceneryZ));
    // A tree on each forest cell and rocks on each blocked one, off the cell's middle by alternating corners.
    int count = 0;
    for (int x = 0; x < LAND_GRID_SIZE; x++) {
        for (int y = 0; y < LAND_GRID_SIZE; y++) {
            char cell = g_landTerrain[x][y];
            if (cell > LT_Open) {
                if (cell <= LT_Blocked) {
                    g_landSceneryX[count] = (x + g_landGridOriginX - 8) * LAND_CELL_SIZE + ((y & 1) ? 71 : -71);
                    g_landSceneryY[count] = (y + g_landGridOriginY - 8) * LAND_CELL_SIZE + ((x & 1) ? 71 : -71);
                    g_landSceneryKind[count] = cell;
                    g_landSceneryVariant[count] = rand() % LAND_TREE_VARIANTS;
                    g_pLandGround->SetCellOffset(g_landTerrain[x][y] != LT_Forest, x, y, (y & 1) ? 35 : -35,
                                                 (x & 1) ? 35 : -35);
                    int mirrorB = rand() % 2;
                    int mirrorA = rand() % 2;
                    g_pLandGround->SetCellMirror(LGL_TreeShadows, x, y, mirrorA, mirrorB);
                    count++;
                } else if (cell == LT_BlockedBare) {
                    g_landTerrain[x][y] = LT_Blocked;
                }
            }
        }
    }
    for (int x = 0; x < LAND_GRID_SIZE; x++) {
        for (int y = 0; y < LAND_GRID_SIZE; y++) {
            g_landCellHeight[x][y] = (short)g_pUnkCameraController->GetGroundHeight(
                true, (float)((x + g_landGridOriginX) * LAND_CELL_SIZE - 8500),
                (float)((y + g_landGridOriginY) * LAND_CELL_SIZE - 8500), false);
        }
    }
    g_pLandGround->m_textureRepeat[LGL_TreeShadows].a = 2;
    g_pLandGround->m_textureRepeat[LGL_TreeShadows].b = 2;
    g_pLandGround->m_textureRepeat[LGL_Rocks].a = 2;
    g_pLandGround->m_textureRepeat[LGL_Rocks].b = 2;
    g_pLandGround->m_originX = (float)(g_landGridOriginX * LAND_CELL_SIZE - 8500);
    g_pLandGround->m_originY = (float)(g_landGridOriginY * LAND_CELL_SIZE - 8500);
    FUN_004aa950();

    memset(g_landUnits, 0, sizeof(g_landUnits));
    int menPerFigure = (g_player.crew + g_cityStats[city].garrisonLevel * 20) / 80;
    if (menPerFigure < 3) {
        menPerFigure = 3;
    } else if (menPerFigure > 20) {
        menPerFigure = 20;
    }
    g_landMenPerFigure = menPerFigure;
    g_gameFlags &= ~GF_UnkPaused;
    PlaceLandTroops(menPerFigure);

    // The defenders: the garrison, twenty men a level, in units of six to twelve figures from column 10 (or the
    // first one to the left that is not blocked), in rows alternately below and above a random one.
    int crew = g_player.crew;
    int baseY = rand() % 5 + 8;
    int defenders = g_cityStats[city].garrisonLevel * 20;
    int placed = 0;
    int failures = 0;
    int extraFigures = crew / 50 + 2;
    do {
        int figures = rand1(extraFigures) + 4;
        if (figures < 6) {
            figures = 6;
        } else if (figures > LAND_FIGURES_PER_UNIT) {
            figures = LAND_FIGURES_PER_UNIT;
        }
        int x = 10;
        int n = placed + failures;
        int y = ((n + 1) / 2 / ((n & 1) ? -1 : 1) + baseY) % LAND_GRID_SIZE;
#ifdef PIRATES_BUGFIX
        // The original reads the cell before it checks the column, one column left of the grid.
        while (x >= 0 && g_landTerrain[x][y] == LT_Blocked && FindLandUnitAt(x, y, -1)) {
#else
        while (g_landTerrain[x][y] == LT_Blocked && FindLandUnitAt(x, y, -1) && x >= 0) {
#endif
            x--;
        }
        if (x > 8) {
            int type;
            if (!g_landNativeVillage) {
                type = placed >= 3 && rand() % 3 == 0 && g_difficulty != 0 ? LUT_Cavalry : LUT_Soldiers;
            } else {
                type = placed >= 3 && rand() % 2 == 0 ? LUT_NativeArchers : LUT_NativeScouts;
            }
            AddLandUnit(1, type, figures, x, y, 6);
            defenders -= figures * menPerFigure;
#ifdef PIRATES_BUGFIX
            // Past the sixteenth unit AddLandUnit adds nothing and the original reads past the side.
            if (!g_landNativeVillage && placed < LAND_UNITS_PER_SIDE && g_landUnits[1][placed].type == LUT_Soldiers
                && placed % (5 - g_difficulty) == 0) {
#else
            if (!g_landNativeVillage && g_landUnits[1][placed].type == LUT_Soldiers
                && placed % (5 - g_difficulty) == 0) {
#endif
                g_landUnits[1][placed].type = LUT_Officers;
            }
            placed++;
        } else {
            failures++;
        }
    } while (defenders / menPerFigure >= 5 && failures < s_landMaxPlacementFailures);
    if (g_difficulty != 0) {
        g_landUnits[1][0].type = g_landNativeVillage ? LUT_NativeScouts : LUT_Officers;
    }
    if (placed > 3) {
        if (rand() % 3 != 0) {
            g_landUnits[1][(placed - 1) % LAND_UNITS_PER_SIDE].type =
                rand() % 2 != 0 ? LUT_NativeScouts : LUT_NativeArchers;
        }
        if (rand() % 3 != 0) {
            g_landUnits[1][(placed - 2) % LAND_UNITS_PER_SIDE].type =
                rand() % 2 != 0 ? LUT_NativeScouts : LUT_NativeArchers;
        }
    }
}

void EndLandBattle()
{
    if (!g_landWaterWasShown) {
        g_landWaterWasShown = false;
        g_pWater->Hide();
    }
    FUN_0043a350();
    g_gameFlags = g_landSavedGameFlags;
    g_spUnkTimeOfDay = FUN_00500600("TimeOfDay.nif");
    FUN_004add70(g_timeOfDay);
    g_bUnkSceneLightsAttached = 1;
    FUN_004e8a10(g_pUnkCameraController);
    LandscapeManager* landscape = g_pUnkCameraController;
    landscape->m_framesSinceStreaming = 10;
    landscape->m_bForceStreaming = true;
    if (g_gameFlags & GF_InLandingParty) {
        FUN_004e8b60(landscape);
    }
    g_pUnkCameraController->UpdateStreaming(g_landingParty.unkXPosHi[0], g_landingParty.unkYPosHi[0]);
    bool inLandingParty = (g_gameFlags & GF_InLandingParty) != 0;
    landscape = g_pUnkCameraController;
    for (int i = 0; i < landscape->m_terrainCount; i++) {
        FUN_004e9740(&landscape->m_terrains[i], inLandingParty);
    }
    g_framesToSkip = 10;
}
