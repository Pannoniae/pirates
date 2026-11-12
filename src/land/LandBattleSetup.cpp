#include "land/LandBattleSetup.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/TextFormat.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "land/LandBattleTurn.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/Sky.h"
#include "scene/TownScenery.h"
#include "town/TownScene.h"

static const int s_placementHighlightSound = 0x36;
static const int s_placementSelectSound = 0x35;
static const unsigned int s_placementHighlightColour = 0xc0204080;

void DrawLandModifierKeys()
{
    if (!g_bKeypadSomething) {
        return;
    }
    bool ctrl = GetAsyncKeyState(VK_CONTROL) != 0;
    bool shift = GetAsyncKeyState(VK_SHIFT) != 0;
    int width;
    int height;
    if (ctrl) {
        width = height = 128;
        NiTexture* texture = FUN_004cddf0("button_highlight.dds", 0, 0, &width, &height);
        kHudQuad(texture, 0, 0, width, height, g_windowWidth2 * 4 / 5 - 23, g_windowHeight2 * 2 / 3 + 4, 100, 32,
                 0xffffffff, 0);
        width = height = 64;
        texture = FUN_004cddf0("button_up.dds", 0, 0, &width, &height);
        kHudQuad(texture, 0, 0, width, height, g_windowWidth2 * 4 / 5 + 52, g_windowHeight2 * 2 / 3 + 12, 52, 16,
                 0xffffffff, 0);
    } else if (shift) {
        width = height = 128;
        NiTexture* texture = FUN_004cddf0("button_highlight.dds", 0, 0, &width, &height);
        kHudQuad(texture, 0, 0, width, height, g_windowWidth2 * 4 / 5 + 26, g_windowHeight2 * 2 / 3 + 4, 104, 32,
                 0xffffffff, 0);
        width = height = 64;
        texture = FUN_004cddf0("button_up.dds", 0, 0, &width, &height);
        kHudQuad(texture, 0, 0, width, height, g_windowWidth2 * 4 / 5 + 2, g_windowHeight2 * 2 / 3 + 12, 50, 16,
                 0xffffffff, 0);
    } else {
        width = height = 64;
        NiTexture* texture = FUN_004cddf0("button_up.dds", 0, 0, &width, &height);
        kHudQuad(texture, 0, 0, width, height, g_windowWidth2 * 4 / 5 + 2, g_windowHeight2 * 2 / 3 + 12, 50, 16,
                 0xffffffff, 0);
        width = height = 64;
        texture = FUN_004cddf0("button_up.dds", 0, 0, &width, &height);
        kHudQuad(texture, 0, 0, width, height, g_windowWidth2 * 4 / 5 + 52, g_windowHeight2 * 2 / 3 + 12, 52, 16,
                 0xffffffff, 0);
    }
    g_struct1.SetText("Ctrl");
    DrawHudText(NULL, g_strBuffer, g_windowWidth2 * 4 / 5 + 10, g_windowHeight2 * 2 / 3 + 14, 60, 0xffffffff,
                HUD_ALIGN_LEFT, -1, 0);
    g_struct1.SetText("Shift");
    DrawHudText(NULL, g_strBuffer, g_windowWidth2 * 4 / 5 + 60, g_windowHeight2 * 2 / 3 + 14, 60, 0xffffffff,
                HUD_ALIGN_LEFT, -1, 0);
}

void StartLandTurn(int side)
{
    g_landActiveSide = side;
    for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
        LandUnit& unit = g_landUnits[side][i];
        unit.flags &= ~LUF_Done;
        unit.movesLeft = g_landUnitTypes[unit.type].moves;
        unit.stepCounter = 0;
        unit.destX = 0;
        unit.aiGoalX = 0;
        LandUnit& other = g_landUnits[1 - side][i];
        other.flags |= LUF_Done;
        other.movesLeft = 0;
        other.stepCounter = -99;
        other.destX = 0;
        other.aiGoalX = 0;
    }
    g_landSelectedUnit = -1;
    g_landNextUnit = 0;
}

bool IsAnyLandUnitActing()
{
    for (int side = 0; side < LAND_SIDE_COUNT; side++) {
        for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
            const LandUnit& unit = g_landUnits[side][i];
            if (unit.type != -1 && (unit.flags & (LUF_Firing | LUF_Charging | LUF_Engaged | LUF_Moving))
                && unit.panic < LAND_ROUTED) {
                return true;
            }
        }
    }
    return false;
}

