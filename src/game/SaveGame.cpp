#include "game/SaveGame.h"

#include <string.h>

#include "core/FileStream.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "game/CityQueries.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "platform/MovieAndGamepad.h"
#include "quest/Missions.h"
#include "town/TownScene.h"
#include "ui/MessageBox.h"
#include "ui/StatusScreen.h"

// game/GameTypes.h defines RECT, POINT, GUID, LARGE_INTEGER and others itself and cannot be compiled together with
// windows.h, so the three user32 functions are declared here as windows.h declares them.
struct HICON__;
struct HINSTANCE__;
typedef HICON__* HCURSOR;
extern "C" {
__declspec(dllimport) HCURSOR __stdcall LoadCursorA(HINSTANCE__* instance, const char* cursorName);
__declspec(dllimport) HCURSOR __stdcall GetCursor();
__declspec(dllimport) HCURSOR __stdcall SetCursor(HCURSOR cursor);
}
#define IDC_WAIT ((const char*)32514)

// Not yet in game/GameGlobals.h.
extern HCURSOR g_hInstance;
extern int kTick;
extern int g_unkPersistedValue;
extern int g_inputLogTimerCounter;
extern OldPlayerData g_oldPlayer;
extern cityStats g_cityStats[CITY_COUNT];
extern unsigned char g_distFromLandMap[135366];
extern unsigned char g_mapFlags[135366];
extern unsigned char g_landCountMap[135366];
extern short kRegionN;

enum {
    SAVE_STREAM_BUFFER_SIZE = 0x8000,
    SAVE_MAX_DESCRIPTION_LENGTH = 4095,
    SAVE_OLD_EVENT_LOG_ENTRIES = 256,
    SAVE_CHAMPION_RECORD_SIZE = 44,
    SAVE_DEFAULT_ERA_START_YEAR = 1660,
};

// The game's strings are a pointer to the characters with a string header (capacity, length) in front; every
// empty string points at the one shared empty buffer, which is never freed.
static string* EmptySaveString() {
    return (string*)&g_emptyStr;
}

static void ReleaseSaveString(string* s) {
    string* header = s - 1;
    if (header != NULL && header != &g_emptysStr) {
        delete[] header;
    }
}

static void AssignSaveString(string*& dest, string* src) {
    int length = src[-1].length;
    if (length >= 0 && src != NULL && src != EmptySaveString()) {
        if (length == 0) {
            string_clear((void**)&dest);
        } else {
            string_setLength((void**)&dest, length);
            memmove(dest, src, length);
            ((char*)dest)[dest[-1].length] = '\0';
        }
    }
}

static int FindInSaveString(string* s, char c) {
    if (s[-1].length <= 0) {
        return -1;
    }
    char* p = strchr((char*)s, c);
    return p != NULL ? p - (char*)s : -1;
}

static HCURSOR ShowSaveWaitCursor() {
    HCURSOR waitCursor = g_hInstance;
    if (waitCursor == NULL) {
        waitCursor = LoadCursorA(NULL, IDC_WAIT);
    }
    HCURSOR oldCursor = GetCursor();
    SetCursor(waitCursor);
    return oldCursor;
}

static bool LoadOrSaveData(void* data, unsigned long size) {
    unsigned long done;
    if (g_bLoadingSave) {
        done = stream_read(&g_stream, data, size);
    } else {
        done = stream_write(&g_stream, data, size);
    }
    return done == size;
}

