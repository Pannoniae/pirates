#include "core/Remarks.h"

#include <ctype.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "battle/BattleShipMotion.h"
#include "menu/LoadSaveMenu.h"
#include "render/HudDraw.h"
#include "render/WaterSparkle.h"

// Not in GameGlobals.h yet (lead):
extern int g_tempFileCount;                         // 4cad08
extern stringint_map_vtbl g_intMapVtbl;             // 310678
extern void* g_stringTableVtbl[];                   // 310694
extern void* g_stringCacheSlotArrayVtbl[];          // 3106a4

// Wrong in battle/BattleShipMotion.h (lead): the first count characters of source.
String FUN_00476050(const String* source, int count);

// The game's strings in plain structs are a char* (or void*) laid out as a String.
static String* RemarksStr(char** text)
{
    return reinterpret_cast<String*>(text);
}

static String* RemarksStr(void** text)
{
    return reinterpret_cast<String*>(text);
}

static WideString* RemarksWide(wchar_t** text)
{
    return reinterpret_cast<WideString*>(text);
}

// The pack entry an asset stream reads from (AssetStream::m_pEntry is typed ArchiveEntry, reported).
static AssetEntry* RemarksEntry(AssetStream* stream)
{
    return reinterpret_cast<AssetEntry*>(stream->m_pEntry);
}

// ---- Remarks

static int RemarksToUpper(int c)
{
    return c >= -128 && c < 256 ? toupper((unsigned char)c) : 0;
}

static void SetAllRemarkLevels(int level)
{
    if (level < 0) {
        level = 0;
    } else if (level > REMARK_LEVEL_MAX) {
        level = REMARK_LEVEL_MAX;
    }
    // The level repeated in every group's two bits.
    g_remarkLevels = (__int64)level * 0x5555555555555555i64;
}

void OutputDebugStringF(const char* format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    _vsnprintf(buffer, sizeof(buffer) - 4, format, args);
    OutputDebugStringA(buffer);
}

void OutputRemarkStringF(const char* format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
    _vsnprintf(buffer, sizeof(buffer) - 4, format, args);
    g_remarkWriter(buffer, RL_Always);
}

void OutputRemarkToDebugger(const char* text, int level)
{
    OutputDebugStringA(text);
}

bool OutputMainRemarksF(int level, const char* format, ...)
{
    if (!g_bOutputRemarks || (level != RL_Always && g_remarkLevels == 0)) {
        return false;
    }
    va_list args;
    va_start(args, format);
    return OutputRemarksVF(g_mainRemarkGroup, level, format, args);
}

void SetRemarkGroupLevel(unsigned int group, int level)
{
    if (level < 0) {
        level = 0;
    } else if (level > REMARK_LEVEL_MAX) {
        level = REMARK_LEVEL_MAX;
    }
    int shift = group * 2;
    g_remarkLevels = (g_remarkLevels & ~((unsigned __int64)REMARK_LEVEL_MAX << shift))
        | ((unsigned __int64)level << shift);
}

bool RemarkGroupNameMatches(const char* groupName, const char* option)
{
    while (*option != '\0') {
        if (RemarksToUpper(*option) != RemarksToUpper(*groupName)) {
            break;
        }
        ++option;
        ++groupName;
    }
    return *option == ' ' || *option == '\0';
}

// /R<level> sets every group's level, /R<level>:<group> the named group's (0 to 3).
void ParseRemarkOptions(const char* commandLine)
{
    const char* p = commandLine;
    while (*p != '\0') {
        if (*p++ == '/' && *p == 'R') {
            unsigned int level = *++p - '0';
            if (level <= REMARK_LEVEL_MAX) {
                char separator = *++p;
                g_bOutputRemarks = 1;
                if (separator == ' ' || separator == '\0') {
                    SetAllRemarkLevels(level);
                } else {
                    ++p;
                    if (separator == ':') {
                        for (unsigned int group = 0; group < g_remarkGroupCount; ++group) {
                            if (RemarkGroupNameMatches(g_remarkGroups[group], p)) {
                                SetRemarkGroupLevel(group, level);
                            }
                        }
                    }
                }
            }
        }
    }
}

