#include "acp_base.h"
#include "GAM/Specif/PC_WinMain.h"
#if defined(USE_SDL) || (defined(_MSC_VER) && _MSC_VER >= 1200)
/* the power broadcast codes are in winuser.h after MSVC 5.0; the SDL builds have no
   power handler */
#else /* USE_SDL || _MSC_VER >= 1200 */
#include <pbt.h>
#endif /* USE_SDL || _MSC_VER >= 1200 */
#include "GAM/Specif/PC_Globals.h"
#include "GAM.h"
#include "GAM/Specif/PC_GameITF.h"
#include "GAM/Initeng.h"
#include "GLI.h"
#include "GLI/Camera.h"
#include "POS.h"
#include "MTH/MTH3D.h"
#include "ERM/CpaError.h"
#include "SND/SND.h"

#include "SND/sndmem.h"

#  define GAM_PC_SZ_WNDCLASS  "Rayman2"
#  define GAM_PC_SZ_WNDTITLE  "Rayman II"

#include "MMG/ErrMmg.h"
#include "MMG/Specif/PC_Init.h"

#include "GLI/Init_Gli.h"

#include "GLI/GLD.h"

#include "GLI/Specif/PC_DisplayMode.h"
#include "r2common.h"

#ifndef USE_SDL
#include <mmsystem.h>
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
HANDLE GAM_PC_g_hSemDraw, GAM_PC_g_hEventMsgBox, GAM_PC_g_hEventExeFrame,
       GAM_PC_g_hEventExit, GAM_PC_g_hEventIsDead, GAM_PC_g_hEventIsPaused;

#define GAM_PC_SZ_PAUSE_TITLE    "Rayman2 - pause"

#endif /* USE_SDL */

/* 0x0049F080 */
HANDLE g_hWnd_storage = (HANDLE)-1;

/* 0x0049F084 */
HANDLE GAM_PC_g_hEngineThread = INVALID_HANDLE_VALUE;

/* 0x004e0ec8 */
HANDLE GAM_PC_g_hEngineEventExeFrame, GAM_PC_g_hEngineEventExit,
       GAM_PC_g_hEngineEventIsDead, GAM_PC_g_hEngineEventIsPaused;

unsigned long g_ulDeviceWidth,g_ulDeviceHeight;

unsigned long GAM_g_ulQuitFlag = 0;

unsigned long GAM_PC_g_ulMainThreadId = 0;    /* 0x004A6A94 */

/* 0x004A6A98 */
static int GAM_PC_g_bDesktopNot16Bpp = 0;

#ifndef USE_SDL
static unsigned long GAM_PC_g_ulPauseFlag = 1;
static unsigned long GAM_PC_g_ulPausePending = 1;

static unsigned long GAM_PC_g_ulPauseFlagMirror = 0;
static unsigned long GAM_PC_g_ulDebounce2s = 0;
static unsigned long GAM_PC_g_ulDebounce30s = 0;
#endif /* USE_SDL */

/* 0x004A6AA8 */
static unsigned long GAM_PC_g_ulHwndGoneFlag = 0;

#ifndef USE_SDL
/* 0x004A6AAC */
static unsigned long GAM_PC_g_ulNoPauseThisTime = 0;

/* 0x0049F0E4 */
static unsigned long GAM_PC_g_ulPendingCompan = 1;
#endif /* USE_SDL */

unsigned long GAM_PC_g_bDisplayFullScreen;   /* 0x004E0EA8 */

GLI_tdstSpecificAttributesFor3D g_Attributes3D;
GLD_tdhViewport                 g_hViewport;
GLD_tdhDevice                   g_hDeviceHandle;

#include "GLI/Specif/PC_Globals.h"
#include "VIG/Specif/PC_Vignette.h"

#ifndef USE_SDL
#include "SND/sound3D.h"
#endif /* USE_SDL */

#include "GAM/GameEng.h"

#ifndef USE_SDL
/* 0x004E0ED8 */
void *GAM_PC_g_a4_pfnEngineCallback[4];

#include "IPT/IPT_Main.h"
#endif /* USE_SDL */
#include "IPT/Specif/PC_Main.h"

#include "GLD/Specif/DevVpt.h"

#include "GLD/GLD_Pub.h"
#include "PRF.h"
#include "GAM/GAM_errlog.h"

#include "MMG/CpaMmg.h"
/* 0x0049F01C */
static unsigned char GAM_PC_gs_ucErmChannelIdB = 0xFF;

char GAM_g_aszCmdLine[260];

void GAM_PC_fn_vInitModulesWhenInitApplication(void)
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

    fn_vInitEngineWhenInitApplication();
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

    fn_vChooseTheGoodInit();                     /* 0x00404700 */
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
    return fn_bEndOfGame() & 0xFF;
}

