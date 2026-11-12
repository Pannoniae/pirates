// CopyFileExA and its progress codes need NT 4 or later.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0400
#endif

#include "core/VirtualStream.h"

#include <new>
#include <string.h>

#include "core/Containers.h"
#include "core/FileStream.h"
#include "core/String.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"

// Not in GameGlobals.h yet (lead):
extern DWORD g_threadTlsIndex;                        // 326c28
extern HANDLE g_fileMutex;                            // 326c30
extern HANDLE g_assetMutex;                           // 326c1c
extern LONG g_openAssetStreams;                       // 4cace4
extern bool g_assetNamesKeepFolders;                  // 4cacf8
extern NiTArray<StringTable*>* g_openStringTables;    // 4cad00
extern StringTable* g_currentStringTable;             // 4cad04
extern Crc32Table g_assetNameCrc;                     // 326c38
extern void* FileCopyJob_vtable[];                    // 310ab0
extern void* WorkerThread_vtable[];                   // 310994

// Not in GameTypes.h yet (lead): slot 0 of a game class with a virtual destructor, for the objects this unit deletes
// through their vtable without having their class.
class VirtualDeletable
{
public:
    virtual void* DeletingDtor(unsigned int flags) = 0;
};

// Not in GameTypes.h yet (lead): core/Containers' worker thread, as far as this unit uses it, and the job built on
// it.
struct FileCopyJob
{
    void* vtbl;
    bool exited;
    OwnedHandle semaphore;
    void* owner;
    int state;
    int unk18;
    bool stopRequested;
    HANDLE stopEvent;
    unsigned char flags;
    int unk28;
    HANDLE thread;
    DWORD threadId;
    bool deleteWhenDone;
    void* assetIndex;
    String patterns;                  // ';'-separated
    String destDir;
    String sourceDir;
    String virtualRoot;               // stripped from the destination folder to make the asset name, if not empty
};

// Wrong in core/Remarks.h (lead): the cache's container functions, with this unit's types.
void FUN_004f7e00(StringTableCache* cache);
StringCacheSlot* FUN_004f7c50(StringCacheSlot* dest, String text, DWORD lastUsed);
StringCacheSlot FUN_004f7a30(StringCacheSlotArray* slots, unsigned int index);
// Wrong in core/Containers.h (lead):
FileCopyJob* FUN_004fa8e0(FileCopyJob* thread, int unk, unsigned int stackSize);
void FUN_004fa9f0(FileCopyJob* thread);
int FUN_004fac10(void* thread, HANDLE handle, DWORD timeout);
void FUN_004fbfd0(AssetEntry* entry);
int FUN_004fc7a0(void* assetIndex, AssetEntry* entry);
// Not declared in core/Containers.h (lead): the worker thread's yield (sleeps 1 ms, or exits a thread told to stop).
void FUN_004fab20();
// Wrong in battle/BattleReset.h (lead): NiTArray<String>'s constructor.
struct2* FUN_0045a0b0(void* strings, unsigned int size, unsigned int growBy);
// Wrong in battle/BattleShipMotion.h (lead): String::Left.
String* FUN_00476050(String* result, const String* text, int count);
// Wrong in render/HudDraw.h (lead): NiTArray<String>::SetAt and String operator+(const String&, const String&).
void FUN_004b0df0(struct2* strings, unsigned int index, const String* value);
String* FUN_004b1130(const String* left, String* result, const String* right);
// Wrong in menu/LoadSaveMenu.h (lead): NiTArray<String>::RemoveAll.
void FUN_004b9650(struct2* strings);
// Wrong in town/TownScene.h (lead): String::operator+=(const String&), out of line.
String* string_appendS(String* dest, const String* src);

// The STBL file signature, "STBL".
static const DWORD STRING_TABLE_MAGIC = 0x4c425453;
static const unsigned int STRING_TABLE_BLOCK = 16;
static const unsigned int STRING_TABLE_KEY_HASH_SIZE = 101;
static const unsigned int STRING_TABLE_CACHE_SIZE = 50;
static const unsigned int ASSET_MAP_HASH_SIZE = 0x1fff;
static const unsigned int FPK_MAX_VERSION = 2;

// String::Empty, inline in the original: keeps the block.
static void s_vsEmpty(String& s)
{
    if (s.Length() != 0) {
        s.m_chars[0] = '\0';
        s.Header()->length = 0;
    }
}

static void s_vsToBackslashes(String& s)
{
    char* end = s.m_chars + s.Length();
    for (char* p = s.m_chars; p < end; p++) {
        if (*p == '/') {
            *p = '\\';
        }
    }
}

static void s_vsAppendBackslash(String& s)
{
    if (s.m_chars[s.Length() - 1] != '\\') {
        s += "\\";
    }
}