const char* RegisterRemarkGroup(const char* name)
{
    unsigned int index = 0;
    while (index < g_remarkGroupCount && g_remarkGroups[index] != name) {
        ++index;
    }
    if (index < g_remarkGroupCount) {
        if (index != 0) {
            return NULL;
        }
    } else if (g_remarkGroupCount < REMARK_GROUP_CAPACITY) {
        g_remarkGroups[g_remarkGroupCount] = name;
        ++g_remarkGroupCount;
    } else {
        OutputMainRemarksF(RL_Always, "Remark Group List *** FULL ***");
    }
    g_remarkLevels = 0;
    ParseRemarkOptions(GetCommandLineA());
    OutputMainRemarksF(RL_Info, "Adding remark group #%d - \"%s\"", index, name);
    return name;
}

bool OutputRemarksVF(const char* group, int level, const char* format, va_list args)
{
    unsigned int index = 0;
    while (index < g_remarkGroupCount && g_remarkGroups[index] != group) {
        ++index;
    }
    if (index >= g_remarkGroupCount) {
        OutputRemarkStringF("Remark Group \"%s\" *** NOT FOUND ***\n", group);
        index = 0;
    }
    if (level > (int)((g_remarkLevels >> (index * 2)) & REMARK_LEVEL_MAX)) {
        return false;
    }
    if (format != NULL) {
        char buffer[1024];
        strncpy(buffer, group, 64);
        char* text = buffer + strlen(buffer);
        *text++ = ':';
        *text++ = ' ';
        int length = _vsnprintf(text, buffer + sizeof(buffer) - 4 - text, format, args);
        text[length] = '\n';
        text[length + 1] = '\0';
        g_remarkWriter(buffer, level);
    }
    return true;
}

bool OutputIniParserRemarksF(int level, const char* format, ...)
{
    if (!g_bOutputRemarks || (level != RL_Always && g_remarkLevels == 0)) {
        return false;
    }
    va_list args;
    va_start(args, format);
    return OutputRemarksVF(g_iniParserRemarkGroup, level, format, args);
}

// ---- Text files

// Positions the stream over the raw bytes; a pack entry's position is clamped to it.
static void RemarksSeekText(TextFileStream* file, int offset)
{
    AssetEntry* entry = RemarksEntry(file);
    if (entry != NULL) {
        if (offset <= 0) {
            offset = 0;
        } else if ((unsigned int)offset > entry->size) {
            offset = entry->size;
        }
        entry->position = offset;
    } else {
        file->FileStream::Seek(offset, FILE_BEGIN);
    }
}

static DWORD RemarksReadText(TextFileStream* file, void* dest, DWORD count)
{
    AssetEntry* entry = RemarksEntry(file);
    if (entry != NULL) {
        return static_cast<FpkArchive*>(file->m_pArchive)->ReadEntry(count, entry, dest);
    }
    return file->FileStream::Read(dest, count);
}

static void RemarksInitTextFile(TextFileStream* file)
{
    file->m_pArchive = NULL;
    file->m_pEntry = NULL;
    file->m_bWide = 0;
    file->m_unk3C = 0;
    file->m_textStart = 0;
}

// After opening: the text starts where the byte-order mark ends; a file opened for reading is read whole.
static void RemarksBeginText(TextFileStream* file)
{
    AssetEntry* entry = RemarksEntry(file);
    if (entry != NULL) {
        file->m_textStart = entry->position;
    } else {
        file->m_textStart = file->FileStream::Seek(0, FILE_CURRENT);
    }
    if (file->GetMode() == FM_Read) {
        TextFile_LoadText(file);
    }
}

static bool RemarksAtEnd(TextFileStream* file)
{
    return file->Seek(0, FILE_CURRENT) >= file->GetLength();
}

void TextFile_DetectEncoding(TextFileStream* file)
{
    unsigned char bom[4] = { 0xCC, 0xCC, 0xCC, 0xCC };
    RemarksReadText(file, bom, sizeof(bom));
    if (bom[0] == 0xEF) {
        if (bom[1] == 0xBB && bom[2] == 0xBF) {
            file->m_bWide = 1;
            RemarksSeekText(file, 3);
            return;
        }
    } else if ((bom[0] == 0xFF && bom[1] == 0xFE) || (bom[0] == 0xFE && bom[1] == 0xFF)) {
        file->m_bWide = 1;
        RemarksSeekText(file, 2);
        return;
    } else if (bom[0] == 0x00 && bom[1] == 0x00 && bom[2] == 0xFE && bom[3] == 0xFF) {
        file->m_bWide = 1;
        SeekAssetStream(file, 4, FILE_BEGIN);
        return;
    }
    file->m_bWide = 0;
    RemarksSeekText(file, 0);
}

