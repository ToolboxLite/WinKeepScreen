#include "keepalive.h"
#include <stdio.h>
#include <stdlib.h>
#include <shlobj.h>

/* The interval is stored in %APPDATA%\WinToolboxLite\keepscreen\settings.ini (see AGENTS.md).
 * Older builds kept it in the registry; that value is moved into the file once and removed. */
static LPCWSTR REG_SETTINGS_PATH = L"Software\\KeepScreen";
static LPCWSTR REG_INTERVAL_VALUE = L"IntervalMinutes";
#define SETTINGS_SECTION L"settings"
#define SETTINGS_KEY     L"IntervalMinutes"

static volatile BOOL g_sessionLocked = FALSE;
static BOOL g_paused = FALSE;
static DWORD g_intervalMinutes = KEEPALIVE_DEFAULT_INTERVAL_MIN;
static DWORD g_nudgeCount = 0;
static BOOL g_hasNudged = FALSE;
static SYSTEMTIME g_lastNudgeTime;

static BOOL SettingsPath(WCHAR *out, size_t cap) {
    WCHAR appData[MAX_PATH], root[MAX_PATH], dir[MAX_PATH];
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_APPDATA | CSIDL_FLAG_CREATE, NULL, 0, appData))) {
        return FALSE;
    }
    _snwprintf(root, MAX_PATH - 1, L"%ls\\WinToolboxLite", appData);
    root[MAX_PATH - 1] = L'\0';
    _snwprintf(dir, MAX_PATH - 1, L"%ls\\keepscreen", root);
    dir[MAX_PATH - 1] = L'\0';
    CreateDirectoryW(root, NULL);
    CreateDirectoryW(dir, NULL);
    _snwprintf(out, cap - 1, L"%ls\\settings.ini", dir);
    out[cap - 1] = L'\0';
    return TRUE;
}

static BOOL IsValidInterval(DWORD minutes) {
    return minutes >= KEEPALIVE_MIN_INTERVAL_MIN && minutes <= KEEPALIVE_MAX_INTERVAL_MIN;
}

/* Returns the interval from the old registry location, or 0 when there is none. */
static DWORD ReadOldRegistryInterval(void) {
    HKEY hKey = NULL;
    DWORD val = 0, size = sizeof(val), type = 0;
    LONG res;

    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_SETTINGS_PATH, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return 0;
    }
    res = RegQueryValueExW(hKey, REG_INTERVAL_VALUE, NULL, &type, (LPBYTE)&val, &size);
    RegCloseKey(hKey);
    return (res == ERROR_SUCCESS && type == REG_DWORD && IsValidInterval(val)) ? val : 0;
}

static void RemoveOldRegistryInterval(void) {
    RegDeleteKeyValueW(HKEY_CURRENT_USER, REG_SETTINGS_PATH, REG_INTERVAL_VALUE);
}

static BOOL SaveInterval(DWORD minutes) {
    WCHAR path[MAX_PATH], num[16];
    if (!SettingsPath(path, MAX_PATH)) {
        return FALSE;
    }
    _snwprintf(num, 15, L"%lu", (unsigned long)minutes);
    num[15] = L'\0';
    return WritePrivateProfileStringW(SETTINGS_SECTION, SETTINGS_KEY, num, path);
}

static DWORD LoadInterval(void) {
    WCHAR path[MAX_PATH];
    DWORD minutes;

    if (!SettingsPath(path, MAX_PATH)) {
        return KEEPALIVE_DEFAULT_INTERVAL_MIN;
    }
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) {
        /* First run with the file layout: move the registry value over, then drop it. */
        DWORD old = ReadOldRegistryInterval();
        SaveInterval(old ? old : KEEPALIVE_DEFAULT_INTERVAL_MIN);
        if (old) {
            RemoveOldRegistryInterval();
        }
    }
    minutes = GetPrivateProfileIntW(SETTINGS_SECTION, SETTINGS_KEY, KEEPALIVE_DEFAULT_INTERVAL_MIN, path);
    return IsValidInterval(minutes) ? minutes : KEEPALIVE_DEFAULT_INTERVAL_MIN;
}

