#include "game/CityEconomy.h"

#include <new>
#include <stdlib.h>

#include <NiMain.h>
#include <NiTStringMap.h>

#include "audio/AudioEmitters.h"
#include "core/TextFormat.h"
#include "game/GameGlobals.h"
#include "core/AssetIndex.h"
#include "terrain/LandscapeTypes.h"
#include "terrain/LandscapeConfig.h"
#include "render/Wake.h"
#include "pedia/Pedia.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "input/Input.h"
#include "menu/IntroScene.h"
#include "menu/PauseMenu.h"
#include "pedia/PediaIndex.h"
#include "platform/MovieAndGamepad.h"
#include "platform/WinMain.h"
#include "render/EffectManager.h"
#include "render/EngineTail.h"
#include "render/HudDraw.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"
#include "render/ShipModelParts.h"
#include "render/ShipShaders.h"
#include "render/Sky.h"
#include "render/Water.h"
#include "render/WaterSparkle.h"
#include "sailing/SeaLife.h"
#include "terrain/LandscapeStreaming.h"
#include "terrain/TerrainShader.h"
#include "ui/Fonts.h"

// The g_duelLocation values whose scenes get the scene lights (and "standing_water" on slow machines).
enum {
    DUEL_LOCATION_UNK_WATER0 = 0,
    DUEL_LOCATION_UNK_WATER1 = 1,
    DUEL_LOCATION_UNK_WATER2 = 2,
    DUEL_LOCATION_UNK_WATER6 = 6,
};

// Pirate havens grow their pool of recruits towards this, exclusive.
static const int PIRATE_HAVEN_RECRUIT_LIMIT = 26;

// The price curve's angle: a 240th of a full turn per population level, a quarter turn at most.
static const int PRICE_CURVE_HEADING_STEP = 0x1111111;
static const int PRICE_CURVE_MAX_LEVEL = 60;

// Every update pulls the major cities' wealth towards this average.
static const int TARGET_AVERAGE_WEALTH = 100;
static const int MAX_WEALTH_LEVEL = 199;

static const float QUARTER_PI = 0.7853982f;

static bool IsLitDuelLocation() {
    return g_duelLocation == DUEL_LOCATION_UNK_WATER0 || g_duelLocation == DUEL_LOCATION_UNK_WATER1
        || g_duelLocation == DUEL_LOCATION_UNK_WATER2 || g_duelLocation == DUEL_LOCATION_UNK_WATER6;
}

void UnkAddNodesToEffects(int firstEffect, int endEffect, const int* nodePair, int node, const int* extraNodes) {
    for (int effect = firstEffect; effect < endEffect; ++effect) {
        FUN_004bc0d0((char)effect, nodePair[0]);
        FUN_004bc0d0((char)effect, nodePair[1]);
        FUN_004bc0d0((char)effect, node);
        if (extraNodes != 0) {
            if (extraNodes[0] != 0) {
                FUN_004bc0d0((char)effect, extraNodes[0]);
            }
            if (extraNodes[1] != 0) {
                FUN_004bc0d0((char)effect, extraNodes[1]);
            }
            if (extraNodes[2] != 0) {
                FUN_004bc0d0((char)effect, extraNodes[2]);
            }
        }
    }
}

void UnkHideWorldScene() {
    LandscapeManager* controller = g_pUnkCameraController;
    NiPoint3 farAway(-200000.0f, -200000.0f, 0.0f);
    FUN_00517050(controller->m_pStreamController);
    FUN_004ee310(0);
    controller->m_pStreamController->Update(&farAway);
    controller->m_bActive = false;
    FUN_004af990(3);
}

void UnkShowWorldScene() {
    LandscapeManager* controller = g_pUnkCameraController;
    controller->m_framesSinceStreaming = 10;
    controller->m_pStreamController->Update(NULL);
    FUN_00517010(controller->m_pStreamController);
    controller->m_bActive = true;
    FUN_004a68d0(g_duelLocation);
}

