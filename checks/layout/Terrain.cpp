// Layout of the terrain lane's types as the original's instructions address them (terrain/LandscapeConfig's
// functions, Terrain's constructor, FLandscape::InitLandscape, the stream controller's accessors). Compiles to
// nothing; a wrong offset is a compile error.
#include <stddef.h>

#include "terrain/LandscapeConfig.h"
#include "terrain/LandscapeTypes.h"
#include "terrain/Terrain.h"
#include "terrain/TerrainShader.h"

#define LAYOUT_CHECK(name, cond) typedef char name[(cond) ? 1 : -1]

LAYOUT_CHECK(FLandscapeSize, sizeof(FLandscape) == 0xac);
LAYOUT_CHECK(FLandscapeHeights, offsetof(FLandscape, m_heights) == 0x54);
LAYOUT_CHECK(FLandscapeWidth, offsetof(FLandscape, m_width) == 0x6c);
LAYOUT_CHECK(FLandscapeScaleX, offsetof(FLandscape, m_scaleX) == 0x84);
LAYOUT_CHECK(FLandscapeTextureScaleX, offsetof(FLandscape, m_textureScaleX) == 0x90);
LAYOUT_CHECK(FLandscapeLoaded, offsetof(FLandscape, m_bLoaded) == 0xa0);
LAYOUT_CHECK(FLandscapeUnkA4, offsetof(FLandscape, m_bUnkA4) == 0xa4);
LAYOUT_CHECK(FLandscapeRenderMode, offsetof(FLandscape, m_pRenderMode) == 0xa8);
LAYOUT_CHECK(TerrainSize, sizeof(Terrain) == 0x124);
LAYOUT_CHECK(TerrainCanopyNode, offsetof(Terrain, m_spCanopyNode) == 0xac);
LAYOUT_CHECK(TerrainCanopyDirty, offsetof(Terrain, m_bCanopyDirty) == 0xc0);
LAYOUT_CHECK(TerrainUnkC4, offsetof(Terrain, m_unkC4) == 0xc4);
LAYOUT_CHECK(TerrainCanopyMaps, offsetof(Terrain, m_canopyMaps) == 0xc8);
LAYOUT_CHECK(TerrainTreeModel, offsetof(Terrain, m_spTreeModel) == 0xe8);
LAYOUT_CHECK(TerrainCausticGeometry, offsetof(Terrain, m_spCausticGeometry) == 0xf4);
LAYOUT_CHECK(TerrainSurfLines, offsetof(Terrain, m_surfLines) == 0xf8);
LAYOUT_CHECK(TerrainCausticFrame, offsetof(Terrain, m_causticFrame) == 0x110);
LAYOUT_CHECK(TerrainTextures, offsetof(Terrain, m_textures) == 0x114);
LAYOUT_CHECK(TerrainFadeStart, offsetof(Terrain, m_fadeStart) == 0xd4);
LAYOUT_CHECK(TerrainSurfModel, offsetof(Terrain, m_surfModel) == 0xd8);
LAYOUT_CHECK(TerrainCausticModel, offsetof(Terrain, m_causticModel) == 0xe4);
LAYOUT_CHECK(TerrainConfigSize, sizeof(TerrainConfig) == 0x2cc);
LAYOUT_CHECK(TerrainConfigShadowMap, offsetof(TerrainConfig, shadowMap) == 0x200);
LAYOUT_CHECK(TerrainConfigCellWidth, offsetof(TerrainConfig, cellWidth) == 0x280);
LAYOUT_CHECK(TerrainConfigScaleX, offsetof(TerrainConfig, scaleX) == 0x288);
LAYOUT_CHECK(TerrainConfigIniZPos, offsetof(TerrainConfig, iniZPos) == 0x2a0);
LAYOUT_CHECK(TerrainConfigXPos, offsetof(TerrainConfig, xPos) == 0x2a4);
LAYOUT_CHECK(TerrainConfigFadeStart, offsetof(TerrainConfig, fadeStart) == 0x2b0);
LAYOUT_CHECK(TerrainConfigTextureOffX, offsetof(TerrainConfig, textureOffX) == 0x2b8);
LAYOUT_CHECK(TerrainConfigLpTextureScale, offsetof(TerrainConfig, lpTextureScale) == 0x2c8);
LAYOUT_CHECK(LandscapeManagerSize, sizeof(LandscapeManager) == 0xcc);
LAYOUT_CHECK(LandscapeManagerWorldDetail, offsetof(LandscapeManager, m_worldDetail) == 0xc);
LAYOUT_CHECK(LandscapeManagerUnitsX, offsetof(LandscapeManager, m_unitsX) == 0x20);
LAYOUT_CHECK(LandscapeManagerScale, offsetof(LandscapeManager, m_scale) == 0x2c);
LAYOUT_CHECK(LandscapeManagerLpTextureScaling, offsetof(LandscapeManager, m_lpTextureScaling) == 0x38);
LAYOUT_CHECK(LandscapeManagerWaterLevel, offsetof(LandscapeManager, m_waterLevel) == 0x44);
LAYOUT_CHECK(LandscapeManagerShadowMaps, offsetof(LandscapeManager, m_shadowMaps) == 0x4c);
LAYOUT_CHECK(LandscapeManagerLoaded, offsetof(LandscapeManager, m_bLoaded) == 0x54);
LAYOUT_CHECK(LandscapeManagerTerrainCount, offsetof(LandscapeManager, m_terrainCount) == 0x58);
LAYOUT_CHECK(LandscapeManagerUnk60, offsetof(LandscapeManager, m_unk60) == 0x60);
LAYOUT_CHECK(LandscapeManagerGroundNormal, offsetof(LandscapeManager, m_groundNormal) == 0x6c);
LAYOUT_CHECK(LandscapeManagerActive, offsetof(LandscapeManager, m_bActive) == 0x78);
LAYOUT_CHECK(LandscapeManagerForceStreaming, offsetof(LandscapeManager, m_bForceStreaming) == 0x80);
LAYOUT_CHECK(LandscapeManagerHighDetail, offsetof(LandscapeManager, m_bHighDetail) == 0x81);
LAYOUT_CHECK(LandscapeManagerCanopy, offsetof(LandscapeManager, m_pCanopy) == 0x84);
LAYOUT_CHECK(LandscapeManagerStreamController, offsetof(LandscapeManager, m_pStreamController) == 0x88);
LAYOUT_CHECK(LandscapeManagerLbTextureNames, offsetof(LandscapeManager, m_lbTextureNames) == 0x8c);
LAYOUT_CHECK(LandscapeManagerLpTextureNames, offsetof(LandscapeManager, m_lpTextureNames) == 0x9c);
LAYOUT_CHECK(LandscapeManagerUnkListA, offsetof(LandscapeManager, m_unkListA) == 0xac);
LAYOUT_CHECK(LandscapeManagerFeatures, offsetof(LandscapeManager, m_features) == 0xbc);
LAYOUT_CHECK(StreamControllerSize, sizeof(FLandscapeStreamController) == 0x180);
LAYOUT_CHECK(StreamControllerControlMode, offsetof(FLandscapeStreamController, m_controlMode) == 0x70);
LAYOUT_CHECK(StreamControllerLandscapes, offsetof(FLandscapeStreamController, m_landscapes) == 0x74);
LAYOUT_CHECK(StreamControllerPaging, offsetof(FLandscapeStreamController, m_pagingParams) == 0xa4);
LAYOUT_CHECK(StreamControllerMutex, offsetof(FLandscapeStreamController, m_mutex) == 0xbc);
LAYOUT_CHECK(StreamControllerUnkCD, offsetof(FLandscapeStreamController, m_bUnkCD) == 0xcd);
LAYOUT_CHECK(LandscapeManagerStraddleHeight, offsetof(LandscapeManager, m_straddleHeight) == 0x48);
LAYOUT_CHECK(LandscapeManagerUnk7F, offsetof(LandscapeManager, m_bUnk7F) == 0x7f);
LAYOUT_CHECK(LandscapeFeatureSize, sizeof(UnkLandscapeFeature) == 0x24);
LAYOUT_CHECK(CanopyPool, offsetof(UnkLandscapeCanopy, m_pool) == 0x8);
LAYOUT_CHECK(CanopySize, sizeof(UnkLandscapeCanopy) == 0x18);
