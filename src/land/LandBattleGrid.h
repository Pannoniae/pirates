// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
// LandGroundDecals and FUN_004aa340's prototype are u020's reading of the callers and of aa340 / aa7b0 / aa950.
#ifndef LAND_LANDBATTLEGRID_H
#define LAND_LANDBATTLEGRID_H

#include "game/GameTypes.h"
#include "land/LandBattle.h"

class NiNode;
class NiTexture;

// The layers of textures laid over the land battle's cells (FUN_004aa950 loads them).
enum eLandGroundLayer {
    LGL_TreeShadows = 0,  // "lb_treeshadows.dds", under the forest cells
    LGL_Rocks = 1,        // "lb_rockground.dds", under the blocked cells
    LGL_Move = 2,         // "lb_movesquare.dds"
    LGL_Attack = 3,       // "lb_attksquare.dds"
    LGL_Grid = 4,         // "lb_grid.dds"
    LGL_Target = 5,       // "lb_target.dds"
    LGL_COUNT = 6,
};

struct LandGroundPair {
    unsigned short a;
    unsigned short b;
};

struct LandGroundOffset {
    short dx;
    short dy;
};

// The ground decals of the land battle (g_pLandGround): per layer and cell a run of vertices of the layer's mesh.
class LandGroundDecals {
public:
    // Shows or hides one cell of the layer (the layer in EDI, the object in ESI).
    void SetCell(int layer, unsigned short gridX, unsigned short gridY, bool on, float alpha);
    void SetCellOffset(int layer, unsigned short gridX, unsigned short gridY, short dx, short dy)
    {
        LandGroundOffset& offset = m_cellOffset[layer][gridX % LAND_GRID_SIZE][gridY % LAND_GRID_SIZE];
        offset.dx = dx;
        offset.dy = dy;
    }
    void SetCellMirror(int layer, unsigned short gridX, unsigned short gridY, unsigned short a, unsigned short b)
    {
        LandGroundPair& mirror = m_cellMirror[layer][gridX % LAND_GRID_SIZE][gridY % LAND_GRID_SIZE];
        mirror.a = a;
        mirror.b = b;
    }

    unsigned char m_unk00[0x0c];
    LandGroundPair m_cellVertices[LGL_COUNT][LAND_GRID_SIZE][LAND_GRID_SIZE];  // first and end vertex
    LandGroundPair m_textureRepeat[LGL_COUNT];
    LandGroundPair m_cellMirror[LGL_COUNT][LAND_GRID_SIZE][LAND_GRID_SIZE];    // 0 / 1 each, at random
    unsigned short m_unk3024[LAND_GRID_SIZE][LAND_GRID_SIZE];
    unsigned short m_cellLayers[LAND_GRID_SIZE][LAND_GRID_SIZE];  // a bit per layer shown
    unsigned short m_unk3424[LGL_COUNT];
    unsigned short m_unk3430[LGL_COUNT];
    unsigned short m_unk343c[LGL_COUNT];
    LandGroundOffset m_cellOffset[LGL_COUNT][LAND_GRID_SIZE][LAND_GRID_SIZE];  // world units off the cell's place
    NiNode* m_layers[LGL_COUNT];
    float m_originX;  // world, the corner of cell 0
    float m_originY;
    NiTexture* m_textures[LGL_COUNT];
};
typedef char _check_size_LandGroundDecals[sizeof(LandGroundDecals) == 0x4c80 ? 1 : -1];

extern LandGroundDecals* g_pLandGround;  // 4ca984

char FUN_004a97f0();
int FUN_004aa230(unsigned int a1, unsigned int a2);  // __fastcall
char FUN_004aa460();
char FUN_004aa560();
char FUN_004aa7b0();
void FUN_004aa950();
char FUN_004aad20();
char FUN_004aae40();
char FUN_004aae50();
char FUN_004aae80();
char FUN_004aae90();
char FUN_004aaec0();
char FUN_004aaee0();
char FUN_004aaef0();

#endif
