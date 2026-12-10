#include "GAM/GAM_pc.h"
#if defined(USE_SDL) || (defined(_MSC_VER) && _MSC_VER >= 1200)
/* the power broadcast codes are in winuser.h after MSVC 5.0; the SDL builds have no
   power handler */
#else /* USE_SDL || _MSC_VER >= 1200 */
#include <pbt.h>
#endif /* USE_SDL || _MSC_VER >= 1200 */
#include "GAM/GAM_globals.h"
#include "GAM/GAM_types.h"
#include "GLI/misc_trivial.h"
#include "GLI/Camera.h"
#include "POS/POS_types.h"
#include "MTH/MTH3D.h"
#include "ERM/CpaError.h"
#include "SND/SND.h"

void __cdecl MMG_fn_vInit(int bInitMMG);

#  define GAM_PC_SZ_WNDCLASS  "Rayman2"
#  define GAM_PC_SZ_WNDTITLE  "Rayman II"

#include "MMG/MMG_globals.h"

#include "GLI/Init_Gli.h"

#include "GLI/GLD.h"

#include "GLI/Init_Gli_helpers.h"

#ifndef USE_SDL
__declspec(dllimport) DWORD WINAPI timeGetTime(void);
#pragma comment(lib, "winmm.lib")
#endif

#ifdef WIN32
#include <io.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app/regress.h"

/* 0x0049f07c */
HINSTANCE GAM_PC_g_hInstance = (HINSTANCE)-1;

/* USE_SDL: the window, message loop, engine thread, events and focus handling of this file
   (the blocks fenced #ifndef USE_SDL) are in GAM/sdl_main.c; the engine code stays shared */

#ifndef USE_SDL
/* 0x004e0d80 */
static HANDLE GAM_PC_g_hSemDraw, GAM_PC_g_hEventMsgBox, GAM_PC_g_hEventExeFrame,
              GAM_PC_g_hEventExit, GAM_PC_g_hEventIsDead, GAM_PC_g_hEventIsPaused;

/* 0x0049f0a8 */
static const char GAM_PC_g_szPauseTitle[]   = "Rayman2 - pause";
static const char GAM_PC_g_szRestoreTitle[] = "Rayman2 - restoring data... please wait";
#define GAM_PC_SZ_PAUSE_TITLE    GAM_PC_g_szPauseTitle
#define GAM_PC_SZ_RESTORE_TITLE  GAM_PC_g_szRestoreTitle
#endif /* USE_SDL */

/* 0x0049F084 */
HANDLE GAM_PC_g_hEngineThread = INVALID_HANDLE_VALUE;

/* 0x004e0ec8 */
HANDLE GAM_PC_g_hEngineEventExeFrame, GAM_PC_g_hEngineEventExit,
       GAM_PC_g_hEngineEventIsDead, GAM_PC_g_hEngineEventIsPaused;

static unsigned long GAM_PC_g_ulDisplayWidth, GAM_PC_g_ulDisplayHeight;

static unsigned long GAM_PC_g_ulHwndGoneFlag;   /* 0x004A6AA8 */

#ifndef USE_SDL
static unsigned long GAM_PC_g_ulPauseFlag = 1;
static unsigned long GAM_PC_g_ulPausePending = 1;

static unsigned long GAM_PC_g_ulPauseFlagMirror;
static unsigned long GAM_PC_g_ulDebounce2s;
static unsigned long GAM_PC_g_ulDebounce30s;

/* 0x004A6AAC */
static unsigned long GAM_PC_g_ulNoPauseThisTime;

/* 0x0049F0E4 */
static unsigned long GAM_PC_g_ulPendingCompan = 1;
#endif /* USE_SDL */

static unsigned long GAM_PC_g_bDisplayFullScreen;

static GLI_tdstSpecificAttributesFor3D g_Attributes3D;   /* 0x004E0EB0 */
static GLD_tdhViewport                 g_hViewport;      /* 0x004E0EB8 */
static GLD_tdhDevice                   g_hDeviceHandle;  /* 0x004E0EA4 */

#ifndef USE_SDL
#include "GLI/ui_state.h"

#include "SND/sound3D.h"

/* 0x004A6A98 */
static int GAM_PC_g_bDesktopNot16Bpp;
#endif /* USE_SDL */

/* 0x401340 */
static void fn_vEmptyFunction(void) { }
#include "GAM/GameEng.h"
void __cdecl fn_vEngineReadInput(void);

/* 0x0049F374 */
void (__cdecl *p_fn_vReadInput)(void)          = fn_vEngineReadInput;
/* 0x0049F378 */
void (__cdecl *p_fn_vNetEngine)(void)          = fn_vEmptyFunction;
/* 0x0049F37C */
void (__cdecl *p_fn_vEngine)(void)             = fn_vEmptyFunction;
/* 0x0049F380 */
void (*p_fn_vDisplayAll)()                     = fn_vEmptyFunction;

#ifndef USE_SDL
/* 0x004E0ED8 */
static void *GAM_PC_g_a4_pfnEngineCallback[4];
#endif /* USE_SDL */

#ifndef USE_SDL
/* 0x00401540 */
DWORD WINAPI GAM_PC_fn_ulEngineThreadProc(LPVOID lpParameter)
{
    (void)lpParameter;
    fn_uiEngineMainLoop();
    return 0;
}
#endif /* USE_SDL */

#ifndef USE_SDL
/* 0x004A6AAC */
typedef struct GAM_PC_tdstMessageBoxRequest_
{
    LPCSTR szText;
    LPCSTR szTitle;
    UINT   uiStyle;
    int    iResult;
} GAM_PC_tdstMessageBoxRequest;

#include "IPT/IPT_Main.h"
extern void __cdecl IPT_PC_fn_vDesactivateAllEntryElements(void);
#endif /* USE_SDL */

#include "GLD/Specif/DevVpt.h"

#include "GLD/GLD_Pub.h"
#include "PRF.h"
#include "GAM/GAM_errlog.h"

