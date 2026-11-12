#include "game/CityEconomy.h"

#include <new>
#include <stdlib.h>

#include <NiMain.h>

#include "audio/AudioEmitters.h"
#include "core/TextFormat.h"
#include "game/GameGlobals.h"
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

// Not in GameTypes.h yet (lead). UnkCameraController and OverworldCamera are also declared, with fewer fields, in
// GameState.cpp and CityQueries.cpp; the three have to become one before game/ builds as a unity file.
struct UnkCameraController {
    NiNode* pRoot;
    unsigned char unk4[8];
    int worldDetail;
    unsigned char unk10[0x4c];
    int unkMode;
    unsigned char unk60[0x18];
    bool bUnkActive;
    bool bUnk79;
    unsigned char unk7A[7];
    bool bHighDetail;
    unsigned char unk82[6];
    int landscape;
    unsigned char unk8C[0x40];
};
struct OverworldCamera {
    unsigned char unk0[8];
    void* pNode;
    unsigned char unkC[16];
    NiNode* pLitNode;
    unsigned char unk20[12];
    float height;
    unsigned char unk30[0xd8];
};
struct UnkSkyDome {
    unsigned char unk0[0x28];
};
struct UnkSkyObject {
    unsigned char unk0[0x5c];
};
struct UnkShaderNameHolder {
    void* vtbl;
    char* name;
    int unk8;
    int unkC;
};
// The input maps are deleted through their virtual destructor; stringint_map in GameTypes.h has no class yet.
class StringIntMapObject {
public:
    virtual ~StringIntMapObject();
};

// Not in GameGlobals.h yet (lead):
extern int g_avgMajorCitySophistication;               // 461b68
extern int g_avgMajorCityGarrisonLevel;                // 461b6c
extern int g_avgMajorCityWealthLevel;                  // 461b70
extern char g_cityRanks[2][2][2];                      // 323b00
extern UnkCameraController* g_pUnkCameraController;    // 32cd78
extern OverworldCamera* g_pOverworldCamera;            // 32cd74
extern NiCamera* g_pCamera;                            // 4e9fd8
extern NiNodePtr g_spUnkTimeOfDay;                     // 4e9fe4
extern NiNode* g_pUnkWaterArg;                         // 4e9fe8
extern NiNode* g_pUnkWorldRoot;                        // 4e9fec
extern NiNode* g_pUnkLitNode;                          // 4e9ff4
extern NiNode* g_pUnkSceneNode2;                       // 4e9ffc
extern NiNode* g_pUnkSceneNode3;                       // 4ea000
extern NiDynamicEffect* g_pUnkSceneLight0;             // 4c97c0
extern NiDynamicEffect* g_pUnkSceneLight1;             // 4c97c4
extern char g_bUnkSceneLightsAttached;                 // 4c9df4
extern UnkShaderNameHolder* g_pUnkShaderNameHolder;    // 4c9de4
extern UnkSkyObject* g_pUnkSkyObject;                  // 4c9de8
extern UnkSkyDome* g_pUnkSkyDome;                      // 4c9dec
extern void* g_pPauseMenu;                             // 4cabe8
extern void* g_pUnkInputDevice;                        // 3268dc
extern char g_unkPediaIndex[];                         // 4e8fe8
extern UnkSceneTriple g_unkSceneTriple;                // 326ae8
extern char* CustomSailName;                           // 326a88
extern char* CustomFlagName;                           // 326a8c
extern NiTexturePtr PlayerFlagTex;                     // 4e8fb4
extern NiTexturePtr PlayerSailLrgTex;                  // 4e8fb8

