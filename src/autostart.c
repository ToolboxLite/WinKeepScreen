#include "autostart.h"
#include <shlobj.h>
#include <stdio.h>

static LPCWSTR REG_RUN_PATH = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

BOOL AutoStart_IsEnabled(void) {
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_RUN_PATH, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return FALSE;
    }

    WCHAR value[MAX_PATH * 2] = {0};
    DWORD size = sizeof(value);
    DWORD type = 0;
    LONG res = RegQueryValueExW(hKey, KEEPSCREEN_APP_NAME, NULL, &type, (LPBYTE)value, &size);
    RegCloseKey(hKey);

    return (res == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && value[0] != L'\0');
}

BOOL AutoStart_SetEnabledForPath(BOOL enable, LPCWSTR exePath) {
    HKEY hKey = NULL;
    LONG res = RegOpenKeyExW(HKEY_CURRENT_USER, REG_RUN_PATH, 0, KEY_SET_VALUE, &hKey);
    if (res != ERROR_SUCCESS) {
        return FALSE;
    }

    if (enable) {
        if (!exePath || exePath[0] == L'\0') {
            RegCloseKey(hKey);
            return FALSE;
        }
        WCHAR quotedPath[MAX_PATH + 4] = {0};
        _snwprintf(quotedPath, MAX_PATH + 3, L"\"%ls\"", exePath);
        DWORD bytes = (DWORD)((wcslen(quotedPath) + 1) * sizeof(WCHAR));
        res = RegSetValueExW(hKey, KEEPSCREEN_APP_NAME, 0, REG_SZ, (const BYTE *)quotedPath, bytes);
    } else {
        res = RegDeleteValueW(hKey, KEEPSCREEN_APP_NAME);
        if (res == ERROR_FILE_NOT_FOUND) {
            res = ERROR_SUCCESS;
        }
    }

    RegCloseKey(hKey);
    return (res == ERROR_SUCCESS);
}

BOOL AutoStart_SetEnabled(BOOL enable) {
    if (!enable) {
        return AutoStart_SetEnabledForPath(FALSE, NULL);
    }

    WCHAR exePath[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameW(NULL, exePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return FALSE;
    }
    return AutoStart_SetEnabledForPath(TRUE, exePath);
}

static void StopRunningInstance(void) {
    HWND hExisting = FindWindowW(KEEPSCREEN_WND_CLASS, NULL);
    if (hExisting != NULL) {
        PostMessageW(hExisting, WM_CLOSE, 0, 0);
        for (int i = 0; i < 20; ++i) {
            if (FindWindowW(KEEPSCREEN_WND_CLASS, NULL) == NULL) {
                break;
            }
            Sleep(100);
        }
    }
}

static BOOL GetInstallPaths(WCHAR *dirBuf, size_t dirCap, WCHAR *exeBuf, size_t exeCap) {
    WCHAR localAppData[MAX_PATH] = {0};
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, localAppData))) {
        return FALSE;
    }

    _snwprintf(dirBuf, dirCap - 1, L"%ls\\KeepScreen", localAppData);
    dirBuf[dirCap - 1] = L'\0';
    _snwprintf(exeBuf, exeCap - 1, L"%ls\\KeepScreen.exe", dirBuf);
    exeBuf[exeCap - 1] = L'\0';
    return TRUE;
}

BOOL Install_Self(BOOL launchAfter) {
    WCHAR installDir[MAX_PATH] = {0};
    WCHAR targetExe[MAX_PATH] = {0};
    if (!GetInstallPaths(installDir, MAX_PATH, targetExe, MAX_PATH)) {
        return FALSE;
    }

    WCHAR currentExe[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameW(NULL, currentExe, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return FALSE;
    }

    StopRunningInstance();

    if (!CreateDirectoryW(installDir, NULL)) {
        if (GetLastError() != ERROR_ALREADY_EXISTS) {
            return FALSE;
        }
    }

    if (_wcsicmp(currentExe, targetExe) != 0) {
        if (!CopyFileW(currentExe, targetExe, FALSE)) {
            return FALSE;
        }
    }

    if (!AutoStart_SetEnabledForPath(TRUE, targetExe)) {
        return FALSE;
    }

    if (launchAfter) {
        STARTUPINFOW si;
        PROCESS_INFORMATION pi;
        ZeroMemory(&si, sizeof(si));
        ZeroMemory(&pi, sizeof(pi));
        si.cb = sizeof(si);

        WCHAR cmdLine[MAX_PATH + 4] = {0};
        _snwprintf(cmdLine, MAX_PATH + 3, L"\"%ls\"", targetExe);

        if (CreateProcessW(targetExe, cmdLine, NULL, NULL, FALSE, 0, NULL, installDir, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
    }

    return TRUE;
}

BOOL Uninstall_Self(void) {
    WCHAR installDir[MAX_PATH] = {0};
    WCHAR targetExe[MAX_PATH] = {0};
    if (!GetInstallPaths(installDir, MAX_PATH, targetExe, MAX_PATH)) {
        return FALSE;
    }

    StopRunningInstance();
    AutoStart_SetEnabledForPath(FALSE, NULL);

    WCHAR currentExe[MAX_PATH] = {0};
    GetModuleFileNameW(NULL, currentExe, MAX_PATH);

    if (_wcsicmp(currentExe, targetExe) == 0) {
        /* Running from the installed executable itself: schedule deletion after exit. */
        WCHAR cmd[MAX_PATH * 3] = {0};
        _snwprintf(cmd, (MAX_PATH * 3) - 1,
                   L"cmd.exe /c ping 127.0.0.1 -n 2 > nul & del /f /q \"%ls\" & rmdir \"%ls\"",
                   targetExe, installDir);

        STARTUPINFOW si;
        PROCESS_INFORMATION pi;
        ZeroMemory(&si, sizeof(si));
        ZeroMemory(&pi, sizeof(pi));
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;

        if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
    } else {
        DeleteFileW(targetExe);
        RemoveDirectoryW(installDir);
    }

    return TRUE;
}
