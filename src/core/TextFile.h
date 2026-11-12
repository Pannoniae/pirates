#ifndef CORE_TEXTFILE_H
#define CORE_TEXTFILE_H

#include <NiTArray.h>

#include "core/AssetIndex.h"
#include "core/String.h"
#include "game/GameTypes.h"

// An asset stream that holds a whole text file in memory, as narrow or as wide characters: 8-bit or UTF-16 text,
// from disk or from a pack. In memory (read mode) positions and lengths are in characters of the text held.
class TextFileStream : public AssetStream {
public:
    TextFileStream() : m_bWide(0), m_readPos(0), m_textStart(0) {}
    virtual ~TextFileStream();

    virtual int Close();
    virtual DWORD GetLength();
    virtual DWORD Seek(LONG distance, DWORD method);
    virtual DWORD Read(void* dest, DWORD count);
    virtual DWORD Write(const void* data, DWORD count);

    // Opens the file, reads its byte-order mark, and in read mode reads the whole text.
    int OpenText(const char* path, eFileMode mode, eFileFlags flags, int bufferSize);
    bool AtEnd() {
        return Seek(0, FILE_CURRENT) >= GetLength();
    }

    int m_bWide;
    String m_text;
    WideString m_wideText;
    int m_readPos;    // in memory: the next character to read
    int m_textStart;  // the first byte after the byte-order mark
};

void TextFile_DetectEncoding(TextFileStream* file);
void TextFile_LoadText(TextFileStream* file);
int TextFile_ReadLineNarrow(TextFileStream* file, String* line);
int TextFile_ReadLine(TextFileStream* file, String* line);
int TextFile_ReadLineWide(TextFileStream* file, WideString* line);
int TextFile_WriteLine(TextFileStream* file, String* line);
int TextFile_WriteNarrowLine(TextFileStream* file, String* line);
int TextFile_WriteWideLine(TextFileStream* file, WideString* line);
bool TextFile_ReadCharNarrow(TextFileStream* file, char* c);
bool TextFile_ReadChar(TextFileStream* file, char* c);
bool TextFile_ReadWideChar(TextFileStream* file, wchar_t* c);
void TextFile_UnreadChar(TextFileStream* file, char c);

__forceinline int TextFileStream::OpenText(const char* path, eFileMode mode, eFileFlags flags, int bufferSize) {
    int result = AssetStream::Open(path, mode, flags, bufferSize);
    if (result == FR_Ok) {
        TextFile_DetectEncoding(this);
        if (m_entry != NULL) {
            m_textStart = m_entry->position;
        } else {
            m_textStart = FileStream::Seek(0, FILE_CURRENT);
        }
        if (GetMode() == FM_Read) {
            TextFile_LoadText(this);
        }
    }
    return result;
}

// Reads the rest of a text file into lines, one String per line; returns the length of the longest line.
unsigned int ReadTextLines(NiTArray<String>* lines, TextFileStream* file, bool unescape);

#endif
