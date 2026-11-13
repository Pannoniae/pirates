#include "platform/SingleInstance.h"

bool CheckSingleInstance(const char* mutexName, const char* windowClass, const char* windowName, HANDLE* mutex) {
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