// Wrong in audio/AudioEmitters.h (lead): takes the scene location.
char FUN_004a68d0(int location);
// Wrong in render/HudDraw.h (lead): takes nothing.
int FUN_004afaa0();
// Wrong in render/Renderer.h (lead): camera and target / field of view, file names, texture objects.
int FUN_004ff810(NiCamera* camera, const NiPoint3& target);
int FUN_004ff6b0(NiCamera* camera, float a2);
NiNode* FUN_00500600(const char* path);
NiTexture* LoadTexture(char* path, int unkFlags);
unsigned int FUN_00501f40(NiAVObject* object, unsigned int a2);
char FUN_00502220(NiTexturingProperty* property, int a2);
// Wrong in render/EngineTail.h (lead): the object is the this pointer.
int FUN_00534350(NiAVObject* object);
// Wrong in render/ShipModelParts.h (lead): a node and the scene.
int FUN_004beee0(NiNode* node, int sceneId);
int FUN_004bef50(NiNode* node, int sceneId);
// Wrong in render/SceneLighting.h (lead): two colours.
unsigned int FUN_004ae0d0(const NiColor* a1, const NiColor* a2);
// Wrong in render/Sky.h (lead): constructors and destructors take the object.
UnkSkyDome* FUN_004d94f0(void* memory, NiCamera* camera, char* path, float a4, char a5, unsigned int a6);
int FUN_004d9630(UnkSkyDome* skyDome);
UnkSkyObject* FUN_004d9bf0(void* memory, NiCameraPtr camera);
int FUN_004d9c80(UnkSkyObject* object);
// Wrong in render/Water.h (lead): the object, and smart pointers by value.
OverworldCamera* FUN_004e24b0(void* memory);
int FUN_004e2730(OverworldCamera* object);
void FUN_004e2970(OverworldCamera* object, NiCameraPtr camera, NiNodePtr litNode, NiNodePtr a4);
unsigned int FUN_004e43c0(OverworldCamera* object, int waterDetail);
// Wrong in render/WaterSparkle.h (lead): floats, the object, a string.
UnkCameraController* FUN_004e65a0(void* memory, float a2, float a3, float a4, float a5, float a6, float a7,
                                  float a8);
int FUN_004e6770(UnkCameraController* controller);
unsigned int FUN_004e4660(char* iniFile);
// Wrong in ui/Fonts.h (lead): takes the file name.
int FUN_004d0340(const char* iniFile);
// Wrong in menu/IntroScene.h (lead): the player's name, by pointer.
unsigned int FUN_00470a80(char** name);
// Wrong in menu/PauseMenu.h (lead): constructor and destructor take the object.
void* FUN_004b1740(void* memory);
int FUN_004b2040(void* pauseMenu);
// Wrong in pedia/PediaIndex.h (lead): takes an object.
void** FUN_004c3690(void* a1);
// Wrong in platform/MovieAndGamepad.h (lead): takes the address of a global.
int FUN_004ab230(void** a1);
// Wrong in terrain/LandscapeStreaming.h (lead): a position, and the landscape.
bool FUN_00515cb0(const float* position, int landscape);
char FUN_00517010(int landscape);
char FUN_00517050(int landscape);

// The g_duelLocation values whose scenes get the scene lights (and "standing_water" on slow machines).
enum {
    DUEL_LOCATION_UNK_WATER0 = 0,
    DUEL_LOCATION_UNK_WATER1 = 1,
    DUEL_LOCATION_UNK_WATER2 = 2,
    DUEL_LOCATION_UNK_WATER6 = 6,
};

static const int HUD_TEXT_CENTRED = 4;

// Pirate havens grow their pool of recruits towards this, exclusive.
static const int PIRATE_HAVEN_RECRUIT_LIMIT = 26;

// The price curve's angle: a 240th of a full turn per population level, a quarter turn at most.
static const int PRICE_CURVE_HEADING_STEP = 0x1111111;
static const int PRICE_CURVE_MAX_LEVEL = 60;

// Every update pulls the major cities' wealth towards this average.
static const int TARGET_AVERAGE_WEALTH = 100;
static const int MAX_WEALTH_LEVEL = 199;