void TextFile_LoadText(TextFileStream* file)
{
    if (file->AssetStream::GetLength() == 0) {
        file->m_unk3C = 0;
        return;
    }
    DWORD byteCount = file->AssetStream::GetLength() - file->m_textStart;
    RemarksSeekText(file, file->m_textStart);
    if (file->m_bWide == 0) {
        RemarksReadText(file, file->m_text.GetBuffer(byteCount), byteCount);
        file->m_text.ReleaseBuffer(byteCount);
    } else {
        int count = byteCount >> 1;
        RemarksReadText(file, file->m_wideText.GetBuffer(count), byteCount);
        file->m_wideText.ReleaseBuffer(count);
    }
    file->m_unk3C = 0;
}

DWORD TextFileStream::Seek(LONG distance, DWORD method)
{
    if (GetMode() != FM_Read) {
        if (m_bWide) {
            distance *= 2;
        }
        if (method == FILE_BEGIN) {
            distance += m_textStart;
        }
        DWORD position;
        if (m_pEntry != NULL) {
            position = AssetEntry_Seek(distance, method, RemarksEntry(this));
        } else {
            position = FileStream::Seek(distance, method);
        }
        position -= m_textStart;
        if (m_bWide) {
            position >>= 1;
        }
        return position;
    }
    if (distance == 0 && method == FILE_CURRENT) {
        return m_unk3C;
    }
    DWORD length = m_bWide == 0 ? m_text.Length() : m_wideText.Length();
    switch (method) {
    case FILE_BEGIN:
        if (distance <= 0) {
            m_unk3C = 0;
        } else if ((DWORD)distance > length) {
            m_unk3C = length;
        } else {
            m_unk3C = distance;
        }
        break;
    case FILE_CURRENT:
        if (distance > 0) {
            distance += m_unk3C;
            if ((DWORD)distance > length) {
                m_unk3C = length;
            } else {
                m_unk3C = distance;
            }
        } else if ((DWORD)-distance > (DWORD)m_unk3C) {
            m_unk3C = 0;
        } else {
            m_unk3C += distance;
        }
        break;
    case FILE_END:
        if (distance >= 0) {
            m_unk3C = length;
        } else if ((DWORD)-distance > length) {
            m_unk3C = 0;
        } else {
            m_unk3C = length + distance;
        }
        break;
    }
    return m_unk3C;
}

int TextFile_ReadLineNarrow(TextFileStream* file, char** line)
{
    if (file->m_bWide != 1) {
        return TextFile_ReadLine(file, line);
    }
    WideString wideLine;
    int result = TextFile_ReadLineWide(file, &wideLine.m_chars);
    string_setWide(RemarksStr(line), wideLine.m_chars, 0, wideLine.m_chars != NULL ? wcslen(wideLine.m_chars) : 0);
    return result;
}

int TextFile_ReadLine(TextFileStream* file, char** line)
{
    if (file->m_bWide != 0) {
        return 0;
    }
    String* text = RemarksStr(line);
    if (file->GetMode() == FM_Read) {
        int end = file->m_text.Find('\n', file->m_unk3C);
        if (end == -1) {
            end = file->m_text.Length();
        }
        String part = file->m_text.Mid(file->m_unk3C, end - file->m_unk3C);
        string_setS(text, &part);
        file->m_unk3C = end + 1;
        if ((DWORD)file->m_unk3C > file->GetLength()) {
            file->m_unk3C = file->GetLength();
        }
    } else {
        if (text->Length() != 0) {
            text->m_chars[0] = '\0';
            text->Header()->length = 0;
        }
        char c;
        bool failed;
        do {
            failed = !TextFile_ReadChar(file, &c);
            if (!failed) {
                string_appendChar((void**)line, c);
            }
        } while (c != '\n' && !failed);
    }
    string_trimStartSet(text, "\r\n");
    string_trimEndSet(text, "\r\n");
    return text->Length();
}

