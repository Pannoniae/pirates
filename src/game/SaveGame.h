// Provisional: seeded from the prototypes on record (tools/plan/headers.py), not yet written by its
// unit's worker. Prototypes are earlier readings; FUN_ names are placeholders for functions nobody has named.
#ifndef GAME_SAVEGAME_H
#define GAME_SAVEGAME_H

#include "game/GameTypes.h"

void ResetPlayer(char bResetMissions, eResetPlayer resetType);
char LoadOrSaveStrings(stringp* pStrings, int count);
char LoadOrSaveGameCore(int loadVersion);
void** GetSaveFilePath(char* psFileName, void* pssDest);
bool CopySavedGame(char* psSrcSaveName, char* psDestSaveName, char bShowFeedbackMessage);
char SaveGame(char* psSaveName, char* psConfirmOverwriteGraphic, char bShowFeedbackMessage);
char LoadSavedGame(int* a1, char* a2, int a3, char bShowFeedbackMsg, int* a5);
char FUN_004025b0();
int FUN_00402650(void* Src, int a2, int a3, int a4, int a5);
int FUN_00402770(void* Src, char a2, int a3, int a4, int a5);

#endif