void KeepAlive_Init(void) {
    srand((unsigned int)(GetTickCount() ^ GetCurrentProcessId()));
    g_sessionLocked = FALSE;
    g_paused = FALSE;
    g_intervalMinutes = LoadInterval();
    g_nudgeCount = 0;
    g_hasNudged = FALSE;
    ZeroMemory(&g_lastNudgeTime, sizeof(g_lastNudgeTime));
}

void KeepAlive_SetSessionLocked(BOOL locked) {
    g_sessionLocked = locked;
}

BOOL KeepAlive_IsScreenLocked(void) {
    if (g_sessionLocked) {
        return TRUE;
    }

    /* Defense-in-depth: verify the active input desktop is the user's Default desktop. */
    HDESK hDesk = OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS);
    if (hDesk == NULL) {
        /* When locked (Winlogon desktop) or UAC prompt is active, access is denied. */
        return TRUE;
    }

    WCHAR deskName[64] = {0};
    BOOL isDefault = FALSE;
    if (GetUserObjectInformationW(hDesk, UOI_NAME, deskName, sizeof(deskName), NULL)) {
        if (_wcsicmp(deskName, L"Default") == 0) {
            isDefault = TRUE;
        }
    }
    CloseDesktop(hDesk);

    return !isDefault;
}

void KeepAlive_SetPaused(BOOL paused) {
    g_paused = paused;
}

BOOL KeepAlive_IsPaused(void) {
    return g_paused;
}

DWORD KeepAlive_GetIntervalMinutes(void) {
    return g_intervalMinutes;
}

DWORD KeepAlive_GetIntervalMs(void) {
    return g_intervalMinutes * 60U * 1000U;
}

BOOL KeepAlive_SetIntervalMinutes(DWORD minutes) {
    if (minutes < KEEPALIVE_MIN_INTERVAL_MIN || minutes > KEEPALIVE_MAX_INTERVAL_MIN) {
        return FALSE;
    }
    g_intervalMinutes = minutes;
    SaveInterval(minutes);
    return TRUE;
}

DWORD KeepAlive_GetIdleTimeMs(void) {
    LASTINPUTINFO lii;
    lii.cbSize = sizeof(LASTINPUTINFO);
    if (!GetLastInputInfo(&lii)) {
        return 0;
    }
    return (DWORD)(GetTickCount() - lii.dwTime);
}

DWORD KeepAlive_GetNudgeCount(void) {
    return g_nudgeCount;
}

BOOL KeepAlive_GetLastNudgeTime(SYSTEMTIME *outTime) {
    if (!g_hasNudged || !outTime) {
        return FALSE;
    }
    *outTime = g_lastNudgeTime;
    return TRUE;
}

static void NudgeMouseRandomly(void) {
    int dx = 0;
    int dy = 0;

    /* Pick a small random offset in [-3, 3] pixels, non-zero. */
    while (dx == 0 && dy == 0) {
        dx = (rand() % 7) - 3;
        dy = (rand() % 7) - 3;
    }

    INPUT input;
    ZeroMemory(&input, sizeof(input));
    input.type = INPUT_MOUSE;
    input.mi.dx = (LONG)dx;
    input.mi.dy = (LONG)dy;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;

    if (SendInput(1, &input, sizeof(INPUT)) > 0) {
        g_nudgeCount++;
        GetLocalTime(&g_lastNudgeTime);
        g_hasNudged = TRUE;
    }
}

void KeepAlive_Tick(void) {
    if (g_paused) {
        return;
    }

    if (KeepAlive_IsScreenLocked()) {
        return;
    }

    DWORD idleMs = KeepAlive_GetIdleTimeMs();
    if (idleMs >= KeepAlive_GetIntervalMs()) {
        NudgeMouseRandomly();
    }
}
