#include "core/IniFile.h"

#include <new>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "core/AssetIndex.h"
#include "core/Remarks.h"
#include "core/String.h"
#include "core/TextFile.h"
#include "game/GameGlobals.h"

// ---- Ini files

enum {
    INI_COMMENT = ';',
    INI_GROUP_OPEN = '[',
    INI_GROUP_CLOSE = ']',
    INI_KEY_SEPARATOR = '=',
};

static IniKey* CurrentIniKey(IniFile* ini, int index)
{
    return ini->current->keys.GetAt(index);
}

// Drops the extension after the last '.', a trailing '.' aside.
static void StripIniExtension(String* name)
{
    int dot = name->ReverseFind('.');
    if (dot >= 0) {
        String stem = name->Left(dot);
        *name = stem;
    }
}

static void WriteIniLine(TextFileStream* file, String* line)
{
    if (file->m_bWide == 1) {
        WideString wideLine;
        if (line->m_chars != NULL && (int)strlen(line->m_chars) >= 0) {
            String copy(line->m_chars, strlen(line->m_chars));
            WideString formatted;
            wstring_format(&formatted, L"%S", copy.m_chars);
            wideLine.Assign(formatted.m_chars, formatted.Length());
        }
        TextFile_WriteWideLine(file, &wideLine);
    } else {
        TextFile_WriteNarrowLine(file, line);
    }
}

IniFile::~IniFile()
{
    while (groups.GetSize() != 0) {
        IniGroup* group = groups.RemoveEnd();
        if (group != NULL) {
            delete group;
        }
    }
}

