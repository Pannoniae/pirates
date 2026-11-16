#ifndef UI_CONTROLSPAGE_H
#define UI_CONTROLSPAGE_H

#ifdef PIRATES_MODERN

// The controls page (docs/features/gamepad.md): the active pad family's controller over the chart, with a callout
// from each button the scene uses to what it does there, as the Xbox build's controller diagram. Opened by the pad's
// Back in a scene (the input read, GetRawInput), closed by B, Back, A, Escape, Enter or a click.
enum eControlsScene {
    CTS_Sailing = 0,
    CTS_OnLand = 1,     // the landing party
    CTS_ShipBattle = 2,
    CTS_Duel = 3,
    CTS_Dance = 4,
    CTS_LandBattle = 5,
    CTS_Sneak = 6,
    CONTROLS_SCENE_COUNT = 7,
};

// The page's scene for an input read's type ("Sail", "Battle", ...), -1 for one without a page (the menus).
int GetControlsScene(const char* inputType);
// Shows the page of the input type's scene, standing the scene still, and gives the input read's text buffer, text
// size and click regions back. False (nothing shown) for a type without a page, or with the page already up.
bool RunControlsPage(const char* inputType);

#endif

#endif
