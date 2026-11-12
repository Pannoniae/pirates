#ifndef CORE_VIRTUALSTREAM_H
#define CORE_VIRTUALSTREAM_H

#include <NiTArray.h>
#include <NiTMap.h>

#include "core/FileStream.h"
#include "core/String.h"
#include "game/GameTypes.h"
#include "game/ShipSpawn.h"

// The low-level file layer: the buffered stream behind FileStream, the STBL string tables, the FPK archive
// directory, the job that copies a folder into the asset index, and a few process-level helpers.

// The user's mouse-keys and sticky-keys settings, saved while the game runs with both turned off.
struct AccessibilityKeys
{
    MOUSEKEYS mouseKeys;
    STICKYKEYS stickyKeys;

    AccessibilityKeys();
};

// The CRC-32 table the asset names are hashed with.
struct Crc32Table
{
    unsigned int table[256];
    unsigned int unk400;
    unsigned int emptyCrc;  // the running CRC of four zero bytes

    explicit Crc32Table(unsigned int polynomial);
};

// The buffered stream FileStream::Open puts in front of a file. BufferedStream's constructor, destructor and Flush
// are core/FileStream's.
class VirtualStream
{
public:
    VirtualStream() : m_bufferSize(0), m_length(0), m_filled(0), m_index(0)
    {
    }
    virtual ~VirtualStream()
    {
    }
    virtual void Flush() = 0;
    virtual DWORD Read(void* dest, DWORD count) = 0;
    virtual DWORD Seek(LONG distance, DWORD method) = 0;
    virtual DWORD Write(const void* data, DWORD count) = 0;
    virtual void* AllocateBuffer() = 0;

    void Reset(int bufferSize, DWORD length)
    {
        m_bufferSize = bufferSize;
        m_length = length;
        m_filled = 0;
        m_index = 0;
        AllocateBuffer();
    }

protected:
    int m_bufferSize;
    DWORD m_length;
    int m_position;   // where the file's readable range starts
    DWORD m_filled;   // bytes of the buffer read from the file
    DWORD m_index;    // the next byte of the buffer to read, or the bytes waiting to be written
};

class BufferedStream : public VirtualStream
{
public:
    BufferedStream(FileStream* stream, int bufferSize);
    virtual ~BufferedStream();
    virtual void Flush();
    virtual DWORD Read(void* dest, DWORD count);
    virtual DWORD Seek(LONG distance, DWORD method);
    virtual DWORD Write(const void* data, DWORD count);
    virtual void* AllocateBuffer();

private:
    DWORD ClampPosition(LONG distance, DWORD method, DWORD position);
    void FlushBuffer();

    FileStream* m_stream;
    unsigned char* m_buffer;
};

// A slot of the string table's recently-used cache: a string and the tick it was last read.
struct StringCacheSlot
{
    String text;
    DWORD lastUsed;
};

// NiTArray's layout with StringCacheSlot elements.
struct StringCacheSlotArray
{
    void* vtbl;
    StringCacheSlot* items;
    unsigned int capacity;
    unsigned int count;
    unsigned int used;
    unsigned int growBy;
};

typedef NiTMap<unsigned int, unsigned int> IndexMap;

// What the cache does with the string of an evicted slot.
enum eCacheOwnership
{
    CO_NONE = 0,
    CO_DELETE = 1,
    CO_DELETE_ARRAY = 2,
    CO_EMPTY = 3,
};

// The string table's cache of recently read strings, keyed by entry index.
struct StringTableCache
{
    int ownership;  // eCacheOwnership
    StringCacheSlotArray slots;
    IndexMap indexToSlot;
};

// A string table file (STBL): a header, a key-hash index, then fixed-size entries of a length word and the
// characters. Its constructor and destructor are core/Remarks'.
struct StringTable
{
    void* vtbl;
    int version;
    int wideChars;                    // the entries are 16-bit characters
    int unk0C;
    StringTableCache cache;
    AssetStream file;
    String path;
    struct2* block;                   // strings: the block of entries around the last one read, or NULL
    IndexMap* keys;                   // key hash -> entry index, or NULL
    unsigned int indexSize;           // bytes of the key index in the file
    unsigned int count;
    unsigned int entrySize;           // bytes of an entry's characters, not counting its length word
    unsigned int blockFirst;
    unsigned int dataOffset;
};

// What StringTable_Open and its helpers return.
enum eStringTableError
{
    STE_OK = 0,
    STE_BAD_MAGIC = 2,
    STE_NO_PATH = 3,
    STE_OPEN_FAILED = 9,
    STE_NO_MEMORY = 10,
    STE_INDEX_READ_FAILED = 11,
    STE_READ_FAILED = 12,
};

