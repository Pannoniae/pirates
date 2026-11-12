// The land battle's scene and its orders: setting the battlefield up (terrain, scenery, models, both sides' troops)
// and taking it down, a unit's step / charge / volley, the defenders' choice of what to do, and the hand-over from
// one unit to the next.
#ifndef LAND_LANDBATTLESCENE_H
#define LAND_LANDBATTLESCENE_H

#include <windows.h>

#include "land/LandBattle.h"
#include "render/EffectManager.h"

class LandscapeManager;
class Terrain;

enum {
    LAND_TREE_VARIANTS = 10,     // "lb_tree_01.nif".."lb_tree_10.nif"
    LAND_TREE_FADE_STEPS = 26,   // copies of each tree, at opacity 0, 4, .. 100
    LAND_SCENERY_COUNT = 512,    // the trees and rocks on the forest and blocked cells
    LAND_NATIVE_VILLAGE = 44,    // the "city" SetUpLandBattle takes for a battle at the native village
};

// The scene's models. The unit types' are g_landUnitModels (land/LandBattle.h).
extern SceneModelPtr g_landFigureModels[LAND_SIDE_COUNT][LAND_UNITS_PER_SIDE][LAND_FIGURES_PER_UNIT];  // 4dc320
extern SceneModel* g_landTreeModels[LAND_TREE_VARIANTS][LAND_TREE_FADE_STEPS];  // 471368
extern SceneModel* g_landRockModels[2];          // 46c384
extern SceneModel* g_landTownModel;              // 46c380, by the city's nation
extern SceneModel* g_landPirateFlagModel;        // 46c378
extern SceneModel* g_landSpanishFlagModel;       // 46c37c
extern SceneModel* g_landTownFlagModel;          // 46c374
extern SceneModel* g_landProjectedModel;         // 46c370, "Projected.nif": textures laid on the ground

// The scenery: one entry per forest or blocked cell, x 0 past the last.
extern int g_landSceneryX[LAND_SCENERY_COUNT];           // 46e1e0, world
extern int g_landSceneryY[LAND_SCENERY_COUNT];           // 46d9e0
extern int g_landSceneryZ[LAND_SCENERY_COUNT];           // 46d1e0, the ground height; 0 until it is looked up
extern int g_landSceneryKind[LAND_SCENERY_COUNT];        // 46c9e0, eLandTerrain: LT_Forest a tree, LT_Blocked rocks
extern short g_landSceneryVariant[LAND_SCENERY_COUNT];   // 46c5e0, the tree, 0..LAND_TREE_VARIANTS - 1
extern short g_landCellHeight[LAND_GRID_SIZE][LAND_GRID_SIZE];  // 471778, the ground at each cell's corner
extern unsigned int g_landSavedGameFlags;                // 46c458, g_gameFlags before the battle
extern bool g_landWaterWasShown;                         // 46c560, the sea was shown before the battle

// Moves the unit one cell in the direction (0..7), or charges the enemy standing there; direction -1 opens fire.
// With Ctrl held a player's unit only turns to face the direction.
void OrderLandUnit(int side, int index, int direction);
// A computer unit's move: picks its target among the enemies it sees (else the ones it saw last) and fires, charges
// or walks towards it.
void RunLandUnitAI(int side, int index);
// Takes the move and attack squares off every cell.
void ClearLandMoveSquares();
// Hands the active side's turn on to its next unit that can still act, or the turn to the other side; force also
// leaves a player's unit that still has moves.
void SelectNextLandUnit(bool force);
// The arrow under the selected unit that shows where the left stick points, when the cell there is free.
void DrawLandGamepadArrow();
// Fills g_landTerrain: random walks of forest and rocks, the town and its gate at the right edge, and the sea.
void GenerateLandTerrain();
// Sets the battle at the city up: the light, the landscape, the models, the terrain and its scenery, the player's
// party (through the placement screen) and the defenders; 44 is the native village.
void SetUpLandBattle(int city);
// Puts back what SetUpLandBattle changed: the sea, the light, the game flags and the landscape around the party.
void EndLandBattle();

// For game/GameGlobals.h (after consolidation):
extern int g_timeOfDay;          // 4cabd4, hhmm (duel/Duel.h declares it too)
extern DWORD g_mainThreadId;     // 4e8fdc, the thread a SceneModel that is still loading must not wait on

// For terrain/LandscapeTextures.h (after consolidation): these take the manager (or the terrain) as their object.
void FUN_004e8860(LandscapeManager* landscape);
void FUN_004e8a10(LandscapeManager* landscape);
void FUN_004e8b60(LandscapeManager* landscape);
void FUN_004e8ea0(LandscapeManager* landscape);
void FUN_004e9740(Terrain* terrain, bool a2);  // a2 in AL
// For terrain/LandscapeShader.h (after consolidation): a LandscapeManager member (this in ECX, listA in AL); adds a
// position with a radius to m_unkListAC (listA) or m_unkListBC (an UnkLandscapeFeature).
void FUN_004ed370(LandscapeManager* landscape, bool listA, float x, float y, float z, float radius);

#endif
