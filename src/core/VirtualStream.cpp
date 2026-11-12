// CopyFileExA and its progress codes need NT 4 or later.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0400
#endif

#include "core/VirtualStream.h"

#include <new>
#include <string.h>

#include "core/FileStream.h"
#include "core/String.h"
#include "game/GameGlobals.h"

// The last count characters.
static String s_vsRight(const String& s, int count)
{
    int length = s.Length();
    int start = length - count;
    if (start < 0) {
        start = 0;
    }
    if (start + count > length) {
        count = length - start;
    }
    if (start > length) {
        count = 0;
    }
    if (start == 0 && count == length) {
        return s;
    }
    String right;
    right.AssignSub(s.m_chars, start, count);
    return right;
}

AccessibilityKeys::AccessibilityKeys()
{
    memset(&mouseKeys, 0, sizeof(mouseKeys));
    mouseKeys.cbSize = sizeof(mouseKeys);
    if (SystemParametersInfoA(SPI_GETMOUSEKEYS, sizeof(mouseKeys), &mouseKeys, 0)) {
        MOUSEKEYS off;
        memset(&off, 0, sizeof(off));
        off.cbSize = sizeof(off);
        SystemParametersInfoA(SPI_SETMOUSEKEYS, sizeof(off), &off, SPIF_SENDCHANGE);
    }
    memset(&stickyKeys, 0, sizeof(stickyKeys));
    stickyKeys.cbSize = sizeof(stickyKeys);
    if (SystemParametersInfoA(SPI_GETSTICKYKEYS, sizeof(stickyKeys), &stickyKeys, 0)) {
        STICKYKEYS off;
        off.dwFlags = 0;
        off.cbSize = sizeof(off);
        SystemParametersInfoA(SPI_SETSTICKYKEYS, sizeof(off), &off, SPIF_SENDCHANGE);
    }
}

// Where a seek may land: from m_position on, and when reading not past the last byte.
DWORD BufferedStream::ClampPosition(LONG distance, DWORD method, DWORD position)
{
    DWORD first = m_position;
    bool reading = m_stream->GetMode() == FM_Read;
    DWORD last = m_length + first - 1;
    if (distance == 0 && method == FILE_CURRENT) {
        return position;
    }
    switch (method) {
    case FILE_BEGIN:
        if (distance <= 0) {
            return first;
        }
        if (reading && (DWORD)distance > last) {
            return last;
        }
        return distance;
    case FILE_CURRENT:
        if (distance > 0) {
            if (reading && distance + position > last) {
                return last;
            }
        } else if ((DWORD)-distance > position) {
            return first;
        }
        return distance + position;
    case FILE_END:
        if (distance >= 0) {
            return last;
        }
        if (reading && (DWORD)-distance > last) {
            return first;
        }
        return last + distance;
    }
    return position;
}

void* BufferedStream::AllocateBuffer()
{
    if (m_buffer != NULL) {
        delete[] m_buffer;
        m_buffer = NULL;
    }
    if (m_bufferSize != 0) {
        m_buffer = new unsigned char[m_bufferSize];
    }
    return m_buffer;
}

void BufferedStream::FlushBuffer()
{
    eFileMode mode = m_stream->GetMode();
    if (mode == FM_ReadWrite) {
        return;
    }
    if (mode == FM_Read) {
        m_filled = 0;
        m_index = 0;
        return;
    }
    DWORD count = m_index;
    if (count > 0) {
        WriteFile(m_stream->GetHandle(), m_buffer, count, &count, NULL);
    }
    m_index = 0;
}

DWORD BufferedStream::Read(void* dest, DWORD count)
{
    DWORD done = 0;
    if (count > 0) {
        DWORD available = m_filled < m_index ? 0 : m_filled - m_index;
        if (count > available) {
            if (available > 0) {
                memcpy(dest, m_buffer + m_index, available);
                dest = (unsigned char*)dest + available;
                done = available;
                count -= available;
                FlushBuffer();
            }
            if (m_index != 0 && m_filled >= m_index) {
                FlushBuffer();
            }
            if (count == 0) {
                return done;
            }
            if (m_filled == 0) {
                if (count > (DWORD)m_bufferSize) {
                    DWORD direct = m_stream->ReadUnbuffered(dest, count);
                    dest = (unsigned char*)dest + direct;
                    done += direct;
                    count -= direct;
                }
                if (count == 0) {
                    return done;
                }
                m_filled = m_stream->ReadUnbuffered(m_buffer, m_bufferSize);
                if (m_filled < count) {
                    count = m_filled;
                }
            }
        }
        if (count != 0) {
            memcpy(dest, m_buffer + m_index, count);
            m_index += count;
        }
    }
    return done + count;
}

