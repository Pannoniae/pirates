// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef MENU_PAUSEMENU_H
#define MENU_PAUSEMENU_H

#include "game/GameTypes.h"
#include "ui/FxWidgets.h"

// The pause menu's button slots (AddPauseMenuButton's ids).
const int PAUSE_MENU_BUTTON_COUNT = 43;

// The pause menu: the frame with a tab per page (status, map, log, ...) around the page shown. Only the members
// its callers have needed so far.
class PauseMenu {
public:
    PauseMenu();
    ~PauseMenu();

    int m_page;
    int m_shownPage;
    int m_unk8;                  // a button id, -1 for none; cleared when that button is hidden
    bool m_unkC;
    FxWidgetManager* m_widgets;  // a page's own widgets are added here
    int m_unk14;
    FxButton* m_buttons[PAUSE_MENU_BUTTON_COUNT];      // reference counted; the KfmButton of AddPauseMenuButton
    bool m_buttonShown[PAUSE_MENU_BUTTON_COUNT];       // added to m_widgets and attached
    unsigned char m_unkEF[0x104 - 0xef];
};
typedef char _check_size_PauseMenu[sizeof(PauseMenu) == 0x104 ? 1 : -1];

// Takes the button off the screen, keeping it (RemovePauseMenuButton does this, then releases it).
inline void HidePauseMenuButton(PauseMenu* menu, int id)
{
    if (menu->m_buttons[id] != NULL && menu->m_buttonShown[id]) {
        if (menu->m_unk8 == id) {
            menu->m_unk8 = -1;
        }
        menu->m_widgets->DetachWidget(menu->m_buttons[id]);
        menu->m_buttonShown[id] = false;
    }
}

class FAnimation;

// A button drawn from a .kfm model, made by AddPauseMenuButton. Only its animation is known.
struct KfmButton {
    unsigned char unk0[0x23c];
    FAnimation* animation;
};

int FUN_004b12e0(char* Str1);
char FUN_004b1350();
// b1740 and b2040 are PauseMenu's constructor and destructor.
// A button of the pause menu's widgets: the text on a .kfm model at (x, y); for ids 15..38 (x, y) is in the
// interface's 640 x 480 units and scaled to 1024 x 768.
KfmButton* AddPauseMenuButton(PauseMenu* menu, int id, const char* text, const char* model, int x, int y, int a7);
void RemovePauseMenuButton(PauseMenu* menu, int id);
char FUN_004b1990();
int FUN_004b19e0(int a1, char a2, char a3, int a4);  // __stdcall
unsigned int FUN_004b1ec0(unsigned int a1);  // __stdcall
// Loads the menu font of that index (g_fonts) from its file name, replacing the one loaded before.
void LoadMenuFont(int index);
int FUN_004b2160();
// Deletes the menu fonts.
void FreeMenuFonts();
int FUN_004b21a0(void* this_, int a2, char a3, char a4, int a5);  // __thiscall
// The pause menu's backdrop (the paper quad over the whole screen), its tabs and, unless noTitle, the page's
// "@PAUSEMENU" title: the frame of the screens opened from the pause menu.
int DrawPauseMenuBackdrop(PauseMenu* pauseMenu, bool noTitle);
// The key of the "Menu" input map pressed this frame (0: none), as the pause menu screens read it; 1 when a tab
// was clicked.
int GetPauseMenuInput(PauseMenu* pauseMenu, bool unk2);
// TODO(handoff): remove when game/EventLog.cpp is updated
inline int FUN_004b24a0(int a1, void* Dst) { return DrawPauseMenuBackdrop(reinterpret_cast<PauseMenu*>(a1), Dst != 0); }
// TODO(handoff): remove when game/EventLog.cpp is updated
inline int FUN_004b2760(int a1, char a2) { return GetPauseMenuInput(reinterpret_cast<PauseMenu*>(a1), a2 != 0); }
unsigned int FUN_004b2810(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4);  // __stdcall

#endif
