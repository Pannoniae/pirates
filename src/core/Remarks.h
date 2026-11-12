#ifndef CORE_REMARKS_H
#define CORE_REMARKS_H

#include <stdarg.h>

#include "core/FileStream.h"
#include "core/String.h"
#include "core/TextFormat.h"
#include "core/VirtualStream.h"
#include "game/GameGlobals.h"
#include "game/GameTypes.h"
#include "game/ShipSpawn.h"

// ---- Remarks: debug output by named group, each group with its own verbosity level

// A remark prints when its level is at most its group's level; level 0 prints whenever remarks are on.
enum eRemarkLevel {
    RL_Always = 0,
    RL_Info = 1,
    RL_Warning = 2,
    RL_Detail = 3,
};

enum {
    REMARK_GROUP_CAPACITY = 32,
    REMARK_LEVEL_MAX = RL_Detail,
};

// Where remark text goes; the default is OutputRemarkToDebugger.
typedef void (*RemarkWriter)(const char* text, int level);

extern RemarkWriter g_remarkWriter;
extern int g_bOutputRemarks;
// Two bits per registered group: the highest level of remark that group still prints.
extern unsigned __int64 g_remarkLevels;
extern unsigned int g_remarkGroupCount;
extern const char* g_remarkGroups[REMARK_GROUP_CAPACITY];
extern const char* g_mainRemarkGroup;
extern const char* g_iniParserRemarkGroup;

void OutputDebugStringF(const char* format, ...);
void OutputRemarkStringF(const char* format, ...);
void OutputRemarkToDebugger(const char* text, int level);
bool OutputMainRemarksF(int level, const char* format, ...);
void SetRemarkGroupLevel(unsigned int group, int level);
bool RemarkGroupNameMatches(const char* groupName, const char* option);
void ParseRemarkOptions(const char* commandLine);
const char* RegisterRemarkGroup(const char* name);
bool OutputRemarksVF(const char* group, int level, const char* format, va_list args);
bool OutputIniParserRemarksF(int level, const char* format, ...);

// ---- Text files (game/ShipSpawn's TextFileStream): 8-bit or UTF-16 text, from disk or from a pack

// Callers written against the earlier name.
typedef TextFileStream TextFile;

void TextFile_DetectEncoding(TextFileStream* file);
void TextFile_LoadText(TextFileStream* file);
int TextFile_ReadLineNarrow(TextFileStream* file, char** line);
int TextFile_ReadLine(TextFileStream* file, char** line);
int TextFile_ReadLineWide(TextFileStream* file, wchar_t** line);
int TextFile_WriteLine(TextFileStream* file, char** line);
int TextFile_WriteNarrowLine(TextFileStream* file, char** line);
int TextFile_WriteWideLine(TextFileStream* file, wchar_t** line);
bool TextFile_ReadCharNarrow(TextFileStream* file, char* c);
bool TextFile_ReadChar(TextFileStream* file, char* c);
bool TextFile_ReadWideChar(TextFileStream* file, wchar_t* c);
void TextFile_UnreadChar(TextFileStream* file, char c);

// A file in the current directory under a fresh temporary name, deleted when closed.
class TempFile : public FileStream {
public:
    TempFile();
    virtual ~TempFile();

    String m_path;
};

// ---- Ini files: [group] lines and key = value lines; a .pse file is the same text, encrypted

struct IniKey
{
    char* name;
    char* value;
    int intValue;
    float floatValue;
};

struct IniGroup
{
    char* name;
    struct2 keys;  // NiTArray<IniKey*>
};

struct IniFile
{
    struct2 groups;  // NiTArray<IniGroup*>
    IniGroup* current;
};

void IniFile_Destroy(IniFile* ini);
bool IniFile_Load(IniFile* ini, const char* path);
bool IniFile_Parse(IniFile* ini, const char* path);
bool IniFile_SetGroup(IniFile* ini, const char* name);
bool IniFile_AddGroup(IniFile* ini, const char* name);
bool IniFile_GetInt(IniFile* ini, const char* key, int* value);
bool IniFile_GetFloat(IniFile* ini, const char* key, float* value);
bool IniFile_GetText(IniFile* ini, const char* key, char* buffer);
bool IniFile_GetString(IniFile* ini, const char* key, char** value);
bool IniFile_SetInt(IniFile* ini, const char* key, const int* value);
bool IniFile_SetFloat(IniFile* ini, const char* key, const float* value);
bool IniFile_SetString(IniFile* ini, const char* key, const char* value);
bool IniFile_PutInt(IniFile* ini, const char* key, const int* value);
bool IniFile_PutFloat(IniFile* ini, const char* key, const float* value);
bool IniFile_PutString(IniFile* ini, const char* key, const char* value);
bool IniFile_Save(IniFile* ini, const char* path, bool encrypt);
void IniGroup_Destroy(IniGroup* group);

#endif