DWORD BufferedStream::Write(const void* data, DWORD count)
{
    DWORD done = 0;
    if (count > 0) {
        DWORD room = m_bufferSize - m_index;
        if (count > room) {
            if (room > 0) {
                memcpy(m_buffer + m_index, data, room);
                data = (const unsigned char*)data + room;
                count -= room;
                done = room;
                m_index = m_bufferSize;
            }
            FlushBuffer();
            if (count >= (DWORD)m_bufferSize) {
                BOOL written = WriteFile(m_stream->GetHandle(), data, count, &count, NULL);
                return (written ? count : 0) + done;
            }
        }
        memcpy(m_buffer + m_index, data, count);
        m_index += count;
    }
    return done + count;
}

DWORD BufferedStream::Seek(LONG distance, DWORD method)
{
    FileStream* stream = m_stream;
    DWORD filePosition = SetFilePointer(stream->GetHandle(), 0, NULL, FILE_CURRENT);
    if (filePosition == INVALID_SET_FILE_POINTER) {
        filePosition = stream->GetLength();
    }
    DWORD position = filePosition - m_filled + m_index;
    DWORD target = ClampPosition(distance, method, position);
    if (target != position) {
        int inBuffer = m_filled - filePosition + target;
        if (inBuffer >= 0 && (DWORD)inBuffer < m_filled) {
            m_index = inBuffer;
            return target;
        }
        FlushBuffer();
        stream = m_stream;
        if (SetFilePointer(stream->GetHandle(), target, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER) {
            stream->GetLength();
        }
    }
    return target;
}


// Opens the named mutex; false if another instance already holds it, in which case that instance's window is
// brought to the front.
bool CheckSingleInstance(const char* mutexName, const char* windowClass, const char* windowName, HANDLE* mutex)
{
    if (mutexName != NULL && *mutexName != '\0') {
        *mutex = CreateMutexA(NULL, FALSE, mutexName);
        if (*mutex != NULL) {
            if (GetLastError() != ERROR_ALREADY_EXISTS) {
                return true;
            }
            if (windowClass != NULL && *windowClass != '\0' && windowName != NULL && *windowName != '\0') {
                HWND window = FindWindowA(windowClass, windowName);
                if (window != NULL) {
                    if (IsIconic(window)) {
                        ShowWindow(window, SW_RESTORE);
                    }
                    SetForegroundWindow(window);
                }
            }
        }
    }
    return false;
}

void GetModuleVersion(HMODULE module, FileVersion* version)
{
    char path[MAX_PATH];
    if (module != NULL && GetModuleFileNameA(module, path, MAX_PATH) != 0) {
        GetFileVersion(path, version);
    }
}

void GetFileVersion(const char* path, FileVersion* version)
{
    if (path == NULL) {
        return;
    }
    String file;
    file = path;
    if (_stricmp(s_vsRight(file, 4).m_chars, ".exe") != 0) {
        file += ".exe";
    }
    DWORD handle;
    DWORD size = GetFileVersionInfoSizeA(file.m_chars, &handle);
    if (size == 0) {
        return;
    }
    unsigned char* data = new unsigned char[size];
    if (data == NULL) {
        return;
    }
    UINT valueLength;
    VS_FIXEDFILEINFO* fixed;
    if (GetFileVersionInfoA(file.m_chars, handle, size, data)
        && VerQueryValueA(data, "\\", (void**)&fixed, &valueLength)) {
        version->major = HIWORD(fixed->dwFileVersionMS);
        version->minor = LOWORD(fixed->dwFileVersionMS);
        version->build = HIWORD(fixed->dwFileVersionLS);
        version->revision = LOWORD(fixed->dwFileVersionLS);
        string_format(&version->text, "%d.%d.%d.%d", version->major, version->minor, version->build,
                      version->revision);
        version->versionString.Clear();
        WORD* translation;
        if (VerQueryValueA(data, "\\VarFileInfo\\Translation", (void**)&translation, &valueLength)
            && valueLength >= 4) {
            String query;
            string_format(&query, "\\StringFileInfo\\%04x%04x\\FileVersion", translation[0], translation[1]);
            char* value;
            if (VerQueryValueA(data, query.m_chars, (void**)&value, &valueLength)) {
                version->versionString = value;
                int pos = 0;
                version->versionString = string_between(&version->versionString, &pos, '(', ')');
                if (version->versionString.Length() != 0) {
                    version->text += " (" + version->versionString + ")";
                }
            }
        }
    }
    delete[] data;
}

Crc32Table::Crc32Table(unsigned int polynomial)
{
    for (int i = 0; i < 256; i++) {
        unsigned int crc = i;
        for (int bit = 0; bit < 8; bit++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ polynomial;
            } else {
                crc >>= 1;
            }
        }
        table[i] = crc;
    }
    unsigned char zero[4] = {0, 0, 0, 0};
    unsigned int crc = 0xffffffff;
    for (int k = 0; k < 4; k++) {
        crc = (crc >> 8) ^ table[(zero[k] ^ crc) & 0xff];
    }
    emptyCrc = crc;
}
