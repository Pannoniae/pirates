#include "sailing/MoveShip.h"

#include <mmsystem.h>
#include <stdlib.h>

#include "audio/AudioControl.h"
#include "battle/BattleReset.h"
#include "battle/BattleShipMotion.h"
#include "core/TextFormat.h"
#include "game/CityQueries.h"
#include "game/CrewAllocation.h"
#include "game/EventLog.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/MonthlyUpdate.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "quest/Missions.h"
#include "render/HudDraw.h"
#include "render/Sky.h"
#include "sailing/FleetAndLandmarks.h"
#include "sailing/OverworldHud.h"
#include "scene/RescueAndRewards.h"
#include "terrain/LandscapeConfig.h"
#include "town/TownGossip.h"
#include "town/TownScene.h"
#include "ui/MessageBox.h"

// Headings are binary angles: a full turn is 2^32, 0 is north, clockwise.
static const int s_heading5 = 0x38e38e3;
static const int s_heading15 = 0xaaaaaaa;
static const int s_heading30 = 0x15555555;
static const int s_heading45 = 0x20000000;
static const int s_heading60 = 0x2aaaaaaa;
static const int s_heading90 = 0x40000000;
static const int s_heading180 = (int)0x80000000;
static const int s_heading270 = (int)0xc0000000;
// How far a becalmed ship drifts round per tick, and how far the flagship turns off a coast it cannot land on.
static const int s_windDriftTurn = 0xe38e38;
static const int s_coastTurn = 0x16c16c0;
// World text angles are in degrees; this makes them binary angles.
#define BINARY_ANGLE_PER_DEGREE (4294967296.0 / 360.0)

// Positions: "Hi" units are millionths of a map cell, "Med" thousandths, "Lo" whole cells.
static const int s_shipSpacing = 333333;  // a third of a cell: an escort's station behind its ship, a respawn offset
static const int s_mapCellsWide = 462;
static const int s_mapCellsHigh = 293;    // map cells are indexed x * s_mapCellsHigh + y
static const int s_directionReverse = 4;  // a compass direction xor this is the opposite one

static const int s_minFrameMs = 33;
static const int s_maxFrameMs = 100;
static const int s_wreckedHull = 100;     // hull damage at which a ship stops and sinks
static const int s_sunkHull = 1000;
static const int s_minLandingCrew = 10;
static const int s_newMonthSound = 0x39;
static const int s_settlementCapturedSound = 0x56;
static const int s_snapToTextLines = 44;

static __forceinline void SetShipFlags(ship& s, int flags)
{
    s.flags = (eShipFlags)(s.flags | flags);
}

static __forceinline void ClearShipFlags(ship& s, int flags)
{
    s.flags = (eShipFlags)(s.flags & ~flags);
}

static __forceinline int ClampedFrameMs()
{
    if (g_unkTimeMs < s_minFrameMs) {
        return s_minFrameMs;
    }
    if (g_unkTimeMs > s_maxFrameMs) {
        return s_maxFrameMs;
    }
    return g_unkTimeMs;
}

// The rudder (-2 .. 2) that turns a ship from heading towards targetHeading.
static __forceinline short RudderToward(int targetHeading, int heading)
{
    int rudder = (targetHeading - heading) / C_TurnRateToHeading;
    if (rudder < -2) {
        rudder = -2;
    } else if (rudder > 2) {
        rudder = 2;
    }
    return (short)rudder;
}

static __forceinline int CellOf(int hi)
{
    return hi / 1000 / 1000;
}

static __forceinline void EndFight(ship& s)
{
    ClearShipFlags(s, SF_Unkown6 | SF_Unknown5);
    s.unkBattlingShip = 0;
    s.field_5E = 0;
    s.unkMsUntilThink = 0;
}

static __forceinline void AdvanceWorldTime()
{
    if (g_gameFlags & GF_UnkPaused) {
        return;
    }
    for (int i = 0; i < g_worldRate / 100; i++) {
        g_elapsedGameTicks++;
        SpawnCareerShip(-1, CAR_NothingSpecial, -1);
        SpawnCareerShip(-1, CAR_NothingSpecial, -1);
        SpawnCareerShip(-1, CAR_NothingSpecial, -1);
        SpawnCareerShip(-1, CAR_NothingSpecial, -1);
        if (g_elapsedGameTicks % TC_OneTenthMonth == 0) {
            SpawnDeliveryMissionsNearPlayer();
        }
    }
    if (g_elapsedGameTicks % TICKS_PER_MONTH < g_worldRate / 100) {
        if (!(g_gameFlags & GF_UnkTimePassingRapidly)) {
            UnkPlaySound1(0, -1, -1, s_newMonthSound, -1, -1, -1.0f);
        }
        OnNewMonth();
    }
}

