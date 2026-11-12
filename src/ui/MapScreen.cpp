#include "ui/MapScreen.h"

#include <stdlib.h>
#include <string.h>

#include <NiPalette.h>
#include <NiPixelData.h>
#include <NiSourceTexture.h>

#include "core/AssetIndex.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "game/CityEconomy.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "platform/MovieAndGamepad.h"
#include "quest/VillainQuests.h"
#include "render/EffectManager.h"
#include "render/HudDraw.h"
#include "render/Sky.h"
#include "town/TownGossip.h"
#include "town/TownScene.h"
#include "ui/FFont.h"
#include "ui/FxWidgets.h"
#include "ui/StatusScreen.h"

// The map image: the world (MAP_WIDTH x MAP_HEIGHT lo) is drawn s_mapImageWidth x s_mapImageHeight pixels at
// (s_mapImageLeft, s_mapImageTop), north up.
static const int s_mapImageWidth = 800;
static const int s_mapImageHeight = 640;
static const int s_mapImageLeft = 100;
static const int s_mapImageTop = 5;
static const int s_medPerLo = 1000;
static const int s_hiPerMed = 1000;
static const int s_hiPerLo = 1000000;
// The screen units a map view spans at zoom 1, and the HUD band at the bottom it leaves out.
static const int s_mapViewWidth = 1024;
static const int s_mapViewHeight = 646;
static const int s_mapViewBottomBand = 40;

// The CaribbeanMap<zoom>.bmp files: 8 bits a pixel, bottom row first; a 1024 x s_mapViewHeight window of one is
// copied into the map texture.
static const int s_mapTextureSize = 1024;
static const int s_mapBitmapColours = 256;

static const int s_routeDashIntervalMs = 200;
static const int s_routeMaxDashes = 100000;
static const int s_routeDashSize = 150;
// A dash is drawn only this far (rough distance, screen units) from the previous one.
static const int s_routeDashSpacing = 12;
static const int s_routeIconSize = 50;
static const float s_routeFlagRotation = 8.3819032e-08f;
static const int s_routeTitleTop = 4;
static const int s_routeTitleHeight = 42;
static const int s_cityRouteTitleHeight = 44;
static const int s_routeTitleTextTop = 16;
static const unsigned int s_routeTitleShade = 0x80000000;
static const unsigned int s_routeLabelColour = 0xff000000;
// The zoom is about 200 / the length of the route (lo), 2 to 6; a route of length 0 counts as 100.
static const int s_routeZoomScale = 200;
static const int s_routeMinZoom = 2;
static const int s_routeMaxZoom = 6;
static const int s_routeLengthIfZero = 100;
// A route between cities is shown at zoom 6 up to this length (lo), at 4 up to the next, else at 2.
static const int s_cityRouteNear = 10;
static const int s_cityRouteMiddle = 50;
static const int s_routeSoundId = 0x2e;

static const int s_pricesTitleSize = 100;
static const int s_pricesSize = 75;
static const int s_pricesRowHeight = 20;
static const float s_pricesIconSize = 30.0f;

// The route views' state, kept between ShowMap's frames.
static char s_mapRouteTitle[128];
static int s_mapRouteKind;
static int s_mapRouteDashCount;
static int s_mapRouteShip;
static int s_mapRouteFromCity = -1;  // -1 when no route is shown
static int s_mapRouteToCity = -1;
static int s_mapRouteDashTime = -1;
static stringp s_mapRouteShipName;
static PathFinder* s_mapRoutes[MAP_ROUTE_COUNT];
static SceneModel* s_mapRouteDash;

// The map image, and the three bitmaps by zoom / 2 - 1.
struct MapBitmap {
    NiPalettePtr palette;
    int dataOffset;  // of the pixels in the file
    int width;
    int height;
};
static NiTexturePtr s_mapTexture;
static MapBitmap s_mapBitmaps[3];
static int s_mapImageZoom = -1;
static int s_mapImageLeftShown = -1;
static int s_mapImageTopShown = -1;

static MapLabelSet s_mapLabels[MAP_LABEL_SETS];

