#include "core/FileStream.h"

#include <math.h>
#include <mmsystem.h>
#include <new>
#include <shlobj.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "core/Remarks.h"
#include "core/String.h"
#include "game/GameGlobals.h"
#include "platform/MovieAndGamepad.h"

// Not in GameGlobals.h yet (lead):
extern int g_playerGamepadPorts[2];  // 4caba8

// Not in core/VirtualStream.h yet (lead): the buffered stream FileStream::Open puts in front of a file. Its
// constructor, destructor and Flush are written here; its other members are u112's.
class VirtualStream {
public:
    VirtualStream() : m_bufferSize(0), m_length(0), m_filled(0), m_index(0) {
    }
    virtual ~VirtualStream() {
    }
    virtual void Flush() = 0;
    virtual DWORD Read(void* dest, DWORD count) = 0;
    virtual DWORD Seek(LONG distance, DWORD method) = 0;
    virtual DWORD Write(const void* data, DWORD count) = 0;
    virtual void* AllocateBuffer() = 0;

    void Reset(int bufferSize, DWORD length) {
        m_bufferSize = bufferSize;
        m_length = length;
        m_filled = 0;
        m_index = 0;
        AllocateBuffer();
    }

protected:
    int m_bufferSize;
    DWORD m_length;
    int m_position;
    DWORD m_filled;
    DWORD m_index;
};

class BufferedStream : public VirtualStream {
public:
    BufferedStream(FileStream* stream, int bufferSize);
    virtual ~BufferedStream();
    virtual void Flush();
    virtual DWORD Read(void* dest, DWORD count);
    virtual DWORD Seek(LONG distance, DWORD method);
    virtual DWORD Write(const void* data, DWORD count);
    virtual void* AllocateBuffer();

private:
    void FlushBuffer();

    FileStream* m_stream;
    unsigned char* m_buffer;
};

// ---------------------------------------------------------------------------------------------------------------

enum {
    GAMEPAD_PORT_COUNT = 4,
    GAMEPAD_PORTS_PRESENT = 1,  // the joystick stands in for the pad in port 0
    GAMEPAD_PLAYER_COUNT = 2,
    GAMEPAD_CHANNEL_BUTTONS = 0,
    GAMEPAD_CHANNEL_ANALOG = 8,
    GAMEPAD_CHANNEL_THUMBS = 16,
    GAMEPAD_DIGITAL_BUTTON_COUNT = 8,
    GAMEPAD_ANALOG_BUTTON_COUNT = 8,
    GAMEPAD_THUMB_AXIS_COUNT = 4,
};

enum eGamepadButton {
    GPB_DPadUp = 0x01,
    GPB_DPadDown = 0x02,
    GPB_DPadLeft = 0x04,
    GPB_DPadRight = 0x08,
    GPB_Start = 0x10,
    GPB_Back = 0x20,
    GPB_LeftThumb = 0x40,
    GPB_RightThumb = 0x80,
};

enum eGamepadAnalogButton {
    GPA_A = 0,
    GPA_B = 1,
    GPA_X = 2,
    GPA_Y = 3,
    GPA_Black = 4,
    GPA_White = 5,
    GPA_LeftTrigger = 6,
    GPA_RightTrigger = 7,
};

enum eGamepadThumbAxis {
    GPT_LeftX = 0,
    GPT_LeftY = 1,
    GPT_RightX = 2,
    GPT_RightY = 3,
};

// The Xbox gamepad's input and rumble records; the PC build fills them from the WinMM joystick.
struct Gamepad {
    WORD buttons;
    BYTE analogButtons[GAMEPAD_ANALOG_BUTTON_COUNT];
    SHORT thumbs[GAMEPAD_THUMB_AXIS_COUNT];
};

struct GamepadState {
    DWORD packetNumber;
    Gamepad gamepad;
};

struct GamepadFeedbackHeader {
    DWORD status;
    HANDLE event;
    BYTE reserved[58];
};

