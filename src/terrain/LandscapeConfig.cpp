#include "terrain/LandscapeConfig.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <NiPoint2.h>

#include "core/IniFile.h"
#include "core/Remarks.h"
#include "game/GameGlobals.h"
#include "render/Renderer.h"
#include "terrain/FLandscape.h"
#include "terrain/FLandscapeCells.h"
#include "terrain/LandscapeShader.h"
#include "terrain/LandscapeStreaming.h"
#include "terrain/TerrainShader.h"
#include "ui/Fonts.h"

static const int s_landscapeTerrainMax = 100;
static const unsigned int s_landscapeStreamingInterval = 10;  // calls of UpdateStreaming
static const int s_landscapeStreamingTries = 30;
static const DWORD s_landscapeStreamingRetryMs = 1000;
static const DWORD s_landscapeContextPollMs = 10;
// Half of the heightmap's 0..255: where the sea is unless Landscape.ini says otherwise.
#define LANDSCAPE_MID_HEIGHT 127.5f
// A heightmap sample at least this high is land.
#define LANDSCAPE_LAND_LEVEL 127.0f
static const int s_landscapeMapHeight = 293;  // g_heightMap is s_landscapeMapHeight cells per column
static const int s_landscapeMapWidth = 462;
static const int s_landscapeMapCellSize = 1000;  // world units per map cell
static const unsigned int s_landscapeCanopyDefaultPool = 20;  // instances made at once when CanopyPoolSize is 0
static const int s_featureRadiusDefault = 500;
static const int s_featureRadius13 = 1000;
static const int s_featureRadiusSmall = 250;

// A terrain's texture offsets kept where they are on the ground while its texture scale changes.
static __forceinline void SetTerrainTextureScale(Terrain* terrain, float scale)
{
    terrain->m_textureOffsetX = fmod(terrain->m_textureOffsetX / terrain->m_textureScaleX * scale, 1.0f);
    terrain->m_textureScaleX = scale;
    terrain->m_textureOffsetY = fmod(terrain->m_textureOffsetY / terrain->m_textureScaleY * scale, 1.0f);
    terrain->m_textureScaleY = scale;
}

static __forceinline void RefreshStreamedLandscapes(FLandscapeStreamController* controller)
{
    controller->m_bUnkCD = true;
    for (unsigned int i = 0; i < controller->m_landscapes.GetSize(); i++) {
        FLandscape* landscape = controller->m_landscapes.GetAt(i);
        if (landscape != NULL) {
            controller->RefreshLandscape(landscape);
        }
    }
}

LandscapeManager::LandscapeManager(float unk10, float scalePercent, float unitsX, float unitsY, float unitsZ,
                                   float worldDivisorX, float worldDivisorY)
{
    m_unk10 = unk10;
    m_unk14 = unk10;
    m_unk60 = NiPoint3(-1000000.0f, -1000000.0f, 0.0f);
    m_unk18 = -1000000.0f;
    m_unk1C = -1000000.0f;
    m_unitsX = unitsX;
    m_unitsY = unitsY;
    m_unitsZ = unitsZ;
    m_bLoaded = false;
    m_spRoot = 0;
    m_scale = scalePercent * 0.01f;
    m_terrainCount = 0;
    m_terrains = NULL;
    m_worldDivisorX = worldDivisorX;
    m_worldDivisorY = worldDivisorY;
    m_waterLevel = LANDSCAPE_MID_HEIGHT;
    m_bUnk79 = false;
    m_bActive = true;
    m_unitsX = m_scale * m_unitsX;
    m_framesSinceStreaming = s_landscapeStreamingInterval;
    m_bSurfEnabled = true;
    m_bTerrainsDirty = false;
    m_bUnk7F = true;
    m_unitsY = m_scale * m_unitsY;
    m_unitsZ = m_scale * m_unitsZ;
    m_pStreamController = FLandscapeStreamController::GetStreamController();
    m_lpTextureScaling = 1.0f;
    m_lbTextureScaling = 1.0f;
    m_bHighDetail = true;
    LoadLandscape();
}