#ifndef USE_SDL
/* the x86 import slots of the C runtime (none on Windows x64) */
#if defined(WIN32) && !defined(WIN64)
extern int   (__cdecl *_imp__access)(const char *pszPath, int iMode);
extern FILE *(__cdecl *_imp__fopen)(const char *pszPath, const char *pszMode);
extern int   (__cdecl *_imp__fprintf)(FILE *pFile, const char *pszFmt, ...);
extern int   (__cdecl *_imp__fclose)(FILE *pFile);
#define _access (*_imp__access)
#define fopen   (*_imp__fopen)
#define fprintf (*_imp__fprintf)
#define fclose  (*_imp__fclose)
#endif

unsigned long GAM_PC_g_ulMainThreadId;   /* 0x004A6A94 */
#endif /* USE_SDL */
#include "MMG/CpaMmg.h"
/* 0x0049F01C */
static unsigned char GAM_PC_gs_ucErmChannelIdB = 0xFF;

void fn_vInitEngineWhenInitApplication(void)
{

    if (g_ucErmModuleId == C_ucModuleNotInitialized)
        g_ucErmModuleId = Erm_fn_ucInitErrMsg();
    if (g_ucMmgModuleId == C_ucModuleNotInitialized)
        g_ucMmgModuleId = Erm_fn_ucInitErrMsg();

    /* 0x004433c0 */
    Mmg_fn_vFirstInitMmgModule(10);

    /* 0x0042daa0 */
    GMT_fn_vInitFor3DOS();

    if (GAM_PC_gs_ucErmChannelIdB == C_ucModuleNotInitialized)
        GAM_PC_gs_ucErmChannelIdB = Erm_fn_ucInitErrMsg();

    GAM_PC_fn_vInitEngineModules();
}
void GAM_PC_fn_vClearAndFlipDevice(void)
{

    GLD_bClearDevice(g_hDeviceHandle);
    GLD_bFlipDeviceWithSynchro(g_hDeviceHandle, C_NoSynchro);
}

#ifndef USE_SDL
/* 0x00401080 */
void GAM_PC_fn_vOpenEngineEventsForwarder(void)
{
    GAM_PC_fn_vOpenEngineEvents();
}
#endif /* USE_SDL */

#ifndef USE_SDL
/* 0x00401090 */
void GAM_PC_fn_vEngineThreadExit(void)
{
    GAM_PC_fn_vPostWindowCmd(0x20);
    SetEvent(GAM_PC_g_hEngineEventIsDead);
    Sleep(INFINITE);
}

void GAM_PC_fn_vChooseTheGoodInit(void)
{
    GAM_PC_g_ulPendingCompan = 1;

    /* 0x00403290 */
    GAM_PC_g_a4_pfnEngineCallback[1] = (void *)SND_PrintUsedStaticMemory;
    GAM_PC_g_a4_pfnEngineCallback[0] = (void *)SND_PrintUsedStaticMemory;
    GAM_PC_g_a4_pfnEngineCallback[3] = (void *)SND_PrintUsedStaticMemory;
    GAM_PC_g_a4_pfnEngineCallback[2] = (void *)SND_PrintUsedStaticMemory;

    GAM_PC_g_ulDebounce30s = timeGetTime();

    PRF_fn_vStartChrono(PRF_C_ulFctLoad, PRF_C_pvMisc);
    GAM_fn_vChooseTheGoodInit();                     /* 0x00404700 */
    PRF_fn_vStopChrono(PRF_C_ulFctLoad, PRF_C_pvMisc);

    GAM_PC_g_ulPendingCompan = 0;
}
#endif /* USE_SDL */

/* 0x004010F0 */
void GAM_PC_fn_vChooseTheGoodDesInit(void)
{
    PRF_fn_vStartChrono(PRF_C_ulFctLoad, PRF_C_pvRest);
    fn_vChooseTheGoodDesInit();
    PRF_fn_vStopChrono(PRF_C_ulFctLoad, PRF_C_pvRest);
}

#ifndef USE_SDL
/* 0x004046C0 */
int GAM_PC_fn_bExitEventOrEndOfGame(void)
{

    if (WaitForSingleObject(GAM_PC_g_hEngineEventExit, 0) == WAIT_OBJECT_0)
    {
        return 1;
    }
    return GAM_fn_bIsStoppingProgram() & 0xFF;
}

/* 0x00404BF0 */
int GAM_PC_fn_bExitEventOrEndOfOneStep(void)
{

    if (WaitForSingleObject(GAM_PC_g_hEngineEventExit, 0) == WAIT_OBJECT_0)
    {
        /* 0x00404BF0 */
        fn_vChangeEngineMode(E_EM_ModeStoppingProgram);
        return 1;
    }
    return GAM_fn_bIsDesInitMode() & 0xFF;
}
#else
void GAM_PC_fn_vOpenEngineEventsForwarder(void);
void GAM_PC_fn_vOneTrameWithPauseHandshake(void);
#endif /* USE_SDL */

void fn_vOneTrame(void);

#ifndef USE_SDL
/* 0x00401310 */
void GAM_PC_fn_vOneTrameWithPauseHandshake(void)
{

    g_stEngineStructure.hGLDDevice   = fn_hGetGLDDevice(0);
    g_stEngineStructure.hGLDViewport = fn_hGetGLDViewport(0);
    g_stEngineStructure.hDrawSem     = fn_hGetDrawSemaphore();

    if (GAM_PC_fn_bAreBothEventsIdle() != 0)
    {
        SetEvent(GAM_PC_g_hEngineEventIsPaused);
        fn_vSetEngineInPaused();
        GAM_PC_fn_vWaitForEitherEngineEvent();
        fn_vResetEngineFromPaused();
        ResetEvent(GAM_PC_g_hEngineEventIsPaused);
    }
#if defined(RAYMAN2_REGRESS) && !defined(RAYMAN2_HIGH_FRAMERATE)
    REGRESS_fn_vBeforeFrame();   /* with the fixed step: before each step (fn_vOneTrame) */
#endif /* RAYMAN2_REGRESS && !RAYMAN2_HIGH_FRAMERATE */
    fn_vOneTrame();             /* 0x004049E0 */
}
#endif /* USE_SDL */