void FillInMinDistanceToCoastMap(int xPosLo, int yPosLo, int distance)
{
    signed char& cell = g_distFromLandMap[xPosLo * MAP_HEIGHT + yPosLo];
    if (cell > distance) {
        cell = (signed char)distance;
        if (distance != MAX_COAST_DISTANCE) {
            for (int direction = 0; direction < 8; ++direction) {
                int x = g_dirToXOffset[direction] + xPosLo;
                int y = g_dirToYOffset[direction] + yPosLo;
                if (x >= 0 && y >= 0 && x < MAP_WIDTH && y < MAP_HEIGHT && g_landCountMap[x * MAP_HEIGHT + y] < 1) {
                    FillInMinDistanceToCoastMap(x, y, distance + 1);
                }
            }
        }
    }
}

void InitializeMinDistFromCoastMap()
{
    memset(g_distFromLandMap, MAX_COAST_DISTANCE, sizeof(g_distFromLandMap));
    // The border cells are left out, so their neighbours need no bounds test here.
    for (int xPosLo = 1; xPosLo < MAP_WIDTH - 1; ++xPosLo) {
        for (int yPosLo = 1; yPosLo < MAP_HEIGHT - 1; ++yPosLo) {
            if (g_landCountMap[xPosLo * MAP_HEIGHT + yPosLo] >= 1) {
                g_distFromLandMap[xPosLo * MAP_HEIGHT + yPosLo] = 0;
                for (int direction = 0; direction < 8; ++direction) {
                    int x = g_dirToXOffset[direction] + xPosLo;
                    int y = g_dirToYOffset[direction] + yPosLo;
                    if (g_landCountMap[x * MAP_HEIGHT + y] < 1) {
                        FillInMinDistanceToCoastMap(x, y, 1);
                    }
                }
            }
        }
    }
}

bool IsMapPointUnderPauseMenu(int x, int y)
{
    if (x > 410) {
        return true;
    }
    if (GetRoughDistanceFromComponents(x - 358, y - 577) < 125) {
        return true;
    }
    if (GetRoughDistanceFromComponents(x - 396, y - 460) < 50) {
        return true;
    }
    if (GetRoughDistanceFromComponents(x - 428, y - 419) < 30) {
        return true;
    }
    return GetRoughDistanceFromComponents(x - 350, y - 473) < 30;
}

void GetCityDescription(int cityIndex)
{
    if ((g_cityStats[cityIndex].flags & (CF_DetailsKnown | CF_Unknown8)) == 0 && (g_gameFlags & GF_Unknown5) == 0) {
        g_struct1.SetText("@CITYNAME is @ANATIONALITY city. ", g_cityNames[cityIndex],
                          g_cityStats[cityIndex].nation);
        if ((g_cityStats[cityIndex].flags & CF_UnkGratefulCapturedHideFlavor) == 0) {
            g_struct1.AppendText("@UNIQUES", cityIndex);
            strcat(g_strBuffer, " ");
        }
    } else {
        eCityRank rank = GetCityRank(cityIndex);
        g_struct1.SetText("@CITYNAME is a @ECONOMY @NATIONALITY @CITYTYPE.", g_cityNames[cityIndex],
                          g_cityStats[cityIndex].wealthLevel / 50, g_cityStats[cityIndex].nation, rank);
        g_struct1.AppendText(" The town has a population of @NUM @URBAN.",
                             (unsigned char)g_cityStats[cityIndex].populationLevel * 200,
                             g_cityStats[cityIndex].wealthLevel / 101 + g_cities[cityIndex].sophistication / 67 * 2);
        if (g_cityStats[cityIndex].garrisonLevel != 0) {
            g_struct1.AppendText(" The town garrison consists of @NUM soldiers. ",
                                 g_cityStats[cityIndex].garrisonLevel * 20);
        } else {
            g_struct1.AppendText(" There are no soldiers guarding the town. ");
        }
        if ((g_cityStats[cityIndex].flags & CF_UnkGratefulCapturedHideFlavor) == 0) {
            g_struct1.AppendText("@UNIQUES", cityIndex);
        }
        int upgrade = (g_cities[cityIndex].daughterBeauty + cityIndex) % 8;
        String text;
        text = g_strBuffer;
        string_trimEnd(&text);
        strcpy(g_strBuffer, text.m_chars);
        g_struct1.AppendText(" The shipwright can supply @UPGRADE. ", upgrade);
    }
    if (g_cityStats[cityIndex].flags & CF_UnkDaughterAvailable) {
        g_struct1.AppendText("The governor's daughter is @BEAUTY. ", g_cities[cityIndex].daughterBeauty & 3);
    }
    strcat(g_strBuffer, "\n");
}