/* 0x00404BF0 */
int GAM_PC_fn_bExitEventOrEndOfOneStep(void)
{

    if (WaitForSingleObject(GAM_PC_g_hEngineEventExit, 0) == WAIT_OBJECT_0)
    {
        /* 0x00404BF0 */
        fn_vChangeEngineMode(EM_ModeStoppingProgram);
        return 1;
    }
    return fn_bEndOfOneStep() & 0xFF;
}
#else
void GAM_PC_fn_vOpenEngineEventsForwarder(void);
void GAM_PC_fn_vOneTrameWithPauseHandshake(void);
#endif /* USE_SDL */

#include "GAM/engine.h"

/* 0x004013e0 */
void *fn_hGetDrawSemaphore(void);

GLD_tdhDevice fn_hGetGLDDevice(unsigned long _ulValue);

GLD_tdhViewport fn_hGetGLDViewport(unsigned long _ulValue);

#ifndef USE_SDL
/* 0x00401340 */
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

void __cdecl GLI_FatalExitOrSleep(void)
{

#ifdef USE_SDL
    /* no engine thread (GAM/sdl_main.c runs the engine in the main thread, as the consoles do):
       only the exit path below */
#else
    if (GAM_PC_g_hEngineThread != INVALID_HANDLE_VALUE) {
        if (GLI_xIsGliInit() != 0) {
            GLI_vCloseGli();
        }
        SND_fn_vReleaseDriverSound();
        GAM_PC_fn_vPostWindowCmd(1);             /* 0x00401650 */
        SetEvent(GAM_PC_g_hEngineEventIsDead);
        Sleep(INFINITE);
        return;
    }
#endif /* USE_SDL */
    exit(-2);
}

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

/* 0x00401340 */
GLD_tdhDevice fn_hGetGLDDevice(unsigned long _ulValue)
{
 return(g_hDeviceHandle);
}

/* 0x00401350 */
GLD_tdhViewport fn_hGetGLDViewport(unsigned long _ulValue)
{
 return(g_hViewport);
}

/* 0x00401360 */
char *__cdecl GAM_PC_fn_szGetCmdLine(void)
{
    return GAM_g_szCmdLine;
}

/* 0x004013a0 */
void __cdecl MAIN_fn_vSetDeviceWidth(unsigned long ulWidth,
                                        unsigned long ulHeight)
{
    g_ulDeviceWidth  = ulWidth;
    g_ulDeviceHeight = ulHeight;
}

unsigned long GAM_PC_fn_ulGetDisplayWidth(void)
{
    return g_ulDeviceWidth;
}

unsigned long GAM_PC_fn_ulGetDisplayHeight(void)
{
    return g_ulDeviceHeight;
}

/* 0x004013b0 */
void __cdecl GAM_PC_fn_vSetDisplayFullScreen(unsigned long bFullScreen)
{
    GAM_PC_g_bDisplayFullScreen = bFullScreen;
}

/* 0x004013c0 */
void fn_vInitSoundStruct(void *SndInit)
{
#if defined(WIDE_POINTERS)
    /* the context is the sound init struct (SND_tdstInitStruct): instance, window and mutex take
     * a pointer each, wider than unsigned long on WIN64 */
    ((void **)SndInit)[0] = (void *)(GAM_PC_g_hInstance);
    ((void **)SndInit)[1] = (void *)(*g_hWnd);
    ((void **)SndInit)[2] = NULL;
#else /* WIDE_POINTERS */
    ((unsigned long *)SndInit)[0] = (unsigned long)(GAM_PC_g_hInstance);
    ((unsigned long *)SndInit)[1] = (unsigned long)(*g_hWnd);
    ((unsigned long *)SndInit)[2] = 0;
#endif /* WIDE_POINTERS */
}
#ifndef USE_SDL

/* 0x004013e0 */
void *fn_hGetDrawSemaphore(void)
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
    /* 0x0049C010 */
    SetPriorityClass(hThread, HIGH_PRIORITY_CLASS);
}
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
        GAM_PC_fn_ulDispatchWmActivate();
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
                GAM_PC_fn_ulDispatchWmActivate();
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

unsigned long __cdecl GLI_fn_lIsFullScreenMode(void);

unsigned long __cdecl GLI_fn_lDisplayModeWidth(void);

unsigned long __cdecl GLI_fn_lDisplayModeHeight(void);

long          __cdecl GLI_fn_lChooseDisplayMode(void);