void UnkAttachSceneLights(int sceneId) {
    if (IsLitDuelLocation()) {
        if (g_bIsSlowMachine) {
            FUN_00501cc0(FUN_004baaa0(sceneId), "standing_water", 14);
            FUN_00501e50(FUN_004baaa0(sceneId));
            NiAVObject* object = reinterpret_cast<NiAVObject*>(FUN_004baaa0(sceneId));
            if (object != 0 && NiIsKindOf(NiNode, object)) {
                NiNode* node = NiDynamicCast(NiNode, object);
                for (int i = node->GetArrayCount() - 1; i >= 0; --i) {
                    NiAVObject* child = node->GetAt(i);
                    if (child != 0) {
                        FUN_00501f40(child, 3);
                    }
                }
            }
            NiTexturingProperty* texturing =
                static_cast<NiTexturingProperty*>(object->GetProperty(NiProperty::TEXTURING));
            if (texturing != 0) {
                FUN_00502220(texturing, 0);
            }
            reinterpret_cast<NiAVObject*>(FUN_004baaa0(sceneId))->Update(0.0f, true);
            FUN_00534350(reinterpret_cast<NiAVObject*>(FUN_004baaa0(sceneId)));
        }
        g_pUnkSceneLight0->SetSwitch(true);
        g_pUnkSceneLight1->SetSwitch(true);
        g_pUnkSceneLight0->AttachAffectedNode(g_pUnkLitNode);
        g_pUnkSceneLight1->AttachAffectedNode(g_pUnkLitNode);
        {
            NiNodePtr water = g_pWater->m_spLitNode;
            g_pUnkSceneLight0->AttachAffectedNode(water);
        }
        {
            NiNodePtr water = g_pWater->m_spLitNode;
            g_pUnkSceneLight1->AttachAffectedNode(water);
        }
    }
    FUN_004baaa0(sceneId);
    FUN_004beee0(g_pUnkSceneNode3, sceneId);
    FUN_004beee0(g_pUnkSceneNode2, sceneId);
    FUN_004beee0(g_pUnkWorldRoot, sceneId);
    g_bUnkSceneLightsAttached = 1;
}

void UnkDetachSceneLights(int sceneId) {
    FUN_004bef50(g_pUnkWorldRoot, sceneId);
    FUN_004bef50(g_pUnkSceneNode2, sceneId);
    FUN_004bef50(g_pUnkSceneNode3, sceneId);
    if (IsLitDuelLocation()) {
        g_pUnkSceneLight0->DetachAffectedNode(g_pUnkLitNode);
        g_pUnkSceneLight1->DetachAffectedNode(g_pUnkLitNode);
        {
            NiNodePtr water = g_pWater->m_spLitNode;
            g_pUnkSceneLight0->DetachAffectedNode(water);
        }
        {
            NiNodePtr water = g_pWater->m_spLitNode;
            g_pUnkSceneLight1->DetachAffectedNode(water);
        }
    }
}

void DrawHudTextCentred(const char* text, int x, int y, int colour, void* font) {
    DrawHudText(font, text, x, y, g_unkDisplayedMessage, colour, HUD_ALIGN_CENTRED, -1, 0);
}

UnkSceneTriple SwapUnkSceneTriple(const UnkSceneTriple& value) {
    UnkSceneTriple previous = g_unkSceneTriple;
    g_unkSceneTriple = value;
    return previous;
}

