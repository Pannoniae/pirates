// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_RENDERER_H
#define RENDER_RENDERER_H

#include <NiCamera.h>
#include <NiColor.h>
#include <NiDX9Renderer.h>
#include <d3d9.h>
#include <NiMain.h>

#include "game/GameTypes.h"

class FEntity;
class NiNode;
struct D3DXMATRIX;

// The game's camera (its vtable keeps NiCamera's type record): fieldOfView in degrees, a 4:3 frustum, near 1 and
// far 10000.
class GameCamera : public NiCamera {
public:
    explicit GameCamera(float fieldOfView);

    unsigned char m_unkFields[0x44];  // after NiCamera's 0x1f4 bytes; 0x238 in all
};

// A model drawn with a camera of its own that turns with another camera (the reflected sky box, render/Sky's
// dome). FEntity loads and holds the model.
class SkyBox {
public:
    // With fixedHeight the camera sits at (0, 0, height), else at the origin.
    SkyBox(const char* path, NiCamera* viewCamera, float scale, float height, bool fixedHeight);
    ~SkyBox();

    void Render();

    NiCameraPtr m_spCamera;
    NiCamera* m_pViewCamera;
    float m_scale;
    float m_height;
    bool m_bFixedHeight;
    FEntity* m_pEntity;
};

int FUN_004ff450(unsigned int a1);  // __thiscall
// The camera's field of view in degrees, across the diagonal of its frustum.
float GetCameraFov(NiCamera* camera);
// fov in degrees.
void SetCameraFov(NiCamera* camera, float fov, float aspect);
// Sets the camera's near and far planes (game/ShipSpawn's reading of the call).
void FUN_004ff590(NiCamera* camera, float nearPlane, float farPlane);
int FUN_004ff5f0(float a1);  // __stdcall
int FUN_004ff650(float a1, float a2);
int FUN_004ff6b0(NiCamera* camera, float a2);
// Points the camera at the target (game/CityEconomy's reading).
int FUN_004ff810(NiCamera* camera, const NiPoint3& target);
// Where the camera's view direction meets sea level (z = 0).
NiPoint3 GetCameraSeaPoint(NiCamera* camera);
void GetCameraViewMatrix(NiCamera* camera, D3DXMATRIX* view);
void GetCameraProjectionMatrix(NiCamera* camera, D3DXMATRIX* projection);
int FUN_004ffa00();
bool OutputFAxisRemarksF(char* psFormat, ...);
int FUN_004ffac0(char* Str2, int a2);  // __stdcall
// Walks the source textures. The input layer's debug keys call it as (true, NULL, NULL) for Ctrl+C and as
// (false, &count, &bytes) for the "Tex used = count : bytes" line.
void FUN_004ffbc0(bool a1, unsigned int* count, unsigned int* bytes);
char FUN_004ffd80();
char FUN_004ffe50();
// Releases the renderer and the engine.
void DestroyRenderer();
int FUN_004fffb0();
int FUN_00500060(void* a1, char a2);  // __thiscall
// Makes the Direct3D 9 renderer for the window (or adopts renderer when it is not NULL); 0 when it succeeds.
int CreateRenderer(NiRenderer* renderer, bool fullscreen, HWND hWnd, int width, int height, bool unk);
extern NiDX9RendererPtr g_spRenderer;  // 4ea08c (the database's kRendererPtr)
int FUN_005002b0(void* a1, char a2);  // __thiscall
// The renderer's Direct3D device, NULL before the renderer exists.
LPDIRECT3DDEVICE9 GetD3DDevice();
bool GetSupportedShaderVersions(unsigned int* pVertexShaderVersion, unsigned int* pPixelShaderVersion);
bool AreShadersSupported();
int FUN_00500460();
// Loads a shader library (.nl9) from libDir for the effect files in fxDir.
bool LoadShaderLibrary(const char* libDir, const char* fxDir, const char* libName);
NiNode* FUN_00500600(const char* path);
char FUN_005006e0();
char FUN_00500730();
int FUN_005007e0();
NiTexture* LoadTexture(const char* path, int unkFlags);
// Sets g_backgroundColor and hands it to the renderer as the colour the frame is cleared to.
void SetBackgroundColor(NiColor color);
extern NiColor g_backgroundColor;  // 4cade0
void SetGamma(float gamma);
int FUN_005009f0(int a1);
char FUN_00500b10();
int FUN_00500b50();
int FUN_00500ba0(void* a1, char a2);  // __thiscall
unsigned int FUN_00500bf0();
char FUN_00500c60();
char FUN_00500f70();
// The first object under root (itself, its properties, extra data and children, depth first) of the type.
NiObject* FindObjectOfType(NiObject* root, const NiRTTI* type);
char FUN_005012b0();
char FUN_00501370();
char FUN_00501490();
char FUN_005015e0();
unsigned int FUN_005016d0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7);
char FUN_005017e0();
char FUN_00501b40();
int FUN_00501cc0(int a1, char* Str, size_t MaxCount);
int FUN_00501d90(int a1, char* Str, size_t MaxCount, int a4);
unsigned int FUN_00501e50(NiAVObject* object);
// TODO(handoff): remove when game/CityEconomy.cpp is updated
inline unsigned int FUN_00501e50(unsigned int a1) { return FUN_00501e50(reinterpret_cast<NiAVObject*>(a1)); }
unsigned int FUN_00501f40(NiAVObject* object, unsigned int a2);
char FUN_00502080();
int FUN_005021b0(void* a1, char a2);  // __thiscall
char FUN_005021e0();
char FUN_00502220(NiTexturingProperty* property, int a2);

#endif