static const size_t PAUSE_MENU_SIZE = 0x104;

static const float QUARTER_PI = 0.7853982f;

static int CityRandomBelow(int n) {
    return n > 0 ? rand() % n : 0;
}

// The game's strings: a pointer to the characters with the string header (capacity, length) in front.
static int SceneStringLength(const char* s) {
    return (reinterpret_cast<const string*>(s) - 1)->length;
}

static void ReleaseSceneString(char* s) {
    string* header = reinterpret_cast<string*>(s) - 1;
    if (header != 0 && header != &g_emptysStr) {
        delete[] header;
    }
}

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
    UnkCameraController* controller = g_pUnkCameraController;
    float farAway[3] = {-200000.0f, -200000.0f, 0.0f};
    FUN_00517050(controller->landscape);
    FUN_004ee310(0);
    FUN_00515cb0(farAway, controller->landscape);
    controller->bUnkActive = false;
    FUN_004af990(3);
}

void UnkShowWorldScene() {
    UnkCameraController* controller = g_pUnkCameraController;
    controller->unkMode = 10;
    FUN_00515cb0(0, controller->landscape);
    FUN_00517010(controller->landscape);
    controller->bUnkActive = true;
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
            NiNodePtr water = g_pOverworldCamera->pLitNode;
            g_pUnkSceneLight0->AttachAffectedNode(water);
        }
        {
            NiNodePtr water = g_pOverworldCamera->pLitNode;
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
            NiNodePtr water = g_pOverworldCamera->pLitNode;
            g_pUnkSceneLight0->DetachAffectedNode(water);
        }
        {
            NiNodePtr water = g_pOverworldCamera->pLitNode;
            g_pUnkSceneLight1->DetachAffectedNode(water);
        }
    }
}

void DrawHudTextCentred(const char* text, int x, int y, int colour, void* font) {
    DrawHudText((int)font, (int)text, x, y, g_unkDisplayedMessage, colour, HUD_TEXT_CENTRED, -1, 0);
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
            men += (short)CityRandomBelow(PIRATE_HAVEN_RECRUIT_LIMIT - men);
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
        c.angerAtPlayer -= (short)CityRandomBelow(c.angerAtPlayer / 3);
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

    void* memory = operator new(sizeof(UnkCameraController));
    g_pUnkCameraController =
        memory != 0 ? FUN_004e65a0(memory, 32000.0f, 25.0f, 1000.0f, 1000.0f, 10.0f, 1.0f, 1.0f) : 0;
    g_pUnkWorldRoot->AttachChild(g_pUnkCameraController->pRoot, true);
    g_pUnkCameraController->bUnk79 = true;
    memory = operator new(sizeof(OverworldCamera));
    g_pOverworldCamera = memory != 0 ? FUN_004e24b0(memory) : 0;
    FUN_004e2970(g_pOverworldCamera, g_pCamera, g_pUnkLitNode, g_pUnkWaterArg);
    FUN_004e43c0(g_pOverworldCamera, g_waterDetail);
    g_pUnkCameraController->worldDetail = g_worldDetail;
    g_pUnkCameraController->bHighDetail = g_worldDetail > 2;
    char* sparkleIni;
    string_initC(reinterpret_cast<void**>(&sparkleIni), "WaterSparkle.ini");
    FUN_004e4660(sparkleIni);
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

    memory = operator new(sizeof(UnkSkyDome));
    g_pUnkSkyDome = memory != 0 ? FUN_004d94f0(memory, g_pCamera, "assets\\terrain\\skydome006.nif", 0.65f, 0, 0) : 0;
    g_spUnkTimeOfDay = FUN_00500600("TimeOfDay.nif");
    NiColor skyColour(93.0f / 255, 163.0f / 255, 225.0f / 255);
    NiColor horizonColour(49.0f / 255, 60.0f / 255, 181.0f / 255);
    FUN_004ae0d0(&horizonColour, &skyColour);
    FUN_004add70(1200);
    FUN_004ad790(40);
    memory = operator new(sizeof(UnkSkyObject));
    g_pUnkSkyObject = memory != 0 ? FUN_004d9bf0(memory, g_pCamera) : 0;
    memory = operator new(sizeof(UnkShaderNameHolder));
    g_pUnkShaderNameHolder = memory != 0 ? reinterpret_cast<UnkShaderNameHolder*>(FUN_004d5860(memory)) : 0;

    if (SceneStringLength(g_sPlayerName) == 0) {
        char* incognito = reinterpret_cast<char*>(struct1_setF(&g_struct1, "Incognito"));
        string_set(reinterpret_cast<void**>(&g_sPlayerName), incognito);
    }
    char* playerName;
    string_setS2(reinterpret_cast<void**>(&playerName), reinterpret_cast<void**>(&g_sPlayerName));
    FUN_00470a80(&playerName);
    string_set(reinterpret_cast<void**>(&g_sPlayerName), playerName);

    if (SceneStringLength(CustomSailName) != 0) {
        if (AssetExists(CustomSailName)) {
            PlayerSailLrgTex = LoadTexture(CustomSailName, 0);
        } else {
            string_clear(reinterpret_cast<void**>(&CustomSailName));
            WriteConfigFile("Config.ini");
        }
    }
    if (SceneStringLength(CustomFlagName) != 0) {
        if (AssetExists(CustomFlagName)) {
            PlayerFlagTex = LoadTexture(CustomFlagName, 0);
        } else {
            string_clear(reinterpret_cast<void**>(&CustomFlagName));
            WriteConfigFile("Config.ini");
        }
    }

    FUN_004c3690(g_unkPediaIndex);
    FUN_0042dd40();
    FUN_004c31e0();
    memory = operator new(PAUSE_MENU_SIZE);
    g_pPauseMenu = memory != 0 ? FUN_004b1740(memory) : 0;

    ReleaseSceneString(playerName);
    return true;
}

