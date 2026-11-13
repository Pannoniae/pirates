#include "menu/LoadSaveMenu.h"

#include <string.h>

#include "audio/AudioControl.h"
#include "audio/AudioScripts.h"
#include "audio/GameAudio.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "core/TextWrap.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/SaveGame.h"
#include "input/Input.h"
#include "menu/PauseMenu.h"
#include "platform/WinMain.h"
#include "quest/VillainQuests.h"
#include "render/FrameRender.h"
#include "render/HudDraw.h"
#include "render/InterfaceTexture.h"
#include "render/SceneModel.h"
#include "render/Widescreen.h"
#include "sailing/SailingLoop.h"
#include "ui/MessageBox.h"

// The Files tab's two lines (their click regions too), 26 units apart from 40 below a quarter of the screen.
enum {
    FILES_LINE_LOAD = 0,
    FILES_LINE_SAVE = 1,
};
static const int s_filesLineCount = 2;
static const int s_filesLineSpacing = 26;
static const int s_filesTop = 40;
// The slot lists' lines are a thirtieth of the screen apart; Cancel is one line below the last slot.
static const int s_slotLinesPerScreen = 30;
static const int s_slotLineSize = 85;
// Where the map of the slot's position is: LoadSaveMap.dds over [260, 530) x [84, 299) of the 640 x 480 interface.
static const int s_slotMapLeft = 260;
static const int s_slotMapWidth = 270;
static const int s_slotMapTop = 84;
static const int s_slotMapHeight = 215;

SaveSlotInfo ReadSaveSlot(int slot)
{
    SaveSlotInfo info;
    g_textFormatter.SetText("@SAVEGAME_SLOT", slot);
    info.saveName = g_strBuffer;
    if (!LoadSavedGame(&info.x, g_strBuffer, 1, false, &info.y)) {
        return info;
    }
    info.used = true;
    String description;
    description = g_strBuffer;
    int bar = description.ReverseFind('|');
    if (bar >= 0) {
        info.date = description.Mid(bar + 1, description.Length() - (bar + 1));
    }
    int pos = 0;
    info.captain = description.Tokenize(&pos, '|');
    info.difficulty = description.Tokenize(&pos, '|');
    info.location = description.Tokenize(&pos, '|');
    return info;
}

bool RunFilesPage(bool standalone)
{
    int cursor = -1;
    int lastCursorX = -1;
    int lastCursorY = -1;
    if (standalone) {
        return RunLoadGamePage(standalone);
    }
    int lineWidth = g_hudWidth / 3;
    for (;;) {
        if (g_bQuitting) {
            g_clickRegionCount = 0;
            return true;
        }
        g_clickRegionCount = 0;
        DrawPauseMenuBackdrop(g_pPauseMenu, false);
        for (int line = 0; line < s_filesLineCount; line++) {
            unsigned int colour = 0xffffffff;
            if (line == cursor) {
                colour = MENU_GOLD_COLOUR;
                DrawHudQuad(NULL, 0, 0, 0, 0, (g_hudWidth - lineWidth) / 2,
                         g_hudHeight / 4 + s_filesTop + line * s_filesLineSpacing, lineWidth + 32, 24, MENU_BAR_COLOUR,
                         MENU_BAR_FLAGS);
            }
            switch (line) {
            case FILES_LINE_LOAD:
                g_textFormatter.SetText("Load Game");
                break;
            case FILES_LINE_SAVE:
                g_textFormatter.SetText("Save Game");
                break;
            }
            DrawSceneModelScaled(&g_menuBulletDownModel, (g_hudWidth - lineWidth) / 2 + 12,
                                 g_hudHeight / 4 + (line + 2) * s_filesLineSpacing, 12.0f);
            DrawHudText(NULL, g_strBuffer, (g_hudWidth - lineWidth) / 2 + 24,
                        g_hudHeight / 4 + s_filesTop + line * s_filesLineSpacing, 100, colour, HUD_ALIGN_LEFT, -1,
                        0);
            AddClickRegion(line, (g_hudWidth - lineWidth) / 2,
                           g_hudHeight / 4 + s_filesTop + line * s_filesLineSpacing,
                           (g_hudWidth - lineWidth) / 2 + lineWidth + 32,
                           g_hudHeight / 4 + s_filesTop + line * s_filesLineSpacing + 24);
        }
        int hit = HitTestClickRegions(g_cursorX, g_cursorY);
        if (lastCursorX != g_cursorX || lastCursorY != g_cursorY) {
            lastCursorX = g_cursorX;
            lastCursorY = g_cursorY;
            if (hit != -1 && cursor != hit) {
                QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            }
            cursor = hit;
        }
        int key = GetPauseMenuInput(g_pPauseMenu, false);
        if (key == MI_Enter) {
            key = cursor + INPUT_KEY_REGION;
        }
        switch (key) {
        case MI_PageChanged:
        case MI_Escape:
            g_clickRegionCount = 0;
            return false;
        case INPUT_KEY_VIRTUAL + VK_UP:
            if (--cursor < 0) {
                cursor = s_filesLineCount - 1;
            }
            QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            break;
        case INPUT_KEY_VIRTUAL + VK_DOWN:
            if (++cursor >= s_filesLineCount) {
                cursor = 0;
            }
            QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            break;
        case INPUT_KEY_REGION + FILES_LINE_LOAD:
            QueuePlayOrResume2D(&g_menuSelectSound, S2D_Generic_IFButtonClick, -1, -1, -1, -1.0f, -1);
            if (RunLoadGamePage(false)) {
                g_clickRegionCount = 0;
                return true;
            }
            break;
        case INPUT_KEY_REGION + FILES_LINE_SAVE:
            PlayMenuSound(MNS_ButtonClick);
            if (RunSaveGamePage(false)) {
                g_clickRegionCount = 0;
                return true;
            }
            break;
        }
    }
}

