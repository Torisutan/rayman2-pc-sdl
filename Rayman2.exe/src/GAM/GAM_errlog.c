/*
 =======================================================================================
  Name        : GAM_errlog.c
  Description : The game's log file (SDL builds, docs/PLAN.md "Startup errors")

  Every SDL log message goes to SDL's own output as before and is appended to
  rayman2-<date>-<time>.log in the user's log folder (GAM/GAM_userdir.c: Windows
  Documents\\UbiSoft\\Rayman 2\\logs, Linux $XDG_STATE_HOME/UbiSoft/Rayman 2/logs,
  RAYMAN2_USER_DIR/logs under a launcher; without a user folder the game folder's logs
  folder), flushed line by line
  so a crash loses nothing written. One file per run, the newest C_lNbKeptLogs kept.
  Messages before the file opens (the game folder is not known yet) wait in memory.
  A crash (a fatal signal on Linux, an unhandled exception on Windows) writes a line
  starting with C_szCrashMarker, the fault and its address, to the log and to stderr
  before the game ends as it would have: the launcher still sees the crash.
 =======================================================================================
 */
#ifdef USE_SDL

#include <SDL3/SDL.h>

#include <stdio.h>
#include <string.h>
#include <time.h>
#if defined(WIN32)
#include <windows.h>
#elif defined(LINUX)
#include <signal.h>
#include <unistd.h>
#endif /* WIN32 / LINUX */

#include "GAM/GAM_errlog.h"
#if defined(RAYMAN2_USER_FOLDER)
#include "GAM/GAM_userdir.h"
#endif /* RAYMAN2_USER_FOLDER */

#define C_lNbKeptLogs       5       /* user, 10.12.2026 */
#define C_lEarlySize        8192
#define C_lMaxLogPath       320
#define C_szLogFolder       "logs"
#define C_szLogPattern      "rayman2-*.log"
#define C_szCrashMarker     "CRASH: "

/* The crash handler would hide the sanitizer's own report */
#if defined(__SANITIZE_ADDRESS__)
#define GAM_M_NO_CRASH_HANDLER
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define GAM_M_NO_CRASH_HANDLER
#endif
#endif /* __SANITIZE_ADDRESS__ */

static SDL_LogOutputFunction gs_p_fn_vSDLOutput = NULL;
static void                 *gs_p_vSDLOutputData = NULL;
static SDL_IOStream         *gs_p_stLogFile = NULL;
static int                   gs_bLogOpenTried = 0;
static char                  gs_a_cEarly[C_lEarlySize];
static size_t                gs_ulEarlyLength = 0;

/*
 ----------------------------------------------------------------------------------------
  Description   : One line as SDL's output writes it, with the time since the start
 ----------------------------------------------------------------------------------------
 */
static const char *fn_szPriorityName(SDL_LogPriority ePriority)
{
    switch ( ePriority )
    {
        case SDL_LOG_PRIORITY_TRACE:    return "TRACE";
        case SDL_LOG_PRIORITY_VERBOSE:  return "VERBOSE";
        case SDL_LOG_PRIORITY_DEBUG:    return "DEBUG";
        case SDL_LOG_PRIORITY_INFO:     return "INFO";
        case SDL_LOG_PRIORITY_WARN:     return "WARN";
        case SDL_LOG_PRIORITY_ERROR:    return "ERROR";
        case SDL_LOG_PRIORITY_CRITICAL: return "CRITICAL";
        default:                        return "LOG";
    }
}

static void fn_vWriteLog(const char *szText, size_t ulLength)
{
    if ( gs_p_stLogFile != NULL )
    {
        SDL_WriteIO(gs_p_stLogFile, szText, ulLength);
        SDL_FlushIO(gs_p_stLogFile);
    }
    else if ( !gs_bLogOpenTried && gs_ulEarlyLength + ulLength <= sizeof(gs_a_cEarly) )
    {
        memcpy(gs_a_cEarly + gs_ulEarlyLength, szText, ulLength);
        gs_ulEarlyLength += ulLength;
    }
}

