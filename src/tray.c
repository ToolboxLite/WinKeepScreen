#include "tray.h"
#include "resource.h"
#include "keepalive.h"
#include "autostart.h"
#include <shellapi.h>
#include <stdio.h>

static NOTIFYICONDATAW g_nid;
static BOOL g_trayAdded = FALSE;
static HICON g_hIcon = NULL;

static void BuildStatusText(WCHAR *buf, size_t cap, BOOL forMenu) {
    DWORD nudges = KeepAlive_GetNudgeCount();
    if (KeepAlive_IsPaused()) {
        _snwprintf(buf, cap - 1, L"KeepScreen - 已暂停 (微移 %lu 次)", (unsigned long)nudges);
    } else if (KeepAlive_IsScreenLocked()) {
        _snwprintf(buf, cap - 1, L"KeepScreen - 已锁屏 (不操作)");
    } else if (forMenu) {
        _snwprintf(buf, cap - 1, L"状态: 运行中 (已微移 %lu 次)", (unsigned long)nudges);
    } else {
        DWORD idleSec = KeepAlive_GetIdleTimeMs() / 1000U;
        _snwprintf(buf, cap - 1, L"KeepScreen - 运行中 (空闲 %lus | 微移 %lu 次)",
                   (unsigned long)idleSec, (unsigned long)nudges);
    }
    buf[cap - 1] = L'\0';
}

BOOL Tray_Init(HWND hwnd, HINSTANCE hInstance) {
    ZeroMemory(&g_nid, sizeof(g_nid));
    g_nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_nid.hWnd = hwnd;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;

    g_hIcon = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON),
                                IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
    if (g_hIcon == NULL) {
        g_hIcon = LoadIconW(NULL, IDI_APPLICATION);
    }
    g_nid.hIcon = g_hIcon;

    BuildStatusText(g_nid.szTip, sizeof(g_nid.szTip) / sizeof(g_nid.szTip[0]), FALSE);

    g_trayAdded = Shell_NotifyIconW(NIM_ADD, &g_nid);
    return g_trayAdded;
}

void Tray_Cleanup(HWND hwnd) {
    (void)hwnd;
    if (g_trayAdded) {
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        g_trayAdded = FALSE;
    }
}

void Tray_UpdateTooltip(HWND hwnd) {
    (void)hwnd;
    if (!g_trayAdded) {
        return;
    }
    BuildStatusText(g_nid.szTip, sizeof(g_nid.szTip) / sizeof(g_nid.szTip[0]), FALSE);
    g_nid.uFlags = NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}

void Tray_OnTaskbarCreated(HWND hwnd) {
    g_nid.hWnd = hwnd;
    g_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    BuildStatusText(g_nid.szTip, sizeof(g_nid.szTip) / sizeof(g_nid.szTip[0]), FALSE);
    g_trayAdded = Shell_NotifyIconW(NIM_ADD, &g_nid);
}

void Tray_ShowMenu(HWND hwnd) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) {
        return;
    }

    WCHAR statusLine[128] = {0};
    BuildStatusText(statusLine, sizeof(statusLine) / sizeof(statusLine[0]), TRUE);

    WCHAR lastNudgeLine[128] = {0};
    SYSTEMTIME st;
    if (KeepAlive_GetLastNudgeTime(&st)) {
        _snwprintf(lastNudgeLine, 127, L"上次微移: %02u:%02u:%02u",
                   st.wHour, st.wMinute, st.wSecond);
    } else {
        _snwprintf(lastNudgeLine, 127, L"上次微移: 暂无");
    }

    AppendMenuW(hMenu, MF_STRING | MF_GRAYED, IDM_STATUS, statusLine);
    AppendMenuW(hMenu, MF_STRING | MF_GRAYED, IDM_STATUS, lastNudgeLine);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, IDM_SHOW_STATUS, L"显示实时状态窗口");

    BOOL paused = KeepAlive_IsPaused();
    AppendMenuW(hMenu, MF_STRING, IDM_TOGGLE_PAUSE,
                paused ? L"恢复保持操作" : L"暂停保持操作");

    HMENU hIntervalMenu = CreatePopupMenu();
    if (hIntervalMenu) {
        DWORD curMin = KeepAlive_GetIntervalMinutes();
        static const struct { UINT id; DWORD min; LPCWSTR label; } presets[] = {
            { IDM_INTERVAL_1,  1,  L"1 分钟" },
            { IDM_INTERVAL_3,  3,  L"3 分钟" },
            { IDM_INTERVAL_5,  5,  L"5 分钟 (默认)" },
            { IDM_INTERVAL_10, 10, L"10 分钟" },
            { IDM_INTERVAL_15, 15, L"15 分钟" },
            { IDM_INTERVAL_30, 30, L"30 分钟" },
        };
        BOOL matchedPreset = FALSE;
        for (size_t i = 0; i < sizeof(presets) / sizeof(presets[0]); ++i) {
            BOOL checked = (curMin == presets[i].min);
            if (checked) {
                matchedPreset = TRUE;
            }
            AppendMenuW(hIntervalMenu, MF_STRING | (checked ? MF_CHECKED : MF_UNCHECKED),
                        presets[i].id, presets[i].label);
        }
        AppendMenuW(hIntervalMenu, MF_SEPARATOR, 0, NULL);
        WCHAR customLabel[64] = {0};
        if (!matchedPreset) {
            _snwprintf(customLabel, 63, L"自定义 (当前 %lu 分钟)...", (unsigned long)curMin);
        } else {
            _snwprintf(customLabel, 63, L"自定义...");
        }
        AppendMenuW(hIntervalMenu, MF_STRING | (!matchedPreset ? MF_CHECKED : MF_UNCHECKED),
                    IDM_INTERVAL_CUSTOM, customLabel);

        WCHAR subTitle[64] = {0};
        _snwprintf(subTitle, 63, L"设置微移间隔 (当前 %lu 分钟)", (unsigned long)curMin);
        AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hIntervalMenu, subTitle);
    }

    BOOL autoStart = AutoStart_IsEnabled();
    AppendMenuW(hMenu, MF_STRING | (autoStart ? MF_CHECKED : MF_UNCHECKED),
                IDM_TOGGLE_AUTOSTART, L"开机自启动");

    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, IDM_EXIT, L"退出");

    POINT pt;
    GetCursorPos(&pt);

    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
    PostMessageW(hwnd, WM_NULL, 0, 0);

    DestroyMenu(hMenu);
}
