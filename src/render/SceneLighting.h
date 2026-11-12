// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_SCENELIGHTING_H
#define RENDER_SCENELIGHTING_H

#include <NiCamera.h>
#include <NiColor.h>

#include "game/GameTypes.h"

class NiCamera;
class NiNode;
class SceneModel;

// The scene's camera and nodes (names from game/CityEconomy.cpp, which declares them locally; move them to
// game/GameGlobals.h after the consolidation).
extern NiCamera* g_pCamera;         // 4e9fd8
extern NiNode* g_pUnkWaterArg;      // 4e9fe8
extern NiNode* g_pUnkWorldRoot;     // 4e9fec
extern NiNode* g_pUnkSceneNode2;    // 4e9ffc
extern NiNode* g_pUnkSceneNode3;    // 4ea000

char FUN_004ace40();
// The installed DirectX version (0x90003 for 9.0c).
void GetDirectXVersion(DWORD* version);
// Puts the camera at (x, y, z), turned by the three angles (heading units) about the Y, Z and X axes in that order,
// with the field of view; each part only when it changed since the last call.
void FUN_004ad0c0(int x, int y, int z, int angleY, int angleZ, int angleX, int fov);
// The same arguments; how it differs from FUN_004ad0c0 is not read yet.
void FUN_004ad3d0(int x, int y, int z, int angleY, int angleZ, int angleX, int fov);
unsigned int FUN_004ad6f0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5);
// The colour of the fog property on the scene's water root (g_pUnkWaterArg).
void SetFogColor(NiColor colour);
int FUN_004ad760();
int FUN_004ad790(unsigned int a1);  // __thiscall
int FUN_004ad7f0();
int FUN_004ad820();
char FUN_004ad8f0();
unsigned int FUN_004adb00(unsigned int a1);
unsigned int FUN_004adb60(unsigned int a1);
int FUN_004adc20(unsigned int a1);  // __thiscall
void FUN_004add70(int a1);
unsigned int FUN_004ae0d0(const NiColor* a1, const NiColor* a2);  // two colours
int FUN_004ae210();
unsigned int FUN_004ae320(unsigned int a1);
// Makes the camera the current camera (g_pCamera), keeping the current one on the camera stack for PopCamera.
void PushCamera(NiCameraPtr camera);
// Makes the camera on top of the camera stack the current camera (g_pCamera) again.
void PopCamera();
// Makes the model's camera of that name the current camera.
void FUN_004ae5b0(SceneModel* model, const char* cameraName);
char FUN_004ae640();

#endif