int GetDirectionOfOffset(int dx, int dy)
{
#ifdef PIRATES_BUGFIX
    // There are eight directions; the original's ninth pass reads past the end of both tables.
    for (int dir = 0; dir < 8; dir++) {
#else
    for (int dir = 0; dir < 9; dir++) {
#endif
        if (g_dirToXOffset[dir] == dx && g_dirToYOffset[dir] == dy) {
            return dir;
        }
    }
    return -1;
}

// The grid's origin cell is column / row 8; the half cell rounds to the nearest cell.
int LandGridX(int x)
{
    return (x - g_landGridOriginX * LAND_CELL_SIZE + 8500) / LAND_CELL_SIZE % LAND_GRID_SIZE;
}

int LandGridY(int y)
{
    return (y - g_landGridOriginY * LAND_CELL_SIZE + 8500) / LAND_CELL_SIZE % LAND_GRID_SIZE;
}

int GetLandTerrain(int x, int y)
{
    return g_landTerrain[LandGridX(x)][LandGridY(y)];
}

int GetLandTerrainAtCell(int gridX, int gridY)
{
    return g_landTerrain[gridX % LAND_GRID_SIZE][gridY % LAND_GRID_SIZE];
}

bool HasLineOfSight(int fromX, int fromY, int toX, int toY, int side, int index)
{
    int cellX = fromX + LAND_CELL_SIZE / 2 - (fromX + LAND_CELL_SIZE / 2) % LAND_CELL_SIZE;
    int cellY = fromY + LAND_CELL_SIZE / 2 - (fromY + LAND_CELL_SIZE / 2) % LAND_CELL_SIZE;
    int dx = toX - cellX;
    int dy = toY - cellY;
    int distance = GetRoughDistanceFromComponents(dx, dy);
    if (distance >= 500) {
        unsigned int flags = g_landUnits[side][index].flags;
        if (!(flags & LUF_Unk80) || distance >= 1500) {
            if (flags & LUF_Visible) {
                distance -= 1000;
            }
            if (distance > 10000) {
                return false;
            }
            // Look along the line a quarter cell at a time, from three quarters of a cell out.
            int heading = GetHeadingFromVector(dx, dy);
            int quarters = distance * 4 / LAND_CELL_SIZE;
            for (int quarter = 3; quarter < quarters; quarter++) {
                int along = quarter * LAND_CELL_SIZE / 4;
                int y = SafeGetAxisAlignedDistance(heading + 0x40000000, along) + cellY;
                int x = SafeGetAxisAlignedDistance(heading, along) + cellX;
                if (GetLandTerrain(x, y) == LT_Forest) {
                    return false;
                }
            }
        }
    }
    return true;
}

void GetFormationPosition(int type, bool playerSide, int heading, int centreX, int centreY, int figure, int* x,
                          int* y)
{
    int steps = 24;
    if (type == LUT_Cavalry) {
        steps = 18;
    } else if (type == 4) {
        steps = 12;
    }
    steps -= steps / 3;
    const LandFormationSlot& slot = g_landFormation[playerSide][figure];
    int ahead = slot.ahead * LAND_CELL_SIZE / steps;
    *x = SafeGetAxisAlignedDistance(heading, ahead) + centreX;
    int right = heading + 0x40000000;
    int rowY = SafeGetAxisAlignedDistance(right, ahead) + centreY;
    *y = rowY;
    int across = slot.across * LAND_CELL_SIZE / steps;
    *x += SafeGetAxisAlignedDistance(right, across);
    *y = SafeGetAxisAlignedDistance(right + 0x40000000, across) + rowY;
}

void AddLandUnit(int side, int type, int figures, int gridX, int gridY, int facing)
{
    if (type == LUT_Cavalry) {
        figures -= figures / 3;
    }
    int i;
    for (i = 0; i < LAND_UNITS_PER_SIDE; i++) {
        if (g_landUnits[side][i].figures == 0) {
            break;
        }
    }
    if (i == LAND_UNITS_PER_SIDE) {
        return;
    }
    LandUnit& unit = g_landUnits[side][i];
    memset(&unit, 0, sizeof(unit));
    unit.type = type;
    unit.gridX = gridX;
    unit.gridY = gridY;
    unit.x = unit.gridX * LAND_CELL_SIZE + g_landOriginX;
    unit.y = unit.gridY * LAND_CELL_SIZE + g_landOriginY;
    unit.facing = facing;
    unit.heading = unit.facing << 29;
    unit.liveFigures = figures;
    unit.figures = figures;
    unit.movesLeft = g_landUnitTypes[unit.type].moves;
    unit.target = -1;
    unit.targetDistance = 0x7fff;
    for (int f = 0; f < figures; f++) {
        int x;
        int y;
        GetFormationPosition(type, side == 0, unit.heading, unit.x, unit.y, f, &x, &y);
        unit.figureX[f] = x;
        unit.figureY[f] = y;
        unit.figureHeading[f] = unit.heading;
        unit.figureAnim[f] = LFA_Stand;
    }
    if (side == 0) {
        unit.destX = unit.figureX[0];
        unit.destY = unit.figureY[0];
    }
}

int FindLandUnitAt(int gridX, int gridY, int side)
{
    for (int s = 0; s < LAND_SIDE_COUNT; s++) {
        if (side == -1 || side == s) {
            for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
                const LandUnit& unit = g_landUnits[s][i];
                if (unit.figures != 0 && unit.panic < LAND_ROUTED && unit.gridX == gridX && unit.gridY == gridY) {
                    if (side != -1) {
                        return i;
                    }
                    return s * 256 + i;
                }
            }
        }
    }
    return -1;
}

