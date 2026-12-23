#include "status_wnd.h"
#include "keepalive.h"
#include "resource.h"
#include <stdio.h>

#define STATUS_WND_CLASS L"KeepScreenStatusWindowClass"

static HWND g_statusWnd = NULL;
static HWND g_lblState = NULL;
static HWND g_lblIdle = NULL;
static HWND g_lblNudge = NULL;
static HWND g_lblLast = NULL;
static HFONT g_hFont = NULL;
static HBRUSH g_hBgBrush = NULL;

static LRESULT CALLBACK StatusWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, RGB(255, 255, 255));
        SetTextColor(hdc, RGB(30, 30, 30));
        return (LRESULT)g_hBgBrush;
    }
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

static HWND CreateLabel(HWND parent, int x, int y, int w, int h) {
    HWND lbl = CreateWindowExW(0, L"STATIC", L"",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               x, y, w, h,
                               parent, NULL, GetModuleHandleW(NULL), NULL);
    if (lbl && g_hFont) {
        SendMessageW(lbl, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    }
    return lbl;
}

BOOL StatusWnd_Init(HINSTANCE hInstance) {
    g_hBgBrush = CreateSolidBrush(RGB(255, 255, 255));
    g_hFont = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                          L"Microsoft YaHei UI");

    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = StatusWndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = g_hBgBrush;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON),
                                 IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
    wc.lpszClassName = STATUS_WND_CLASS;

    if (!RegisterClassExW(&wc)) {
        return FALSE;
    }

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = {0, 0, 340, 150};
    AdjustWindowRectEx(&rc, style, FALSE, 0);

    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int posX = (screenW - winW) / 2;
    int posY = (screenH - winH) / 2;

    g_statusWnd = CreateWindowExW(0, STATUS_WND_CLASS, L"KeepScreen - 实时状态",
                                  style, posX, posY, winW, winH,
                                  NULL, NULL, hInstance, NULL);
    if (!g_statusWnd) {
        return FALSE;
    }

    g_lblState = CreateLabel(g_statusWnd, 20, 18, 300, 24);
    g_lblIdle  = CreateLabel(g_statusWnd, 20, 48, 300, 24);
    g_lblNudge = CreateLabel(g_statusWnd, 20, 78, 300, 24);
    g_lblLast  = CreateLabel(g_statusWnd, 20, 108, 300, 24);

    StatusWnd_Update();
    return TRUE;
}

void StatusWnd_Show(void) {
    if (!g_statusWnd) {
        return;
    }
    StatusWnd_Update();
    ShowWindow(g_statusWnd, SW_SHOWNORMAL);
    SetForegroundWindow(g_statusWnd);
}

void StatusWnd_Toggle(void) {
    if (!g_statusWnd) {
        return;
    }
    if (IsWindowVisible(g_statusWnd)) {
        ShowWindow(g_statusWnd, SW_HIDE);
    } else {
        StatusWnd_Show();
    }
}

void StatusWnd_Update(void) {
    if (!g_statusWnd || !IsWindowVisible(g_statusWnd)) {
        return;
    }

    WCHAR buf[128] = {0};

    if (KeepAlive_IsPaused()) {
        _snwprintf(buf, 127, L"当前状态：已暂停");
    } else if (KeepAlive_IsScreenLocked()) {
        _snwprintf(buf, 127, L"当前状态：已锁屏 (暂停操作)");
    } else {
        _snwprintf(buf, 127, L"当前状态：运行中");
    }
    SetWindowTextW(g_lblState, buf);

    DWORD idleSec = KeepAlive_GetIdleTimeMs() / 1000U;
    DWORD thresholdSec = KeepAlive_GetIntervalMs() / 1000U;
    if (idleSec >= thresholdSec) {
        _snwprintf(buf, 127, L"无操作计时：%lu 秒 (即将微移)", (unsigned long)idleSec);
    } else {
        DWORD remainSec = thresholdSec - idleSec;
        _snwprintf(buf, 127, L"无操作计时：%lu 秒 (剩余 %lu 秒微移)",
                   (unsigned long)idleSec, (unsigned long)remainSec);
    }
    SetWindowTextW(g_lblIdle, buf);

    _snwprintf(buf, 127, L"自动微移次数：%lu 次", (unsigned long)KeepAlive_GetNudgeCount());
    SetWindowTextW(g_lblNudge, buf);

    SYSTEMTIME st;
    if (KeepAlive_GetLastNudgeTime(&st)) {
        _snwprintf(buf, 127, L"上次微移时间：%02u:%02u:%02u",
                   st.wHour, st.wMinute, st.wSecond);
    } else {
        _snwprintf(buf, 127, L"上次微移时间：暂无");
    }
    SetWindowTextW(g_lblLast, buf);
}