/* SDL calls it under its output lock: one message at a time */
static void SDLCALL fn_vLogOutput(void *p_vData, int iCategory, SDL_LogPriority ePriority, const char *szMessage)
{
    char   szLine[2048];
    char   szError[512];
    Uint64 ulTicks = SDL_GetTicks();
    int    iLength;

    (void)p_vData;
    /* the caller may read SDL's error again after logging it: the output keeps it */
    SDL_strlcpy(szError, SDL_GetError(), sizeof(szError));
    if ( gs_p_fn_vSDLOutput != NULL )
    {
        gs_p_fn_vSDLOutput(gs_p_vSDLOutputData, iCategory, ePriority, szMessage);
    }
    iLength = SDL_snprintf(szLine, sizeof(szLine), "%5u.%03u %s: %s\n", (unsigned)(ulTicks / 1000),
                           (unsigned)(ulTicks % 1000), fn_szPriorityName(ePriority), szMessage);
    if ( iLength >= 0 )
    {
        if ( iLength >= (int)sizeof(szLine) )
        {
            iLength = (int)sizeof(szLine) - 1;
            szLine[iLength - 1] = '\n';
        }
        fn_vWriteLog(szLine, (size_t)iLength);
    }
    if ( strcmp(szError, SDL_GetError()) != 0 )
    {
        SDL_SetError("%s", szError);
    }
}

/*
 ----------------------------------------------------------------------------------------
  Description   : The log output in place of SDL's, which it keeps calling (GAM_errlog.h)
 ----------------------------------------------------------------------------------------
 */
void GAM_fn_vInitLog(void)
{
    if ( gs_p_fn_vSDLOutput != NULL )
        return;
    SDL_GetLogOutputFunction(&gs_p_fn_vSDLOutput, &gs_p_vSDLOutputData);
    SDL_SetLogOutputFunction(fn_vLogOutput, NULL);
}

/*
 ----------------------------------------------------------------------------------------
  Description   : Old logs out, so that with the new one C_lNbKeptLogs stay. The names
                  hold the start time, so their order is their age.
 ----------------------------------------------------------------------------------------
 */
static int SDLCALL fn_iCompareNames(const void *p_vA, const void *p_vB)
{
    return strcmp(*(char *const *)p_vA, *(char *const *)p_vB);
}

static void fn_vRemoveOldLogs(const char *szFolder)
{
    char  szPath[C_lMaxLogPath];
    char **d_szNames;
    int   iNbNames = 0;
    int   i;

    d_szNames = SDL_GlobDirectory(szFolder, C_szLogPattern, 0, &iNbNames);
    if ( d_szNames == NULL )
        return;
    SDL_qsort(d_szNames, (size_t)iNbNames, sizeof(char *), fn_iCompareNames);
    for ( i = 0 ; i < iNbNames - (C_lNbKeptLogs - 1) ; i++ )
    {
        SDL_snprintf(szPath, sizeof(szPath), "%s/%s", szFolder, d_szNames[i]);
        SDL_RemovePath(szPath);
    }
    SDL_free(d_szNames);
}

#if !defined(GAM_M_NO_CRASH_HANDLER) && (defined(WIN32) || defined(LINUX))
/*
 ----------------------------------------------------------------------------------------
  Description   : The crash line, built without the C library (a signal handler may call
                  only async-signal-safe functions): text and hexadecimal numbers
 ----------------------------------------------------------------------------------------
 */
static size_t fn_ulAppendText(char *szLine, size_t ulLength, const char *szText)
{
    while ( *szText != 0 && ulLength < 255 )
    {
        szLine[ulLength++] = *szText++;
    }
    return ulLength;
}

static size_t fn_ulAppendHex(char *szLine, size_t ulLength, unsigned long long ullValue, int iNbDigits)
{
    static const char a_cDigit[] = "0123456789abcdef";
    int i;

    ulLength = fn_ulAppendText(szLine, ulLength, "0x");
    for ( i = iNbDigits - 1 ; i >= 0 && ulLength < 255 ; i-- )
    {
        szLine[ulLength++] = a_cDigit[(ullValue >> (i * 4)) & 0xF];
    }
    return ulLength;
}
#endif /* !GAM_M_NO_CRASH_HANDLER && (WIN32 || LINUX) */