/* 0x401540 */
unsigned int fn_uiEngineMainLoop(void)
{

    GLI_fn_vNonOptimizedWindowedMode();        /* 0x422040 */
    GAM_PC_fn_vOpenEngineEventsForwarder();    /* 0x401080 */
    if (GAM_PC_fn_bExitEventOrEndOfGame() == 0)
    {
        do
        {
            GAM_PC_fn_vChooseTheGoodInit();    /* 0x4010b0 */
            GLI_fn_vOptimizedWindowedMode();   /* 0x422030 */
            if (GAM_PC_fn_bExitEventOrEndOfOneStep() == 0)
            {
                do
                {
                    GAM_PC_fn_vOneTrameWithPauseHandshake();
                } while (GAM_PC_fn_bExitEventOrEndOfOneStep() == 0);
            }
            GLI_fn_vNonOptimizedWindowedMode(); /* 0x422040 */
            GAM_PC_fn_vChooseTheGoodDesInit();
        } while (GAM_PC_fn_bExitEventOrEndOfGame() == 0);
    }
    GAM_PC_fn_vEngineThreadExit();             /* 0x401090 */

}

#ifndef USE_SDL
/* 0x004A6A90 */
void GAM_PC_fn_vOpenEngineEvents(void)
{
    GAM_PC_g_hEngineEventExeFrame = OpenEventA(EVENT_ALL_ACCESS, TRUE, "EXEFRAMEEVT");
    GAM_PC_g_hEngineEventExit     = OpenEventA(EVENT_ALL_ACCESS, TRUE, "EXITEVT");
    GAM_PC_g_hEngineEventIsDead   = OpenEventA(EVENT_ALL_ACCESS, TRUE, "ISDEADEVT");
    GAM_PC_g_hEngineEventIsPaused = OpenEventA(EVENT_ALL_ACCESS, TRUE, "ISPAUSEDEVT");
    GAM_g_ulQuitFlag = 1;   /* 0x004A6A90 */

}
#endif /* USE_SDL */

unsigned long GAM_PC_fn_ulGetQuitFlag(void)
{
    return GAM_g_ulQuitFlag;
}

#ifndef USE_SDL
/* 0x004012D0 */
int __cdecl GAM_PC_fn_bAreBothEventsIdle(void)
{
    HANDLE h[2];
    h[0] = GAM_PC_g_hEngineEventExeFrame;
    h[1] = GAM_PC_g_hEngineEventExit;
    return WaitForMultipleObjects(2, h, FALSE, 0) == WAIT_TIMEOUT;
}

void __cdecl GAM_PC_fn_vWaitForEitherEngineEvent(void)
{
    /* 0x4e0ec8 */
    HANDLE h[2];
    h[0] = GAM_PC_g_hEngineEventExeFrame;
    h[1] = GAM_PC_g_hEngineEventExit;
    WaitForMultipleObjects(2, h, FALSE, INFINITE);
}
#endif /* USE_SDL */

/* 0x401340 */
unsigned short __cdecl fn_hGetGLDDevice(int _unused)
{
    (void)_unused;
    return g_hDeviceHandle;
}

unsigned short __cdecl fn_hGetGLDViewport(int _unused)
{
    (void)_unused;
    return g_hViewport;
}

/* 0x00401360 */
char *__cdecl GAM_PC_fn_szGetCmdLine(void)
{
    return GAM_g_szCmdLine;
}

/* 0x004013a0 */
void __cdecl GAM_PC_fn_vSetDisplaySize(unsigned long ulWidth,
                                        unsigned long ulHeight)
{
    GAM_PC_g_ulDisplayWidth  = ulWidth;
    GAM_PC_g_ulDisplayHeight = ulHeight;
}

unsigned long GAM_PC_fn_ulGetDisplayWidth(void)
{
    return GAM_PC_g_ulDisplayWidth;
}

unsigned long GAM_PC_fn_ulGetDisplayHeight(void)
{
    return GAM_PC_g_ulDisplayHeight;
}

/* 0x004013b0 */
void __cdecl GAM_PC_fn_vSetDisplayFullScreen(unsigned long bFullScreen)
{
    GAM_PC_g_bDisplayFullScreen = bFullScreen;
}

/* 0x004013c0 */
void GAM_PC_fn_vGetAppContext(unsigned long *p_aContext)
{
#if defined(WIDE_POINTERS)
    /* the context is the sound init struct (SND_tdstInitStruct): instance, window and mutex take
     * a pointer each, wider than unsigned long on WIN64 */
    ((void **)p_aContext)[0] = (void *)(GAM_PC_g_hInstance);
    ((void **)p_aContext)[1] = (void *)(*g_hWnd);
    ((void **)p_aContext)[2] = NULL;
#else /* WIDE_POINTERS */
    p_aContext[0] = (unsigned long)(GAM_PC_g_hInstance);
    p_aContext[1] = (unsigned long)(*g_hWnd);
    p_aContext[2] = 0;
#endif /* WIDE_POINTERS */
}

#ifndef USE_SDL
/* 0x004013e0 */
HANDLE fn_hGetDrawSemaphore(void)
{
    return GAM_PC_g_hSemDraw;
}
#endif /* USE_SDL */

/* 0x00401400 */
HINSTANCE GAM_PC_fn_hGetAppInstance(void)
{
    return GAM_PC_g_hInstance;
}

void *GAM_fn_hGetWindowHandle(void)
{
    return (void *)*g_hWnd;
}

#ifndef USE_SDL
/* 0x00401410 */
void GAM_PC_fn_vPostResumeAfterFocus(void)
{
    GAM_PC_fn_vPostWindowCmd(0x25);
}

/* 0x004E0D80 */
void GAM_PC_fn_vCreateSyncObjects(void)
{
    GAM_PC_g_hSemDraw       = CreateSemaphoreA(NULL, 1, 1, "DRAWSEM");
    GAM_PC_g_hEventMsgBox   = CreateEventA(NULL, TRUE, FALSE, "MSGBOX");
    GAM_PC_g_hEventExeFrame = CreateEventA(NULL, TRUE, TRUE,  "EXEFRAMEEVT");
    GAM_PC_g_hEventExit     = CreateEventA(NULL, TRUE, FALSE, "EXITEVT");
    GAM_PC_g_hEventIsDead   = CreateEventA(NULL, TRUE, FALSE, "ISDEADEVT");
    GAM_PC_g_hEventIsPaused = CreateEventA(NULL, TRUE, FALSE, "ISPAUSEDEVT");
}

