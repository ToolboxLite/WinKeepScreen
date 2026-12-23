#ifndef KEEPALIVE_H
#define KEEPALIVE_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#define KEEPALIVE_DEFAULT_INTERVAL_MIN 5U
#define KEEPALIVE_MIN_INTERVAL_MIN     1U
#define KEEPALIVE_MAX_INTERVAL_MIN     1440U
#define KEEPALIVE_CHECK_INTERVAL_MS    (1U * 1000U)

void KeepAlive_Init(void);
void KeepAlive_SetSessionLocked(BOOL locked);
BOOL KeepAlive_IsScreenLocked(void);

void KeepAlive_SetPaused(BOOL paused);
BOOL KeepAlive_IsPaused(void);

DWORD KeepAlive_GetIntervalMinutes(void);
DWORD KeepAlive_GetIntervalMs(void);
BOOL KeepAlive_SetIntervalMinutes(DWORD minutes);

DWORD KeepAlive_GetIdleTimeMs(void);
DWORD KeepAlive_GetNudgeCount(void);
BOOL KeepAlive_GetLastNudgeTime(SYSTEMTIME *outTime);
void KeepAlive_Tick(void);

#endif /* KEEPALIVE_H */