// The last count characters.
static String s_vsRight(const String& s, int count)
{
    int length = s.Length();
    int start = length - count;
    if (start < 0) {
        start = 0;
    }
    if (start + count > length) {
        count = length - start;
    }
    if (start > length) {
        count = 0;
    }
    if (start == 0 && count == length) {
        return s;
    }
    String right;
    right.AssignSub(s.m_chars, start, count);
    return right;
}

static void s_vsDeleteVirtual(void* object)
{
    static_cast<VirtualDeletable*>(object)->DeletingDtor(1);
}

// Waits for a mutex; on a worker thread the wait also ends when the thread is told to stop.
static void s_vsLock(HANDLE mutex)
{
    void* thread;
    if (g_threadTlsIndex == TLS_OUT_OF_INDEXES || (thread = TlsGetValue(g_threadTlsIndex)) == NULL) {
        WaitForSingleObject(mutex, INFINITE);
    } else {
        FUN_004fac10(thread, mutex, INFINITE);
    }
}

AccessibilityKeys::AccessibilityKeys()
{
    memset(&mouseKeys, 0, sizeof(mouseKeys));
    mouseKeys.cbSize = sizeof(mouseKeys);
    if (SystemParametersInfoA(SPI_GETMOUSEKEYS, sizeof(mouseKeys), &mouseKeys, 0)) {
        MOUSEKEYS off;
        memset(&off, 0, sizeof(off));
        off.cbSize = sizeof(off);
        SystemParametersInfoA(SPI_SETMOUSEKEYS, sizeof(off), &off, SPIF_SENDCHANGE);
    }
    memset(&stickyKeys, 0, sizeof(stickyKeys));
    stickyKeys.cbSize = sizeof(stickyKeys);
    if (SystemParametersInfoA(SPI_GETSTICKYKEYS, sizeof(stickyKeys), &stickyKeys, 0)) {
        STICKYKEYS off;
        off.dwFlags = 0;
        off.cbSize = sizeof(off);
        SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(off), &off, SPIF_SENDCHANGE);
    }
}

// Where a seek may land: from m_position on, and when reading not past the last byte.
DWORD BufferedStream::ClampPosition(LONG distance, DWORD method, DWORD position)
{
    DWORD first = m_position;
    bool reading = m_stream->GetMode() == FM_Read;
    DWORD last = m_length + first - 1;
    if (distance == 0 && method == FILE_CURRENT) {
        return position;
    }
    switch (method) {
    case FILE_BEGIN:
        if (distance <= 0) {
            return first;
        }
        if (reading && (DWORD)distance > last) {
            return last;
        }
        return distance;
    case FILE_CURRENT:
        if (distance > 0) {
            if (reading && distance + position > last) {
                return last;
            }
        } else if ((DWORD)-distance > position) {
            return first;
        }
        return distance + position;
    case FILE_END:
        if (distance >= 0) {
            return last;
        }
        if (reading && (DWORD)-distance > last) {
            return first;
        }
        return last + distance;
    }
    return position;
}

void* BufferedStream::AllocateBuffer()
{
    if (m_buffer != NULL) {
        delete[] m_buffer;
        m_buffer = NULL;
    }
    if (m_bufferSize != 0) {
        m_buffer = new unsigned char[m_bufferSize];
    }
    return m_buffer;
}

void BufferedStream::FlushBuffer()
{
    eFileMode mode = m_stream->GetMode();
    if (mode == FM_ReadWrite) {
        return;
    }
    if (mode == FM_Read) {
        m_filled = 0;
        m_index = 0;
        return;
    }
    DWORD count = m_index;
    if (count > 0) {
        WriteFile(m_stream->GetHandle(), m_buffer, count, &count, NULL);
    }
    m_index = 0;
}

DWORD BufferedStream::Read(void* dest, DWORD count)
{
    DWORD done = 0;
    if (count > 0) {
        DWORD available = m_filled < m_index ? 0 : m_filled - m_index;
        if (count > available) {
            if (available > 0) {
                memcpy(dest, m_buffer + m_index, available);
                dest = (unsigned char*)dest + available;
                done = available;
                count -= available;
                FlushBuffer();
            }
            if (m_index != 0 && m_filled >= m_index) {
                FlushBuffer();
            }
            if (count == 0) {
                return done;
            }
            if (m_filled == 0) {
                if (count > (DWORD)m_bufferSize) {
                    DWORD direct = m_stream->ReadUnbuffered(dest, count);
                    dest = (unsigned char*)dest + direct;
                    done += direct;
                    count -= direct;
                }
                if (count == 0) {
                    return done;
                }
                m_filled = m_stream->ReadUnbuffered(m_buffer, m_bufferSize);
                if (m_filled < count) {
                    count = m_filled;
                }
            }
        }
        if (count != 0) {
            memcpy(dest, m_buffer + m_index, count);
            m_index += count;
        }
    }
    return done + count;
}