// The slots' pages: the backdrop and the title.
static __forceinline void DrawSlotPageFrame(bool standalone, const char* title)
{
    if (standalone) {
        int textureHeight = DESIGN_HEIGHT;
        int textureWidth = DESIGN_WIDTH;
        NiTexture* backdrop = LoadInterfaceTexture("pauseMenuBG.dds", 0, 0, &textureWidth, &textureHeight);
        DrawHudQuad(backdrop, 0, 0, textureWidth, textureHeight, 0, 0, g_hudWidth, g_hudHeight, 0xffffffff, 0);
#ifdef PIRATES_MODERN
        // Widescreen: the 4:3 backdrop centred with black bars; vanilla's fills a 4:3 screen.
        PillarboxFrame();
#endif
    } else {
        DrawPauseMenuBackdrop(g_pPauseMenu, true);
    }
    g_textFormatter.SetText(title);
    g_hudTextSize = 100;
    DrawHudText(g_fonts[MENU_FONT_TITLE], g_strBuffer, g_hudWidth / 2, 12, 100, 0xffffffff, HUD_ALIGN_CENTRED, -1, 0);
}

// The y of a slot page's line (Cancel's is one past the last slot's).
static __forceinline int GetSlotLineY(int line)
{
    return g_hudHeight / s_slotLinesPerScreen * line - 50 + g_hudHeight / 4;
}

// The bar behind the line of the cursor.
static __forceinline void DrawSlotCursorBar(int line)
{
    DrawHudQuad(NULL, 0, 0, 0, 0, g_hudWidth / 9 - 32, g_hudHeight / s_slotLinesPerScreen * line - 48 + g_hudHeight / 4,
             g_hudWidth / 4, g_hudHeight / s_slotLinesPerScreen / 2 + 8, 0xff1d5d90, MENU_BAR_FLAGS);
}

// One line of a slot's details: the label and the text, cut to fit half the screen.
static __forceinline void DrawSaveSlotDetail(const char* label, const String& text, int y, int size)
{
    g_textFormatter.SetText(label);
    strcat(g_strBuffer, text.m_chars);
    TruncateTextToWidth(g_hudWidth / 2, NULL);
    DrawHudText(NULL, g_strBuffer, g_hudWidth / 2 - 32, y, size, 0xffffffff, HUD_ALIGN_LEFT, -1, 0);
}