// Prices of the seven goods (gold is always 1) from the town's size and wealth against the averages of the major
// cities; some ports have specialties.
void SetGoodPrices(int cityIndex) {
    city& c = g_cities[cityIndex];
    const cityStats& stats = g_cityStats[cityIndex];
    int population = (unsigned char)stats.populationLevel;
    c.goodPrices[GT_Gold] = 1;
    int level = population;
    if (level < 0) {
        level = 0;
    } else if (level > PRICE_CURVE_MAX_LEVEL) {
        level = PRICE_CURVE_MAX_LEVEL;
    }
    int curve = SafeGetAxisAlignedDistance(level * PRICE_CURVE_HEADING_STEP, 200);
    int wealth = stats.wealthLevel;
    c.goodPrices[GT_Food] = (short)(curve / 20 + 3);
    c.goodPrices[GT_Luxuries] = (short)(337500 / (wealth + 50) / (250 - curve));
    c.goodPrices[GT_Goods] = (short)(2000 / (wealth + curve + 100));
    c.goodPrices[GT_Spice] = (short)(wealth / (curve / 20 + 10) + 4);
    int curveTenth = curve / 10;
    if (curveTenth < 0) {
        curveTenth = 0;
    } else if (curveTenth > 15) {
        curveTenth = 15;
    }
    wealth = stats.wealthLevel;
    c.goodPrices[GT_Sugar] = (short)(wealth / (25 - curveTenth) + 2);

    int populationRatio = population * 100 / g_avgMajorCityPopulationLevel;
    if (populationRatio < 10) {
        populationRatio = 10;
    } else if (populationRatio > 200) {
        populationRatio = 200;
    }
    int wealthRatio = wealth * 100 / g_avgMajorCityWealthLevel;
    if (wealthRatio < 10) {
        wealthRatio = 10;
    } else if (wealthRatio > 200) {
        wealthRatio = 200;
    }
    int staples = (wealthRatio * 3 + 300) * 2;
    int fineGoods = (wealthRatio + 50) * 16;
    short food = (short)(staples / 200);
    c.goodPrices[GT_Food] = food;
    short luxuries = (short)(fineGoods / (populationRatio + 80) + 2);
    c.goodPrices[GT_Luxuries] = luxuries;
    short goods = (short)(staples / (populationRatio + 80));
    c.goodPrices[GT_Goods] = goods;
    short spice = (short)(fineGoods / (290 - populationRatio) + 2);
    c.goodPrices[GT_Spice] = spice;
    short sugar = (short)(staples / (290 - populationRatio));
    c.goodPrices[GT_Sugar] = sugar;
    int garrison = stats.garrisonLevel + 10;
    if (garrison < 0) {
        garrison = 0;
    }
    c.goodPrices[GT_Cannons] = (short)(50 / (garrison + 1));

    switch (cityIndex) {
    case C_Antigua:
        c.goodPrices[GT_Goods] = goods - goods / 3;
        break;
    case C_Barbados:
    case C_StKitts:
        c.goodPrices[GT_Spice] = spice + spice / 2;
        break;
    case C_Campeche:
        c.goodPrices[GT_Sugar] = sugar + sugar / 2;
        break;
    case C_Cumana:
    case C_Guadeloupe:
    case C_PetitGoave:
    case C_PortDePaix:
        c.goodPrices[GT_Goods] = goods + goods / 2;
        break;
    case C_Curacao:
        c.goodPrices[GT_Spice] = spice + spice / 3;
        c.goodPrices[GT_Sugar] = sugar + sugar / 3;
        break;
    case C_Eleuthera:
    case C_SantoDomingo:
        c.goodPrices[GT_Luxuries] = luxuries + luxuries / 2;
        break;
    case C_Gibraltar:
        c.goodPrices[GT_Luxuries] = luxuries + (10 - luxuries) / 2;
        break;
    case C_Montserrat:
    case C_SantaMarta:
    case C_VillaHermosa:
        c.goodPrices[GT_Food] = food - food / 2;
        break;
    case C_SanJuan:
    case C_Santiago:
        c.goodPrices[GT_Spice] = spice + spice / 3;
        c.goodPrices[GT_Sugar] = sugar + sugar / 3;
        // fall through
    case C_Maracaibo:
    case C_PuertoPrincipe:
    case C_StEustatius:
    case C_VeraCruz:
        c.goodPrices[GT_Luxuries] = luxuries + luxuries / 3;
        c.goodPrices[GT_Goods] = goods + goods / 3;
        break;
    }
}