void StatusWnd_Cleanup(void) {
    if (g_statusWnd) {
        DestroyWindow(g_statusWnd);
        g_statusWnd = NULL;
    }
    if (g_hFont) {
        DeleteObject(g_hFont);
        g_hFont = NULL;
    }
    if (g_hBgBrush) {
        DeleteObject(g_hBgBrush);
        g_hBgBrush = NULL;
    }
}

#define INTERVAL_DLG_CLASS L"KeepScreenIntervalDlgClass"
#define IDC_INTERVAL_EDIT  2001

static HWND g_intervalDlg = NULL;
static HWND g_intervalEdit = NULL;
static HWND g_intervalOwner = NULL;

static void ApplyCustomInterval(HWND hwnd) {
    WCHAR text[32] = {0};
    GetWindowTextW(g_intervalEdit, text, 31);
    int val = _wtoi(text);
    if (val < (int)KEEPALIVE_MIN_INTERVAL_MIN || val > (int)KEEPALIVE_MAX_INTERVAL_MIN) {
        MessageBoxW(hwnd, L"请输入 1 到 1440 之间的整数分钟数。",
                    L"KeepScreen", MB_OK | MB_ICONWARNING);
        SetFocus(g_intervalEdit);
        return;
    }
    KeepAlive_SetIntervalMinutes((DWORD)val);
    StatusWnd_Update();
    if (g_intervalOwner) {
        PostMessageW(g_intervalOwner, WM_TIMER, 1, 0);
    }
    DestroyWindow(hwnd);
}

static LRESULT CALLBACK IntervalDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, RGB(255, 255, 255));
        SetTextColor(hdc, RGB(30, 30, 30));
        return (LRESULT)g_hBgBrush;
    }
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            ApplyCustomInterval(hwnd);
            return 0;
        } else if (LOWORD(wParam) == IDCANCEL) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        g_intervalDlg = NULL;
        g_intervalEdit = NULL;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void IntervalDlg_Show(HWND owner) {
    g_intervalOwner = owner;
    if (g_intervalDlg && IsWindow(g_intervalDlg)) {
        ShowWindow(g_intervalDlg, SW_SHOWNORMAL);
        SetForegroundWindow(g_intervalDlg);
        return;
    }

    static BOOL classReg = FALSE;
    HINSTANCE hInst = GetModuleHandleW(NULL);
    if (!classReg) {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.lpfnWndProc = IntervalDlgProc;
        wc.hInstance = hInst;
        wc.hbrBackground = g_hBgBrush;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON),
                                     IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
        wc.lpszClassName = INTERVAL_DLG_CLASS;
        if (!RegisterClassExW(&wc)) {
            return;
        }
        classReg = TRUE;
    }

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    RECT rc = {0, 0, 290, 125};
    AdjustWindowRectEx(&rc, style, FALSE, 0);

    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;
    int posX = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int posY = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    g_intervalDlg = CreateWindowExW(WS_EX_TOPMOST, INTERVAL_DLG_CLASS, L"设置微移间隔",
                                    style, posX, posY, winW, winH,
                                    NULL, NULL, hInst, NULL);
    if (!g_intervalDlg) {
        return;
    }

    CreateLabel(g_intervalDlg, 20, 18, 250, 22);
    HWND lblPrompt = GetWindow(g_intervalDlg, GW_CHILD);
    SetWindowTextW(lblPrompt, L"无操作多少分钟后微移鼠标 (1-1440)：");

    WCHAR curText[16] = {0};
    _snwprintf(curText, 15, L"%lu", (unsigned long)KeepAlive_GetIntervalMinutes());
    g_intervalEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", curText,
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL,
                                     20, 46, 250, 26,
                                     g_intervalDlg, (HMENU)IDC_INTERVAL_EDIT, hInst, NULL);
    if (g_intervalEdit && g_hFont) {
        SendMessageW(g_intervalEdit, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    }

    HWND btnOk = CreateWindowExW(0, L"BUTTON", L"确定",
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                 98, 84, 80, 28,
                                 g_intervalDlg, (HMENU)IDOK, hInst, NULL);
    HWND btnCancel = CreateWindowExW(0, L"BUTTON", L"取消",
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                     190, 84, 80, 28,
                                     g_intervalDlg, (HMENU)IDCANCEL, hInst, NULL);
    if (g_hFont) {
        SendMessageW(btnOk, WM_SETFONT, (WPARAM)g_hFont, TRUE);
        SendMessageW(btnCancel, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    }

    ShowWindow(g_intervalDlg, SW_SHOWNORMAL);
    SetForegroundWindow(g_intervalDlg);
    SetFocus(g_intervalEdit);
    SendMessageW(g_intervalEdit, EM_SETSEL, 0, -1);
}