LandscapeManager::~LandscapeManager()
{
    LandscapeRenderMode* ownRenderMode = NULL;
    DeleteFeatures();
    DeleteUnkListA();
    FUN_004ee510();
    if (m_bOwnsRenderModes) {
        ownRenderMode = m_terrains[0].m_pRenderMode;
    }
    for (int i = 0; i < m_terrainCount; i++) {
        FUN_00511c80(&m_terrains[i]);
    }
    FUN_004ebf70();
    FUN_004eeff0();

    unsigned char id;
    String* name;
    NiTMapIterator pos = m_lbTextureNames.GetFirstPos();
    while (pos != NULL) {
        m_lbTextureNames.GetNext(pos, id, name);
        delete name;
    }
    m_lbTextureNames.RemoveAll();
    pos = m_lpTextureNames.GetFirstPos();
    while (pos != NULL) {
        m_lpTextureNames.GetNext(pos, id, name);
        delete name;
    }
    m_lbTextureNames.RemoveAll();

    m_spRoot = 0;
    m_bActive = false;
    if (ownRenderMode != NULL) {
        delete ownRenderMode;
    }
    if (m_terrains != NULL) {
        delete[] m_terrains;
        m_terrains = NULL;
    }
    if (m_configs != NULL) {
        delete[] m_configs;
        m_configs = NULL;
    }
    if (m_pCanopy != NULL) {
        delete m_pCanopy;
        m_pCanopy = NULL;
    }
    if (m_pStreamController != NULL) {
        delete m_pStreamController;
        m_pStreamController = NULL;
    }
}

// Makes the terrains on first use; every call starts the stream controller.
void LandscapeManager::LoadLandscape()
{
    m_pStreamController = FLandscapeStreamController::GetStreamController();
    if (!m_bLoaded) {
        m_spRoot = new NiNode;
        IniFile ini;
        if (IniFile_Load(&ini, "assets\\data\\Landscape.ini")) {
            LoadLandscapeGlobals(&ini);
            m_terrainCount = CountTerrainGroups(&ini);
            m_terrains = new Terrain[m_terrainCount];
            m_configs = new TerrainConfig[m_terrainCount];

            unsigned int vertexShaderVersion;
            unsigned int pixelShaderVersion;
            GetSupportedShaderVersions(&vertexShaderVersion, &pixelShaderVersion);
            int renderModeId;
            if (pixelShaderVersion != 0 && vertexShaderVersion != 0 && g_bUseTerrainShader) {
                m_bTerrainShader = true;
                m_spRoot->SetAppCulled(true);
                renderModeId = LRM_Shader;
            } else {
                renderModeId = LRM_FixedFunction;
                m_bTerrainShader = false;
            }
            LandscapeRenderMode* renderMode;
            switch (renderModeId) {
            case LRM_FixedFunction:
                if (m_bFadingEnabled) {
                    renderMode = new UnkFadingFixedFunctionRenderMode;
                    m_bOwnsRenderModes = true;
                } else {
                    renderMode = GetFixedFunctionRenderMode();
                }
                break;
            case LRM_Shader:
                if (m_bFadingEnabled) {
                    renderMode = new UnkFadingShaderRenderMode;
                    FUN_004eee00();
                    m_bOwnsRenderModes = true;
                } else {
                    renderMode = GetShaderRenderMode();
                }
                break;
            }

            LoadTerrainTextures(&ini, FALSE);
            LoadLBTextureNames(&ini);
            LoadLPTextureNames(&ini);
            for (int i = 0; i < m_terrainCount; i++) {
                LoadTerrainConfig(&ini, i);
                TerrainConfig& config = m_configs[i];
                config.scaleX *= m_unitsX;
                config.scaleY *= m_unitsY;
                config.scaleZ = m_unitsZ * config.scaleZ;
                config.xPos *= m_unitsX;
                config.yPos *= m_unitsY;
                config.zPos = m_unitsZ * config.zPos;
                config.zPos = (LANDSCAPE_MID_HEIGHT - m_waterLevel) * m_unitsZ - config.scaleZ * LANDSCAPE_MID_HEIGHT;

                Terrain& terrain = m_terrains[i];
                terrain.m_pRenderMode = renderMode;
                terrain.m_fadeEnd = (unsigned char)config.fadeEnd;
                terrain.m_fadeStart = (unsigned char)config.fadeStart;
                unsigned int cellsX;
                unsigned int cellsY;
                terrain.InitLandscape(config.heightMap, config.terrainMap, config.normalMap, config.blendMap,
                                      config.scaleX, config.scaleY, config.scaleZ, config.cellHeight,
                                      config.cellWidth, &cellsX, &cellsY, renderModeId, 1, false, false);
                LoadTerrainModels(&ini, i);
                terrain.SetTextureOffsetX(config.textureOffX);
                terrain.SetTextureOffsetY(config.textureOffY);
                float textureScale = config.textureScale;
                terrain.m_textureOffsetX =
                    fmod(terrain.m_textureOffsetX / terrain.m_textureScaleX * textureScale, 1.0f);
                terrain.m_textureScaleX = textureScale;
                terrain.m_textureOffsetY =
                    fmod(terrain.m_textureOffsetY / terrain.m_textureScaleY * textureScale, 1.0f);
                terrain.m_textureScaleY = textureScale;
                terrain.m_bUnkA4 = false;
                FUN_004ea9a0(&terrain);
                terrain.m_spNode->SetTranslate(NiPoint3(config.xPos, config.yPos, config.zPos));
                m_spRoot->AttachChild(terrain.m_spNode, true);
                m_pStreamController->AddLandscape(&terrain);
                FUN_004ec000(&terrain);
            }
            for (int i = 0; i < m_terrainCount; i++) {
                if (m_shadowMaps != 0) {
                    const char* shadowMap = m_configs[i].shadowMap;
                    if (strlen(shadowMap) != 0) {
                        m_terrains[i].SetShadowMap(shadowMap, m_shadowResolution);
                    }
                }
            }
        }
        m_bLoaded = true;
        m_spRoot->Update(0.0f, true);
    }
    m_pStreamController->Start(NULL);
}

