#include "land/LandBattleCombat.h"

#include <stdlib.h>
#include <string.h>

#include "audio/TimeOfDayAudio.h"
#include "core/TextFormat.h"
#include "game/CityEconomy.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "land/LandBattleSetup.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/Sky.h"
#include "terrain/LandscapeConfig.h"
#include "town/TownScene.h"

static const int s_landNoteColour = 0xffff4040;  // the red of "Cover" and "Forest"
static const int s_headingPerDegree = 0xb60b60;
static const int s_headingTolerance = 0x15555555;  // 30 degrees

typedef void (*HudTextDrawer)(const char* text, int x, int y, int colour, void* font);

int FindNearestLandUnit(int side, int x, int y)
{
    int nearest = -1;
    int nearestDistance = 0xffffff;
    for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
        const LandUnit& unit = g_landUnits[side][i];
        if (unit.type != -1) {
            int distance = GetRoughDistanceFromComponents(x - unit.figureX[0], y - unit.figureY[0]);
            if (distance < nearestDistance) {
                nearest = i;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

void UpdateLandBattleSide(int side)
{
    int sideBase = side * LAND_UNITS_PER_SIDE;
    bool anyStanding = false;
    for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
        if (side == 0 && g_landBattleOutcome > 0 && g_landUnits[0][i].panic < LAND_ROUTED) {
            g_landUnits[0][i].destX = g_landGateX;
            g_landUnits[0][i].destY = g_landGateY;
            g_landUnits[0][i].flags &= ~LUF_ReachedGate;
        }
        LandUnit& unit = g_landUnits[side][i];
        unsigned int flags = unit.flags & ~LUF_Moving;
        unit.flags = flags;
        if (unit.type == -1 || unit.figures == 0) {
            continue;
        }
        if (unit.panic < LAND_ROUTED) {
            anyStanding = true;
        }
        unsigned int visible = 0;
        int targetHeading = 0;
        int targetDistance = 0;
        int attacking = 0;
        int inMelee = 0;
        int hitChance;
        int attack;
        int defend;
        int target;

        // A routed unit runs for its own edge of the field.
        if (unit.panic >= LAND_ROUTED) {
            if (side == 0) {
                if (g_landUnits[0][i].figureX[0] > g_landOriginX - 1000) {
                    g_landUnits[0][i].destX = g_landUnits[0][i].figureX[0] - 1000;
                    g_landUnits[0][i].destY = g_landUnits[0][i].figureY[0] + ((i & 1) ? 166 : -166);
                    if (g_landNewTurn) {
                        if (!(flags & LUF_StayVisible)) {
                            g_landUnits[0][i].flags = flags & ~LUF_Visible;
                        }
                        g_landUnits[0][i].flags &= ~LUF_StayVisible;
                    }
                }
            } else if (unit.figureX[0] < g_landOriginX + 17000) {
                unit.destX = unit.figureX[0] + (side != 0 ? 1000 : -1000);
                unit.destY = unit.figureY[0] + ((i & 1) ? 166 : -166);
                if (g_landNewTurn) {
                    if (!(flags & LUF_StayVisible)) {
                        unit.flags = flags & ~LUF_Visible;
                    }
                    unit.flags &= ~LUF_StayVisible;
                }
                for (int f = 0; f < LAND_FIGURES_PER_UNIT; f++) {
                    if (unit.figureGone[f] == 0) {
                        unit.figureGone[f] = rand() % 10 == 0;
                    }
                }
            }
        }
        if (g_landBattleOutcome != 0) {
            g_landBattleOutcome += Sign(g_landBattleOutcome);
        }
        if (side == 0 && g_landUnits[0][i].panic < LAND_ROUTED) {
            if (GetRoughDistanceFromComponents(g_landUnits[0][i].gridX - LAND_GATE_GRID_X,
                                               g_landUnits[0][i].gridY - LAND_GATE_GRID_Y) < 1) {
                g_landBattleOutcome++;
                g_landUnits[0][i].flags |= LUF_ReachedGate | LUF_StayVisible | LUF_Visible;
                g_landReachedGate = true;
                g_landUnits[0][i].lastSeenX = g_landUnits[0][i].figureX[0];
                g_landUnits[0][i].lastSeenY = g_landUnits[0][i].figureY[0];
            }
        }

        if ((unit.flags & (LUF_Firing | LUF_Charging)) || g_landNewTurn) {
            // Spot the enemy and pick the target: the nearest one in sight, else the nearest last seen.
            unit.targetDistance = 0x7fff;
            unit.target = -1;
            for (int j = 0; j < LAND_UNITS_PER_SIDE; j++) {
                LandUnit& enemy = g_landUnits[1 - side][j];
                if (enemy.type == -1 || enemy.liveFigures == 0) {
                    continue;
                }
                if (HasLineOfSight(unit.figureX[0], unit.figureY[0], enemy.figureX[0], enemy.figureY[0], side, i)
                    || (enemy.flags & LUF_Firing)) {
                    if (side == 0 && !(g_landUnits[1][j].flags & LUF_Visible) && !g_landEnemySighted) {
                        g_landEnemySighted = true;
                        PlayLandEnemySightedSound();
                        if (g_landActiveSide != 0) {
                            g_cameraTargetX = g_landUnits[1][j].figureX[0];
                            g_cameraTargetY = g_landUnits[1][j].figureY[0];
                        }
                    }
                    enemy.flags |= LUF_Visible | LUF_StayVisible;
                    enemy.lastSeenX = enemy.figureX[0];
                    visible |= 1 << j;
                    enemy.lastSeenY = enemy.figureY[0];
                }
                if (enemy.panic >= LAND_ROUTED) {
                    continue;
                }
                if (!(enemy.flags & LUF_Visible)
                    || (g_landUnitTypes[unit.type].range != 0 && !(visible & (1 << j))
                        && !(enemy.flags & LUF_ReachedGate))) {
                    if (enemy.lastSeenX != 0) {
                        int distance = GetRoughDistanceFromComponents(enemy.lastSeenX - unit.figureX[0],
                                                                      enemy.lastSeenY - unit.figureY[0]) + 2000;
                        if (distance < unit.targetDistance) {
                            unit.target = j;
                            unit.targetDistance = distance;
                        }
                        if (distance < 3000) {
                            enemy.lastSeenX = 0;
                        }
                    }
                } else {
                    int distance = GetRoughDistanceFromComponents(enemy.figureX[0] - unit.figureX[0],
                                                                  enemy.figureY[0] - unit.figureY[0]);
                    if (enemy.flags & LUF_ReachedGate) {
                        distance /= 2;
                    }
                    if (g_landUnitTypes[unit.type].melee >= 5
                        && GetLandTerrain(enemy.lastSeenX, enemy.lastSeenY) == LT_Forest && distance > 1000) {
                        distance += 3000;
                    }
                    if (distance < unit.targetDistance) {
                        unit.target = j;
                        unit.targetDistance = distance;
                    }
                }
            }
            int nearestFriend = 0xffffff;
            for (int j = 0; j < LAND_UNITS_PER_SIDE; j++) {
                const LandUnit& other = g_landUnits[side][j];
                if (other.type != -1 && other.liveFigures != 0 && other.panic < LAND_ROUTED && j != i) {
                    int distance = GetRoughDistanceFromComponents(other.figureX[0] - unit.figureX[0],
                                                                  other.figureY[0] - unit.figureY[0]);
                    if (distance < nearestFriend) {
                        nearestFriend = distance;
                    }
                }
            }
            if (side == 0 && (g_landUnits[0][i].flags & LUF_Firing)) {
                g_landUnits[0][i].target = (short)g_landFireTargets[g_landFireTargetIndex];
            }
            target = unit.target;
            if (target != -1) {
                const LandUnit& enemy = g_landUnits[1 - side][target];
                int dx = enemy.figureX[0] - unit.figureX[0];
                int dy = enemy.figureY[0] - unit.figureY[0];
                targetHeading = GetHeadingFromVector(dx, dy);
                targetDistance = GetRoughDistanceFromComponents(dx, dy);
                unit.targetDistance = targetDistance;
            }
            // In melee the target is whoever stands in the cell the unit faces.
            if (unit.flags & LUF_Engaged) {
                target = FindLandUnitAt(unit.gridX + g_dirToXOffset[unit.facing],
                                        unit.gridY + g_dirToYOffset[unit.facing], 1 - side);
                if (target != -1) {
                    const LandUnit& enemy = g_landUnits[1 - side][target];
                    targetDistance = GetRoughDistanceFromComponents(enemy.figureX[0] - unit.figureX[0],
                                                                    enemy.figureY[0] - unit.figureY[0]);
                    unit.targetDistance = targetDistance;
                    targetHeading = GetHeadingFromVector(enemy.figureX[0] - unit.figureX[0],
                                                         enemy.figureY[0] - unit.figureY[0]);
                }
            }

            if (target == -1) {
                if (side != 0 && (unit.flags & (LUF_Firing | LUF_Charging))) {
                    unit.stepCounter = -99;
                    unit.savedMoves = unit.movesLeft;
                    unit.movesLeft = 0;
                }
            } else if (unit.flags & (LUF_Firing | LUF_Charging)) {
                LandUnit& enemy = g_landUnits[1 - side][target];
                const LandUnitType& type = g_landUnitTypes[unit.type];
                int range = type.range;
                int distance = unit.targetDistance;
                g_landCombatActive = 1;
                hitChance = 0;
                if (distance <= range * 1000 + 666 && (visible & (1 << target))) {
                    attacking = 1;
                    if (abs(targetHeading - unit.figureHeading[0]) > s_headingTolerance) {
                        unit.figureHeading[0] = targetHeading;
                    }
                    if (unit.flags & LUF_Firing) {
                        unit.facing = (((targetHeading >> 28) + 1) >> 1) & 7;
                    }
                    if (distance < 1000) {
                        distance = 1000;
                    } else if (distance > 9999) {
                        distance = 9999;
                    }
                    hitChance = type.firepower * (range * 2000 / distance);
                    if (GetLandTerrain(enemy.figureX[0], enemy.figureY[0]) != LT_Forest) {
                        hitChance *= 2;
                    }
                } else {
                    if (side == 0 && (g_landUnits[0][i].flags & LUF_Firing)) {
                        UnkPlaySound1(0, -1, -1, 0xab, -1, -1, -1.0f);
                        g_landCombatResolveTime = 0;
                    }
                    unit.flags &= ~LUF_Firing;
                    enemy.flags &= ~LUF_UnderFire;
                }
                if (unit.targetDistance < 1000) {
                    if ((attacking
                         || (unit.destX == 0 && side == 0 && g_landUnitTypes[g_landUnits[0][i].type].range != 0
                             && !(g_landUnits[0][i].flags & LUF_UnderFire)))
                        && unit.destX == 0 && abs(targetHeading - unit.figureHeading[0]) > s_headingTolerance) {
                        unit.figureHeading[0] = targetHeading;
                    }
                    if (unit.flags & LUF_Charging) {
                        inMelee = 1;
                        attacking = 1;
                        if (abs(targetHeading - unit.figureHeading[0]) > s_headingTolerance) {
                            unit.figureHeading[0] = targetHeading;
                        }
                        hitChance = g_landUnitTypes[unit.type].melee * 4;
                        if (unit.targetDistance < 333) {
                            unit.destX = 0;
                        }
                        if (unit.type == LUT_Cavalry && GetLandTerrain(unit.figureX[0], unit.figureY[0]) == LT_Forest) {
                            hitChance /= 3;
                        }
                    }
                }

                // The breakdown of the fight, drawn at the target.
                int screenX;
                int screenY;
                if (unit.flags & LUF_Firing) {
                    int moves = type.moves;
                    int spare = unit.savedMoves;
                    if (spare < 0) {
                        spare = 0;
                    }
                    if (spare > moves - 1) {
                        spare = moves - 1;
                    }
                    attack = (int)(type.firepower * 3.6666667f * (moves + spare) * (120.0f - unit.panic)
                                   * 0.0083333338f
                                   * ((float)((type.range + 2) * 2000 - unit.targetDistance)
                                      / (type.range * 2000 + 500)));
                    if (attack < 3) {
                        attack = 3;
                    } else if (attack > 60) {
                        attack = 60;
                    }
                    FUN_004ae7d0(enemy.figureX[0], enemy.figureY[0], enemy.height, &screenX, &screenY);
                    if (GetLandTerrainAtCell(enemy.gridX, enemy.gridY) == LT_Forest) {
                        attack /= 2;
                        g_struct1.SetText("Cover: /2");
                        g_unkDisplayedMessage = 75;
                        DrawHudTextCentred(g_strBuffer, screenX,
                                           screenY - ((g_gameFlags & GF_Unknown6) ? 40 : 60) + 16, s_landNoteColour,
                                           NULL);
                    }
                    if (enemy.flags & LUF_UnderFire) {
                        g_struct1.SetText("Damage:+@NUM%", attack);
                        g_unkDisplayedMessage = 75;
                        DrawHudTextCentred(g_strBuffer, screenX, screenY - ((g_gameFlags & GF_Unknown6) ? 40 : 60),
                                           s_landNoteColour, NULL);
                    }
                    g_cameraTargetX = (unit.figureX[0] + enemy.figureX[0] - 1000) / 2;
                    g_cameraTargetY = (unit.figureY[0] + enemy.figureY[0]) / 2;
                }
                int panicEdge;
                if (unit.flags & LUF_Engaged) {
                    attack = g_landUnitTypes[unit.type].melee;
                    defend = g_landUnitTypes[enemy.type].melee;
                    if (enemy.type == LUT_Cavalry) {
                        defend /= 2;
                    }
                    panicEdge = unit.panic - enemy.panic;
                    int enemyGround = (int)g_pUnkCameraController->GetGroundHeight(true, (float)enemy.x,
                                                                                  (float)enemy.y, false);
                    int heightEdge = (int)g_pUnkCameraController->GetGroundHeight(true, (float)unit.x, (float)unit.y,
                                                                                 false)
                                     - enemyGround;

                    HudTextDrawer draw;
                    FUN_004ae7d0(enemy.figureX[0], enemy.figureY[0], enemy.height, &screenX, &screenY);
                    if (enemy.figureY[0] < unit.figureY[0]) {
                        draw = DrawHudTextRight;
                        screenX -= 10;
                    } else {
                        draw = DrawHudTextLeft;
                        screenX += 10;
                    }
                    screenY -= 140;
                    g_struct1.SetText("@LAND_PARTY", unit.type);
                    g_unkDisplayedMessage = 75;
                    draw(g_strBuffer, screenX, screenY - 16, -1, NULL);
                    g_struct1.SetText("Attack:@NUM", attack);
                    draw(g_strBuffer, screenX, screenY, -1, NULL);
                    screenY += 20;
                    int angle = (unit.facing + 4 - enemy.facing) & 7;
                    if (angle >= 4) {
                        angle -= 8;
                    }
                    if (abs(angle) > 1) {
                        g_struct1.SetText("Flank Attack! x2");
                        draw(g_strBuffer, screenX, screenY, -1, NULL);
                        screenY += 20;
                        attack *= 2;
                    }
                    if (panicEdge <= -25) {
                        g_struct1.SetText("Morale +@NUM", panicEdge / -25);
                        draw(g_strBuffer, screenX, screenY, -1, NULL);
                        screenY += 20;
                        attack += panicEdge / -20;
                    }
                    if (heightEdge > 100) {
                        int bonus = heightEdge / 100;
                        g_struct1.SetText("Height +@NUM", bonus);
                        draw(g_strBuffer, screenX, screenY, -1, NULL);
                        screenY += 20;
                        attack += bonus;
                    }
                    if (unit.type == LUT_Cavalry && GetLandTerrainAtCell(enemy.gridX, enemy.gridY) == LT_Forest) {
                        g_struct1.SetText("Forest: /3");
                        draw(g_strBuffer, screenX, screenY, s_landNoteColour, NULL);
                        screenY += 20;
                        attack /= 3;
                    }

                    FUN_004ae7d0(enemy.figureX[0], enemy.figureY[0], enemy.height, &screenX, &screenY);
                    if (enemy.figureY[0] < unit.figureY[0]) {
                        draw = DrawHudTextLeft;
                        screenX += 10;
                    } else {
                        draw = DrawHudTextRight;
                        screenX -= 10;
                    }
                    screenY -= 140;
                    g_struct1.SetText("@LAND_PARTY", enemy.type);
                    g_unkDisplayedMessage = 75;
                    draw(g_strBuffer, screenX, screenY - 16, -1, NULL);
                    g_struct1.SetText("Defend:@NUM", defend);
                    draw(g_strBuffer, screenX, screenY, -1, NULL);
                    screenY += 20;
                    if (enemy.flags & LUF_Ambushed) {
                        g_struct1.SetText("Ambush! x2");
                        draw(g_strBuffer, screenX, screenY, -1, NULL);
                        screenY += 20;
                        defend *= 2;
                    }
                    if (panicEdge >= 25) {
                        g_struct1.SetText("Morale +@NUM", panicEdge / 25);
                        draw(g_strBuffer, screenX, screenY, -1, NULL);
                        screenY += 20;
                        defend += panicEdge / 20;
                    }
                    if (heightEdge < -100) {
                        g_struct1.SetText("Height +@NUM", heightEdge / -100);
                        draw(g_strBuffer, screenX, screenY, -1, NULL);
                        screenY += 20;
                        defend += heightEdge / -100;
                    }
                    if (enemy.type == LUT_Cavalry && GetLandTerrainAtCell(enemy.gridX, enemy.gridY) == LT_Forest) {
                        g_struct1.SetText("Forest: /3");
                        draw(g_strBuffer, screenX, screenY, s_landNoteColour, NULL);
                        screenY += 20;
                        defend /= 2;
                    }
                    g_cameraTargetX = enemy.figureX[0];
                    g_cameraTargetY = enemy.figureY[0];
                    // The closer the fight, the longer it is shown.
                    if (g_landCombatResolveTime == 0) {
                        g_landCombatResolveTime = GetElapsedMs() + 30000 / (abs(attack - defend) + 3);
                    }
                }

                // Decide the outcome once, when the engagement starts; it is applied when its time is up.
                hitChance += (unit.height - enemy.height) * hitChance * 4 / (targetDistance + 500);
                if (hitChance < 0) {
                    hitChance = 0;
                }
                short panic = unit.panic;
                if (panic >= LAND_ROUTED) {
                    unit.destX = unit.figureX[0] + (side != 0 ? 1000 : -1000);
                    unit.destY = unit.figureY[0] + ((i & 1) ? 250 : -250);
                }
                if ((unit.flags & (LUF_Firing | LUF_Engaged)) && !(unit.flags & LUF_Resolved)) {
                    unit.pendingPanic = panic;
                    enemy.pendingPanic = enemy.panic;
                    unit.flags |= LUF_Visible | LUF_StayVisible;
                    enemy.flags |= LUF_Visible | LUF_StayVisible;
                    if (unit.flags & LUF_Firing) {
                        enemy.pendingPanic += rand1(attack / 2) + attack;
                    }
                    if (unit.flags & LUF_Charging) {
                        bool decisive = attack > defend * 2;
                        if (attack < defend) {
                            attack = attack * 2 - defend;
                        } else {
                            defend = defend * 2 - attack;
                        }
                        int attackRoll = rand1(attack << 4);
                        int defendRoll = rand1(defend << 4);
                        if (attackRoll < defendRoll && (g_difficulty != 0 || attack < defend)) {
                            unit.pendingPanic = LAND_ROUTED;
                        } else {
                            enemy.pendingPanic = LAND_ROUTED;
                            if (!decisive) {
                                unit.pendingPanic += (LAND_ROUTED - unit.panic) / 4;
                            }
                        }
                    }
                    unit.flags |= LUF_Resolved;
                }
                if (GetElapsedMs() > g_landCombatResolveTime && (unit.flags & (LUF_Firing | LUF_Engaged))) {
                    if (unit.flags & LUF_Firing) {
                        enemy.panic = enemy.pendingPanic;
                        if (enemy.pendingPanic >= LAND_ROUTED) {
                            PlayLandUnitRoutSound(&enemy, side == 0);
                        }
                        unit.stepCounter = -99;
                        unit.movesLeft = 0;
                    }
                    if (unit.flags & LUF_Charging) {
                        bool decisive = attack > defend * 2;
                        if (attack < defend) {
                            attack = attack * 2 - defend;
                        } else {
                            defend = defend * 2 - attack;
                        }
                        if (unit.pendingPanic == LAND_ROUTED) {
                            unit.panic = LAND_ROUTED;
                            unit.destX = 0;
                            unit.movesLeft = 0;
                            unit.x = -1;
                            unit.stepCounter = -99;
                            PlayLandUnitRoutSound(&unit, side != 0);
                        } else {
                            // The winner takes the cell.
                            enemy.panic = LAND_ROUTED;
                            unit.destX = unit.x = enemy.x;
                            unit.destY = unit.y = enemy.y;
                            unit.gridX = enemy.gridX;
                            unit.gridY = enemy.gridY;
                            if (decisive) {
                                unit.flags &= ~LUF_Engaged;
                            } else {
                                unit.panic += 20;
                                unit.stepCounter = -99;
                                unit.movesLeft = 0;
                                for (int f = 0; f < LAND_FIGURES_PER_UNIT; f++) {
                                    if (unit.figureX[f] != 0 && unit.figureAnim[f] != LFA_Die) {
                                        unit.figureAnim[f] = LFA_Stagger;
                                        unit.figureAnimTime[f] = rand() % 100;
                                    }
                                }
                            }
                            PlayLandUnitRoutSound(&enemy, side == 0);
                        }
                    }
                    unit.flags &= ~(LUF_Firing | LUF_Charging | LUF_Engaged | LUF_Resolved);
                    enemy.flags &= ~(LUF_UnderFire | LUF_Charging | LUF_Ambushed);
                }
            }
        }

        // Move the figures: the leader towards the destination, the others to their places in formation.
        int speed = g_landUnitTypes[unit.type].moves * 1000 / 50;
        if (GetLandTerrain(unit.figureX[0], unit.figureY[0]) == LT_Forest) {
            speed = 40;
        }
        int step = speed * 2;
        int aheadX = SafeGetAxisAlignedDistance(unit.heading, 125) + unit.figureX[0];
        int aheadY = SafeGetAxisAlignedDistance(unit.heading + 0x40000000, 125) + unit.figureY[0];
        int slope = (int)g_pUnkCameraController->GetGroundHeight(true, (float)aheadX, (float)aheadY, false)
                    - unit.height;
        if (unit.panic >= LAND_ROUTED) {
            step += 40;
        }
        step = (step - g_landTimeStep * slope * step / 1000 / 6) / ((unit.flags & LUF_Charging) ? 2 : 3);
        if (step < 10) {
            step = 10;
        }
        // Defenders nobody can see close in fast.
        if (side == 0 || (unit.flags & LUF_Visible) || unit.unk08 != 0) {
            step += step / 2;
        } else {
            step *= 8;
        }
        if (unit.destX != 0) {
            int dx = unit.destX - unit.figureX[0];
            int dy = unit.destY - unit.figureY[0];
            if (GetRoughDistanceFromComponents(dx, dy) < step) {
                unit.destX = 0;
                if (side == 0 && !(g_landHintsShown & LAND_HINT_GOAL) && g_difficulty == 0 && g_landPlacingTroops == 0) {
                    g_landHintsShown |= LAND_HINT_GOAL;
                    g_struct1.SetText("Your goal is to defeat the enemy and reach the city gates.\n");
                    WordWrap(40, 0);
                    strcpy(g_landMessage, g_strBuffer);
                    g_landMessageTimer = 150;
                }
            } else {
                unit.heading = unit.figureHeading[0] = GetHeadingFromVector(dx, dy);
            }
            if (unit.panic < LAND_ROUTED) {
                g_landCombatActive = 1;
            }
        }
        unit.liveFigures = 0;
        for (int f = 0; f < LAND_FIGURES_PER_UNIT; f++) {
            if (unit.figureX[f] == 0) {
                continue;
            }
            if (unit.figureAnim[f] == LFA_Die) {
                int lastFrame = (int)(g_landUnitModels[unit.type][0]->GetAnimationDuration(LFA_Die) * 1000.0f) - 1;
                int time = unit.figureAnimTime[f] + g_landTimeStep;
                if (time < 0) {
                    time = 0;
                }
                if (time > lastFrame) {
                    time = lastFrame;
                }
                unit.figureAnimTime[f] = (short)time;
                if (unit.figureAnimTime[f] == lastFrame) {
                    unit.figureX[f] = 0;
                }
                continue;
            }
            unit.liveFigures++;
            int goalX;
            int goalY;
            if (f == 0) {
                goalX = unit.destX;
                goalY = unit.destY;
            } else {
                GetFormationPosition(unit.type, side == 0, unit.figureHeading[0], unit.figureX[0], unit.figureY[0], f,
                                     &goalX, &goalY);
            }
            int dx = goalX - unit.figureX[f];
            int dy = goalY - unit.figureY[f];
            int distance = GetRoughDistanceFromComponents(dx, dy);
            if (goalX == 0) {
                distance = 0;
            }
            int timeStep = g_landTimeStep;
            if (unit.figureAnim[f] == LFA_Walk) {
                unit.figureAnimTime[f] += timeStep * 5 / 2 - (timeStep * 3 / 2 + f * 3) * slope * 8 / 1000 + f * 3;
            } else {
                unit.figureAnimTime[f] += timeStep + f * 3;
            }
            if (GetLandTerrain(unit.figureX[0], unit.figureY[0]) == LT_Forest) {
                unit.figureAnimTime[f] -= timeStep / 4;
            }
            if (unit.panic >= LAND_ROUTED) {
                unit.figureAnimTime[f] += timeStep / 2;
            }
            if (unit.figureAnimTime[f] < 0) {
                unit.figureAnimTime[f] = 0;
            }
            if (distance >= step && unit.figureAnim[f] != LFA_Stagger) {
                if (unit.figureAnim[f] == LFA_Walk || rand() % 6 == 0 || f == 0) {
                    int heading = GetHeadingFromVector(dx, dy);
                    unit.figureHeading[f] = heading;
                    unit.figureX[f] += SafeGetAxisAlignedDistance(heading, step);
                    unit.figureY[f] += SafeGetAxisAlignedDistance(heading + 0x40000000, step);
                    if (unit.figureAnim[f] != LFA_Walk) {
                        unit.figureAnimTime[f] = 0;
                    }
                    unit.figureAnim[f] = LFA_Walk;
                    unit.flags |= LUF_Moving;
                }
                continue;
            }

            unit.figureHeading[f] = unit.figureHeading[0];
            int fightAnim;
            switch (unit.type) {
            case 1:
            case 2:
            case 5:
            case 8:
                if (inMelee && g_landUnitTypes[unit.type].range != 0) {
                    fightAnim = LFA_Fight + 1;
                    break;
                }
                // fall through
            case LUT_Cavalry:
                fightAnim = LFA_Fight;
                break;
            default:
                if (inMelee && g_landUnitTypes[unit.type].range != 0) {
                    fightAnim = LFA_Fight + 1;
                } else {
                    fightAnim = LFA_Fight + f % 4;
                }
            }
            if (attacking) {
                // A figure's firing cycle: aim (the shoot animation), wait out the reload, then the attack
                // animation, in which the shot or blow lands.
                short reload = unit.figureReload[f];
                int cycle = reload * 30;
                unit.figureHeading[f] = targetHeading;
                unit.figureReload[f] = reload + 1;
                int aimTime = (int)(g_landUnitModels[unit.type][0]->GetAnimationDuration(LFA_Shoot) * 1000.0f);
                if (cycle == 0) {
                    unit.flags &= ~(LUF_FigureFired << f);
                }
                if (inMelee) {
                    cycle += aimTime;
                }
                if (cycle < aimTime) {
                    unit.figureAnim[f] = LFA_Shoot;
                    unit.figureAnimTime[f] = cycle;
                } else if (cycle < g_landUnitTypes[unit.type].reload * 500) {
                    unit.figureAnim[f] = LFA_Shoot;
                    unit.figureAnimTime[f] = aimTime - 1;
                    if (aimTime == 0) {
                        unit.figureAnim[f] = fightAnim;
                        unit.figureAnimTime[f] = 0;
                    }
                } else {
                    cycle -= g_landUnitTypes[unit.type].reload * 500;
                    int strikeTime = (int)(g_landUnitModels[unit.type][0]->GetAnimationDuration(fightAnim) * 1000.0f);
                    if (cycle < strikeTime) {
                        unit.figureAnimTime[f] = cycle;
                        unit.figureAnim[f] = fightAnim;
                        LandUnit& enemy = g_landUnits[1 - side][target];
                        enemy.flags |= LUF_UnderFire;
                        unsigned int fired = LUF_FigureFired << f;
                        if (unit.flags & fired) {
                            continue;
                        }
                        PlayLandUnitFireSound(&unit, f, inMelee != 0);
                        unit.flags |= fired | LUF_Visible | LUF_StayVisible;
                        g_landHintsShown = 0xffffffff;
                        unit.lastSeenX = unit.figureX[0];
                        unit.lastSeenY = unit.figureY[0];
                        if (rand1(inMelee ? 100 : 20) < hitChance
                            && (LAND_ROUTED - enemy.pendingPanic) / 13 + 1 < enemy.figures) {
                            int victim;
                            int tries = 0;
                            do {
                                victim = rand() % LAND_FIGURES_PER_UNIT;
                                if (++tries >= 100) {
                                    goto nextFigure;
                                }
                            } while (enemy.figureAnim[victim] == LFA_Die || enemy.figureX[victim] == 0 || victim == 0);
                            enemy.figureAnim[victim] = LFA_Die;
                            enemy.figureGone[victim] = 1;
                            enemy.figureAnimTime[victim] = 0;
                            enemy.figureHeading[victim] = rand() % 360 * s_headingPerDegree;
                            PlayLandFigureDeathSound(&enemy, victim);
                            if (enemy.figures > 2) {
                                enemy.figures--;
                            }
                        }
                    } else {
                        cycle -= strikeTime;
                        if (inMelee) {
                            unit.figureReload[f] = 0;
                        }
                        if (cycle < aimTime) {
                            unit.figureAnim[f] = LFA_Shoot;
                            unit.figureAnimTime[f] = aimTime - cycle - 1;
                        } else if (cycle >= g_landUnitTypes[unit.type].reload * 800 && rand() % 16 == 0) {
                            unit.figureReload[f] = 0;
                        } else {
                            unit.figureAnim[f] = LFA_Shoot;
                            unit.figureAnimTime[f] = 0;
                        }
                    }
                }
            } else {
                short anim = unit.figureAnim[f];
                if (anim == LFA_Idle || anim == LFA_Stagger) {
                    int animTime = (int)(g_landUnitModels[unit.type][0]->GetAnimationDuration(anim) * 1000.0f);
                    if (unit.figureAnimTime[f] > animTime) {
                        unit.figureAnim[f] = LFA_Stand;
                        unit.figureAnimTime[f] = 0;
                    }
                } else {
                    if (anim != LFA_Stand) {
                        unit.figureAnimTime[f] = 0;
                    }
                    unit.figureAnim[f] = LFA_Stand;
                    // Now and then a figure of the selected unit fidgets.
                    if (side == 0 && i == g_landSelectedUnit && rand() % 50 == 0
                        && GetLandTerrain(g_landUnits[0][i].figureX[0], g_landUnits[0][i].figureY[0]) != LT_Forest) {
                        g_landUnits[0][i].figureAnim[f] = LFA_Idle;
                        g_landUnits[0][i].figureAnimTime[f] = 0;
                    }
                }
            }
        nextFigure:;
        }
    }
    if (!anyStanding) {
        g_landBattleOutcome += side != 0 ? 1 : -1;
    }
}