eCityRank GetCityRank(int cityIndex) {
    const cityStats& stats = g_cityStats[cityIndex];
    if (cityIndex > MAJOR_CITY_COUNT) {
        return (eCityRank)(stats.type + CL_TradingPost);
    }
    int population = (unsigned char)stats.populationLevel;
    int wealth = stats.wealthLevel;
    int fortified = stats.garrisonLevel * 300 / g_avgMajorCityGarrisonLevel / (wealth + population);
    if (fortified < 0) {
        fortified = 0;
    } else if (fortified > 1) {
        fortified = 1;
    }
    return (eCityRank)g_cityRanks[population >= g_avgMajorCityPopulationLevel][wealth >= g_avgMajorCityWealthLevel]
                                 [fortified];
}

// 1 to 100, from the town's wealth and size.
int GetCityProsperity(int cityIndex) {
    const cityStats& stats = g_cityStats[cityIndex];
    int sizeWeight = (stats.flags & CF_UnkGratefulCapturedHideFlavor) ? 0 : 25;
    int prosperity = sizeWeight * (unsigned char)stats.populationLevel / g_avgMajorCityPopulationLevel
        + stats.wealthLevel / 4;
    if (prosperity < 1) {
        return 1;
    }
    return prosperity > 100 ? 100 : prosperity;
}

