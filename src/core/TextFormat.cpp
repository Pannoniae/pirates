#include "core/TextFormat.h"

#include <locale.h>
#include <new>
#include <stdlib.h>
#include <string.h>

#include "core/Containers.h"
#include "core/FileStream.h"
// core/Remarks.h uses IntMap without declaring it (lead).
struct IntMap;
#include "core/Remarks.h"
#include "core/String.h"
#include "core/VirtualStream.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"

#ifndef WM_WTSSESSION_CHANGE
#define WM_WTSSESSION_CHANGE 0x02B1
#endif
#ifndef WTS_SESSION_LOGON
#define WTS_SESSION_LOGON 0x5
#define WTS_SESSION_LOGOFF 0x6
#endif

// Not in a header yet (lead): the application object behind g_pApp (core/String's range), as the window
// procedure uses it.
class GameApp {
public:
    virtual void UnkSlot0() = 0;
    virtual void UnkSlot1() = 0;
    virtual bool HandleMessage(LRESULT* result, HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) = 0;
    virtual void OnActivate() = 0;
    virtual void OnDeactivate() = 0;
    virtual void OnDestroy() = 0;
    virtual void OnSessionLogoff() = 0;
    virtual void OnSessionLogon() = 0;

    bool m_bActive;
    bool m_unk5;
    bool m_bLoggedOff;
    DWORD m_windowStyle;
    DWORD m_windowExStyle;
    unsigned char m_unk10[60];
    HINSTANCE m_hInstance;
    HMODULE m_hWtsApi;  // wtsapi32.dll, for the session notifications
    HWND m_hWnd;
};

// Not in GameGlobals.h yet (lead):
extern GameApp* g_pApp;                         // 4cacd4
extern NiTArray<AssetIndex*>* g_pAssetIndexes;  // 4cacdc
extern AssetIndex* g_pBaseAssetIndex;           // 4cace0
extern LONG g_openAssetStreams;                 // 4cace4
extern char g_bAssetIndexesFirst;               // 4cacf8
extern StringTable* g_pStringTable;             // 4cad04
extern Mutex g_assetMutex;                      // 326c18
extern String g_emptyString;                    // 326c14
extern String g_numberText;                     // 326c20
extern void* g_iniGroupListVtbl;                // 3108ac

// Wrong in core/String.h (lead):
int FUN_004f40c0(GameApp* app, int exitCode);
void FUN_004f4210(GameApp* app, SIZE* windowSize, int clientWidth, int clientHeight);
// Wrong in battle/BattleShipMotion.h (lead):
String* FUN_00476050(String* left, const String* text, int count);
// Wrong in render/HudDraw.h (lead):
String* FUN_004b1130(const String* lhs, String* result, const String* rhs);
// Wrong in render/ShipShaders.h (lead):
AssetIndex* FUN_004d4b00(void* memory, unsigned int unkArg0, unsigned int unkArg1, unsigned int unkArg2,
                         unsigned int unkArg3, unsigned int unkArg4);
// Wrong in core/VirtualStream.h (lead): the strings are String.
int StringTable_Open(String* path, StringTable* table, bool useBlockCache, bool makeCurrent);
bool StringTable_Lookup(StringTable* table, unsigned int keyHash, String* out);
// Not in core/Remarks.h any more (lead): u110's text formatter helpers and the string table's constructor and
// destructor.
void TextFormatter_ClearVariables(TextFormatter* formatter);
void TextVariable_AddValue(TextVariable* variable, char** value);
int __cdecl CompareVariableNamesDescending(const void* a, const void* b);
StringTable* FUN_004f7f80(void* memory);
void FUN_004f7ed0(StringTable* table);

enum {
    FF_UNK_4 = 4,  // added when a path is tried on disk before the asset indexes
    TEXT_CAPACITY = 4095,
};

static const char s_windowClassName[] = "WinClass_FXS";

// ---- The game window

bool CreateGameWindow(GameApp* app, HINSTANCE hInstance, const char* title, int clientWidth, int clientHeight,
                      HICON icon, HICON smallIcon, bool fullscreen)
{
    WNDCLASSEXA windowClass;
    memset(&windowClass, 0, sizeof(windowClass));
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS | CS_OWNDC;
    windowClass.lpfnWndProc = WndProc;
    windowClass.hInstance = hInstance;
    windowClass.hIcon = icon;
    windowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.lpszClassName = s_windowClassName;
    windowClass.hIconSm = smallIcon;
    if (RegisterClassExA(&windowClass) != 0) {
        app->m_windowExStyle = WS_EX_APPWINDOW;
        app->m_windowStyle = fullscreen ? WS_POPUP | WS_VISIBLE
                                        : WS_VISIBLE | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
        SIZE windowSize;
        FUN_004f4210(app, &windowSize, clientWidth, clientHeight);
        app->m_hWnd = CreateWindowExA(app->m_windowExStyle, s_windowClassName, title, app->m_windowStyle,
                                      windowSize.cx / 8, windowSize.cy / 8, windowSize.cx, windowSize.cy, NULL, NULL,
                                      hInstance, NULL);
        if (app->m_hWnd != NULL) {
            app->m_hInstance = hInstance;
        }
    }
    return app->m_hWnd != NULL;
}

