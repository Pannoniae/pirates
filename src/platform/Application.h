#ifndef PLATFORM_APPLICATION_H
#define PLATFORM_APPLICATION_H

#include "core/String.h"
#include "game/GameTypes.h"

// The application: one window and its message loop. The game derives PiratesApp (platform/WinMain.h) from it; its one
// object is g_app, and g_pApp points at it while the window exists. Most members are not written yet (see the
// platform lane's handoff).
class GameApp {
public:
    virtual ~GameApp();
    // Runs when no message is waiting; false ends the message loop (the base returns true).
    virtual bool Idle() {
        return true;
    }
    // Sees every window message before the window procedure; true when handled, with *result the answer.
    virtual bool HandleMessage(LRESULT* result, HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        return false;
    }
    virtual void OnActivate() {
    }
    virtual void OnDeactivate() {
    }
    virtual void OnDestroy() {
    }
    virtual void OnSessionLogoff() {
    }
    virtual void OnSessionLogon() {
    }
    // After the window is made: the current directory becomes the executable's folder.
    virtual void OnCreate();

    // A second instance (a mutex by instanceName) brings the first one's window forward and makes none. The
    // window, or NULL.
    HWND Create(const char* instanceName, const char* title, HINSTANCE hInstance, int clientWidth, int clientHeight,
                bool fullscreen, HICON icon, HICON smallIcon);
    // The message loop; Idle runs whenever the queue is empty, and nothing runs while the session is logged off.
    // Returns the WM_QUIT exit code.
    int Run();
    void Quit(int exitCode);

    bool m_bActive;      // the window is active and not minimised (WM_ACTIVATE)
    bool m_bQuitting;    // the window has been destroyed and WM_QUIT posted
    bool m_bLoggedOff;   // the session is logged off or locked (WM_WTSSESSION_CHANGE); the loop only waits
    DWORD m_windowStyle;
    DWORD m_windowExStyle;
    unsigned char m_savedMouseKeys[0x1c];   // MOUSEKEYS, restored by the destructor
    unsigned char m_savedStickyKeys[8];     // STICKYKEYS, restored by the destructor
    HANDLE m_hInstanceMutex;
    String m_unk38;
    unsigned short m_version[3];            // from the executable's version resource
    String m_unk44;
    String m_unk48;
    HINSTANCE m_hInstance;
    HMODULE m_hWtsApi;  // wtsapi32.dll, for the session notifications
    HWND m_hWnd;
};

bool CreateGameWindow(GameApp* app, HINSTANCE hInstance, const char* title, int clientWidth, int clientHeight,
                      HICON icon, HICON smallIcon, bool fullscreen);
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// For core/VirtualStream.h's range (u112, fdbe0 / fdc60; after consolidation):
// True when no other instance holds the mutex named instanceName (made here, into *mutex); otherwise false, after
// restoring and bringing forward the other instance's window (by class and title).
bool AcquireSingleInstance(const char* instanceName, const char* title, const char* windowClass, HANDLE* mutex);
// The module's file version, from its version resource.
void GetModuleVersion(HINSTANCE module, unsigned short* version);

// Members of the application class and their helpers, not written yet. Prototypes are earlier readings, except
// where noted.
int FUN_004f40f0();
// The window size for a client area of the given size, in the app's window styles (u109's reading).
void FUN_004f4210(GameApp* app, SIZE* windowSize, int clientWidth, int clientHeight);
// A shortcut named name in the game's folder to target (IShellLink).
bool CreateShortcut(const char* name, const char* target);
bool RegisterSaveFileAssociation(const char* extension);
// The saved game on the command line (/FXSLOAD="..."), or empty.
String GetCommandLineSaveFile();

#endif