int StringTable_Open(const String* path, StringTable* table, bool useBlockCache, bool makeCurrent);
int StringTable_ReadHeader(StringTable* table);
int StringTable_ReadIndex(StringTable* table);
void StringTable_Close(StringTable* table);
bool StringTable_Lookup(StringTable* table, unsigned int keyHash, String* out);
bool StringTable_ReadEntry(StringTable* table, unsigned int index, String* out);
bool StringTable_GetFromBlock(StringTable* table, unsigned int index, String* out);
bool StringTable_FillBlock(StringTable* table, unsigned int index);
void SuspendStringTables();
void ResumeStringTables();
bool StringTableCache_Find(StringTableCache* cache, unsigned int index, String* out);
void StringTableCache_Insert(StringTableCache* cache, unsigned int index, const String* text);
unsigned int StringTableCache_EvictOldest(StringTableCache* cache);
// NiTArray<StringCacheSlot>::SetAt: engine template code in this unit's range, not transcribed.
void StringCacheSlots_SetAt(StringCacheSlotArray* slots, unsigned int index, const StringCacheSlot* slot);

bool CheckSingleInstance(const char* mutexName, const char* windowClass, const char* windowName, HANDLE* mutex);

// A module's file version: the four numbers, the FileVersion string and both as text.
struct FileVersion
{
    unsigned short major;
    unsigned short minor;
    unsigned short build;
    unsigned short revision;
    String versionString;
    String text;
};

void GetModuleVersion(HMODULE module, FileVersion* version);
void GetFileVersion(const char* path, FileVersion* version);

// One file of the asset index: a member of an FPK archive, or a loose file a FileCopyJob copied in.
struct AssetEntry
{
    FILETIME time;
    String name;                      // lower case
    String path;
    String* container;                // the archive or folder the entry is in
    unsigned int position;
    unsigned int size;
    unsigned int offset;
    unsigned int nameCrc;
    int unk24;

    AssetEntry() : container(NULL), position(0), size(0), offset(0), nameCrc(0), unk24(0)
    {
        time.dwLowDateTime = 0;
        time.dwHighDateTime = 0;
    }
    AssetEntry(String* container, const char* name, const FILETIME* time, unsigned int size, const char* path)
        : unk24(0)
    {
        Set(container, name, time, size, path);
    }

    void Set(String* container, const char* name, const FILETIME* time, unsigned int size, const char* path);
    void HashName();
};

// Moves an archive member's read position, clamped to the member; 0 for no entry.
unsigned int AssetEntry_Seek(LONG distance, DWORD method, AssetEntry* entry);

// core/Containers' asset map: crc of the name -> AssetEntry.
struct AssetMap;

// An FPK archive: the stream over the archive file and its directory.
struct FpkArchive : public FileStream
{
    AssetMap* m_entries;
    int m_unk2C;
    HANDLE m_mutex;
    unsigned int m_version;

    int OpenArchive(const char* path, AssetMap* entries, bool replaceNewer);
    void CloseArchive();
    int ReadDirectory(AssetMap* entries, bool replaceNewer);
    bool ReadEntryHeader(AssetEntry* entry);
    DWORD ReadEntry(DWORD count, AssetEntry* entry, void* dest);
};

// A handle closed with its owner (the worker thread's semaphore).
class OwnedHandle
{
public:
    virtual ~OwnedHandle()
    {
        CloseHandle(m_handle);
    }

    HANDLE m_handle;
};

// A worker thread that copies the files of a folder that match a list of patterns into a destination folder and
// adds each copied file to the asset index.
struct FileCopyJob;

FileCopyJob* FileCopyJob_Construct(FileCopyJob* job, void* assetIndex, const char* sourceDir, const char* destDir,
                                   const char* patterns, const char* virtualRoot, bool deleteWhenDone);
void FileCopyJob_Run(FileCopyJob* job);
void FileCopyJob_CopyMatching(FileCopyJob* job, const char* dir, const char* pattern);
void FileCopyJob_CopyFile(FileCopyJob* job, const char* dir, const WIN32_FIND_DATAA* found);
bool IsFileCopyCurrent(const char* src, const char* dest);
void FileCopyJob_CreateDirs(FileCopyJob* job, const char* relativeDir);
DWORD CALLBACK ProgressRoutine(LARGE_INTEGER totalSize, LARGE_INTEGER transferred, LARGE_INTEGER streamSize,
                               LARGE_INTEGER streamTransferred, DWORD streamNumber, DWORD reason, HANDLE src,
                               HANDLE dest, LPVOID data);
FileCopyJob* FileCopyJob_DeletingDtor(FileCopyJob* job, unsigned char flags);
void FileCopyJob_Destruct(FileCopyJob* job);
void FileCopyJob_Finished(FileCopyJob* job);

#endif