struct GamepadRumble {
    WORD leftMotorSpeed;
    WORD rightMotorSpeed;
};

struct GamepadFeedback {
    GamepadFeedbackHeader header;
    GamepadRumble rumble;
};

struct GamepadPort {
    HANDLE device;
    GamepadState state;
    GamepadFeedback feedback;
};

char g_bGamepadReconnectActive;

static const char* s_gamepadRemarksGroup = "GamePad";
static float s_gamepadThumbDeadZone = 0.375f;
static MMRESULT s_gamepadJoystickStatus = JOYERR_UNPLUGGED;
static GamepadPort s_gamepadPorts[GAMEPAD_PORT_COUNT];
static int s_openGamepadCount;
static DWORD s_connectedGamepadPorts;
static bool s_gamepadConnected[GAMEPAD_PORT_COUNT];
static bool s_bGamepadReconnectScreenEnabled;

static bool OutputGamepadRemarksF(int level, const char* format, ...) {
    if (!g_bOutputRemarks || (level != 0 && g_remarkLevels == 0)) {
        return false;
    }
    va_list args;
    va_start(args, format);
    return OutputRemarksVF(s_gamepadRemarksGroup, level, format, args);
}

static HANDLE OpenGamepadDevice() {
    ++s_openGamepadCount;
    return (HANDLE)1;
}

static void CloseGamepadDevice() {
    --s_openGamepadCount;
}

// The PC has no notification of pads being plugged in or pulled out.
static void GetGamepadChanges(DWORD* insertions, DWORD* removals) {
    *insertions = 0;
    *removals = 0;
}

bool OpenGamepads() {
    for (int port = 0; port < GAMEPAD_PORT_COUNT; ++port) {
        GamepadPort& pad = s_gamepadPorts[port];
        memset(&pad, 0, sizeof(pad));
        if ((1 << port) & GAMEPAD_PORTS_PRESENT) {
            pad.device = OpenGamepadDevice();
            OutputGamepadRemarksF(1, "Opening GamePad[%d] (0x%X)", port, pad.device);
        }
    }
    return true;
}

static bool ReadGamepadState(GamepadState* state);
static void ShowGamepadReconnectScreen(DWORD* connectedPorts);

void PollGamepads() {
    DWORD insertions;
    DWORD removals;
    GetGamepadChanges(&insertions, &removals);
    for (int port = 0; port < GAMEPAD_PORT_COUNT; ++port) {
        GamepadPort& pad = s_gamepadPorts[port];
        if (removals & (1 << port)) {
            CloseGamepadDevice();
            pad.device = NULL;
            OutputGamepadRemarksF(1, "Closing GamePad[%d]", port);
            s_connectedGamepadPorts &= ~removals;
            for (int player = 0; player < GAMEPAD_PLAYER_COUNT; ++player) {
                if (g_playerGamepadPorts[player] == port + 1 && s_bGamepadReconnectScreenEnabled) {
                    g_bGamepadReconnectActive = true;
                    ShowGamepadReconnectScreen(&s_connectedGamepadPorts);
                }
            }
        }
        if (insertions & (1 << port)) {
            pad.device = OpenGamepadDevice();
            OutputGamepadRemarksF(1, "Opening GamePad[%d] (0x%X)", port, pad.device);
            s_connectedGamepadPorts |= insertions;
        }
        if (pad.device != NULL) {
            ReadGamepadState(&pad.state);
        }
        s_gamepadConnected[port] = pad.device != NULL;
    }
}