unsigned char LandscapeManager::ProbeLand(int x, int y, int samples)
{
    float landscapeX = (float)x / m_worldDivisorX;
    unsigned char mask = 0;
    float landscapeY = (float)y / m_worldDivisorY;
    for (int i = 0; i < m_terrainCount; i++) {
        Terrain& terrain = m_terrains[i];
        TerrainConfig& config = m_configs[i];
        float top = config.yPos;
        float left = config.xPos;
        float right = ((float)terrain.m_width - 1.0f) * terrain.m_scaleX + left;
        float bottom = top - ((float)terrain.m_height - 1.0f) * terrain.m_scaleY;
        int bit = 0;
        if (1.0f / m_scale * m_unitsX + landscapeX >= landscapeX) {
            float sampleX = landscapeX;
            do {
                float sampleY = landscapeY;
                if (1.0f / m_scale * m_unitsY + landscapeY >= landscapeY) {
                    do {
                        if (sampleY >= bottom && sampleY <= top && sampleX >= left && sampleX <= right) {
                            while (!terrain.m_bLoaded) {
                                if (!g_pBackgroundLoader->IsContextLoaded(&terrain)) {
                                    g_pBackgroundLoader->StartLoadingContext(&terrain);
                                } else if (g_pBackgroundLoader->IsContextFinished(&terrain)) {
                                    terrain.OnContextLoaded();
                                }
                                Sleep(s_landscapeContextPollMs);
                            }
                            int column;
                            int row;
                            if (terrain.m_bLoaded && terrain.WorldToCell(sampleX, sampleY, &column, &row) &&
                                terrain.m_heights[terrain.m_width * row + column] >= LANDSCAPE_LAND_LEVEL) {
                                mask |= 1 << bit;
                            }
                        }
                        bit++;
                        sampleY += m_unitsY / m_scale / (float)samples;
                    } while (sampleY <= landscapeY + m_unitsY / m_scale);
                }
                sampleX += 1.0f / m_scale * m_unitsX / (float)samples;
            } while (sampleX <= landscapeX + 1.0f / m_scale * m_unitsX);
        }

        float centreX = m_unitsX * 0.5f + landscapeX;
        float centreY = m_unitsY * 0.5f + landscapeY;
        if (centreY >= bottom && centreY <= top && centreX >= left && centreX <= right) {
            while (!terrain.m_bLoaded) {
                if (!g_pBackgroundLoader->IsContextLoaded(&terrain)) {
                    g_pBackgroundLoader->StartLoadingContext(&terrain);
                } else if (g_pBackgroundLoader->IsContextFinished(&terrain)) {
                    terrain.OnContextLoaded();
                }
                Sleep(s_landscapeContextPollMs);
            }
            float height = terrain.GetHeight(NiPoint3(centreX, centreY, 0.0f), NULL) - m_waterLevel * m_unitsZ;
            int cell = x / (int)(1.0f / m_scale * m_unitsX) * s_landscapeMapHeight +
                       y / (int)(1.0f / m_scale * m_unitsY);
            // TODO(handoff): g_heightMap is signed in the original; drop the casts when game/GameGlobals.h has
            // it as short.
            if (height > (short)g_heightMap[cell]) {
                g_heightMap[cell] = (short)height;
            }
        }
    }
    return mask;
}