DWORD BufferedStream::Write(const void* data, DWORD count)
{
    DWORD done = 0;
    if (count > 0) {
        DWORD room = m_bufferSize - m_index;
        if (count > room) {
            if (room > 0) {
                memcpy(m_buffer + m_index, data, room);
                data = (const unsigned char*)data + room;
                count -= room;
                done = room;
                m_index = m_bufferSize;
            }
            FlushBuffer();
            if (count >= (DWORD)m_bufferSize) {
                BOOL written = WriteFile(m_stream->GetHandle(), data, count, &count, NULL);
                return (written ? count : 0) + done;
            }
        }
        memcpy(m_buffer + m_index, data, count);
        m_index += count;
    }
    return done + count;
}

DWORD BufferedStream::Seek(LONG distance, DWORD method)
{
    FileStream* stream = m_stream;
    DWORD filePosition = SetFilePointer(stream->GetHandle(), 0, NULL, FILE_CURRENT);
    if (filePosition == INVALID_SET_FILE_POINTER) {
        filePosition = stream->GetLength();
    }
    DWORD position = filePosition - m_filled + m_index;
    DWORD target = ClampPosition(distance, method, position);
    if (target != position) {
        int inBuffer = m_filled - filePosition + target;
        if (inBuffer >= 0 && (DWORD)inBuffer < m_filled) {
            m_index = inBuffer;
            return target;
        }
        FlushBuffer();
        stream = m_stream;
        if (SetFilePointer(stream->GetHandle(), target, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER) {
            stream->GetLength();
        }
    }
    return target;
}

int StringTable_Open(const String* path, StringTable* table, bool useBlockCache, bool makeCurrent)
{
    StringTable_Close(table);
    if (path->Length() == 0) {
        return STE_NO_PATH;
    }
    s_vsLock(g_fileMutex);
    int result;
    FileStream* file = &table->file;
    if (file->Open(path->m_chars, FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE) != 0) {
        result = STE_OPEN_FAILED;
    } else {
        if (g_openStringTables == NULL) {
            g_openStringTables = new NiTArray<StringTable*>;
        }
        g_openStringTables->AddFirstEmpty(table);
        result = StringTable_ReadHeader(table);
        if (result == STE_OK) {
            result = StringTable_ReadIndex(table);
            if (result == STE_OK) {
                table->dataOffset = file->Seek(0, FILE_CURRENT);
                if (useBlockCache) {
                    void* memory = operator new(sizeof(struct2));
                    table->block = memory != NULL ? FUN_0045a0b0(memory, STRING_TABLE_BLOCK, 1) : NULL;
                    if (table->block == NULL) {
                        result = STE_NO_MEMORY;
                    } else {
                        StringTable_FillBlock(table, table->blockFirst);
                    }
                }
                if (makeCurrent) {
                    g_currentStringTable = table;
                }
            }
        }
    }
    ReleaseMutex(g_fileMutex);
    return result;
}

int StringTable_ReadHeader(StringTable* table)
{
    FileStream* file = &table->file;
    if (!file->IsOpen()) {
        return STE_OPEN_FAILED;
    }
    DWORD magic;
    if (file->Read(&magic, 4) != 4) {
        return STE_READ_FAILED;
    }
    if (magic != STRING_TABLE_MAGIC) {
        return STE_BAD_MAGIC;
    }
    bool failed = file->Read(&table->version, 4) != 4;
    failed |= file->Read(&table->unk0C, 4) != 4;
    failed |= file->Read(&table->wideChars, 4) != 4;
    failed |= file->Read(&table->count, 4) != 4;
    failed |= file->Read(&table->entrySize, 4) != 4;
    failed |= file->Read(&table->indexSize, 4) != 4;
    return failed ? STE_READ_FAILED : STE_OK;
}

int StringTable_ReadIndex(StringTable* table)
{
    FileStream* file = &table->file;
    if (!file->IsOpen()) {
        return STE_OPEN_FAILED;
    }
    if (table->indexSize == 0) {
        return STE_OK;
    }
    table->keys = new IndexMap(STRING_TABLE_KEY_HASH_SIZE);
    if (table->keys == NULL) {
        return STE_NO_MEMORY;
    }
    bool failed = false;
    for (unsigned int read = 0; read < table->indexSize; read += 8) {
        unsigned int keyHash;
        unsigned int index;
        failed = file->Read(&keyHash, 4) != 4;
        failed |= file->Read(&index, 4) != 4;
        if (failed) {
            break;
        }
        table->keys->SetAt(keyHash, index);
    }
    return failed ? STE_INDEX_READ_FAILED : STE_OK;
}

void StringTable_Close(StringTable* table)
{
    table->version = 1;
    table->wideChars = 0;
    table->unk0C = 6;
    FUN_004f7e00(&table->cache);
    FileStream* file = &table->file;
    file->Close();
    NiTArray<StringTable*>* tables = g_openStringTables;
    if (tables != NULL) {
        for (unsigned int i = 0; i < tables->GetAllocatedSize(); i++) {
            if (tables->GetAt(i) == table) {
                tables->RemoveAt(i);
                break;
            }
        }
        if (tables->GetEffectiveSize() == 0) {
            delete tables;
            g_openStringTables = NULL;
        }
    }
    s_vsEmpty(table->path);
    if (table->block != NULL) {
        FUN_004b9650(table->block);
        if (table->block != NULL) {
            s_vsDeleteVirtual(table->block);
            table->block = NULL;
        }
    }
    if (table->keys != NULL) {
        table->keys->RemoveAll();
        if (table->keys != NULL) {
            delete table->keys;
            table->keys = NULL;
        }
    }
    table->indexSize = 0;
    table->count = 0;
    table->entrySize = 0;
    table->blockFirst = 0;
    table->dataOffset = 0;
    if (g_currentStringTable == table) {
        g_currentStringTable = NULL;
    }
}

bool StringTable_Lookup(StringTable* table, unsigned int keyHash, String* out)
{
    unsigned int index = keyHash;
    if (table->keys != NULL && !table->keys->GetAt(keyHash, index)) {
        return false;
    }
    if (StringTableCache_Find(&table->cache, index, out)) {
        return true;
    }
    bool found;
    if (table->block != NULL) {
        found = StringTable_GetFromBlock(table, index, out);
    } else {
        found = StringTable_ReadEntry(table, index, out);
    }
    if (found) {
        StringTableCache_Insert(&table->cache, index, out);
    }
    return found;
}

bool StringTable_ReadEntry(StringTable* table, unsigned int index, String* out)
{
    bool ok = false;
    s_vsLock(g_fileMutex);
    FileStream* file = &table->file;
    if (file->IsOpen() && index < table->count) {
        file->Seek((table->entrySize + 4) * index + table->dataOffset, FILE_BEGIN);
        int length;
        if (file->Read(&length, 4) == 4) {
            if (!table->wideChars) {
                ok = file->Read(out->GetBuffer(length), length) == (DWORD)length;
                out->ReleaseBuffer(length);
            } else {
                WideString wide;
                ok = file->Read(wide.GetBuffer(length), length * 2) == (DWORD)(length * 2);
                wide.ReleaseBuffer(length);
                string_assignWide(out, wide.m_chars);
            }
        }
    }
    ReleaseMutex(g_fileMutex);
    return ok;
}

bool StringTable_GetFromBlock(StringTable* table, unsigned int index, String* out)
{
    bool refilled = false;
    if (table->block != NULL) {
        if (index < table->blockFirst || index >= table->blockFirst + STRING_TABLE_BLOCK) {
            refilled = StringTable_FillBlock(table, index);
        }
        *out = reinterpret_cast<String*>(table->block->array)[index - table->blockFirst];
    }
    return refilled;
}

bool StringTable_FillBlock(StringTable* table, unsigned int index)
{
    bool ok = false;
    String text;
    if (table->block != NULL) {
        table->blockFirst = index - index % STRING_TABLE_BLOCK;
        ok = true;
        for (unsigned int i = 0; i < STRING_TABLE_BLOCK && table->blockFirst + i < table->count; i++) {
            ok = StringTable_ReadEntry(table, table->blockFirst + i, &text);
            FUN_004b0df0(table->block, i, &text);
            if (!ok) {
                break;
            }
        }
    }
    return ok;
}

// Closes every string table's file and keeps the file mutex until ResumeStringTables.
void SuspendStringTables()
{
    if (g_openStringTables != NULL) {
        s_vsLock(g_fileMutex);
        for (unsigned int i = 0; i < g_openStringTables->GetSize(); i++) {
            FileStream* file = &g_openStringTables->GetAt(i)->file;
            file->Close();
        }
    }
}

void ResumeStringTables()
{
    if (g_openStringTables != NULL) {
        for (unsigned int i = 0; i < g_openStringTables->GetSize(); i++) {
            StringTable* table = g_openStringTables->GetAt(i);
            FileStream* file = &table->file;
            file->Open(table->path.m_chars, FM_Read, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
        }
        ReleaseMutex(g_fileMutex);
    }
}

bool StringTableCache_Find(StringTableCache* cache, unsigned int index, String* out)
{
    unsigned int slot;
    if (!cache->indexToSlot.GetAt(index, slot)) {
        return false;
    }
    cache->slots.items[slot].lastUsed = GetTickCount();
    *out = cache->slots.items[slot].text;
    return true;
}

void StringTableCache_Insert(StringTableCache* cache, unsigned int index, const String* text)
{
    unsigned int slot = StringTableCache_EvictOldest(cache);
    StringCacheSlot entry;
    StringCacheSlots_SetAt(&cache->slots, slot, FUN_004f7c50(&entry, *text, GetTickCount()));
    cache->indexToSlot.SetAt(index, slot);
}

// When the cache is full, frees the slot read longest ago and returns it; else returns the next unused slot.
unsigned int StringTableCache_EvictOldest(StringTableCache* cache)
{
    unsigned int slot = cache->slots.count;
    if (slot != STRING_TABLE_CACHE_SIZE) {
        return slot;
    }
    DWORD now = GetTickCount();
    DWORD oldest = 0;
    slot = 0;
    for (unsigned int i = 0; i < cache->slots.count; i++) {
        DWORD age = now - cache->slots.items[i].lastUsed;
        if (age >= oldest) {
            oldest = age;
            slot = i;
        }
    }
    {
        StringCacheSlot removed = FUN_004f7a30(&cache->slots, slot);
        switch (cache->ownership) {
        case CO_DELETE:
            operator delete(removed.text.m_chars);
            break;
        case CO_DELETE_ARRAY:
            operator delete[](removed.text.m_chars);
            break;
        case CO_EMPTY:
            removed.text.Assign(String::EmptyChars(), g_emptysStr.length);
            break;
        }
    }
    NiTMapIterator pos = cache->indexToSlot.GetFirstPos();
    while (pos != NULL) {
        unsigned int index;
        unsigned int value;
        cache->indexToSlot.GetNext(pos, index, value);
        if (value == slot) {
            cache->indexToSlot.RemoveAt(index);
            break;
        }
    }
    return slot;
}

// Opens the named mutex; false if another instance already holds it, in which case that instance's window is
// brought to the front.
bool CheckSingleInstance(const char* mutexName, const char* windowClass, const char* windowName, HANDLE* mutex)
{
    if (mutexName != NULL && *mutexName != '\0') {
        *mutex = CreateMutexA(NULL, FALSE, mutexName);
        if (*mutex != NULL) {
            if (GetLastError() != ERROR_ALREADY_EXISTS) {
                return true;
            }
            if (windowClass != NULL && *windowClass != '\0' && windowName != NULL && *windowName != '\0') {
                HWND window = FindWindowA(windowClass, windowName);
                if (window != NULL) {
                    if (IsIconic(window)) {
                        ShowWindow(window, SW_RESTORE);
                    }
                    SetForegroundWindow(window);
                }
            }
        }
    }
    return false;
}

void GetModuleVersion(HMODULE module, FileVersion* version)
{
    char path[MAX_PATH];
    if (module != NULL && GetModuleFileNameA(module, path, MAX_PATH) != 0) {
        GetFileVersion(path, version);
    }
}

void GetFileVersion(const char* path, FileVersion* version)
{
    if (path == NULL) {
        return;
    }
    String file;
    file = path;
    if (_stricmp(s_vsRight(file, 4).m_chars, ".exe") != 0) {
        file += ".exe";
    }
    DWORD handle;
    DWORD size = GetFileVersionInfoSizeA(file.m_chars, &handle);
    if (size == 0) {
        return;
    }
    unsigned char* data = new unsigned char[size];
    if (data == NULL) {
        return;
    }
    UINT valueLength;
    VS_FIXEDFILEINFO* fixed;
    if (GetFileVersionInfoA(file.m_chars, handle, size, data)
        && VerQueryValueA(data, "\\", (void**)&fixed, &valueLength)) {
        version->major = HIWORD(fixed->dwFileVersionMS);
        version->minor = LOWORD(fixed->dwFileVersionMS);
        version->build = HIWORD(fixed->dwFileVersionLS);
        version->revision = LOWORD(fixed->dwFileVersionLS);
        string_format(&version->text, "%d.%d.%d.%d", version->major, version->minor, version->build,
                      version->revision);
        version->versionString.Clear();
        WORD* translation;
        if (VerQueryValueA(data, "\\VarFileInfo\\Translation", (void**)&translation, &valueLength)
            && valueLength >= 4) {
            String query;
            string_format(&query, "\\StringFileInfo\\%04x%04x\\FileVersion", translation[0], translation[1]);
            char* value;
            if (VerQueryValueA(data, query.m_chars, (void**)&value, &valueLength)) {
                version->versionString = value;
                int pos = 0;
                version->versionString = string_between(&version->versionString, &pos, '(', ')');
                if (version->versionString.Length() != 0) {
                    String left;
                    String both;
                    string_appendS(&version->text,
                                   string_concatSC(string_concatCS(" (", &left, &version->versionString), &both,
                                                   ")"));
                }
            }
        }
    }
    delete[] data;
}

// Opens an FPK archive (".FPK" is added to a name without an extension) and reads its directory into entries,
// which is created if NULL; returns the number of entries added.
int FpkArchive::OpenArchive(const char* path, AssetMap* entries, bool replaceNewer)
{
    int added = 0;
    String name;
    name = path;
    if (name.ReverseFind('.', name.Length() - 1) < 0) {
        name += ".";
        name += "FPK";
    }
    if (Open(name.m_chars, FM_Read, (eFileFlags)0, 0) == 0) {
        MapIntoMemory();
        if (entries == NULL) {
            entries = new AssetMap(ASSET_MAP_HASH_SIZE);
            m_entries = entries;
        }
        added = ReadDirectory(entries, replaceNewer);
    }
    return added;
}

void FpkArchive::CloseArchive()
{
    Close();
    if (m_entries != NULL) {
        delete m_entries;
        m_entries = NULL;
    }
}

int FpkArchive::ReadDirectory(AssetMap* entries, bool replaceNewer)
{
    int added = 0;
    if (entries == NULL || !IsOpen()) {
        return added;
    }
    if (Read(&m_version, 4) != 4 || m_version > FPK_MAX_VERSION) {
        return added;
    }
    unsigned int count;
    if (Read(&count, 4) != 4) {
        return added;
    }
    for (unsigned int i = 0; i < count; i++) {
        AssetEntry* entry = new AssetEntry;
        if (entry != NULL && ReadEntryHeader(entry) && entries->Add(entry, replaceNewer)) {
            added++;
        }
    }
    return added;
}

// Reads from an archive member at its position; a count of 0 reads the whole member.
DWORD FpkArchive::ReadEntry(DWORD count, AssetEntry* entry, void* dest)
{
    s_vsLock(m_mutex);
    DWORD done = 0;
    if (entry != NULL && dest != NULL) {
        if (count == 0) {
            count = entry->size;
        }
        if (entry->position + count > entry->size) {
            count = entry->size - entry->position;
        }
        if (count > 0) {
            Seek(entry->offset + entry->position, FILE_BEGIN);
            done = Read(dest, count);
            entry->position += done;
        }
    }
    ReleaseMutex(m_mutex);
    return done;
}

unsigned int AssetEntry_Seek(LONG distance, DWORD method, AssetEntry* entry)
{
    unsigned int target = 0;
    if (entry == NULL) {
        return target;
    }
    if (distance == 0 && method == FILE_CURRENT) {
        return entry->position;
    }
    switch (method) {
    case FILE_BEGIN:
        if (distance > 0) {
            target = entry->size;
            if ((unsigned int)distance <= target) {
                entry->position = distance;
                return distance;
            }
        }
        break;
    case FILE_CURRENT:
        target = entry->position;
        if (distance < 0) {
            if ((unsigned int)-distance >= target) {
                target = 0;
            } else {
                target += distance;
            }
        } else {
            target += distance;
            if (target > entry->size) {
                target = entry->size;
            }
        }
        break;
    case FILE_END:
        target = entry->size;
        if (distance < 0) {
            if ((unsigned int)-distance > target) {
                target = 0;
            } else {
                target += distance;
            }
        }
        break;
    }
    entry->position = target;
    return target;
}

void AssetEntry::Set(String* container, const char* name, const FILETIME* time, unsigned int size,
                     const char* path)
{
    this->container = container;
    this->name = name;
    _strlwr(this->name.m_chars);
    this->time = *time;
    this->size = size;
    if (path != NULL && *path != '\0') {
        this->path = path;
    } else {
        s_vsEmpty(this->path);
    }
    offset = 0;
    position = 0;
    HashName();
}

void AssetEntry::HashName()
{
    const unsigned char* p = (const unsigned char*)name.m_chars;
    unsigned int crc = 0xffffffff;
    for (int n = name.Length(); n != 0; n--) {
        crc = (crc >> 8) ^ g_assetNameCrc.table[(*p ^ crc) & 0xff];
        p++;
    }
    nameCrc = crc;
}

// An FPK directory entry: the name's length, the name (each byte stored plus one, padded to four bytes), the
// file time, the size and the offset.
bool FpkArchive::ReadEntryHeader(AssetEntry* entry)
{
    bool ok = IsOpen();
    int nameLength;
    ok &= Read(&nameLength, 4) == 4;
    if (nameLength > 0) {
        ok &= Read(entry->name.GetBuffer(nameLength), nameLength) == (DWORD)nameLength;
        entry->name.ReleaseBuffer(nameLength);
        string_shiftDown(&entry->name);
    } else {
        ok = false;
    }
    void* memory = operator new(sizeof(String));
    entry->container = memory != NULL ? string_initC(static_cast<String*>(memory), m_path.m_chars) : NULL;
    int length = entry->name.Length();
    Seek(((length + 3) & ~3) - length, FILE_CURRENT);
    ok &= Read(&entry->time, 8) == 8;
    ok &= Read(&entry->size, 4) == 4;
    ok &= Read(&entry->offset, 4) == 4;
    entry->position = 0;
    entry->HashName();
    return ok;
}

Crc32Table::Crc32Table(unsigned int polynomial)
{
    for (int i = 0; i < 256; i++) {
        unsigned int crc = i;
        for (int bit = 0; bit < 8; bit++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ polynomial;
            } else {
                crc >>= 1;
            }
        }
        table[i] = crc;
    }
    unsigned char zero[4] = {0, 0, 0, 0};
    unsigned int crc = 0xffffffff;
    for (int k = 0; k < 4; k++) {
        crc = (crc >> 8) ^ table[(zero[k] ^ crc) & 0xff];
    }
    emptyCrc = crc;
}

FileCopyJob* FileCopyJob_Construct(FileCopyJob* job, void* assetIndex, const char* sourceDir, const char* destDir,
                                   const char* patterns, const char* virtualRoot, bool deleteWhenDone)
{
    FUN_004fa8e0(job, 4, 0);
    job->vtbl = FileCopyJob_vtable;
    new (&job->patterns) String;
    new (&job->destDir) String;
    new (&job->sourceDir) String;
    new (&job->virtualRoot) String;
    job->assetIndex = assetIndex;
    job->patterns = patterns;
    job->destDir = destDir;
    s_vsToBackslashes(job->destDir);
    s_vsAppendBackslash(job->destDir);
    job->sourceDir = sourceDir;
    s_vsToBackslashes(job->sourceDir);
    s_vsAppendBackslash(job->sourceDir);
    if (virtualRoot != NULL && *virtualRoot != '\0') {
        job->virtualRoot = virtualRoot;
        s_vsToBackslashes(job->virtualRoot);
    } else {
        s_vsEmpty(job->virtualRoot);
    }
    job->deleteWhenDone = deleteWhenDone;
    return job;
}

void FileCopyJob_Run(FileCopyJob* job)
{
    s_vsLock(g_fileMutex);
    int start = 0;
    do {
        int end = job->patterns.Find(';', start);
        int count;
        if (end < 0) {
            count = job->patterns.Length() - start;
        } else {
            count = end - start;
            end++;
        }
        FileCopyJob_CopyMatching(job, job->sourceDir.m_chars, job->patterns.Mid(start, count).m_chars);
        start = end;
    } while (start >= 0);
    ReleaseMutex(g_fileMutex);
}

// Copies the files of dir that match pattern, then recurses into its subfolders.
void FileCopyJob_CopyMatching(FileCopyJob* job, const char* dir, const char* pattern)
{
    String path;
    if (*pattern == '\0') {
        return;
    }
    WIN32_FIND_DATAA found;
    path = dir;
    s_vsAppendBackslash(path);
    path += pattern;
    HANDLE search = FindFirstFileA(path.m_chars, &found);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            if ((found.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_DIRECTORY))
                == 0) {
                FUN_004fab20();
                FileCopyJob_CopyFile(job, dir, &found);
            }
        } while (FindNextFileA(search, &found));
        FindClose(search);
    }
    path = dir;
    s_vsAppendBackslash(path);
    path += "*.*";
    search = FindFirstFileA(path.m_chars, &found);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            if ((found.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) == 0
                && (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 && strcmp(found.cFileName, ".") != 0
                && strcmp(found.cFileName, "..") != 0) {
                path = dir;
                s_vsAppendBackslash(path);
                path += found.cFileName;
                FileCopyJob_CopyMatching(job, path.m_chars, pattern);
            }
        } while (FindNextFileA(search, &found));
        FindClose(search);
    }
}

