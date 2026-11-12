#include "core/TextFile.h"

#include <string.h>
#include <wchar.h>

#include "core/AssetIndex.h"
#include "core/String.h"

// Reads the rest of a text file into lines, one String per line; returns the length of the longest line.
unsigned int ReadTextLines(NiTArray<String>* lines, TextFileStream* file, bool unescape) {
    String line;
    unsigned int longest = 0;
    lines->RemoveAll();
    if (file->IsOpen()) {
        while (file->Seek(0, FILE_CURRENT) < file->GetLength()) {
            if (file->m_bWide == 1) {
                WideString wideLine;
                TextFile_ReadLineWide(file, &wideLine);
                string_assignWide(&line, wideLine.m_chars);
            } else {
                TextFile_ReadLine(file, &line);
            }
            if (unescape) {
                string_unescape(&line);
            }
            if ((unsigned int)line.Length() > longest) {
                longest = line.Length();
            }
            lines->Add(line);
        }
    }
    return longest;
}

// ---- Text files

TextFileStream::~TextFileStream()
{
}

int TextFileStream::Close()
{
    m_text.Free();
    m_wideText.Free();
    return AssetStream::Close();
}

// In characters: of the text held when reading, of what has been written otherwise.
DWORD TextFileStream::GetLength()
{
    if (GetMode() == FM_Read) {
        if (m_bWide == 0) {
            return m_text.Length();
        }
        return m_wideText.Length();
    }
    DWORD end = m_entry != NULL ? m_entry->size : FileStream::GetLength();
    return (end - m_textStart) / ((m_bWide != 0) + 1);
}

// Positions the stream over the raw bytes; a pack entry's position is clamped to it.
static void SeekRawText(TextFileStream* file, int offset)
{
    AssetEntry* entry = file->m_entry;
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

static DWORD ReadRawText(TextFileStream* file, void* dest, DWORD count)
{
    AssetEntry* entry = file->m_entry;
    if (entry != NULL) {
        return file->m_archive->ReadEntry(count, entry, dest);
    }
    return file->FileStream::Read(dest, count);
}

void TextFile_DetectEncoding(TextFileStream* file)
{
    unsigned char bom[4] = { 0xCC, 0xCC, 0xCC, 0xCC };
    ReadRawText(file, bom, sizeof(bom));
    if (bom[0] == 0xEF) {
        if (bom[1] == 0xBB && bom[2] == 0xBF) {
#ifdef PIRATES_BUGFIX
            // A UTF-8 mark: the text is 8-bit, not UTF-16.
            file->m_bWide = 0;
#else
            file->m_bWide = 1;
#endif
            SeekRawText(file, 3);
            return;
        }
    } else if ((bom[0] == 0xFF && bom[1] == 0xFE) || (bom[0] == 0xFE && bom[1] == 0xFF)) {
        file->m_bWide = 1;
        SeekRawText(file, 2);
        return;
    } else if (bom[0] == 0x00 && bom[1] == 0x00 && bom[2] == 0xFE && bom[3] == 0xFF) {
        file->m_bWide = 1;
        file->AssetStream::Seek(4, FILE_BEGIN);
        return;
    }
    file->m_bWide = 0;
    SeekRawText(file, 0);
}

void TextFile_LoadText(TextFileStream* file)
{
    if (file->AssetStream::GetLength() == 0) {
        file->m_readPos = 0;
        return;
    }
    DWORD byteCount = file->AssetStream::GetLength() - file->m_textStart;
    SeekRawText(file, file->m_textStart);
    if (file->m_bWide == 0) {
        ReadRawText(file, file->m_text.GetBuffer(byteCount), byteCount);
        file->m_text.ReleaseBuffer(byteCount);
    } else {
        int count = byteCount >> 1;
        ReadRawText(file, file->m_wideText.GetBuffer(count), byteCount);
        file->m_wideText.ReleaseBuffer(count);
    }
    file->m_readPos = 0;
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
        if (m_entry != NULL) {
            position = m_entry->Seek(distance, method);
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
        return m_readPos;
    }
    DWORD length = m_bWide == 0 ? m_text.Length() : m_wideText.Length();
    switch (method) {
    case FILE_BEGIN:
        if (distance <= 0) {
            m_readPos = 0;
        } else if ((DWORD)distance > length) {
            m_readPos = length;
        } else {
            m_readPos = distance;
        }
        break;
    case FILE_CURRENT:
        if (distance > 0) {
            distance += m_readPos;
            if ((DWORD)distance > length) {
                m_readPos = length;
            } else {
                m_readPos = distance;
            }
        } else if ((DWORD)-distance > (DWORD)m_readPos) {
            m_readPos = 0;
        } else {
            m_readPos += distance;
        }
        break;
    case FILE_END:
        if (distance >= 0) {
            m_readPos = length;
        } else if ((DWORD)-distance > length) {
            m_readPos = 0;
        } else {
            m_readPos = length + distance;
        }
        break;
    }
    return m_readPos;
}

int TextFile_ReadLineNarrow(TextFileStream* file, String* line)
{
    if (file->m_bWide != 1) {
        return TextFile_ReadLine(file, line);
    }
    WideString wideLine;
    int result = TextFile_ReadLineWide(file, &wideLine);
    string_setWide(line, wideLine.m_chars, 0, wideLine.m_chars != NULL ? wcslen(wideLine.m_chars) : 0);
    return result;
}

int TextFile_ReadLine(TextFileStream* file, String* line)
{
    if (file->m_bWide != 0) {
        return 0;
    }
    String* text = line;
    if (file->GetMode() == FM_Read) {
        int end = file->m_text.Find('\n', file->m_readPos);
        if (end == -1) {
            end = file->m_text.Length();
        }
        String part = file->m_text.Mid(file->m_readPos, end - file->m_readPos);
        *text = part;
        file->m_readPos = end + 1;
        if ((DWORD)file->m_readPos > file->GetLength()) {
            file->m_readPos = file->GetLength();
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
                text->AppendChar(c);
            }
        } while (c != '\n' && !failed);
    }
    string_trimStartSet(text, "\r\n");
    string_trimEndSet(text, "\r\n");
    return text->Length();
}