int TextFile_ReadLineWide(TextFileStream* file, wchar_t** line)
{
    if (file->m_bWide != 1) {
        return 0;
    }
    WideString* text = RemarksWide(line);
    if (file->GetMode() == FM_Read) {
        int end;
        const wchar_t* newline;
        if (file->m_unk3C >= file->m_wideText.Length() || file->m_unk3C < 0
            || (newline = wcschr(file->m_wideText.m_chars + file->m_unk3C, L'\n')) == NULL
            || (end = newline - file->m_wideText.m_chars) == -1) {
            end = file->m_wideText.Length();
        }
        *text = file->m_wideText.Mid(file->m_unk3C, end - file->m_unk3C);
        file->m_unk3C = end + 1;
        if ((DWORD)file->m_unk3C > file->GetLength()) {
            file->m_unk3C = file->GetLength();
        }
    } else {
        if (text->Length() != 0) {
            text->m_chars[0] = 0;
            text->Header()->length = 0;
        }
        wchar_t c;
        bool failed;
        do {
            failed = !TextFile_ReadWideChar(file, &c);
            if (!failed) {
                text->AppendChar(c);
            }
        } while (c != L'\n' && !failed);
    }
    wstring_trimStartSet(text, L"\r\n");
    wstring_trimEndSet(text, L"\r\n");
    return text->Length();
}

DWORD TextFileStream::Read(void* dest, DWORD count)
{
    if (count == 0) {
        return 0;
    }
    if (GetMode() == FM_Read) {
        if (m_bWide == 0) {
            DWORD available = m_text.Length() - m_unk3C;
            if (count > available) {
                count = available;
            }
            if (count != 0) {
                memcpy(dest, m_text.m_chars + m_unk3C, count);
            }
        } else {
            DWORD available = m_wideText.Length() - m_unk3C;
            if (count > available) {
                count = available;
            }
            if (count != 0) {
                memcpy(dest, m_wideText.m_chars + m_unk3C, count * sizeof(wchar_t));
            }
        }
        m_unk3C += count;
        return count;
    }
    DWORD bytesRead = RemarksReadText(this, dest, count * ((m_bWide != 0) + 1));
    return bytesRead / ((m_bWide != 0) + 1);
}

int TextFile_WriteLine(TextFileStream* file, char** line)
{
    if (file->m_bWide != 1) {
        return TextFile_WriteNarrowLine(file, line);
    }
    WideString wideLine;
    wstring_setNarrow(&wideLine, *line, 0, *line != NULL ? strlen(*line) : 0);
    return TextFile_WriteWideLine(file, &wideLine.m_chars);
}

// A string whose capacity is negative is emptied and given its length back before its characters are written.
template <class T>
static void RemarksUnlock(BasicString<T>* text)
{
    int length = text->Length();
    if (text->Capacity() < 0) {
        if (length != 0) {
            text->m_chars[0] = 0;
            text->Header()->length = 0;
        }
        text->Header()->length = length;
    }
}

int TextFile_WriteNarrowLine(TextFileStream* file, char** line)
{
    if (file->m_bWide != 0) {
        return 0;
    }
    String* text = RemarksStr(line);
    int length = text->Length();
    RemarksUnlock(text);
    int written = file->Write(text->m_chars, length);
    file->Write("\r\n", 2);
    return written;
}

int TextFile_WriteWideLine(TextFileStream* file, wchar_t** line)
{
    if (file->m_bWide != 1) {
        return 0;
    }
    WideString* text = RemarksWide(line);
    int length = text->Length();
    RemarksUnlock(text);
    int written = file->Write(text->m_chars, length);
    file->Write(L"\r\n", 2);
    return written;
}

DWORD TextFileStream::Write(const void* data, DWORD count)
{
    if (count == 0) {
        return 0;
    }
    if (m_bWide == 0) {
        return FileStream::Write(data, count);
    }
    return FileStream::Write(data, count * 2) >> 1;
}

bool TextFile_ReadCharNarrow(TextFileStream* file, char* c)
{
    if (file->m_bWide != 1) {
        return TextFile_ReadChar(file, c);
    }
    wchar_t wc;
    bool read = TextFile_ReadWideChar(file, &wc);
    if (read) {
        wchar_t single = wc;
        String narrow;
        string_setWide(&narrow, &single, 0, single != 0);
        *c = narrow.m_chars[0];
    }
    return read;
}

bool TextFile_ReadChar(TextFileStream* file, char* c)
{
    *c = '\0';
    if (file->m_bWide != 0) {
        return false;
    }
    if (file->GetMode() == FM_Read) {
        if ((DWORD)file->m_unk3C < (DWORD)file->m_text.Length()) {
            *c = file->m_text.m_chars[file->m_unk3C++];
            return true;
        }
        return false;
    }
    if (RemarksReadText(file, c, 1) == 1) {
        return true;
    }
    *c = '\0';
    return false;
}