unsigned long GAM_PC_fn_vProbeDisplayBpp(void)
{
    HDC hdc = GetDC(NULL);
    int iPlanes = GetDeviceCaps(hdc, PLANES);
    int iBits = iPlanes * GetDeviceCaps(hdc, BITSPIXEL);
    ReleaseDC(NULL, hdc);
    GAM_PC_g_bDesktopNot16Bpp = (iBits != 16);
    return 1;
}

/* 0x00401420 */
int GAM_PC_fn_bInitDisplayAndSync(void)
{
    if (GAM_PC_fn_vProbeDisplayBpp() == 0)
    {
        return 0;
    }
    GAM_PC_fn_vCreateSyncObjects();
    return 1;
}

/* 0x00401540 */
void GAM_PC_fn_vCreateEngineThread(void)
{
    DWORD  ulThreadId;
    HANDLE hThread;

    hThread = CreateThread(NULL,
                           0,
                           GAM_PC_fn_ulEngineThreadProc,
                           NULL,
                           0,
                           &ulThreadId);
    GAM_PC_g_hEngineThread = hThread;
    SetThreadPriority(hThread, 0x80);
}
#endif /* USE_SDL */

#ifndef USE_SDL
/* 0x00401550 */
void GAM_PC_fn_vSignalEngineAndPostQuit(void)
{

    unsigned long *p_ulPausePending = &GAM_PC_g_ulPausePending;

    DWORD ulWait;

    *p_ulPausePending = 0;
    SND_fn_vReleaseDriverSound();
    GAM_PC_fn_vEngineEventControl(1);
    ulWait = WaitForSingleObject(GAM_PC_g_hEventIsDead, 0);
    if (ulWait == WAIT_OBJECT_0)
    {
        PostMessageA((HWND)(*g_hWnd), WM_QUIT, 0, 0);
    }
}

/* 0x00401d40 */
void GAM_PC_fn_vKillEngineThreadAfterExit(void)
{
    WaitForSingleObject(GAM_PC_g_hEventIsDead, INFINITE);
    TerminateThread(GAM_PC_g_hEngineThread, 0);
}

/* 0x004e0d94 */
void GAM_PC_fn_vResumeEngineThread(void)
{
    GAM_PC_fn_vEngineEventControl(2);
    ResumeThread       (GAM_PC_g_hEngineThread);
    WaitForSingleObject(GAM_PC_g_hEventIsPaused, 200);
}

/* 0x004e0d88 */
void GAM_PC_fn_vEngineEventControl(unsigned short uwCmd)
{
    switch (uwCmd)
    {
        case 1:
            ResetEvent(GAM_PC_g_hEventExeFrame);
            SetEvent  (GAM_PC_g_hEventExit);
            break;
        case 2:
            ResetEvent(GAM_PC_g_hEventExeFrame);
            break;
        case 3:
            SetEvent  (GAM_PC_g_hEventExeFrame);
            break;
        case 4:
            PulseEvent(GAM_PC_g_hEventExeFrame);
            break;
    }
}

/* 0x00401650 */
void GAM_PC_fn_vPostWindowCmd(unsigned short uwCmd)
{

    switch (uwCmd)
    {
        case 0x20:
            PostMessageA((HWND)(*g_hWnd), WM_QUIT, 0, 0);
            break;
        case 0x22:
            PostMessageA((HWND)(*g_hWnd), WM_USER, 0x22, 0);
            break;
        case 0x24:
            PostMessageA((HWND)(*g_hWnd), WM_USER, C_uiWinCm_RequestMessageBox, 0);
            break;
        case 0x25:
            PostMessageA((HWND)(*g_hWnd), WM_USER, 0x25, 0);
            break;
    }
}
#endif /* USE_SDL */

#ifndef USE_SDL
unsigned long __cdecl GAM_PC_fn_vEnterPauseOnDeactivate(int iReDispatch)
{

    DWORD         ulNow;
    HWND          hWnd;
    unsigned long ulPauseFlag;

    if (GAM_PC_g_ulPausePending == 0)
    {
        return 0;
    }

    ulNow = timeGetTime();
    if (GAM_PC_g_ulPendingCompan != 0 && (ulNow - GAM_PC_g_ulDebounce30s) < 30000)
    {
        return 1;
    }
    if ((ulNow - GAM_PC_g_ulDebounce2s) < 2000)
    {
        return 1;
    }

    GAM_PC_fn_vResumeEngineThread();
    ulPauseFlag = GAM_PC_g_ulPauseFlag;
    GAM_PC_g_ulPausePending    = 0;
    GAM_PC_g_ulPauseFlagMirror = ulPauseFlag;

    if (iReDispatch != 0 && ulPauseFlag != 0)
    {
        GAM_PC_fn_vDispatchWmActivate();
    }

    hWnd = (HWND)(*g_hWnd);
    g_stEngineStructure.eInputMode = 1;
    if (hWnd != NULL)
    {
        SetWindowTextA(hWnd, GAM_PC_SZ_PAUSE_TITLE);
        UpdateWindow(hWnd);
    }
    SND_fn_vReleaseDriverSound();
    return 0;
}

/* 0x004A6AA0 */
int GAM_PC_fn_vRestoreEngineOnActivate(void)
{
    unsigned long *p_ulPausePending  = &GAM_PC_g_ulPausePending;
    unsigned long *p_ulPauseFlagMirr = &GAM_PC_g_ulPauseFlagMirror;
    unsigned long *p_ulPauseFlag     = &GAM_PC_g_ulPauseFlag;
    unsigned char *p_bTitleOverride  = &g_stEngineStructure.eInputMode;
    HWND           hWnd;

    if (*p_ulPausePending == 0 && (hWnd = (HWND)(*g_hWnd)) != NULL)
    {
        SetWindowTextA(hWnd, "Rayman2 - restoring data... please wait");
        UpdateWindow(hWnd);
        if (GAM_PC_g_hEngineThread != INVALID_HANDLE_VALUE)
        {
            *p_ulPausePending = 1;
            if (*p_ulPauseFlagMirr != 0 && *p_ulPauseFlag == 0)
            {
                GAM_PC_fn_vDispatchWmActivate();
            }
            *p_bTitleOverride = 0;
            SetWindowTextA(hWnd, GAM_PC_SZ_WNDCLASS);  /* 0x0049F0A0 */
            UpdateWindow(hWnd);
            SND_fn_vRestoreDriverSound();
            GAM_PC_fn_vEngineEventControl(3);
            GAM_PC_g_ulDebounce2s = timeGetTime();
        }
    }
    return 0;
}