void UpdateGamepadChannels() {
    for (int port = 0; port < GAMEPAD_PORT_COUNT; ++port) {
        const GamepadPort& pad = s_gamepadPorts[port];
        int gamepadIndex = port + 1;
        if (pad.device == NULL) {
            continue;
        }
        const Gamepad& gamepad = pad.state.gamepad;
        for (int i = 0; i < GAMEPAD_DIGITAL_BUTTON_COUNT; ++i) {
            SetGamepadChannelState(gamepadIndex, GAMEPAD_CHANNEL_BUTTONS + i,
                                   (float)((unsigned short)(gamepad.buttons >> i) & 1));
        }
        for (int i = 0; i < GAMEPAD_ANALOG_BUTTON_COUNT; ++i) {
            SetGamepadChannelState(gamepadIndex, GAMEPAD_CHANNEL_ANALOG + i,
                                   gamepad.analogButtons[i] * (1.0f / 255.0f));
        }
        for (int i = 0; i < GAMEPAD_THUMB_AXIS_COUNT; ++i) {
            float value = gamepad.thumbs[i] * (1.0f / 32767.0f);
            if (fabs((double)value) > s_gamepadThumbDeadZone) {
                if (value > 0.0f) {
                    value -= s_gamepadThumbDeadZone;
                } else {
                    value += s_gamepadThumbDeadZone;
                }
                value = value / (1.0f - s_gamepadThumbDeadZone);
            } else {
                value = 0.0f;
            }
            SetGamepadChannelState(gamepadIndex, GAMEPAD_CHANNEL_THUMBS + i, value);
        }
    }
}

// The "Player N, please reconnect the controller" screen. It is reached only when a pad is pulled out, which the PC
// build never reports (GetGamepadChanges).
static void ShowGamepadReconnectScreen(DWORD* connectedPorts) {
    // TODO(u107): not transcribed from f0560: it builds two of u083's HUD sprites (vtable 6fd14c, 0xc0 bytes,
    // inline constructor), which have no declaration in the tree yet.
}

bool SetGamepadRumble(int port, float left, float right) {
    if (left > 1.0f) {
        left = 1.0f;
    }
    if (right > 1.0f) {
        right = 1.0f;
    }
    GamepadPort& pad = s_gamepadPorts[port];
    DWORD result = ERROR_INVALID_HANDLE;
    if (pad.device != NULL) {
        if (left >= 0.0f) {
            pad.feedback.rumble.leftMotorSpeed = (WORD)(left * 65535.0f);
        }
        if (right >= 0.0f) {
            pad.feedback.rumble.rightMotorSpeed = (WORD)(right * 65535.0f);
        }
        result = ERROR_IO_PENDING;
    }
    return result == ERROR_IO_PENDING;
}

static SHORT JoystickAxisToThumb(DWORD position) {
    return position == 0xffff ? 0x7fff : (SHORT)(position - 0x7fff);
}