bool MapPositionToScreen(int xPosMed, int yPosMed, int zoom, int originX, int originY, int* x, int* y)
{
    int mapX = ScaleToRange(xPosMed, 0, MAP_WIDTH * s_medPerLo, s_mapImageWidth, s_mapImageLeft);
    int mapY = ScaleToRange(MAP_HEIGHT * s_medPerLo - yPosMed, 0, MAP_HEIGHT * s_medPerLo, s_mapImageHeight,
                            s_mapImageTop);
    *x = (mapX - originX) * g_windowWidth2 * zoom / s_mapViewWidth;
    *y = (mapY - originY) * (g_windowHeight2 - s_mapViewBottomBand) * zoom / s_mapViewHeight;
    return -(g_windowWidth2 / 2) <= *x && *x <= g_windowWidth2 * 3 / 2 && -(g_windowHeight2 / 2) <= *y
        && *y <= g_windowHeight2 * 3 / 2;
}

int DrawShipRouteOverlay(const MapView* view)
{
    int shipIndex = s_mapRouteShip;
    if ((unsigned int)(g_currentScaledInputLogTimeMs - s_mapRouteDashTime) > (unsigned int)s_routeDashIntervalMs) {
        ++s_mapRouteDashCount;
        s_mapRouteDashTime = g_currentScaledInputLogTimeMs;
    }
    if (s_mapRouteDashCount < 0) {
        s_mapRouteDashCount = 0;
    } else if (s_mapRouteDashCount > s_routeMaxDashes) {
        s_mapRouteDashCount = s_routeMaxDashes;
    }
    DrawMapRoutes(s_mapRouteDashCount, view);
#ifdef PIRATES_BUGFIX
    // The ship is read before the shipIndex != -1 test below: no ship, nothing to draw.
    if (shipIndex == -1) {
        return 0;
    }
#endif
    int x;
    int y;
    const ship& s = g_ships[shipIndex];
    if (MapPositionToScreen(s.xPosHi / s_hiPerMed, s.yPosHi / s_hiPerMed, view->zoom, view->originX, view->originY,
                            &x, &y)) {
        if (s_mapRouteKind == SRK_EvilSpaniard) {
            DrawHudModelAt(&g_mapRouteVillainIcon, x, y, s_routeIconSize);
        } else if (shipIndex != -1) {
            kHudModel(&g_nationFlagIcons[s.nation], x, y, (float)s_routeIconSize, s_routeFlagRotation);
        }
        if (s_mapRouteTitle[0] != '\0') {
            int size = g_windowWidth * 100 / 1024;
            g_unkDisplayedMessage = 100;
            g_pCurrentFont = WorldLabelManager;
            int width = (int)(g_windowWidth3 * MeasureText(WorldLabelManager, s_mapRouteTitle, false) / g_windowWidth
                              * size * 0.01f);
            int left = g_windowWidth2 / 2 - width / 2 - 16;
            if (width + 32 > s_routeTitleHeight) {
                DrawDialogFrame(width + 32, s_routeTitleHeight, left, s_routeTitleTop);
            } else {
                kHudQuad(NULL, 0, 0, 0, 0, left, s_routeTitleTop, width + 32, s_routeTitleHeight, s_routeTitleShade,
                         0);
            }
            DrawHudText(NULL, s_mapRouteTitle, g_windowWidth2 / 2, s_routeTitleTextTop, g_unkDisplayedMessage,
                        0xffffffff, HUD_ALIGN_CENTRED, -1, 0);
        }
        switch (s_mapRouteKind) {
        case SRK_None:
            g_strBuffer[0] = '\0';
            break;
        case SRK_EvilSpaniard:
            g_struct1.SetText("Evil Spaniard");
            break;
        case SRK_Smuggler:
            g_struct1.SetText("Smuggler");
            break;
        case SRK_ShipName:
            g_struct1.SetText("@SHIPNAME", s_mapRouteShipName);
            break;
        }
        DrawHudText(NULL, g_strBuffer, x, y + 4, g_unkDisplayedMessage, s_routeLabelColour, HUD_ALIGN_CENTRED, -1,
                    0);
    }
    return 0;
}