// mode 1 (a new game) sets shop gold and recruits outright; 0 and -1 (a month passing) let them drift a third of the
// way, and 0 lets the stock drift too.
void UpdateAllCityAveragesAndGoodStatsAndReduceAnger(int mode) {
    int populationSum = 0;
    int cityCount = 0;
    g_avgMajorCitySophistication = 0;
    g_avgMajorCityGarrisonLevel = 0;
    int wealthSum = 0;
    for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
        const cityStats& stats = g_cityStats[i];
        city& c = g_cities[i];
        if (!(stats.flags & CF_Invisible)) {
            populationSum += (unsigned char)stats.populationLevel;
            wealthSum += stats.wealthLevel;
            g_avgMajorCitySophistication += c.sophistication;
            g_avgMajorCityGarrisonLevel += stats.garrisonLevel;
            for (int good = 0; good < 7; ++good) {
                c.shopGoods[good] = 0;
            }
            ++cityCount;
        }
    }
    int totalStock[7];
    for (int good = 0; good < 7; ++good) {
        totalStock[good] = 0;
    }
    g_avgMajorCityPopulationLevel = populationSum / cityCount;
    g_avgMajorCityWealthLevel = wealthSum / cityCount;
    g_avgMajorCitySophistication /= cityCount;
    g_avgMajorCityGarrisonLevel /= cityCount;

    for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
        cityStats& stats = g_cityStats[i];
        city& c = g_cities[i];
        if (stats.flags & CF_Invisible) {
            continue;
        }
        int population = (unsigned char)stats.populationLevel;
        int wealth = stats.wealthLevel;
        int men = (population + 10) * 150 / (wealth + 100);
        int gold = (GetCityProsperity(i) + 4) * 50;
        unsigned char rank = (unsigned char)g_player.promotions[stats.nation];
        if (rank >= R_Captain) {
            men += 15;
        }
        if (rank >= R_Baron) {
            men += 25;
        }
        if (rank >= R_Colonel) {
            gold += gold / 2;
        }
        if (rank >= R_Marquis) {
            gold += gold / 2;
        }
        if (mode == 1) {
            c.baseRecruitableMen = (short)men;
            c.baseShopGold = gold;
        } else if (mode != -1) {
            c.baseRecruitableMen = (short)((men - c.baseRecruitableMen) / 3 + c.baseRecruitableMen);
            c.baseShopGold = (gold - c.baseShopGold) / 3 + c.baseShopGold;
        }
        for (int good = GT_Food; good <= GT_Sugar; ++good) {
            int stock = (wealth + (population + 5) * 5) * 4 / (c.goodPrices[good] + 2);
            if (good == GT_Luxuries || good == GT_Spice) {
                stock /= 2;
            }
            if (mode == 0) {
                stock = (stock - c.shopGoods[good]) / 3 + c.shopGoods[good];
            }
            c.shopGoods[good] = stock;
            if (stock > 99) {
                c.shopGoods[good] = 99;
            }
        }
        for (int good = 0; good < 7; ++good) {
            totalStock[good] += c.shopGoods[good];
        }
        int garrisonGap = GetCityProsperity(i) - stats.garrisonLevel * 4;
        char step;
        if (garrisonGap > 0) {
            step = 1;
        } else {
            step = garrisonGap >= 0 ? 0 : -1;
        }
        stats.garrisonLevel += step;
        if (stats.garrisonLevel < 0) {
            stats.garrisonLevel = 0;
        }
    }

    for (int i = MAJOR_CITY_COUNT; i < CITY_COUNT; ++i) {
        if (g_cityStats[i].type == CT_PirateHaven) {
            short& men = g_cities[i].baseRecruitableMen;
            men += (short)rand1(PIRATE_HAVEN_RECRUIT_LIMIT - men);
        }
    }

    int totalWealth = 0;
    for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
        totalWealth += g_cityStats[i].wealthLevel;
    }
    for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
        cityStats& stats = g_cityStats[i];
        if (stats.flags & CF_Invisible) {
            continue;
        }
        int wealth = (TARGET_AVERAGE_WEALTH * MAJOR_CITY_COUNT - totalWealth) / MAJOR_CITY_COUNT + stats.wealthLevel;
        if (wealth < 0) {
            wealth = 0;
        } else if (wealth > MAX_WEALTH_LEVEL) {
            wealth = MAX_WEALTH_LEVEL;
        }
        stats.wealthLevel = wealth;
        SetGoodPrices(i);
        city& c = g_cities[i];
        c.angerAtPlayer -= (short)rand1(c.angerAtPlayer / 3);
        switch (i) {
        case C_Antigua:
        case C_Coro:
            c.shopGoods[GT_Goods] += c.shopGoods[GT_Goods] / 2;
            break;
        case C_Cartagen:
        case C_GranGranada:
        case C_NombreDeDios:
        case C_PuertoBello:
        case C_Santiago:
        case C_VeraCruz:
            if (c.playerFavor > 0) {
                c.playerFavor = 0;
            }
            break;
        case C_Cumana:
            if (c.playerFavor < 1) {
                c.playerFavor = 1;
            }
            break;
        case C_Gibraltar:
        case C_Nevis:
        case C_SantaMarta:
        case C_VillaHermosa:
            c.shopGoods[GT_Food] += c.shopGoods[GT_Food] / 3;
            break;
        case C_GrandBahama:
            if (c.shopGoods[GT_Food] < 20) {
                c.shopGoods[GT_Food] = 20;
            }
            // fall through
        case C_FloridaKeys:
            c.shopGoods[GT_Gold] -= c.shopGoods[GT_Gold] / 3;
            break;
        case C_Havana:
        case C_Panama:
        case C_SanJuan:
            if (c.playerFavor > -1) {
                c.playerFavor = -1;
            }
            c.shopGoods[GT_Gold] += c.shopGoods[GT_Gold] / 3;
            break;
        case C_RioDeLaHacha:
            c.shopGoods[GT_Spice] += c.shopGoods[GT_Spice] / 2;
            // fall through
        case C_Caracas:
        case C_Martinique:
        case C_StMartin:
            c.shopGoods[GT_Sugar] += c.shopGoods[GT_Sugar] / 2;
            break;
        }
    }
}