// Copies one file into the same relative folder under destDir and adds it to the asset index, unless the copy there
// is current, the copy fails or the job is told to stop.
void FileCopyJob_CopyFile(FileCopyJob* job, const char* dir, const WIN32_FIND_DATAA* found)
{
    String drive;
    String relative;
    relative = dir;
    s_vsAppendBackslash(relative);
    if (relative.m_chars[1] == ':') {
        String prefix;
        if (relative.m_chars[2] == '\\') {
            drive = *FUN_00476050(&prefix, &relative, 3);
            relative.Delete(0, 3);
        } else {
            drive = *FUN_00476050(&prefix, &relative, 2);
            relative.Delete(0, 2);
        }
    } else if (relative.m_chars[0] == '\\') {
        String prefix;
        if (relative.m_chars[1] == '\\') {
            drive = *FUN_00476050(&prefix, &relative, 2);
            relative.Delete(0, 2);
        } else {
            drive = *FUN_00476050(&prefix, &relative, 1);
            relative.Delete(0, 1);
        }
    } else {
        s_vsEmpty(drive);
    }
    FileCopyJob_CreateDirs(job, relative.m_chars);
    void* memory = operator new(sizeof(String));
    String* container = memory != NULL ? FUN_004b1130(&job->destDir, static_cast<String*>(memory), &relative) : NULL;
    AssetEntry* entry;
    if (!g_assetNamesKeepFolders) {
        entry = new AssetEntry(container, found->cFileName, &found->ftLastWriteTime, found->nFileSizeLow, NULL);
    } else {
        int rootLength = job->virtualRoot.Length();
        if (rootLength != 0 && _strnicmp(container->m_chars, job->virtualRoot.m_chars, rootLength) == 0) {
            container->Delete(0, rootLength);
        }
        void* entryMemory = operator new(sizeof(AssetEntry));
        if (entryMemory != NULL) {
            String name;
            string_concatSC(container, &name, found->cFileName);
            entry = new (entryMemory) AssetEntry(NULL, name.m_chars, &found->ftLastWriteTime, found->nFileSizeLow,
                                                 job->virtualRoot.m_chars);
        } else {
            entry = NULL;
        }
    }
    relative += found->cFileName;
    bool skipped;
    {
        String destPath;
        FUN_004b1130(&job->destDir, &destPath, &relative);
        String srcPath;
        FUN_004b1130(&drive, &srcPath, &relative);
        skipped = IsFileCopyCurrent(srcPath.m_chars, destPath.m_chars)
                  || !CopyFileExA(srcPath.m_chars, destPath.m_chars, ProgressRoutine, job, NULL,
                                  COPY_FILE_FAIL_IF_EXISTS)
                  || job->stopRequested;
    }
    if (skipped) {
        if (entry != NULL) {
            FUN_004fbfd0(entry);
            operator delete(entry);
        }
        delete container;
    } else {
        SuspendStringTables();
        bool streamsClosed;
        do {
            s_vsLock(g_assetMutex);
            streamsClosed = true;
            if (g_openAssetStreams != 0) {
                ReleaseMutex(g_assetMutex);
                streamsClosed = false;
            }
            FUN_004fab20();
        } while (!streamsClosed);
        FUN_004fc7a0(job->assetIndex, entry);
        ReleaseMutex(g_assetMutex);
        ResumeStringTables();
    }
}