float LandscapeManager::GetGroundHeight(bool atLeastSeaLevel, float x, float y, bool waitForLoad)
{
    float landscapeX = x / m_worldDivisorX;
    float highest = 0.0f;
    float landscapeY = y / m_worldDivisorY;
    if (!atLeastSeaLevel) {
        highest = -FLT_MAX;
    }
    for (int i = 0; i < m_terrainCount; i++) {
        Terrain& terrain = m_terrains[i];
        TerrainConfig& config = m_configs[i];
        float top = config.yPos;
        float left = config.xPos;
        float bottom = top - ((float)terrain.m_height - 1.0f) * terrain.m_scaleY;
        if (bottom <= landscapeY && landscapeY <= top && landscapeX >= left &&
            ((float)terrain.m_width - 1.0f) * terrain.m_scaleX + left >= landscapeX) {
            while (!terrain.m_bLoaded && waitForLoad) {
                m_pStreamController->SetControlMode(0);
                NiPoint3 position(landscapeX, landscapeY, 0.0f);
                m_pStreamController->Update(&position);
                Sleep(s_landscapeContextPollMs);
            }
            if (terrain.m_bLoaded) {
                NiPoint3 normal;
                float height = terrain.GetHeight(NiPoint3(landscapeX, landscapeY, 0.0f), &normal) -
                               config.scaleZ * m_waterLevel;
                if (height > highest) {
                    highest = height;
                    m_groundNormal = normal;
                }
            }
        }
    }
    return highest;
}

bool LandscapeManager::IsSurfaceTypeAt(float x, float y, const char* types, bool matchUntyped)
{
    float landscapeX = x / m_worldDivisorX;
    float landscapeY = y / m_worldDivisorY;
    for (int i = 0; i < m_terrainCount; i++) {
        Terrain& terrain = m_terrains[i];
        TerrainConfig& config = m_configs[i];
        float top = config.yPos;
        float bottom = top - ((float)terrain.m_height - 1.0f) * terrain.m_scaleY;
        if (bottom <= landscapeY && landscapeY <= top && landscapeX >= config.xPos &&
            ((float)terrain.m_width - 1.0f) * terrain.m_scaleX + config.xPos >= landscapeX) {
            if (!terrain.m_bLoaded) {
                return false;
            }
            return terrain.IsSurfaceType(x, y, types, matchUntyped);
        }
    }
    return false;
}

float LandscapeManager::GetCanopyDensityAt(float x, float y)
{
    float landscapeX = x / m_worldDivisorX;
    float landscapeY = y / m_worldDivisorY;
    for (int i = 0; i < m_terrainCount; i++) {
        Terrain& terrain = m_terrains[i];
        TerrainConfig& config = m_configs[i];
        float top = config.yPos;
        float bottom = top - ((float)terrain.m_height - 1.0f) * terrain.m_scaleY;
        if (bottom <= landscapeY && landscapeY <= top && landscapeX >= config.xPos &&
            ((float)terrain.m_width - 1.0f) * terrain.m_scaleX + config.xPos >= landscapeX) {
            if (!terrain.m_bLoaded) {
                return 0.0f;
            }
            return terrain.GetCanopyDensity(landscapeX, landscapeY);
        }
    }
    return 0.0f;
}

