#ifndef RENDER_WIDESCREEN_H
#define RENDER_WIDESCREEN_H

// Widescreen (the modern build only): the 3D cameras at the back buffer's own shape, and the game's two 4:3 interface
// spaces (the HUD's g_interfaceWidth x g_interfaceHeight, 640 x 480, and the widgets' 1024 x 768) fitted into it.
//
// The interface rectangle is the largest 4:3 rectangle centred in the back buffer: as high as the screen and
// pillarboxed on a wider one, as wide as the screen and letterboxed on a narrower one (5:4). The 3D cameras keep the
// 4:3 frustum's height and widen on a wider screen (Hor+), and keep its width on a narrower one, so the 4:3 picture is
// always all there. On a 4:3 back buffer every function here gives the original's numbers exactly.
//
// The back buffer is g_windowWidth x g_windowHeight (the resolution setting). Mouse points here are back-buffer pixels:
// a client area of another size (a borderless window covering the monitor) is scaled to them before the game sees the
// message (platform/WinMain.cpp PiratesApp::HandleMessage).

#ifdef PIRATES_MODERN

#include <windows.h>

// The widest a scene seen through a model's own camera (the tavern, the governor, the cutscenes: authored sets) is
// shown; past it the screen is black, so the edges of the set do not show. 4:3 until the sets have been looked at on a
// wide screen.
const float SET_SCENE_ASPECT_CAP = 4.0f / 3.0f;

// The back buffer's width / height; exactly STANDARD_ASPECT at every 4:3 size.
float GetScreenAspect();
// Whether the back buffer is exactly 4:3, where the original's numbers are kept bit for bit.
bool IsStandardAspectScreen();

// The interface rectangle in back-buffer pixels: min(W, 4H/3) x min(H, 3W/4), centred.
int GetInterfacePixelWidth();
int GetInterfacePixelHeight();
int GetInterfacePixelLeft();
int GetInterfacePixelTop();

// The half extents of an interface camera's frustum whose 4:3 interface plane spans +-0.5 x +-0.375 of it: the
// original's 0.5 x 0.375 at 4:3, 0.375 * W / H x 0.375 on a wider screen, 0.5 x 0.5 * H / W on a narrower one.
void GetInterfaceFrustum(float* halfWidth, float* halfHeight);

// The whole screen in HUD units: (0, 0, g_interfaceWidth, g_interfaceHeight) at 4:3, starting left of (or above) the
// HUD's origin on another shape, rounded outwards. For what has to cover the screen: fades, flashes, frame captures.
void GetHudScreenRect(int* x, int* y, int* width, int* height);
// A point of the back buffer given as fractions of its width and height (fy from the top), in HUD units.
void ScreenFractionToHud(float fx, float fy, int* hudX, int* hudY);
// A HUD point in back-buffer pixels.
void HudToPixel(int hudX, int hudY, int* pixelX, int* pixelY);

// A mouse point moved to where the original's interface code expects it: in pixels of a back buffer that the 4:3
// interface fills, so that x * g_interfaceWidth / g_windowWidth (and the widgets' x * 1024 / W) is the HUD point under
// the cursor. Not clamped: beside the interface the point is outside 0..W-1, as the HUD point is outside 0..640 (the
// world is still there to pick).
void MapMouseToInterfacePixels(int* x, int* y);
// A mouse point as the HUD point under it (g_cursorX's units), in one step so that it is truncated once, as vanilla's
// x * 640 / W is. Not clamped, as above.
void MapMouseToHud(int x, int y, int* hudX, int* hudY);
// A mouse message's lParam (a client-area point in back-buffer pixels) mapped as MapMouseToInterfacePixels and
// clamped to the back buffer.
LPARAM MapMouseLParam(LPARAM lParam);

// The aspect cap of the scene seen through the camera at this depth of the camera stack (0: none). PushCamera clears
// it, PushModelCamera sets SET_SCENE_ASPECT_CAP.
void SetSceneAspectCap(int cameraDepth, float cap);
// This frame shows a 4:3 painting (a title, a menu backdrop) over the whole interface: everything outside the interface
// rectangle is black. Asked for every frame the painting is drawn.
void PillarboxFrame();
// After the frame's scene, before Present: blacks out the screen outside the current scene's aspect cap and, when the
// frame was pillarboxed, outside the interface rectangle.
void DrawAspectBars();
// With the frame's HUD nodes: the pillarbox is asked for again by the next frame's paintings.
void ClearPillarbox();

#endif

#endif
