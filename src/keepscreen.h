/* KeepScreen public interface.
 *
 * Standalone: the exe runs KeepScreen_Run(hInst, FALSE) and shows its own tray icon.
 * Embedded:   a host starts the exe with --embedded (or calls KeepScreen_Run(hInst, TRUE)).
 *             No tray icon is created, and the host controls KeepScreen by posting the
 *             registered messages below to the main window (class "KeepScreenHiddenWindowClass").
 */
#ifndef KEEPSCREEN_H
#define KEEPSCREEN_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

/* Registered by name, so the same message ids are used by every process in the session. */
#define KEEPSCREEN_MSG_OPEN     L"WinToolboxLite.Open"
#define KEEPSCREEN_MSG_PAUSE    L"WinToolboxLite.Pause"
#define KEEPSCREEN_MSG_INTERVAL L"WinToolboxLite.Interval"

/* Runs KeepScreen until its main window is destroyed. Returns the exit code. */
int KeepScreen_Run(HINSTANCE hInstance, BOOL embedded);

#endif /* KEEPSCREEN_H */
