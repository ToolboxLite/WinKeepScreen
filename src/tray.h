#ifndef TRAY_H
#define TRAY_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#define WM_TRAYICON (WM_APP + 1)

BOOL Tray_Init(HWND hwnd, HINSTANCE hInstance);
void Tray_Cleanup(HWND hwnd);
void Tray_UpdateTooltip(HWND hwnd);
void Tray_ShowMenu(HWND hwnd);
void Tray_OnTaskbarCreated(HWND hwnd);

#endif /* TRAY_H */
