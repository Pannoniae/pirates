#ifndef TERRAIN_TERRAIN_H
#define TERRAIN_TERRAIN_H

#include <NiCamera.h>
#include <NiGeometry.h>
#include <NiNode.h>
#include <NiTArray.h>
#include <NiTMap.h>
#include <NiTexture.h>

#include "terrain/LandscapeTypes.h"

class UnkLandscapeCanopy;

// The files a terrain gives the background loader, by index (FLandscape's own maps come first).
enum eTerrainFile {
    TF_CanopyMap = 5,  // three of them: 5, 6, 7
    TF_SurfModel = 8,
    TF_TreeModel = 9,
    TF_CausticModel = 10,
};

enum {
    TERRAIN_CANOPY_MAPS = 3,
    TERRAIN_CANOPY_CELL = 8,  // canopy map samples per side of a canopy cell
};

// ---- The game's terrain: a landscape with surf, trees, caustics and a canopy

class Terrain : public FLandscape {
public:
    Terrain();
    virtual ~Terrain();
    virtual void UnkVirtual1();
    virtual void SetTextureOffsetX(float offset);
    virtual void SetTextureOffsetY(float offset);
    virtual void AttachModels();
    virtual void DetachModels();
    virtual void UnkVirtual8();
    virtual void UnkVirtual9();
    virtual bool OnContextLoaded();

    void SetSurfModel(const char* path);
    void LoadSurfLines(const char* path);
    void SetTreeModel(const char* path);
    void SetCausticModel(const char* path);
    void LoadCanopyMap(const char* path);
    // The canopy map's value at a landscape position, 0..1.
    float GetCanopyDensity(float x, float y);
    // Whether the terrain type at a world position is one of the characters of types; with matchUntyped, a
    // position without a type matches too.
    bool IsSurfaceType(float x, float y, const char* types, bool matchUntyped);
    // Draws the canopy cells in view of the camera (they are app-culled otherwise).
    void DrawCanopy(NiCamera* camera);
    void SetCanopyHidden(bool hidden);
    // Animates the surf, the model at m_spUnkF0 and the caustics.
    void UpdateModels(float time);

    NiAVObjectPtr GetSurfModel() const {
        return m_spSurfModel;
    }
    NiTArray<float>* GetSurfLines() {
        return &m_surfLines;
    }

    NiNodePtr m_spCanopyNode;            // the canopy cells' parent, under m_spNode
    NiAVObjectPtr** m_canopyCells;       // [column][row], one per TERRAIN_CANOPY_CELL square of the canopy map
    unsigned char** m_canopyCellFlags;   // the same shape
    unsigned int m_canopyWidth;          // in canopy map samples
    unsigned int m_canopyHeight;
    bool m_bCanopyDirty;                 // the canopy node is updated before it is next drawn
    bool m_bCanopyHidden;
    int m_unkC4;
    void* m_canopyMaps[TERRAIN_CANOPY_MAPS];  // the loader's buffers of files TF_CanopyMap..; [1] is the density map
    unsigned char m_fadeStart;
    unsigned char m_fadeEnd;
    unsigned char m_unkD6[2];
    char* m_surfModel;
    char* m_treeModel;
    char* m_unkModelE0;
    char* m_causticModel;
    NiAVObjectPtr m_spTreeModel;
    NiAVObjectPtr m_spSurfModel;
    NiAVObjectPtr m_spUnkF0;
    NiGeometryPtr m_spCausticGeometry;
    // Landscape.ini Surflines: four floats per line (start x, y, end x, y), relative to the surf model.
    NiTArray<float> m_surfLines;
    unsigned int m_causticFrame;  // two frames per caustic texture
    NiTMap<unsigned char, NiTexturePtr> m_textures;
};

// ---- The water caustics: Landscape.ini [Global] CausticImages (a format with one %d) and NumCausticImages

extern NiTexturePtr* g_causticTextures;     // 4cacb0
extern unsigned int g_causticTextureCount;  // 4cacb4

// ---- The canopy (Landscape.ini [Canopy]): instances of one model laid over each terrain's canopy map

extern float g_canopyDimX;             // 4cac9c: CanopyDimX
extern float g_canopyDimY;             // 4caca0: CanopyDimY
extern float g_canopyScale;            // 4caca4: CanopyScale
extern bool g_bCanopyShaders;          // 4caca8: false when the card lacks 1.1 vertex or pixel shaders
extern UnkLandscapeCanopy* g_pCanopy;  // 4cacac

void InitCanopy(UnkLandscapeCanopy* canopy, float dimX, float dimY, float scale);

// ---- For game/GameGlobals.h (after consolidation):

extern int g_timeOfDay;           // 4cabd4: hhmm
extern bool g_bUnkLightingDirty;  // 3264bd: the scene lighting is set again (for g_unkBattleTimeOfDay) when set

#endif