bool TextFile_ReadWideChar(TextFileStream* file, wchar_t* c)
{
    *c = 0;
    if (file->m_bWide != 1) {
        return false;
    }
    if (file->GetMode() == FM_Read) {
        // Bounded by the 8-bit text's length, which is 0 for a UTF-16 file: in memory this never reads.
        if ((DWORD)file->m_unk3C < (DWORD)file->m_text.Length()) {
            *c = file->m_wideText.m_chars[file->m_unk3C++];
            return true;
        }
        return false;
    }
    if (RemarksReadText(file, c, sizeof(wchar_t)) == sizeof(wchar_t)) {
        return true;
    }
    *c = 0;
    return false;
}

static void RemarksStepBack(TextFileStream* file)
{
    if (file->GetMode() == FM_Read) {
        if (file->m_unk3C != 0) {
            --file->m_unk3C;
        }
    } else {
        file->Seek(-1, FILE_CURRENT);
    }
}

void TextFile_UnreadChar(TextFileStream* file, char c)
{
    if (file->m_bWide == 1) {
        WideString wideChar;
        wstring_setNarrow(&wideChar, &c, 0, c != '\0');
        if (wideChar.m_chars[0] != 0 && file->m_bWide == 1) {
            RemarksStepBack(file);
        }
    } else if (c != '\0' && file->m_bWide == 0) {
        RemarksStepBack(file);
    }
}

// ---- Ini files

enum {
    INI_COMMENT = ';',
    INI_GROUP_OPEN = '[',
    INI_GROUP_CLOSE = ']',
    INI_KEY_SEPARATOR = '=',
};

static IniKey* RemarksNewIniKey()
{
    IniKey* key = static_cast<IniKey*>(operator new(sizeof(IniKey)));
    if (key != NULL) {
        key->name = &g_emptyStr;
        key->value = &g_emptyStr;
    }
    return key;
}

static IniGroup* RemarksNewIniGroup()
{
    IniGroup* group = static_cast<IniGroup*>(operator new(sizeof(IniGroup)));
    if (group != NULL) {
        group->name = &g_emptyStr;
        new (&group->keys) NiTArray<IniKey*>(0, 1);
    }
    return group;
}

static NiTArray<IniGroup*>* RemarksGroups(IniFile* ini)
{
    return reinterpret_cast<NiTArray<IniGroup*>*>(&ini->groups);
}

static NiTArray<IniKey*>* RemarksKeys(IniGroup* group)
{
    return reinterpret_cast<NiTArray<IniKey*>*>(&group->keys);
}

static IniKey* RemarksCurrentKey(IniFile* ini, int index)
{
    return static_cast<IniKey*>(ini->current->keys.array[index]);
}

// Drops the extension after the last '.', a trailing '.' aside.
static void RemarksStripExtension(String* name)
{
    int dot = name->ReverseFind('.');
    if (dot >= 0) {
        String stem = FUN_00476050(name, dot);
        string_setS(name, &stem);
    }
}

static void RemarksTrimTrailing(String* text, char c)
{
    if (text->Length() != 0) {
        char* cut = NULL;
        for (char* p = text->m_chars + text->Length() - 1; p >= text->m_chars && *p == c; --p) {
            cut = p;
        }
        if (cut != NULL) {
            *cut = '\0';
            text->Header()->length = cut - text->m_chars;
        }
    }
}

// A .pse line: every character one up. The test for 0xFF never holds for a char, so 0xFF becomes 0.
static void RemarksEncryptLine(String* line)
{
    for (int i = 0; i < line->Length(); ++i) {
        if (line->m_chars[i] == 0xFF) {
            line->m_chars[i] = 1;
        } else {
            ++line->m_chars[i];
        }
    }
}

static void RemarksWriteIniLine(TextFileStream* file, String* line)
{
    if (file->m_bWide == 1) {
        WideString wideLine;
        if (line->m_chars != NULL && (int)strlen(line->m_chars) >= 0) {
            String copy(line->m_chars, strlen(line->m_chars));
            WideString formatted;
            wstring_format(&formatted, L"%S", copy.m_chars);
            wideLine.Assign(formatted.m_chars, formatted.Length());
        }
        TextFile_WriteWideLine(file, &wideLine.m_chars);
    } else {
        TextFile_WriteNarrowLine(file, &line->m_chars);
    }
}

void IniFile_Destroy(IniFile* ini)
{
    NiTArray<IniGroup*>* groups = RemarksGroups(ini);
    while (groups->GetSize() != 0) {
        IniGroup* group = groups->RemoveEnd();
        if (group != NULL) {
            IniGroup_Destroy(group);
            operator delete(group);
        }
    }
    groups->NiTArray<IniGroup*>::~NiTArray<IniGroup*>();
}

