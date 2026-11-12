// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef UI_FFONT_H
#define UI_FFONT_H

#include <NiObject.h>

#include "game/GameTypes.h"

// A bitmap font (.fnt). Every font is on a list (4cad20, linked at +0x60) from its construction to its
// destruction. Only what its callers have needed so far.
class FFont {
public:
    FFont();
    ~FFont();

    unsigned char m_unk00[0x64];
    void* m_unk64;  // from g_pUnkFontSource->Unk1(2, 0) after loading
};
typedef char _check_size_FFont[sizeof(FFont) == 0x68 ? 1 : -1];

// A text drawn in an FFont (FUN_00508e20 makes it). Only what PurgeTextCache needs.
class FFontText {
public:
    ~FFontText() {
        m_spUnk38 = NULL;
        m_spUnk34 = NULL;
    }

    unsigned char m_unk00[0x34];
    NiObjectPtr m_spUnk34;
    NiObjectPtr m_spUnk38;
};

// The object at 327b28 (vtable 6c228c, no class name in the image); its constructor registers it there.
class UnkFontSource {
public:
    virtual ~UnkFontSource();
    virtual void* Unk1(int a1, int a2);
};
extern UnkFontSource* g_pUnkFontSource;  // 327b28

char FUN_005082d0();
unsigned int FUN_00508340(unsigned int a1);  // __stdcall
char FUN_00508360();
// Loads the .fnt file into the font.
int FUN_00508670(FFont* font, const char* path);  // __stdcall
int FUN_00508e20(int a1, int a2, int a3, int a4, int a5, int a6, float a7, float a8, float a9, float a10);  // __stdcall
int FUN_00508f20(int a1, int a2, int a3, int a4, int a5, int a6, int a7);  // __fastcall
int FUN_00508fa0(int a1, int a2, int a3, int a4, int a5, int a6, int a7, char a8, double a9, int a10, int a11);  // __stdcall
// The width of the text in the font at size 100.
double MeasureText(void* font, const char* text, bool unk3);
// TODO(handoff): remove when game/EventLog.cpp is updated
inline double MeasureText(unsigned int a1, unsigned int a2, char a3) { return MeasureText(reinterpret_cast<void*>(a1), reinterpret_cast<const char*>(a2), a3 != 0); }
// The height of the text in the font: a line per line break.
double MeasureTextHeight(const char* text, void* font);
// TODO(handoff): remove when town/TownGossip.cpp is updated
inline double FUN_005096b0(char* a1, int a2) { return MeasureTextHeight(a1, reinterpret_cast<void*>(a2)); }
double FUN_00509720(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);  // __stdcall
int FUN_00509970(int a1, unsigned short* Str, char a3);  // __stdcall
int FUN_00509e40(char* Filename, unsigned short* Str);  // __stdcall
char FUN_00509ee0();
char FUN_00509f90();
char FUN_0050a010();
char FUN_0050a070();
unsigned int FUN_0050a180(unsigned int a1, char a2);  // __stdcall
char FUN_0050a2d0();
char FUN_0050a350();
unsigned int FUN_0050a3b0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);  // __stdcall
char FUN_0050a650();
char FUN_0050a6d0();
char FUN_0050a7c0();
char FUN_0050ac30();
int FUN_0050ade0(float a1, int a2, float a3, float a4, int a5, int a6, float a7, float a8, int a9, int a10, int a11, int a12);  // __stdcall
int FUN_0050af70(void* a1, char a2);  // __thiscall
char FUN_0050afa0();
int FUN_0050b020(void* a1, char a2);  // __thiscall
char FUN_0050b060();
char FUN_0050b070();
char FUN_0050b090();
int FUN_0050b0b0(void* a1, char a2);  // __thiscall
unsigned int FUN_0050b150(unsigned int a1);  // __stdcall
char FUN_0050b1a0();

#endif