void LandscapeManager::UpdateStreaming(int x, int y)
{
    NiPoint3 position((float)x / m_worldDivisorX, (float)y / m_worldDivisorY, 0.0f);
    if (!m_bActive || (m_framesSinceStreaming < s_landscapeStreamingInterval && !m_bForceStreaming)) {
        m_framesSinceStreaming++;
        return;
    }
    if (m_bForceStreaming) {
        m_pStreamController->m_bUnkCD = true;
        m_bForceStreaming = false;
    }
    m_framesSinceStreaming = 0;
    m_pStreamController->SetControlMode(0);
    if (m_pStreamController->GetControlMode() == 0) {
        for (int tries = 0; tries < s_landscapeStreamingTries; tries++) {
            if (m_pStreamController->Update(&position)) {
                break;
            }
            Sleep(s_landscapeStreamingRetryMs);
        }
    }
    if (m_bTerrainsDirty) {
        for (int i = 0; i < m_terrainCount; i++) {
            FUN_004eb5b0(&m_terrains[i]);
        }
        m_bTerrainsDirty = false;
    }
}

// The number of consecutive [Terrain0], [Terrain1], ... groups.
int LandscapeManager::CountTerrainGroups(IniFile* ini)
{
    char group[16];
    int count;
    for (count = 0; count < s_landscapeTerrainMax; count++) {
        sprintf(group, "Terrain%d", count);
        if (!IniFile_SetGroup(ini, group)) {
            break;
        }
    }
    return count;
}

void LandscapeManager::LoadTerrainConfig(IniFile* ini, int index)
{
    TerrainConfig& config = m_configs[index];
    char group[16];
    sprintf(group, "Terrain%d", index);
    config.shadowMap[0] = '\0';
    if (IniFile_SetGroup(ini, group)) {
        IniFile_GetText(ini, "Heightmap", config.heightMap);
        IniFile_GetText(ini, "Terrainmap", config.terrainMap);
        IniFile_GetText(ini, "Normalmap", config.normalMap);
        IniFile_GetText(ini, "Blendmap", config.blendMap);
        IniFile_GetText(ini, "Shadowmap", config.shadowMap);
        IniFile_GetInt(ini, "CellWidth", &config.cellWidth);
        IniFile_GetInt(ini, "CellHeight", &config.cellHeight);
        IniFile_GetFloat(ini, "XYScale", &config.scaleX);
        IniFile_GetFloat(ini, "ZScale", &config.scaleZ);
        IniFile_GetFloat(ini, "XPos", &config.xPos);
        IniFile_GetFloat(ini, "YPos", &config.yPos);
        IniFile_GetFloat(ini, "ZPos", &config.zPos);
        IniFile_GetInt(ini, "FadeStart", &config.fadeStart);
        IniFile_GetInt(ini, "FadeEnd", &config.fadeEnd);
        IniFile_GetFloat(ini, "TextureOffX", &config.textureOffX);
        IniFile_GetFloat(ini, "TextureOffY", &config.textureOffY);
        IniFile_GetFloat(ini, "TextureScale", &config.textureScale);
        IniFile_GetFloat(ini, "LBTextureScale", &config.lbTextureScale);
        IniFile_GetFloat(ini, "LPTextureScale", &config.lpTextureScale);
        config.lpTextureScale = m_lpTextureScaling * config.lpTextureScale;
        config.lbTextureScale = m_lbTextureScaling * config.lbTextureScale;
        config.textureScale = m_navTextureScaling * config.textureScale;
        config.scaleY = config.scaleX;
        config.iniScaleX = config.scaleX;
        config.iniScaleY = config.scaleX;
        config.iniScaleZ = config.scaleZ;
        config.iniZPos = config.zPos;
    }
}

void LandscapeManager::LoadTerrainModels(IniFile* ini, int index)
{
    char group[16];
    char path[1024];
    sprintf(group, "Terrain%d", index);
    if (IniFile_SetGroup(ini, group)) {
        if (IniFile_GetText(ini, "Surfmodel", path)) {
            m_terrains[index].SetSurfModel(path);
        }
        if (IniFile_GetText(ini, "Surflines", path)) {
            m_terrains[index].LoadSurfLines(path);
        }
        if (IniFile_GetText(ini, "Treemodel", path)) {
            m_terrains[index].SetTreeModel(path);
        }
        if (IniFile_GetText(ini, "Causticmodel", path)) {
            m_terrains[index].SetCausticModel(path);
        }
        if (IniFile_GetText(ini, "Canopymap", path)) {
            m_terrains[index].LoadCanopyMap(path);
        }
    }
}

