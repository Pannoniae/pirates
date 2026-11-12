#include "game/NameTables.h"

#include <new>
#include <string.h>

#include "core/Remarks.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "core/VirtualStream.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "game/ShipSpawn.h"
#include "scene/TownScenery.h"

enum {
    SHIP_NAME_CLASSES = 3,  // merchant ships, warships, pirates
    SHIP_NAMES_PER_LIST = 64,
    LOCATION_NAME_NATIONS = NAT_Jesuit + 1,
    LOCATION_NAMES_PER_NATION = 20,
    PIRATE_NATIONS = NAT_Dutch + 1,
    PIRATE_NAMES_PER_NATION = 16,
};

#define NAME_COUNT(names) (sizeof(names) / sizeof((names)[0]))

// Not in GameGlobals.h yet (lead):
extern stringp g_locationNames[LOCATION_NAME_NATIONS * LOCATION_NAMES_PER_NATION];  // 4db678
extern int g_locationNamesUsed[LOCATION_NAME_NATIONS];                              // 4ca938
extern stringp g_nationalPirateNames[PIRATE_NAMES_PER_NATION][PIRATE_NATIONS];      // 4cae00
extern stream_vtbl stream_vtbl_1;                                                   // 2f5864
extern stream_vtbl g_assetFileVtbl;                                                 // 2f583c
extern stream_vtbl g_textFileVtbl;                                                  // 2f5814

// Wrong in core/String.h (lead):
void FUN_004f1c20(string** text);
void FUN_004f3ee0(wchar_t** dest, const wchar_t* text, int length);
// core/FileStream.h is being rewritten as class FileStream, the base of the file objects here (lead):
int stream_close(stream* file);
unsigned long stream_read(stream* file, void* dest, unsigned long byteCount);
unsigned long FUN_004f1220(stream* file, int distance, unsigned long moveMethod);
// Wrong in core/Remarks.h (lead):
void FUN_004f8110(stream* file);
void FUN_004f8250(stream* file);
int FUN_004f84d0(stream* file, string** line);
int FUN_004f85e0(stream* file, wchar_t** line);
// Wrong in core/VirtualStream.h (lead):
int FUN_004fe190(unsigned long byteCount, void* pack, void* packEntry, void* dest);
// Wrong in scene/TownScenery.h (lead):
void FUN_004ce190(string** line, stringp* name);

// AssetStream and TextFileStream (game/ShipSpawn.h) have no constructors, Open, ReadLine or Close yet; the original
// inlines them here, so they are written below as file statics.

// ArchiveEntry (game/ShipSpawn.h) has no field for the read position at +0x14 yet (lead).
static unsigned long NameArchiveEntryPosition(const ArchiveEntry* entry) {
    return *(const unsigned long*)&entry->unk0[20];
}

// GameTypes.h types the stream's vtable slots as ints; these are the two slots of the text file's vtable called here.
struct NameTablesTextFileVtbl {
    void* unk0[4];
    unsigned long (TextFileStream::*length)();
    void* unk5[2];
    unsigned long (TextFileStream::*seek)(int distance, int origin);
    void* unk8[2];
};

// The game's strings point at their characters, with a string header (capacity, length) in front; every empty
// string points at the one shared empty buffer, which is never freed.
static string* EmptyNameString() {
    return (string*)&g_emptyStr;
}

static void ReleaseNameText(void* text) {
    string* header = (string*)text - 1;
    if (header != NULL && header != &g_emptysStr) {
        delete[] header;
    }
}

static void AssignNameString(string*& dest, string* src) {
    int length = src[-1].length;
    if (length >= 0 && src != NULL && src != dest) {
        if (length == 0) {
            string_clear((void**)&dest);
        } else {
            string_setLength((void**)&dest, length);
            memmove(dest, src, length);
            ((char*)dest)[dest[-1].length] = '\0';
        }
    }
}

static void SetNameString(string*& dest, const char* src) {
    int length = strlen(src);
    if (length >= 0 && src != (char*)dest) {
        if (length == 0) {
            if (dest[-1].length != 0) {
                *(char*)dest = '\0';
                dest[-1].length = 0;
            }
        } else {
            string_setLength((void**)&dest, length);
            memmove(dest, src, length);
            ((char*)dest)[dest[-1].length] = '\0';
        }
    }
}