// The slot's captain, date, difficulty and location under the map, and where it is on the map.
static __forceinline void DrawSaveSlotDetails(const SaveSlotInfo& slot, SceneModel* townIcon)
{
    DrawSaveSlotDetail("Name: ", slot.captain, g_hudHeight * 2 / 3 + 16, 100);
    DrawSaveSlotDetail("Date: ", slot.date, g_hudHeight * 2 / 3 + 38, 68);
    DrawSaveSlotDetail("Difficulty: ", slot.difficulty, g_hudHeight * 2 / 3 + 50, 68);
    DrawSaveSlotDetail("Location: ", slot.location, g_hudHeight * 2 / 3 + 62, 68);
    int x = ScaleToRange(slot.x, 0, MAP_WIDTH, s_slotMapWidth, s_slotMapLeft);
    int y = ScaleToRange(MAP_HEIGHT - slot.y, 0, MAP_HEIGHT, s_slotMapHeight, s_slotMapTop);
    g_hudModelCount += 100;
    g_textFormatter.SetText("You are here.");
    DrawHudText(NULL, g_strBuffer, x, y - 20, 51, 0xffc00000, HUD_ALIGN_CENTRED, -1, 0);
    DrawHudModel(townIcon, x + 4, y + 4, 50.0f, 0.0f);
    g_hudModelCount -= 100;
}

// Cancel (with its cross), its click region, and the map.
static __forceinline void DrawSlotPageCancelAndMap(int cancelLine, int cancelId, int colour, SceneModel* xMark)
{
    g_textFormatter.SetText("Cancel");
    DrawHudText(NULL, g_strBuffer, g_hudWidth / 9, GetSlotLineY(cancelLine), s_slotLineSize, colour,
                HUD_ALIGN_LEFT, -1, 0);
    DrawSceneModelScaled(xMark, g_hudWidth / 9 - 21, GetSlotLineY(cancelLine) + 2, 50.0f);
    AddClickRegion(cancelId, g_hudWidth / 9, GetSlotLineY(cancelLine), g_hudWidth / 9 + g_hudWidth / 2,
                   GetSlotLineY(cancelLine) + g_hudHeight / s_slotLinesPerScreen);
    int mapHeight = 510;
    int mapWidth = 512;
    NiTexture* map = LoadInterfaceTexture("LoadSaveMap.dds", 0, 0, &mapWidth, &mapHeight);
    DrawHudQuad(map, 0, 0, mapWidth, mapHeight, g_hudWidth / 2 - 80, g_hudHeight / 4 - 50, g_hudWidth / 2 + 40,
             g_hudHeight * 2 / 3 + 40, 0xffffffff, 0);
}

// The input of a slot page: the pause menu's, or standalone the "Menu" keys.
static __forceinline int GetSlotPageInput(bool standalone)
{
    if (standalone) {
        RenderFrame(false, 0.0f, NULL);
        return GetInput("Menu");
    }
    return GetPauseMenuInput(g_pPauseMenu, false);
}

