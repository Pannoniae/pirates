#ifndef MENU_LOADSAVEMENU_H
#define MENU_LOADSAVEMENU_H

#include "core/String.h"
#include "game/GameTypes.h"

// The pause menu's Files tab (load or save a game) and its two pages.

// The saved games the pages list: "@SAVEGAME_SLOT" with the slot's number names each. The load page lists all of
// them, the save page the first SAVE_SLOT_COUNT.
enum {
    LOAD_SLOT_COUNT = 19,
    SAVE_SLOT_COUNT = 16,
};

// What a slot's saved game says about itself: its header's description is "captain|difficulty|location|...|date".
struct SaveSlotInfo {
    SaveSlotInfo() : used(false), x(0), y(0) {}

    bool used;          // there is a saved game in the slot
    int x;              // the player's map position
    int y;
    String saveName;    // the slot's save name, also its line on the page
    String captain;
    String date;
    String difficulty;
    String location;
};

// Reads the header of the slot's saved game.
SaveSlotInfo ReadSaveSlot(int slot);

// The Files tab: "Load Game" and "Save Game"; standalone: the load page alone, without the pause menu. True when a
// game was loaded or saved.
bool RunFilesPage(bool standalone);
// The pages: true when a game was loaded (or, standalone, chosen into g_commandLineSaveFile) or saved.
bool RunLoadGamePage(bool standalone);
bool RunSaveGamePage(bool standalone);

#endif
