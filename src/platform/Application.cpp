#include "platform/Application.h"

#include <stdlib.h>

#include "game/GameGlobals.h"

#ifndef WM_WTSSESSION_CHANGE
#define WM_WTSSESSION_CHANGE 0x02B1
#endif
#ifndef NOTIFY_FOR_THIS_SESSION
#define NOTIFY_FOR_THIS_SESSION 0
#endif
#ifndef WTS_SESSION_LOGON
#define WTS_SESSION_LOGON 0x5
#define WTS_SESSION_LOGOFF 0x6
#endif

static const char s_windowClassName[] = "WinClass_FXS";

typedef BOOL(WINAPI* WtsRegisterSessionNotificationFn)(HWND hWnd, DWORD flags);

// ---- The application

HWND GameApp::Create(const char* instanceName, const char* title, HINSTANCE hInstance, int clientWidth,
                     int clientHeight, bool fullscreen, HICON icon, HICON smallIcon) {
    if (instanceName != NULL && *instanceName != '\0' &&
        !AcquireSingleInstance(instanceName, title, s_windowClassName, &m_hInstanceMutex)) {
        return m_hWnd;
    }
    if (g_pApp == NULL) {
        g_pApp = this;
        if (CreateGameWindow(this, hInstance, title, clientWidth, clientHeight, icon, smallIcon, fullscreen)) {
            m_hWtsApi = LoadLibraryA("Wtsapi32.dll");
            if (m_hWtsApi != NULL) {
                WtsRegisterSessionNotificationFn registerNotification =
                    (WtsRegisterSessionNotificationFn)GetProcAddress(m_hWtsApi, "WTSRegisterSessionNotification");
                if (registerNotification != NULL) {
                    registerNotification(m_hWnd, NOTIFY_FOR_THIS_SESSION);
                }
            }
            srand(GetTickCount());
            OnCreate();
            GetModuleVersion(m_hInstance, m_version);
            return m_hWnd;
        }
        g_pApp = NULL;
    }
    return m_hWnd;
}

int GameApp::Run() {
    MSG msg;
    msg.message = WM_USER;
    do {
        if (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        } else if (!m_bQuitting) {
            if (m_bLoggedOff) {
                WaitMessage();
            } else if (!Idle()) {
                Quit(0);
            }
        }
    } while (msg.message != WM_QUIT);
    return (int)msg.wParam;
}

void GameApp::Quit(int exitCode) {
    if (!m_bQuitting) {
        m_bQuitting = true;
        DestroyWindow(m_hWnd);
        PostQuitMessage(exitCode);
    }
    g_pApp = NULL;
}

// ---- The game window

bool CreateGameWindow(GameApp* app, HINSTANCE hInstance, const char* title, int clientWidth, int clientHeight,
                      HICON icon, HICON smallIcon, bool fullscreen)
{
    WNDCLASSEXA windowClass;
    memset(&windowClass, 0, sizeof(windowClass));
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS | CS_OWNDC;
    windowClass.lpfnWndProc = WndProc;
    windowClass.hInstance = hInstance;
    windowClass.hIcon = icon;
    windowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.lpszClassName = s_windowClassName;
    windowClass.hIconSm = smallIcon;
    if (RegisterClassExA(&windowClass) != 0) {
        app->m_windowExStyle = WS_EX_APPWINDOW;
        app->m_windowStyle = fullscreen ? WS_POPUP | WS_VISIBLE
                                        : WS_VISIBLE | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
        SIZE windowSize;
        FUN_004f4210(app, &windowSize, clientWidth, clientHeight);
        app->m_hWnd = CreateWindowExA(app->m_windowExStyle, s_windowClassName, title, app->m_windowStyle,
                                      windowSize.cx / 8, windowSize.cy / 8, windowSize.cx, windowSize.cy, NULL, NULL,
                                      hInstance, NULL);
        if (app->m_hWnd != NULL) {
            app->m_hInstance = hInstance;
        }
    }
    return app->m_hWnd != NULL;
}

typedef BOOL(WINAPI* WtsUnRegisterSessionNotificationFn)(HWND hWnd);

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    LRESULT result;
    if (g_pApp->HandleMessage(&result, hWnd, msg, wParam, lParam)) {
        return result;
    }
    switch (msg) {
    case WM_CREATE:
        return 0;
    case WM_DESTROY:
        g_pApp->OnDestroy();
        if (g_pApp->m_hWtsApi != NULL) {
            WtsUnRegisterSessionNotificationFn unregister = (WtsUnRegisterSessionNotificationFn)GetProcAddress(
                g_pApp->m_hWtsApi, "WTSUnRegisterSessionNotification");
            if (unregister != NULL) {
                unregister(g_pApp->m_hWnd);
            }
            FreeLibrary(g_pApp->m_hWtsApi);
            g_pApp->m_hWtsApi = NULL;
        }
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wParam) != WA_INACTIVE && HIWORD(wParam) == 0) {
            if (!g_pApp->m_bActive) {
                g_pApp->m_bActive = true;
                g_pApp->OnActivate();
            }
        } else if (g_pApp->m_bActive) {
            g_pApp->m_bActive = false;
            g_pApp->OnDeactivate();
        }
        return 0;
    case WM_CLOSE:
        g_pApp->Quit(0);
        break;
    case WM_WTSSESSION_CHANGE:
        if (wParam == WTS_SESSION_LOGON) {
            if (g_pApp->m_bLoggedOff) {
                g_pApp->m_bLoggedOff = false;
                g_pApp->OnSessionLogon();
            }
            return 0;
        }
        if (wParam == WTS_SESSION_LOGOFF) {
            if (!g_pApp->m_bLoggedOff) {
                g_pApp->m_bLoggedOff = true;
                g_pApp->OnSessionLogoff();
            }
            return 0;
        }
        break;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}