unsigned long __cdecl GAM_PC_fn_vHandleActivateEnterFullScreen(int bRebuildMode)
{
    if (WaitForSingleObject(GAM_PC_g_hSemDraw, 500) == WAIT_TIMEOUT)
    {
        return 0;
    }

    if ((char)GLI_fn_cWindowedModeIsOptimized())
    {
        GAM_PC_fn_vSetDisplaySize(0x140, 200);
    }

    if (GLD_bSetFullScreenModeForDevice(g_hDeviceHandle,
                                    GAM_PC_fn_ulGetDisplayWidth(),
                                    GAM_PC_fn_ulGetDisplayHeight(),
                                    0x10,
                                    (HWND)(*g_hWnd)) != 0)
    {
        if (GLD_bSwapDeviceMode(g_hDeviceHandle, bRebuildMode) != 0)
        {
            GAM_PC_g_ulPauseFlag = 0;
            if ((unsigned char)GAM_fn_ucGetEngineMode() != E_EM_ModeStoppingProgram)
            {
                GAM_fn_vActualizeAllGameViewportSize();
            }
            ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);

            switch ((unsigned char)GAM_fn_ucGetEngineMode())
            {
                case 1: case 3: case 5:
                    GLI_PC_fn_vShowProgressUiIfOverlay();
                    break;
            }
            return 1;
        }
    }

    GAM_PC_fn_vSetDisplaySize(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());
    ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);
    return 0;
}

/* 0x00401910 */
unsigned long __cdecl GAM_PC_fn_vHandleActivateExitToWindowed(int bRebuildMode)
{
    if (WaitForSingleObject(GAM_PC_g_hSemDraw, 500) == WAIT_TIMEOUT)
    {
        return 0;
    }

    GAM_PC_fn_vSetDisplaySize(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());

    if (GLD_bSetFullScreenModeForDevice(g_hDeviceHandle,
                                    GAM_PC_fn_ulGetDisplayWidth(),
                                    GAM_PC_fn_ulGetDisplayHeight(),
                                    0x10,
                                    (HWND)(*g_hWnd)) != 0)
    {
        if (GLD_bSwapToWindowedMode(g_hDeviceHandle, bRebuildMode) != 0)
        {
            if ((unsigned char)GAM_fn_ucGetEngineMode() != E_EM_ModeStoppingProgram)
            {
                GAM_fn_vActualizeAllGameViewportSize();
            }
            ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);
            if ((unsigned char)GAM_fn_ucGetEngineMode() != E_EM_ModePlaying)
            {
                GLI_PC_fn_vShowProgressUiIfOverlay();
            }
            GAM_PC_g_ulPauseFlag = 1;
            return 1;
        }
    }

    ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);
    return 0;
}

/* 0x0049f0a8 */
unsigned long GAM_PC_fn_vDispatchWmActivate(void)
{

    HWND          hWnd;
    unsigned long ulResult;

    if (GLI_xIsGliInit() == 0)
    {
        return 0;
    }

    ulResult = 0;
    if (GAM_PC_g_ulPauseFlag != 0)
    {
        GAM_PC_fn_vHandleActivateEnterFullScreen(0);
        hWnd = (HWND)(*g_hWnd);
        g_stEngineStructure.eInputMode = 1;
        if (hWnd != NULL)
        {
            SetWindowTextA(hWnd, GAM_PC_SZ_PAUSE_TITLE);
            UpdateWindow(hWnd);
            DefWindowProcA(hWnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);
        }
        else
        {
            GAM_PC_g_ulHwndGoneFlag = 1;
        }
    }
    else
    {
        hWnd = (HWND)(*g_hWnd);
        if (IsIconic(hWnd))
        {
            DefWindowProcA(hWnd, WM_SYSCOMMAND, SC_RESTORE, 0);
        }
        GAM_PC_fn_vHandleActivateExitToWindowed(0);
    }
    return ulResult;
}

/* 0x00401a80 */
void GAM_PC_fn_vResumeAfterFocusReturn(void)
{

    int iInitialPoll;

    if (GLI_xIsGliInit() == 0 || GAM_PC_g_ulPauseFlag == 0
        || GAM_PC_g_ulPausePending == 0)
    {
        return;
    }

    iInitialPoll = GAM_PC_fn_bAreBothEventsIdle();
    if (iInitialPoll == 0)
    {
        GAM_PC_fn_vResumeEngineThread();
        while (GAM_PC_fn_bAreBothEventsIdle() == 0)
        {

        }
    }

    if (WaitForSingleObject(GAM_PC_g_hSemDraw, 500) == WAIT_OBJECT_0)
    {
        GLI_PC_fn_bApplyDeferredMode();
        GAM_PC_fn_vSetDisplaySize(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());
        ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);
    }

    if (iInitialPoll == 0)
    {
        GAM_PC_fn_vEngineEventControl(3);
    }
}
#endif /* USE_SDL */
unsigned long GAM_PC_fn_ulStopEngineAndReleaseDisplay(void)
{

    fn_vChangeEngineMode(2);
    /* 0x00421630 */
    GLD_bReleaseViewportAndDevice(g_hDeviceHandle,
                                  g_hViewport);
    fn_vDesinitEngineWhenLeaveApplication();
    return 0;
}

