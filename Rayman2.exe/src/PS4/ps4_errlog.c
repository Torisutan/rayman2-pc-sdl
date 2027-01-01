/*
 =======================================================================================
  Name        : ps4_errlog.c
  Description : Native PlayStation 4 logging and error state (OpenOrbis)

  Writes timestamped log lines to /data/rayman2/logs/rayman2.log (flushed per line)
  as well as stdout/stderr (visible over GoldHEN klog / UART). Early messages before the
  log file opens are buffered in memory and flushed once the log opens.
 =======================================================================================
 */
#if defined(PS4)

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "GAM/GAM_errlog.h"
#if defined(RAYMAN2_USER_FOLDER)
#include "GAM/GAM_userdir.h"
#endif
#include "PS4/ps4_platform.h"

#undef fopen

#if !defined(RAYMAN2_VERSION)
#define RAYMAN2_VERSION "ps4"
#endif

#define C_lEarlySize    16384
#define C_lMaxLogPath   512

static pthread_mutex_t gs_stLogLock;
static int             gs_bLogLockInited = 0;
static FILE           *gs_p_stLogFile = NULL;
static int             gs_bLogOpenTried = 0;
static char            gs_a_cEarly[C_lEarlySize];
static size_t          gs_ulEarlyLen = 0;
static char            gs_szLastError[512] = "";
static char            gs_szRenderer[128] = "GliGL3 (PS4 Piglet GLES)";

static void fn_vLockLog(void)
{
    if ( !gs_bLogLockInited )
    {
        pthread_mutex_init(&gs_stLogLock, NULL);
        gs_bLogLockInited = 1;
    }
    pthread_mutex_lock(&gs_stLogLock);
}

static void fn_vUnlockLog(void)
{
    if ( gs_bLogLockInited )
    {
        pthread_mutex_unlock(&gs_stLogLock);
    }
}

static void fn_vWriteRawLocked(const char *szText, size_t ulLen)
{
    if ( gs_p_stLogFile != NULL )
    {
        fwrite(szText, 1, ulLen, gs_p_stLogFile);
        fflush(gs_p_stLogFile);
    }
    else if ( !gs_bLogOpenTried && gs_ulEarlyLen + ulLen <= sizeof(gs_a_cEarly) )
    {
        memcpy(gs_a_cEarly + gs_ulEarlyLen, szText, ulLen);
        gs_ulEarlyLen += ulLen;
    }
}

static void fn_vLogFormatted(const char *szLevel, const char *szFmt, va_list stArgs)
{
    char     szMsg[1536];
    char     szLine[1792];
    uint64_t ullTicks = PS4_fn_ullGetTicksMs();
    int      iLen;

    vsnprintf(szMsg, sizeof(szMsg), szFmt, stArgs);
    iLen = snprintf(szLine, sizeof(szLine), "%5u.%03u %s: %s\n",
                    (unsigned)(ullTicks / 1000ULL),
                    (unsigned)(ullTicks % 1000ULL),
                    szLevel, szMsg);
    if ( iLen <= 0 )
    {
        return;
    }
    if ( (size_t)iLen >= sizeof(szLine) )
    {
        iLen = (int)sizeof(szLine) - 1;
        szLine[iLen - 1] = '\n';
    }

    fn_vLockLog();
    fputs(szLine, stderr);
    fflush(stderr);
    fn_vWriteRawLocked(szLine, (size_t)iLen);
    fn_vUnlockLog();
}

void PS4_fn_vLog(const char *szFmt, ...)
{
    va_list stArgs;
    va_start(stArgs, szFmt);
    fn_vLogFormatted("INFO", szFmt, stArgs);
    va_end(stArgs);
}

void PS4_fn_vLogError(const char *szFmt, ...)
{
    va_list stArgs;
    va_start(stArgs, szFmt);
    fn_vLogFormatted("ERROR", szFmt, stArgs);
    va_end(stArgs);
}

void PS4_fn_vSetLastError(const char *szFmt, ...)
{
    va_list stArgs;
    fn_vLockLog();
    va_start(stArgs, szFmt);
    vsnprintf(gs_szLastError, sizeof(gs_szLastError), szFmt, stArgs);
    va_end(stArgs);
    fn_vUnlockLog();
}

const char *PS4_fn_szGetLastError(void)
{
    return gs_szLastError;
}

void GAM_fn_vInitLog(void)
{
    PS4_fn_vLog("Rayman 2 PS4 (%s) initializing...", RAYMAN2_VERSION);
}

void GAM_fn_vOpenLog(void)
{
    char szLogDir[C_lMaxLogPath];
    char szLogPath[C_lMaxLogPath];

    fn_vLockLog();
    if ( gs_bLogOpenTried )
    {
        fn_vUnlockLog();
        return;
    }
    gs_bLogOpenTried = 1;
    fn_vUnlockLog();

#if defined(RAYMAN2_USER_FOLDER)
    snprintf(szLogDir, sizeof(szLogDir), "%s", GAM_fn_szGetUserFolder(GAM_C_lUserLog));
#else
    snprintf(szLogDir, sizeof(szLogDir), "/data/rayman2/logs");
#endif
    PS4_fn_bEnsureDirectoryRecursive(szLogDir);
    snprintf(szLogPath, sizeof(szLogPath), "%s/rayman2.log", szLogDir);

    fn_vLockLog();
    gs_p_stLogFile = fopen(szLogPath, "wb");
    if ( gs_p_stLogFile != NULL && gs_ulEarlyLen > 0 )
    {
        fwrite(gs_a_cEarly, 1, gs_ulEarlyLen, gs_p_stLogFile);
        fflush(gs_p_stLogFile);
        gs_ulEarlyLen = 0;
    }
    fn_vUnlockLog();

    if ( gs_p_stLogFile != NULL )
    {
        PS4_fn_vLog("Log file opened: %s", szLogPath);
    }
}

void GAM_fn_vLogFatalError(const char *szError)
{
    PS4_fn_vLogError("FATAL: %s", szError != NULL ? szError : "(null)");
}

void GAM_fn_vSetReport(int bOn, const char *szRenderer)
{
    (void)bOn;
    if ( szRenderer != NULL && szRenderer[0] != '\0' )
    {
        snprintf(gs_szRenderer, sizeof(gs_szRenderer), "%s", szRenderer);
    }
}

void GAM_fn_vOfferCrashReport(void)
{
    /* No desktop browser crash reporter on PS4 */
}

#endif /* PS4 */