// True if dest exists with src's size and write time; a dest that differs is deleted.
bool IsFileCopyCurrent(const char* src, const char* dest)
{
    bool current = false;
    if (DoesPathExist(dest)) {
        WIN32_FIND_DATAA srcData;
        HANDLE srcSearch = FindFirstFileA(src, &srcData);
        if (srcSearch != INVALID_HANDLE_VALUE) {
            WIN32_FIND_DATAA destData;
            HANDLE destSearch = FindFirstFileA(dest, &destData);
            if (destSearch != INVALID_HANDLE_VALUE) {
                if (destData.nFileSizeLow == srcData.nFileSizeLow
                    && CompareFileTime(&destData.ftLastWriteTime, &srcData.ftLastWriteTime) == 0) {
                    current = true;
                }
                FindClose(destSearch);
                if (!current) {
                    DeleteFileA(dest);
                }
            }
            FindClose(srcSearch);
        }
    }
    return current;
}

// Creates each folder of relativeDir under destDir.
void FileCopyJob_CreateDirs(FileCopyJob* job, const char* relativeDir)
{
    String path;
    String relative;
    relative = relativeDir;
    path.Assign(job->destDir.m_chars, job->destDir.Length());
    int start = 0;
    int end = relative.Find('\\', 0);
    while (end != -1) {
        end++;
        path += relative.Mid(start, end - start);
        CreateDirectoryA(path.m_chars, NULL);
        start = end;
        end = relative.Find('\\', end);
    }
}