void ResetPlayer(bool bResetMissions, eResetPlayer resetType) {
    if (bResetMissions) {
        for (int i = 0; i < (int)(sizeof(g_missions) / sizeof(g_missions[0])); ++i) {
            if (g_missions[i].basicType > 0) {
                HandleMissionOutcome(i, MS_Canceled);
            }
        }
        memset(g_missions, 0xff, sizeof(g_missions));
        memset(g_deliveryMissions, 0xff, sizeof(g_deliveryMissions));
        if (resetType == RP_PlayerLostEverything) {
            memset(g_villainQuests, 0, sizeof(g_villainQuests));
        }
    }
    g_player.monthsAtSea = 0;
    g_player.weariness = 0;
    g_player.crew = 40;
    g_player.stock[GT_Cannons] = 8;
    g_player.stock[GT_Gold] = g_difficulty != 0 ? 100 : 1000;
    g_player.stock[GT_Food] = 20;
    g_player.stock[GT_Sugar] = 0;
    g_player.stock[GT_Spice] = 0;
    g_player.stock[GT_Goods] = 0;
    g_player.stock[GT_Luxuries] = 0;
    g_ships[0].hullDamage = 0;
    g_ships[0].sailDamage = 0;
    if (resetType == RP_PlayerLostEverything) {
        memset(g_player.specialItems, 0, sizeof(g_player.specialItems));
        g_ships[0].type = ST_Sloop;
        g_ships[0].flags = (eShipFlags)(SF_UnkMission1 | SF_UnkMission2);
        g_ships[0].upgrades = SU_ChainShot | SU_GrapeShot;
        g_ships[0].crewCount = (short)g_player.crew;
        g_ships[0].cannon = (short)g_player.stock[GT_Cannons];
        g_ships[0].maneuverability = 4;
        g_ships[0].sailDamage = 0;
        g_ships[0].hullDamage = 0;
        g_player.nShips = 1;
    } else {
        g_player.stock[GT_Cannons] = g_shipTypes[g_ships[0].type].maxCannons;
    }
    if (resetType != RP_KeepAllShips) {
        for (int i = 1; i < FLEET_SIZE; ++i) {
            g_ships[i].type = -1;
        }
    }
    if (resetType == RP_KeepFlagship) {
        g_player.nShips = 1;
    }
    for (int nation = NAT_Spanish; nation <= NAT_Pirate; ++nation) {
        if (g_player.favorWithNations[nation] < 0) {
            g_player.favorWithNations[nation] /= 2;
        }
    }
    for (int i = 0; i < MAJOR_CITY_COUNT; ++i) {
        g_cities[i].angerAtPlayer = 0;
        g_cities[i].playerFavor /= 2;
        g_cityStats[i].flags = (eCityFlags)(g_cityStats[i].flags & ~CF_Unknown19);
    }
    g_gameFlags &= ~GF_Unknown9;
}

// Each string as its length and characters, then the string's two words.
bool LoadOrSaveStrings(stringp* strings, int count) {
    string* buffer = EmptySaveString();
    bool ok = true;
    if (!g_bLoadingSave) {
        for (int i = 0; i < count; ++i) {
            int length = strings[i].pssStr[-1].length;
            ok &= stream_write(&g_stream, &length, 4) == 4;
            if (length != 0) {
                ok &= stream_write(&g_stream, strings[i].pssStr, length) == length;
            }
            int word0 = strings[i].field_0;
            unsigned long written0 = stream_write(&g_stream, &word0, 4);
            int word4 = strings[i].field_4;
            unsigned long written4 = stream_write(&g_stream, &word4, 4);
            ok &= (written0 == 4) & (written4 == 4);
        }
    } else {
        for (int i = 0; i < count; ++i) {
            int length;
            ok &= stream_read(&g_stream, &length, 4) == 4;
            if (length == 0) {
                if (buffer[-1].length != 0) {
                    *(char*)buffer = '\0';
                    buffer[-1].length = 0;
                }
            } else {
                if (length > buffer[-1].capacity) {
                    int oldLength = buffer[-1].length;
                    if (length > 0) {
                        string_resize((void**)&buffer, ((length + 32) & ~31) - 1);
                        buffer[-1].length = length;
                    }
                    buffer[-1].length = oldLength;
                }
                ok &= stream_read(&g_stream, buffer, length) == length;
                if (length == -1) {
                    buffer[-1].length = strlen((char*)buffer);
                } else {
                    buffer[-1].length = length;
                    if (length > 0) {
                        ((char*)buffer)[length] = '\0';
                    }
                }
            }
            int newLength = strlen((char*)buffer);
            if (newLength >= 0 && strings[i].pssStr != buffer) {
                if (newLength == 0) {
                    if (strings[i].pssStr[-1].length != 0) {
                        *(char*)strings[i].pssStr = '\0';
                        strings[i].pssStr[-1].length = 0;
                    }
                } else {
                    string_setLength((void**)&strings[i].pssStr, newLength);
                    memmove(strings[i].pssStr, buffer, newLength);
                    ((char*)strings[i].pssStr)[strings[i].pssStr[-1].length] = '\0';
                }
            }
            int word0;
            unsigned long read0 = stream_read(&g_stream, &word0, 4);
            strings[i].field_0 = word0;
            int word4;
            unsigned long read4 = stream_read(&g_stream, &word4, 4);
            strings[i].field_4 = word4;
            ok &= (read0 == 4) & (read4 == 4);
        }
    }
    ReleaseSaveString(buffer);
    return ok;
}