// A .pse file next to the ini replaces it: it is decrypted into a temporary file, which is parsed.
bool IniFile_Load(IniFile* ini, const char* path)
{
    String name;
    bool loaded = false;
    if (AssetExists(path)) {
        string_set(&name, path);
        RemarksStripExtension(&name);
        string_append(&name, ".pse");
        if (AssetExists(name.m_chars)) {
            String line;
            TempFile plain;
            TextFileStream file;
            RemarksInitTextFile(&file);
            if (file.AssetStream::Open(name.m_chars, FM_Read, (eFileFlags)0, 0) == 0) {
                TextFile_DetectEncoding(&file);
                RemarksBeginText(&file);
                while (!RemarksAtEnd(&file)) {
                    TextFile_ReadLineNarrow(&file, &line.m_chars);
                    string_shiftDown(&line);
                    int length = line.Length();
                    RemarksUnlock(&line);
                    plain.FileStream::Write(line.m_chars, length);
                }
                file.Close();
                plain.FileStream::Close();
                loaded = IniFile_Parse(ini, plain.m_path.m_chars);
            }
        } else {
            loaded = IniFile_Parse(ini, path);
        }
    }
    return loaded;
}

bool IniFile_Parse(IniFile* ini, const char* path)
{
    String line;
    TextFileStream file;
    RemarksInitTextFile(&file);
    bool parsed = false;
    ini->current = NULL;
    if (file.AssetStream::Open(path, FM_Read, (eFileFlags)0, 0) == 0) {
        TextFile_DetectEncoding(&file);
        RemarksBeginText(&file);
        while (!RemarksAtEnd(&file)) {
            if (file.m_bWide == 1) {
                WideString wideLine;
                TextFile_ReadLineWide(&file, &wideLine.m_chars);
                if (wideLine.m_chars != NULL && (int)wcslen(wideLine.m_chars) >= 0) {
                    WideString copy(wideLine.m_chars, wcslen(wideLine.m_chars));
                    String narrow;
                    string_format(&narrow, "%S", copy.m_chars);
                    line.Assign(narrow.m_chars, narrow.Length());
                }
            } else {
                TextFile_ReadLine(&file, &line.m_chars);
            }
            string_trimStart(&line);
            string_trimEnd(&line);
            int length = line.Length();
            if (length == 0 || line.m_chars[0] == INI_COMMENT) {
                continue;
            }
            if (line.m_chars[0] == INI_GROUP_OPEN && line.m_chars[length - 1] == INI_GROUP_CLOSE) {
                IniGroup* group = RemarksNewIniGroup();
                string_trimStartChar(&line, INI_GROUP_OPEN);
                RemarksTrimTrailing(&line, INI_GROUP_CLOSE);
                string_setS(RemarksStr(&group->name), &line);
                RemarksGroups(ini)->Add(group);
                ini->current = group;
            } else if (ini->current != NULL && length > 0) {
                int split = line.Find(INI_KEY_SEPARATOR);
                if (split > 0 && split < line.Length() - 1) {
                    IniKey* key = RemarksNewIniKey();
                    String part = FUN_00476050(&line, split);
                    string_setS(RemarksStr(&key->name), &part);
                    string_trimStart(RemarksStr(&key->name));
                    string_trimEnd(RemarksStr(&key->name));
                    part = line.Mid(split + 1, line.Length() - (split + 1));
                    string_setS(RemarksStr(&key->value), &part);
                    string_trimStart(RemarksStr(&key->value));
                    string_trimEnd(RemarksStr(&key->value));
                    key->intValue = atoi(key->value);
                    key->floatValue = (float)atof(key->value);
                    RemarksKeys(ini->current)->Add(key);
                }
            }
        }
        ini->current = NULL;
        file.Close();
        parsed = true;
    }
    return parsed;
}

bool IniFile_SetGroup(IniFile* ini, const char* name)
{
    for (int i = 0; i < ini->groups.count; ++i) {
        IniGroup* group = static_cast<IniGroup*>(ini->groups.array[i]);
        if (_stricmp(group->name, name) == 0) {
            ini->current = static_cast<IniGroup*>(ini->groups.array[i]);
            OutputIniParserRemarksF(RL_Detail, "Group key set to: %s", name);
            return true;
        }
    }
    OutputIniParserRemarksF(RL_Warning, "Group key not found: %s", name);
    ini->current = NULL;
    return false;
}

