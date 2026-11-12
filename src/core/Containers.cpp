#include "core/Containers.h"

#include <mmsystem.h>
#include <new>
#include <process.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "core/FileStream.h"
#include "core/Remarks.h"
#include "core/String.h"
#include "core/StringMap.h"
#include "core/TextFormat.h"
#include "core/VirtualStream.h"
#include "game/GameGlobals.h"
#include "game/ShipSpawn.h"
#include "render/HudDraw.h"

// Not in GameGlobals.h yet (lead):
extern String g_emptyContainerName;  // 726c14: an empty String, the folder name of an entry without one
extern Crc32Table g_assetNameCrc;    // 726c38: the table FPK entry names are hashed with

// Wrong in render/HudDraw.h (lead): struct2 (a String array here) grow and store, and the entry-name compare.
void FUN_004b0b90(unsigned int capacity, struct2* list);
void FUN_004b0df0(struct2* list, unsigned int index, String* item);
bool FUN_004b0fa0(String* a, String* b);
// Wrong in menu/LoadSaveMenu.h (lead): empties a struct2 of Strings.
void FUN_004b9650(struct2* list);
// Wrong in battle/BattleShipMotion.h (lead): String::Left, returning the first count characters.
String FUN_00476050(const String* s, int count);
// Wrong in core/VirtualStream.h (lead): a FileCopyJob is a Thread.
Thread* FileCopyJob_Construct(void* job, void* assetIndex, const char* sourceDir, const char* destDir,
                              const char* patterns, const char* virtualRoot, bool deleteWhenDone);

enum {
    FILE_COPY_JOB_SIZE = 0x4c,
    ASSET_ARCHIVE_EXTENSION_LENGTH = 4,  // ".FPK"
};

// core/VirtualStream's FpkArchive holds its lock as two words (m_unk2C, m_mutex): it is a Mutex (lead).
static Mutex* s_archiveLock(FpkArchive* archive) {
    return reinterpret_cast<Mutex*>(&archive->m_unk2C);
}

// game/ShipSpawn's ArchiveEntry is core/VirtualStream's AssetEntry (lead).
static AssetEntry* s_streamEntry(AssetStream* stream) {
    return reinterpret_cast<AssetEntry*>(stream->m_pEntry);
}

// Room for an FpkArchive built by FpkArchive_Construct (VirtualStream.h gives it no constructor yet; its implicit
// one would install a vtable the original does not have) (lead).
struct FpkArchiveStorage {
    double align;
    unsigned char bytes[sizeof(FpkArchive)];

    FpkArchive* Get() {
        return static_cast<FpkArchive*>(static_cast<void*>(bytes));
    }
};

// ---- Threads

TlsSlot::~TlsSlot() {
    if (m_index != TLS_OUT_OF_INDEXES) {
        TlsFree(m_index);
    }
}

Mutex::~Mutex() {
    CloseHandle(m_handle);
}

Thread::~Thread() {
}

Thread::Thread(int priority, unsigned int stackSize) {
    m_exitSemaphore.m_handle = CreateSemaphoreA(NULL, 0, THREAD_EXIT_SEMAPHORE_MAX, NULL);
    m_state = TS_Running;
    m_startAfter = NULL;
    m_id = 0;
    m_stopRequested = false;
    m_exited = false;
    m_resumed = 0;
    m_unk24Bit1 = 1;
    m_handle = NULL;
    m_stopEvent = NULL;
    m_stopEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (m_stopEvent == NULL) {
        throw -1;
    }
    m_handle = (HANDLE)_beginthreadex(NULL, stackSize, Entry, this, CREATE_SUSPENDED, &m_id);
    if (m_handle == NULL) {
        CloseHandle(m_stopEvent);
        m_stopEvent = NULL;
        throw -1;
    }
    if (g_firstThread == NULL) {
        g_threadSlot.SetValue(NULL);
        g_firstThread = this;
    }
    m_owner = Current();
    if (m_owner == NULL) {
        m_owner = this;
    }
    m_state = TS_Created;
    SetPriority(priority);
}

