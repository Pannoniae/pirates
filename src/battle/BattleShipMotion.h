#ifndef BATTLE_BATTLESHIPMOTION_H
#define BATTLE_BATTLESHIPMOTION_H

#include "game/GameTypes.h"
#include "render/EffectManager.h"

class LandscapeManager;

enum {
    BATTLE_SIDE_SLOTS = 4,     // g_battleShips is two sides of four: side * BATTLE_SIDE_SLOTS + slot
    SHIP_KINDS = 9,            // eShipType % SHIP_KINDS is the hull, the same in each of the three tiers
    WAKE_LENGTH = 90,          // samples of a battle ship's wake history, newest first
    DEBRIS_COUNT = 40,
    BATTLE_EFFECT_COUNT = 20,
};

// battleShip.selectedShotType
enum eShotType {
    SHT_Round = 0,
    SHT_Chain = 1,
    SHT_Grape = 2,
};

enum eDebrisType {
    DBT_PlayerCrewman = 0,  // a crewman in the water, in pirate clothes
    DBT_EnemyCrewman = 1,   // a crewman in the water, in the enemy flagship's nation's clothes
    DBT_CannonBarrel = 2,
    DBT_CannonTruck = 3,
    DBT_Barrel = 4,
};

// Something thrown overboard by a hit: a crewman, a cannon or a barrel, flying and then in the water.
struct BattleDebris {
    int type;  // eDebrisType
    int x;     // battle coordinates; 0 while the slot is free
    int y;
    int height;       // above the water; negative while sinking, 0 afloat
    int velocity[3];  // per tick: x and y (times 10), up (gravity takes 10 a tick)
    int rotation[3];  // angles, drawn as angleZ, angleY, angleX
    int spin[3];      // added to rotation each tick in the air (the last at half rate)
    int animationTimeMs;
    int ticksInWater;  // the splash plays from the first
    int splashSound;   // the sound handle of the splash
};
typedef char _check_size_BattleDebris[sizeof(BattleDebris) == 0x40 ? 1 : -1];

// An effect that plays where it was spawned, for 40 ticks.
struct BattleEffect {
    int x;  // 0 while the slot is free
    int y;
    int z;
    int angleX;
    int angleY;
    int angleZ;
    int age;
    int kind;
};
typedef char _check_size_BattleEffect[sizeof(BattleEffect) == 0x20 ? 1 : -1];

// The battle's HUD buttons: an id and the centre, in quarter pixels from the screen centre (y from a quarter of the
// height above it). The list ends with an id of -1.
struct BattleButton {
    short id;
    short x;
    short y;
};

enum eBattleButton {
    BB_Compass = 7,
    BB_Sails = 10,
    BB_Status = 15,
};

extern BattleDebris g_debris[DEBRIS_COUNT];               // 4b99d8
extern SceneModel* g_debrisModels[DEBRIS_COUNT];          // 4caa00
extern int g_unkDebrisThrownCount;                        // 4c73c8
extern BattleEffect g_battleEffects[BATTLE_EFFECT_COUNT]; // 4ba3d8
extern BattleButton g_battleButtons[];                    // 32581c
extern int g_hoveredBattleButton;                         // 325828: the button id under the cursor, -1 for none
extern int g_battleButtonHoverFrames;                     // 4caab4
extern SceneModel g_battleButtonModels[28];               // 4d1058, by button id
extern SceneModel g_battleCompassRose;                    // 4d2558
extern SceneModel g_battleWindArrow;                      // 4d2618
extern SceneModel g_battleCompassFrame;                   // 4d2798
extern SceneModel g_sailButtonModels[2][2];               // 4d2e58: [full sails][not hovered]
extern SceneModel g_statusButtonModels[2];                // 4d3d58: [hovered]
extern SceneModel g_bowFrothModel;                        // 326648
extern SceneModel g_bowWaveModels[9];                     // 4d0998: by hull kind
extern float g_bowFrothScales[9];                         // 3256fc: by hull kind
extern float g_bowWaveScales[9];                          // 3256b4: by hull kind
extern void* g_wakeMaterial;                              // 460970
extern void* g_wakeFoamMaterial;                          // 460974
extern NiNode* g_battleModelParent;                        // 4e9ff0: passed to the models made here (a node)
extern const char g_battleLandSurfaces[8];                // 325814: surface types 30 40 20 21 10 11, 0-terminated

// For game/GameGlobals.h (after consolidation):
extern int kCursorX;                                      // 4dc30c
extern int kCursorY;                                      // 4dc310
extern signed char g_pointsOfSail[9][16];                 // 324238: speed / 100 by hull kind and wind angle
extern const char* g_nationCodes[8];                      // 325694: "spa" "eng" "fre" "dut" "pir" "ind" "mis" "set"
extern LandscapeManager* g_pUnkCameraController;          // 32cd78: CityEconomy.cpp's UnkCameraController

// For game/GameTypes.h (after consolidation): battleShip.field_50 is two shorts, and +0x52 (read here as
// HIWORD(field_50)) turns the sail keypad buttons off when nonzero; field_70, field_1D8 and field_340 are the
// wake history (x, y, heading; WAKE_LENGTH samples, newest first).

bool IsLandAt(int x, int y);
void DrawBattleButtons();
bool DrawBowFroth(SceneModel* model, int side, int slot);
void DrawShipWake(SceneModel* model, int side, int slot, int frame);
void SpawnBattleEffect(int x, int y, int z, int angleX, int angleY, int angleZ, int kind);
void BlastOverboard(int type, int x, int y, int height, int slow, int splashSometimes);
int GetPointOfSailSpeed(int shipHeading, int windFromHeading, eShipType shipType);

// TODO(handoff): remove when sailing/MoveShip.cpp is updated
inline int UnkSpeedVsWind(int shipHeading, int windFromHeading, eShipType shipType) { return GetPointOfSailSpeed(shipHeading, windFromHeading, shipType); }

// String::AppendChar (75ff0) and String::Left (76050) sit in this unit's range and belong to core/String.
// TODO(handoff): remove when core/Remarks.cpp is updated
void** string_appendChar(void** this_, char c);

#endif