#ifndef USE_SDL
int GAM_PC_fn_vDispatchWmUser(WPARAM wParam, LPARAM lParam)
{
    DWORD uVar3 = GAM_PC_g_ulPendingCompan;
    HWND  hWnd  = (HWND)(*g_hWnd);
    int   uRet  = 0;

    switch (wParam)
    {
        case 0x21:
            SetWindowTextA(hWnd, (LPCSTR)lParam);
            UpdateWindow(hWnd);
            free((void *)lParam);
            return 1;

        case 0x22:
            if (GAM_PC_g_ulPauseFlag == 0 &&
                GAM_PC_g_ulPausePending != 0)
            {
                return (int)GAM_PC_fn_vDispatchWmActivate();
            }
            break;

        case C_uiWinCm_RequestMessageBox:
        {
            int iResult;
            GAM_PC_tdstMessageBoxRequest *p_stRequest = (GAM_PC_tdstMessageBoxRequest *)lParam;
            GAM_PC_g_ulPendingCompan = 0;
            ShowCursor(TRUE);
            GAM_PC_fn_vEnterPauseOnDeactivate(1);
            GAM_PC_g_ulNoPauseThisTime = 1;       /* 0x004A6AAC */
            iResult = MessageBoxA(
                hWnd,
                p_stRequest->szText,
                p_stRequest->szTitle,
                p_stRequest->uiStyle | MB_TOPMOST);
            p_stRequest->iResult = iResult;
            GAM_PC_g_ulNoPauseThisTime = 0;       /* 0x004A6AAC */
            ShowCursor(FALSE);
            GAM_PC_g_ulPendingCompan = uVar3;
            return 1;
        }

        case 0x25:
            GAM_PC_fn_vResumeAfterFocusReturn();
            uRet = 1;
            break;
    }
    return uRet;
}

/* 0x004536D0 */
int GAM_PC_fn_vHandleWmPowerBroadcast(WPARAM wParam, LPARAM lParam,
                                      LRESULT *p_lResult)
{
    (void)wParam;

    switch (lParam)
    {
        case 0:
        case 1:
            *p_lResult = 1;
            return 1;

        case 2:
        case 3:
        case 9:
        case 10:
        case PBT_APMOEMEVENT:
            break;

        case 4:
        case 5:
            if (GAM_PC_g_ulPausePending != 0 &&
                GAM_PC_g_hEngineThread != INVALID_HANDLE_VALUE)
            {
                WaitForSingleObject(GAM_PC_g_hSemDraw, INFINITE);
                SND_fn_vPauseSound();
                SuspendThread(GAM_PC_g_hEngineThread);
                ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);
            }
            *p_lResult = 1;
            return 1;

        case 6:
        case 7:
        case 8:
            if (GAM_PC_g_ulPausePending != 0 &&
                GAM_PC_g_hEngineThread != INVALID_HANDLE_VALUE)
            {
                ResumeThread(GAM_PC_g_hEngineThread);
                SND_fn_vResumeSound();
            }
            *p_lResult = 1;
            return 1;

        default:
            *p_lResult = 0x424D5144;
    }
    return 1;
}
#endif /* USE_SDL */

#ifndef USE_SDL
int __stdcall GAM_PC_fn_WinMain(HINSTANCE hInstance,
                      HINSTANCE hPrevInstance,
                      char     *p_szCmdLine,
                      int       iShowCmd)
{

    char     szIniPath[260];
    FILE    *pFile;
    HANDLE   hMutex;
    BOOL     bScreensaverWasActive;
    MSG      msg;
    int      iGetMsg;

    /* 0x518D83 */
    __asm {
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
        _emit 0x90
    }
#ifndef RAYMAN2_LOCAL_UBIINI
    GetWindowsDirectoryA(szIniPath, sizeof(szIniPath));
    strcat(szIniPath, "\\UbiSoft");
    if (_access(szIniPath, 0) != 0)
    {
        CreateDirectoryA(szIniPath, NULL);
    }
#else
    strcpy(szIniPath, ".");   /* ubi.ini in the working directory (the game folder) */
#endif /* RAYMAN2_LOCAL_UBIINI */
    strcat(szIniPath, "\\ubi.ini");
    if (_access(szIniPath, 0) != 0)
    {
        pFile = fopen(szIniPath, "wt");
        if (pFile != NULL)
        {
            fprintf(pFile, "[Rayman2]\r\nChoose = 1\r\n");
            fclose(pFile);
        }
    }

    if (hPrevInstance != NULL)
    {
        return -1;
    }

    hMutex = CreateMutexA(NULL, TRUE, "RAYMAN2EXE");
    (void)hMutex;
    if (GetLastError() == ERROR_ALREADY_EXISTS
#if defined(RAYMAN2_REGRESS)
        && !REGRESS_fn_bActive()   /* regression runs start one instance per sandbox (docs/DEVIATIONS.md 70) */
#endif /* RAYMAN2_REGRESS */
       )
    {
        return -1;
    }

    if (GAM_PC_fn_bInitDisplayAndSync() == 0)
    {
        return -1;
    }

    /* 0x401EB7 */
    GAM_PC_g_hInstance = hInstance;
    GAM_PC_g_ulMainThreadId = GetCurrentThreadId();

    /* 0x004E0DA0 */
    strcpy(GAM_g_szCmdLine, p_szCmdLine);

    SetErrorMode(SEM_FAILCRITICALERRORS);

    MMG_fn_vInit(1);

    fn_vInitEngineWhenInitApplication();

    if (GAM_fn_bCreateMainWindow(hInstance, iShowCmd) != 0)
    {

        GAM_PC_fn_vClearAndFlipDevice();

        SystemParametersInfoA(SPI_GETSCREENSAVEACTIVE, 0,
                              &bScreensaverWasActive, 0);
        SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE, 0,
                              (PVOID)0, 0);

        GAM_PC_fn_vCreateEngineThread();

        while (GAM_PC_fn_ulGetQuitFlag() == 0)
        {
        }

        ShowCursor(FALSE);

        for (iGetMsg = GetMessageA(&msg, (HWND)0, 0, 0);
             iGetMsg != 0;
             iGetMsg = GetMessageA(&msg, (HWND)0, 0, 0))
        {
            if (GAM_PC_fn_lDispatchAppMessage(&msg) == 0)
            {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
        }

        ShowCursor(TRUE);

        GAM_PC_fn_vKillEngineThreadAfterExit();
        SystemParametersInfoA(SPI_SETSCREENSAVEACTIVE,
                              bScreensaverWasActive, (PVOID)0, 0);
        GAM_PC_fn_ulStopEngineAndReleaseDisplay();
        GAM_PC_fn_vFreeMmgTableAndHelperDll();
        return 0;
    }

    return -1;
}
#endif /* USE_SDL */