void Thread::StopAndWait() {
    if (m_id != 0 && !IsCurrent()) {
        m_stopRequested = true;
        if (IsCurrent()) {
            ExitIfCurrent();
        }
        if (m_id != 0 && m_resumed) {
            WaitForSingleObject(m_handle, INFINITE);
        }
        if (m_owner != NULL) {
            m_owner->OnChildExit(this);
        }
        CloseHandle(m_handle);
        m_handle = NULL;
        CloseHandle(m_stopEvent);
        m_stopEvent = NULL;
        m_id = 0;
        g_threadSlot.SetValue(NULL);
    }
}

void Thread::ExitIfCurrent() {
    if (IsCurrent()) {
        m_state = TS_Exiting;
        Exit();
    }
}

void Thread::Exit() {
    if (!m_exited) {
        m_exited = true;
        m_state = TS_Exiting;
        if (m_owner != NULL) {
            m_owner->OnChildExit(this);
        }
        OnExit();
        m_resumed = 0;
        if (Current() == this) {
            ReleaseSemaphore(m_exitSemaphore.m_handle, 1, NULL);
            SetEvent(m_stopEvent);
            ExitThread(0);
        }
    }
}

void Thread::Idle() {
    Thread* current = Current();
    if (current != NULL && current->m_state != TS_Created && current->m_state != TS_Exiting) {
        if (WaitForSingleObject(current->m_stopEvent, 1) == WAIT_OBJECT_0) {
            current->ExitIfCurrent();
        }
        return;
    }
    SleepEx(1, FALSE);
}

void Thread::SetPriority(int priority) {
    switch (priority) {
    case -2:
        SetThreadPriority(m_handle, THREAD_PRIORITY_LOWEST);
        break;
    case -1:
        SetThreadPriority(m_handle, THREAD_PRIORITY_BELOW_NORMAL);
        break;
    case 1:
        SetThreadPriority(m_handle, THREAD_PRIORITY_ABOVE_NORMAL);
        break;
    case 2:
        SetThreadPriority(m_handle, THREAD_PRIORITY_HIGHEST);
        break;
    default:
        SetThreadPriority(m_handle, THREAD_PRIORITY_NORMAL);
        break;
    }
}

DWORD Thread::Wait(HANDLE handle, DWORD milliseconds) {
    HANDLE handles[2];
    handles[0] = m_stopEvent;
    handles[1] = handle;
    if (m_state != TS_Created && m_state != TS_Exiting) {
        DWORD result = WaitForMultipleObjects(2, handles, FALSE, milliseconds);
        switch (result) {
        case WAIT_OBJECT_0:
            ExitIfCurrent();
            return 0;
        case WAIT_OBJECT_0 + 1:
            return 0;
        default:
            return result;
        }
    }
    return WaitForSingleObject(handle, milliseconds);
}

DWORD Mutex::Lock() {
    HANDLE handle = m_handle;
    Thread* current = Thread::Current();
    if (current != NULL) {
        return current->Wait(handle, INFINITE);
    }
    return WaitForSingleObject(handle, INFINITE);
}

unsigned int __stdcall Thread::Entry(void* parameter) {
    Thread* thread = static_cast<Thread*>(parameter);
    g_threadSlot.SetValue(thread);
    Idle();
    if (!thread->m_resumed) {
        thread->m_state = TS_NotResumed;
        Idle();
        Idle();
        return 0;
    }
    if (thread->m_startAfter != NULL) {
        thread->m_startAfter->Lock();
        thread->m_startAfter = NULL;
    }
    thread->OnStart();
    if (thread->m_state == TS_Created) {
        thread->m_state = TS_Running;
        Idle();
    }
    thread->Run();
    thread->Exit();
    return 0;
}

