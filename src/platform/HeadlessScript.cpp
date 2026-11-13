#include "platform/HeadlessScript.h"

#ifdef PIRATES_MODERN
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "menu/MainMenu.h"
#include "platform/Application.h"

namespace {

struct HeadlessAction {
    DWORD timeMs;
    char verb[8];
    char arg[32];
    int x;
    int y;
};

HWND s_headlessWindow;
HeadlessAction* s_headlessActions;
int s_headlessActionCount;
volatile LONG s_headlessHeld[256];
// A `shot` action's file, taken by the next HeadlessCaptureFrame.
CRITICAL_SECTION s_shotLock;
char s_shotPath[32];

int HeadlessVirtualKey(const char* name) {
    static const struct {
        const char* name;
        int key;
    } s_names[] = {
        {"enter", VK_RETURN}, {"escape", VK_ESCAPE}, {"space", VK_SPACE}, {"up", VK_UP}, {"down", VK_DOWN},
        {"left", VK_LEFT}, {"right", VK_RIGHT}, {"tab", VK_TAB}, {"shift", VK_SHIFT}, {"control", VK_CONTROL},
        {"pageup", VK_PRIOR}, {"pagedown", VK_NEXT}, {"home", VK_HOME}, {"end", VK_END},
    };
    for (const auto& entry : s_names) {
        if (_stricmp(entry.name, name) == 0) {
            return entry.key;
        }
    }
    if ((name[0] == 'f' || name[0] == 'F') && name[1] >= '1' && name[1] <= '9') {
        return VK_F1 + atoi(name + 1) - 1;
    }
    if (_strnicmp(name, "numpad", 6) == 0 && name[6] >= '0' && name[6] <= '9') {
        return VK_NUMPAD0 + (name[6] - '0');
    }
    if (name[0] != '\0' && name[1] == '\0') {
        char c = name[0];
        if (c >= 'a' && c <= 'z') {
            c = c - 'a' + 'A';
        }
        return (unsigned char)c;
    }
    return 0;
}

void HeadlessLog(const char* format, ...) {
    char text[256];
    va_list args;
    va_start(args, format);
    _vsnprintf(text, sizeof(text) - 2, format, args);
    va_end(args);
    text[sizeof(text) - 2] = '\0';
    strcat(text, "\n");
    OutputDebugStringA(text);
}

void HeadlessKey(int key, bool down) {
    UINT scan = MapVirtualKeyA(key, MAPVK_VK_TO_VSC);
    LPARAM lParam = 1 | (scan << 16) | (down ? 0 : (3u << 30));
    InterlockedExchange(&s_headlessHeld[key & 0xff], down ? 1 : 0);
    PostMessageA(s_headlessWindow, down ? WM_KEYDOWN : WM_KEYUP, key, lParam);
}

DWORD WINAPI HeadlessScriptThread(void*) {
    DWORD start = GetTickCount();
    for (int i = 0; i < s_headlessActionCount; i++) {
        const HeadlessAction& action = s_headlessActions[i];
        DWORD now = GetTickCount() - start;
        if (action.timeMs > now) {
            Sleep(action.timeMs - now);
        }
        HeadlessLog("headless: %u ms: %s %s %d %d", action.timeMs, action.verb, action.arg, action.x, action.y);
        if (strcmp(action.verb, "key") == 0 || strcmp(action.verb, "hold") == 0) {
            int key = HeadlessVirtualKey(action.arg);
            if (key == 0) {
                HeadlessLog("headless: unknown key %s", action.arg);
                continue;
            }
            HeadlessKey(key, true);
            if (key >= '0' && key <= 'Z' && strcmp(action.verb, "key") == 0) {
                PostMessageA(s_headlessWindow, WM_CHAR, action.arg[0], 1);
            }
            Sleep(strcmp(action.verb, "hold") == 0 ? action.x : 50);
            HeadlessKey(key, false);
        } else if (strcmp(action.verb, "char") == 0) {
            PostMessageA(s_headlessWindow, WM_CHAR, (unsigned char)action.arg[0], 1);
        } else if (strcmp(action.verb, "click") == 0) {
            LPARAM point = MAKELPARAM(action.x, action.y);
            PostMessageA(s_headlessWindow, WM_MOUSEMOVE, 0, point);
            Sleep(50);
            PostMessageA(s_headlessWindow, WM_LBUTTONDOWN, MK_LBUTTON, point);
            Sleep(50);
            PostMessageA(s_headlessWindow, WM_LBUTTONUP, 0, point);
        } else if (strcmp(action.verb, "quit") == 0) {
            PostMessageA(s_headlessWindow, WM_CLOSE, 0, 0);
        } else if (strcmp(action.verb, "shot") == 0) {
            EnterCriticalSection(&s_shotLock);
            strcpy(s_shotPath, action.arg);
            LeaveCriticalSection(&s_shotLock);
        }
    }
    HeadlessLog("headless: script done");
    return 0;
}

// The game polls held keys (steering, Shift, Ctrl) with GetAsyncKeyState, which posted messages do not reach, and
// SendInput would reach the user's own keyboard state. So for a scripted run the exe's own import of
// GetAsyncKeyState is pointed here: the script's held keys, or what Windows says.
typedef SHORT(WINAPI* GetAsyncKeyStateFn)(int key);
GetAsyncKeyStateFn s_systemGetAsyncKeyState;

SHORT WINAPI HeadlessGetAsyncKeyState(int key) {
    if (s_headlessHeld[key & 0xff] != 0) {
        return (SHORT)0x8000;
    }
    return s_systemGetAsyncKeyState(key);
}

void HookPolledKeys() {
    BYTE* image = (BYTE*)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(image + ((IMAGE_DOS_HEADER*)image)->e_lfanew);
    const IMAGE_DATA_DIRECTORY& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    void* target = (void*)GetProcAddress(GetModuleHandleA("user32.dll"), "GetAsyncKeyState");
    s_systemGetAsyncKeyState = (GetAsyncKeyStateFn)target;
    for (IMAGE_IMPORT_DESCRIPTOR* import = (IMAGE_IMPORT_DESCRIPTOR*)(image + directory.VirtualAddress);
         import->Name != 0; import++) {
        for (IMAGE_THUNK_DATA* thunk = (IMAGE_THUNK_DATA*)(image + import->FirstThunk); thunk->u1.Function != 0;
             thunk++) {
            if ((void*)thunk->u1.Function == target) {
                DWORD protection;
                VirtualProtect(&thunk->u1.Function, sizeof(thunk->u1.Function), PAGE_READWRITE, &protection);
                thunk->u1.Function = (ULONG_PTR)HeadlessGetAsyncKeyState;
                VirtualProtect(&thunk->u1.Function, sizeof(thunk->u1.Function), protection, &protection);
                HeadlessLog("headless: GetAsyncKeyState redirected");
            }
        }
    }
}

}  // namespace

