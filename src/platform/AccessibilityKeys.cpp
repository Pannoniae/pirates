#include "platform/AccessibilityKeys.h"

#include <string.h>

AccessibilityKeys::AccessibilityKeys() {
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