// A .pse file next to the ini replaces it: it is decrypted into a temporary file, which is parsed.
bool IniFile_Load(IniFile* ini, const char* path)
{
    String name;
    bool loaded = false;
    if (AssetExists(path)) {
        name = path;
        StripIniExtension(&name);
        name += ".pse";
        if (AssetExists(name.m_chars)) {
            String line;
            TempFile plain;
            TextFileStream file;
            if (file.OpenText(name.m_chars, FM_Read, (eFileFlags)0, 0) == 0) {
                while (!file.AtEnd()) {
                    TextFile_ReadLineNarrow(&file, &line);
                    string_shiftDown(&line);
                    int length = line.Length();
                    line.Unlock();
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
    bool parsed = false;
    ini->current = NULL;
    if (file.OpenText(path, FM_Read, (eFileFlags)0, 0) == 0) {
        while (!file.AtEnd()) {
            if (file.m_bWide == 1) {
                WideString wideLine;
                TextFile_ReadLineWide(&file, &wideLine);
                if (wideLine.m_chars != NULL && (int)wcslen(wideLine.m_chars) >= 0) {
                    WideString copy(wideLine.m_chars, wcslen(wideLine.m_chars));
                    String narrow;
                    string_format(&narrow, "%S", copy.m_chars);
                    line.Assign(narrow.m_chars, narrow.Length());
                }
            } else {
                TextFile_ReadLine(&file, &line);
            }
            string_trimStart(&line);
            string_trimEnd(&line);
            int length = line.Length();
            if (length == 0 || line.m_chars[0] == INI_COMMENT) {
                continue;
            }
            if (line.m_chars[0] == INI_GROUP_OPEN && line.m_chars[length - 1] == INI_GROUP_CLOSE) {
                IniGroup* group = new IniGroup;
                string_trimStartChar(&line, INI_GROUP_OPEN);
                string_trimEndChar(&line, INI_GROUP_CLOSE);
                group->name = line;
                ini->groups.Add(group);
                ini->current = group;
            } else if (ini->current != NULL && length > 0) {
                int split = line.Find(INI_KEY_SEPARATOR);
                if (split > 0 && split < line.Length() - 1) {
                    IniKey* key = new IniKey;
                    String part = line.Left(split);
                    key->name = part;
                    string_trimStart(&key->name);
                    string_trimEnd(&key->name);
                    part = line.Mid(split + 1, line.Length() - (split + 1));
                    key->value = part;
                    string_trimStart(&key->value);
                    string_trimEnd(&key->value);
                    key->intValue = atoi(key->value.m_chars);
                    key->floatValue = (float)atof(key->value.m_chars);
                    ini->current->keys.Add(key);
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
    for (unsigned int i = 0; i < ini->groups.GetSize(); ++i) {
        IniGroup* group = ini->groups.GetAt(i);
        if (_stricmp(group->name.m_chars, name) == 0) {
            ini->current = ini->groups.GetAt(i);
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
        IniGroup* group = new IniGroup;
        group->name = name;
        ini->groups.Add(group);
        ini->current = group;
    }
    return true;
}

bool IniFile_GetInt(IniFile* ini, const char* key, int* value)
{
    if (ini->current == NULL) {
        return false;
    }
    for (unsigned int i = 0; i < ini->current->keys.GetSize(); ++i) {
        if (_stricmp(CurrentIniKey(ini, i)->name.m_chars, key) == 0) {
            int found = CurrentIniKey(ini, i)->intValue;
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
    for (unsigned int i = 0; i < ini->current->keys.GetSize(); ++i) {
        if (_stricmp(CurrentIniKey(ini, i)->name.m_chars, key) == 0) {
            float found = CurrentIniKey(ini, i)->floatValue;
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
    for (unsigned int i = 0; i < ini->current->keys.GetSize(); ++i) {
        if (_stricmp(CurrentIniKey(ini, i)->name.m_chars, key) == 0) {
            strcpy(buffer, CurrentIniKey(ini, i)->value.m_chars);
            OutputIniParserRemarksF(RL_Detail, "Key value found: %s (value = %s)", key, buffer);
            return true;
        }
    }
    OutputIniParserRemarksF(RL_Warning, "Key value not found: %s", key);
    return false;
}

bool IniFile_GetString(IniFile* ini, const char* key, String* value)
{
    if (ini->current == NULL) {
        return false;
    }
    for (unsigned int i = 0; i < ini->current->keys.GetSize(); ++i) {
        if (_stricmp(CurrentIniKey(ini, i)->name.m_chars, key) == 0) {
            const String* found = &CurrentIniKey(ini, i)->value;
            value->Assign(found->m_chars, found->Length());
            OutputIniParserRemarksF(RL_Detail, "Key value found: %s (value = %s)", key, value->m_chars);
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
    for (unsigned int i = 0; i < ini->current->keys.GetSize(); ++i) {
        if (_stricmp(CurrentIniKey(ini, i)->name.m_chars, key) == 0) {
            CurrentIniKey(ini, i)->intValue = *value;
            CurrentIniKey(ini, i)->floatValue = (float)*value;
            string_format(&CurrentIniKey(ini, i)->value, "%d", *value);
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
    for (unsigned int i = 0; i < ini->current->keys.GetSize(); ++i) {
        if (_stricmp(CurrentIniKey(ini, i)->name.m_chars, key) == 0) {
            CurrentIniKey(ini, i)->intValue = (int)*value;
            CurrentIniKey(ini, i)->floatValue = *value;
            string_format(&CurrentIniKey(ini, i)->value, "%f", (double)*value);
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
    for (unsigned int i = 0; i < ini->current->keys.GetSize(); ++i) {
        if (_stricmp(CurrentIniKey(ini, i)->name.m_chars, key) == 0) {
            CurrentIniKey(ini, i)->value = value;
            CurrentIniKey(ini, i)->intValue = atoi(CurrentIniKey(ini, i)->value.m_chars);
            CurrentIniKey(ini, i)->floatValue = (float)atof(CurrentIniKey(ini, i)->value.m_chars);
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
        IniKey* added = new IniKey;
        added->name = key;
        string_format(&added->value, "%d", *value);
        added->intValue = *value;
        added->floatValue = (float)*value;
        ini->current->keys.Add(added);
    }
    return true;
}

bool IniFile_PutFloat(IniFile* ini, const char* key, const float* value)
{
    if (ini->current == NULL) {
        return false;
    }
    if (!IniFile_SetFloat(ini, key, value)) {
        IniKey* added = new IniKey;
        added->name = key;
        string_format(&added->value, "%f", (double)*value);
        added->intValue = (int)*value;
        added->floatValue = *value;
        ini->current->keys.Add(added);
    }
    return true;
}

bool IniFile_PutString(IniFile* ini, const char* key, const char* value)
{
    if (ini->current == NULL) {
        return false;
    }
    if (!IniFile_SetString(ini, key, value)) {
        IniKey* added = new IniKey;
        added->name = key;
        added->value = value;
        added->intValue = atoi(added->value.m_chars);
        added->floatValue = (float)atof(added->value.m_chars);
        ini->current->keys.Add(added);
    }
    return true;
}

bool IniFile_Save(IniFile* ini, const char* path, bool encrypt)
{
    String name;
    String line;
    TextFileStream file;
    bool saved = false;
    if (path != NULL) {
        name = path;
        if (encrypt) {
            StripIniExtension(&name);
            name += ".pse";
        }
        if (file.AssetStream::Open(name.m_chars, FM_Write, (eFileFlags)0, 0) == 0) {
            file.m_bWide = 0;
            if (file.m_entry != NULL) {
                file.m_textStart = file.m_entry->position;
            } else {
                file.m_textStart = file.FileStream::Seek(0, FILE_CURRENT);
            }
            for (unsigned int g = 0; g < ini->groups.GetSize(); ++g) {
                IniGroup* group = ini->groups.GetAt(g);
                string_format(&line, "[%s]", group->name.m_chars);
                if (encrypt) {
                    string_shiftUp(&line);
                }
                TextFile_WriteLine(&file, &line);
                for (unsigned int k = 0; k < group->keys.GetSize(); ++k) {
                    IniKey* key = group->keys.GetAt(k);
                    string_format(&line, "%s = %s", key->name.m_chars, key->value.m_chars);
                    if (encrypt) {
                        string_shiftUp(&line);
                    }
                    WriteIniLine(&file, &line);
                }
                if (line.m_chars != aEmpty2 && line.Length() != 0) {
                    line.m_chars[0] = '\0';
                    line.Header()->length = 0;
                }
                if (encrypt) {
                    string_shiftUp(&line);
                }
                WriteIniLine(&file, &line);
            }
            file.m_text.Free();
            file.m_wideText.Free();
            file.AssetStream::Close();
            saved = true;
        }
    }
    return saved;
}

IniGroup::~IniGroup()
{
    while (keys.GetSize() != 0) {
        IniKey* key = keys.RemoveEnd();
        if (key != NULL) {
            delete key;
        }
    }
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