void MoveShip(int shipIndex)
{
    ship& s = g_ships[shipIndex];

    // The ship this one keeps station on: the ship it escorts, or for the fleet the ship ahead of it.
    int leader = s.escortEscorting;
    if (leader > 0 && (g_ships[leader].flags & (SF_Unknown9 | SF_Unknown8))) {
        leader = 0;
    } else if (leader != 0 && g_ships[abs(leader)].type == -1) {
        s.escortEscorting = 0;
        if (s.career == CAR_Escort) {
            s.career = CAR_NothingSpecial;
        }
    }
    if ((g_gameFlags & GF_UnkTimePassingRapidly) && shipIndex < FLEET_SIZE) {
        return;
    }

    int followDistance;
    if (shipIndex == 0) {
        g_unkFlagshipMoveFlag = 0;
        if (g_gameFlags & GF_InLandingParty) {
            FUN_0045d2b0();
            if (g_player.crew < s_minLandingCrew) {
                FUN_0045cab0(1);
            }
            if (g_gameFlags & GF_InLandingParty) {
                g_playerXPosLo = CellOf(g_landingParty.unkXPosHi[0]);
                g_playerYPosLo = CellOf(g_landingParty.unkYPosHi[0]);
                AdvanceWorldTime();
                return;
            }
        } else if (!(g_gameFlags & GF_UnkPaused) && g_unkBadBattleOutcomeTimer != 0) {
            g_unkBadBattleOutcomeTimer--;
        }
        if (!(g_gameFlags & GF_UnkPaused)) {
            int previousRudder = s.unkRudderPosition;
            s.unkRudderPosition = (short)(GetInputAxis(INPUT_AXIS_X, "Sail") * 2);
            if (g_joystickEnabled != 0) {
                JOYINFOEX joystick = {sizeof(JOYINFOEX), JOY_RETURNALL};
                joyGetPosEx(JOYSTICKID1, &joystick);
                if (joystick.dwRpos < 0x6000) {
                    s.unkRudderPosition = -1;
                }
                if (joystick.dwRpos < 0x3000) {
                    s.unkRudderPosition = -2;
                }
                if (joystick.dwRpos > 0xa000) {
                    s.unkRudderPosition = 1;
                }
                if (joystick.dwRpos > 0xd000) {
                    s.unkRudderPosition = 2;
                }
                if (joystick.dwXpos < 0x6000) {
                    s.unkRudderPosition = -1;
                }
                if (joystick.dwXpos < 0x3000) {
                    s.unkRudderPosition = -2;
                }
                if (joystick.dwXpos > 0xa000) {
                    s.unkRudderPosition = 1;
                }
                if (joystick.dwXpos > 0xd000) {
                    s.unkRudderPosition = 2;
                }
            }
            if (s.unkRudderPosition != 0) {
                s.targetHeading = 0;
            } else if (s.targetHeading != 0) {
                s.unkRudderPosition = RudderToward(s.targetHeading, s.heading);
            }
            UnkHandleTurnRateChange(previousRudder, s.unkRudderPosition);
        }
        g_playerXPosLo = CellOf(s.xPosHi);
        g_playerYPosLo = CellOf(s.yPosHi);
    } else {
        if (leader > 0) {
            const ship& escorted = g_ships[leader];
            int heading = escorted.heading;
            int dx = escorted.xPosHi - s.xPosHi - SafeGetAxisAlignedDistance(heading, s_shipSpacing);
            int dy = escorted.yPosHi - s.yPosHi - SafeGetAxisAlignedDistance(heading + s_heading90, s_shipSpacing);
            int toStation = GetHeadingFromVector(dx / 1000, dy / 1000);
            s.heading = toStation;
            s.targetHeading = toStation;
            followDistance = GetRoughDistanceFromComponents(dx, dy) * 2 / gc_unkDistDivisor;
        }
        if (shipIndex < FLEET_SIZE || (s.flags & SF_UnkFollowPlayer)) {
            leader = shipIndex - 2;
            if (leader < 0) {
                leader = 0;
            } else if (leader > 99) {
                leader = 99;
            }
            int following = s.flags & SF_UnkFollowPlayer;
            if (following || g_ships[leader].hullDamage >= s_wreckedHull) {
                leader = 0;
            }
            int spacing = g_distFromLandMap[g_playerXPosLo * s_mapCellsHigh + g_playerYPosLo];
            if (spacing < 1) {
                spacing = 1;
            } else if (spacing > 4) {
                spacing = 4;
            }
            spacing = spacing * 1000000 / 10;
            // Port and starboard of the flagship's wake by turns.
            int side = g_ships[0].heading + ((shipIndex & 1) ? s_heading180 : 0) + s_heading270;
            int dx = g_ships[leader].xPosHi - s.xPosHi - SafeGetAxisAlignedDistance(side, spacing);
            int dy = g_ships[leader].yPosHi - s.yPosHi - SafeGetAxisAlignedDistance(side + s_heading90, spacing);
            s.targetHeading = GetHeadingFromVector(dx / 1000, dy / 1000);
            int distance = GetRoughDistanceFromComponents(dx, dy) / gc_unkDistDivisor;
            if (following) {
                distance *= 2;
            }
            if (shipIndex > 2) {
                followDistance = distance * 2;
            } else {
                followDistance = distance + distance / 2;
            }
        }
        s.unkRudderPosition = RudderToward(s.targetHeading, s.heading);
    }
    int oldCellX = CellOf(s.xPosHi);
    int oldCellY = CellOf(s.yPosHi);

    if (shipIndex == 0) {
        if (!(g_gameFlags & GF_UnkTimePassingRapidly)) {
            int rate = g_baseWorldRate / (((g_gameFlags & GF_Unknown28) != 0) + 1) + 50;
            if (rate < 200) {
                rate = 200;
            } else if (rate > 599) {
                rate = 599;
            }
            if (g_gameFlags & (GF_InLandingParty | GF_Unknown15)) {
                rate = 100;
                g_worldRate = 100;
            }
            if (((g_gameFlags & GF_Unknown6) || g_unkBadBattleOutcomeTimer != 0) && g_worldRate > 200) {
                g_worldRate = 200;
            }
            if (g_gameFlags & GF_Unknown15) {
                rate = 50;
                g_worldRate = 50;
            }
            int change = ClampedFrameMs() * rate / s_minFrameMs - g_worldRate;
            g_worldRate += change / 16 + Sign(change);
        } else if (s.flags & SF_UnkToldPlayerAboutGold) {
            return;
        }
    } else if ((g_gameFlags & GF_UnkTimePassingRapidly) && (s.flags & SF_UnkToldPlayerAboutGold)) {
        return;
    }

    if (shipIndex == 0) {
        g_struct1.SetText("@NUM", g_worldRate);
        int bestHandling = 0;
        for (int i = 0; i < FLEET_SIZE; i++) {
            if (g_ships[i].type != -1 && g_shipTypes[g_ships[i].type].handling > bestHandling) {
                bestHandling = g_shipTypes[g_ships[i].type].handling;
            }
        }
    }

    // The fleet sails on the flagship's type and the player's wind.
    int windFrom;
    int sailingType;
    if (shipIndex < FLEET_SIZE) {
        windFrom = g_windFromHeading;
        sailingType = g_ships[0].type;
    } else {
        windFrom = g_defaultWindFromHeading;
        sailingType = s.type;
    }
    int speed = GetPointOfSailSpeed(s.heading, windFrom, (eShipType)sailingType);
    if (shipIndex < FLEET_SIZE) {
        speed += (50 - ((g_player.specialists & SP_Navigator) ? 0 : 3) * shipIndex) * 4;
        if (speed < 400) {
            speed += (4 - g_difficulty / ((g_playerSkill == PS_Navigation) + 1)) * (400 - speed) / 4;
        }
        int wind = CalculateWindSpeed(s.xPosHi, s.yPosHi, 0);
        if (speed >= 0) {
            int handling = g_shipTypes[g_ships[0].type % 9].handling;
            speed = (wind * speed / 12 * handling + (14 - handling) * speed) / 14;
        }
    } else if (speed < 200) {
        speed = 200;
    }
    if ((s.flags & SF_Unknown8) && speed < 200) {
        speed = 200;
    }
    if (s.upgrades & SU_CottonSails) {
        speed += speed / 4;
    }

    if (shipIndex == 0) {
        g_unkFlagshipStormDistLevel = 0;
    }
    if (shipIndex == 0 || (shipIndex >= FLEET_SIZE && (s.flags & SF_UnkMission2))) {
        int stormDistance = GetRoughDistanceFromComponents(g_unkStormXMed[0] - s.xPosHi / 1000,
                                                           g_unkStormYMed[0] - s.yPosHi / 1000) * 4 / 3;
        int stormRadius = gc_unkDistDivisor * 3000 / 2;
        if (shipIndex == 0) {
            g_unkFlagshipDistMedToStorm = stormDistance;
            if (stormDistance < stormRadius) {
                speed += 400;
                g_unkFlagshipStormDistLevel = 2;
                if (stormDistance < gc_unkDistDivisor * 2000 / (g_player.specialItems[IT_Barometer] * 2 + 3)) {
                    g_unkFlagshipStormDistLevel = 3;
                    if (!(g_gameFlags & (GF_UnkPaused | GF_InLandingParty | GF_UnkTimePassingRapidly))) {
                        ship& battered = g_ships[rand() % FLEET_SIZE];
                        if (battered.sailDamage < 70) {
                            battered.sailDamage++;
                        }
                    }
                }
            } else if ((float)stormDistance < (float)stormRadius * 1.25f) {
                g_unkFlagshipStormDistLevel = 1;
            }
        } else if (stormDistance < gc_unkDistDivisor * 2000 / 3 && s.sailDamage < 50 && rand() % 3 == 0) {
            s.sailDamage++;
        }
    }

    int handling = g_shipTypes[s.type].handling;
    if (handling < 1) {
        handling = 1;
    } else if (handling > 6) {
        handling = 6;
    }
    int turn = (s.speed + 200) / handling * (s.unkRudderPosition * s_heading5 / 15 / 100);
    int turnGoal;
    if (s.speed < 0 && s.unkRudderPosition == 0) {
        turnGoal = g_defaultWindFromHeading - s.heading > 0 ? -s_windDriftTurn : s_windDriftTurn;
    } else {
        if (s.flags & SF_Unknown8) {
            turn *= 2;
            s.unkTurnRate = turn;
        }
        turnGoal = turn;
        if (shipIndex != 0 && shipIndex < FLEET_SIZE) {
            turnGoal *= 2;
            if (abs(s.targetHeading - s.heading) > s_heading45) {
                turnGoal *= 2;
            }
        }
    }
    int frameMs = ClampedFrameMs();
    int turnRate = s.unkTurnRate + (turnGoal - s.unkTurnRate) / 25 / (s.unkRudderPosition != 0 ? 16 : 4) * frameMs;
    s.unkTurnRate = turnRate;
    if (!(g_gameFlags & GF_UnkPaused)) {
        int maxRate = shipIndex != 0 ? 500 : 200;
        int rate = g_worldRate;
        if (rate < 0) {
            rate = 0;
        }
        if (rate > maxRate) {
            rate = maxRate;
        }
        s.heading += ClampedFrameMs() * rate / s_minFrameMs * (turnRate / 3 / 30);
    }

    if (speed > 0) {
        if (shipIndex >= FLEET_SIZE && speed < 300) {
            speed = 300;
        }
    } else if (s.unkRudderPosition == 0) {
        speed *= 2;
    }
    speed += abs(turnRate) * speed * -2 / s_heading5;
    if (abs(g_defaultWindFromHeading - s.heading) <= s_heading60) {
        speed = (s.maneuverability + 6) * speed / 10;
    } else {
        int maneuverability = s.maneuverability;
        if (maneuverability < 2) {
            maneuverability = 2;
        } else if (maneuverability > 4) {
            maneuverability = 4;
        }
        speed = (maneuverability + 2) * speed / 6;
    }

    if (shipIndex == 0) {
        if (!(g_player.gameFlags & PGF_FullSails)) {
            speed += speed / -3;
        }
        if (((g_gameFlags & GF_Unknown14) || (g_fleetStragglerFlags & 1)) && speed > 0) {
            speed /= 2;
        }
        if ((g_fleetStragglerFlags & 2) && speed > 0) {
            speed /= 2;
        }
        if (g_unkPlayerLandDistance < 120 && speed > 0) {
            speed += 200;
        }
        if ((kTick & 7) == 0) {
            g_fleetStragglerFlags = 0;
        }
        if (g_unkPlayerLandDistance < 100 && g_ships[0].speed < 0) {
            g_ships[0].speed = 0;
            speed = 0;
        }
    } else if (shipIndex < FLEET_SIZE || (s.flags & SF_UnkFollowPlayer)) {
        int flags = s.flags | SF_UnkIsEscort;
        s.flags = (eShipFlags)flags;
        int keepUp = followDistance / 1000 * g_ships[0].speed / 333;
        if (speed > keepUp) {
            speed = keepUp;
        }
        if (flags & SF_UnkFollowPlayer) {
            s.speed = keepUp;
            speed = keepUp;
        } else {
            if (followDistance > 800000) {
                g_fleetStragglerFlags |= 1;
            }
            if (followDistance > 1000000) {
                g_fleetStragglerFlags |= 2;
                g_struct1.SetText("Wait for me!");
                DrawWorldText(g_strBuffer, 0xff000000, s.xPosHi / 1000, s.yPosHi / 1000 - 500, 500, 0,
                              (int)(((g_gameFlags & GF_Unknown6) ? -90 : -70) * BINARY_ANGLE_PER_DEGREE),
                              g_worldTextCamera, 500, 12, 0);
            }
        }
    } else if (leader > 0) {
        speed = g_ships[leader].speed * followDistance / s_shipSpacing;
        s.speed = speed;
    }

    int currentSpeed = s.speed;
    if (currentSpeed > 0 && speed > 0) {
        int fullStrength = (10 - g_difficulty) * 30;
        speed = (-s.sailDamage - s.hullDamage / 2 + fullStrength) * speed / fullStrength;
    }
    if (s.hullDamage >= s_wreckedHull) {
        speed = 0;
    }
    int paused = g_gameFlags & GF_UnkPaused;
    if (!paused) {
        int change = speed - currentSpeed;
        s.speed = ((shipIndex != 0) + 1) * change / g_shipTypes[s.type].handling / 6 + currentSpeed + Sign(change);
    }
    if ((g_gameFlags & (GF_InLandingParty | GF_UnkTimePassingRapidly)) && shipIndex < FLEET_SIZE) {
        return;
    }
    if (paused) {
        return;
    }

    if (s.unkMsUntilThink == 0) {
        int step = s.speed;
        int heading = s.heading;
        int x = SafeGetAxisAlignedDistance(heading, step) * g_worldRate * gc_unkDistDivisor * 5 / 4 / 30 + s.xPosHi;
        int y = SafeGetAxisAlignedDistance(heading + s_heading90, step) * g_worldRate * gc_unkDistDivisor * 5 / 4 / 30
                + s.yPosHi;
        bool blocked = false;
        if (shipIndex == 0) {
            int xMed = x / 1000;
            int yMed = y / 1000;
            if ((int)g_pUnkCameraController->GetGroundHeight(true, (float)xMed, (float)yMed, true) != 0
                || g_pUnkCameraController->IsSurfaceTypeAt((float)xMed, (float)yMed, g_unkSailSurfaceTypes, false)
                || (g_unkBadBattleOutcomeTimer == 0 && g_unkPlayerLandDistance < 50)) {
                blocked = true;
            }
            if (blocked && g_unkBadBattleOutcomeTimer == 0) {
                // Land ahead: a port to enter, a shore to land on, or a coast to turn away from.
                int city = GetClosestCityMed(s.xPosHi / 1000, s.yPosHi / 1000, -1, 2000, CF_Invisible);
                if (city == -1) {
                    if (FUN_00475850()) {
                        g_struct1.SetText("Do you wish to form a landing party and go ashore?\n No, sail away.\n Yes, "
                                          "we'll anchor here.\n");
                        WordWrap(s_snapToTextLines, 0);
                        int answer = UnkShowMsgOrAskPlayer(g_windowWidth2 / 4, g_windowHeight2 / 8 + 1, "snap", 0, -1,
                                                           NULL, NULL, -1, 0, 0);
                        if (answer == 1 && g_player.crew >= s_minLandingCrew) {
                            FUN_0045c270(1);
                            g_ships[0].unkTurnRate = 0;
                        } else {
                            if (answer == 1) {
                                g_struct1.SetText("You must have at least 10 crew members to form a landing party.\n");
                                WordWrap(s_snapToTextLines, 0);
                                UnkShowMsgOrAskPlayer(g_windowWidth2 / 4, g_windowHeight2 / 8 + 1, "snap", 0, -1, NULL,
                                                      NULL, -1, 0, 0);
                            }
                            for (int i = 0; i < SHIP_COUNT; i++) {
                                if (i < FLEET_SIZE || (g_ships[i].flags & SF_UnkFollowPlayer)) {
                                    g_ships[i].heading += s_heading180;
                                }
                            }
                            g_unkBadBattleOutcomeTimer = 40;
                        }
                    } else if (!IsInputActive(INPUT_KEY_VIRTUAL + VK_LEFT, "Sail")
                               && !IsInputActive(INPUT_KEY_VIRTUAL + VK_DOWN, "Sail")) {
                        g_ships[0].heading += ((g_ships[0].xPosHi & 0x32) ? -1 : 1) * s_coastTurn;
                    }
                } else {
                    g_unkBadBattleOutcomeTimer = 20;
                    EnterPort(city);
                    g_unkBadBattleOutcomeTimer = 80;
                }
            }
        }
        if (!blocked) {
            s.xPosHi = x;
            s.yPosHi = y;
        }
    } else {
        int flags = s.flags;
        s.unkMsUntilThink -= g_worldRate / 100;
        if ((flags & SF_UnkMission2) && s.unkMsUntilThink > 300) {
            s.unkMsUntilThink = 300;
        }
        if ((flags & SF_UnkMission2) && s.missionIndex > 0
            && g_missions[s.missionIndex].detailedType == MT_DefeatMontalban) {
            s.unkMsUntilThink = 0;
        }
        if (s.unkMsUntilThink <= 0) {
            s.unkMsUntilThink = 0;
            if (flags & SF_Unknown9) {
                if (flags & SF_HasTopPirate) {
                    // A top pirate sails out of his port only when the player comes near.
                    if (GetRoughDistanceBetweenShips(shipIndex, 0) >= 16 || (g_gameFlags & GF_UnkTimePassingRapidly)) {
                        s.unkMsUntilThink += rand() % 750;
                        return;
                    }
                    do {
                        s.destinationCity = GetClosestCity(g_playerXPosLo, g_playerYPosLo, (1 << (rand() % 4)) | NM_Spanish,
                                                           9999, CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort);
                    } while (s.destinationCity == -1);
                    ClearShipFlags(s, SF_Unknown9 | SF_Unknown8 | SF_UnkReturningToStartCity);
                    s.field_54 = 0;
                }
                flags = s.flags;
                if (flags & SF_UnkTreasureFleet) {
                    s.destinationCity = (short)g_treasureShipCity;
                    if (s.destinationCity == -1) {
                        EndShipGroupMission(shipIndex, 1);
                        return;
                    }
                }
                if (flags & SF_UnkHasVillain) {
                    int tries = 0;
                    int city;
                    eCityFlags cityFlags;
                    do {
                        do {
                            city = rand() % MAJOR_CITY_COUNT;
                        } while (g_cityStats[city].nation != NAT_Spanish && ++tries < 1000);
                        cityFlags = g_cityStats[city].flags;
                    } while (!(cityFlags & CF_HasPort) || GetRoughDistanceBetweenCities(city, s.startingCity) > 154
                             || (cityFlags & (CF_Invisible | CF_UnkIgnored)) || city == s.destinationCity);
                    flags = (s.flags & ~(SF_Unknown9 | SF_Unknown8 | SF_UnkReturningToStartCity)) | SF_UnkMissionDescribed;
                    s.destinationCity = (short)city;
                    s.flags = (eShipFlags)flags;
                    s.field_54 = 0;
                }
                int now = g_elapsedGameTicks;
                if (s.destinationCity == s.startingCity) {
                    s.unkMsUntilThink = rand() % 500 + 200;
                    if (s.flags & SF_UnkTreasureFleet) {
                        bool fleetHome = true;
                        for (int i = FLEET_SIZE; i < SHIP_COUNT; i++) {
                            if (g_ships[i].type != -1
                                && (g_ships[i].flags & (SF_UnkTreasureFleet | SF_Unknown9)) == SF_UnkTreasureFleet) {
                                fleetHome = false;
                            }
                        }
                        if (fleetHome) {
                            SelectNewTreasureShipCity();
                        }
                    }
                } else {
                    int escort = s.escortEscorting;
                    if (escort > 0 && (g_ships[escort].flags & SF_Unknown9)) {
                        s.unkMsUntilThink = 100;
                    } else {
                        int heading = g_cities[s.startingCity].shipLaunchDirection << 29;
                        ClearShipFlags(s, SF_Unknown9 | SF_Unknown8);
                        s.createdTime = now;
                        s.targetHeading = heading;
                        s.heading = heading;
                        if (escort < 0) {
                            g_ships[-escort].unkMsUntilThink = 10;
                        }
                        s.createdTime = now;
                    }
                }
            }
        }
        if (s.unkMsUntilThink != 0 && !(s.flags & SF_Unknown5)) {
            DrawMapShip(shipIndex);
            return;
        }
    }
    if (shipIndex == 0) {
        AdvanceWorldTime();
        return;
    }

    DrawMapShip(shipIndex);
    if (s.type == -1) {
        return;
    }
    int x = s.xPosHi;
    int y = s.yPosHi;
    int cellX = CellOf(x);
    int cellY = CellOf(y);
    int playerDistance = GetRoughDistanceFromComponents(x - g_ships[0].xPosHi, y - g_ships[0].yPosHi) * 2 / 1000 / 10
                         / gc_unkDistDivisor;
    int enemy = s.unkBattlingShip;
    int fightDistance = 0;
    if (enemy != 0) {
        fightDistance = GetRoughDistanceFromComponents(x - g_ships[enemy].xPosHi, y - g_ships[enemy].yPosHi) / 1000 / 10
                        / gc_unkDistDivisor;
    }

    int flags = s.flags;
    if ((flags & SF_Unknown5) && s.field_5E <= 0 && enemy != 0 && s.hullDamage < s_wreckedHull && fightDistance < 128) {
        if (enemy == -1 || (g_ships[enemy].type != -1 && g_ships[enemy].hullDamage < s_wreckedHull)) {
            if (enemy != -1 && (flags & SF_UnkMission2) && rand() % 30 == 0 && s.cannon != 0) {
                FUN_0045ac90(0, s.xPosHi / 1000, s.yPosHi / 1000, g_ships[s.unkBattlingShip].xPosHi / 1000,
                             g_ships[s.unkBattlingShip].yPosHi / 1000, -1, 1, -1, true);
            }
            int maneuverability = s.maneuverability;
            int reload = (g_shipTypes[s.type].maxCannons + 100) / (maneuverability + 1);
            s.field_5E--;
            if (s.field_5E < -reload) {
                s.field_5E = s.cannon;
                if (s.unkBattlingShip != -1) {
                    g_ships[s.unkBattlingShip].hullDamage += rand1(s.cannon * maneuverability / 2);
                    g_ships[s.unkBattlingShip].sailDamage += rand1(s.maneuverability * s.cannon / 2);
                    s.unkMsUntilThink = 150;
                    g_ships[s.unkBattlingShip].unkMsUntilThink = 150;
                    ship& target = g_ships[s.unkBattlingShip];
                    if ((target.flags & (SF_HasTopPirate | SF_UnkHasVillain)) && target.hullDamage >= s_wreckedHull) {
                        target.hullDamage = 90;
                    }
                    ship& loser = g_ships[s.unkBattlingShip];
                    if ((!(loser.flags & SF_HasTopPirate) && loser.hullDamage > 75) || loser.sailDamage > 75) {
                        loser.hullDamage = s_wreckedHull;
                        EndFight(g_ships[s.unkBattlingShip]);
                        EndFight(s);
                    }
                }
            }
        } else {
            EndFight(s);
        }
    }
    if ((s.flags & SF_Unknown5) && s.unkMsUntilThink == 0
        && (s.unkBattlingShip == 0 || s.hullDamage >= s_wreckedHull || fightDistance >= 128)) {
        EndFight(s);
    }
    while (s.field_5E > 0) {
        if (rand1(s.field_5E) > s.field_5E / 3) {
            break;
        }
        s.field_5E--;
    }
    if (shipIndex < FLEET_SIZE) {
        goto sinking;
    }

    if (playerDistance > 500) {
        ClearShipFlags(s, SF_Unknown2);
    }
    if (playerDistance < g_nearestShipDistance && IsShipApproachable(shipIndex)) {
        g_unkShipIndex1 = shipIndex;
        g_nearestShipDistance = playerDistance;
    }
    {
        x = s.xPosHi;
        y = s.yPosHi;
        int nearestShip = -1;
        int nearestCity = -1;
        int cityDistance = 0xfffffff;
        int distance = GetRoughDistanceFromComponents(x - g_ships[0].xPosHi, y - g_ships[0].yPosHi) / 1000;
        if (!(s.flags & (SF_Unknown24 | SF_UnkFollowPlayer)) && distance < 333 && g_unkBadBattleOutcomeTimer <= 0
            && g_unkPlayerLandDistance > 200) {
            g_unkShipSighted = 1;
            SetShipFlags(s, SF_Unknown24);
        }
        if (distance > 2000) {
            ClearShipFlags(s, SF_Unknown24);
        }

        // What to watch: the nearest ship (or the one being chased) and the nearest city. Rescanned every eighth
        // tick, staggered by ship.
        int shipDistance = 0xfffffff;
        int watched;
        if (s.field_54 != 0 && (kTick + shipIndex) % 8 != 0) {
            watched = s.field_52;
            shipDistance = GetRoughDistanceFromComponents(x - g_ships[watched].xPosHi, y - g_ships[watched].yPosHi);
            nearestCity = s.field_54;
            cityDistance = GetRoughDistanceFromComponents(x / 1000 - g_cityStats[nearestCity].xPosLo * 1000,
                                                          y / 1000 - g_cityStats[nearestCity].yPosLo * 1000);
        } else {
            g_unkNVisible = (s.flags >> 3) & 1;
            for (int i = (g_gameFlags & GF_UnkTimePassingRapidly) ? FLEET_SIZE : 0; i < SHIP_COUNT; i++) {
                const ship& other = g_ships[i];
                if (other.type == -1 || i == shipIndex || other.hullDamage >= s_wreckedHull
                    || (other.flags & (SF_UnkNoValuables | SF_Unknown9)) || g_elapsedGameTicks - other.createdTime < 50) {
                    continue;
                }
                if (other.flags & SF_UnkMission2) {
                    g_unkNVisible++;
                }
                if (i == 0 || i >= FLEET_SIZE) {
                    int d = GetRoughDistanceFromComponents(x - other.xPosHi, y - other.yPosHi);
                    if (d < shipDistance) {
                        shipDistance = d;
                        nearestShip = i;
                    }
                }
            }
            // Two traders sailing close together the same way become one.
            if (s.career == CAR_NothingSpecial && s.missionIndex <= 0 && !(s.flags & SF_UnkMission2)
                && shipDistance < 500000 && g_ships[nearestShip].career != CAR_Escort
                && (s.destinationCity == g_ships[nearestShip].destinationCity
                    || abs(s.heading - g_ships[nearestShip].heading) < s_heading15)) {
                EndShipGroupMission(shipIndex, 1);
                return;
            }
            if (s.targetShip > 0) {
                int chased = s.targetShip;
                if (g_ships[chased].type == -1) {
                    s.targetShip = 0;
                } else {
                    int chaserFlags = s.flags & ~SF_UnkReturningToStartCity;
                    s.flags = (eShipFlags)chaserFlags;
                    const ship& prey = g_ships[chased];
                    nearestShip = chased;
                    shipDistance = GetRoughDistanceFromComponents(x - prey.xPosHi, y - prey.yPosHi);
                    if (shipDistance < 5000000 && !(chaserFlags & SF_Unknown5)) {
                        int preyHeading = prey.heading;
                        s.targetHeading = GetHeadingFromVector(
                            SafeGetAxisAlignedDistance(preyHeading, shipDistance) + (prey.xPosHi - x),
                            SafeGetAxisAlignedDistance(preyHeading + s_heading90, shipDistance) + (prey.yPosHi - y));
                    }
                }
            }
            watched = nearestShip;
            // A top pirate whose treasure the player took goes after the player.
            if ((s.flags & SF_HasTopPirate) && (s.flags & SF_UnkMission2) && s.hullDamage < 25 && s.sailDamage < 25
                && (g_topPirates[s.stock.topPirate.topPirateOwner].flags & TPF_PlayerGotTreasure)
                && !(g_gameFlags & GF_UnkTimePassingRapidly)) {
                shipDistance = GetRoughDistanceFromComponents(x - g_ships[0].xPosHi, y - g_ships[0].yPosHi);
                watched = 0;
            }
            s.field_52 = (short)watched;
            for (int city = 0; city < MAJOR_CITY_COUNT; city++) {
                if (g_cityStats[city].flags & (CF_Invisible | CF_UnkIgnored)) {
                    continue;
                }
                int d = GetRoughDistanceFromComponents(x / 1000 - g_cityStats[city].xPosLo * 1000,
                                                       y / 1000 - g_cityStats[city].yPosLo * 1000);
                if (d < cityDistance) {
                    nearestCity = city;
                    cityDistance = d;
                }
            }
            if (s.destinationCity > MAJOR_CITY_COUNT) {
                int city = s.destinationCity;
                int d = GetRoughDistanceFromComponents(x / 1000 - g_cityStats[city].xPosLo * 1000,
                                                       y / 1000 - g_cityStats[city].yPosLo * 1000);
                if (d < cityDistance) {
                    cityDistance = d;
                    nearestCity = city;
                }
            }
            s.field_54 = (short)nearestCity;
        }
        shipDistance /= 1000;

        // A warship near the coast turns off a ship crossing its bow.
        if (g_distFromLandMap[cellX * s_mapCellsHigh + cellY] > 1 && shipDistance < 2000 && (s.flags & SF_UnkMission2)
            && !(s.flags & (SF_Unknown8 | SF_HasTopPirate)) && s.career != CAR_PirateHunter && s.targetShip <= 0) {
            const ship& other = g_ships[watched];
            int otherX = other.xPosHi;
            int dy = other.yPosHi - y;
            int heading = s.heading;
            if (abs(GetHeadingFromVector(otherX - x, dy) - heading) < s_heading30) {
                int otherSpeed = other.speed;
                int otherHeading = other.heading;
                int aheadX = SafeGetAxisAlignedDistance(
                                 otherHeading, ((watched == 0 && g_player.nShips != 1) ? 0 : 2) * otherSpeed * 1000)
                             + otherX;
                int aheadY = SafeGetAxisAlignedDistance(otherHeading + s_heading90,
                                                        ((watched == 0 && g_player.nShips != 1) ? 0 : 2) * otherSpeed
                                                            * 1000);
                s.targetHeading = heading - Sign(GetHeadingFromVector(aheadX - x, aheadY + dy) - heading) * s_heading30;
            }
        }

        if (shipDistance < cityDistance && !(s.flags & SF_UnkReturningToStartCity)
            && (watched > 0
                || ((s.flags & SF_HasTopPirate)
                    && (g_topPirates[s.stock.topPirate.topPirateOwner].flags & TPF_PlayerGotTreasure)))) {
            int attackerFlags = s.flags;
            ship& other = g_ships[watched];
            if (s.hullDamage < 50 && s.sailDamage < 50 && other.nation != NAT_Pirate
                && ((g_warPeace[s.nation * 8 + other.nation] == WP_War
                     && ((s.career == CAR_Privateer && s.cannon >= other.cannon) || s.career == CAR_Raider))
                    || s.targetShip == watched)
                && shipDistance < 3000) {
                int lead = shipDistance * 3 / 4 * 1000;
                s.targetHeading = GetHeadingFromVector(
                    SafeGetAxisAlignedDistance(other.heading, lead) + (other.xPosHi - x),
                    SafeGetAxisAlignedDistance(other.heading + s_heading90, lead) + (other.yPosHi - y));
                if (shipDistance < gc_unkDistDivisor * 1000 / 6) {
                    if (watched != 0) {
                        if ((attackerFlags & (SF_HasTopPirate | SF_Unknown5)) == SF_HasTopPirate) {
                            topPirate& pirate = g_topPirates[s.stock.topPirate.topPirateOwner];
                            pirate.shipsCaptured++;
                            pirate.goldPlundered += other.stock.normal.gold;
                        }
                        int broadside = GetHeadingFromVector(other.xPosHi - x, other.yPosHi - y) + s_heading90;
                        s.targetHeading = broadside;
                        s.unkMsUntilThink = 150;
                        s.unkBattlingShip = (short)watched;
                        s.flags = (eShipFlags)(attackerFlags | SF_Unkown6 | SF_Unknown5);
                        other.unkMsUntilThink = 150;
                        int otherFlags = other.flags;
                        other.targetHeading = broadside;
                        other.unkBattlingShip = (short)shipIndex;
                        other.flags = (eShipFlags)((otherFlags & ~SF_UnkFollowPlayer) | SF_Unknown5);
                    }
                } else {
                    EndFight(s);
                }
            }
            // Traders and smugglers run from privateers and raiders of an enemy nation.
            if (shipDistance < gc_unkDistDivisor * 2400 && s.missionIndex <= 0
                && (s.career == CAR_NothingSpecial || s.career == CAR_Smuggler || (s.flags & SF_HasTopPirate))
                && g_warPeace[s.nation * 8 + g_ships[watched].nation] == WP_War
                && (g_ships[watched].career == CAR_Privateer || g_ships[watched].career == CAR_Raider)) {
                s.targetHeading = GetHeadingFromVector(s.xPosHi - g_ships[watched].xPosHi,
                                                       s.yPosHi - g_ships[watched].yPosHi);
            }
        } else {
            int career = s.career;
            if (career == CAR_Privateer && (cityDistance < 3000 || s.hullDamage >= 50 || s.sailDamage > 50)) {
                SendShipToNearestPort(shipIndex);
            }
            // A raider bombards an enemy city it passes, then sails home.
            if (career == CAR_Raider && cityDistance < 2000
                && g_warPeace[s.nation * 8 + g_cityStats[nearestCity].nation] == WP_War && s.hullDamage < 50
                && s.sailDamage < 50 && !(s.flags & SF_UnkReturningToStartCity)) {
                int raiderFlags = s.flags;
                if (s.unkMsUntilThink == 0) {
                    int cityXMed = g_cityStats[nearestCity].xPosLo * 1000;
                    int cityYMed = g_cityStats[nearestCity].yPosLo * 1000;
                    int xMed = x / 1000;
                    int yMed = y / 1000;
                    s.targetHeading = GetHeadingFromVector(cityXMed - xMed, cityYMed - yMed) + s_heading90;
                    s.unkMsUntilThink = 500;
                    s.flags = (eShipFlags)(raiderFlags | SF_Unkown6 | SF_Unknown5);
                    s.unkBattlingShip = -1;
                    if ((raiderFlags & SF_UnkMission2) && s.cannon != 0) {
                        FUN_0045ac90(10, xMed, yMed, cityXMed, cityYMed, -1, 1, -1, true);
                    }
                } else if (s.unkMsUntilThink == 1) {
                    s.flags = (eShipFlags)(raiderFlags & ~(SF_Unkown6 | SF_Unknown5));
                    SendShipToNearestPort(shipIndex);
                    cityStats& raided = g_cityStats[nearestCity];
                    raided.wealthLevel -= raided.wealthLevel / 10;
                    raided.garrisonLevel -= raided.garrisonLevel / 4;
                    g_cities[nearestCity].angerAtPlayer += 50;
                    s.unkBattlingShip = 0;
                    s.field_5E = 0;
                    s.unkMsUntilThink = 0;
                    if (s.missionIndex > 0) {
                        HandleMissionOutcome(s.missionIndex, MS_ShipArrived);
                    }
                    if (raided.type == CT_Settlement) {
                        raided.nation = (char)s.nation;
                        AddLogEvent(LE_NationCapturedSettlement, s.nation, nearestCity, 0);
                    }
                }
            }
        }
    }

    if ((s.career == CAR_Privateer || s.career == CAR_Raider) && (s.hullDamage >= 50 || s.sailDamage >= 50)) {
        SendShipToNearestPort(shipIndex);
    }
    if (s.nation == NAT_Pirate && (s.flags & SF_UnkMission1) && (s.hullDamage != 0 || s.sailDamage != 0)) {
        SendShipToNearestPort(shipIndex);
    }
    {
        cellX = CellOf(s.xPosHi);
        cellY = CellOf(s.yPosHi);
        int flags = s.flags;
        if (flags & SF_UnkFollowPlayer) {
            // A ship following the player gives up when the detour has grown too long.
            int city = s.destinationCity;
            bool keepFollowing = false;
            if (GetRoughDistanceFromComponents(g_cityStats[city].xPosLo - cellX, g_cityStats[city].yPosLo - cellY) > 6) {
                int legLength = GetRoughDistanceBetweenCities(s.destinationCity, s.startingCity);
                if (legLength >= GetRoughDistanceToCity(s.destinationCity, shipIndex)
                                     + (g_elapsedGameTicks - s.createdTime) / 250 - 4
                    && !(g_gameFlags & GF_UnkTimePassingRapidly)) {
                    keepFollowing = true;
                }
            }
            if (!keepFollowing) {
                s.flags = (eShipFlags)(flags & ~SF_UnkFollowPlayer);
            }
        }
        if (cellX < 0 || cellY < 0 || cellX >= s_mapCellsWide || cellY >= s_mapCellsHigh) {
            if (s.flags & SF_HasTopPirate) {
                // A top pirate who sails off the map comes back from the port nearest the player.
                int city;
#ifdef PIRATES_BUGFIX
                // The original rolls until the roll is the nearest port, forever when there is none (-1) or it is
                // not one of the first MAJOR_CITY_COUNT; then take that port, or with none any major city.
                int nearest = GetClosestCity(CellOf(g_ships[0].xPosHi), CellOf(g_ships[0].yPosHi), -1, 9999,
                                             CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort);
                if (nearest >= MAJOR_CITY_COUNT) {
                    city = nearest;
                } else if (nearest < 0) {
                    city = rand() % MAJOR_CITY_COUNT;
                } else {
                    do {
                        city = rand() % MAJOR_CITY_COUNT;
                    } while (city != nearest);
                }
#else
                do {
                    city = rand() % MAJOR_CITY_COUNT;
                } while (GetClosestCity(CellOf(g_ships[0].xPosHi), CellOf(g_ships[0].yPosHi), -1, 9999,
                                        CF_Invisible | CF_UnkIgnored | CF_UnkWithoutPort) != city);
#endif
                int portX = g_cityStats[city].xPosLo * 1000000;
                int portY = g_cityStats[city].yPosLo * 1000000;
                int heading = g_cities[city].shipLaunchDirection << 29;
                s.xPosHi = portX;
                s.yPosHi = portY;
                s.targetHeading = heading;
                s.heading = heading;
                s.speed = 300;
                s.xPosHi = SafeGetAxisAlignedDistance(heading, s_shipSpacing) + portX;
                s.yPosHi = SafeGetAxisAlignedDistance(heading + s_heading90, s_shipSpacing) + portY;
                return;
            }
            EndShipGroupMission(shipIndex, 2);
            return;
        }
        if ((cellX == oldCellX && cellY == oldCellY && !(s.flags & (SF_Unknown8 | SF_Unknown4))) || leader > 0
            || (s.flags & (SF_UnkFollowPlayer | SF_Unknown5))) {
            goto sinking;
        }

        if (s.career == CAR_Raider && g_warPeace[s.nation * 8 + g_cityStats[s.destinationCity].nation] != WP_War) {
            SendShipToNearestPort(shipIndex);
        }
        // Where the ship is going: the cell off its port's harbour (the port itself once it is there), or a ship.
        flags = s.flags;
        int destCity = s.destinationCity;
        int approach = (flags & SF_Unknown8) ? 0 : 1;
        int destX = g_dirToXOffset[g_cities[destCity].shipLaunchDirection] * approach + g_cityStats[destCity].xPosLo;
        int destY = g_dirToYOffset[g_cities[destCity].shipLaunchDirection] * approach + g_cityStats[destCity].yPosLo;
        int portCity = destCity;
        if (flags & SF_UnkReturningToStartCity) {
            int home = s.startingCity;
            destX = g_dirToXOffset[g_cities[home].shipLaunchDirection] * approach + g_cityStats[home].xPosLo;
            destY = g_dirToYOffset[g_cities[home].shipLaunchDirection] * approach + g_cityStats[home].yPosLo;
            if (GetRoughDistanceFromComponents(destX - oldCellX, destY - oldCellY) > 3) {
                s.flags = (eShipFlags)(flags & ~SF_Unknown8);
            }
            portCity = home;
        }
        int career = s.career;
        if (career == CAR_Raider) {
            portCity = s.startingCity;
        }
        if (career == CAR_Privateer && s.hullDamage < 50 && s.sailDamage < 50
            && !(s.flags & SF_UnkReturningToStartCity)) {
            // A privateer hunts the nearest ship of a nation at war with its own.
            int bestDistance = 0xfffffff;
            int prey = -1;
            for (int i = FLEET_SIZE; i < SHIP_COUNT; i++) {
                const ship& other = g_ships[i];
                if (other.type == -1 || (other.flags & (SF_UnkNoValuables | SF_Unknown9))
                    || g_warPeace[s.nation * 8 + other.nation] != WP_War) {
                    continue;
                }
                int d = GetRoughDistanceFromComponents(s.xPosHi - other.xPosHi, s.yPosHi - other.yPosHi);
                if (d < bestDistance) {
                    prey = i;
                    bestDistance = d;
                }
            }
            if (prey == -1) {
                s.type = -1;
            } else {
                destX = CellOf(g_ships[prey].xPosHi);
                destY = CellOf(g_ships[prey].yPosHi);
                if (destX == cellX && destY == cellY) {
                    s.startingCity = (short)GetCityNearShip(shipIndex);
                    destX = g_cityStats[s.startingCity].xPosLo;
                    destY = g_cityStats[s.startingCity].yPosLo;
                }
                approach = -1;
            }
        }
        if (s.targetShip > 0 && s.hullDamage < 50) {
            const ship& chased = g_ships[s.targetShip];
            int direction = ((chased.heading >> 28) + 1) >> 1 & 7;
            destX = (chased.xPosHi / 1000 + 500) / 1000 + g_dirToXOffset[direction];
            destY = (chased.yPosHi / 1000 + 500) / 1000 + g_dirToYOffset[direction];
            approach = -1;
        }

        if (career == CAR_PirateHunter) {
            // A pirate hunter steers for the player for as long as it stays within reach of its home port.
            int home = s.startingCity;
            destX = g_playerXPosLo;
            destY = g_playerYPosLo;
            if (GetRoughDistanceToCity(home, shipIndex) > GetOverallCityAnger(home)
                || (g_gameFlags & GF_UnkTimePassingRapidly)
                || g_ships[0].hullDamage > (10 - g_player.favorWithNations[s.nation]) * 5) {
                s.career = CAR_Raider;
                SendShipToNearestPort(shipIndex);
            }
        } else if ((abs(cellX - destX) <= 1 && abs(cellY - destY) <= 1) || (s.flags & SF_Unknown8)) {
            if (career == CAR_Raider && !(s.flags & SF_UnkReturningToStartCity) && destCity > MAJOR_CITY_COUNT) {
                // A raider at an enemy settlement with few defenders takes it.
                int nation = s.nation;
                if (g_warPeace[nation * 8 + g_cityStats[destCity].nation] == WP_War
                    && g_cities[destCity].romanceProgress < 5) {
                    g_cityStats[destCity].nation = (char)s.nation;
                    AddLogEvent(LE_NationCapturedSettlement, nation, destCity, 0);
                    if ((s.flags & SF_UnkMission2) && !(g_gameFlags & GF_UnkTimePassingRapidly)) {
                        UnkPlaySound1(0, -1, -1, s_settlementCapturedSound, -1, -1, -1.0f);
                    }
                    int captured = s.destinationCity;
                    g_cityStats[captured].flags =
                        (eCityFlags)((g_cityStats[captured].flags & ~CF_Unknown19) | CF_UnkGratefulCapturedHideFlavor);
                    g_cities[captured].romanceProgress = 0;
                }
                SendShipToNearestPort(shipIndex);
            } else {
                flags = s.flags;
                if (!(flags & SF_Unknown8)) {
                    if (approach != -1) {
                        s.flags = (eShipFlags)(flags | SF_Unknown8);
                        g_unkCityTimes[destCity] = g_elapsedGameTicks;
                        if (flags & SF_UnkMission2) {
                            s.flags = (eShipFlags)((flags | SF_Unknown8) & ~SF_UnkShipDescribedHasDeliveryMission);
                        }
                    }
                } else {
                    if (s.type == ST_WarCanoe) {
                        // Indian traders bring their goods to the town.
                        cityStats& stats = g_cityStats[destCity];
                        stats.wealthLevel += (200 - stats.wealthLevel) / 8;
                        city& town = g_cities[destCity];
                        town.shopGoods[1] += g_ships[shipIndex].stock.normal.food;
                        town.shopGoods[2] += g_ships[shipIndex].stock.normal.goods;
                        town.shopGoods[3] += g_ships[shipIndex].stock.normal.luxuries;
                        town.shopGoods[4] += g_ships[shipIndex].stock.normal.spice;
                        town.shopGoods[5] += g_ships[shipIndex].stock.normal.sugar;
                    }
                    if (flags & SF_UnkMission1) {
                        // In port: stay a while, repaired, facing the harbour mouth.
                        s.flags = (eShipFlags)(flags | SF_Unknown9);
                        int stay = rand() % 1000 + 500;
                        s.unkMsUntilThink = (short)stay;
                        flags = s.flags;
                        short port = (flags & SF_UnkReturningToStartCity) ? s.startingCity : s.destinationCity;
                        s.destinationCity = port;
                        s.startingCity = port;
                        s.heading = (g_cities[port].shipLaunchDirection ^ s_directionReverse) << 29;
                        s.flags = (eShipFlags)(flags & ~SF_UnkReturningToStartCity);
                        s.sailDamage = 0;
                        s.hullDamage = 0;
                        if (flags & SF_UnkHasVillain) {
                            s.unkMsUntilThink = (short)(stay + 6000);
                        }
                        if (flags & SF_HasTopPirate) {
                            s.unkMsUntilThink += 3000;
                        }
                        if (flags & SF_UnkTreasureFleet) {
                            s.stock.normal.goods -= rand1(s.stock.normal.goods / 2);
                            s.stock.normal.luxuries -= rand1(s.stock.normal.luxuries / 2);
                            s.stock.normal.gold += rand1(g_cityStats[s.destinationCity].wealthLevel * 5);
                            if (s.flags & SF_UnkMissionDescribed) {
                                s.unkMsUntilThink += 1000;
                                ClearShipFlags(s, SF_UnkMissionDescribed);
                            }
                        }
                    } else {
                        if (s.field_50 >= 100) {
                            EndShipGroupMission(shipIndex, 1);
                            return;
                        }
                        if (s.field_50 == 0
                            && GetRoughDistanceFromComponents(s.xPosHi / 1000 - g_cityLocations[portCity].unkXPosMed,
                                                              s.yPosHi / 1000 - g_cityLocations[portCity].unkYPosMed)
                                   < 1500) {
                            int arrival = g_unkTimeMs / 10;
                            if (arrival < 0) {
                                s.field_50 = 0;
                            } else {
                                if (arrival > 100) {
                                    arrival = 100;
                                }
                                s.field_50 = (short)arrival;
                            }
                        }
                    }
                }
            }
        }

        int heading = s.heading;
        if ((s.career == CAR_NothingSpecial || s.career == CAR_Smuggler) && s.escortEscorting >= 0
            && (s.flags & SF_UnkMission2) && !(s.flags & SF_UnkTreasureFleet) && s.missionIndex == 0
            && g_player.favorWithNations[s.nation] <= -g_shipTypes[s.type].size && s.maneuverability <= 2) {
            // A small trader of a nation that hates the player runs from the flagship, unless that is towards land.
            heading = GetDirectionFromVector(s.xPosHi - g_ships[0].xPosHi, s.yPosHi - g_ships[0].yPosHi);
            int fleeX = cellX + g_dirToXOffset[heading] * 2;
            int fleeY = cellY + g_dirToYOffset[heading] * 2;
            if (g_landCountMap[fleeX * s_mapCellsHigh + fleeY] <= 3) {
                destX = fleeX;
                destY = fleeY;
            }
#ifdef PIRATES_BUGFIX
            // ChooseSailingDirection takes a heading; the direction (0-7) the original passes always reads as north.
            heading <<= 29;
#endif
        }
        if (!(s.flags & SF_Unknown8)) {
            int direction = ChooseSailingDirection(heading, shipIndex, destX, destY, cellX, cellY);
            s.targetHeading = direction;
            if (direction == DIR_E) {
                s.targetHeading = direction;
            }
            if (s.targetHeading == -1) {
                if (!(s.flags & SF_UnkMission1)) {
                    EndShipGroupMission(shipIndex, 1);
                    return;
                }
                s.xPosHi = destX * 1000000;
                s.yPosHi = destY * 1000000;
                s.targetHeading = rand() % 8;
            }
            s.targetHeading = GetHeadingFromVector(
                (g_dirToXOffset[s.targetHeading] + cellX) * 1000 - s.xPosHi / 1000 + 500,
                (g_dirToYOffset[s.targetHeading] + cellY) * 1000 - s.yPosHi / 1000 + 500);
            flags = s.flags;
            int offEast = s.targetHeading - s_heading90;
            if (!(flags & SF_Unknown8) && abs(offEast) < s_heading45) {
                s.targetHeading = offEast > 0 ? s_heading90 + s_heading45 : s_heading45;
            }
            if (!(flags & SF_UnkMission2)) {
                s.heading = s.targetHeading;
            }
            if (flags & SF_Unknown4) {
                s.heading = s.targetHeading;
                s.flags = (eShipFlags)(flags & ~SF_Unknown4);
            }
        } else {
            int port = (s.flags & SF_UnkReturningToStartCity) ? s.startingCity : s.destinationCity;
            s.targetHeading = GetHeadingFromVector(g_cityLocations[port].unkXPosMed - s.xPosHi / 1000,
                                                   g_cityLocations[port].unkYPosMed - s.yPosHi / 1000);
        }
    }

sinking:
    if (s.hullDamage >= s_wreckedHull) {
        s.hullDamage += 10;
        if (s.hullDamage >= s_sunkHull) {
            if (shipIndex < FLEET_SIZE) {
                RemoveShipAndCargoFromFleet(shipIndex);
                UpdateCrewAndCargoAllocation(0, 1);
            } else {
                EndShipGroupMission(shipIndex, 2);
            }
        }
    }
}