void ShowShipRouteOnMap(const char* title, int shipIndex, int kind)
{
    char savedText[2048];
    strcpy(s_mapRouteTitle, title);
#ifdef PIRATES_BUGFIX
    // g_strBuffer holds up to 4096 characters.
    strncpy(savedText, g_strBuffer, sizeof(savedText) - 1);
    savedText[sizeof(savedText) - 1] = '\0';
#else
    strcpy(savedText, g_strBuffer);
#endif
    s_mapRouteKind = kind;
    s_mapRouteShipName.text = g_sTmpShipName.text.m_chars;
    s_mapRouteShipName.gender = g_sTmpShipName.gender;
    s_mapRouteShipName.plural = g_sTmpShipName.plural;
    const ship& s = g_ships[shipIndex];
    s_mapRouteFromCity = s.startingCity;
    s_mapRouteToCity = s.destinationCity;
    s_mapRouteShip = shipIndex;
#ifdef PIRATES_BUGFIX
    // A ship without a starting city or a destination has no route between cities: g_cityStats[-1] would be read
    // for its length and for the centre. Measure and centre on the ship's end of it instead.
    int fromX = s.xPosHi / s_hiPerLo;
    int fromY = s.yPosHi / s_hiPerLo;
    int toX = fromX;
    int toY = fromY;
    if (s_mapRouteFromCity != -1) {
        fromX = g_cityStats[s_mapRouteFromCity].xPosLo;
        fromY = g_cityStats[s_mapRouteFromCity].yPosLo;
    }
    if (s_mapRouteToCity != -1) {
        toX = g_cityStats[s_mapRouteToCity].xPosLo;
        toY = g_cityStats[s_mapRouteToCity].yPosLo;
    }
    int length = GetRoughDistanceFromComponents(fromX - toX, fromY - toY);
#else
    int length = GetRoughDistanceBetweenCities(s_mapRouteToCity, s_mapRouteFromCity);
#endif
    if (length == 0) {
        length = s_routeLengthIfZero;
    }
    if (s_mapRouteToCity != -1) {
        const cityLocation& to = g_cityLocations[s_mapRouteToCity];
        FindMapRoute(1, s.xPosHi / s_hiPerLo, s.yPosHi / s_hiPerLo, to.unkXPosMed / s_medPerLo,
                     to.unkYPosMed / s_medPerLo);
    }
    if (s_mapRouteFromCity != -1 && s_mapRouteToCity != s_mapRouteFromCity) {
        const cityLocation& from = g_cityLocations[s_mapRouteFromCity];
        FindMapRoute(0, from.unkXPosMed / s_medPerLo, from.unkYPosMed / s_medPerLo, s.xPosHi / s_hiPerLo,
                     s.yPosHi / s_hiPerLo);
    }
    int zoom = s_routeZoomScale / (length + 1);
    g_strBuffer[0] = '\0';
    if (zoom < s_routeMinZoom) {
        zoom = s_routeMinZoom;
    } else if (zoom > s_routeMaxZoom) {
        zoom = s_routeMaxZoom;
    }
#ifdef PIRATES_BUGFIX
    ShowMap((fromX + toX) / 2, (fromY + toY) / 2, zoom, 0, DrawShipRouteOverlay, false, -1);
#else
    ShowMap((g_cityStats[s_mapRouteFromCity].xPosLo + g_cityStats[s_mapRouteToCity].xPosLo) / 2,
            (g_cityStats[s_mapRouteFromCity].yPosLo + g_cityStats[s_mapRouteToCity].yPosLo) / 2, zoom, 0,
            DrawShipRouteOverlay, false, -1);
#endif
    UnkPlaySound1(0, -1, -1, s_routeSoundId, -1, -1, -1.0f);
    strcpy(g_strBuffer, savedText);
    s_mapRouteToCity = -1;
    s_mapRouteFromCity = -1;
}