int TextFile_ReadLineWide(TextFileStream* file, WideString* line)
{
    if (file->m_bWide != 1) {
        return 0;
    }
    WideString* text = line;
    if (file->GetMode() == FM_Read) {
        int end;
        const wchar_t* newline;
        if (file->m_readPos >= file->m_wideText.Length() || file->m_readPos < 0
            || (newline = wcschr(file->m_wideText.m_chars + file->m_readPos, L'\n')) == NULL
            || (end = newline - file->m_wideText.m_chars) == -1) {
            end = file->m_wideText.Length();
        }
        *text = file->m_wideText.Mid(file->m_readPos, end - file->m_readPos);
        file->m_readPos = end + 1;
        if ((DWORD)file->m_readPos > file->GetLength()) {
            file->m_readPos = file->GetLength();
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
            DWORD available = m_text.Length() - m_readPos;
            if (count > available) {
                count = available;
            }
            if (count != 0) {
                memcpy(dest, m_text.m_chars + m_readPos, count);
            }
        } else {
            DWORD available = m_wideText.Length() - m_readPos;
            if (count > available) {
                count = available;
            }
            if (count != 0) {
                memcpy(dest, m_wideText.m_chars + m_readPos, count * sizeof(wchar_t));
            }
        }
        m_readPos += count;
        return count;
    }
    DWORD bytesRead = ReadRawText(this, dest, count * ((m_bWide != 0) + 1));
    return bytesRead / ((m_bWide != 0) + 1);
}

int TextFile_WriteLine(TextFileStream* file, String* line)
{
    if (file->m_bWide != 1) {
        return TextFile_WriteNarrowLine(file, line);
    }
    WideString wideLine;
    wstring_setNarrow(&wideLine, line->m_chars, 0, line->m_chars != NULL ? strlen(line->m_chars) : 0);
    return TextFile_WriteWideLine(file, &wideLine);
}

int TextFile_WriteNarrowLine(TextFileStream* file, String* line)
{
    if (file->m_bWide != 0) {
        return 0;
    }
    String* text = line;
    int length = text->Length();
    text->Unlock();
    int written = file->Write(text->m_chars, length);
    file->Write("\r\n", 2);
    return written;
}

int TextFile_WriteWideLine(TextFileStream* file, WideString* line)
{
    if (file->m_bWide != 1) {
        return 0;
    }
    WideString* text = line;
    int length = text->Length();
    text->Unlock();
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
        if ((DWORD)file->m_readPos < (DWORD)file->m_text.Length()) {
            *c = file->m_text.m_chars[file->m_readPos++];
            return true;
        }
        return false;
    }
    if (ReadRawText(file, c, 1) == 1) {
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
        if ((DWORD)file->m_readPos < (DWORD)file->m_text.Length()) {
            *c = file->m_wideText.m_chars[file->m_readPos++];
            return true;
        }
        return false;
    }
    if (ReadRawText(file, c, sizeof(wchar_t)) == sizeof(wchar_t)) {
        return true;
    }
    *c = 0;
    return false;
}

static void StepBackText(TextFileStream* file)
{
    if (file->GetMode() == FM_Read) {
        if (file->m_readPos != 0) {
            --file->m_readPos;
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
            StepBackText(file);
        }
    } else if (c != '\0' && file->m_bWide == 0) {
        StepBackText(file);
    }
}
