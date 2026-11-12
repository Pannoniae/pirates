// The land battle's shared state: the two sides' units, the terrain grid under them and the unit types. Every
// land/ unit uses these.
#ifndef LAND_LANDBATTLE_H
#define LAND_LANDBATTLE_H

#include <windows.h>
#include <mmsystem.h>

#include "game/GameGlobals.h"
#include "game/GameTypes.h"

class LandscapeManager;
class SceneModel;

enum {
    LAND_SIDE_COUNT = 2,         // 0 the player's party, 1 the defenders
    LAND_UNITS_PER_SIDE = 16,
    LAND_FIGURES_PER_UNIT = 12,  // figure 0 leads; the others keep formation around it
    LAND_GRID_SIZE = 16,         // cells per side of the battlefield
    LAND_CELL_SIZE = 1000,       // world units per cell
    LAND_GATE_GRID_X = 13,       // the cell the player's party has to reach
    LAND_GATE_GRID_Y = 9,
    LAND_ROUTED = 100,           // panic at which a unit breaks
};

// g_landTerrain cells.
enum eLandTerrain {
    LT_Open = 0,
    LT_Forest = 1,
    LT_Blocked = 2,      // a unit cannot move into it
    LT_BlockedBare = 5,  // blocked with no scenery on it (the town, the sea); LT_Blocked once the scenery is placed
};

// LandUnit::type, the row of g_landUnitTypes; the model names (g_landUnitModels) give the most.
enum {
    LUT_Swordsmen = 0,      // the party's, "land_battle_crew_1..3"; melee only
    LUT_Gunmen = 1,         // the party's, "land_battle_crew_4/6/7"
    LUT_Soldiers = 2,       // "musk_s"
    LUT_Cavalry = 3,        // "cav_s"; two thirds of the figures, wider formation, weak in forest
    LUT_Artillery = 4,      // "art_s"
    LUT_NativeArchers = 5,  // "indian_archer"; forest does not stop them
    LUT_NativeScouts = 7,   // "indian_scout"; forest does not stop them
    LUT_Officers = 8,       // "land_battle_cpt_grd_s"
    LUT_Captain = 9,        // the first unit of the player's party, once the troops are placed
    LUT_COUNT = 10,
    LAND_MODEL_VARIANTS = 5,  // g_landUnitModels per type
};

// LandUnit::flags.
enum eLandUnitFlags {
    LUF_Visible = 0x2,          // the other side sees it this turn
    LUF_StayVisible = 0x4,      // seen since the turn began: keeps LUF_Visible over the turn change
    LUF_UnderFire = 0x8,        // hit by the current engagement
    LUF_Firing = 0x10,
    LUF_Charging = 0x20,
    LUF_Engaged = 0x40,         // in melee with the unit in front of it
    LUF_Unk80 = 0x80,           // sees everything within one and a half cells, not half a cell
    LUF_ReachedGate = 0x100,
    LUF_Ambushed = 0x200,       // charged while it could not see the attacker
    LUF_Resolved = 0x400,       // the current engagement's outcome is decided, waiting to be shown
    LUF_Moving = 0x800,
    LUF_Done = 0x1000,          // has acted this turn
    LUF_FigureFired = 0x10000,  // shifted left by the figure: that figure has fired this volley
};

// LandUnit::figureAnim: the one-character animation codes of the crew models.
enum eLandFigureAnim {
    LFA_Walk = 'd',
    LFA_Stand = 'n',
    LFA_Idle = 'o',
    LFA_Fight = 'p',  // to 's': four melee variants
    LFA_Shoot = 't',
    LFA_Stagger = 'v',
    LFA_Die = 'w',
};

// One unit of a land battle. Positions are world units, LAND_CELL_SIZE to a cell; headings are binary angles.
struct LandUnit {
    short type;                                // the row of g_landUnitTypes; -1 for an empty slot
    short figures;                             // strength, in figures of g_landMenPerFigure men
    short panic;                               // 25 angry, 50 wavering, 75 panicked, LAND_ROUTED routed
    short pendingPanic;                        // the panic the current engagement leaves when it is shown
    short unk08;
    short target;                              // index in the other side, -1 for none
    short targetDistance;
    short liveFigures;                         // figures still standing, counted every frame
    short gridX;
    short gridY;
    short aiGoalX;
    short aiGoalY;
    short facing;                              // direction 0..7 (g_dirToXOffset)
    short stepCounter;                         // goes down by one per step; -99 when the unit is done
    short movesLeft;
    short savedMoves;                          // the moves a unit had left when it opened fire
    unsigned int flags;                        // eLandUnitFlags
    int heading;
    int x;                                     // the centre of its cell
    int y;
    int height;                                // of the ground under it
    int destX;                                 // where figure 0 is walking to; 0 for nowhere
    int destY;
    int lastSeenX;                             // where the other side last saw it
    int lastSeenY;
    int figureGone[LAND_FIGURES_PER_UNIT];
    int figureX[LAND_FIGURES_PER_UNIT];        // 0 for a figure that is no longer there
    int figureY[LAND_FIGURES_PER_UNIT];
    int figureHeading[LAND_FIGURES_PER_UNIT];
    short figureAnim[LAND_FIGURES_PER_UNIT];   // eLandFigureAnim
    short figureAnimTime[LAND_FIGURES_PER_UNIT];
    short figureReload[LAND_FIGURES_PER_UNIT];
};

