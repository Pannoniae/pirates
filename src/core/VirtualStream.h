#ifndef CORE_VIRTUALSTREAM_H
#define CORE_VIRTUALSTREAM_H

#include "core/String.h"
#include "game/GameTypes.h"

// Process-level helpers of the file layer's address range. The buffered stream's members are written in
// VirtualStream.cpp (the class is in core/FileStream.h), the string tables', FPK archives' and file copy job's
// in core/StringTable.cpp and core/AssetIndex.cpp.

// The user's mouse-keys and sticky-keys settings, saved while the game runs with both turned off.
struct AccessibilityKeys {
    MOUSEKEYS mouseKeys;
    STICKYKEYS stickyKeys;

    AccessibilityKeys();
};

// The CRC-32 table the asset names are hashed with.
struct Crc32Table {
    unsigned int table[256];
    unsigned int unk400;
    unsigned int emptyCrc;  // the running CRC of four zero bytes

    explicit Crc32Table(unsigned int polynomial);
};

bool CheckSingleInstance(const char* mutexName, const char* windowClass, const char* windowName, HANDLE* mutex);

// A module's file version: the four numbers, the FileVersion string and both as text.
struct FileVersion {
    unsigned short major;
    unsigned short minor;
    unsigned short build;
    unsigned short revision;
    String versionString;
    String text;
};

void GetModuleVersion(HMODULE module, FileVersion* version);
void GetFileVersion(const char* path, FileVersion* version);

#endif
