#ifndef CORE_CONTAINERS_H
#define CORE_CONTAINERS_H

#include <NiTPointerList.h>
#include <NiTPointerMap.h>
#include <NiTStringMap.h>

#include "core/String.h"
#include "core/VirtualStream.h"
#include "game/GameTypes.h"

class TextFileStream;
class AssetStream;

// ---- Threads: a Win32 thread object that knows the thread that created it, and the locks it waits on

// A thread-local storage index, freed with the object.
class TlsSlot {
public:
    virtual ~TlsSlot();

    void* GetValue() const {
        return m_index != TLS_OUT_OF_INDEXES ? TlsGetValue(m_index) : NULL;
    }
    void SetValue(void* value) {
        if (m_index != TLS_OUT_OF_INDEXES) {
            TlsSetValue(m_index, value);
        }
    }

    DWORD m_index;
};

// The slot that holds each game thread's Thread object (NULL on threads the game did not start).
extern TlsSlot g_threadSlot;

class Mutex {
public:
    Mutex() : m_handle(NULL) {
        m_handle = CreateMutexA(NULL, FALSE, NULL);
        if (m_handle == NULL) {
            throw -1;
        }
    }
    virtual ~Mutex();

    // Waits for the mutex; on a game thread the wait also ends when the thread is told to stop.
    DWORD Lock();

    HANDLE m_handle;
};

// The semaphore a thread releases when it exits. Its destructor is core/VirtualStream's (OwnedHandle).
class Semaphore {
public:
    Semaphore() {}
    virtual ~Semaphore() {
        CloseHandle(m_handle);
    }

    HANDLE m_handle;
};

enum eThreadState {
    TS_Created = 0,
    TS_Running = 1,
    TS_NotResumed = 2,  // resumed without Start: the thread returned without running
    TS_Exiting = 3,
};

enum {
    THREAD_EXIT_SEMAPHORE_MAX = 1000000,
};

// A thread created suspended; Start resumes it. Run is the body; the thread ends through Exit, which tells the
// creating thread (the owner) and releases m_exitSemaphore.
class Thread {
public:
    Thread(int priority, unsigned int stackSize);
    virtual ~Thread();

    virtual void Run() {}
    virtual void OnExit() {}
    virtual void OnStart() {}
    virtual bool Unk4() {
        return false;
    }
    virtual void OnChildExit(Thread* child) {}

    static Thread* Current() {
        return static_cast<Thread*>(g_threadSlot.GetValue());
    }
    bool IsCurrent() const {
        return m_id == GetCurrentThreadId();
    }
    void Start(Mutex* startAfter) {
        m_startAfter = startAfter;
        if (!m_resumed) {
            m_resumed = 1;
            ResumeThread(m_handle);
        }
    }

    void StopAndWait();
    void ExitIfCurrent();
    void Exit();
    // Gives up the time slice; a game thread that has been told to stop exits here.
    static void Idle();
    void SetPriority(int priority);
    DWORD Wait(HANDLE handle, DWORD milliseconds);
    static unsigned int __stdcall Entry(void* thread);

    bool m_exited;
    Semaphore m_exitSemaphore;
    Thread* m_owner;  // the thread that created this one, or this one
    int m_state;      // eThreadState
    Mutex* m_startAfter;
    bool m_stopRequested;
    HANDLE m_stopEvent;  // manual reset: set to make the thread exit at its next wait
    unsigned char m_resumed : 1;
    unsigned char m_unk24Bit1 : 1;
    int m_unk28;
    HANDLE m_handle;
    unsigned int m_id;
};

// The first Thread object created; the creating thread is not a game thread itself.
extern Thread* g_firstThread;

// ---- Text lines and comma-separated tables

unsigned int ReadTextLines(struct2* lines, TextFileStream* file, bool unescape);

// A grid of strings loaded from a comma-separated file: a comma ends a cell, a line break ends a row, double
// quotes enclose a cell that holds commas or line breaks ("" for a quote character). Empty cells are not stored.
class CsvTable {
public:
    CsvTable(int rowCount, int columnCount, bool unk4);
    virtual ~CsvTable();

    bool Load(const char* path);
    bool Set(int row, int column, const char* text);
    const char* Get(int row, int column) const;

    bool m_unk4;
    String** m_rows;
    int m_rowCount;
    int m_columnCount;
};

// ---- Cue points of a sound: from a .cue file, or from the cue chunk of a .wav file

// A cue point as a wave file's cue chunk stores it.
struct CuePoint {
    DWORD name;
    DWORD position;  // milliseconds once loaded
    FOURCC chunk;
    DWORD chunkStart;
    DWORD blockStart;
    DWORD sampleOffset;
};

enum eCueLoadResult {
    CLR_Ok = 0,
    CLR_OpenFailed = 1,
    CLR_BadFile = 2,
    CLR_NotCueFile = -1,
};

enum {
    CUE_FILE_MAGIC = 0x20455543,  // "CUE "
    CUE_FILE_VERSION = 1,
    CUE_FILE_BUFFER_SIZE = 0x8000,
};

// Cue points sorted by position.
struct CueList {
    unsigned int count;
    CuePoint* points;

    int LoadCueFile(const char* path);
    int LoadWaveCues(char* path);
};

int __cdecl CompareCuePositions(const void* a, const void* b);

// ---- The asset index: every file of the game's folders and FPK archives by name

// The files of one source by the CRC of their lower-case names, and the folder strings the entries point into.
// The map and list are Gamebryo templates (NiTPointerMap, NiTPointerList).
struct AssetMap {
    explicit AssetMap(unsigned int hashSize);
    ~AssetMap() {
        Clear(true);
    }

    void Clear(bool deleteAll);
    AssetEntry* Find(const char* path);
    int ScanFolder(const char* dir, bool mountArchives, const char* virtualRoot);
    bool Add(AssetEntry* entry, bool replace);
    void AddFolder(String* folder);

    NiTPointerMap<unsigned int, AssetEntry*> m_entries;
    NiTPointerList<String*> m_folders;
};

// All the game's assets: the loose files, and each mounted FPK archive by its upper-case file name. Constructed in
// render/ShipShaders.
struct AssetIndex : AssetMap {
    void Mount(const char* dir, const char* virtualRoot, const char* sourceDir, const char* patterns,
               Thread** copyJob);
    void UnmountAll();
    void ScanArchives(const char* dir, const char* virtualRoot);
    int OpenArchive(const char* path, bool replaceNewer);
    void Refresh(AssetEntry* entry);
    FpkArchive* FindArchive(AssetEntry* entry);

    NiTStringPointerMap<FpkArchive*> m_archives;
};

// When set, entries are named by their path under the virtual root instead of by their file name.
extern bool g_assetsByPath;

void AssetEntry_Destruct(AssetEntry* entry);

FpkArchive* FpkArchive_Construct(FpkArchive* archive);
void FpkArchive_Destruct(FpkArchive* archive);
FpkArchive* FpkArchive_DeletingDtor(FpkArchive* archive, unsigned int flags);

bool AssetMissing(const char* path);

// ---- Gamebryo's file interface over an asset stream (the class NiFile's create callback makes)

class AssetFile {
public:
    AssetFile(const char* path, int niFileMode, unsigned int bufferSize);
    virtual ~AssetFile();
    virtual operator bool() const;
    virtual unsigned int Read(void* buffer, unsigned int bytes);
    virtual unsigned int Write(const void* buffer, unsigned int bytes);
    virtual void Seek(int offset, int whence);

    static AssetFile* Create(const char* path, int niFileMode, unsigned int bufferSize);

    AssetStream* m_stream;
};

#endif