bool RunLoadGamePage(bool standalone)
{
    SaveSlotInfo slots[LOAD_SLOT_COUNT];
    int cursor = -1;
    int lastCursorX = -1;
    int lastCursorY = -1;
    int step = 1;  // the way the cursor last moved: it skips empty slots that way
    bool loaded = false;
    if (standalone) {
        for (int i = 0; i < 3; i++) {
            LoadMenuFont(i);
        }
    }
    for (int i = 0; i < LOAD_SLOT_COUNT; i++) {
        slots[i] = ReadSaveSlot(i);
    }
    SceneModelPtr xMark = new SceneModel("xMark.dds", 0, g_spInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    SceneModelPtr townIcon = new SceneModel("townicon_0.dds", 0, g_spInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0, 0, 0,
                                            0);
    while (!g_bQuitting) {
        g_clickRegionCount = 0;
        DrawSlotPageFrame(standalone, "Load");
        if (cursor != -1) {
#ifdef PIRATES_BUGFIX
            // Cancel (LOAD_SLOT_COUNT) has no slot: the original read the byte past the slots for it.
            while (cursor >= 0 && cursor < LOAD_SLOT_COUNT && !slots[cursor].used) {
#else
            while (cursor >= 0 && cursor <= LOAD_SLOT_COUNT && !slots[cursor].used) {
#endif
                cursor += step;
            }
            if (cursor < 0 || cursor > LOAD_SLOT_COUNT) {
                cursor = LOAD_SLOT_COUNT;
            }
            int line = cursor == LOAD_SLOT_COUNT ? LOAD_SLOT_COUNT + 1 : cursor;
            DrawSlotCursorBar(line);
            if (line >= 0 && line < LOAD_SLOT_COUNT && slots[line].used) {
                DrawSaveSlotDetails(slots[line], townIcon);
            }
        }
        int line;
        for (line = 0; line < LOAD_SLOT_COUNT; line++) {
            DrawSceneModelScaled(&g_menuBulletDownModel, g_hudWidth / 9 - 12, GetSlotLineY(line) + 10, 12.0f);
            if (slots[line].used) {
                DrawHudText(NULL, slots[line].saveName.m_chars, g_hudWidth / 9, GetSlotLineY(line),
                            s_slotLineSize, cursor == line ? MENU_GOLD_COLOUR : 0xffffffff, HUD_ALIGN_LEFT, -1, 0);
                AddClickRegion(line, g_hudWidth / 9 - g_hudWidth / 2 / 2, GetSlotLineY(line),
                               g_hudWidth / 9 - g_hudWidth / 2 / 2 + g_hudWidth / 2,
                               GetSlotLineY(line) + g_hudHeight / s_slotLinesPerScreen);
            } else {
                DrawHudText(NULL, slots[line].saveName.m_chars, g_hudWidth / 9, GetSlotLineY(line),
                            s_slotLineSize, MENU_DISABLED_COLOUR, HUD_ALIGN_LEFT, -1, 0);
            }
        }
        DrawSlotPageCancelAndMap(line + 1, LOAD_SLOT_COUNT, cursor == LOAD_SLOT_COUNT ? MENU_GOLD_COLOUR : 0xffffffff,
                                 xMark);
        int hit = HitTestClickRegions(g_cursorX, g_cursorY);
        if (lastCursorX != g_cursorX || lastCursorY != g_cursorY) {
            lastCursorX = g_cursorX;
            lastCursorY = g_cursorY;
            if (hit != -1 && hit != cursor) {
                QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            }
            cursor = hit;
        }
        int key = GetSlotPageInput(standalone);
        if (key == MI_Enter && cursor != -1) {
            key = cursor + INPUT_KEY_REGION;
        }
        if (key == INPUT_KEY_VIRTUAL + VK_UP) {
            QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            cursor--;
            step = -1;
            if (cursor < 0) {
                cursor = LOAD_SLOT_COUNT;
            }
            continue;
        }
        if (key == INPUT_KEY_VIRTUAL + VK_DOWN) {
            QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            cursor++;
            step = 1;
            if (cursor > LOAD_SLOT_COUNT) {
                cursor = 0;
            }
            continue;
        }
        if (key == MI_PageChanged || key == MI_Escape || key == INPUT_KEY_REGION + LOAD_SLOT_COUNT) {
            PlayMenuSound(MNS_Back);
            break;
        }
        int slot = key - INPUT_KEY_REGION;
        if (slot < 0 || slot > LOAD_SLOT_COUNT - 1) {
            continue;
        }
        PlayUiSound(UIS_ButtonClick);
        if (standalone) {
            g_commandLineSaveFile = slots[slot].saveName;
            loaded = true;
            break;
        }
        g_textFormatter.SetText("You will lose all unsaved progress in the current game. Are you sure?\n Yes \n No\n");
        WordWrap(48, 0);
        g_clickRegionCount = 0;
        if (ShowMessageBox(g_hudWidth / 4, g_hudHeight / 4 | 1, "pauseMenuBG.dds", 0, MESSAGE_BOX_NO_TIMEOUT, NULL,
                                  NULL, -1, 0, 0) == 0) {
            LoadSavedGame(NULL, slots[slot].saveName.m_chars, 0, true, NULL);
            PrepareSailing(g_gameFlags, true);
            loaded = true;
            break;
        }
    }
    if (standalone) {
        FreeMenuFonts();
    }
    g_clickRegionCount = 0;
    return loaded;
}

bool RunSaveGamePage(bool standalone)
{
    SaveSlotInfo slots[SAVE_SLOT_COUNT];
    int cursor = -1;
    int lastCursorX = -1;
    int lastCursorY = -1;
    bool saved = false;
    if (standalone) {
        for (int i = 0; i < 3; i++) {
            LoadMenuFont(i);
        }
    }
    for (int i = 0; i < SAVE_SLOT_COUNT; i++) {
        slots[i] = ReadSaveSlot(i);
    }
    SceneModelPtr xMark = new SceneModel("xMark.dds", 0, g_spInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0, 0, 0, 0);
    SceneModelPtr townIcon = new SceneModel("townicon_0.dds", 0, g_spInterfaceRoot, 0, 0, 0, 0, 0xffffffff, 0, 0, 0,
                                            0);
    for (;;) {
        g_clickRegionCount = 0;
        if (g_bQuitting) {
            break;
        }
        DrawSlotPageFrame(standalone, "Save");
        if (cursor != -1 && cursor >= 0 && cursor <= SAVE_SLOT_COUNT) {
            int line = cursor == SAVE_SLOT_COUNT ? SAVE_SLOT_COUNT + 1 : cursor;
            DrawSlotCursorBar(line);
            if (line >= 0 && line < SAVE_SLOT_COUNT) {
                if (!slots[line].used) {
                    g_textFormatter.SetText("Empty Slot");
                    DrawHudText(NULL, g_strBuffer, g_hudWidth / 2 - 32, g_hudHeight * 2 / 3 + 16, 100,
                                0xffffffff, HUD_ALIGN_LEFT, -1, 0);
                } else {
                    DrawSaveSlotDetails(slots[line], townIcon);
                }
            }
        }
        int line;
        for (line = 0; line < SAVE_SLOT_COUNT; line++) {
            unsigned int colour = cursor == line ? MENU_GOLD_COLOUR : 0xffffffff;
            DrawSceneModelScaled(&g_menuBulletDownModel, g_hudWidth / 9 - 12, GetSlotLineY(line) + 10, 12.0f);
            const char* text;
            if (!slots[line].used && line != SAVE_SLOT_COUNT - 1) {
                text = g_textFormatter.SetText("Empty Slot");
            } else {
                text = slots[line].saveName.m_chars;
            }
            DrawHudText(NULL, text, g_hudWidth / 9, GetSlotLineY(line), s_slotLineSize, colour, HUD_ALIGN_LEFT, -1,
                        0);
            AddClickRegion(line, g_hudWidth / 9 - g_hudWidth / 2 / 2, GetSlotLineY(line),
                           g_hudWidth / 9 - g_hudWidth / 2 / 2 + g_hudWidth / 2,
                           GetSlotLineY(line) + g_hudHeight / s_slotLinesPerScreen);
        }
        DrawSlotPageCancelAndMap(line + 1, SAVE_SLOT_COUNT, cursor == SAVE_SLOT_COUNT ? MENU_GOLD_COLOUR : 0xffffffff,
                                 xMark);
        int hit = HitTestClickRegions(g_cursorX, g_cursorY);
        if (lastCursorX != g_cursorX || lastCursorY != g_cursorY) {
            lastCursorX = g_cursorX;
            lastCursorY = g_cursorY;
            if (hit != -1 && hit != cursor) {
                QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            }
            cursor = hit;
        }
        int key = GetSlotPageInput(standalone);
        if (key == MI_Enter && cursor != -1) {
            key = cursor + INPUT_KEY_REGION;
        }
        if (key == INPUT_KEY_VIRTUAL + VK_UP) {
            QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            if (--cursor < 0) {
                cursor = SAVE_SLOT_COUNT;
            }
            continue;
        }
        if (key == INPUT_KEY_VIRTUAL + VK_DOWN) {
            QueuePlayOrResume2D(&g_menuHighlightSound, S2D_Generic_IFMouseOver, -1, -1, -1, -1.0f, -1);
            if (++cursor > SAVE_SLOT_COUNT) {
                cursor = 0;
            }
            continue;
        }
        if (key == MI_PageChanged || key == MI_Escape || key == INPUT_KEY_REGION + SAVE_SLOT_COUNT) {
            PlayMenuSound(MNS_Back);
            break;
        }
        int slot = key - INPUT_KEY_REGION;
        if (slot < 0 || slot > SAVE_SLOT_COUNT - 1) {
            continue;
        }
        PlayUiSound(UIS_ButtonClick);
        if (standalone) {
            g_commandLineSaveFile = slots[slot].saveName;
            saved = true;
            break;
        }
        slots[slot].saveName.Unlock();
        if (SaveGame(slots[slot].saveName.m_chars, "pauseMenuBG.dds", true)) {
            saved = true;
            break;
        }
    }
    if (standalone) {
        FreeMenuFonts();
    }
    g_clickRegionCount = 0;
    return saved;
}