int DrawCityRouteOverlay(const MapView* view)
{
    if (s_mapRouteTitle[0] != '\0') {
        int size = g_windowWidth * 100 / 1024;
        g_unkDisplayedMessage = 100;
        g_pCurrentFont = WorldLabelManager;
        int width = (int)(g_windowWidth3 * MeasureText(WorldLabelManager, s_mapRouteTitle, false) / g_windowWidth
                          * size * 0.01f);
        int left = g_windowWidth2 / 2 - width / 2 - 16;
        if (width + 32 > s_cityRouteTitleHeight) {
            DrawDialogFrame(width + 32, s_cityRouteTitleHeight, left, s_routeTitleTop);
        } else {
            kHudQuad(NULL, 0, 0, 0, 0, left, s_routeTitleTop, width + 32, s_cityRouteTitleHeight, s_routeTitleShade,
                     0);
        }
        DrawHudText(NULL, s_mapRouteTitle, g_windowWidth2 / 2, s_routeTitleTextTop, g_unkDisplayedMessage,
                    0xffffffff, HUD_ALIGN_CENTRED, -1, 0);
    }
    if (s_mapRouteFromCity != -1 && s_mapRouteToCity != -1) {
        DrawMapRoutes(s_mapRouteDashCount, view);
        if ((unsigned int)(g_currentScaledInputLogTimeMs - s_mapRouteDashTime) > (unsigned int)s_routeDashIntervalMs) {
            ++s_mapRouteDashCount;
            s_mapRouteDashTime = g_currentScaledInputLogTimeMs;
            if (s_mapRouteDashCount < 0) {
                s_mapRouteDashCount = 0;
            } else if (s_mapRouteDashCount > s_routeMaxDashes) {
                s_mapRouteDashCount = s_routeMaxDashes;
            }
        }
    }
    return 0;
}

void ShowCityRouteOnMap(const char* title, int fromCity, int toCity)
{
    strcpy(s_mapRouteTitle, title);
    s_mapRouteFromCity = fromCity;
    s_mapRouteToCity = toCity;
    s_mapRouteDashCount = 3;
    if (fromCity != toCity) {
        FindMapRoute(0, g_cityLocations[fromCity].unkXPosMed / s_medPerLo,
                     g_cityLocations[fromCity].unkYPosMed / s_medPerLo, g_cityLocations[toCity].unkXPosMed / s_medPerLo,
                     g_cityLocations[toCity].unkYPosMed / s_medPerLo);
    }
    g_strBuffer[0] = '\0';
    int zoom;
    if (GetRoughDistanceBetweenCities(toCity, fromCity) <= s_cityRouteNear) {
        zoom = 6;
    } else {
        zoom = GetRoughDistanceBetweenCities(toCity, fromCity) <= s_cityRouteMiddle ? 4 : 2;
    }
    ShowMap((g_cityStats[toCity].xPosLo + g_cityStats[fromCity].xPosLo) / 2,
            (g_cityStats[toCity].yPosLo + g_cityStats[fromCity].yPosLo) / 2, zoom, 0, DrawCityRouteOverlay, false,
            -1);
    s_mapRouteToCity = -1;
    s_mapRouteFromCity = -1;
    UnkPlaySound1(0, -1, -1, s_routeSoundId, -1, -1, -1.0f);
}

int MapRouteEstimate(int x0, int y0, int x1, int y1)
{
    return GetRoundedDistance(x0 - x1, y0 - y1);
}

int MapRouteStepCost(PathNode* from, PathNode* to, int unk, void* userData, PathFinder* finder)
{
    int cell = to->x * MAP_HEIGHT + to->y;
    return (abs(to->y - from->y) + abs(to->x - from->x) + 2 + (short)g_heightMap[cell] * 100) * 3
        - g_distFromLandMap[cell];
}

int MapRouteCanStep(PathNode* from, PathNode* to, int unk, void* userData, PathFinder* finder)
{
    return 1;
}

void FindMapRoute(int slot, int xFrom, int yFrom, int xTo, int yTo)
{
    WaitCursor wait;
    if (s_mapRoutes[slot] == NULL) {
        s_mapRoutes[slot] = new PathFinder;
        s_mapRoutes[slot]->Init(MAP_WIDTH, MAP_HEIGHT, false, false, NULL, MapRouteEstimate, MapRouteStepCost,
                                MapRouteCanStep, NULL, NULL, NULL);
        // From the end back: the found node's parents then run from (xFrom, yFrom) to (xTo, yTo).
        s_mapRoutes[slot]->FindPath(xTo, yTo, xFrom, yFrom, false, 0, false);
        s_mapRouteDash = new SceneModel("treasuremap_icon_dash01.nif", 0, g_pInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0,
                                        0, 0, 0);
    }
}

