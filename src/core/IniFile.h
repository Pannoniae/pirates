#ifndef CORE_INIFILE_H
#define CORE_INIFILE_H

#include <NiTArray.h>

#include "core/FileStream.h"
#include "core/String.h"
#include "game/GameTypes.h"

// Ini files: [group] lines and key = value lines; a .pse file is the same text, encrypted (every character one up,
// string_shiftUp).

struct IniKey {
    String name;
    String value;
    int intValue;
    float floatValue;
};

struct IniGroup {
    ~IniGroup();

    String name;
    NiTArray<IniKey*> keys;
};

struct IniFile {
    ~IniFile();

    NiTArray<IniGroup*> groups;
    IniGroup* current;
};

bool IniFile_Load(IniFile* ini, const char* path);
bool IniFile_Parse(IniFile* ini, const char* path);
bool IniFile_SetGroup(IniFile* ini, const char* name);
bool IniFile_AddGroup(IniFile* ini, const char* name);
bool IniFile_GetInt(IniFile* ini, const char* key, int* value);
bool IniFile_GetFloat(IniFile* ini, const char* key, float* value);
bool IniFile_GetText(IniFile* ini, const char* key, char* buffer);
bool IniFile_GetString(IniFile* ini, const char* key, String* value);
bool IniFile_SetInt(IniFile* ini, const char* key, const int* value);
bool IniFile_SetFloat(IniFile* ini, const char* key, const float* value);
bool IniFile_SetString(IniFile* ini, const char* key, const char* value);
bool IniFile_PutInt(IniFile* ini, const char* key, const int* value);
bool IniFile_PutFloat(IniFile* ini, const char* key, const float* value);
bool IniFile_PutString(IniFile* ini, const char* key, const char* value);
bool IniFile_Save(IniFile* ini, const char* path, bool encrypt);

// A file in the current directory under a fresh temporary name, deleted when closed.
class TempFile : public FileStream {
public:
    TempFile();
    virtual ~TempFile();

    String m_path;
};

#endif