// ---- Text lines and comma-separated tables

// Reads the rest of a text file into lines, one String per line; returns the length of the longest line.
unsigned int ReadTextLines(struct2* lines, TextFileStream* file, bool unescape) {
    String line;
    unsigned int longest = 0;
    FUN_004b9650(lines);
    if (file->IsOpen()) {
        while (file->Seek(0, FILE_CURRENT) < file->GetLength()) {
            if (file->m_bWide == 1) {
                WideString wideLine;
                TextFile_ReadLineWide(file, &wideLine.m_chars);
                string_assignWide(&line, wideLine.m_chars);
            } else {
                TextFile_ReadLine(file, &line.m_chars);
            }
            if (unescape) {
                string_unescape(&line);
            }
            if ((unsigned int)line.Length() > longest) {
                longest = line.Length();
            }
            if (lines->count >= lines->capacity) {
                FUN_004b0b90(lines->count + lines->field_14, lines);
            }
            FUN_004b0df0(lines, lines->count, &line);
        }
    }
    return longest;
}

CsvTable::CsvTable(int rowCount, int columnCount, bool unk4) {
    m_rowCount = rowCount;
    m_unk4 = unk4;
    m_columnCount = columnCount;
    m_rows = new String*[rowCount];
    for (int row = 0; row < m_rowCount; row++) {
        m_rows[row] = new String[m_columnCount];
    }
}

CsvTable::~CsvTable() {
    for (int row = 0; row < m_rowCount; row++) {
        delete[] m_rows[row];
    }
    delete[] m_rows;
}