unsigned long __cdecl GAM_PC_fn_vHandleActivateEnterFullScreen(int bRebuildMode)
{
    if (WaitForSingleObject(GAM_PC_g_hSemDraw, 500) == WAIT_TIMEOUT)
    {
        return 0;
    }

    if ((char)GLI_fn_cWindowedModeIsOptimized())
    {
        MAIN_fn_vSetDeviceWidth(0x140, 200);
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
            if ((unsigned char)fn_eGetEngineMode() != EM_ModeStoppingProgram)
            {
                GAM_fn_vActualizeAllGameViewportSize();
            }
            ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);

            switch ((unsigned char)fn_eGetEngineMode())
            {
                case 1: case 3: case 5:
                    VIG_fn_vRefreshActualVignette();
                    break;
            }
            return 1;
        }
    }

    MAIN_fn_vSetDeviceWidth(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());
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

    MAIN_fn_vSetDeviceWidth(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());

    if (GLD_bSetFullScreenModeForDevice(g_hDeviceHandle,
                                    GAM_PC_fn_ulGetDisplayWidth(),
                                    GAM_PC_fn_ulGetDisplayHeight(),
                                    0x10,
                                    (HWND)(*g_hWnd)) != 0)
    {
        if (GLD_bSwapToWindowedMode(g_hDeviceHandle, bRebuildMode) != 0)
        {
            if ((unsigned char)fn_eGetEngineMode() != EM_ModeStoppingProgram)
            {
                GAM_fn_vActualizeAllGameViewportSize();
            }
            ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);
            if ((unsigned char)fn_eGetEngineMode() != EM_ModePlaying)
            {
                VIG_fn_vRefreshActualVignette();
            }
            GAM_PC_g_ulPauseFlag = 1;
            return 1;
        }
    }

    ReleaseSemaphore(GAM_PC_g_hSemDraw, 1, NULL);
    return 0;
}

/* 0x0049f0a8 */
unsigned long GAM_PC_fn_ulDispatchWmActivate(void)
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
        MAIN_fn_vSetDeviceWidth(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());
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
    int   uRet  = 0;

    switch (wParam)
    {
        case 0x21:
        {
            HWND hWnd = (HWND)(*g_hWnd);
            SetWindowTextA(hWnd, (LPCSTR)lParam);
            UpdateWindow(hWnd);
            free((void *)lParam);
            return 1;
        }

        case C_uiWinCm_RequestMessageBox:
        {
            int iResult;
            DWORD ulSavePendingCompan = GAM_PC_g_ulPendingCompan;
            HWND  hWnd  = (HWND)(*g_hWnd);
            tdstMsgBox *p_stRequest = (tdstMsgBox *)lParam;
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
            GAM_PC_g_ulPendingCompan = ulSavePendingCompan;
            return 1;
        }

        case 0x22:
            if (GAM_PC_g_ulPauseFlag == 0 &&
                GAM_PC_g_ulPausePending != 0)
            {
                return (int)GAM_PC_fn_ulDispatchWmActivate();
            }
            break;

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
            *p_lResult = BROADCAST_QUERY_DENY;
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
    /* 0x49C1B4 */
    if (access(szIniPath, 0) != 0)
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

    /* 0x401F02 */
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
    }

    GAM_PC_fn_vInitModulesWhenInitApplication();

    /* 0x401F41 */
    if (GAM_fn_bCreateMainWindow(hInstance, iShowCmd) == 0)
    {
        return -1;
    }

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
#endif /* USE_SDL */
#ifndef USE_SDL

/* 0x00402150 */
int GAM_fn_bCreateMainWindow(HINSTANCE hInstance, int iShowCmd)
{
    WNDCLASSA wc;
    int       iWidth, iHeight;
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

    if (RegisterClassA(&wc) != 0)
    {

        iWidth  = GetSystemMetrics(SM_CXFRAME) * 2 + 320;
        iHeight = GetSystemMetrics(SM_CYCAPTION) + GetSystemMetrics(SM_CYFRAME) * 2 + 200;
        hWnd = CreateWindowExA(0, GAM_PC_SZ_WNDCLASS, GAM_PC_SZ_WNDCLASS,   /* 0x0049F0A0 */
                               WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
                               1, 1, iWidth, iHeight, NULL, NULL, hInstance, NULL);
        if (hWnd != NULL)
        {
            *g_hWnd = (HANDLE)hWnd;
            SetWindowTextA(hWnd, GAM_PC_SZ_WNDTITLE);  /* 0x0049F140 */
            ShowWindow(hWnd, GAM_PC_g_ulHwndGoneFlag ? SW_MINIMIZE : iShowCmd);
            UpdateWindow(hWnd);
            Erm_fn_vSetWndHdl4Request(hWnd);
            return fn_bCreateMainDisplayScreen();
        }
    }
    return 0;
}
#endif /* USE_SDL */

