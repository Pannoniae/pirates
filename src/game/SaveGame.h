#ifndef GAME_SAVEGAME_H
#define GAME_SAVEGAME_H

#include <stddef.h>

#include "game/GameTypes.h"

// What LoadOrSaveGameCore does. Saves of the old format have no format marker after the header and a shorter player
// record and event log.
enum eSaveMode {
    SV_Save = 0,
    SV_Load = 1,
    SV_LoadOld = 2,
};

// Written where saves of the old format have the difficulty: a save whose first word after the header is not this
// is of the old format.
enum { SAVE_FORMAT_MARKER = 100 };

#pragma pack(push, 1)
// The player record as saves of the old format hold it: playerData without promotionCities and field_C8.
struct OldPlayerData {
    unsigned char upToPromotionCities[offsetof(playerData, promotionCities)];
    unsigned char startingNationOn[offsetof(playerData, field_C8) - offsetof(playerData, startingNation)];
};
#pragma pack(pop)

void ResetPlayer(bool bResetMissions, eResetPlayer resetType);
bool LoadOrSaveStrings(stringp* strings, int count);
bool LoadOrSaveGameCore(int mode);
string** GetSaveFilePath(char* saveName, string** pPath);
bool CopySavedGame(char* srcSaveName, char* destSaveName, bool bShowFeedbackMessage);
bool SaveGame(char* saveName, char* confirmOverwriteGraphic, bool bShowFeedbackMessage);
bool LoadSavedGame(int* pXPosLo, char* saveName, int bHeaderOnly, bool bShowFeedbackMessage, int* pYPosLo);
void LoadOrSaveChampions(int* pNewestIndex, void* records, stringp* names, int count);
bool LoadChampions(char* fileName, int* pNewestIndex, void* records, stringp* names, int count);
bool SaveChampions(char* fileName, int newestIndex, void* records, stringp* names, int count);

#endif