#ifndef USE_SDL
/* 0x00402150 */
int GAM_fn_bCreateMainWindow(HINSTANCE hInstance, int iShowCmd)
{
    WNDCLASSA wc;
    ATOM      atomClass;
    int       iCxFixedFrame, iCyFixedFrame, iCyCaption;
    HWND      hWnd;

    wc.style         = CS_HREDRAW | CS_VREDRAW | CS_BYTEALIGNCLIENT | CS_BYTEALIGNWINDOW;
    wc.lpfnWndProc   = GAM_fn_WndProc;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = hInstance;
#ifdef RAYMAN2_WINDOW_ICON
    /* the exe's icon group 1 (taskbar, title bar) instead of the system one; DEVIATIONS 12 */
    wc.hIcon         = LoadIconA(hInstance, (LPCSTR)1);
#else
    wc.hIcon         = LoadIconA(NULL, IDI_APPLICATION);
#endif /* RAYMAN2_WINDOW_ICON */
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)6;
    wc.lpszMenuName  = NULL;
    wc.lpszClassName = GAM_PC_SZ_WNDCLASS;  /* 0x0049F0A0 */

    atomClass = RegisterClassA(&wc);
    if (atomClass == 0)
    {
        return 0;
    }

    iCxFixedFrame = GetSystemMetrics(SM_CXFRAME);
    iCyFixedFrame = GetSystemMetrics(SM_CYFRAME);
    iCyCaption    = GetSystemMetrics(SM_CYCAPTION);

    hWnd = CreateWindowExA(
        0,
        GAM_PC_SZ_WNDCLASS,  /* 0x0049F0A0 */
        GAM_PC_SZ_WNDCLASS,
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        1, 1,
        iCxFixedFrame * 2 + 0x140,
        iCyCaption + 200 + iCyFixedFrame * 2,
        NULL, NULL, hInstance, NULL);
    if (hWnd == NULL)
    {
        return 0;
    }

    *g_hWnd = (HANDLE)hWnd;
    SetWindowTextA(hWnd, GAM_PC_SZ_WNDTITLE);  /* 0x0049F140 */
    {
        int iCmdShow = (GAM_PC_g_ulHwndGoneFlag == 0) ? iShowCmd : 6  ;
        ShowWindow(hWnd, iCmdShow);
    }
    UpdateWindow(hWnd);
    Erm_fn_vSetWndHdl4Request(hWnd);

    return fn_bCreateMainDisplayScreen();
}
#endif /* USE_SDL */

int __cdecl fn_bCreateMainDisplayScreen(void)
{

    GLD_tdstDeviceAttributes stDevAttrib;
    GLD_tdstViewportAttributes stVpAttrib;
#ifndef USE_SDL
    RECT           rect;
#endif /* USE_SDL */

#ifdef USE_SDL
    /* the reason was shown (GLI_PC_bInitDisplayModes); the exit code says the step (GAM/GAM_errlog.h) */
    if (GLI_PC_bInitDisplayModes() == 0)
        exit(GAM_C_lExitDisplayDevice);
    if (GLI_fn_lChooseDisplayMode() == 0)
        exit(GAM_C_lExitDisplayDevice);
#else
    if (GLI_PC_bInitDisplayModes() == 0)
        exit(-1);
    if (GLI_fn_lChooseDisplayMode() == 0)
        exit(-1);
#endif /* USE_SDL */

    /* 0x422080 */
    GAM_PC_fn_vSetDisplaySize(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());

    GAM_PC_fn_vSetDisplayFullScreen(GLI_fn_lIsFullScreenMode());

#ifndef USE_SDL
    /* the rectangle is not read; the SDL window has no Win32 client area to ask */
    GetClientRect((HWND)*g_hWnd, &rect);
#endif /* USE_SDL */

    stDevAttrib.bFullScreen         = (GAM_PC_g_ulHwndGoneFlag == 0);
    stDevAttrib.dwFullScreenModeX   = GAM_PC_fn_ulGetDisplayWidth();
    stDevAttrib.dwFullScreenModeY   = GAM_PC_fn_ulGetDisplayHeight();
    stDevAttrib.hFullScreenModeWnd  = (HWND)*g_hWnd;
    stDevAttrib.hNormalModeWnd      = (HWND)*g_hWnd;
    stDevAttrib.dwFullScreenModeBpp = 0x10;
    stDevAttrib.uiTypeDriver        = 10;

    if (GLD_bCreateDevice(&stDevAttrib, &g_hDeviceHandle) == 0)
        return 0;

    stVpAttrib.dwClipRightInPerMille  = 1000;
    stVpAttrib.dwClipBottomInPerMille = 1000;
    stVpAttrib.dwClipLeftInPerMille   = 0;
    stVpAttrib.dwClipTopInPerMille    = 0;
    stVpAttrib.dwWidthInPercent       = 100;
    stVpAttrib.dwHeightInPercent      = 100;
    stVpAttrib.iOffsetPosX            = 0;
    stVpAttrib.iOffsetPosY            = 0;

    if (GLD_bCreateViewport(g_hDeviceHandle, &stVpAttrib, &g_hViewport) == 0)
        return 0;

    if (GLD_bGiveSpecificAttributesToViewport(g_hDeviceHandle, g_hViewport, (void *)&g_Attributes3D) == 0)
        return 0;

    if (g_Attributes3D.p_stCam != NULL)
        GLI_xAdjustCameraToViewport(g_hDeviceHandle, g_hViewport, g_Attributes3D.p_stCam);

    return 1;
}

