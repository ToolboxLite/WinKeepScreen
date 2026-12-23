#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#include <wtsapi32.h>

#include "keepscreen.h"
#include "autostart.h"
#include "keepalive.h"
#include "resource.h"
#include "status_wnd.h"
#include "tray.h"

#define TIMER_KEEPALIVE 1
#define KEEPSCREEN_MUTEX_NAME L"Local\\KeepScreen_SingleInstance_Mutex"

static UINT g_wmTaskbarCreated = 0;
static BOOL g_embedded = FALSE;
static UINT g_msgOpen = 0, g_msgPause = 0, g_msgInterval = 0;

static BOOL HasArg(int argc, LPWSTR *argv, LPCWSTR flag) {
    for (int i = 1; i < argc; ++i) {
        if (_wcsicmp(argv[i], flag) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

static int HandleCliArgs(void) {
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) {
        return -1;
    }

    BOOL silent = HasArg(argc, argv, L"--silent") || HasArg(argc, argv, L"/S");
    int exitCode = -1; /* -1 means continue normal GUI startup */

    if (HasArg(argc, argv, L"--help") || HasArg(argc, argv, L"-h") || HasArg(argc, argv, L"/?")) {
        MessageBoxW(NULL,
                    L"KeepScreen - Windows 保持操作工具\n\n"
                    L"参数说明:\n"
                    L"  (无参数)       后台托盘运行\n"
                    L"  --install      安装到当前用户目录并启用开机自启动\n"
                    L"  --uninstall    卸载并移除开机自启动\n"
                    L"  --silent       静默执行安装/卸载（不弹窗）\n"
                    L"  --help         显示此帮助信息",
                    KEEPSCREEN_APP_NAME, MB_OK | MB_ICONINFORMATION);
        exitCode = 0;
    } else if (HasArg(argc, argv, L"--install")) {
        BOOL ok = Install_Self(TRUE);
        if (!silent) {
            MessageBoxW(NULL,
                        ok ? L"KeepScreen 安装成功，已设置开机自启动并启动后台服务。"
                           : L"KeepScreen 安装失败，请检查权限或重试。",
                        KEEPSCREEN_APP_NAME,
                        MB_OK | (ok ? MB_ICONINFORMATION : MB_ICONERROR));
        }
        exitCode = ok ? 0 : 1;
    } else if (HasArg(argc, argv, L"--uninstall")) {
        BOOL ok = Uninstall_Self();
        if (!silent) {
            MessageBoxW(NULL,
                        ok ? L"KeepScreen 已卸载，开机自启动已移除。"
                           : L"KeepScreen 卸载过程中出现错误。",
                        KEEPSCREEN_APP_NAME,
                        MB_OK | (ok ? MB_ICONINFORMATION : MB_ICONERROR));
        }
        exitCode = ok ? 0 : 1;
    } else if (HasArg(argc, argv, L"--autostart-on")) {
        exitCode = AutoStart_SetEnabled(TRUE) ? 0 : 1;
    } else if (HasArg(argc, argv, L"--autostart-off")) {
        exitCode = AutoStart_SetEnabled(FALSE) ? 0 : 1;
    }

    LocalFree(argv);
    return exitCode;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (g_wmTaskbarCreated != 0 && msg == g_wmTaskbarCreated) {
        Tray_OnTaskbarCreated(hwnd);
        return 0;
    }

    switch (msg) {
    case WM_CREATE:
        g_wmTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
        WTSRegisterSessionNotification(hwnd, NOTIFY_FOR_THIS_SESSION);
        SetTimer(hwnd, TIMER_KEEPALIVE, KEEPALIVE_CHECK_INTERVAL_MS, NULL);
        return 0;

    case WM_TIMER:
        if (wParam == TIMER_KEEPALIVE) {
            KeepAlive_Tick();
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
        }
        return 0;

    case WM_WTSSESSION_CHANGE:
        if (wParam == WTS_SESSION_LOCK) {
            KeepAlive_SetSessionLocked(TRUE);
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
        } else if (wParam == WTS_SESSION_UNLOCK) {
            KeepAlive_SetSessionLocked(FALSE);
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
        }
        return 0;

    case WM_TRAYICON:
        if (LOWORD(lParam) == WM_RBUTTONUP || LOWORD(lParam) == WM_CONTEXTMENU) {
            Tray_ShowMenu(hwnd);
        } else if (LOWORD(lParam) == WM_LBUTTONDBLCLK) {
            StatusWnd_Toggle();
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDM_SHOW_STATUS:
            StatusWnd_Show();
            break;
        case IDM_TOGGLE_PAUSE:
            KeepAlive_SetPaused(!KeepAlive_IsPaused());
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
            break;
        case IDM_INTERVAL_1:
            KeepAlive_SetIntervalMinutes(1);
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
            break;
        case IDM_INTERVAL_3:
            KeepAlive_SetIntervalMinutes(3);
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
            break;
        case IDM_INTERVAL_5:
            KeepAlive_SetIntervalMinutes(5);
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
            break;
        case IDM_INTERVAL_10:
            KeepAlive_SetIntervalMinutes(10);
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
            break;
        case IDM_INTERVAL_15:
            KeepAlive_SetIntervalMinutes(15);
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
            break;
        case IDM_INTERVAL_30:
            KeepAlive_SetIntervalMinutes(30);
            Tray_UpdateTooltip(hwnd);
            StatusWnd_Update();
            break;
        case IDM_INTERVAL_CUSTOM:
            IntervalDlg_Show(hwnd);
            break;
        case IDM_TOGGLE_AUTOSTART:
            AutoStart_SetEnabled(!AutoStart_IsEnabled());
            break;
        case IDM_EXIT:
            DestroyWindow(hwnd);
            break;
        }
        return 0;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_KEEPALIVE);
        WTSUnRegisterSessionNotification(hwnd);
        StatusWnd_Cleanup();
        Tray_Cleanup(hwnd);
        PostQuitMessage(0);
        return 0;

    default:
        if (msg == g_msgOpen) { StatusWnd_Show(); return 0; }
        if (msg == g_msgPause) { KeepAlive_SetPaused(!KeepAlive_IsPaused()); Tray_UpdateTooltip(hwnd); StatusWnd_Update(); return 0; }
        if (msg == g_msgInterval) { IntervalDlg_Show(hwnd); return 0; }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

int KeepScreen_Run(HINSTANCE hInstance, BOOL embedded) {
    g_embedded = embedded;

    int cliResult = HandleCliArgs();
    if (cliResult >= 0) {
        return cliResult;
    }

    HANDLE hMutex = CreateMutexW(NULL, TRUE, KEEPSCREEN_MUTEX_NAME);
    if (hMutex != NULL && GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(hMutex);
        return 0;
    }

    g_msgOpen = RegisterWindowMessageW(KEEPSCREEN_MSG_OPEN);
    g_msgPause = RegisterWindowMessageW(KEEPSCREEN_MSG_PAUSE);
    g_msgInterval = RegisterWindowMessageW(KEEPSCREEN_MSG_INTERVAL);
    KeepAlive_Init();

    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = KEEPSCREEN_WND_CLASS;

    if (!RegisterClassExW(&wc)) {
        if (hMutex) {
            CloseHandle(hMutex);
        }
        return 1;
    }

    /* Regular top-level hidden window (required for WTSRegisterSessionNotification & TaskbarCreated). */
    HWND hwnd = CreateWindowExW(0, KEEPSCREEN_WND_CLASS, KEEPSCREEN_APP_NAME,
                                WS_OVERLAPPEDWINDOW,
                                0, 0, 0, 0,
                                NULL, NULL, hInstance, NULL);
    if (!hwnd) {
        if (hMutex) {
            CloseHandle(hMutex);
        }
        return 1;
    }

    if (!g_embedded) Tray_Init(hwnd, hInstance);
    StatusWnd_Init(hInstance);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (hMutex) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
    }

    return (int)msg.wParam;
}