void DestroyWorldScene() {
    g_spUnkTimeOfDay = 0;
    FUN_004afaa0();
    FUN_00496370();
    FUN_004e4d30();
    FUN_004ab230(&g_pUnkInputDevice);
    if (g_pPauseMenu != 0) {
        void* pauseMenu = g_pPauseMenu;
        FUN_004b2040(pauseMenu);
        operator delete(pauseMenu);
        g_pPauseMenu = 0;
    }
    if (g_pUnkCameraController != 0) {
        UnkCameraController* controller = g_pUnkCameraController;
        FUN_004e6770(controller);
        operator delete(controller);
        g_pUnkCameraController = 0;
    }
    if (g_pOverworldCamera != 0) {
        OverworldCamera* water = g_pOverworldCamera;
        FUN_004e2730(water);
        operator delete(water);
        g_pOverworldCamera = 0;
    }
    if (g_pUnkSkyDome != 0) {
        UnkSkyDome* skyDome = g_pUnkSkyDome;
        FUN_004d9630(skyDome);
        operator delete(skyDome);
        g_pUnkSkyDome = 0;
    }
    if (g_pUnkSkyObject != 0) {
        UnkSkyObject* skyObject = g_pUnkSkyObject;
        FUN_004d9c80(skyObject);
        operator delete(skyObject);
        g_pUnkSkyObject = 0;
    }
    if (g_pUnkShaderNameHolder != 0) {
        UnkShaderNameHolder* holder = g_pUnkShaderNameHolder;
        ReleaseSceneString(holder->name);
        holder->name = &g_emptyStr;
        operator delete(holder);
        g_pUnkShaderNameHolder = 0;
    }
    delete reinterpret_cast<StringIntMapObject*>(g_inputMap1);
    delete reinterpret_cast<StringIntMapObject*>(g_inputMap2);
    FUN_004af8c0();
}