bool IniFile_AddGroup(IniFile* ini, const char* name)
{
    if (!IniFile_SetGroup(ini, name)) {
        IniGroup* group = RemarksNewIniGroup();
        string_set(RemarksStr(&group->name), name);
        RemarksGroups(ini)->Add(group);
        ini->current = group;
    }
    return true;
}

bool IniFile_GetInt(IniFile* ini, const char* key, int* value)
{
    if (ini->current == NULL) {
        return false;
    }
    for (int i = 0; i < ini->current->keys.count; ++i) {
        if (_stricmp(RemarksCurrentKey(ini, i)->name, key) == 0) {
            int found = RemarksCurrentKey(ini, i)->intValue;
            *value = found;
            OutputIniParserRemarksF(RL_Detail, "Key value found: %s (value = %d)", key, found);
            return true;
        }
    }
    OutputIniParserRemarksF(RL_Warning, "Key value not found: %s", key);
    return false;
}

bool IniFile_GetFloat(IniFile* ini, const char* key, float* value)
{
    if (ini->current == NULL) {
        return false;
    }
    for (int i = 0; i < ini->current->keys.count; ++i) {
        if (_stricmp(RemarksCurrentKey(ini, i)->name, key) == 0) {
            float found = RemarksCurrentKey(ini, i)->floatValue;
            *value = found;
            OutputIniParserRemarksF(RL_Detail, "Key value found: %s (value = %f)", key, (double)found);
            return true;
        }
    }
    OutputIniParserRemarksF(RL_Warning, "Key value not found: %s", key);
    return false;
}

bool IniFile_GetText(IniFile* ini, const char* key, char* buffer)
{
    if (ini->current == NULL) {
        return false;
    }
    for (int i = 0; i < ini->current->keys.count; ++i) {
        if (_stricmp(RemarksCurrentKey(ini, i)->name, key) == 0) {
            strcpy(buffer, RemarksCurrentKey(ini, i)->value);
            OutputIniParserRemarksF(RL_Detail, "Key value found: %s (value = %s)", key, buffer);
            return true;
        }
    }
    OutputIniParserRemarksF(RL_Warning, "Key value not found: %s", key);
    return false;
}

bool IniFile_GetString(IniFile* ini, const char* key, char** value)
{
    if (ini->current == NULL) {
        return false;
    }
    for (int i = 0; i < ini->current->keys.count; ++i) {
        if (_stricmp(RemarksCurrentKey(ini, i)->name, key) == 0) {
            const String* found = RemarksStr(&RemarksCurrentKey(ini, i)->value);
            RemarksStr(value)->Assign(found->m_chars, found->Length());
            OutputIniParserRemarksF(RL_Detail, "Key value found: %s (value = %s)", key, *value);
            return true;
        }
    }
    OutputIniParserRemarksF(RL_Warning, "Key value not found: %s", key);
    return false;
}

bool IniFile_SetInt(IniFile* ini, const char* key, const int* value)
{
    if (ini->current == NULL) {
        return false;
    }
    for (int i = 0; i < ini->current->keys.count; ++i) {
        if (_stricmp(RemarksCurrentKey(ini, i)->name, key) == 0) {
            RemarksCurrentKey(ini, i)->intValue = *value;
            RemarksCurrentKey(ini, i)->floatValue = (float)*value;
            string_format(RemarksStr(&RemarksCurrentKey(ini, i)->value), "%d", *value);
            return true;
        }
    }
    return false;
}

bool IniFile_SetFloat(IniFile* ini, const char* key, const float* value)
{
    if (ini->current == NULL) {
        return false;
    }
    for (int i = 0; i < ini->current->keys.count; ++i) {
        if (_stricmp(RemarksCurrentKey(ini, i)->name, key) == 0) {
            RemarksCurrentKey(ini, i)->intValue = (int)*value;
            RemarksCurrentKey(ini, i)->floatValue = *value;
            string_format(RemarksStr(&RemarksCurrentKey(ini, i)->value), "%f", (double)*value);
            return true;
        }
    }
    return false;
}

bool IniFile_SetString(IniFile* ini, const char* key, const char* value)
{
    if (ini->current == NULL) {
        return false;
    }
    for (int i = 0; i < ini->current->keys.count; ++i) {
        if (_stricmp(RemarksCurrentKey(ini, i)->name, key) == 0) {
            string_set(RemarksStr(&RemarksCurrentKey(ini, i)->value), value);
            RemarksCurrentKey(ini, i)->intValue = atoi(RemarksCurrentKey(ini, i)->value);
            RemarksCurrentKey(ini, i)->floatValue = (float)atof(RemarksCurrentKey(ini, i)->value);
            return true;
        }
    }
    return false;
}