typedef BOOL(WINAPI* WtsUnRegisterSessionNotificationFn)(HWND hWnd);

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    LRESULT result;
    if (g_pApp->HandleMessage(&result, hWnd, msg, wParam, lParam)) {
        return result;
    }
    switch (msg) {
    case WM_CREATE:
        return 0;
    case WM_DESTROY:
        g_pApp->OnDestroy();
        if (g_pApp->m_hWtsApi != NULL) {
            WtsUnRegisterSessionNotificationFn unregister = (WtsUnRegisterSessionNotificationFn)GetProcAddress(
                g_pApp->m_hWtsApi, "WTSUnRegisterSessionNotification");
            if (unregister != NULL) {
                unregister(g_pApp->m_hWnd);
            }
            FreeLibrary(g_pApp->m_hWtsApi);
            g_pApp->m_hWtsApi = NULL;
        }
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wParam) != WA_INACTIVE && HIWORD(wParam) == 0) {
            if (!g_pApp->m_bActive) {
                g_pApp->m_bActive = true;
                g_pApp->OnActivate();
            }
        } else if (g_pApp->m_bActive) {
            g_pApp->m_bActive = false;
            g_pApp->OnDeactivate();
        }
        return 0;
    case WM_CLOSE:
        FUN_004f40c0(g_pApp, 0);
        break;
    case WM_WTSSESSION_CHANGE:
        if (wParam == WTS_SESSION_LOGON) {
            if (g_pApp->m_bLoggedOff) {
                g_pApp->m_bLoggedOff = false;
                g_pApp->OnSessionLogon();
            }
            return 0;
        }
        if (wParam == WTS_SESSION_LOGOFF) {
            if (!g_pApp->m_bLoggedOff) {
                g_pApp->m_bLoggedOff = true;
                g_pApp->OnSessionLogoff();
            }
            return 0;
        }
        break;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ---- Assets

// AssetStream (game/ShipSpawn.h) types its entry as ArchiveEntry and its archive as void*; they are
// core/VirtualStream's AssetEntry and FpkArchive (lead).
static AssetEntry* StreamEntry(const AssetStream* file)
{
    return (AssetEntry*)file->m_pEntry;
}

static const String* EntryName(const AssetEntry* entry)
{
    return &entry->name;
}

// The folder (ending in a backslash) or the archive the entry is in.
static const String* EntryContainer(const AssetEntry* entry)
{
    return entry->container != NULL ? entry->container : &g_emptyString;
}

// AssetStream does not declare OpenArchivedAsset as a member yet; until it does, this sets the stream's
// protected mode (lead).
struct AssetStreamModeAccess : AssetStream {
    static void SetMode(AssetStream* file, eFileMode mode)
    {
        file->*(&AssetStreamModeAccess::m_mode) = mode;
    }
};

// A path with a directory in it is looked for on disk before the asset indexes, unless they come first.
static bool AssetPathIsOnDisk(const char* path)
{
    return !g_bAssetIndexesFirst && (strchr(path, '\\') != NULL || strchr(path, '/') != NULL);
}

int AssetStream::Open(const char* path, eFileMode mode, eFileFlags flags, int bufferSize)
{
    g_assetMutex.Lock();
    int result = FR_OpenFailed;
    if (path != NULL) {
        bool triedDisk = false;
        if (AssetPathIsOnDisk(path)) {
            result = FileStream::Open(path, mode, (eFileFlags)(flags | FF_UNK_4), bufferSize);
            triedDisk = true;
        }
        if (result != FR_Ok) {
            AssetEntry* entry;
            if (g_pBaseAssetIndex != NULL && (entry = FindAsset(path, (FpkArchive**)&m_pArchive)) != NULL) {
                result = OpenArchivedAsset(this, entry, (FpkArchive*)m_pArchive, mode, flags, bufferSize, false);
                if (m_pArchive != NULL) {
                    SetPath(path);
                    if (triedDisk && result != FR_Ok) {
                        SetLastError(ERROR_FILE_NOT_FOUND);
                    }
                }
            } else if (!triedDisk) {
                result = FileStream::Open(path, mode, flags, bufferSize);
            } else {
                SetLastError(ERROR_FILE_NOT_FOUND);
            }
        }
        if (result == FR_Ok) {
            g_openAssetStreams++;
        }
    }
    ReleaseMutex(g_assetMutex.m_handle);
    return result;
}