bool LoadOrSaveGameCore(int mode) {
    g_bLoadingSave = mode > 0 ? 1 : (mode < 0 ? -1 : 0);
    double inputLogTime = g_currentScaledInputLogTimeSecs;
    bool ok = LoadOrSaveData(&g_difficulty, sizeof(g_difficulty));
    ok &= LoadOrSaveData(&g_lastCityVisited, sizeof(g_lastCityVisited));
    ok &= LoadOrSaveStrings(g_cityNames, CITY_COUNT);
    ok &= LoadOrSaveData(&kTick, sizeof(kTick));
    ok &= LoadOrSaveData(&g_elapsedGameTicks, sizeof(g_elapsedGameTicks));
    ok &= LoadOrSaveData(&g_gameFlags, sizeof(g_gameFlags));
    if (mode == SV_LoadOld) {
        ok &= LoadOrSaveData(&g_oldPlayer, sizeof(g_oldPlayer));
    } else {
        ok &= LoadOrSaveData(&g_player, sizeof(g_player));
    }
    ok &= LoadOrSaveData(g_ships, sizeof(g_ships));
    ok &= LoadOrSaveData(g_cityStats, sizeof(g_cityStats));
    ok &= LoadOrSaveData(g_cities, sizeof(g_cities));
    if (mode == SV_LoadOld) {
        ok &= LoadOrSaveData(g_eventLog, SAVE_OLD_EVENT_LOG_ENTRIES * sizeof(g_eventLog[0]));
    } else {
        ok &= LoadOrSaveData(g_eventLog, sizeof(g_eventLog));
    }
    ok &= LoadOrSaveData(g_unkCityTimes, sizeof(g_unkCityTimes));
    ok &= LoadOrSaveData(g_warPeace, sizeof(g_warPeace));
    ok &= LoadOrSaveData(&g_elapsedGameTicks, sizeof(g_elapsedGameTicks));
    ok &= LoadOrSaveData(g_missions, sizeof(g_missions));
    ok &= LoadOrSaveData(g_deliveryMissions, sizeof(g_deliveryMissions));
    ok &= LoadOrSaveData(&g_logEventCount, sizeof(g_logEventCount));
    ok &= LoadOrSaveData(g_heightMap, sizeof(g_heightMap));
    ok &= LoadOrSaveData(g_featureMap, sizeof(g_featureMap));
    ok &= LoadOrSaveData(g_mapQuests, sizeof(g_mapQuests));
    ok &= LoadOrSaveData(g_mapFlags, sizeof(g_mapFlags));
    ok &= LoadOrSaveData(g_oldEventLog, sizeof(g_oldEventLog));
    ok &= LoadOrSaveData(&g_treasureShipCity, sizeof(g_treasureShipCity));
    ok &= LoadOrSaveData(&g_treasureShipCityIndex, sizeof(g_treasureShipCityIndex));
    ok &= LoadOrSaveData(g_topPirates, sizeof(g_topPirates));
    ok &= LoadOrSaveData(g_villainQuests, sizeof(g_villainQuests));
    ok &= LoadOrSaveData(&g_hintFlags, sizeof(g_hintFlags));
    ok &= LoadOrSaveData(&g_unkPersistedValue, sizeof(g_unkPersistedValue));
    ok &= LoadOrSaveData(&g_eraStartYear, sizeof(g_eraStartYear));
    ok &= LoadOrSaveData(g_cityLocations, sizeof(g_cityLocations));
    ok &= LoadOrSaveData(g_landCountMap, sizeof(g_landCountMap));
    ok &= LoadOrSaveData(&g_landingParty, sizeof(g_landingParty));
    ok &= LoadOrSaveData(&inputLogTime, sizeof(inputLogTime));
    if (g_bLoadingSave) {
        ResetInputLogTime(inputLogTime);
    }
    ok &= LoadOrSaveData(&g_inputLogTimerCounter, sizeof(g_inputLogTimerCounter));
    ok &= LoadOrSaveStrings(g_playerShipNames, FLEET_SIZE);
    ok &= LoadOrSaveData(&g_playerSkill, sizeof(g_playerSkill));
    if (g_playerSkill == -1) {
        g_playerSkill = PS_Fencing;
    }
    if (mode == SV_LoadOld) {
        memcpy(&g_player, &g_oldPlayer, sizeof(g_oldPlayer));
        memcpy(&g_player.startingNation, g_oldPlayer.startingNationOn, sizeof(g_oldPlayer.startingNationOn));
        for (int nation = 0; nation < 8; ++nation) {
            g_player.promotions[nation] &= 0xff;
        }
    }
    return ok;
}