bool IniFile_PutInt(IniFile* ini, const char* key, const int* value)
{
    if (ini->current == NULL) {
        return false;
    }
    if (!IniFile_SetInt(ini, key, value)) {
        IniKey* added = RemarksNewIniKey();
        string_set(RemarksStr(&added->name), key);
        string_format(RemarksStr(&added->value), "%d", *value);
        added->intValue = *value;
        added->floatValue = (float)*value;
        RemarksKeys(ini->current)->Add(added);
    }
    return true;
}

bool IniFile_PutFloat(IniFile* ini, const char* key, const float* value)
{
    if (ini->current == NULL) {
        return false;
    }
    if (!IniFile_SetFloat(ini, key, value)) {
        IniKey* added = RemarksNewIniKey();
        string_set(RemarksStr(&added->name), key);
        string_format(RemarksStr(&added->value), "%f", (double)*value);
        added->intValue = (int)*value;
        added->floatValue = *value;
        RemarksKeys(ini->current)->Add(added);
    }
    return true;
}

bool IniFile_PutString(IniFile* ini, const char* key, const char* value)
{
    if (ini->current == NULL) {
        return false;
    }
    if (!IniFile_SetString(ini, key, value)) {
        IniKey* added = RemarksNewIniKey();
        string_set(RemarksStr(&added->name), key);
        string_set(RemarksStr(&added->value), value);
        added->intValue = atoi(added->value);
        added->floatValue = (float)atof(added->value);
        RemarksKeys(ini->current)->Add(added);
    }
    return true;
}

bool IniFile_Save(IniFile* ini, const char* path, bool encrypt)
{
    String name;
    String line;
    TextFileStream file;
    RemarksInitTextFile(&file);
    bool saved = false;
    if (path != NULL) {
        string_set(&name, path);
        if (encrypt) {
            RemarksStripExtension(&name);
            string_append(&name, ".pse");
        }
        if (file.AssetStream::Open(name.m_chars, FM_Write, (eFileFlags)0, 0) == 0) {
            file.m_bWide = 0;
            RemarksBeginText(&file);
            for (int g = 0; g < ini->groups.count; ++g) {
                IniGroup* group = static_cast<IniGroup*>(ini->groups.array[g]);
                string_format(&line, "[%s]", group->name);
                if (encrypt) {
                    string_shiftUp(&line);
                }
                TextFile_WriteLine(&file, &line.m_chars);
                for (int k = 0; k < group->keys.count; ++k) {
                    IniKey* key = static_cast<IniKey*>(group->keys.array[k]);
                    string_format(&line, "%s = %s", key->name, key->value);
                    if (encrypt) {
                        RemarksEncryptLine(&line);
                    }
                    RemarksWriteIniLine(&file, &line);
                }
                if (line.m_chars != aEmpty2 && line.Length() != 0) {
                    line.m_chars[0] = '\0';
                    line.Header()->length = 0;
                }
                if (encrypt) {
                    RemarksEncryptLine(&line);
                }
                RemarksWriteIniLine(&file, &line);
            }
            file.m_text.Free();
            file.m_wideText.Free();
            file.AssetStream::Close();
            saved = true;
        }
    }
    return saved;
}

void IniGroup_Destroy(IniGroup* group)
{
    NiTArray<IniKey*>* keys = RemarksKeys(group);
    while (keys->GetSize() != 0) {
        IniKey* key = keys->RemoveEnd();
        if (key != NULL) {
            RemarksStr(&key->value)->Free();
            RemarksStr(&key->name)->Free();
            operator delete(key);
        }
    }
    keys->NiTArray<IniKey*>::~NiTArray<IniKey*>();
    RemarksStr(&group->name)->Free();
}

// ---- Temporary files

TempFile::~TempFile()
{
    Close();
    DeleteFileA(m_path.m_chars);
    --g_tempFileCount;
}

TempFile::TempFile()
{
    GetTempFileNameA(".", "fxs", 0, m_path.GetBuffer(MAX_PATH));
    m_path.ReleaseBuffer();
    Open(m_path.m_chars, FM_Write, (eFileFlags)0, FILE_STREAM_BUFFER_SIZE);
    ++g_tempFileCount;
}