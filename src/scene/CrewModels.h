// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef SCENE_CREWMODELS_H
#define SCENE_CREWMODELS_H

#include "game/GameGlobals.h"
#include "game/GameTypes.h"

class NiNode;
class SceneModel;

unsigned int FUN_004813f0(unsigned int a1);
// A new crewman model of a kind (a switch over 0..10; the treasure dig asks for kind 7, index 0..4) under the parent
// node. Duel asks for kind 0 (the boarding crews: index 0 the player's with nation -1, 1 the enemy's with his nation)
// and gets the texture variants the model was given back in the three ints (Duel's reading: "crew_2a" 1 or 2,
// "crew_6a" 1, "crew_6b" 1; 0 for none).
SceneModel* FUN_00481560(int kind, int index, unsigned int seed, int* crew2aVariant, int* crew6aVariant,
                         int* crew6bVariant, int nation, NiNode* parent);
int FUN_004820e0(int a1);  // __fastcall
// CreateCrewModel's kind 0: the governor of the city (gov_<nation letter><1..3>_govm.kfm, the variant by city
// index), dressed for the nation; a3 is not read that Dance shows.
SceneModel* FUN_00482200(int cityIndex, int nation, int a3);
int FUN_004823f0(unsigned int a1);  // __thiscall
int FUN_00482560(int cityIndex, int nation);
// CreateCrewModel's kind 7: the governor's butler, dressed for the nation.
SceneModel* FUN_004826a0(int nation);
int FUN_00482830(unsigned int Seed, int a2);
// A crew model of a kind (a switch over 0..7; Duel's tavern asks for kind 2) for the nation, or for the city's
// nation when city is not -1.
SceneModel* CreateCrewModel(int nation, int kind, int city);

enum {
    CREW_MODEL_GOVERNOR = 0,
    CREW_MODEL_BUTLER = 7,
    CREW_MODEL_KINDS = 8,
};
// By CreateCrewModel's kind: whether it has a pirate (NAT_Pirate) model; the others stop at the Dutch one.
extern bool g_bCrewModelHasPirateNation[CREW_MODEL_KINDS];  // 325fd8

// The nation whose model of the kind the city's people wear: the city's (none for city -1), clamped to the nations
// the kind has models for. Inline in the original.
inline int GetCrewModelNation(int kind, int city)
{
    int nation = city == -1 ? -1 : g_cityStats[city].nation;
    if (g_bCrewModelHasPirateNation[kind]) {
        if (nation < NAT_Spanish) {
            nation = NAT_Spanish;
        } else if (nation > NAT_Pirate) {
            nation = NAT_Pirate;
        }
    } else {
        if (nation < NAT_Spanish) {
            nation = NAT_Spanish;
        } else if (nation > NAT_Dutch) {
            nation = NAT_Dutch;
        }
    }
    return nation;
}

#endif