void PlaceLandTroops(int menPerFigure)
{
    int lastCursorX = -1;
    int lastCursorY = -1;
    int highlighted = -1;
    int startX[3];
    int startY[3];
    int key;

chooseStarts:
    // Three start locations near the left edge, apart from each other; the longer the search takes, the closer
    // together they may be.
    int starts = 0;
    int attempts = 0;
    do {
        int x;
        int y;
        do {
            x = rand() % 4 + 2;
            y = rand() % 12 + 2;
        } while (g_landTerrain[x][y] == LT_Blocked);
        attempts++;
        bool usable = g_landTerrain[x][y - 1] != LT_Blocked;
        for (int i = 0; i < starts; i++) {
            if (GetRoughDistanceFromComponents(x - startX[i], y - startY[i]) < 4 - attempts / 100) {
                usable = false;
            }
        }
        if (usable) {
            startX[starts] = x;
            startY[starts] = y;
            starts++;
        }
    } while (starts < 3);

    int crew = g_player.crew;
    int start = 0;
    g_landCameraX = 0;
    g_landCameraDistance = 16000;
    do {
        // The units go in rows around the start location, alternately above and below it, each in the first free
        // cell from there towards the left edge, until fewer than four figures' worth of men are left.
        memset(g_landUnits, 0, sizeof(g_landUnits));
        int remaining = crew;
        int baseX = startX[start];
        int baseY = startY[start];
        int n = 0;
        do {
            int x = baseX - (((n % 7 + 1) & 2) ? 1 : 0);
            int y = baseY + (n + 2) / 4 / ((n & 1) ? -1 : 1);
            for (; x > 0; x--) {
#ifdef PIRATES_BUGFIX
                // The original reads the terrain before it checks that the row is on the grid.
                if (x >= 0 && x < LAND_GRID_SIZE && y >= 0 && y < LAND_GRID_SIZE && g_landTerrain[x][y] != LT_Blocked
                    && FindLandUnitAt(x, y, 0) == -1) {
                    break;
                }
#else
                if (g_landTerrain[x][y] != LT_Blocked && FindLandUnitAt(x, y, 0) == -1 && x >= 0
                    && x < LAND_GRID_SIZE && y >= 0 && y < LAND_GRID_SIZE) {
                    break;
                }
#endif
            }
            if (x > 0) {
                int figures = crew / 100 + 5;
                if (figures < 6) {
                    figures = 6;
                } else if (figures > LAND_FIGURES_PER_UNIT) {
                    figures = LAND_FIGURES_PER_UNIT;
                }
                if (figures > remaining / menPerFigure) {
                    figures = remaining / menPerFigure;
                }
                AddLandUnit(0, (n & 2) == 0, figures, x, y, 2);
                if (n == 0) {
                    g_cameraTargetY = g_landUnits[0][0].destY;
                    g_cameraTargetX = g_landUnits[0][0].destX + 2000;
                    g_gameFlags |= GF_Unknown6;
                }
                remaining -= figures * menPerFigure;
            }
            if (++n > 1000) {
                goto chooseStarts;
            }
        } while (remaining / menPerFigure >= 4);
        if (g_landCameraX == 0) {
            g_landCameraX = g_cameraTargetX;
            g_landCameraY = g_cameraTargetY;
        }
        g_landUnits[0][0].type = LUT_Captain;
        g_landPlacingTroops = 1;

        do {
            DrawDialogFrame(g_windowWidth2 / 2, g_windowHeight2 / 4 - 16, g_windowWidth2 / 4, g_windowHeight2 / 24);
            kRegionN = 0;
            if (highlighted != -1) {
                kHudQuad(NULL, 0, 0, 0, 0, g_windowWidth2 / 4 + 8, (highlighted + 1) * 22 + g_windowHeight2 / 24,
                         g_windowWidth2 / 2 - 32, 24, s_placementHighlightColour, 0xa0);
            }
            g_struct1.SetText("Troop Placement");
            DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2, g_windowHeight2 / 24 + 16, 100, 0xffffffff,
                        HUD_ALIGN_CENTRED, -1, 0);
            g_struct1.SetText("Change start location");
            kHudModel(&g_menuBulletModel, g_windowWidth2 / 4 + 24, g_windowHeight2 / 24 + 56, 12.0f, 0.0f);
            DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 4 + 36, g_windowHeight2 / 24 + 46, 80, 0xffffffff,
                        HUD_ALIGN_LEFT, -1, 0);
            int left = g_windowWidth2 / 4 + 8;
            int top = g_windowHeight2 / 24 + 44;
            AddClickRegion(1, left, top, g_windowWidth2 / 2 - 32 + left, top + 24);
            g_struct1.SetText("Start the battle!");
            DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 4 + 36, g_windowHeight2 / 24 + 68, 80, 0xffffffff,
                        HUD_ALIGN_LEFT, -1, 0);
            kHudModel(&g_menuBulletModel, g_windowWidth2 / 4 + 24, g_windowHeight2 / 24 + 78, 12.0f, 0.0f);
            left = g_windowWidth2 / 4 + 8;
            top = g_windowHeight2 / 24 + 66;
            AddClickRegion(2, left, top, g_windowWidth2 / 2 - 32 + left, top + 24);
            if (lastCursorX != kCursorX || lastCursorY != kCursorY) {
                lastCursorX = kCursorX;
                lastCursorY = kCursorY;
                int hit = HitTestClickRegions(kCursorX, kCursorY);
                if (hit != highlighted) {
                    if (hit != -1) {
                        FUN_004889c0(&g_menuHighlightSound, s_placementHighlightSound, -1, -1, -1, -1.0f, -1);
                    }
                    highlighted = hit;
                }
            }
            FUN_00435260();
            key = GetInput("menu");
            if (key != 0) {
                if (key == '\r') {
                    key = INPUT_KEY_REGION + highlighted;
                }
                break;
            }
        } while (!g_bQuitting);

        switch (key) {
        case INPUT_KEY_VIRTUAL + VK_DOWN:
            if (highlighted == -1 || highlighted == 2) {
                highlighted = 1;
            } else {
                highlighted = 2;
            }
            FUN_004889c0(&g_menuHighlightSound, s_placementHighlightSound, -1, -1, -1, -1.0f, -1);
            break;
        case INPUT_KEY_VIRTUAL + VK_UP:
            if (highlighted == -1 || highlighted == 1) {
                highlighted = 2;
            } else {
                highlighted = 1;
            }
            FUN_004889c0(&g_menuHighlightSound, s_placementHighlightSound, -1, -1, -1, -1.0f, -1);
            break;
        case '\t':
        case INPUT_KEY_REGION + 1:
            start = (start + 1) % 3;
            break;
        case 0x1b:
        case INPUT_KEY_REGION:
        case INPUT_KEY_REGION + 2:
            FUN_004889c0(&g_menuSelectSound, s_placementSelectSound, -1, -1, -1, -1.0f, -1);
            goto done;
        }
    } while (!g_bQuitting);
done:
    g_landPlacingTroops = 0;
    g_gameFlags &= ~GF_Unknown6;
}

int GetNearestLandUnitDistance(int side, int x, int y)
{
    float nearest = FLT_MAX;
    for (int s = 0; s < LAND_SIDE_COUNT; s++) {
        if (side == -1 || side == s) {
            for (int i = 0; i < LAND_UNITS_PER_SIDE; i++) {
                const LandUnit& unit = g_landUnits[s][i];
                if (unit.figures != 0) {
                    float dx = (float)(x - unit.figureX[0]);
                    float dy = (float)(y - unit.figureY[0]);
                    float distance = dy * dy + dx * dx;
                    if (distance < nearest) {
                        nearest = distance;
                    }
                }
            }
        }
    }
    double whole;
    double fraction = modf(sqrt((double)nearest), &whole);
    if (fraction < 0.0) {
        return (int)(whole - (fraction < -0.5 ? 1 : 0));
    }
    return (int)(whole + (fraction > 0.5 ? 1 : 0));
}