void LandscapeManager::LoadTerrainTextures(IniFile* ini, BOOL reload)
{
    char group[16];
    char color[256];
    char path[256];
    for (int i = 0; i < LANDSCAPE_TEXTURE_COUNT; i++) {
        sprintf(group, "Texture%d", i);
        if (!IniFile_SetGroup(ini, group)) {
            return;
        }
        IniFile_GetText(ini, "TextureMap", path);
        int id;
        IniFile_GetInt(ini, "TextureID", &id);
        if (reload) {
            g_landscapeTextures[id] = 0;
            LoadLandscapeTexture(path, id);
        } else {
            for (int terrain = 0; terrain < m_terrainCount; terrain++) {
                LoadLandscapeTexture(path, id);
            }
        }
        if (IniFile_GetText(ini, "Color", color) && id == LANDSCAPE_TEXTURE_SAND) {
            ParseColorText(color, &g_sandColor);
            UpdateSandColorConstants();
        }
        if (IniFile_GetText(ini, "Color", color) && id == LANDSCAPE_TEXTURE_WET_SAND) {
            ParseColorText(color, &g_sandWetColor);
            UpdateSandColorConstants();
        }
    }
}

void LandscapeManager::LoadLBTextureNames(IniFile* ini)
{
    String group;
    int id;
    char path[512];
    for (unsigned int i = 0; i < LANDSCAPE_TEXTURE_COUNT; i++) {
        string_format(&group, "%s%d", "LBTexture", i);
        if (!IniFile_SetGroup(ini, group.m_chars)) {
            break;
        }
        IniFile_GetInt(ini, "TextureID", &id);
        IniFile_GetText(ini, "TextureMap", path);
        m_lbTextureNames.SetAt((unsigned char)id, new String(path));
    }
}

void LandscapeManager::LoadLPTextureNames(IniFile* ini)
{
    String group;
    int id;
    char path[512];
    for (unsigned int i = 0; i < LANDSCAPE_TEXTURE_COUNT; i++) {
        string_format(&group, "%s%d", "LPTexture", i);
        if (!IniFile_SetGroup(ini, group.m_chars)) {
            break;
        }
        IniFile_GetInt(ini, "TextureID", &id);
        IniFile_GetText(ini, "TextureMap", path);
        m_lpTextureNames.SetAt((unsigned char)id, new String(path));
    }
}

