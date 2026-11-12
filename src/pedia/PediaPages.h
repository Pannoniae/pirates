#ifndef PEDIA_PEDIAPAGES_H
#define PEDIA_PEDIAPAGES_H

#include "pedia/Pedia.h"

class NiNode;
class NiRenderer;

// The pedia's pages: the screen loop (Pedia::Run), the index page, and the article page's layout (its text broken
// into lines, its picture, the scrollbar and the navigation buttons, which the index page shares).

// The main camera's near and far planes while the pedia's own camera is in use (Pedia::SetUpPictureCamera).
extern float g_pediaSavedCameraFar;   // 4c95d8
extern float g_pediaSavedCameraNear;  // 4c95dc

// Takes the navigation buttons and their click regions off the screen.
void RemoveNavigationButtons();
// Deletes every <...> tag from the text.
void RemoveTags(String* text);

// ---------------------------------------------------------------------------------------------------------------
// For game/GameGlobals.h (after consolidation):
extern int g_uiCameraDistance;     // 326384: 640; the interface cameras stand this far from what they look at
extern NiRenderer* g_pRenderer;    // 4ea08c
extern NiNode* g_pInterfaceRoot;   // 4ea008 (also declared in platform/MovieAndGamepad.h)
extern void* g_fonts[3];           // 4c9568 (also declared in ui/StatusScreen.h); [0] draws the index's letters

#endif