bool CsvTable::Load(const char* path) {
    TextFileStream file;
    file.m_pArchive = NULL;
    file.m_pEntry = NULL;
    file.m_bWide = 0;
    file.m_unk3C = 0;
    file.m_textStart = 0;
    if (file.Open(path, FM_Read, (eFileFlags)0, 0) != 0) {
        return false;
    }
    TextFile_DetectEncoding(&file);
    if (file.m_pEntry != NULL) {
        file.m_textStart = s_streamEntry(&file)->position;
    } else {
        file.m_textStart = file.FileStream::Seek(0, FILE_CURRENT);
    }
    if (file.GetMode() == FM_Read) {
        TextFile_LoadText(&file);
    }

    FileStream& in = file;
    int row = 0;
    int column = 0;
    String cell;
    string_initC(&cell, "");
    while (in.Seek(0, FILE_CURRENT) < in.GetLength()) {
        char c;
        if (!TextFile_ReadCharNarrow(&file, &c)) {
            continue;
        }
        if (c == ',') {
            if (strcmp(cell.m_chars, "") != 0) {
                Set(row, column, cell.m_chars);
                string_set(&cell, "");
            }
            column++;
        } else if (c == '\n' || c == '\r') {
            char next;
            if (TextFile_ReadCharNarrow(&file, &next)) {
#ifdef PIRATES_BUGFIX
                // The test is meant for the character after the line break: as written it tests the break itself,
                // so the first character of every row after a lone CR or LF is dropped.
                if (next != '\n' && next != '\r') {
#else
                if (c != '\n' && c != '\r') {
#endif
                    TextFile_UnreadChar(&file, next);
                }
                if (strcmp(cell.m_chars, "") != 0) {
                    Set(row, column, cell.m_chars);
                    string_set(&cell, "");
                }
                row++;
                column = 0;
            }
        } else if (c == '"') {
            do {
                if (!TextFile_ReadCharNarrow(&file, &c)) {
                    break;
                }
                if (c == '"') {
                    char next;
                    if (!TextFile_ReadCharNarrow(&file, &next)) {
                        break;
                    }
                    if (next == '"') {
                        cell.AppendChar('"');
                        c = '\0';
                    } else {
                        TextFile_UnreadChar(&file, next);
                    }
                } else {
                    cell.AppendChar(c);
                }
            } while (c != '"');
        } else {
            cell.AppendChar(c);
        }
    }
    file.Close();
    return true;
}

bool CsvTable::Set(int row, int column, const char* text) {
    if (row >= 0 && row < m_rowCount && column >= 0 && column < m_columnCount) {
        String value;
        string_initC(&value, text);
        string_setS(&m_rows[row][column], &value);
        return true;
    }
    return false;
}

const char* CsvTable::Get(int row, int column) const {
    if (row >= 0 && row < m_rowCount && column >= 0 && column < m_columnCount) {
        return m_rows[row][column].m_chars;
    }
    return NULL;
}

// ---- Cue points

int CueList::LoadCueFile(const char* path) {
    AssetStream file;
    file.m_pArchive = NULL;
    file.m_pEntry = NULL;
    int result = CLR_NotCueFile;
    if (points != NULL) {
        delete[] points;
        points = NULL;
    }
    count = 0;
    if (file.Open(path, FM_Read, (eFileFlags)0, CUE_FILE_BUFFER_SIZE) != 0) {
        result = CLR_OpenFailed;
    } else {
        DWORD magic;
        if (ReadAssetStream(&file, &magic, 4) == 4 && magic == CUE_FILE_MAGIC) {
            DWORD version;
            bool ok = ReadAssetStream(&file, &version, 4) == 4;
            if (ok && version == CUE_FILE_VERSION) {
                ok = ReadAssetStream(&file, &count, 4) == 4;
                if (ok && count != 0) {
                    points = new CuePoint[count];
                    unsigned int n = count;
                    ok = ReadAssetStream(&file, points, n * sizeof(CuePoint)) == n * sizeof(CuePoint);
                }
            }
            file.Close();
            if (ok) {
                result = CLR_Ok;
                qsort(points, count, sizeof(CuePoint), CompareCuePositions);
                return result;
            }
            result = CLR_BadFile;
        }
    }
    if (points != NULL) {
        delete[] points;
        points = NULL;
    }
    count = 0;
    return result;
}

int CueList::LoadWaveCues(char* path) {
    int result;
    if (points != NULL) {
        delete[] points;
        points = NULL;
    }
    count = 0;
    HMMIO file = mmioOpenA(path, NULL, 0);
    if (file == NULL) {
        result = CLR_OpenFailed;
    } else {
        MMCKINFO riff;
        riff.cksize = 0;
        riff.fccType = 0;
        riff.dwDataOffset = 0;
        riff.dwFlags = 0;
        riff.ckid = FOURCC_RIFF;
        riff.fccType = mmioStringToFOURCCA("WAVE", 0);
        MMCKINFO chunk;
        PCMWAVEFORMAT format;
        if (mmioDescend(file, &riff, NULL, MMIO_FINDRIFF) != 0) {
            goto badFile;
        }
        chunk.ckid = 0;
        chunk.cksize = 0;
        chunk.fccType = 0;
        chunk.dwDataOffset = 0;
        chunk.dwFlags = 0;
        chunk.ckid = mmioStringToFOURCCA("fmt ", 0);
        if (mmioDescend(file, &chunk, &riff, MMIO_FINDCHUNK) != 0) {
            goto badFile;
        }
        memset(&format, 0, sizeof(format));
        if (mmioRead(file, (HPSTR)&format, sizeof(format)) == -1 || format.wf.nSamplesPerSec == 0) {
            goto badFile;
        }
        mmioSeek(file, 0, SEEK_SET);
        mmioDescend(file, &riff, NULL, MMIO_FINDRIFF);
        chunk.ckid = 0;
        chunk.cksize = 0;
        chunk.fccType = 0;
        chunk.dwDataOffset = 0;
        chunk.dwFlags = 0;
        chunk.ckid = mmioStringToFOURCCA("cue ", 0);
        if (mmioDescend(file, &chunk, &riff, MMIO_FINDCHUNK) != 0
            || mmioRead(file, (HPSTR)&count, sizeof(count)) == -1) {
            goto badFile;
        }
        points = new CuePoint[count];
        result = CLR_Ok;
        for (unsigned int i = 0; i < count; i++) {
            if (mmioRead(file, (HPSTR)&points[i], sizeof(CuePoint)) == -1) {
                result = CLR_BadFile;
                break;
            }
            points[i].position = points[i].sampleOffset * 1000 / format.wf.nSamplesPerSec;
        }
        goto close;
    badFile:
        result = CLR_BadFile;
    close:
        mmioClose(file, 0);
        if (result == CLR_Ok) {
            qsort(points, count, sizeof(CuePoint), CompareCuePositions);
            return CLR_Ok;
        }
    }
    if (points != NULL) {
        delete[] points;
        points = NULL;
    }
    count = 0;
    return result;
}

int __cdecl CompareCuePositions(const void* a, const void* b) {
    DWORD first = static_cast<const CuePoint*>(a)->position;
    DWORD second = static_cast<const CuePoint*>(b)->position;
    if (first > second) {
        return 1;
    }
    return -(first < second);
}

// ---- The asset index

AssetMap::AssetMap(unsigned int hashSize) : m_entries(hashSize) {
}

void AssetMap::Clear(bool deleteAll) {
    if (deleteAll) {
        NiTMapIterator pos = m_entries.GetFirstPos();
        while (pos != NULL) {
            unsigned int key;
            AssetEntry* entry;
            m_entries.GetNext(pos, key, entry);
            if (entry != NULL) {
                AssetEntry_Destruct(entry);
                operator delete(entry);
            }
        }
    }
    m_entries.RemoveAll();
    if (deleteAll) {
        NiTListIterator pos = m_folders.GetHeadPos();
        while (pos != NULL) {
            String* folder = m_folders.RemovePos(pos);
            if (folder != NULL) {
                delete folder;
            }
        }
    }
    m_folders.RemoveAll();
}

// The entry for a file name (or, with g_assetsByPath, a path under the virtual root); NULL when there is none.
AssetEntry* AssetMap::Find(const char* path) {
    String name;
    string_set(&name, path);
    for (char* c = name.m_chars; c < name.m_chars + name.Length(); c++) {
        if (*c == '/') {
            *c = '\\';
        }
    }
    if (!g_assetsByPath) {
        int separator = name.ReverseFind('\\');
        if (separator >= 0) {
            String fileName = name.Mid(separator + 1, name.Length() - (separator + 1));
            string_setS(&name, &fileName);
        }
    } else if (name.m_chars[0] == '.' && name.m_chars[1] == '\\') {
        int length = name.Length() - 2;
        if (length < 0) {
            length = 0;
        }
        if (length + 2 > name.Length()) {
            length = name.Length() - 2;
        }
        if (name.Length() < 2) {
            length = 0;
        }
        String copy;
        {
            String rest;
            string_setFromSubstringS(&rest, name.m_chars, 2, length);
            string_setS2(&copy, &rest);
        }
        string_setS(&name, &copy);
    }
    _strlwr(name.m_chars);
    unsigned int crc = 0xffffffff;
    const unsigned char* next = (const unsigned char*)name.m_chars;
    for (int n = name.Length(); n != 0; n--) {
        crc = crc >> 8 ^ g_assetNameCrc.table[(*next ^ crc) & 0xff];
        next++;
    }
    AssetEntry* entry = NULL;
    m_entries.GetAt(crc, entry);
    return entry;
}

// Adds the files of dir and its subfolders (not hidden or system ones); with mountArchives the FPK archives in
// them too. Returns the number of entries added.
int AssetMap::ScanFolder(const char* dir, bool mountArchives, const char* virtualRoot) {
    int added = 0;
    if (dir == NULL || *dir == '\0') {
        return 0;
    }
    String path;
    string_set(&path, dir);
    for (char* c = path.m_chars; c < path.m_chars + path.Length(); c++) {
        if (*c == '/') {
            *c = '\\';
        }
    }
    if (path.m_chars[path.Length() - 1] != '\\') {
        string_append(&path, "\\");
    }
    String root;
    if (virtualRoot != NULL && *virtualRoot != '\0') {
        string_set(&root, virtualRoot);
        string_replaceChar(&root, '/', '\\');
    }
    String* folder = new String(path);
    AddFolder(folder);
    int dirLength = path.Length();
    string_append(&path, "*.*");
    WIN32_FIND_DATAA found;
    HANDLE search = FindFirstFileA(path.m_chars, &found);
    if (search == INVALID_HANDLE_VALUE) {
        return 0;
    }
    do {
        if ((found.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0) {
            continue;
        }
        if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (strcmp(found.cFileName, ".") != 0 && strcmp(found.cFileName, "..") != 0) {
                String parent = FUN_00476050(&path, dirLength);
                string_setS(&path, &parent);
                string_delete(&parent);
                string_append(&path, found.cFileName);
                added += ScanFolder(path.m_chars, mountArchives, root.m_chars);
            }
            continue;
        }
        if (mountArchives
            && _strnicmp(found.cFileName + strlen(found.cFileName) - ASSET_ARCHIVE_EXTENSION_LENGTH, ".FPK",
                         ASSET_ARCHIVE_EXTENSION_LENGTH) == 0) {
            FpkArchiveStorage storage;
            FpkArchive* archive = FpkArchive_Construct(storage.Get());
            added += archive->OpenArchive(found.cFileName, this, false);
            archive->CloseArchive();
            FpkArchive_Destruct(archive);
        }
        AssetEntry* entry;
        if (g_assetsByPath) {
            if (root.Length() != 0 && _strnicmp(folder->m_chars, root.m_chars, root.Length()) == 0) {
                folder->Delete(0, root.Length());
            }
            String fullName;
            entry = new AssetEntry(NULL, string_concatSC(folder, &fullName, found.cFileName)->m_chars,
                                   &found.ftLastWriteTime, found.nFileSizeLow, root.m_chars);
            string_delete(&fullName);
        } else {
            entry = new AssetEntry(folder, found.cFileName, &found.ftLastWriteTime, found.nFileSizeLow, NULL);
        }
        if (Add(entry, false)) {
            added++;
        }
    } while (FindNextFileA(search, &found));
    FindClose(search);
    return added;
}

// Takes the entry: adds it, or replaces an entry of the same name when replace is set or the new file is newer, or
// deletes it. True when it was added under a new name.
bool AssetMap::Add(AssetEntry* entry, bool replace) {
    if (entry->size == 0) {
        AssetEntry_Destruct(entry);
        operator delete(entry);
        return false;
    }
    if (replace && entry->container != NULL) {
        if (m_folders.FindPos(entry->container) == NULL) {
            AddFolder(entry->container);
        }
    }
    AssetEntry* existing;
    if (m_entries.GetAt(entry->nameCrc, existing)) {
        AssetEntry* dropped = entry;
        if (FUN_004b0fa0(&existing->name, &entry->name)
            && (replace || CompareFileTime(&entry->time, &existing->time) == 1)) {
            m_entries.SetAt(entry->nameCrc, entry);
            dropped = existing;
        }
        if (dropped != NULL) {
            AssetEntry_Destruct(dropped);
            operator delete(dropped);
        }
        return false;
    }
    m_entries.SetAt(entry->nameCrc, entry);
    return true;
}

void AssetMap::AddFolder(String* folder) {
    m_folders.AddTail(folder);
}

// An entry owns its container string when that is an archive name; folder names (ending in a backslash) belong
// to the map's folder list. AssetEntry's destructor (VirtualStream.h does not declare one yet) (lead).
void AssetEntry_Destruct(AssetEntry* entry) {
    String* container = entry->container;
    if (container != NULL && container->m_chars[container->Length() - 1] != '\\') {
        delete container;
        entry->container = NULL;
    }
    entry->path.Free();
    entry->name.Free();
}

// FpkArchive's constructor: a FileStream (the archive has no vtable of its own) and its Mutex.
FpkArchive* FpkArchive_Construct(FpkArchive* archive) {
    new (archive) FileStream;
    new (&archive->m_unk2C) Mutex;
    archive->m_entries = NULL;
    archive->m_version = 2;
    return archive;
}

void FpkArchive_Destruct(FpkArchive* archive) {
    archive->CloseArchive();
    s_archiveLock(archive)->Mutex::~Mutex();
    archive->FileStream::~FileStream();
}

FpkArchive* FpkArchive_DeletingDtor(FpkArchive* archive, unsigned int flags) {
    FpkArchive_Destruct(archive);
    if ((flags & 1) != 0) {
        operator delete(archive);
    }
    return archive;
}

// Scans dir and virtualRoot's folder into the index, then (when there is a copy source) starts the job that copies
// matching files from sourceDir into dir; *copyJob gets the job.
void AssetIndex::Mount(const char* dir, const char* virtualRoot, const char* sourceDir, const char* patterns,
                       Thread** copyJob) {
    if (dir != NULL && *dir != '\0') {
        String path;
        string_set(&path, dir);
        ScanArchives(path.m_chars, virtualRoot);
    }
    ScanArchives(sourceDir, virtualRoot);
    if (dir != NULL && *dir != '\0' && patterns != NULL && *patterns != '\0') {
        void* memory = operator new(FILE_COPY_JOB_SIZE);
        Thread* job = memory != NULL
            ? FileCopyJob_Construct(memory, this, sourceDir, dir, patterns, virtualRoot, copyJob == NULL)
            : NULL;
        job->Start(NULL);
        if (copyJob != NULL) {
            *copyJob = job;
        }
    }
}

void AssetIndex::UnmountAll() {
    Clear(true);
    NiTMapIterator pos = m_archives.GetFirstPos();
    while (pos != NULL) {
        const char* name;
        FpkArchive* archive;
        m_archives.GetNext(pos, name, archive);
        archive->CloseArchive();
        FpkArchive_DeletingDtor(archive, 1);
    }
    m_archives.RemoveAll();
}

// Adds the loose files under dir, then mounts each FPK archive directly in dir.
void AssetIndex::ScanArchives(const char* dir, const char* virtualRoot) {
    String name;
    String path;
    string_set(&path, dir);
    for (char* c = path.m_chars; c < path.m_chars + path.Length(); c++) {
        if (*c == '/') {
            *c = '\\';
        }
    }
    if (path.m_chars[path.Length() - 1] != '\\') {
        string_append(&path, "\\");
    }
    ScanFolder(path.m_chars, false, virtualRoot);
    int dirLength = path.Length();
    string_append(&path, "*.");
    string_append(&path, "FPK");
    WIN32_FIND_DATAA found;
    HANDLE search = FindFirstFileA(path.m_chars, &found);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            String parent = FUN_00476050(&path, dirLength);
            string_setS(&name, &parent);
            parent.Free();
            name.Append(found.cFileName, (int)strlen(found.cFileName));
            OpenArchive(name.m_chars, false);
        } while (FindNextFileA(search, &found));
        FindClose(search);
    }
}

