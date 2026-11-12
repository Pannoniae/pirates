// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_SHIPMODELSETUP_H
#define RENDER_SHIPMODELSETUP_H

#include <NiPoint3.h>

#include "game/GameTypes.h"

class SceneModel;

char FUN_004bc450();
unsigned int FUN_004bc5c0(unsigned int a1);  // __stdcall
// bc740 SceneModel::SetCopperPlating, bc790 SceneModel::SetCottonSails, bc950 SceneModel::FUN_004bc950,
// bca60 SceneModel::SetSailDamage, bcac0 SceneModel::SetHullDamage, bcb60 SceneModel::SetSailSpread,
// bcd00 SceneModel::SetUnk4c: members (render/EffectManager.h).
// The ship model's flag: the nation's (g_nationCodes), or (a3) the pirate flag; a4 is set for the player's ships.
void FUN_004bc7e0(SceneModel* model, const char* nationCode, char a3, char a4);
unsigned int FUN_004bc990(unsigned int a1);  // __stdcall
// Called with a nation code ("spa", "pir", ...) on a crewman model.
unsigned int FUN_004bc9c0(SceneModel* model, const char* nationCode);
unsigned int FUN_004bc9f0(unsigned int a1);  // __stdcall
unsigned int FUN_004bca20(unsigned int a1);  // __stdcall
char FUN_004bcb20();
// bcc10 is SceneModel::FUN_004bcc10 (render/EffectManager.h).
// bcd30 is SceneModel::SetZRotation (render/EffectManager.h).
// Dresses a character model as the player: the outfit of the rank (PC_<outfit>_<nation letter>.dds) and the head of
// the age (g_player.aging).
eRank DressPlayerModel(SceneModel* model, eRank rank, eNation nation, int aging);
int FUN_004bd520();
char FUN_004bd600();
unsigned int FUN_004bd640(unsigned int a1);  // __stdcall
// Points the model's light (and its parts' lights) along the direction, unitized; the sneak game turns its
// characters' lights with the shadows (u063).
void SetModelLightDirection(SceneModel* model, NiPoint3 direction);
int FUN_004bd7a0(float a1);  // __stdcall
unsigned int FUN_004bd880(unsigned int a1);  // __stdcall
char FUN_004bd940();
unsigned int FUN_004bdaa0(unsigned int ppssStr);  // __stdcall
int FUN_004bdb30(unsigned int a1, unsigned int a2);  // __fastcall
unsigned int FUN_004bdbc0(unsigned int a1);  // __stdcall
char FUN_004bdc40();
unsigned int FUN_004bdd90(unsigned int a1, unsigned int a2);  // __stdcall
unsigned int FUN_004bde20(unsigned int a1);  // __stdcall
char FUN_004bdf20();
int FUN_004bdfc0();
unsigned int FUN_004be0c0(unsigned int a1);  // __stdcall
// Writes the model's .kfm settings to the Object3D remarks ("ModelPath = %s", "ModelRoot = %s", ...).
void FUN_004be140(SceneModel* model, int a2);
unsigned int FUN_004be3f0(unsigned int a1, char* Str1, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, char a8, unsigned int a9, unsigned int a10, unsigned int a11, unsigned int a12);  // __stdcall

#endif
