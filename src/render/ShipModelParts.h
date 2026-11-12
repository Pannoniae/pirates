// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_SHIPMODELPARTS_H
#define RENDER_SHIPMODELPARTS_H

class NiNode;

#include "game/GameTypes.h"

class NiAVObject;
class NiPoint3;
class SceneModel;

// A textured quad in the scene: four corners, their texture coordinates in thousandths and their ARGB colours.
void FUN_004be9c0(void* material, int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2, int x3,
                  int y3, int z3, int u0, int v0, int u1, int v1, int u2, int v2, int u3, int v3, unsigned int colour0,
                  unsigned int colour1, unsigned int colour2, unsigned int colour3);
// Turns each of the model's lights on when its extra data puts it in the light set (0: every light), off otherwise.
void FUN_004bed70(SceneModel* model, int lightSet);
char FUN_004befa0();
// The model in ECX in the original; the battle calls it with 0 on a sinking ship's hull.
void FUN_004bf070(SceneModel* model, int a2);
unsigned int FUN_004bf130(unsigned int a1);  // __stdcall
unsigned int FUN_004bf320(unsigned int a1);  // __stdcall
int FUN_004bf420(unsigned int a1);  // __thiscall
int FUN_004bf440();
unsigned int FUN_004bf530(unsigned int a1, unsigned int a2);
unsigned int FUN_004bf5e0(unsigned int a1, unsigned int a2);
char FUN_004bf690();
// Works on the object's texturing property; the prison passes "player_head_yng.dds" and "Player_head_<age>_rags.dds"
// (the player in rags).
void FUN_004bf760(NiAVObject* object, int a2, const char* oldTexture, const char* newTexture);
unsigned int FUN_004bf8c0(unsigned int a1, unsigned int a2);
unsigned int FUN_004bf940(unsigned int a1, unsigned int a2);
unsigned int FUN_004bf9c0(unsigned int a1, unsigned int a2);
unsigned int FUN_004bfaf0(unsigned int a1);
char FUN_004bfbf0();
char FUN_004bfce0();
int FUN_004bfdd0(int a1, float a2, float a3);
char FUN_004bfef0();
char FUN_004c0120();
unsigned int FUN_004c0240(unsigned int a1, unsigned int a2);
unsigned int FUN_004c03c0(unsigned int a1, char a2);
char FUN_004c0480();
double FUN_004c0570(unsigned int a1);
unsigned int FUN_004c0680(unsigned int a1);
int FUN_004c0740(int a1, int a2, float a3);
unsigned int FUN_004c08b0(unsigned int a1);  // __stdcall
int FUN_004c0940(unsigned int a1);  // __thiscall
unsigned int FUN_004c0980(char a1, char a2);  // __stdcall
unsigned int FUN_004c0a40(unsigned int a1);  // __stdcall
unsigned int FUN_004c0b10(unsigned int a1, unsigned int a2, unsigned int a3);  // __stdcall
// Plays the effect model at the model's "dummy_<name>_NN" nodes for durationMs, at a size and a rate in percent
// (model in EAX, name in ECX, effect in EDX in the original).
void FUN_004c0be0(SceneModel* model, const char* dummyName, SceneModel* effect, int durationMs, int size,
                  int ratePercent);
char FUN_004c0c60();
// Loads the .nif file and attaches it under the model's node of that name; true when it was attached.
bool AttachNifAtNode(SceneModel* model, const char* nodeName, const char* path, int a4);
char FUN_004c0d40();
char FUN_004c0e60();
// The position of the model's node of that name (all zero when there is none, as far as u053 reads it).
int FUN_004c1000(SceneModel* model, const char* nodeName, NiPoint3* position);
// Attaches the effect model at each of the model's "dummy_<name>_NN" nodes (NN from 01, while they exist).
void* FUN_004c1080(SceneModel* model, const char* dummyName, SceneModel* effect, int a4, int a5);
// Takes the effect model off each of the model's "dummy_<name>_NN" nodes again.
void FUN_004c1150(SceneModel* model, const char* dummyName, SceneModel* effect);
// The instance of the effect model at the model's "dummy_<name>_NN" node (NN = index), NULL when there is none.
void* FUN_004c1210(const char* dummyName, int index, SceneModel* effect, SceneModel* model);
// TODO(handoff): remove when town/TownGossip.cpp's effect templates (g_fxLanternTemplate, g_fxCandleTemplate) are typed
inline void* FUN_004c1210(const char* dummyName, int index, void* effect, SceneModel* model) { return FUN_004c1210(dummyName, index, static_cast<SceneModel*>(effect), model); }
// Sets the state of the effect attached at each of the model's "dummy_<name>_NN" nodes.
void* FUN_004c12a0(SceneModel* model, const char* dummyName, SceneModel* effect, int state);
// Gives the model a collision box (NiBoxBV) of the half extents (halved again in place) about the centre (extents
// in EAX, centre in EBX in the original).
void FUN_004c1360(SceneModel* model, char a2, char a3, NiPoint3* extents, const NiPoint3* centre);

// The scene's lights affect the node / no longer (the node in EBX, the scene id in ESI / EDI).
int FUN_004beee0(NiNode* node, int sceneId);
int FUN_004bef50(NiNode* node, int sceneId);

#endif