// Mounts the archive at path under its upper-case file name and adds its files; returns how many were added.
int AssetIndex::OpenArchive(const char* path, bool replaceNewer) {
    String upper;
    string_set(&upper, path);
    _strupr(upper.m_chars);
    void* memory = operator new(sizeof(FpkArchive));
    FpkArchive* archive = memory != NULL ? FpkArchive_Construct(static_cast<FpkArchive*>(memory)) : NULL;
    int separator = upper.ReverseFind('\\');
    if (separator >= 0) {
        String fileName = upper.Mid(separator + 1, upper.Length() - (separator + 1));
        m_archives.SetAt(fileName.m_chars, archive);
    } else {
        m_archives.SetAt(upper.m_chars, archive);
    }
    return archive->OpenArchive(upper.m_chars, this, replaceNewer);
}

// A file of the index changed on disk: replaces its entry, and remounts it when it is an archive.
void AssetIndex::Refresh(AssetEntry* entry) {
    Add(entry, true);
    String* name = &entry->name;
    bool isArchive = name->Length() > 3
        && _stricmp(name->Mid(name->Length() - ASSET_ARCHIVE_EXTENSION_LENGTH,
                              ASSET_ARCHIVE_EXTENSION_LENGTH).m_chars, ".FPK") == 0;
    if (isArchive) {
        String upper;
        string_setS(&upper, name);
        int separator = upper.ReverseFind('\\');
        if (separator >= 0) {
            upper.Delete(0, separator + 1);
        }
        _strupr(upper.m_chars);
        FpkArchive* archive;
        if (m_archives.GetAt(upper.m_chars, archive)) {
            archive->CloseArchive();
            if (archive != NULL) {
                FpkArchive_DeletingDtor(archive, 1);
            }
        }
        String* container = entry->container != NULL ? entry->container : &g_emptyContainerName;
        String fullPath;
        string_setS(&upper, string_concatCS(container->m_chars, &fullPath, name));
        fullPath.Free();
        OpenArchive(upper.m_chars, true);
    }
}

