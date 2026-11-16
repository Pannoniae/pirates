#include "ui/PadLegend.h"

#ifdef PIRATES_MODERN

#include <string.h>

#include "game/GameGlobals.h"
#include "menu/PauseMenu.h"
#include "render/HudDraw.h"
#include "render/Widescreen.h"
#include "ui/PadGlyphs.h"

// The scopes' legends, outermost first.
static const int s_padLegendMaxDepth = 16;
static const int s_padLegendMaxLength = 192;
static char s_padLegends[s_padLegendMaxDepth][s_padLegendMaxLength];
static int s_padLegendDepth;

// The bar, in the 640 x 480 interface: right-aligned, its text's top at s_padLegendY, or at s_padLegendPauseMenuY
// over the pause menu's tabs (which take the bottom of the screen).
static const int s_padLegendRight = 622;
static const int s_padLegendY = 450;
static const int s_padLegendPauseMenuY = 404;
static const int s_padLegendSize = 72;
static const unsigned int s_padLegendColour = 0xffffffff;
static const unsigned int s_padLegendShadow = 0xc0000000;

PadLegendScope::PadLegendScope(const char* legend)
{
    m_depth = s_padLegendDepth < s_padLegendMaxDepth ? s_padLegendDepth : -1;
    s_padLegendDepth++;
    Set(legend);
}

PadLegendScope::~PadLegendScope()
{
    s_padLegendDepth--;
}

void PadLegendScope::Set(const char* legend)
{
    if (m_depth < 0) {
        return;
    }
    if (legend == NULL) {
        legend = "";
    }
    strncpy(s_padLegends[m_depth], legend, s_padLegendMaxLength - 1);
    s_padLegends[m_depth][s_padLegendMaxLength - 1] = '\0';
}

bool IsPadLegendShown()
{
    return s_padLegendDepth > 0 && s_padLegendDepth <= s_padLegendMaxDepth
        && s_padLegends[s_padLegendDepth - 1][0] != '\0' && UsePadPrompts();
}

void DrawPadLegend()
{
    if (!IsPadLegendShown()) {
        return;
    }
    const char* legend = s_padLegends[s_padLegendDepth - 1];
    // Over the pause menu's tabs while they are shown (a message box over a page hides them).
    int y = s_padLegendY;
    if (g_pPauseMenu != NULL && g_pPauseMenu->m_open && g_pPauseMenu->m_widgets != NULL
        && !g_pPauseMenu->m_widgets->m_root->GetAppCulled()) {
        y = s_padLegendPauseMenuY;
    }
    int savedShiftX = g_hudDrawShiftX;
    int savedShiftY = g_hudDrawShiftY;
    int savedSize = g_hudTextSize;
    g_hudDrawShiftX = 0;
    g_hudDrawShiftY = 0;
    g_hudTextSize = s_padLegendSize;
    DrawHudText(NULL, legend, s_padLegendRight + 1, y + 1, s_padLegendSize, s_padLegendShadow, HUD_ALIGN_RIGHT, -1, 0);
    g_hudTextSize = s_padLegendSize;
    DrawHudText(NULL, legend, s_padLegendRight, y, s_padLegendSize, s_padLegendColour, HUD_ALIGN_RIGHT, -1, 0);
    g_hudDrawShiftX = savedShiftX;
    g_hudDrawShiftY = savedShiftY;
    g_hudTextSize = savedSize;
}

#endif