int OpenArchivedAsset(AssetStream* file, AssetEntry* entry, FpkArchive* archive, eFileMode mode, eFileFlags flags,
                      int bufferSize, bool lock)
{
    if (lock) {
        g_assetMutex.Lock();
    }
    file->m_pArchive = archive;
    if (archive == NULL) {
        file->m_pArchive = FindAssetArchive(entry);
    }
    int result;
    if (file->m_pArchive != NULL) {
        if (mode != FM_Read) {
            result = FR_BadMode;
            goto done;
        }
        AssetStreamModeAccess::SetMode(file, FM_Read);
        file->SetPath(EntryName(entry)->m_chars);
        file->m_pEntry = (ArchiveEntry*)entry;
        result = FR_Ok;
    } else {
        // A loose file: its path is the folder's root, the folder and the name.
        String path;
        String withFolder;
        String fullPath;
        path = *FUN_004b1130(string_concatCS(entry->path.m_chars, &withFolder, EntryContainer(entry)), &fullPath,
                             EntryName(entry));
        fullPath.Free();
        withFolder.Free();
        result = file->FileStream::Open(path.m_chars, mode, flags, bufferSize);
        if (result != FR_Ok) {
            goto done;
        }
    }
    entry->unk24++;
done:
    if (lock) {
        if (result == FR_Ok) {
            g_openAssetStreams++;
        }
        ReleaseMutex(g_assetMutex.m_handle);
    }
    return result;
}

int AssetStream::Close()
{
    int result = 0;
    if (!IsOpen()) {
        return 0;
    }
    AssetEntry* entry = StreamEntry(this);
    if (entry != NULL) {
        entry->position = 0;
        m_pEntry = NULL;
        m_pArchive = NULL;
        m_path.Clear();
    } else {
        result = FileStream::Close();
    }
    InterlockedDecrement(&g_openAssetStreams);
    return result;
}

DWORD AssetStream::GetLength()
{
    if (m_pEntry != NULL) {
        return StreamEntry(this)->size;
    }
    return FileStream::GetLength();
}

bool IsAssetStreamOpen(AssetStream* file)
{
    if (file->m_pEntry != NULL) {
        return true;
    }
    return file->GetHandle() != NULL;
}

unsigned long SeekAssetStream(AssetStream* file, long distance, unsigned long method)
{
    if (file->m_pEntry != NULL) {
        return AssetEntry_Seek(distance, method, StreamEntry(file));
    }
    return file->FileStream::Seek(distance, method);
}

unsigned long ReadAssetStream(AssetStream* file, void* dest, unsigned long byteCount)
{
    if (file->m_pEntry != NULL) {
        return ((FpkArchive*)file->m_pArchive)->ReadEntry(byteCount, StreamEntry(file), dest);
    }
    return file->FileStream::Read(dest, byteCount);
}

bool AssetExists(const char* path)
{
    bool triedDisk = false;
    if (AssetPathIsOnDisk(path)) {
        triedDisk = true;
        if (DoesPathExist(path)) {
            return true;
        }
    }
    if (g_pBaseAssetIndex != NULL && FindAsset(path, NULL) != NULL) {
        return true;
    }
    if (triedDisk) {
        return false;
    }
    return DoesPathExist(path);
}

