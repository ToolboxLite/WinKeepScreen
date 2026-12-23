/* Standalone entry point. The library entry is KeepScreen_Run in keepscreen.c. */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <wchar.h>
#include "keepscreen.h"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow)
{
    BOOL embedded = wcsstr(GetCommandLineW(), L"--embedded") != NULL;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;
    return KeepScreen_Run(hInstance, embedded);
}