static bool ReadGamepadState(GamepadState* state) {
    JOYINFOEX info;
    memset(&info, 0, sizeof(info));
    info.dwSize = sizeof(info);
    info.dwFlags = JOY_RETURNALL | JOY_USEDEADZONE;
    if (s_gamepadJoystickStatus != JOYERR_NOERROR || joyGetPosEx(JOYSTICKID1, &info) != JOYERR_NOERROR) {
        return false;
    }
    memset(state, 0, sizeof(*state));
    Gamepad& gamepad = state->gamepad;
    gamepad.thumbs[GPT_LeftX] = JoystickAxisToThumb(info.dwXpos);
    gamepad.thumbs[GPT_LeftY] = -JoystickAxisToThumb(info.dwYpos);
    gamepad.thumbs[GPT_RightX] = JoystickAxisToThumb(info.dwVpos);
    gamepad.thumbs[GPT_RightY] = -JoystickAxisToThumb(info.dwUpos);
    gamepad.analogButtons[GPA_LeftTrigger] = (BYTE)(info.dwZpos >> 8);
    gamepad.analogButtons[GPA_RightTrigger] = (BYTE)(info.dwRpos >> 8);
    if (info.dwButtons & JOY_BUTTON1) {
        gamepad.analogButtons[GPA_A] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON2) {
        gamepad.analogButtons[GPA_B] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON3) {
        gamepad.analogButtons[GPA_X] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON4) {
        gamepad.analogButtons[GPA_Y] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON5) {
        gamepad.analogButtons[GPA_Black] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON6) {
        gamepad.analogButtons[GPA_White] = 0xff;
    }
    if (info.dwButtons & JOY_BUTTON7) {
        gamepad.buttons |= GPB_Start;
    }
    if (info.dwButtons & JOY_BUTTON8) {
        gamepad.buttons |= GPB_Back;
    }
    if (info.dwButtons & JOY_BUTTON9) {
        gamepad.buttons |= GPB_LeftThumb;
    }
    if (info.dwButtons & JOY_BUTTON10) {
        gamepad.buttons |= GPB_RightThumb;
    }
    if (info.dwPOV == JOY_POVFORWARD) {
        gamepad.buttons |= GPB_DPadUp;
    } else if (info.dwPOV == JOY_POVFORWARD + 4500) {
        gamepad.buttons |= GPB_DPadUp | GPB_DPadRight;
    } else if (info.dwPOV == JOY_POVRIGHT) {
        gamepad.buttons |= GPB_DPadRight;
    } else if (info.dwPOV == JOY_POVRIGHT + 4500) {
        gamepad.buttons |= GPB_DPadDown | GPB_DPadRight;
    } else if (info.dwPOV == JOY_POVBACKWARD) {
        gamepad.buttons |= GPB_DPadDown;
    } else if (info.dwPOV == JOY_POVBACKWARD + 4500) {
        gamepad.buttons |= GPB_DPadDown | GPB_DPadLeft;
    } else if (info.dwPOV == JOY_POVLEFT) {
        gamepad.buttons |= GPB_DPadLeft;
    } else if (info.dwPOV == JOY_POVLEFT + 4500) {
        gamepad.buttons |= GPB_DPadUp | GPB_DPadLeft;
    }
    return true;
}

// ---------------------------------------------------------------------------------------------------------------

static const char* s_fileIoRemarksGroup = "FileIO";
static String s_userGameDirectory;

static bool OutputFileIoRemarksF(int level, const char* format, ...) {
    if (!g_bOutputRemarks || (level != 0 && g_remarkLevels == 0)) {
        return false;
    }
    va_list args;
    va_start(args, format);
    return OutputRemarksVF(s_fileIoRemarksGroup, level, format, args);
}

static void ToBackslashes(String& path) {
    for (char* p = path.m_chars; p < path.m_chars + path.Length(); ++p) {
        if (*p == '/') {
            *p = '\\';
        }
    }
}

int FileStream::Close() {
    OutputFileIoRemarksF(3, "Closing %s", m_path.m_chars);
    Unmap();
    if (m_buffer != NULL) {
        delete m_buffer;
        m_buffer = NULL;
    }
    if (m_handle != NULL) {
        CloseHandle(m_handle);
        m_handle = NULL;
    }
    m_path.Clear();
    return FR_Ok;
}

int FileStream::Open(const char* path, eFileMode mode, eFileFlags flags, int bufferSize) {
    if (path == NULL) {
        return FR_OpenFailed;
    }
    SetPath(path);
    m_mode = mode;
    DWORD attributes = (flags & FF_RandomAccess) ? FILE_FLAG_RANDOM_ACCESS | FILE_ATTRIBUTE_NORMAL
                                                 : FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL;
    DWORD access;
    DWORD disposition;
    switch (mode & FM_ReadWrite) {
        case FM_Read:
            access = GENERIC_READ;
            disposition = OPEN_EXISTING;
            break;
        case FM_Write:
            access = GENERIC_READ | GENERIC_WRITE;
            disposition = CREATE_ALWAYS;
            break;
        case FM_ReadWrite:
            access = GENERIC_READ | GENERIC_WRITE;
            disposition = OPEN_ALWAYS;
            break;
        default:
            return FR_BadMode;
    }
    HANDLE handle = CreateFileA(m_path.m_chars, access, FILE_SHARE_READ, NULL, disposition, attributes, NULL);
    if (handle == INVALID_HANDLE_VALUE) {
        return FR_OpenFailed;
    }
    m_handle = handle;
    m_length = GetFileSize(handle, NULL);
    OutputFileIoRemarksF(2, "Opening %s (%.1fKb)", m_path.m_chars, (float)m_length * (1.0f / 1024.0f));
    if (bufferSize != 0 && m_mode != FM_ReadWrite) {
        m_buffer = new BufferedStream(this, bufferSize);
    }
    return FR_Ok;
}