DWORD CALLBACK ProgressRoutine(LARGE_INTEGER totalSize, LARGE_INTEGER transferred, LARGE_INTEGER streamSize,
                               LARGE_INTEGER streamTransferred, DWORD streamNumber, DWORD reason, HANDLE src,
                               HANDLE dest, LPVOID data)
{
    if (static_cast<FileCopyJob*>(data)->stopRequested) {
        return PROGRESS_CANCEL;
    }
    FUN_004fab20();
    return PROGRESS_CONTINUE;
}

FileCopyJob* FileCopyJob_DeletingDtor(FileCopyJob* job, unsigned char flags)
{
    FileCopyJob_Destruct(job);
    if (flags & 1) {
        operator delete(job);
    }
    return job;
}

void FileCopyJob_Destruct(FileCopyJob* job)
{
    job->vtbl = FileCopyJob_vtable;
    FUN_004fa9f0(job);
    job->virtualRoot.Free();
    job->sourceDir.Free();
    job->destDir.Free();
    job->patterns.Free();
    job->vtbl = WorkerThread_vtable;
    job->semaphore.~OwnedHandle();
}

void FileCopyJob_Finished(FileCopyJob* job)
{
    if (job->deleteWhenDone) {
        s_vsDeleteVirtual(job);
    }
}