typedef char _check_size_LandUnit[sizeof(LandUnit) == 0x14c ? 1 : -1];

// A row of g_landUnitTypes.
struct LandUnitType {
    char moves;      // cells a turn
    char melee;      // attack and defence strength
    char unk2;
    char firepower;
    char range;      // in cells; 0 for a unit that cannot shoot
    char reload;     // in units of 500 ms of a figure's firing cycle
    char unk6;
};

// Where a figure stands relative to its unit's centre, in steps that shrink as the formation widens (cavalry).
struct LandFormationSlot {
    int across;  // to the unit's right (heading + a quarter turn)
    int ahead;
};

extern LandUnit g_landUnits[LAND_SIDE_COUNT][LAND_UNITS_PER_SIDE];  // 46e9e8
extern char g_landTerrain[LAND_GRID_SIZE][LAND_GRID_SIZE];        // 471978, eLandTerrain by [gridX][gridY]
extern LandUnitType g_landUnitTypes[];                             // 325418
extern LandFormationSlot g_landFormation[2][LAND_FIGURES_PER_UNIT]; // 325460, [1] the player's party, [0] the defenders
extern SceneModel* g_landUnitModels[LUT_COUNT][LAND_MODEL_VARIANTS];  // 46c390, by type; the captain's are five
extern int g_landMenPerFigure;                                    // 46c36c
extern int g_landTownX;                                            // 325528, the town's cell on the grid
extern int g_landTownY;                                            // 32552c
extern bool g_landNativeVillage;                                   // 4ca958, the battle is at the native village
extern char g_landShowGrid;                                        // 325538, the grid is drawn (difficulty 0)
extern int g_landPlayerSide;                                       // 4ca970, the side the player's orders go to
extern int g_landOriginX;                                          // 46c5dc, world x of grid column 0
extern int g_landOriginY;                                          // 46c5d8
extern int g_landGridOriginX;                                      // 325520
extern int g_landGridOriginY;                                      // 325524
extern int g_landGateX;                                            // 46c580, where the party marches once it won
extern int g_landGateY;                                            // 46c57c
extern int g_landCameraX;                                          // 46c578, world; follows g_cameraTargetX at first
extern int g_landCameraY;                                          // 46c574
extern int g_landCameraDistance;                                   // 46c570
extern int g_landNextUnit;                                         // 46c5d0, where the cycle through the units goes on
extern int g_landNewTurn;                                          // 46c584, set for the first update of a turn
extern int g_landFireTargetIndex;                                  // 46c588
extern int g_landFireTargets[];                                    // 46c590, the player's choice of target to fire at
extern int g_landTimeStep;                                         // 325530, game time of this frame
extern int g_landMessageTimer;                                     // 325534
extern char g_landMessage[];                                       // 46c460
extern int g_landSelectedUnit;                                     // 4ca95c, -1 for none
extern int g_landActiveSide;                                       // 4ca960, whose turn it is
extern int g_landCombatActive;                                     // 4ca964
extern int g_landCombatResolveTime;                                // 4ca968, GetElapsedMs() at which a fight ends
extern int g_landBattleOutcome;                                    // 4ca974, sign the winner, size frames since
extern unsigned int g_landHintsShown;                              // 4ca978
extern int g_landPlacingTroops;                                    // 4ca97c, set while the troop placement screen is up
extern bool g_landReachedGate;                                     // 4ca981
extern bool g_landEnemySighted;                                    // 4c7190

enum {
    LAND_HINT_GOAL = 0x8000,  // g_landHintsShown: "Your goal is to defeat the enemy..."
};

// For game/GameGlobals.h (after consolidation):
extern int g_cameraTargetX;                                        // 45a128
extern int g_cameraTargetY;                                        // 45a124
extern LandscapeManager* g_pUnkCameraController;                   // 32cd78, the landscape

// For the core timer (after consolidation): milliseconds since the first call. The two globals are a
// function-local static and its guard.
inline int GetElapsedMs()
{
    if (!(g_bLastSystemTicksMsInitialized & 1)) {
        g_bLastSystemTicksMsInitialized |= 1;
        g_lastSystemTicksMs = timeGetTime();
    }
    return timeGetTime() - g_lastSystemTicksMs;
}

#endif
