// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef BATTLE_BATTLECANNON_H
#define BATTLE_BATTLECANNON_H

#include "game/GameTypes.h"

class SceneModel;

// Moves the battle ship (side, slot) for a frame; a3 0 at the battle loop's call.
void FUN_00477500(int side, int slot, char a3);
int FireCannon(int side, int shipOnSide, int unkX, int unkY);
void FUN_00478410(int a1, int a2);
// Shows as many of the model's "D_Crew_" crewmen as a quarter of the crew, up to a number by hull kind; none at the
// lowest object detail.
void ShowCrewOnDeck(SceneModel* model, int crewCount, int shipType);
// The enemy ship (side, slot)'s turn: -1 when it has given up the battle, -2 when it has got away.
int FUN_00478730(int side, int slot);

#endif
