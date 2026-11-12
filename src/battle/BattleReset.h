// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef BATTLE_BATTLERESET_H
#define BATTLE_BATTLERESET_H

#include <NiTArray.h>

#include "core/String.h"
#include "game/GameTypes.h"

class SceneModel;

// Opens the text asset and reads its lines into lines (core/TextFile ReadTextLines); returns what that returns.
unsigned int ReadTextAssetLines(NiTArray<String>* lines, const char* path, bool unescape);
int FUN_0045a0b0();
int FUN_0045a100(void* a1, char a2);  // __thiscall
// Whether the ship's captain is a named one (a villain, or a top pirate 1..9); never for the player's fleet.
int FUN_0045a120(int shipIndex);
int FUN_0045a160();
// Called each frame with a ship's placed model (it reads the model's "Dummy_bowfroth" node).
void FUN_0045a7c0(SceneModel* shipModel, int shipIndex);
// The ship's wake (g_shipWakes[shipIndex]) behind the model; a2 = 0 lets an existing wake fade.
char UpdateShipWake(SceneModel* model, int a2, int shipIndex, int timeMs);
// The model of the ship-type slot (type % 9) held for the ship; with assign set, a free one is given to it.
SceneModel* GetShipModel(int shipType, int shipIndex, int assign);
void UnkResetDataBeforeShipBattle();
int FUN_0045ac90(int a1, int xPosMed1, int yPosMed1, int xPosMed2, int yPosMed2, int a6, short a7, short a8, bool a9);  // __thiscall
char FUN_0045ae30();

#endif