#if defined(GAM_M_NO_CRASH_HANDLER)
static void fn_vInstallCrashHandler(void)
{
}
#elif defined(WIN32)
static HANDLE gs_hCrashFile = NULL;

/* After the line the exception goes on as without the filter (the system ends the game) */
static LONG WINAPI fn_lCrashFilter(EXCEPTION_POINTERS *p_stException)
{
    char   szLine[256];
    size_t ulLength = 0;
    DWORD  ulWritten;

    ulLength = fn_ulAppendText(szLine, ulLength, C_szCrashMarker "exception ");
    ulLength = fn_ulAppendHex(szLine, ulLength, p_stException->ExceptionRecord->ExceptionCode, 8);
    ulLength = fn_ulAppendText(szLine, ulLength, " at ");
    ulLength = fn_ulAppendHex(szLine, ulLength, (unsigned long long)(ULONG_PTR)p_stException->ExceptionRecord->ExceptionAddress,
                              (int)(sizeof(void *) * 2));
    if ( p_stException->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION
      && p_stException->ExceptionRecord->NumberParameters >= 2 )
    {
        ulLength = fn_ulAppendText(szLine, ulLength, p_stException->ExceptionRecord->ExceptionInformation[0] ? ", writing " : ", reading ");
        ulLength = fn_ulAppendHex(szLine, ulLength, (unsigned long long)p_stException->ExceptionRecord->ExceptionInformation[1],
                                  (int)(sizeof(void *) * 2));
    }
    /* the exe is loaded at a different address each run: the offset is what the map gives */
    ulLength = fn_ulAppendText(szLine, ulLength, ", exe at ");
    ulLength = fn_ulAppendHex(szLine, ulLength, (unsigned long long)(ULONG_PTR)GetModuleHandleA(NULL), (int)(sizeof(void *) * 2));
    ulLength = fn_ulAppendText(szLine, ulLength, "\n");
    if ( gs_hCrashFile != NULL )
    {
        WriteFile(gs_hCrashFile, szLine, (DWORD)ulLength, &ulWritten, NULL);
        FlushFileBuffers(gs_hCrashFile);
    }
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), szLine, (DWORD)ulLength, &ulWritten, NULL);
    return EXCEPTION_CONTINUE_SEARCH;
}

static void fn_vInstallCrashHandler(void)
{
    if ( gs_p_stLogFile != NULL )
    {
        gs_hCrashFile = (HANDLE)SDL_GetPointerProperty(SDL_GetIOProperties(gs_p_stLogFile),
                                                       SDL_PROP_IOSTREAM_WINDOWS_HANDLE_POINTER, NULL);
    }
    SetUnhandledExceptionFilter(fn_lCrashFilter);
}
#elif defined(LINUX)
#define C_lCrashStackSize   65536

static int  gs_iCrashFile = -1;
static char gs_a_cCrashStack[C_lCrashStackSize];   /* a stack overflow leaves none */

static const char *fn_szSignalName(int iSignal)
{
    switch ( iSignal )
    {
        case SIGSEGV: return "SIGSEGV";
        case SIGBUS:  return "SIGBUS";
        case SIGFPE:  return "SIGFPE";
        case SIGILL:  return "SIGILL";
        case SIGABRT: return "SIGABRT";
        default:      return "signal";
    }
}

/* SA_RESETHAND gave the signal its default action back: raised again, it ends the game
   with the signal's own code */
static void fn_vCrashHandler(int iSignal, siginfo_t *p_stInfo, void *p_vContext)
{
    char    szLine[256];
    size_t  ulLength = 0;
    ssize_t lIgnored;

    (void)p_vContext;
    ulLength = fn_ulAppendText(szLine, ulLength, C_szCrashMarker);
    ulLength = fn_ulAppendText(szLine, ulLength, fn_szSignalName(iSignal));
    ulLength = fn_ulAppendText(szLine, ulLength, " at ");
    ulLength = fn_ulAppendHex(szLine, ulLength, (unsigned long long)(unsigned long)p_stInfo->si_addr,
                              (int)(sizeof(void *) * 2));
    ulLength = fn_ulAppendText(szLine, ulLength, "\n");
    if ( gs_iCrashFile >= 0 )
    {
        lIgnored = write(gs_iCrashFile, szLine, ulLength);
    }
    lIgnored = write(2, szLine, ulLength);
    (void)lIgnored;
    raise(iSignal);
}

