// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef BATTLE_BATTLESETUP_H
#define BATTLE_BATTLESETUP_H

#include "game/GameTypes.h"

int CreateBattleShipsAndDoBattle(int shipIndex);
void FUN_00480a80();
// Called as the battle ends or restarts (sets the "fWaterTexScale" shader constant back, ...).
void FUN_00480cd0();
// How opaque a sinking ship of the type is (percent) sinkTimeMs into its sinking animation.
int FUN_00480f90(int shipType, int sinkTimeMs);
// The two world lights (render/SceneLighting's scene lights 4c97c0 / 4c97c4) off and detached from the world's
// water node, or on and attached.
void TurnOffWorldLights();
void TurnOnWorldLights();

// Whether the world lights are on (true at start), and the states saved by the scenes that turned them off.
const int WORLD_LIGHTS_STACK_SIZE = 12;
extern bool g_bWorldLightsOn;                                   // 325d98
extern bool g_worldLightsStack[WORLD_LIGHTS_STACK_SIZE];        // 326814
extern int g_worldLightsDepth;                                  // 326820

// A scene with lights of its own turns the world lights off for its time, and back to how they were after.
inline void PushWorldLightsOff()
{
    bool on = g_bWorldLightsOn;
    g_worldLightsStack[g_worldLightsDepth++] = on;
    if (on) {
        TurnOffWorldLights();
    }
    g_bWorldLightsOn = false;
}

// A screen drawn over the world with its lights (quest/VillainQuests' summary) turns them on for its time.
inline void PushWorldLightsOn()
{
    bool on = g_bWorldLightsOn;
    g_worldLightsStack[g_worldLightsDepth++] = on;
    if (on != true) {
        TurnOnWorldLights();
    }
    g_bWorldLightsOn = true;
}

inline void PopWorldLights()
{
    bool on = g_worldLightsStack[--g_worldLightsDepth];
    if (on != g_bWorldLightsOn) {
        if (on) {
            TurnOnWorldLights();
        } else {
            TurnOffWorldLights();
        }
    }
    g_bWorldLightsOn = on;
}
// PopWorldLights out of line, with g_bUnkSceneLightsAttached set after it.
void RestoreWorldLights();
int FUN_004811d0();
int FUN_00481280();

#endif