void StartHeadlessScript(HWND window, const char* commandLine) {
    const char* option = strstr(commandLine, "/script=");
    if (option == NULL) {
        return;
    }
    char path[MAX_PATH];
    const char* name = option + strlen("/script=");
    size_t length = strcspn(name, " ");
    if (length >= sizeof(path)) {
        return;
    }
    memcpy(path, name, length);
    path[length] = '\0';
    FILE* file = fopen(path, "r");
    if (file == NULL) {
        HeadlessLog("headless: cannot open %s", path);
        return;
    }
    int capacity = 64;
    s_headlessActions = (HeadlessAction*)malloc(capacity * sizeof(HeadlessAction));
    DWORD previous = 0;
    char line[256];
    while (fgets(line, sizeof(line), file) != NULL) {
        char* comment = strchr(line, '#');
        if (comment != NULL) {
            *comment = '\0';
        }
        char timeText[16];
        HeadlessAction action = {};
        int fields = sscanf(line, "%15s %7s %31s %d %d", timeText, action.verb, action.arg, &action.x, &action.y);
        if (fields < 2) {
            continue;
        }
        if (strcmp(action.verb, "click") == 0) {
            sscanf(line, "%15s %7s %d %d", timeText, action.verb, &action.x, &action.y);
        }
        DWORD time = (DWORD)strtoul(timeText + (timeText[0] == '+'), NULL, 10);
        action.timeMs = timeText[0] == '+' ? previous + time : time;
        previous = action.timeMs;
        if (s_headlessActionCount == capacity) {
            capacity *= 2;
            s_headlessActions = (HeadlessAction*)realloc(s_headlessActions, capacity * sizeof(HeadlessAction));
        }
        s_headlessActions[s_headlessActionCount++] = action;
    }
    fclose(file);
    s_headlessWindow = window;
    HookPolledKeys();
    HeadlessLog("headless: %d actions from %s", s_headlessActionCount, path);
    CloseHandle(CreateThread(NULL, 0, HeadlessScriptThread, NULL, 0, NULL));
}

int HeadlessMainMenuAction() {
    static bool s_headlessModeTaken;
    if (s_headlessModeTaken || !g_bHeadlessTest) {
        return -1;
    }
    s_headlessModeTaken = true;
    const char* option = strstr(GetCommandLineA(), "/mode=");
    if (option == NULL) {
        return -1;
    }
    option += strlen("/mode=");
    static const struct {
        const char* name;
        int action;
    } s_modes[] = {
        {"duel", MMA_DuelTest}, {"sneak", MMA_SneakDemo}, {"shipbattle", MMA_ShipBattleTest},
        {"dance", MMA_DanceTest}, {"landbattle", MMA_LandBattleTest}, {"quickstart", MMA_QuickStart},
        {"pedia", MMA_Pedia},
    };
    for (const auto& mode : s_modes) {
        size_t length = strlen(mode.name);
        if (_strnicmp(option, mode.name, length) == 0 && (option[length] == ' ' || option[length] == '\0')) {
            HeadlessLog("headless: main menu -> %s", mode.name);
            return mode.action;
        }
    }
    HeadlessLog("headless: unknown /mode");
    return -1;
}

bool HeadlessKeyHeld(int virtualKey) {
    return s_headlessHeld[virtualKey & 0xff] != 0;
}
#endif