int FileStream::OpenWide(const wchar_t* path, eFileMode mode, eFileFlags flags, int bufferSize) {
    char narrowPath[MAX_PATH];
    sprintf(narrowPath, "%S", path);
    return Open(narrowPath, mode, flags, bufferSize);
}

int FileStream::MapIntoMemory() {
    if (m_handle == NULL) {
        return FR_MappingFailed;
    }
    DWORD length = GetLength();
    DWORD access;
    DWORD protection;
    if (m_mode == FM_Read) {
        access = FILE_MAP_READ;
        protection = PAGE_READONLY;
    } else if (m_mode > FM_Read && m_mode <= FM_ReadWrite) {
        access = FILE_MAP_WRITE;
        protection = PAGE_READWRITE;
        if (length == 0) {
            SetLength(1);
        }
    }
    m_mapping = CreateFileMappingA(m_handle, NULL, protection, 0, 0, NULL);
    if (m_mapping == NULL) {
        return FR_MappingFailed;
    }
    m_view = (unsigned char*)MapViewOfFile(m_mapping, access, 0, 0, 0);
    if (m_view == NULL) {
        Unmap();
        return FR_ViewFailed;
    }
    if (m_buffer != NULL) {
        delete m_buffer;
        m_buffer = NULL;
    }
    m_cursor = m_view;
    m_viewEnd = m_view + length;
    return FR_Ok;
}

int FileStream::Unmap() {
    BOOL unmapped = TRUE;
    if (m_view != NULL) {
        unmapped = UnmapViewOfFile(m_view);
        m_cursor = NULL;
        m_viewEnd = NULL;
        m_view = NULL;
    }
    if (m_mapping != NULL) {
        CloseHandle(m_mapping);
        m_mapping = NULL;
    }
    return unmapped ? FR_Ok : FR_ViewFailed;
}

DWORD FileStream::Read(void* dest, DWORD count) {
    if (m_handle == NULL) {
        return 0;
    }
    if (m_mapping != NULL) {
        memcpy(dest, m_cursor, count);
        m_cursor += count;
        return count;
    }
    if (m_buffer != NULL) {
        return m_buffer->Read(dest, count);
    }
    return ReadFile(m_handle, dest, count, &count, NULL) ? count : 0;
}

DWORD FileStream::ReadUnbuffered(void* dest, DWORD count) {
    DWORD done = count;
    return ReadFile(m_handle, dest, count, &done, NULL) ? done : 0;
}

DWORD FileStream::Write(const void* data, DWORD count) {
    if (m_handle == NULL) {
        return 0;
    }
    if (m_mapping != NULL) {
        memcpy(m_cursor, data, count);
        m_cursor += count;
        return count;
    }
    if (m_buffer != NULL) {
        return m_buffer->Write(data, count);
    }
    return WriteFile(m_handle, data, count, &count, NULL) ? count : 0;
}

DWORD FileStream::Seek(LONG distance, DWORD method) {
    if (m_handle == NULL) {
        return 0;
    }
    if (m_mapping != NULL) {
        return SeekInMemory(distance, method);
    }
    if (m_buffer != NULL) {
        return m_buffer->Seek(distance, method);
    }
    DWORD position = SetFilePointer(m_handle, distance, NULL, method);
    if (position == INVALID_SET_FILE_POINTER) {
        position = GetLength();
    }
    return position;
}

