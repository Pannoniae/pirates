#ifndef TERRAIN_LANDSCAPECONFIG_H
#define TERRAIN_LANDSCAPECONFIG_H

#include <NiTMap.h>
#include <NiTPointerList.h>

#include "core/String.h"
#include "terrain/LandscapeTypes.h"
#include "terrain/Terrain.h"

struct IniFile;

// One terrain's settings, from a [Terrain%d] group of assets\data\Landscape.ini. Sizes and positions are scaled
// to the world when the terrains are made; the ini* members keep the values as read.
struct TerrainConfig {
    char heightMap[128];
    char terrainMap[128];
    char normalMap[128];
    char blendMap[128];
    char shadowMap[128];  // empty: no shadow map
    int cellWidth;
    int cellHeight;
    float scaleX;  // XYScale
    float scaleY;  // XYScale
    float scaleZ;  // ZScale
    float iniScaleX;
    float iniScaleY;
    float iniScaleZ;
    float iniZPos;
    float xPos;  // the landscape's top left corner
    float yPos;
    float zPos;
    int fadeStart;
    int fadeEnd;
    float textureOffX;
    float textureOffY;
    float textureScale;
    float lbTextureScale;
    float lpTextureScale;
};

// What the manager's first list holds (filled in u105's range, ed490); deleted with operator delete.
struct UnkLandscapeListItemA {
};

// A feature of the world map (g_featureMap) with a radius around it, from LandscapeManager::UseLPTextures.
struct UnkLandscapeFeature {
    float x;  // world units
    float y;
    float height;  // the cell's g_heightMap value
    float radius;
    float unk10[5];
};

class UnkLandscapeCanopy;

// The world's terrains: every [Terrain%d] of Landscape.ini, made into a Terrain under one root node, with the
// textures, colours and settings they share. Positions passed in are world positions; divided by
// m_worldDivisorX / Y they are landscape positions.
class LandscapeManager {
public:
    LandscapeManager(float unk10, float scalePercent, float unitsX, float unitsY, float unitsZ,
                     float worldDivisorX, float worldDivisorY);
    ~LandscapeManager();

    void LoadLandscape();
    // A bit per sample of a grid of samples x samples over the map cell at (x, y), set where the terrain there is
    // at least half height (land); the first terrain under the cell's centre also raises g_heightMap there to it.
    unsigned char ProbeLand(int x, int y, int samples);
    // The highest ground under a position over sea level, at least 0 with atLeastSeaLevel (else -FLT_MAX where no
    // terrain is loaded); m_groundNormal gets the normal there. With waitForLoad, terrains that are not loaded yet
    // are streamed in first.
    float GetGroundHeight(bool atLeastSeaLevel, float x, float y, bool waitForLoad);
    bool IsSurfaceTypeAt(float x, float y, const char* types, bool matchUntyped);
    float GetCanopyDensityAt(float x, float y);
    // Streams the terrains in around a position, every tenth call unless forced.
    void UpdateStreaming(int x, int y);

    static int CountTerrainGroups(IniFile* ini);
    void LoadTerrainConfig(IniFile* ini, int index);
    void LoadTerrainModels(IniFile* ini, int index);
    // reload: drop and load each texture once; else each is loaded once per terrain (all but the first find it
    // loaded).
    void LoadTerrainTextures(IniFile* ini, BOOL reload);
    void LoadLBTextureNames(IniFile* ini);
    void LoadLPTextureNames(IniFile* ini);
    void LoadLandscapeGlobals(IniFile* ini);
    void DeleteUnkListA();
    void DeleteFeatures();
    // The distance from a world position to the nearest surf line of the terrains whose surf model's bound comes
    // within range of it; range * range + 1 when there is none.
    float GetSurfDistance(float x, float y, float range);
    // The index of the first terrain from first on that holds the world position, or -1.
    int FindTerrainAt(int first, float x, float y);
    // Switch every terrain to the land battle textures and scale ([LBTexture%d], LBTextureScale), the [LPTexture%d]
    // ones (and list the map's features), or back to the navigation ones, and have them streamed in again.
    void UseLBTextures();
    void UseNavTextures();
    void UseLPTextures();
    void RestoreNavTextures();  // UseNavTextures without setting m_bUnk7F

    NiNodePtr m_spRoot;
    Terrain* m_terrains;
    TerrainConfig* m_configs;
    int m_worldDetail;
    float m_unk10;
    float m_unk14;
    float m_unk18;
    float m_unk1C;
    // World units per landscape unit, already multiplied by m_scale.
    float m_unitsX;
    float m_unitsY;
    float m_unitsZ;
    float m_scale;
    float m_worldDivisorX;
    float m_worldDivisorY;
    float m_lpTextureScaling;
    float m_lbTextureScaling;
    float m_navTextureScaling;
    float m_waterLevel;  // in heightmap steps (0..255)
    int m_straddleHeight;
    int m_shadowMaps;
    int m_shadowResolution;
    bool m_bLoaded;
    int m_terrainCount;
    unsigned int m_framesSinceStreaming;
    NiPoint3 m_unk60;
    NiPoint3 m_groundNormal;
    bool m_bActive;
    bool m_bUnk79;
    bool m_bFadingEnabled;
    bool m_bSurfEnabled;
    bool m_bTerrainsDirty;
    bool m_bOwnsRenderModes;
    bool m_bTerrainShader;
    bool m_bUnk7F;
    bool m_bForceStreaming;
    bool m_bHighDetail;
    UnkLandscapeCanopy* m_pCanopy;
    FLandscapeStreamController* m_pStreamController;
    NiTMap<unsigned char, String*> m_lbTextureNames;  // TextureID -> TextureMap of each [LBTexture%d]
    NiTMap<unsigned char, String*> m_lpTextureNames;  // TextureID -> TextureMap of each [LPTexture%d]
    NiTPointerList<UnkLandscapeListItemA*> m_unkListA;
    NiTPointerList<UnkLandscapeFeature*> m_features;
};

#endif
