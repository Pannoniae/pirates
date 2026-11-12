// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef RENDER_HUDDRAW_H
#define RENDER_HUDDRAW_H

#include <NiNode.h>
#include <NiTStringMap.h>
#include <NiTexture.h>

#include "game/GameTypes.h"
#include "ui/FFont.h"

class SceneModel;

// A text font; WorldLabelManager is the default one.
class Font {
public:
    unsigned char m_unk00[0x10];
    float m_scale;  // what text is drawn at is multiplied by this; 1 normally
};

// A text DrawWorldText / DrawHudText drew, kept for the next frame (0x14 bytes), by its text and drawing arguments
// ("%s,%08x,%d,%d,%d"). Drawing it again sets used; PurgeTextCache deletes the entries not used since its last call.
struct TextCacheEntry {
    FFontText* text;
    int unk04;
    bool used;
    int unk0C;
    short unk10;
};
extern NiTStringPointerMap<TextCacheEntry*> g_textCache;  // 326bb4

int FUN_004ae700(unsigned int a1, unsigned int a2);  // __fastcall
int FUN_004ae720();
char FUN_004ae740();
bool FUN_004ae7d0(int xPosMed, int yPosMed, int a3, int* a4, int* a5);
bool FUN_004ae850(int a1, int* a2, int* a3, int xPosMed, int yPosMed, int distMed);
// The world position under the screen position (the battle passes the click); false when there is none.
bool FUN_004ae900(int screenX, int screenY, int* worldX, int* worldY);
int FUN_004aea30();
int FUN_004aeb20(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5);
int DrawWorldText(const char* text, unsigned int colour, int x, int y, int height, int unk4, int tilt, int camera,
                  int fade, int unk8, void* labelManager);
// The width of the text in the font (0: the default font) at the size in g_unkDisplayedMessage, in screen units.
double MeasureTextScaled(void* font, const char* text);
// The height of a line of text in the font (the default font for NULL) at the current text scale.
float GetHudTextHeight(void* font, const char* text);
// kHudQuad with the texture loaded by name.
void DrawHudImage(const char* name, int u, int v, int srcWidth, int srcHeight, int x, int y, int width, int height,
                  unsigned int colour, int flags);
// Draws the (srcWidth x srcHeight) part at (u, v) of the texture into the screen rectangle (x, y, width, height).
void kHudQuad(NiTexture* texture, int u, int v, int srcWidth, int srcHeight, int x, int y, int width, int height,
              unsigned int colour, int flags);
// TODO(handoff): remove when game/EventLog.cpp is updated
inline unsigned int kHudQuad(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8, unsigned int a9, unsigned int a10, unsigned int a11) { kHudQuad(reinterpret_cast<NiTexture*>(a1), a2, a3, a4, a5, a6, a7, a8, a9, a10, a11); return 0; }
char FUN_004af5f0();
// A character model (looks for the "PC_rank:0" node) loaded under the parent node; the arguments after the path are
// SceneModel's.
SceneModel* FUN_004af680(NiNodePtr parent, const char* path, int x, int y, int width, int height, unsigned int colour,
                         int a8, int u0, int v0, int u1, int v1);
// Puts the player's flag, colour and sail emblem textures on the ship model.
void RefreshPlayerSkin(SceneModel* model);
char FUN_004af8c0();
void FUN_004af990(int a1);
int FUN_004afaa0();  // takes nothing (game/CityEconomy's reading)
unsigned int FUN_004afae0(unsigned int a1);
unsigned int FUN_004afb90(NiAVObject* object);
void FUN_004afd20(NiAVObject* object);
unsigned int FUN_004afdb0(unsigned int a1);
int FUN_004afe00();
// The cinematic bars: a black quad the width of the screen and an eighth of its height.
SceneModel* CreateLetterbox();
// Draws the bars at the top and the bottom of the screen.
void DrawLetterbox(SceneModel* bars);
// The text over the bottom bar of the letterbox, in the default font; g_unkDisplayedMessage scales its width.
void DrawLetterboxCaption(const char* text);
char EnumerateCustom();
char FUN_004b04e0();
// Sets the Num Lock key's state (the keyboard state on Windows 9x, a key press otherwise).
void SetNumLock(bool on);
// TODO(handoff): remove when input/Input.cpp is updated
inline unsigned int FUN_004b0560(char a1) {
    SetNumLock(a1 != 0);
    return 0;
}
int FUN_004b0620(void* a1, char a2);  // __thiscall
char FUN_004b0650();
// DrawHudText's align.
enum eHudTextAlign {
    HUD_ALIGN_LEFT = 1,
    HUD_ALIGN_RIGHT = 2,
    HUD_ALIGN_CENTRED = 4,
};

// Text at (x, y) in screen units in the font (0: the default font); size in percent; align 1 left, 2 right,
// 4 centred.
void DrawHudText(void* font, const char* text, int x, int y, int size, unsigned int colour, int align, int a8, int a9);
// TODO(handoff): remove when game/CityEconomy.cpp, game/EventLog.cpp, game/ShipSpawn.cpp, town/TownGossip.cpp are
// updated
inline void DrawHudText(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9) { DrawHudText(reinterpret_cast<void*>(a1), reinterpret_cast<const char*>(a2), a3, a4, a5, a6, a7, a8, a9); }
unsigned int FUN_004b0a90(unsigned int a1, unsigned int a2);
char FUN_004b0b20();
void FUN_004b0b90(unsigned int a1, int a2);
unsigned int FUN_004b0df0(void** a1);  // __stdcall
char FUN_004b0ea0();
char FUN_004b0f10();
int FUN_004b0f60(void* a1, char a2);  // __thiscall
char FUN_004b0fa0();
int FUN_004b0ff0(void* a1, char a2);  // __thiscall
int FUN_004b1030(void* a1, char a2);  // __thiscall
char FUN_004b1050();
unsigned int FUN_004b1130(void** a1, unsigned int a2);  // __stdcall
char FUN_004b1200();
char FUN_004b1250();
unsigned int FUN_004b1260(unsigned int a1);  // __stdcall
char FUN_004b12c0();
char FUN_004b12d0();

#endif