/* 0x00402150 */
BOOL __cdecl fn_bCreateMainDisplayScreen(void)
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
    MAIN_fn_vSetDeviceWidth(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());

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
    stDevAttrib.dwFullScreenModeBpp = C_dwScreenDepth;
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

    if (GLD_bCreateViewport(g_hDeviceHandle, &stVpAttrib, &g_hViewport) == 0
        || GLD_bGiveSpecificAttributesToViewport(g_hDeviceHandle, g_hViewport, (void *)&g_Attributes3D) == 0)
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

    switch (uMsg)
    {
        case WM_CLOSE:
            PostMessageA((HWND)*g_hWnd, WM_DESTROY, 0, 0);
            iHandled = 1;
            lResult = 1;
            break;

        case WM_DESTROY:
            ShowCursor(TRUE);
            GAM_PC_fn_vSignalEngineAndPostQuit();
            break;

        case WM_MOVE:
        case WM_SIZE:
            if (GAM_PC_g_ulPausePending != 0
                && GAM_PC_g_ulPauseFlag == 0)
            {
                iHandled = 1;
                lResult = 0;
                SND_PrintUsedStaticMemory();
            }
            break;

        case WM_CANCELMODE:
            iHandled = GAM_PC_fn_vEnterPauseOnDeactivate(1);
            break;

        case WM_ACTIVATEAPP:
            if (GAM_PC_g_ulNoPauseThisTime == 0)
            {
                if (wParam != 0)
                    iHandled = GAM_PC_fn_vRestoreEngineOnActivate();
                else
                    iHandled = GAM_PC_fn_vEnterPauseOnDeactivate(1);
            }
            else
                iHandled = 1;
            break;

        case WM_GETMINMAXINFO:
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
            break;
        }

        case WM_POWER:
        case WM_POWERBROADCAST:
            iHandled = GAM_PC_fn_vHandleWmPowerBroadcast(wParam, lParam, &lResult);
            break;

        case WM_NCACTIVATE:
            iHandled = 0;
            break;

        case WM_NCMOUSEMOVE:
            if (GAM_PC_g_ulPausePending != 0
                && GAM_PC_g_ulPauseFlag != 0)
            {
                iHandled = 1;
                lResult = 0;
            }
            break;

        case WM_SYSKEYDOWN:
            /* 0x402441 */
            switch (wParam)
            {
                case VK_RETURN:
                    IPT_fn_vResetInputEntry();   /* 0x42e090 */
                    IPT_PC_fn_vDesactivateAllEntryElements();
                    break;

                case VK_MENU:
                    if (GAM_PC_g_ulPausePending != 0
                        && GAM_PC_g_ulPauseFlag != 0)
                    {
                        iHandled = 1;
                        lResult = 0;
                    }
                    break;
            }
            break;

        /* 0x402484 */
        case WM_SYSKEYUP:
            switch (wParam)
            {
                case VK_RETURN:
                case VK_MENU:
                    break;
            }
            break;

        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONUP:
        case WM_NCLBUTTONDBLCLK:
        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONUP:
        case WM_NCRBUTTONDBLCLK:
        case WM_NCMBUTTONDOWN:
        case WM_NCMBUTTONUP:
        case WM_NCMBUTTONDBLCLK:
            if (GAM_PC_g_ulPausePending != 0
                && GAM_PC_g_ulPauseFlag != 0)
            {
                iHandled = GAM_PC_fn_vEnterPauseOnDeactivate(1);
            }
            break;

        case WM_SYSCOMMAND:
            switch (wParam)
            {
                case SC_SIZE:
                case SC_MOVE:
                case SC_KEYMENU:
                    if (GAM_PC_g_ulPausePending != 0
                        && GAM_PC_g_ulPauseFlag != 0)
                    {
                        iHandled = 1;
                        lResult = 0;
                    }
                    break;

                case SC_CLOSE:
                    PostMessageA((HWND)*g_hWnd, WM_DESTROY, 0, 0);
                    iHandled = 1;
                    lResult = 1;
                    break;

                case SC_MINIMIZE:
                    iHandled = GAM_PC_fn_vEnterPauseOnDeactivate(1);
                    break;

                case SC_SCREENSAVE:
                case SC_MONITORPOWER:

                    iHandled = 1;
                    break;

                default:
                    break;
            }
            break;

        case WM_USER:  /* 0x00402532 */
            iHandled = GAM_PC_fn_vDispatchWmUser(wParam, lParam);
            break;

        default:
            break;
    }

    if (iHandled == 0)
        return DefWindowProcA(hWnd, uMsg, wParam, lParam);
    return lResult;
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
