#ifndef BATTLE_SHIPBATTLECORE_H
#define BATTLE_SHIPBATTLECORE_H

#include <NiPoint3.h>

#include "battle/BattleShipMotion.h"
#include "game/GameTypes.h"
#include "render/EffectManager.h"

enum {
    BATTLE_SIDES = 2,                // the player's side and the enemy's
    BATTLE_MODEL_SLOTS = 2,          // the slots of a side that have models; slots 2 and 3 are never in a battle
    CANNONBALLS_PER_SHIP = 24,       // g_cannonBalls: battle ship index * CANNONBALLS_PER_SHIP + ball
    BURNING_SMOKE_LEVELS = 3,        // fx_burning_smoke_low / medium / high_damage
    BLOWOUT_EFFECTS = 3,
};

// What DoShipBattleCore returns when the battle loop ends (and g_battleEndCode while it runs).
enum eBattleEndCode {
    BEC_Running = 0,      // also: an enemy ship gave up (the ship AI's -1)
    BEC_PlayAgain = 1,    // the simulator's "OK, Sail Ho!"
    BEC_Escaped = 3,      // the ship AI's -2
    BEC_Quit = -1,
};

// BattleEffect.kind
enum eBattleEffectKind {
    BEK_Explosion = 0,  // fx_ship_destruction_explosion, 40 ticks
    BEK_Impact = 1,     // fx_cannon_hit_impact0N, 50 ticks (a ram spawns this)
};

// The handle record of the sound a cannonball makes in flight.
struct CannonBallSound {
    int unk0;
    int handle;  // -1 for none
    int unk8;
};

// The battle's own globals.
extern int g_bBattleActive;                   // 45a118
extern int g_unkBattleCameraSetting;          // 45a120: 128 at the start, not read here
extern int g_cameraFocusYMed;                 // 45a134: the point the overview camera looks at
extern int g_cameraFocusXMed;                 // 45a138
extern int g_unkBattleCoordY;                 // 4b9994: 16 each frame
extern int g_unkBattleCoordX;                 // 4b9998
extern char g_bBattleCameraNear;              // 4b999c: halves the overview camera's distance
extern int g_crewRescued;                     // 4b99a0: crewmen picked up from the water in this battle
extern int g_unkBattleCameraFlag;             // 4b99a4: cleared each frame of the chase camera
extern int g_unkBattleTicks;                  // 4b99a8: -500 at the start, one more each unpaused frame
extern int g_unkBattle99ac;                   // 4b99ac
extern int g_boardingCounter;                 // 4b99b0: frames the ships have been locked together
extern int g_unkSwell;                        // 4b99b4: the swell's pitch / roll this frame
extern int g_sidesFiring;                     // 4b99b8: a bit per side with a cannonball in flight
extern int g_chaseCameraTurnRate;             // 4b99bc
extern int g_chaseCameraHeading;              // 4b99c0
extern int g_battleCloudY;                    // 4b99c8
extern int g_battleCloudX;                    // 4b99cc
extern float g_sinkingSmokeTimes[BATTLE_SIDES][BATTLE_MODEL_SLOTS];  // 4ba658: seconds
extern int g_unkBattleHandicap;               // 4be9a8: nonzero turns the easy level's extra damage off
extern float g_lastHitSoundTime;              // 4c73bc: seconds, scaled clock
extern float g_lastSailHitSoundTime;          // 4c73c0
extern int g_hullDamageBeforeHit[BATTLE_SIDES][BATTLE_MODEL_SLOTS];  // 4c73cc
extern CannonBallSound g_cannonBallSounds[BATTLE_SIDES][BATTLE_MODEL_SLOTS][CANNONBALLS_PER_SHIP];  // 4c7408
extern int g_battleFrame;                     // 4ca9fc: a random start, one more each unpaused frame
extern int g_battleEndCode;                   // 4caaa0: eBattleEndCode
extern int g_battleWindFromHeading;           // 325800: the wind of the last unpaused frame
extern char g_bChaseCameraLight;              // 3257f4
extern int g_sinkingShipType;                 // 3257f8: -1 for none
extern int g_muzzleFlashOffset;               // 325848
extern NiPoint3 g_battleSidePositions[BATTLE_SIDES];  // 4e8f10: each side's first ship, for its sounds
extern SceneModelPtr g_cannonBallModels[BATTLE_SIDES][BATTLE_MODEL_SLOTS][CANNONBALLS_PER_SHIP];  // 4e64e0
extern SceneModelPtr g_battleSmokeModels[BATTLE_SIDES][BATTLE_MODEL_SLOTS][BURNING_SMOKE_LEVELS];  // 4e6660
extern SceneModelPtr g_sinkingSmokeModel;     // 4e6690
extern SceneModelPtr g_battleHullModels[BATTLE_SIDES][BATTLE_MODEL_SLOTS];  // 4e6694: g_shipTypeModels clones
extern SceneModelPtr g_battleDeckModels[BATTLE_SIDES][BATTLE_MODEL_SLOTS];  // 4e66a4: g_shipBattleModels clones
extern SceneModelPtr g_blowoutModels[BLOWOUT_EFFECTS];                     // 4e66b4

// For game/GameTypes.h (after consolidation): eBattleShipFlags 2 is "in the battle" (cleared when the ship has
// sunk), 8 "sinking" (the sinking animation has started); battleShip.field_50 is two shorts: the low one counts the
// frames the ship has burnt, the high one (+0x52) the frames until a sail change is done (field_54 is the change's
// length); field_56 / field_58 are the times (ms) into the hull's animations 1 (wrecked) and 2 (sinking); field_30 is
// the list the ship heels to and field_34 the list shown (16 times finer, one step a frame); field_38 the heading
// the player steers to; field_6C the time into the hull's animation 0 (the sails' trim). shipType.field_1C..24 are
// the half extents and field_28..30 the centre of the hull's collision box. Until then the halves of field_50 are
// reached through these:
enum {
    BSF_InBattle = 2,
    BSF_Sinking = 8,
};
inline short& BattleShipBurnFrames(battleShip& ship)
{
    return reinterpret_cast<short*>(&ship.field_50)[0];
}
inline short& BattleShipSailChange(battleShip& ship)
{
    return reinterpret_cast<short*>(&ship.field_50)[1];
}

// For audio/AudioEmitters.h (in progress elsewhere; these replace its FUN_004a5740, FUN_004a60e0, FUN_004a6680):
// a5740: the player's ship's sounds for the frame (speed, the hull model); a60e0: the sounds of a hit on the hull of
// battle ship (side, slot), which plays the fire when the hull damage has crossed 25 (side in ECX, slot in EAX);
// a6680: the sound set of a ship type (in EAX).
void FUN_004a5740(int speed, SceneModel* playerHull);
void FUN_004a60e0(SceneModel* hitHull, SceneModel* playerHull, int side, int slot);
int FUN_004a6680(int shipType);

// For game/GameGlobals.h (after consolidation): g_unkSpecialistChanceScale (4b99a0, game/CityQueries.cpp) is
// g_crewRescued; g_pUnkInputDevice (3268dc) is render/TimedEffects.h's g_timedEffects.

// Runs a sea battle until it ends: forReal 0 is the simulator (Pirates!! Ship Battle Simulator), which asks for a
// difficulty, sets up a duel of two ships and offers to play again. Returns 1 when the simulator's difficulty
// question is cancelled, 0 when the battle ended in a boarding, else g_battleEndCode.
int DoShipBattleCore(int forReal);

#endif