string** GetSaveFilePath(char* saveName, string** pPath) {
    string* path = EmptySaveString();
    string_set((void**)&path, saveName);
    if (FindInSaveString(path, ':') < 0 && FindInSaveString(path, '\\') < 0 && FindInSaveString(path, '/') < 0
        && FindInSaveString(path, '.') < 0) {
        string* directory;
        string_setS((void**)&path, GetUserGameDirectory((void**)&directory));
        string_delete((void**)&directory);
        string_append((void**)&path, saveName);
        string_append((void**)&path, ".pirates_savegame");
    }
    string_setS2((void**)pPath, (void**)&path);
    ReleaseSaveString(path);
    return pPath;
}

bool CopySavedGame(char* srcSaveName, char* destSaveName, bool bShowFeedbackMessage) {
    HCURSOR oldCursor = ShowSaveWaitCursor();
    string* destPath = EmptySaveString();
    string* srcPath = EmptySaveString();
    string* path;
    AssignSaveString(srcPath, *GetSaveFilePath(srcSaveName, &path));
    ReleaseSaveString(path);
    AssignSaveString(destPath, *GetSaveFilePath(destSaveName, &path));
    ReleaseSaveString(path);
    bool ok = CopyFile((char*)srcPath, (char*)destPath, true) == 0;
    if (bShowFeedbackMessage) {
        struct1_setF(&g_struct1, ok ? "Game saved." : "ERROR saving game.");
        ShowTransientPopupMessage();
    }
    ReleaseSaveString(srcPath);
    ReleaseSaveString(destPath);
    SetCursor(oldCursor);
    return ok;
}

