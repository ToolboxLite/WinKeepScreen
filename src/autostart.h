#ifndef AUTOSTART_H
#define AUTOSTART_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#define KEEPSCREEN_APP_NAME L"KeepScreen"
#define KEEPSCREEN_WND_CLASS L"KeepScreenHiddenWindowClass"

BOOL AutoStart_IsEnabled(void);
BOOL AutoStart_SetEnabled(BOOL enable);
BOOL AutoStart_SetEnabledForPath(BOOL enable, LPCWSTR exePath);

BOOL Install_Self(BOOL launchAfter);
BOOL Uninstall_Self(void);

#endif /* AUTOSTART_H */