#ifndef USE_SDL
LRESULT CALLBACK GAM_fn_WndProc(HWND hWnd, UINT uMsg, WPARAM wParam,
                                LPARAM lParam)
{

    int     iHandled = 0;
    LRESULT lResult = -1;
    int     iReturnFromHandler = 0;

    if (uMsg < 0x11)
    {
        if (uMsg == WM_CLOSE)
        {
            PostMessageA((HWND)*g_hWnd, 2  , 0, 0);
            lResult = 1;
            iHandled = 1;
        }
        else if (uMsg == 2)
        {
            ShowCursor(TRUE);
            GAM_PC_fn_vSignalEngineAndPostQuit();
        }
        else if ((uMsg == 3 || uMsg == 5)
                 && GAM_PC_g_ulPausePending != 0
                 && GAM_PC_g_ulPauseFlag == 0)
        {
            lResult = 0;
            SND_PrintUsedStaticMemory();
            iHandled = 1;
        }
    }
    else if (uMsg < 0x20)
    {
        if (uMsg == WM_CANCELMODE)
        {
            iReturnFromHandler = GAM_PC_fn_vEnterPauseOnDeactivate(1);
            iHandled = iReturnFromHandler;
        }
        else if (uMsg == WM_ACTIVATEAPP)
        {
            if (GAM_PC_g_ulNoPauseThisTime != 0)  /* 0x004A6AAC */
            {
                iHandled = 1;
            }
            else if (wParam != 0)
            {
                iReturnFromHandler = GAM_PC_fn_vRestoreEngineOnActivate();
                iHandled = iReturnFromHandler;
            }
            else
            {
                iReturnFromHandler = GAM_PC_fn_vEnterPauseOnDeactivate(1);
                iHandled = iReturnFromHandler;
            }
        }
    }
    else if (uMsg < 0x49)
    {
        if (uMsg == WM_POWER)
        {
            iReturnFromHandler =
                GAM_PC_fn_vHandleWmPowerBroadcast(wParam, lParam, &lResult);
            iHandled = iReturnFromHandler;
        }
        else if (uMsg == WM_GETMINMAXINFO)
        {
            int iCySize = GetSystemMetrics(SM_CYSIZE);
            MINMAXINFO *p_stMinMax = (MINMAXINFO *)lParam;
            if (p_stMinMax->ptMinTrackSize.x < 0x32)
            {
                p_stMinMax->ptMinTrackSize.x = 0x32;
            }
            p_stMinMax->ptMinTrackSize.y = iCySize + 0x32;
            lResult = 0;
            iHandled = 0;
        }
    }
    else if (uMsg < 0xA1)
    {
        if (uMsg == WM_NCMOUSEMOVE)
        {
            if (GAM_PC_g_ulPausePending != 0
                && GAM_PC_g_ulPauseFlag != 0)
            {
                iHandled = 1;
                lResult = 0;
            }
        }
        else if (uMsg == WM_NCACTIVATE)
        {
            iHandled = 0;
        }
    }
    else if (uMsg < 0x105)
    {
        if (uMsg == WM_SYSKEYDOWN)
        {
            if (wParam == VK_RETURN)
            {
                IPT_fn_vResetInputEntry();   /* 0x42e090 */
                IPT_PC_fn_vDesactivateAllEntryElements();
            }
            else if (wParam == VK_MENU
                     && GAM_PC_g_ulPausePending != 0
                     && GAM_PC_g_ulPauseFlag != 0)
            {
                iHandled = 1;
                lResult = 0;
            }
        }
        else if (uMsg >= WM_NCLBUTTONDOWN && uMsg <= WM_NCMBUTTONDBLCLK
                 && GAM_PC_g_ulPausePending != 0
                 && GAM_PC_g_ulPauseFlag != 0)
        {
            iReturnFromHandler = GAM_PC_fn_vEnterPauseOnDeactivate(1);
            iHandled = iReturnFromHandler;
        }
    }
    else if (uMsg < 0x113)
    {
        if (uMsg == WM_SYSCOMMAND)
        {
            if (wParam < 0xF011)
            {
                if (wParam != SC_MOVE && wParam != SC_SIZE)
                {

                }
            }
            else if (wParam < 0xF061)
            {
                if (wParam == SC_CLOSE)
                {
                    PostMessageA((HWND)*g_hWnd, 2  , 0, 0);
                    iHandled = 1;
                    lResult = 1;
                }
                else if (wParam == SC_MINIMIZE)
                {
                    iReturnFromHandler = GAM_PC_fn_vEnterPauseOnDeactivate(1);
                    iHandled = iReturnFromHandler;
                }

            }
            else if (wParam == SC_KEYMENU)
            {

                if (GAM_PC_g_ulPausePending != 0
                    && GAM_PC_g_ulPauseFlag != 0)
                {
                    iHandled = 1;
                    lResult = 0;
                }
            }
            else if (wParam == SC_SCREENSAVE || wParam == SC_MONITORPOWER)
            {

                iHandled = 1;
            }
        }
    }
    else
    {
        if (uMsg == WM_POWERBROADCAST)
        {
            iReturnFromHandler =
                GAM_PC_fn_vHandleWmPowerBroadcast(wParam, lParam, &lResult);
            iHandled = iReturnFromHandler;
        }
        else if (uMsg == WM_USER)  /* 0x00402532 */
        {
            iReturnFromHandler = GAM_PC_fn_vDispatchWmUser(wParam, lParam);
            iHandled = iReturnFromHandler;
        }

    }

    if (iHandled != 0)
    {
        return lResult;
    }
    return DefWindowProcA(hWnd, uMsg, wParam, lParam);
}

/* 0x0049B1D0 */
int GAM_PC_fn_lDispatchAppMessage(MSG *p_msg)
{
    int iRet = 0;

    switch (p_msg->message)
    {
    case WM_ACTIVATEAPP:
        if (p_msg->wParam != 0)
            iRet = GAM_PC_fn_vRestoreEngineOnActivate();  /* 0x49B1D0 */
        else
            iRet = GAM_PC_fn_vEnterPauseOnDeactivate(1);
        break;
    case WM_USER:
        iRet = GAM_PC_fn_vDispatchWmUser(p_msg->wParam, p_msg->lParam);
        break;
    }
    return iRet;
}
#endif /* USE_SDL */
