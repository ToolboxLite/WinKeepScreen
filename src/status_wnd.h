#ifndef STATUS_WND_H
#define STATUS_WND_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

BOOL StatusWnd_Init(HINSTANCE hInstance);
void StatusWnd_Show(void);
void StatusWnd_Toggle(void);
void StatusWnd_Update(void);
void StatusWnd_Cleanup(void);

void IntervalDlg_Show(HWND owner);

#endif /* STATUS_WND_H */