DWORD FileStream::SeekInMemory(LONG distance, DWORD method) {
    switch (method) {
        case FILE_BEGIN:
            m_cursor = m_view + distance;
            break;
        case FILE_CURRENT:
            m_cursor = m_cursor + distance;
            break;
        case FILE_END:
            m_cursor = m_viewEnd + distance;
            break;
    }
    if (m_cursor < m_view) {
        m_cursor = m_view;
    } else if (m_cursor > m_viewEnd) {
        m_cursor = m_viewEnd;
    }
    return m_cursor - m_view;
}

void FileStream::SetLength(DWORD length) {
    if (m_handle != NULL) {
        Seek(length, FILE_BEGIN);
        SetEndOfFile(m_handle);
        Seek(0, FILE_BEGIN);
        m_length = GetFileSize(m_handle, NULL);
    }
}

bool DoesPathExist(const char* path) {
    String fixedPath;
    fixedPath = path;
    ToBackslashes(fixedPath);
    return GetFileAttributesA(fixedPath.m_chars) != INVALID_FILE_ATTRIBUTES;
}

// Returns 0 on success, 1 on failure, as CopyFile does.
int CopyFileOnDisk(const char* existingPath, const char* newPath, bool overwrite) {
    return CopyFileA(existingPath, newPath, !overwrite) ? 0 : 1;
}

// The whole file in one allocation: its length, then its bytes. NULL when the file cannot be opened or read.
unsigned long* ReadAllBytes(const char* path, eFileFlags flags) {
    FileStream stream;
    if (path != NULL) {
        stream.Open(path, FM_Read, flags, FILE_STREAM_BUFFER_SIZE);
        if (stream.IsOpen()) {
            unsigned long* data = NULL;
            DWORD read = 0;
            DWORD length = stream.GetLength();
            if (length != 0) {
                data = (unsigned long*)new unsigned char[sizeof(unsigned long) + length];
                if (data != NULL) {
                    data[0] = length;
                    read = stream.Read(data + 1, length);
                }
            }
            stream.Close();
            if (read == 0 && data != NULL) {
                delete[] data;
                data = NULL;
            }
            return data;
        }
    }
    return NULL;
}

// "<My Documents>\My Games\<name of the current directory>\", created on the first call. An empty string when
// there is no My Documents folder.
String GetUserGameDirectory() {
    if (s_userGameDirectory.Length() == 0) {
        if (!SHGetSpecialFolderPathA(NULL, s_userGameDirectory.GetBuffer(MAX_PATH), CSIDL_PERSONAL, TRUE)) {
            s_userGameDirectory.Clear();
        } else {
            String gameFolder;
            s_userGameDirectory.ReleaseBuffer();
            if (s_userGameDirectory.m_chars[s_userGameDirectory.Length() - 1] != '\\') {
                s_userGameDirectory.AppendChar('\\');
            }
            s_userGameDirectory += "My Games\\";
            CreateDirectoryA(s_userGameDirectory.m_chars, NULL);
            GetCurrentDirectoryA(MAX_PATH, gameFolder.GetBuffer(MAX_PATH));
            gameFolder.ReleaseBuffer();
            string_trimEndChar(&gameFolder, '\\');
            int slash = gameFolder.ReverseFind('\\');
            if (slash >= 0) {
                gameFolder = gameFolder.Mid(slash + 1, gameFolder.Length() - (slash + 1));
            }
            gameFolder.AppendChar('\\');
            s_userGameDirectory += gameFolder;
            CreateDirectoryA(s_userGameDirectory.m_chars, NULL);
        }
    }
    return s_userGameDirectory;
}

// ---------------------------------------------------------------------------------------------------------------

BufferedStream::BufferedStream(FileStream* stream, int bufferSize) : m_stream(stream), m_buffer(NULL) {
    m_position = 0;
    Reset(bufferSize, stream->GetLength());
}

BufferedStream::~BufferedStream() {
    FlushBuffer();
    if (m_buffer != NULL) {
        delete[] m_buffer;
        m_buffer = NULL;
    }
}

void BufferedStream::Flush() {
    FlushBuffer();
}

void FileStream::SetPath(const char* path) {
    m_path = path;
    ToBackslashes(m_path);
}