// The archive an entry was read from; NULL for a loose file.
FpkArchive* AssetIndex::FindArchive(AssetEntry* entry) {
    FpkArchive* archive = NULL;
    if (entry == NULL || entry->container == NULL) {
        return NULL;
    }
    String* container = entry->container;
    if (container->m_chars[container->Length() - 1] == '\\') {
        return NULL;
    }
    String name;
    string_setS(&name, container);
    int separator = name.ReverseFind('\\');
    if (separator >= 0) {
        String fileName = name.Mid(separator + 1, name.Length() - (separator + 1));
        string_setS(&name, &fileName);
    }
    _strupr(name.m_chars);
    if (!m_archives.GetAt(name.m_chars, archive)) {
        archive = NULL;
    }
    return archive;
}

// Gamebryo's existence test for the files it loads, answered from the asset index (true when missing).
bool AssetMissing(const char* path) {
    return !AssetExists(path);
}

// ---- AssetFile

AssetFile* AssetFile::Create(const char* path, int niFileMode, unsigned int bufferSize) {
    return new AssetFile(path, niFileMode, bufferSize);
}

AssetFile::AssetFile(const char* path, int niFileMode, unsigned int bufferSize) {
    m_stream = NULL;
    AssetStream* stream = new AssetStream;
    if (stream != NULL) {
        stream->m_pArchive = NULL;
        stream->m_pEntry = NULL;
        if (path != NULL) {
            stream->Open(path, (eFileMode)(niFileMode + 1), (eFileFlags)0, bufferSize);
        }
        m_stream = stream;
        return;
    }
    m_stream = NULL;
}

AssetFile::~AssetFile() {
    m_stream->Close();
    if (m_stream != NULL) {
        delete m_stream;
        m_stream = NULL;
    }
}

AssetFile::operator bool() const {
    return m_stream->IsOpen();
}

unsigned int AssetFile::Read(void* buffer, unsigned int bytes) {
    return m_stream->Read(buffer, bytes);
}

unsigned int AssetFile::Write(const void* buffer, unsigned int bytes) {
    return m_stream->Write(buffer, bytes);
}

void AssetFile::Seek(int offset, int whence) {
    m_stream->Seek(offset, whence);
}