bool CreateWorldScene() {
    WaitCursor waitCursor;

    g_pUnkCameraController = new LandscapeManager(32000.0f, 25.0f, 1000.0f, 1000.0f, 10.0f, 1.0f, 1.0f);
    g_pUnkWorldRoot->AttachChild(g_pUnkCameraController->m_spRoot, true);
    g_pUnkCameraController->m_bUnk79 = true;
    g_pWater = new Water;
    g_pWater->Init(g_pCamera, g_pUnkLitNode, g_spSceneRoot);
    g_pWater->SetDetail(g_waterDetail);
    g_pUnkCameraController->m_worldDetail = g_worldDetail;
    g_pUnkCameraController->m_bHighDetail = g_worldDetail > 2;
    FUN_004e4660(String("WaterSparkle.ini"));
    FUN_004d0340("Landscape.ini");

    SetCameraNearFar(g_pCamera, 1000.0f, 30000.0f);
    g_pCamera->SetTranslate(NiPoint3(10000.0f, 10000.0f, 3000.0f));
    NiMatrix3 turn;
    turn.MakeYRotation(QUARTER_PI);
    g_pCamera->SetRotate(g_pCamera->GetRotate() * turn);
    turn.MakeZRotation(QUARTER_PI);
    g_pCamera->SetRotate(g_pCamera->GetRotate() * turn);
    FUN_004ff810(g_pCamera, NiPoint3(1550.0f, 1550.0f, 0.0f));
    FUN_004ff6b0(g_pCamera, 0.0f);

    g_pUnkSkyDome = new UnkSkyDome(g_pCamera, "assets\\terrain\\skydome006.nif", 0.65f, 0, 0);
    g_spUnkTimeOfDay = FUN_00500600("TimeOfDay.nif");
    NiColor skyColour(93.0f / 255, 163.0f / 255, 225.0f / 255);
    NiColor horizonColour(49.0f / 255, 60.0f / 255, 181.0f / 255);
    FUN_004ae0d0(&horizonColour, &skyColour);
    FUN_004add70(1200);
    FUN_004ad790(40);
    g_pUnkSkyObject = new UnkSkyObject(g_pCamera);
    g_pScreenShot = new PiratesScreenShot;

    if (g_playerName.text.Length() == 0) {
        g_playerName.text = g_struct1.SetText("Incognito");
    }
    String playerName(g_playerName.text);
    FUN_00470a80(&playerName);
    g_playerName.text = playerName.m_chars;

    if (CustomSailName.Length() != 0) {
        if (AssetExists(CustomSailName.m_chars)) {
            PlayerSailLrgTex = LoadTexture(CustomSailName.m_chars, 0);
        } else {
            CustomSailName.Clear();
            WriteConfigFile("Config.ini");
        }
    }
    if (CustomFlagName.Length() != 0) {
        if (AssetExists(CustomFlagName.m_chars)) {
            PlayerFlagTex = LoadTexture(CustomFlagName.m_chars, 0);
        } else {
            CustomFlagName.Clear();
            WriteConfigFile("Config.ini");
        }
    }

    g_pedia.Init();
    FUN_0042dd40();
    FUN_004c31e0();
    g_pPauseMenu = new PauseMenu;
    return true;
}

void DestroyWorldScene() {
    g_spUnkTimeOfDay = 0;
    FUN_004afaa0();
    FUN_00496370();
    FUN_004e4d30();
    FUN_004ab230(&g_pUnkInputDevice);
    if (g_pPauseMenu != 0) {
        delete g_pPauseMenu;
        g_pPauseMenu = 0;
    }
    if (g_pUnkCameraController != 0) {
        delete g_pUnkCameraController;
        g_pUnkCameraController = 0;
    }
    if (g_pWater != 0) {
        delete g_pWater;
        g_pWater = 0;
    }
    if (g_pUnkSkyDome != 0) {
        delete g_pUnkSkyDome;
        g_pUnkSkyDome = 0;
    }
    if (g_pUnkSkyObject != 0) {
        delete g_pUnkSkyObject;
        g_pUnkSkyObject = 0;
    }
    if (g_pScreenShot != 0) {
        delete g_pScreenShot;
        g_pScreenShot = 0;
    }
    delete g_inputMap1;
    delete g_inputMap2;
    FUN_004af8c0();
}