void LandscapeManager::LoadLandscapeGlobals(IniFile* ini)
{
    NiNodePtr spCanopyModel;
    int value;
    char text[256];
    if (IniFile_SetGroup(ini, "Global")) {
        IniFile_GetFloat(ini, "WaterLevel", &m_waterLevel);
        IniFile_GetInt(ini, "ShadowMaps", &m_shadowMaps);
        IniFile_GetInt(ini, "ShadowResolution", &m_shadowResolution);
        IniFile_GetInt(ini, "StraddleHeight", &m_straddleHeight);
        IniFile_GetInt(ini, "SurfEnabled", &value);
        m_bSurfEnabled = value != 0;
        IniFile_GetInt(ini, "FadingEnabled", &value);
#ifdef PIRATES_BUGFIX
        // NumCausticImages went into FadingEnabled's value: with caustics, fading was always on.
        int causticImages;
        if (IniFile_GetText(ini, "CausticImages", text) && IniFile_GetInt(ini, "NumCausticImages", &causticImages) &&
            causticImages > 0) {
            LoadCausticImages(text, causticImages);
        }
#else
        if (IniFile_GetText(ini, "CausticImages", text) && IniFile_GetInt(ini, "NumCausticImages", &value) &&
            value > 0) {
            LoadCausticImages(text, value);
        }
#endif
        m_bFadingEnabled = value != 0;
        IniFile_GetFloat(ini, "NAVTextureScaling", &m_navTextureScaling);
        IniFile_GetFloat(ini, "LBTextureScaling", &m_lbTextureScaling);
        IniFile_GetFloat(ini, "LPTextureScaling", &m_lpTextureScaling);
    }
    if (IniFile_SetGroup(ini, "Canopy")) {
        float dimX;
        float dimY;
        float scale;
        IniFile_GetInt(ini, "CanopyPoolSize", &value);
        IniFile_GetText(ini, "CanopyModel", text);
        IniFile_GetFloat(ini, "CanopyDimX", &dimX);
        IniFile_GetFloat(ini, "CanopyDimY", &dimY);
        IniFile_GetFloat(ini, "CanopyScale", &scale);
        spCanopyModel = FUN_00500600(text);
        if (spCanopyModel == NULL) {
            OutputMainRemarksF(RL_Info, "Error loading canopy model: %s", text);
        } else {
            m_pCanopy = new UnkLandscapeCanopy(spCanopyModel->GetAt(0), value);
            m_pCanopy->FillPool(value != 0 ? value / 2 : s_landscapeCanopyDefaultPool);
            InitCanopy(m_pCanopy, dimX, dimY, scale);
        }
    }
    if (IniFile_SetGroup(ini, "TerrainPaging")) {
        for (unsigned int i = 0; i < TP_COUNT; i++) {
            for (unsigned int j = 0; j < TPP_COUNT; j++) {
                switch (i) {
                case TP_Recalc:
                    strcpy(text, "Recalc_");
                    break;
                case TP_UnstreamMap:
                    strcpy(text, "UnstreamMap_");
                    break;
                case TP_StreamMap:
                    strcpy(text, "StreamMap_");
                    break;
                case TP_UnstreamCell:
                    strcpy(text, "UnstreamCell_");
                    break;
                case TP_CreateCell:
                    strcpy(text, "CreateCell_");
                    break;
                case TP_StreamCell:
                    strcpy(text, "StreamCell_");
                    break;
                }
                switch (j) {
                case TPP_Radius:
                    strcat(text, "RADIUS");
                    break;
                }
                float param;
                if (IniFile_GetFloat(ini, text, &param)) {
                    FLandscapeStreamController* controller = m_pStreamController;
                    g_landscapeMutex.Lock();
                    controller->m_pagingParams[i][j] = param;
                    ReleaseMutex(g_landscapeMutex.m_handle);
                }
            }
        }
    }
}

void LandscapeManager::DeleteUnkListA()
{
    NiTListIterator pos = m_unkListA.GetHeadPos();
    while (pos != NULL) {
        delete m_unkListA.GetNext(pos);
    }
    m_unkListA.RemoveAll();
}

void LandscapeManager::DeleteFeatures()
{
    NiTListIterator pos = m_features.GetHeadPos();
    while (pos != NULL) {
        delete m_features.GetNext(pos);
    }
    m_features.RemoveAll();
}

float LandscapeManager::GetSurfDistance(float x, float y, float range)
{
    float limit = range * range + 1.0f;
    float landscapeX = x / m_worldDivisorX;
    float landscapeY = y / m_worldDivisorY;
    float nearest = limit;
    for (int i = 0; i < m_terrainCount; i++) {
        NiAVObject* surf = m_terrains[i].GetSurfModel();
        if (surf == NULL) {
            continue;
        }
        const NiBound& bound = surf->GetWorldBound();
        float dx = landscapeX - bound.GetCenter().x;
        float dy = landscapeY - bound.GetCenter().y;
        float dz = -bound.GetCenter().z;
        if (dz * dz + dx * dx + dy * dy < bound.GetRadius() * bound.GetRadius() + limit) {
            NiTArray<float>* lines = m_terrains[i].GetSurfLines();
            if (lines != NULL && lines->GetSize() != 0) {
                const NiPoint3& origin = surf->GetWorldTranslate();
                unsigned int count = lines->GetSize();
                const float* line = lines->GetBase();
                for (unsigned int k = 0; k < count; k += 4, line += 4) {
                    float distance = DistanceToSegment2D(NiPoint2(landscapeX, landscapeY),
                                                         NiPoint2(line[0] + origin.x, line[1] + origin.y),
                                                         NiPoint2(line[2] + origin.x, line[3] + origin.y));
                    if (distance * distance < nearest) {
                        nearest = distance * distance;
                    }
                }
            }
        }
    }
    return sqrtf(nearest);
}