// The file: a header (description, the player's position, SAVE_FORMAT_MARKER) that the load menu reads alone, then
// the game state (LoadOrSaveGameCore).
bool SaveGame(char* saveName, char* confirmOverwriteGraphic, bool bShowFeedbackMessage) {
    HCURSOR oldCursor = ShowSaveWaitCursor();
    string* description = EmptySaveString();
    string* path = EmptySaveString();
    string* tmp;
    AssignSaveString(path, *GetSaveFilePath(saveName, &tmp));
    ReleaseSaveString(tmp);
    if (confirmOverwriteGraphic != NULL && DoesPathExist((char*)path)) {
        struct1_setF(&g_struct1, "Are you sure you want to overwrite this game?\n Yes\n No\n");
        WordWrap(32, 0);
        kRegionN = 0;
        if (UnkShowMsgOrAskPlayer(g_windowWidth2 / 4, g_windowHeight2 / 4 + 1, confirmOverwriteGraphic, 0, -1, NULL,
                                  NULL, -1, 0, 0) != 0) {
            ReleaseSaveString(path);
            SetCursor(oldCursor);
            return false;
        }
    }
    bool ok = stream_openFile(&g_stream, (char*)path, FM_Write, (eFileFlags)0, SAVE_STREAM_BUFFER_SIZE) == 0;
    struct1_setF(&g_struct1, "@PCNAME|", g_ssPlayerName, g_sPlayerName);
    int city = GetClosestCity(g_playerXPosLo, g_playerYPosLo, ALL_NATIONS, 9999, CF_Invisible);
    struct1_appendF(&g_struct1, "(@DIFFICULTY)|", g_difficulty);
    if (g_cityStats[city].xPosLo == g_playerXPosLo && g_cityStats[city].yPosLo == g_playerYPosLo) {
        struct1_appendF(&g_struct1, "in @CITYNAME|", g_cityNames[city]);
    } else {
        struct1_appendF(&g_struct1, "near @CITYNAME|", g_cityNames[city]);
    }
    struct1_appendF(&g_struct1, "@NUM @MONTH, @NUM", GetDayOfMonth(g_elapsedGameTicks),
                    g_elapsedGameTicks / TC_TicksPerMonth % 12,
                    g_elapsedGameTicks / 12 / TC_TicksPerMonth + g_eraStartYear);
    string_set((void**)&description, g_strBuffer);
    int length = description[-1].length;
    if (length < 0) {
        length = 0;
    } else if (length > SAVE_MAX_DESCRIPTION_LENGTH) {
        length = SAVE_MAX_DESCRIPTION_LENGTH;
    }
    ok &= stream_write(&g_stream, &length, 4) == 4;
    if (length > 0) {
        ok &= stream_write(&g_stream, description, length) == length;
    }
    ok &= stream_write(&g_stream, &g_playerXPosLo, 4) == 4;
    ok &= stream_write(&g_stream, &g_playerYPosLo, 4) == 4;
    int marker = SAVE_FORMAT_MARKER;
    ok &= stream_write(&g_stream, &marker, 4) == 4;
    g_bLoadingSave = 0;
    ok &= LoadOrSaveGameCore(SV_Save);
    ok &= stream_close(&g_stream) == 0;
    if (bShowFeedbackMessage) {
        struct1_setF(&g_struct1, ok ? "Game saved." : "ERROR saving game.");
        ShowTransientPopupMessage();
    }
    ReleaseSaveString(description);
    ReleaseSaveString(path);
    SetCursor(oldCursor);
    return ok;
}