int DrawMapRoutes(int dashCount, const MapView* view)
{
    PathNode* node = NULL;
    int drawn = 0;
    if (dashCount > 0) {
        int route = -1;
        int lastX = -1;
        int lastY = -1;
        do {
            if (node == NULL) {
                if (++route >= MAP_ROUTE_COUNT) {
                    return 1;
                }
                node = s_mapRoutes[route] != NULL ? s_mapRoutes[route]->m_found : NULL;
            } else {
                node = node->parent;
            }
            int x;
            int y;
            if (node != NULL && MapPositionToScreen(node->x * s_medPerLo, node->y * s_medPerLo, view->zoom,
                                                    view->originX, view->originY, &x, &y)) {
                if (lastX != -1 && GetRoughDistanceFromComponents(lastX - x, lastY - y) <= s_routeDashSpacing) {
                    continue;
                }
                if (abs(x - lastX) == 0) {
                    ++x;
                }
                if (abs(y - lastY) == 0) {
                    --y;
                }
                if (lastX != -1) {
                    int heading = GetHeadingFromVector(x - lastX, y - lastY);
                    kHudModel(s_mapRouteDash, lastX, lastY, (float)s_routeDashSize,
                              HeadingToDegrees(0x40000000 - heading));
                }
                ++drawn;
                lastX = x;
                lastY = y;
            }
        } while (drawn < dashCount);
    }
    return 0;
}

void DrawCityPrices(int cityIndex)
{
    if ((g_cityStats[cityIndex].flags & (CF_DetailsKnown | CF_Unknown8)) != 0 || (g_gameFlags & GF_Unknown5) != 0) {
#ifdef PIRATES_BUGFIX
        // g_strBuffer holds up to 4096 characters.
        char savedText[sizeof(g_strBuffer)];
#else
        char savedText[1024];
#endif
        strcpy(savedText, g_strBuffer);
        g_struct1.SetText("Prices...");
        String title;
        title = g_strBuffer;
        string_trimEndSet(&title, ".\x85");
        g_unkDisplayedMessage = s_pricesTitleSize;
        DrawHudText(NULL, title.m_chars, g_windowWidth2 * 7 / 10 - 32, g_windowHeight2 / 24 + 4,
                    g_unkDisplayedMessage, 0xffffffff, HUD_ALIGN_LEFT, -1, 0);
        for (int good = GT_Food; good < GT_Cannons; ++good) {
            g_struct1.SetText("@ITEM: @NUM", good, g_cities[cityIndex].goodPrices[good]);
            g_unkDisplayedMessage = s_pricesSize;
            DrawHudText(NULL, g_strBuffer, g_windowWidth2 * 4 / 5 - 66,
                        g_windowHeight2 / 24 + 24 + good * s_pricesRowHeight, g_unkDisplayedMessage, 0xffffffff,
                        HUD_ALIGN_LEFT, -1, 0);
            kHudModel(&g_goodIcons[good], g_windowWidth2 * 7 / 10 - 22,
                      g_windowHeight2 / 24 + 32 + good * s_pricesRowHeight, s_pricesIconSize, 0.0f);
        }
        strcpy(g_strBuffer, savedText);
    }
}