static void fn_vInstallCrashHandler(void)
{
    static const int a_iSignal[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT };
    struct sigaction stAction;
    stack_t          stStack;
    size_t           i;

    if ( gs_p_stLogFile != NULL )
    {
        gs_iCrashFile = (int)SDL_GetNumberProperty(SDL_GetIOProperties(gs_p_stLogFile),
                                                   SDL_PROP_IOSTREAM_FILE_DESCRIPTOR_NUMBER, -1);
    }
    stStack.ss_sp = gs_a_cCrashStack;
    stStack.ss_size = sizeof(gs_a_cCrashStack);
    stStack.ss_flags = 0;
    sigaltstack(&stStack, NULL);
    memset(&stAction, 0, sizeof(stAction));
    stAction.sa_sigaction = fn_vCrashHandler;
    stAction.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&stAction.sa_mask);
    for ( i = 0 ; i < sizeof(a_iSignal) / sizeof(a_iSignal[0]) ; i++ )
    {
        sigaction(a_iSignal[i], &stAction, NULL);
    }
}
#else
static void fn_vInstallCrashHandler(void)
{
}
#endif /* GAM_M_NO_CRASH_HANDLER / WIN32 / LINUX */

/*
 ----------------------------------------------------------------------------------------
  Description   : This run's log file, once the game folder is known (GAM_errlog.h)
 ----------------------------------------------------------------------------------------
 */
void GAM_fn_vOpenLog(void)
{
    char       szFolder[C_lMaxLogPath];
    char       szPath[C_lMaxLogPath + 32];
    char       szHead[256];
    time_t     xNow;
    struct tm *p_stNow;
    int        iLength;

    if ( gs_bLogOpenTried )
        return;
#if defined(RAYMAN2_USER_FOLDER)
    SDL_strlcpy(szFolder, GAM_fn_szGetUserFolder(GAM_C_lUserLog), sizeof(szFolder));
#else
    SDL_snprintf(szFolder, sizeof(szFolder), "./%s", C_szLogFolder);
#endif /* RAYMAN2_USER_FOLDER */
    xNow = time(NULL);
    p_stNow = localtime(&xNow);
    if ( SDL_CreateDirectory(szFolder) && p_stNow != NULL )
    {
        fn_vRemoveOldLogs(szFolder);
        iLength = SDL_snprintf(szPath, sizeof(szPath), "%s/rayman2-", szFolder);
        strftime(szPath + iLength, sizeof(szPath) - (size_t)iLength, "%Y%m%d-%H%M%S.log", p_stNow);
        gs_p_stLogFile = SDL_IOFromFile(szPath, "ab");
    }
    gs_bLogOpenTried = 1;
    fn_vInstallCrashHandler();
    if ( gs_p_stLogFile == NULL )
    {
        SDL_Log("No log file in %s: %s", szFolder, SDL_GetError());
        return;
    }
    iLength = SDL_snprintf(szHead, sizeof(szHead), "Rayman 2 (rayman2-pc-sdl), %s, %d-bit, ",
                           SDL_GetPlatform(), (int)(sizeof(void *) * 8));
    if ( iLength > 0 && iLength < (int)sizeof(szHead) )
    {
        iLength += (int)strftime(szHead + iLength, sizeof(szHead) - (size_t)iLength, "%Y-%m-%d %H:%M:%S\n", p_stNow);
        fn_vWriteLog(szHead, (size_t)iLength);
    }
    fn_vWriteLog(gs_a_cEarly, gs_ulEarlyLength);
    gs_ulEarlyLength = 0;
}

#endif /* USE_SDL */