unsigned long* ReadAssetFile(const char* path, eFileFlags flags)
{
    bool triedDisk = false;
    unsigned long* data = NULL;
    if (AssetPathIsOnDisk(path)) {
        triedDisk = true;
        data = ReadAllBytes(path, flags);
        if (data != NULL) {
            return data;
        }
    }
    if (g_pBaseAssetIndex != NULL && FindAsset(path, NULL) != NULL) {
        AssetStream file;
        file.m_pArchive = NULL;
        file.m_pEntry = NULL;
        file.Open(path, FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
        if (IsAssetStreamOpen(&file)) {
            unsigned long read = 0;
            unsigned long length = file.GetLength();
            if (length != 0) {
                data = (unsigned long*)operator new(length + sizeof(unsigned long));
                if (data != NULL) {
                    *data = length;
                    read = ReadAssetStream(&file, data + 1, length);
                }
            }
            file.Close();
            if (read == 0 && data != NULL) {
                operator delete[](data);
                data = NULL;
            }
        }
        return data;
    }
    if (!triedDisk) {
        return ReadAllBytes(path, flags);
    }
    return data;
}

int CopyAssetFile(const char* srcPath, const char* destPath, bool overwrite)
{
    if (!overwrite && DoesPathExist(destPath)) {
        SetLastError(ERROR_FILE_EXISTS);
        return 2;
    }
    bool triedDisk = false;
    if (AssetPathIsOnDisk(srcPath)) {
        triedDisk = true;
        if (CopyFileA(srcPath, destPath, !overwrite)) {
            return 0;
        }
    }
    if (g_pBaseAssetIndex == NULL) {
        if (!triedDisk) {
            return CopyFileA(srcPath, destPath, !overwrite) ? 0 : 1;
        }
        return 1;
    }
    AssetEntry* entry = FindAsset(srcPath, NULL);
    if (entry != NULL && entry->container != NULL &&
        EntryContainer(entry)->m_chars[EntryContainer(entry)->Length() - 1] != '\\') {
        // In an archive: read it whole and write it out.
        FileStream file;
        int result = file.Open(destPath, FM_Write, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
        if (result == FR_Ok) {
            result = 1;
            unsigned long* data = ReadAssetFile(srcPath, (eFileFlags)0);
            if (data != NULL) {
                if (file.Write(data + 1, *data) == *data) {
                    result = 0;
                }
                operator delete[](data);
            }
            file.Close();
        }
        return result;
    }
    if (triedDisk) {
        return 1;
    }
    if (entry != NULL) {
        String path;
        string_concatCS(EntryContainer(entry)->m_chars, &path, EntryName(entry));
        return CopyFileOnDisk(path.m_chars, destPath, overwrite);
    }
    return CopyFileOnDisk(srcPath, destPath, overwrite);
}

AssetIndex* MountAssetIndex(unsigned int unkArg0, unsigned int unkArg1)
{
    AssetIndex* index = NULL;
    if (g_pAssetIndexes == NULL) {
        g_pAssetIndexes = new NiTArray<AssetIndex*>;
    }
    void* memory = operator new(sizeof(AssetIndex));
    if (memory != NULL) {
        index = FUN_004d4b00(memory, unkArg0, unkArg1, 0, 0, 0);
    }
    g_pAssetIndexes->Add(index);
    return index;
}

void UnmountAssetIndex(AssetIndex* index)
{
    NiTArray<AssetIndex*>* indexes = g_pAssetIndexes;
    if (indexes == NULL) {
        return;
    }
    for (unsigned int i = 0; i < indexes->GetAllocatedSize(); i++) {
        if (indexes->GetAt(i) == index) {
            indexes->RemoveAt(i);
            delete index;
            g_pAssetIndexes->Compact();
            return;
        }
    }
}

void UnmountAllAssetIndexes(bool freeList)
{
    if (g_pAssetIndexes != NULL) {
        for (unsigned int i = 0; i < g_pAssetIndexes->GetSize(); i++) {
            AssetIndex* index = g_pAssetIndexes->GetAt(i);
            if (index != NULL) {
                delete index;
            }
        }
        g_pAssetIndexes->RemoveAll();
    }
    if (freeList && g_pAssetIndexes != NULL) {
        delete g_pAssetIndexes;
        g_pAssetIndexes = NULL;
    }
}

static AssetEntry* FindAssetIn(AssetIndex* index, const char* path, FpkArchive** archive)
{
    AssetEntry* entry = NULL;
    if (*path != '\0') {
        entry = index->Find(path);
    }
    if (archive != NULL) {
        *archive = index->FindArchive(entry);
    }
    return entry;
}

// The mounted indexes are searched last mounted first, then the base index.
AssetEntry* FindAsset(const char* path, FpkArchive** archive)
{
    if (path != NULL && *path != '\0') {
        if (g_pAssetIndexes != NULL) {
            for (int i = (int)g_pAssetIndexes->GetSize() - 1; i >= 0; i--) {
                AssetEntry* entry = FindAssetIn(g_pAssetIndexes->GetAt(i), path, archive);
                if (entry != NULL) {
                    return entry;
                }
            }
        }
        if (g_pBaseAssetIndex != NULL) {
            AssetEntry* entry = FindAssetIn(g_pBaseAssetIndex, path, archive);
            if (entry != NULL) {
                return entry;
            }
        }
    }
    if (archive != NULL) {
        *archive = NULL;
    }
    return NULL;
}

FpkArchive* FindAssetArchive(AssetEntry* entry)
{
    if (g_pAssetIndexes != NULL) {
        for (int i = (int)g_pAssetIndexes->GetSize() - 1; i >= 0; i--) {
            FpkArchive* archive = g_pAssetIndexes->GetAt(i)->FindArchive(entry);
            if (archive != NULL) {
                return archive;
            }
        }
    }
    return g_pBaseAssetIndex->FindArchive(entry);
}

// ---- The text formatter

static bool TextTranslates(const TextFormatter* formatter)
{
    return g_pStringTable != NULL && formatter->m_language != LANGUAGE_ENGLISH_US;
}

static void DeleteStringTable(TextFormatter* formatter)
{
    StringTable* table = formatter->m_stringTable;
    if (table != NULL) {
        FUN_004f7ed0(table);
        operator delete(table);
        formatter->m_stringTable = NULL;
    }
}

static void ReserveText(String* text, int capacity)
{
    int length = text->Length();
    if (text->Capacity() < capacity) {
        text->Reallocate(capacity);
    }
    text->Header()->length = capacity;
    text->Header()->length = length;
}

static void SwapTexts(String** a, String** b)
{
    String* t = *a;
    *a = *b;
    *b = t;
}

// The first count characters of text.
static String LeftOfText(const String& text, int count)
{
    if (count < 0) {
        count = 0;
    }
    int length = text.Length();
    if (count > length) {
        count = length;
    }
    if (length < 0) {
        count = 0;
    }
    if (count == length) {
        return text;
    }
    return String(text.m_chars, count);
}

// A name record's text: stringp::pssStr is the game's String (lead).
static const String& RecordText(const stringp* record)
{
    return *(const String*)&record->pssStr;
}

TextFormatter::TextFormatter()
{
    ReserveText(&m_format, TEXT_CAPACITY);
    ReserveText(&m_text, TEXT_CAPACITY);
    m_language = LANGUAGE_ENGLISH_US;
    m_stringTable = NULL;
    m_outputSize = 0;
    m_output = NULL;
    m_tokenPrefix = '@';
    setlocale(LC_CTYPE, "");
}

// Reads the tokens from text.ini: a [group] per token, its Type = __NUM ... __PLUR (anything else is a __STR), and
// for a __VAR its Value lines.
bool TextFormatter::LoadTokens(const char* iniPath)
{
    String text;
    IniFile ini;
    ini.groups.field_0 = (int)&g_iniGroupListVtbl;
    ini.groups.array = NULL;
    ini.groups.capacity = 0;
    ini.groups.count = 0;
    ini.groups.count2 = 0;
    ini.groups.field_14 = 1;
    bool loaded = iniPath != NULL;
    if (loaded && (loaded = IniFile_Load(&ini, iniPath)) != false) {
        TextFormatter_ClearVariables(this);
        for (int i = 0; i < ini.groups.count; i++) {
            TextVariable* variable = new TextVariable;
            if (i >= 0 && i < ini.groups.count) {
                text = ((IniGroup*)ini.groups.array[i])->name;
            }
            variable->name = text.m_chars;
            IniFile_SetGroup(&ini, text.m_chars);
            IniFile_GetString(&ini, "Type", &text.m_chars);
            if (_stricmp(text.m_chars, "__NUM") == 0) {
                variable->kind = TTK_NUMBER;
            } else if (_stricmp(text.m_chars, "__STR") == 0) {
                variable->kind = TTK_STRING;
            } else if (_stricmp(text.m_chars, "__CHAR") == 0) {
                variable->kind = TTK_CHAR;
            } else if (_stricmp(text.m_chars, "__VAR") == 0) {
                variable->kind = TTK_LIST;
                IniGroup* group = ini.current;
                text = "Value";
                for (unsigned int k = 0; k < (unsigned int)group->keys.count; k++) {
                    IniKey* key = (IniKey*)group->keys.array[k];
                    if (_stricmp(text.m_chars, key->name) == 0) {
                        string_unescape((String*)&key->value);
                        TextVariable_AddValue(variable, &key->value);
                    }
                }
            } else if (_stricmp(text.m_chars, "__GEN") == 0) {
                variable->kind = TTK_GENERIC;
            } else if (_stricmp(text.m_chars, "__PER") == 0) {
                variable->kind = TTK_PERSON;
            } else if (_stricmp(text.m_chars, "__MALE") == 0) {
                variable->kind = TTK_MALE;
            } else if (_stricmp(text.m_chars, "__MP") == 0) {
                variable->kind = TTK_MALE_PLURAL;
            } else if (_stricmp(text.m_chars, "__FEMALE") == 0) {
                variable->kind = TTK_FEMALE;
            } else if (_stricmp(text.m_chars, "__FP") == 0) {
                variable->kind = TTK_FEMALE_PLURAL;
            } else if (_stricmp(text.m_chars, "__NEUTER") == 0) {
                variable->kind = TTK_NEUTER;
            } else if (_stricmp(text.m_chars, "__NP") == 0) {
                variable->kind = TTK_NEUTER_PLURAL;
            } else if (_stricmp(text.m_chars, "__SING") == 0) {
                variable->kind = TTK_SINGULAR;
            } else if (_stricmp(text.m_chars, "__PLUR") == 0) {
                variable->kind = TTK_PLURAL;
            } else {
                variable->kind = TTK_STRING;
            }
            m_variables.Add(variable);
        }
        if (m_variables.GetEffectiveSize() != 0) {
            qsort(m_variables.GetBase(), m_variables.GetSize(), sizeof(TextVariable*),
                  CompareVariableNamesDescending);
        }
    }
    text.Free();
    IniFile_Destroy(&ini);
    return loaded;
}

void TextFormatter::SelectDefaultLanguage(bool useBlockCache)
{
    int language = LANGUAGE_ENGLISH_US;
    switch (PRIMARYLANGID(GetUserDefaultLangID())) {
    case LANG_GERMAN:
        language = LANGUAGE_GERMAN;
        break;
    case LANG_ENGLISH:
        language = LANGUAGE_ENGLISH_US;
        switch (SUBLANGID(GetUserDefaultLangID())) {
        case SUBLANG_ENGLISH_UK:
            if (HasStringTable(LANGUAGE_ENGLISH_UK)) {
                language = LANGUAGE_ENGLISH_UK;
            }
            break;
        case SUBLANG_ENGLISH_CAN:
            if (HasStringTable(LANGUAGE_ENGLISH_CANADA)) {
                language = LANGUAGE_ENGLISH_CANADA;
            }
            break;
        }
        break;
    case LANG_SPANISH:
        language = LANGUAGE_SPANISH;
        break;
    case LANG_FRENCH:
        language = LANGUAGE_FRENCH;
        break;
    case LANG_ITALIAN:
        language = LANGUAGE_ITALIAN;
        break;
    case LANG_DUTCH:
        language = LANGUAGE_DUTCH;
        break;
    case LANG_PORTUGUESE:
        language = LANGUAGE_PORTUGUESE;
        if (SUBLANGID(GetUserDefaultLangID()) == SUBLANG_PORTUGUESE_BRAZILIAN &&
            HasStringTable(LANGUAGE_PORTUGUESE_BRAZIL)) {
            language = LANGUAGE_PORTUGUESE_BRAZIL;
        }
        break;
    }
    if (!HasStringTable(language)) {
        language = LANGUAGE_ENGLISH_US;
    }
    SetLanguage(language, useBlockCache);
}

void TextFormatter::SetLanguage(int language, bool useBlockCache)
{
    String fileName;
    m_language = language;
    GetStringTableName(language, &fileName);
    if (fileName.Length() != 0 && AssetExists(fileName.m_chars)) {
        if (m_stringTable == NULL) {
            void* memory = operator new(sizeof(StringTable));
            m_stringTable = memory != NULL ? FUN_004f7f80(memory) : NULL;
        }
        if (StringTable_Open(&fileName, m_stringTable, useBlockCache, true) != STE_OK) {
            DeleteStringTable(this);
            g_pStringTable = NULL;
        }
    } else {
        DeleteStringTable(this);
    }
}

void TextFormatter::GetStringTableName(int language, String* name)
{
    switch (language) {
    case LANGUAGE_DUTCH:
        *name = "str_NLD.STR";
        return;
    case LANGUAGE_ENGLISH_US:
        *name = "str_ENU.STR";
        return;
    case LANGUAGE_ENGLISH_UK:
        *name = "str_ENG.STR";
        return;
    case LANGUAGE_ENGLISH_CANADA:
        *name = "str_ENC.STR";
        return;
    case LANGUAGE_FRENCH:
        *name = "str_FRA.STR";
        return;
    case LANGUAGE_GERMAN:
        *name = "str_DEU.STR";
        return;
    case LANGUAGE_ITALIAN:
        *name = "str_ITA.STR";
        return;
    case LANGUAGE_PORTUGUESE:
        *name = "str_PTG.STR";
        return;
    case LANGUAGE_PORTUGUESE_BRAZIL:
        *name = "str_PTB.STR";
        return;
    case LANGUAGE_SPANISH:
        *name = "str_ESP.STR";
        return;
    }
    name->Clear();
}

String TextFormatter::GetLanguageCode()
{
    String code;
    switch (m_language) {
    case LANGUAGE_DUTCH:
        code = "nld";
        break;
    case LANGUAGE_ENGLISH_US:
        code = "enu";
        break;
    case LANGUAGE_ENGLISH_UK:
        code = "eng";
        break;
    case LANGUAGE_ENGLISH_CANADA:
        code = "enc";
        break;
    case LANGUAGE_FRENCH:
        code = "fra";
        break;
    case LANGUAGE_GERMAN:
        code = "deu";
        break;
    case LANGUAGE_ITALIAN:
        code = "ita";
        break;
    case LANGUAGE_PORTUGUESE:
        code = "ptg";
        break;
    case LANGUAGE_PORTUGUESE_BRAZIL:
        code = "ptb";
        break;
    case LANGUAGE_SPANISH:
        code = "esp";
        break;
    }
    return code;
}

// A language with no string table name counts as present.
bool TextFormatter::HasStringTable(int language)
{
    String fileName;
    GetStringTableName(language, &fileName);
    return fileName.Length() == 0 || AssetExists(fileName.m_chars);
}

// The token the text starts with; a token matches when the text begins with its name.
int TextFormatter::FindVariable(const char* text)
{
    for (unsigned int i = 0; i < m_variables.GetSize(); i++) {
        const String& name = m_variables.GetAt(i)->name;
        if (_strnicmp(name.m_chars, text, name.Length()) == 0) {
            return (int)i;
        }
    }
    return -1;
}

const char* TextFormatter::SetText(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    return FormatV(format, args, false);
}

const char* TextFormatter::AppendText(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    return FormatV(format, args, true);
}

const char* TextFormatter::FormatV(const char* format, va_list args, bool append)
{
    String* out = &m_text;
    String* in = &m_format;
    *in = format;
    String* result = in;
    if (in->Length() != 0) {
        ExpandTokens(&in, &out, args);
        if (TextTranslates(this)) {
            Translate(&in, &out);
            ResolvePlaceholders(&in, &out);
        }
        result = out;
    }
    OnTextFormatted(result);
    if (m_output != NULL) {
        if (append) {
            strncat(m_output, result->m_chars, m_outputSize - strlen(m_output) - 1);
        } else {
            strncpy(m_output, result->m_chars, m_outputSize - 1);
        }
    }
    return result->m_chars;
}

static const char* GenderSuffix(int gender, bool plural)
{
    switch (gender) {
    case NG_MALE:
        return plural ? "__MALE_PLURAL" : "__MALE";
    case NG_FEMALE:
        return plural ? "__FEMALE_PLURAL" : "__FEMALE";
    case NG_NEUTER:
        return plural ? "__NEUTER_PLURAL" : "__NEUTER";
    }
    return NULL;
}

// The suffix of a name token's placeholder, from the token's kind and the record's gender and plural flag.
static const char* NamePlaceholderSuffix(int kind, const stringp* record)
{
    switch (kind) {
    case TTK_GENERIC:
        return GenderSuffix(record->field_0, record->field_4 != 0);
    case TTK_PERSON:
        if (record->field_0 == NG_FEMALE) {
            return "__FEMALE";
        }
        if (record->field_0 == NG_MALE) {
            return "__MALE";
        }
        return NULL;
    case TTK_MALE:
        return "__MALE";
    case TTK_FEMALE:
        return "__FEMALE";
    case TTK_NEUTER:
        return "__NEUTER";
    case TTK_MALE_PLURAL:
        return "__MALE_PLURAL";
    case TTK_FEMALE_PLURAL:
        return "__FEMALE_PLURAL";
    case TTK_NEUTER_PLURAL:
        return "__NEUTER_PLURAL";
    case TTK_SINGULAR:
        return GenderSuffix(record->field_0, false);
    case TTK_PLURAL:
        return GenderSuffix(record->field_0, true);
    }
    return NULL;
}

// Writes the text of in into out with each token replaced by its argument. To translate, an argument is kept aside
// instead and a placeholder written: @__NUM<n>, @__STR<n>, @__CHAR<n>, @<token><gender suffix><n>, with n the
// argument's number in its list. A number 1 stays in the text, so that the translation can agree with it.
void TextFormatter::ExpandTokens(String** in, String** out, va_list args)
{
    int position = (*in)->Find(m_tokenPrefix);
    if (position == -1) {
        SwapTexts(in, out);
        return;
    }
    m_numbers.RemoveAll();
    m_strings.RemoveAll();
    m_names.RemoveAll();
    (*out)->Clear();
    do {
        **out += LeftOfText(**in, position);
        **in = (*in)->Mid(position + 1, (*in)->Length() - (position + 1));

        int index = FindVariable((*in)->m_chars);
        if (index < 0) {
            (*out)->AppendChar(m_tokenPrefix);
        } else {
            TextVariable* variable = m_variables.GetAt(index);
            const String* value = NULL;
            switch (variable->kind) {
            case TTK_NUMBER: {
                int number = va_arg(args, int);
                if (!TextTranslates(this)) {
                    string_format(&g_numberText, "%d", number);
                    value = &g_numberText;
                } else if (number == 1) {
                    **out += "1";
                } else {
                    string_format(&g_numberText, "%d", m_numbers.GetSize());
                    m_numbers.Add(number);
                    (*out)->AppendChar(m_tokenPrefix);
                    **out += "__NUM";
                    value = &g_numberText;
                }
                break;
            }
            case TTK_STRING:
                if (TextTranslates(this)) {
                    string_format(&g_numberText, "%d", m_strings.GetSize());
                    String* text = new String;
                    *text = va_arg(args, const char*);
                    m_strings.AddFirstEmpty(text);
                    (*out)->AppendChar(m_tokenPrefix);
                    **out += "__STR";
                    value = &g_numberText;
                } else {
                    **out += va_arg(args, const char*);
                }
                break;
            case TTK_CHAR:
                if (TextTranslates(this)) {
                    string_format(&g_numberText, "%d", m_numbers.GetSize());
                    m_numbers.Add((char)va_arg(args, int));
                    (*out)->AppendChar(m_tokenPrefix);
                    **out += "__CHAR";
                    value = &g_numberText;
                } else {
                    (*out)->AppendChar((char)va_arg(args, int));
                }
                break;
            case TTK_LIST:
                value = (const String*)variable->values->field_4 + va_arg(args, int);
                break;
            case TTK_GENERIC:
            case TTK_PERSON:
            case TTK_MALE:
            case TTK_FEMALE:
            case TTK_NEUTER:
            case TTK_MALE_PLURAL:
            case TTK_FEMALE_PLURAL:
            case TTK_NEUTER_PLURAL:
            case TTK_SINGULAR:
            case TTK_PLURAL: {
                const stringp* record = &va_arg(args, stringp);
                if (!TextTranslates(this)) {
                    value = &RecordText(record);
                    break;
                }
                string_format(&g_numberText, "%d", m_names.GetSize());
                String* text = new String;
                *text = RecordText(record);
                if (variable->kind <= TTK_PERSON) {
                    m_names.Add(text);
                } else {
                    m_names.AddFirstEmpty(text);
                }
                (*out)->AppendChar(m_tokenPrefix);
                **out += variable->name;
                const char* suffix = NamePlaceholderSuffix(variable->kind, record);
                if (suffix != NULL) {
                    **out += suffix;
                }
                value = &g_numberText;
                break;
            }
            }
            if (value != NULL) {
                **out += *value;
            }
            int nameLength = m_variables.GetAt(index)->name.Length();
            **in = (*in)->Mid(nameLength, (*in)->Length() - nameLength);
        }
        position = (*in)->Find(m_tokenPrefix);
    } while (position != -1);
    if ((*in)->Length() != 0) {
        **out += **in;
    }
}

// Translates the text in out from the string table, looked up by a hash of the text, into in; copies it there
// unchanged when the table has no entry for it.
void TextFormatter::Translate(String** in, String** out)
{
    if (!TextTranslates(this)) {
        SwapTexts(in, out);
        return;
    }
    unsigned int hash = 0;
    for (const char* c = (*out)->m_chars; c != NULL && *c != '\0'; c++) {
        hash = hash * 33 + *c;
    }
    if (!StringTable_Lookup(g_pStringTable, hash, *in)) {
        **in = **out;
    }
}

// The length of the gender suffix a name placeholder starts with, 0 when none.
static int PlaceholderSuffixLength(const char* text)
{
    if (_strnicmp(text, "__NEUTER_PLURAL", 15) == 0) {
        return 15;
    }
    if (_strnicmp(text, "__NEUTER", 8) == 0) {
        return 8;
    }
    if (_strnicmp(text, "__MALE_PLURAL", 13) == 0) {
        return 13;
    }
    if (_strnicmp(text, "__MALE", 6) == 0) {
        return 6;
    }
    if (_strnicmp(text, "__FEMALE_PLURAL", 15) == 0) {
        return 15;
    }
    if (_strnicmp(text, "__FEMALE", 8) == 0) {
        return 8;
    }
    return 0;
}

// Fills the placeholders ExpandTokens left in the (translated) text of in with the arguments it kept aside.
void TextFormatter::ResolvePlaceholders(String** in, String** out)
{
    if (!TextTranslates(this)) {
        SwapTexts(in, out);
        return;
    }
    int position = (*in)->Find(m_tokenPrefix);
    if (position == -1) {
        SwapTexts(in, out);
        return;
    }
    (*out)->Clear();
    do {
        String left;
        **out += *FUN_00476050(&left, *in, position);
        left.Free();
        **in = (*in)->Mid(position + 1, (*in)->Length() - (position + 1));

        const char* text = (*in)->m_chars;
        if (_strnicmp(text, "__STR", 5) == 0) {
            String* string = m_strings.RemoveAt(text[5] - '0');
            **out += *string;
            delete string;
            **in = (*in)->Mid(6, (*in)->Length() - 6);
        } else if (_strnicmp(text, "__NUM", 5) == 0) {
            string_format(&g_numberText, "%d", m_numbers.GetBase()[text[5] - '0']);
            **out += g_numberText;
            **in = (*in)->Mid(6, (*in)->Length() - 6);
        } else if (_strnicmp(text, "__CHAR", 6) == 0) {
            (*out)->AppendChar((char)m_numbers.GetBase()[text[6] - '0']);
            **in = (*in)->Mid(7, (*in)->Length() - 7);
        } else {
            int index = FindVariable(text);
            if (index < 0) {
                (*out)->AppendChar(m_tokenPrefix);
            } else {
                int nameLength = m_variables.GetAt(index)->name.Length();
                **in = (*in)->Mid(nameLength, (*in)->Length() - nameLength);
                int suffixLength = PlaceholderSuffixLength((*in)->m_chars);
                String* name = m_names.RemoveAt((*in)->m_chars[suffixLength] - '0');
                **out += *name;
                delete name;
                **in = (*in)->Mid(suffixLength + 1, (*in)->Length() - (suffixLength + 1));
            }
        }
        position = (*in)->Find(m_tokenPrefix);
    } while (position != -1);
    if ((*in)->Length() != 0) {
        **out += **in;
    }
}