void DrawMapImage(int zoom, int originX, int originY, int x, int y, int width, int height, unsigned int colour)
{
    int left = zoom * originX;
    int top = zoom * originY;
    if (zoom != s_mapImageZoom || left != s_mapImageLeftShown || top != s_mapImageTopShown) {
        int level = zoom / 2 - 1;
        s_mapImageZoom = zoom;
        s_mapImageLeftShown = left;
        s_mapImageTopShown = top;
        NiPixelFormat format = NiPixelFormat::PAL8;
        if (s_mapTexture == NULL) {
            LoadMapBitmapHeader(2);
            LoadMapBitmapHeader(4);
            LoadMapBitmapHeader(6);
            NiPixelData* pixels = new NiPixelData(s_mapTextureSize, s_mapTextureSize, format);
            pixels->SetPalette(s_mapBitmaps[level].palette);
            s_mapTexture = NiSourceTexture::Create(pixels);
        }
        NiSourceTexture* texture = NiDynamicCast(NiSourceTexture, s_mapTexture);
        NiPixelData* pixels = texture->GetSourcePixelData();
        pixels->SetPalette(s_mapBitmaps[level].palette);
        texture->SetStatic(false);
        int stride = s_mapBitmaps[level].width;
        unsigned char* row = pixels->GetPixels();
        AssetStream file;
        switch (zoom) {
        case 2:
            file.Open("CaribbeanMap2.bmp", FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
            break;
        case 4:
            file.Open("CaribbeanMap4.bmp", FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
            break;
        case 6:
            file.Open("CaribbeanMap6.bmp", FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
            break;
        }
        // The rows are stored bottom up: each row read is followed by a step back over it and the row before.
        file.Seek((s_mapBitmaps[level].height - top) * stride + s_mapBitmaps[level].dataOffset + left, FILE_BEGIN);
        for (int i = 0; i < s_mapViewHeight; ++i) {
            file.Read(row, s_mapTextureSize);
            file.Seek(-s_mapTextureSize - stride, FILE_CURRENT);
            row += s_mapTextureSize;
        }
        file.Close();
        pixels->MarkAsChanged();
    }
    kHudQuad(s_mapTexture, 0, 0, s_mapTextureSize, s_mapViewHeight, x, y, width, height, colour, 0);
}

void LoadMapBitmapHeader(int zoom)
{
    int level = zoom / 2 - 1;
    AssetStream file;
    switch (level) {
    case 0:
        file.Open("CaribbeanMap2.bmp", FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
        break;
    case 1:
        file.Open("CaribbeanMap4.bmp", FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
        break;
    case 2:
        file.Open("CaribbeanMap6.bmp", FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
        break;
    }
    BITMAPFILEHEADER fileHeader;
    BITMAPINFOHEADER info;
    RGBQUAD colours[s_mapBitmapColours];
    file.Read(&fileHeader, sizeof(fileHeader));
    file.Read(&info, sizeof(info));
    file.Read(colours, sizeof(colours));
    file.Close();
    s_mapBitmaps[level].dataOffset = fileHeader.bfOffBits;
    s_mapBitmaps[level].width = info.biWidth;
    s_mapBitmaps[level].height = info.biHeight;
    s_mapBitmaps[level].palette = new NiPalette(false, s_mapBitmapColours);
    for (int i = 0; i < s_mapBitmapColours; ++i) {
        s_mapBitmaps[level].palette->GetEntries()[i].m_ucRed = colours[i].rgbRed;
        s_mapBitmaps[level].palette->GetEntries()[i].m_ucGreen = colours[i].rgbGreen;
        s_mapBitmaps[level].palette->GetEntries()[i].m_ucBlue = colours[i].rgbBlue;
    }
}

void ResetMapLabels()
{
    for (int i = 0; i < MAP_LABEL_SETS; ++i) {
        MapLabelSet& set = s_mapLabels[i];
        for (int zoom = 0; zoom < MAP_LABEL_ZOOMS; ++zoom) {
            for (int city = 0; city < MAP_LABEL_CITIES; ++city) {
                set.xOffset[zoom][city] = 0;
                set.yOffset[zoom][city] = -10;
                set.angle[zoom][city] = 0;
                set.size[zoom][city] = 40 + zoom * 10;
            }
        }
        set.unk10 = 0;
        set.red = 180;
        set.green = 110;
        set.blue = 10;
        set.font = 2;
    }
}

void LoadMapLabels()
{
    AssetStream file;
    if (file.Open("assets\\data\\maplabel.dta", FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE) != 0) {
        ResetMapLabels();
    } else {
        file.Read(s_mapLabels, sizeof(s_mapLabels));
        file.Close();
    }
}

void FreeMapImages()
{
    s_mapTexture = NULL;
    for (int level = 0; level < 3; ++level) {
        s_mapBitmaps[level].palette = NULL;
    }
    if (s_mapRouteDash != NULL) {
        delete s_mapRouteDash;
        s_mapRouteDash = NULL;
    }
}