// Builds "<base><language suffix>.txt", the name of a text file in the language pack.
static __forceinline void MakeNameFilePath(string*& path, char* baseName) {
    string* suffix;
    string* withSuffix;
    string* fileName;
    FUN_004ce080(&g_struct1, (void**)&suffix);
    string_concatCS(baseName, (void**)&withSuffix, (void**)&suffix);
    string_concatSC((void**)&withSuffix, (void**)&fileName, ".txt");
    AssignNameString(path, fileName);
    ReleaseNameText(fileName);
    ReleaseNameText(withSuffix);
    ReleaseNameText(suffix);
}

static void InitNameAssetFile(AssetStream& file) {
    file.vtbl = &g_assetFileVtbl;
    file.handle = NULL;
    memset(file.handle2, 0, sizeof(file.handle2));
    file.pMemoryMap = NULL;
    file.field_10 = 0;
    file.pMemory = NULL;
    file._virtual = NULL;
    file.pssFilePath = &g_emptyStr;
    file.pArchive = NULL;
    file.pEntry = NULL;
}

static void DestroyNameAssetFile(AssetStream& file) {
    file.vtbl = &g_assetFileVtbl;
    FUN_004f4de0(&file);
    file.vtbl = &stream_vtbl_1;
    stream_close(&file);
    ReleaseNameText(file.pssFilePath);
}

static void InitNameTextFile(TextFileStream& file) {
    InitNameAssetFile(file);
    file.vtbl = &g_textFileVtbl;
    file.bWide = 0;
    file.text = EmptyNameString();
    file.wideText = EmptyNameString();
    file.unk3C = 0;
    file.textStart = 0;
}

static void OpenNameTextFile(TextFileStream& file, string* path) {
    if (FUN_004f4b20(&file, (char*)path, FM_Read, (eFileFlags)0, 0) == 0) {
        FUN_004f8110(&file);
        if (file.pEntry != NULL) {
            file.textStart = NameArchiveEntryPosition(file.pEntry);
        } else {
            file.textStart = FUN_004f1220(&file, 0, FILE_CURRENT);
        }
        if (file.mode == FM_Read) {
            FUN_004f8250(&file);
        }
    }
}

static bool NameTextFileAtEnd(TextFileStream& file) {
    const NameTablesTextFileVtbl* vtbl = (const NameTablesTextFileVtbl*)file.vtbl;
    unsigned long position = (file.*vtbl->seek)(0, FILE_CURRENT);
    return position >= (file.*vtbl->length)();
}

// One line, without leading and trailing white space; a UTF-16 file's lines are converted to the code page.
static __forceinline void ReadNameLine(TextFileStream& file, string*& line) {
    if (file.bWide == 1) {
        wchar_t* wideLine = (wchar_t*)&g_emptyStr;
        FUN_004f85e0(&file, &wideLine);
        if (wideLine != NULL) {
            int length = wcslen(wideLine);
            if (length >= 0) {
                wchar_t* wideCopy;
                FUN_004f3ee0(&wideCopy, wideLine, length);
                string* converted = EmptyNameString();
                string_format((void**)&converted, "%S", wideCopy);
                AssignNameString(line, converted);
                ReleaseNameText(converted);
                ReleaseNameText(wideCopy);
            }
        }
        ReleaseNameText(wideLine);
    } else {
        FUN_004f84d0(&file, &line);
    }
    FUN_004f1c20(&line);
    string_trimEnd((void**)&line);
}

static void CloseNameTextFile(TextFileStream& file) {
    ReleaseNameText(file.text);
    file.text = EmptyNameString();
    ReleaseNameText(file.wideText);
    file.wideText = EmptyNameString();
    FUN_004f4de0(&file);
}

// The name lists in PirateNames: lines up to the next list fill names[0], names[stride], ... until count names are
// read or the file ends. Headers and comments are skipped, not counted.
static __forceinline void ReadPirateNameList(TextFileStream& file, string*& line, stringp* names, size_t count,
                                              int stride) {
    stringp* end = names + count * stride;
    for (stringp* name = names; !NameTextFileAtEnd(file) && name < end;) {
        ReadNameLine(file, line);
        char first = *(char*)line;
        if (line[-1].length != 0 && first != ';' && first != '#') {
            string** text = &name->pssStr;
            name += stride;
            string_set((void**)text, (char*)line);
        }
    }
}

void LoadCityLocations() {
    AssetStream file;
    InitNameAssetFile(file);
    FUN_004f4b20(&file, "cityloc.dta", FM_Read, (eFileFlags)0, 0x8000);
    if (file.pEntry == NULL) {
        stream_read(&file, g_cityLocations, sizeof(g_cityLocations));
    } else {
        FUN_004fe190(sizeof(g_cityLocations), file.pArchive, file.pEntry, g_cityLocations);
    }
    DestroyNameAssetFile(file);
}