// With bHeaderOnly, reads the description into g_strBuffer and the position, and leaves the game alone. A full load
// returns true even when it failed; only the message says so.
bool LoadSavedGame(int* pXPosLo, char* saveName, int bHeaderOnly, bool bShowFeedbackMessage, int* pYPosLo) {
    HCURSOR oldCursor = ShowSaveWaitCursor();
    string* path;
    strcpy(g_strBuffer, (char*)*GetSaveFilePath(saveName, &path));
    ReleaseSaveString(path);
    if (DoesPathExist(g_strBuffer)
        && stream_openFile(&g_stream, g_strBuffer, FM_Read, (eFileFlags)0, SAVE_STREAM_BUFFER_SIZE) == 0) {
        int length;
        bool ok = stream_read(&g_stream, &length, 4) == 4;
        if (length < 0) {
            length = 0;
        } else if (length > SAVE_MAX_DESCRIPTION_LENGTH) {
            length = SAVE_MAX_DESCRIPTION_LENGTH;
        }
        g_strBuffer[0] = '\0';
        if (length > 0) {
            ok &= stream_read(&g_stream, g_strBuffer, length) == length;
            g_strBuffer[length] = '\0';
        }
        int xPosLo;
        int yPosLo;
        ok &= stream_read(&g_stream, &xPosLo, 4) == 4;
        ok &= stream_read(&g_stream, &yPosLo, 4) == 4;
        if (pXPosLo != NULL) {
            *pXPosLo = xPosLo;
        }
        if (pYPosLo != NULL) {
            *pYPosLo = yPosLo;
        }
        if (bHeaderOnly) {
            bool closed = stream_close(&g_stream) == 0;
            SetCursor(oldCursor);
            return closed & ok;
        }
        string* description = EmptySaveString();
        string_set((void**)&description, g_strBuffer);
        int index = 0;
        string* playerName;
        string_set((void**)&g_sPlayerName,
                   (char*)*string_setFromSubstringFromCharS((void**)&playerName, (void**)&description, &index, '|'));
        ReleaseSaveString(playerName);
        g_bLoadingSave = 1;
        ok &= stream_read(&g_stream, &g_difficulty, 4) == 4;
        int mode = SV_Load;
        if (g_difficulty != SAVE_FORMAT_MARKER) {
            mode = SV_LoadOld;
        }
        ok &= LoadOrSaveGameCore(mode);
        ok &= stream_close(&g_stream) == 0;
        if (g_eraStartYear == 0) {
            g_eraStartYear = SAVE_DEFAULT_ERA_START_YEAR;
        }
        if (g_distFromLandMap[58800] == 0) {
            InitializeMinDistFromCoastMap();
        }
        if (bShowFeedbackMessage) {
            struct1_setF(&g_struct1, ok ? "Game loaded." : "ERROR loading game.");
            ShowTransientPopupMessage();
        }
        ReleaseSaveString(description);
        SetCursor(oldCursor);
        return true;
    }
    struct1_setF(&g_struct1, "Empty");
    SetCursor(oldCursor);
    return false;
}

// A format word (written 0, ignored on load), the newest entry's index, the records, then the names.
void LoadOrSaveChampions(int* pNewestIndex, void* records, stringp* names, int count) {
    int format = 0;
    LoadOrSaveData(&format, sizeof(format));
    LoadOrSaveData(pNewestIndex, sizeof(*pNewestIndex));
    char* record = (char*)records;
    for (int i = 0; i < count; ++i) {
        LoadOrSaveData(record, SAVE_CHAMPION_RECORD_SIZE);
        record += SAVE_CHAMPION_RECORD_SIZE;
    }
    for (int i = 0; i < count; ++i) {
        LoadOrSaveStrings(names, count);
    }
}

// A missing file is not an error: the table stays as it is.
bool LoadChampions(char* fileName, int* pNewestIndex, void* records, stringp* names, int count) {
    string* path = EmptySaveString();
    string* directory;
    AssignSaveString(path, (string*)*GetUserGameDirectory((void**)&directory));
    ReleaseSaveString(directory);
    string_append((void**)&path, fileName);
    if (DoesPathExist((char*)path)) {
        if (stream_openFile(&g_stream, (char*)path, FM_Read, (eFileFlags)0, SAVE_STREAM_BUFFER_SIZE) != 0) {
            ReleaseSaveString(path);
            return false;
        }
        g_bLoadingSave = 1;
        LoadOrSaveChampions(pNewestIndex, records, names, count);
        stream_close(&g_stream);
    }
    ReleaseSaveString(path);
    return true;
}

bool SaveChampions(char* fileName, int newestIndex, void* records, stringp* names, int count) {
    string* path = EmptySaveString();
    string* directory;
    AssignSaveString(path, (string*)*GetUserGameDirectory((void**)&directory));
    ReleaseSaveString(directory);
    string_append((void**)&path, fileName);
    if (stream_openFile(&g_stream, (char*)path, FM_Write, (eFileFlags)0, SAVE_STREAM_BUFFER_SIZE) != 0) {
        ReleaseSaveString(path);
        return false;
    }
    g_bLoadingSave = 0;
    LoadOrSaveChampions(&newestIndex, records, names, count);
    stream_close(&g_stream);
    ReleaseSaveString(path);
    return true;
}