int LandscapeManager::FindTerrainAt(int first, float x, float y)
{
    float landscapeX = x / m_worldDivisorX;
    float landscapeY = y / m_worldDivisorY;
    for (int i = first; i < m_terrainCount; i++) {
        Terrain& terrain = m_terrains[i];
        TerrainConfig& config = m_configs[i];
        float top = config.yPos;
        float bottom = top - ((float)terrain.m_height - 1.0f) * terrain.m_scaleY;
        if (bottom <= landscapeY && landscapeY <= top && landscapeX >= config.xPos &&
            ((float)terrain.m_width - 1.0f) * terrain.m_scaleX + config.xPos >= landscapeX) {
            return i;
        }
    }
    return -1;
}

void LandscapeManager::UseLBTextures()
{
    unsigned char id;
    String* name;
    NiTMapIterator pos = m_lbTextureNames.GetFirstPos();
    while (pos != NULL) {
        m_lbTextureNames.GetNext(pos, id, name);
        LoadLandscapeTexture(name->m_chars, id);
    }
    for (int i = 0; i < m_terrainCount; i++) {
        Terrain* terrain = &m_terrains[i];
        if (terrain != NULL) {
            SetTerrainTextureScale(terrain, m_configs[i].lbTextureScale);
            terrain->m_bUnkA4 = false;
            FUN_004ea9a0(terrain);
            FUN_00511f10(terrain);
            FUN_004ec790(terrain);
        }
    }
    m_framesSinceStreaming = s_landscapeStreamingInterval;
    m_bForceStreaming = true;
    RefreshStreamedLandscapes(m_pStreamController);
    m_bUnk7F = false;
}

void LandscapeManager::UseNavTextures()
{
    RestoreNavTextures();
    m_bUnk7F = true;
}

void LandscapeManager::UseLPTextures()
{
    unsigned char id;
    String* name;
    NiTMapIterator pos = m_lpTextureNames.GetFirstPos();
    while (pos != NULL) {
        m_lpTextureNames.GetNext(pos, id, name);
        LoadLandscapeTexture(name->m_chars, id);
    }
    for (int column = 0; column < s_landscapeMapWidth; column++) {
        for (int row = 0; row < s_landscapeMapHeight; row++) {
            int cell = column * s_landscapeMapHeight + row;
            char feature = g_featureMap[cell];
            if (feature > 0x10 && feature != 0x12) {
                int radius;
                switch (feature) {
                case 0x13:
                    radius = s_featureRadius13;
                    break;
                case 0x16:
                case 0x1a:
                case 0x1b:
                    radius = s_featureRadiusSmall;
                    break;
                default:
                    radius = s_featureRadiusDefault;
                    break;
                }
                // TODO(handoff): g_heightMap is signed in the original; drop the cast when game/GameGlobals.h has
                // it as short.
                short height = (short)g_heightMap[cell];
                UnkLandscapeFeature* item = new UnkLandscapeFeature();
                item->x = (float)(column * s_landscapeMapCellSize);
                item->y = (float)(row * s_landscapeMapCellSize);
                item->height = (float)height;
                item->radius = (float)radius;
                g_pUnkCameraController->m_features.AddTail(item);
            }
        }
    }
    for (int i = 0; i < m_terrainCount; i++) {
        Terrain* terrain = &m_terrains[i];
        if (terrain != NULL) {
            SetTerrainTextureScale(terrain, m_configs[i].lpTextureScale);
            terrain->m_bUnkA4 = false;
            FUN_004ea9a0(terrain);
            FUN_00511f10(terrain);
            FUN_004ec790(terrain);
        }
    }
    RefreshStreamedLandscapes(m_pStreamController);
    m_bForceStreaming = true;
    m_framesSinceStreaming = s_landscapeStreamingInterval;
}

void LandscapeManager::RestoreNavTextures()
{
    for (int i = 0; i < m_terrainCount; i++) {
        Terrain* terrain = &m_terrains[i];
        TerrainConfig& config = m_configs[i];
        if (terrain != NULL) {
            SetTerrainTextureScale(terrain, config.textureScale);
            terrain->m_bUnkA4 = false;
            FUN_004ea9a0(terrain);
            terrain->SetTextureOffsetX(config.textureOffX);
            terrain->SetTextureOffsetY(config.textureOffY);
            FUN_004ec0a0(terrain);
            FUN_004ece40(terrain);
        }
    }
    DeleteFeatures();
    m_framesSinceStreaming = s_landscapeStreamingInterval;
    m_bForceStreaming = true;
    RefreshStreamedLandscapes(m_pStreamController);
}