void LoadCityNames() {
    string* line = EmptyNameString();
    TextFileStream file;
    InitNameTextFile(file);
    MakeNameFilePath(line, "CityNames");
    OpenNameTextFile(file, line);
    stringp* name = g_cityNames;
    while (!NameTextFileAtEnd(file)) {
        ReadNameLine(file, line);
        char first = *(char*)line;
        if (line[-1].length != 0 && first != '#' && first != ';') {
            FUN_004ce190(&line, name);
            name++;
        }
    }
    CloseNameTextFile(file);
    textFileStream_dtor(&file);
    ReleaseNameText(line);
}

void LoadShipNames() {
    TextFileStream file;
    InitNameTextFile(file);
    string* line = EmptyNameString();
    int shipClass = -1;
    int index = 0;
    MakeNameFilePath(line, "ShipNames");
    OpenNameTextFile(file, line);
    // The lists are in nation order, SHIP_NAME_CLASSES lists per nation, each opened by a '#' header.
    int nationList = 0;
    do {
        ReadNameLine(file, line);
        char first = *(char*)line;
        if (line[-1].length != 0 && first != ';') {
            if (first == '#') {
                if (++shipClass >= SHIP_NAME_CLASSES) {
                    shipClass = 0;
                    nationList += SHIP_NAME_CLASSES;
                }
                index = 0;
            } else {
                FUN_004ce190(&line, &g_shipNames[(nationList + shipClass) * SHIP_NAMES_PER_LIST + index]);
                index++;
            }
        }
    } while (nationList <= NAT_Pirate * SHIP_NAME_CLASSES);
    CloseNameTextFile(file);
    ReleaseNameText(line);
    textFileStream_dtor(&file);
}

void NamePlayerShipsRevenge() {
    struct1_setF(&g_struct1, "Revenge");
    for (int i = 0; i < FLEET_SIZE; i++) {
        SetNameString(g_playerShipNames[i].pssStr, g_strBuffer);
    }
}

void LoadLocationNames() {
    TextFileStream file;
    InitNameTextFile(file);
    string* line = EmptyNameString();
    int index = 0;
    MakeNameFilePath(line, "Location_Names");
    OpenNameTextFile(file, line);
    // One list per nation, each opened by a '#' header.
    int list = -LOCATION_NAMES_PER_NATION;
    do {
        ReadNameLine(file, line);
        char first = *(char*)line;
        if (line[-1].length != 0 && first != ';') {
            if (first == '#') {
                list += LOCATION_NAMES_PER_NATION;
                index = 0;
            } else {
                FUN_004ce190(&line, &g_locationNames[list + index]);
                index++;
            }
        }
    } while (list <= NAT_Jesuit * LOCATION_NAMES_PER_NATION);
    CloseNameTextFile(file);
    memset(g_locationNamesUsed, 0, sizeof(g_locationNamesUsed));
    ReleaseNameText(line);
    textFileStream_dtor(&file);
}

void LoadPirateNames() {
    TextFileStream file;
    InitNameTextFile(file);
    string* line = EmptyNameString();
    MakeNameFilePath(line, "PirateNames");
    OpenNameTextFile(file, line);
    ReadPirateNameList(file, line, g_topPirateNames, NAME_COUNT(g_topPirateNames), 1);
    ReadPirateNameList(file, line, &g_nationalPirateNames[0][NAT_Spanish], PIRATE_NAMES_PER_NATION, PIRATE_NATIONS);
    ReadPirateNameList(file, line, &g_nationalPirateNames[0][NAT_English], PIRATE_NAMES_PER_NATION, PIRATE_NATIONS);
    ReadPirateNameList(file, line, &g_nationalPirateNames[0][NAT_French], PIRATE_NAMES_PER_NATION, PIRATE_NATIONS);
    ReadPirateNameList(file, line, &g_nationalPirateNames[0][NAT_Dutch], PIRATE_NAMES_PER_NATION, PIRATE_NATIONS);
    ReadPirateNameList(file, line, g_evilNames, NAME_COUNT(g_evilNames), 1);
    ReadPirateNameList(file, line, g_criminalNames, NAME_COUNT(g_criminalNames), 1);
    CloseNameTextFile(file);
    ReleaseNameText(line);
    textFileStream_dtor(&file);
}
