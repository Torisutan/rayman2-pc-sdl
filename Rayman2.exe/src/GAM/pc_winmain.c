#include "GAM/GAM_pc.h"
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

long __cdecl GLI_xIsGliInit(void);

/* 0x00421630 */
long __cdecl GLD_bReleaseViewportAndDevice(short hDev, short hVP);

int __cdecl GAM_PC_fn_bAreBothEventsIdle(void);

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
HINSTANCE g_hInstance_storage = (HINSTANCE)-1;

/* USE_SDL: the window, message loop, engine thread, events and focus handling of this file
   (the blocks fenced #ifndef USE_SDL) are in GAM/sdl_main.c; the engine code stays shared */

#ifndef USE_SDL
/* 0x004e0d80 */
static HANDLE g_hSemDraw_storage, g_hEventMsgBox_storage, g_hEventExeFrame_storage,
              g_hEventExit_storage, g_hEventIsDead_storage, g_hEventIsPaused_storage;
#define g_hSemDraw        (&g_hSemDraw_storage)
#define g_hEventMsgBox    (&g_hEventMsgBox_storage)
#define g_hEventExeFrame  (&g_hEventExeFrame_storage)
#define g_hEventExit      (&g_hEventExit_storage)
#define g_hEventIsDead    (&g_hEventIsDead_storage)
#define g_hEventIsPaused  (&g_hEventIsPaused_storage)

/* 0x0049f0a8 */
static const char GAM_PC_g_szPauseTitle[]   = "Rayman2 - pause";
static const char GAM_PC_g_szRestoreTitle[] = "Rayman2 - restoring data... please wait";
#define GAM_PC_SZ_PAUSE_TITLE    GAM_PC_g_szPauseTitle
#define GAM_PC_SZ_RESTORE_TITLE  GAM_PC_g_szRestoreTitle
#endif /* USE_SDL */

/* 0x0049F084 */
HANDLE GAM_PC_g_hEngineThread = INVALID_HANDLE_VALUE;

/* 0x4E0EC8 */
HANDLE g_hEngineEventExeFrame_storage, g_hEngineEventExit_storage,
       g_hEngineEventIsDead_storage, g_hEngineEventIsPaused_storage;

static unsigned long g_ulDisplayWidth_storage, g_ulDisplayHeight_storage;
#define g_ulDisplayWidth  (&g_ulDisplayWidth_storage)
#define g_ulDisplayHeight (&g_ulDisplayHeight_storage)

static unsigned long g_ulHwndGoneFlag_storage;   /* 0x004A6AA8 */
#define GAM_PC_g_ulHwndGoneFlag  g_ulHwndGoneFlag_storage

#ifndef USE_SDL
static unsigned long GAM_PC_g_ulPauseFlag_storage = 1;
static unsigned long GAM_PC_g_ulPausePending_storage = 1;
#define GAM_PC_g_ulPauseFlag     GAM_PC_g_ulPauseFlag_storage
#define GAM_PC_g_ulPausePending  GAM_PC_g_ulPausePending_storage

static unsigned long GAM_PC_g_ulPauseFlagMirror_storage;
static unsigned long GAM_PC_g_ulDebounce2s_storage;
static unsigned long GAM_PC_g_ulDebounce30s_storage;
#define GAM_PC_g_ulPauseFlagMirror  GAM_PC_g_ulPauseFlagMirror_storage
#define GAM_PC_g_ulDebounce2s       GAM_PC_g_ulDebounce2s_storage
#define GAM_PC_g_ulDebounce30s      GAM_PC_g_ulDebounce30s_storage

/* 0x004A6AAC */
static unsigned long GAM_PC_g_ulNoPauseThisTime_storage;
#define GAM_PC_g_ulNoPauseThisTime  GAM_PC_g_ulNoPauseThisTime_storage

/* 0x0049F0E4 */
static unsigned long GAM_PC_g_ulPendingCompan_storage = 1;
#define GAM_PC_g_ulPendingCompan  GAM_PC_g_ulPendingCompan_storage
#endif /* USE_SDL */

static unsigned long g_bDisplayFullScreen_storage;
#define g_bDisplayFullScreen  g_bDisplayFullScreen_storage

static short         p_hDevice_storage;             /* 0x004E0EA4 */
static short         p_hViewport_storage;           /* 0x004E0EB8 */
static unsigned long p_ulSpecificAttribs_storage;   /* 0x004E0EB0 */
#define              p_hDevice           (&p_hDevice_storage)
#define              p_hViewport         (&p_hViewport_storage)
#define              p_ulSpecificAttribs (&p_ulSpecificAttribs_storage)

#ifndef USE_SDL
/* 0x00401820 */
extern long          __cdecl GLD_bSetFullScreenModeForDevice(short hDev,
                                                         DWORD ulWidth,
                                                         DWORD ulHeight,
                                                         DWORD ulBpp,
                                                         HWND  hWnd);
extern long          __cdecl GLD_bSwapDeviceMode(short hDev, int bRebuildMode);
extern long          __cdecl GLD_bSwapToWindowedMode(short hDev, int bRebuildMode);
extern void          __cdecl GLI_PC_fn_vShowProgressUiIfOverlay(void);
extern unsigned long __cdecl GLI_fn_lDisplayModeWidth(void);
extern unsigned long __cdecl GLI_fn_lDisplayModeHeight(void);
extern long          __cdecl GLI_PC_fn_bApplyDeferredMode(void);   /* 0x00422300 */

extern void __cdecl SND_fn_vReleaseDriverSound(void);   /* 0x00453790 */
extern void __cdecl SND_fn_vRestoreDriverSound(void);   /* 0x004537A0 */

/* 0x004A6A98 */
static int GAM_PC_g_bDesktopNot16Bpp;
#endif /* USE_SDL */

/* 0x401340 */
static void fn_vEmptyFunction(void) { }
void __cdecl GAM_fn_vEngine(void);
void __cdecl fn_vDisplayAll(void);
void __cdecl fn_vEngineReadInput(void);

/* 0x0049F374 */
void (__cdecl *p_fn_vReadInput)(void)          = fn_vEngineReadInput;
/* 0x0049F378 */
void (__cdecl *p_fn_vNetEngine)(void)          = fn_vEmptyFunction;
/* 0x0049F37C */
void (__cdecl *p_fn_vEngine)(void)             = fn_vEmptyFunction;
/* 0x0049F380 */
void (__cdecl *p_fn_vDisplayAll)(void)         = fn_vEmptyFunction;

#ifndef USE_SDL
/* 0x004E0ED8 */
static void *GAM_PC_g_a4_pfnEngineCallback[4];
#endif /* USE_SDL */

unsigned int fn_uiEngineMainLoop(void);

#ifndef USE_SDL
/* 0x00401540 */
DWORD WINAPI GAM_PC_fn_ulEngineThreadProc(LPVOID lpParameter)
{
    (void)lpParameter;
    fn_uiEngineMainLoop();
    return 0;
}
#endif /* USE_SDL */

/* 0x004E0EA4 */
extern void __cdecl FUN_00404540(void);

/* 0x00401D40 */
extern long __cdecl GLD_bClearDevice(short hDev);
extern long __cdecl GLD_bFlipDeviceWithSynchro(short hDev_unused, int eSynchro_unused);

#ifndef USE_SDL
/* 0x004A6AAC */
typedef struct GAM_PC_tdstMessageBoxRequest_
{
    LPCSTR szText;
    LPCSTR szTitle;
    UINT   uiStyle;
    int    iResult;
} GAM_PC_tdstMessageBoxRequest;

/* 0x00403290 */
extern void __cdecl IPT_fn_vResetInputEntry(void);
extern void __cdecl IPT_PC_fn_vDesactivateAllEntryElements(void);
#endif /* USE_SDL */

/* 0x4e0eb0 */
long          __cdecl GLI_PC_bInitDisplayModes(void);
long          __cdecl GLI_fn_lChooseDisplayMode(void);
unsigned long __cdecl GLI_fn_lIsFullScreenMode(void);
unsigned long __cdecl GLI_fn_lDisplayModeWidth(void);
unsigned long __cdecl GLI_fn_lDisplayModeHeight(void);
struct GLI_tdstCamera_;
void          GLI_xAdjustCameraToViewport(short hDevice,
                                   short hViewport, struct GLI_tdstCamera_ *p_stCam);
#include "GLD/Specif/DevVpt.h"
long          __cdecl GLD_bCreateDevice(GLD_tdstDeviceAttributes *pstDevAttrib,
                                        short *p_hDev);
long          __cdecl GLD_bCreateViewport(short          hDev,
                                          struct GLD_tdstViewportAttributes_ *pstViewAttrib,
                                          short         *p_hVP);
long          __cdecl GLD_bGiveSpecificAttributesToViewport(
                                          short          hDev_unused,
                                          short          hVpPacked,
                                          void          *p_vAttribs);

/* 0x00420a80 */
extern long __cdecl GLD_bGetViewportAttributes(short hNotUsed, short hVP, void *pstViewAttrib);

#include "GLD/GLD_Pub.h"
#include "PRF.h"
#define GAM_M_stFixViewportAttr (*(struct GLD_tdstViewportAttributes_ *)GAM_g_stEngineStructure.stFixViewportAttr)

#ifndef USE_SDL
#if defined(WIN32)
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
#define GAM_PC_g_ucErmChannelIdA g_ucErmModuleId
#define GAM_PC_g_ucErmChannelIdB GAM_PC_gs_ucErmChannelIdB
extern void __cdecl Mmg_fn_vFirstInitMmgModule(unsigned char ucMaxNbChannel);
extern unsigned char g_ucErmModuleId;   /* 0x0049F14C */
/* 0x0049F01C */
static unsigned char GAM_PC_gs_ucErmChannelIdB = 0xFF;

void fn_vInitEngineWhenInitApplication(void)
{

    if (GAM_PC_g_ucErmChannelIdA == C_ucModuleNotInitialized)
        GAM_PC_g_ucErmChannelIdA = Erm_fn_ucInitErrMsg();
    if (g_ucMmgModuleId == C_ucModuleNotInitialized)
        g_ucMmgModuleId = Erm_fn_ucInitErrMsg();

    /* 0x004433c0 */
    Mmg_fn_vFirstInitMmgModule(10);

    /* 0x0042daa0 */
    GMT_fn_vInitFor3DOS();

    if (GAM_PC_g_ucErmChannelIdB == C_ucModuleNotInitialized)
        GAM_PC_g_ucErmChannelIdB = Erm_fn_ucInitErrMsg();

    FUN_00403690();
}
void GAM_PC_fn_vClearAndFlipDevice(void)
{

    GLD_bClearDevice(*p_hDevice);
    GLD_bFlipDeviceWithSynchro(*p_hDevice, 0xFF);
}

void GAM_PC_fn_vOpenEngineEvents(void);

#ifndef USE_SDL
/* 0x00401080 */
void FUN_00401080(void)
{
    GAM_PC_fn_vOpenEngineEvents();
}
#endif /* USE_SDL */

void GAM_PC_fn_vPostWindowCmd(unsigned short uwCmd);

#ifndef USE_SDL
/* 0x00401090 */
void GAM_PC_fn_vEngineThreadExit(void)
{
    GAM_PC_fn_vPostWindowCmd(0x20);
    SetEvent(*g_hEngineEventIsDead);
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

    if (WaitForSingleObject(*g_hEngineEventExit, 0) == WAIT_OBJECT_0)
    {
        return 1;
    }
    return GAM_fn_bIsStoppingProgram() & 0xFF;
}

/* 0x00404BF0 */
int GAM_PC_fn_bExitEventOrEndOfOneStep(void)
{

    if (WaitForSingleObject(*g_hEngineEventExit, 0) == WAIT_OBJECT_0)
    {
        /* 0x00404BF0 */
        fn_vChangeEngineMode(E_EM_ModeStoppingProgram);
        return 1;
    }
    return GAM_fn_bIsDesInitMode() & 0xFF;
}
#else
void FUN_00401080(void);
void GAM_PC_fn_vOneTrameWithPauseHandshake(void);
#endif /* USE_SDL */

HANDLE fn_hGetDrawSemaphore(void);
void fn_vOneTrame(void);

#ifndef USE_SDL
/* 0x00401310 */
void GAM_PC_fn_vOneTrameWithPauseHandshake(void)
{

    GAM_g_stEngineStructure.hGLDDevice   = fn_hGetGLDDevice(0);
    GAM_g_stEngineStructure.hGLDViewport = fn_hGetGLDViewport(0);
    GAM_g_stEngineStructure.hDrawSem     = fn_hGetDrawSemaphore();

    if (GAM_PC_fn_bAreBothEventsIdle() != 0)
    {
        SetEvent(*g_hEngineEventIsPaused);
        fn_vSetEngineInPaused();
        GAM_PC_fn_vWaitForEitherEngineEvent();
        fn_vResetEngineFromPaused();
        ResetEvent(*g_hEngineEventIsPaused);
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
    FUN_00401080();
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
    *g_hEngineEventExeFrame = OpenEventA(EVENT_ALL_ACCESS, TRUE, "EXEFRAMEEVT");
    *g_hEngineEventExit     = OpenEventA(EVENT_ALL_ACCESS, TRUE, "EXITEVT");
    *g_hEngineEventIsDead   = OpenEventA(EVENT_ALL_ACCESS, TRUE, "ISDEADEVT");
    *g_hEngineEventIsPaused = OpenEventA(EVENT_ALL_ACCESS, TRUE, "ISPAUSEDEVT");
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
    h[0] = *g_hEngineEventExeFrame;
    h[1] = *g_hEngineEventExit;
    return WaitForMultipleObjects(2, h, FALSE, 0) == WAIT_TIMEOUT;
}

void __cdecl GAM_PC_fn_vWaitForEitherEngineEvent(void)
{
    /* 0x4e0ec8 */
    HANDLE h[2];
    h[0] = *g_hEngineEventExeFrame;
    h[1] = *g_hEngineEventExit;
    WaitForMultipleObjects(2, h, FALSE, INFINITE);
}
#endif /* USE_SDL */

/* 0x401340 */
unsigned short __cdecl fn_hGetGLDDevice(int _unused)
{
    (void)_unused;
    return *p_hDevice;
}

unsigned short __cdecl fn_hGetGLDViewport(int _unused)
{
    (void)_unused;
    return *p_hViewport;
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
    *g_ulDisplayWidth  = ulWidth;
    *g_ulDisplayHeight = ulHeight;
}

unsigned long GAM_PC_fn_ulGetDisplayWidth(void)
{
    return *g_ulDisplayWidth;
}

unsigned long GAM_PC_fn_ulGetDisplayHeight(void)
{
    return *g_ulDisplayHeight;
}

/* 0x004013b0 */
void __cdecl GAM_PC_fn_vSetDisplayFullScreen(unsigned long bFullScreen)
{
    g_bDisplayFullScreen = bFullScreen;
}

/* 0x004013c0 */
void GAM_PC_fn_vGetAppContext(unsigned long *p_aContext)
{
    p_aContext[0] = (unsigned long)(*g_hInstance);
    p_aContext[1] = (unsigned long)(*g_hWnd);
    p_aContext[2] = 0;
}

#ifndef USE_SDL
/* 0x004013e0 */
HANDLE fn_hGetDrawSemaphore(void)
{
    return *g_hSemDraw;
}
#endif /* USE_SDL */

/* 0x00401400 */
HINSTANCE GAM_PC_fn_hGetAppInstance(void)
{
    return *g_hInstance;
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
    *g_hSemDraw       = CreateSemaphoreA(NULL, 1, 1, "DRAWSEM");
    *g_hEventMsgBox   = CreateEventA(NULL, TRUE, FALSE, "MSGBOX");
    *g_hEventExeFrame = CreateEventA(NULL, TRUE, TRUE,  "EXEFRAMEEVT");
    *g_hEventExit     = CreateEventA(NULL, TRUE, FALSE, "EXITEVT");
    *g_hEventIsDead   = CreateEventA(NULL, TRUE, FALSE, "ISDEADEVT");
    *g_hEventIsPaused = CreateEventA(NULL, TRUE, FALSE, "ISPAUSEDEVT");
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

void GAM_PC_fn_vEngineEventControl(unsigned short uwCmd);

#ifndef USE_SDL
/* 0x00401550 */
void GAM_PC_fn_vSignalEngineAndPostQuit(void)
{

    unsigned long *p_ulPausePending = &GAM_PC_g_ulPausePending;

    DWORD ulWait;

    *p_ulPausePending = 0;
    SND_fn_vReleaseDriverSound();
    GAM_PC_fn_vEngineEventControl(1);
    ulWait = WaitForSingleObject(*g_hEventIsDead, 0);
    if (ulWait == WAIT_OBJECT_0)
    {
        PostMessageA((HWND)(*g_hWnd), WM_QUIT, 0, 0);
    }
}

/* 0x00401d40 */
void GAM_PC_fn_vKillEngineThreadAfterExit(void)
{
    WaitForSingleObject(*g_hEventIsDead, INFINITE);
    TerminateThread(GAM_PC_g_hEngineThread, 0);
}

/* 0x004e0d94 */
void GAM_PC_fn_vResumeEngineThread(void)
{
    GAM_PC_fn_vEngineEventControl(2);
    ResumeThread       (GAM_PC_g_hEngineThread);
    WaitForSingleObject(*g_hEventIsPaused, 200);
}

/* 0x004e0d88 */
void GAM_PC_fn_vEngineEventControl(unsigned short uwCmd)
{
    switch (uwCmd)
    {
        case 1:
            ResetEvent(*g_hEventExeFrame);
            SetEvent  (*g_hEventExit);
            break;
        case 2:
            ResetEvent(*g_hEventExeFrame);
            break;
        case 3:
            SetEvent  (*g_hEventExeFrame);
            break;
        case 4:
            PulseEvent(*g_hEventExeFrame);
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
            PostMessageA((HWND)(*g_hWnd), WM_USER, 0x24, 0);
            break;
        case 0x25:
            PostMessageA((HWND)(*g_hWnd), WM_USER, 0x25, 0);
            break;
    }
}
#endif /* USE_SDL */

unsigned long GAM_PC_fn_vDispatchWmActivate(void);
#ifndef USE_SDL
unsigned long __cdecl GAM_PC_fn_vEnterPauseOnDeactivate(int param_1)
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

    if (param_1 != 0 && ulPauseFlag != 0)
    {
        GAM_PC_fn_vDispatchWmActivate();
    }

    hWnd = (HWND)(*g_hWnd);
    GAM_g_stEngineStructure.eInputMode = 1;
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
    unsigned char *p_bTitleOverride  = &GAM_g_stEngineStructure.eInputMode;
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

unsigned long __cdecl GAM_PC_fn_vHandleActivateEnterFullScreen(int param_1)
{
    if (WaitForSingleObject(*g_hSemDraw, 500) == WAIT_TIMEOUT)
    {
        return 0;
    }

    if ((char)GLI_fn_cWindowedModeIsOptimized())
    {
        GAM_PC_fn_vSetDisplaySize(0x140, 200);
    }

    if (GLD_bSetFullScreenModeForDevice(*p_hDevice,
                                    GAM_PC_fn_ulGetDisplayWidth(),
                                    GAM_PC_fn_ulGetDisplayHeight(),
                                    0x10,
                                    (HWND)(*g_hWnd)) != 0)
    {
        if (GLD_bSwapDeviceMode(*p_hDevice, param_1) != 0)
        {
            GAM_PC_g_ulPauseFlag = 0;
            if ((unsigned char)GAM_fn_ucGetEngineMode() != E_EM_ModeStoppingProgram)
            {
                GAM_fn_vActualizeAllGameViewportSize();
            }
            ReleaseSemaphore(*g_hSemDraw, 1, NULL);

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
    ReleaseSemaphore(*g_hSemDraw, 1, NULL);
    return 0;
}

/* 0x00401910 */
unsigned long __cdecl GAM_PC_fn_vHandleActivateExitToWindowed(int param_1)
{
    if (WaitForSingleObject(*g_hSemDraw, 500) == WAIT_TIMEOUT)
    {
        return 0;
    }

    GAM_PC_fn_vSetDisplaySize(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());

    if (GLD_bSetFullScreenModeForDevice(*p_hDevice,
                                    GAM_PC_fn_ulGetDisplayWidth(),
                                    GAM_PC_fn_ulGetDisplayHeight(),
                                    0x10,
                                    (HWND)(*g_hWnd)) != 0)
    {
        if (GLD_bSwapToWindowedMode(*p_hDevice, param_1) != 0)
        {
            if ((unsigned char)GAM_fn_ucGetEngineMode() != E_EM_ModeStoppingProgram)
            {
                GAM_fn_vActualizeAllGameViewportSize();
            }
            ReleaseSemaphore(*g_hSemDraw, 1, NULL);
            if ((unsigned char)GAM_fn_ucGetEngineMode() != E_EM_ModePlaying)
            {
                GLI_PC_fn_vShowProgressUiIfOverlay();
            }
            GAM_PC_g_ulPauseFlag = 1;
            return 1;
        }
    }

    ReleaseSemaphore(*g_hSemDraw, 1, NULL);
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
        GAM_g_stEngineStructure.eInputMode = 1;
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

    if (WaitForSingleObject(*g_hSemDraw, 500) == WAIT_OBJECT_0)
    {
        GLI_PC_fn_bApplyDeferredMode();
        GAM_PC_fn_vSetDisplaySize(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());
        ReleaseSemaphore(*g_hSemDraw, 1, NULL);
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
    GLD_bReleaseViewportAndDevice(*p_hDevice,
                                  *p_hViewport);
    FUN_00404540();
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

        case 0x24:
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
        case 0xB:
            break;

        case 4:
        case 5:
            if (GAM_PC_g_ulPausePending != 0 &&
                GAM_PC_g_hEngineThread != INVALID_HANDLE_VALUE)
            {
                WaitForSingleObject(*g_hSemDraw, INFINITE);
                SND_fn_vPauseSound();
                SuspendThread(GAM_PC_g_hEngineThread);
                ReleaseSemaphore(*g_hSemDraw, 1, NULL);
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
int GAM_PC_fn_lDispatchAppMessage(MSG *p_msg);
#endif
void GAM_PC_fn_vFreeMmgTableAndHelperDll(void);
int GAM_fn_bCreateMainWindow(HINSTANCE hInstance, int iShowCmd);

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
    GetWindowsDirectoryA(szIniPath, 0x104);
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
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        return -1;
    }

    if (GAM_PC_fn_bInitDisplayAndSync() == 0)
    {
        return -1;
    }

    /* 0x401EB7 */
    *g_hInstance = hInstance;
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
LRESULT CALLBACK GAM_fn_WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
#endif
int __cdecl fn_bCreateMainDisplayScreen(void);

#ifndef USE_SDL
/* 0x00402150 */
int GAM_fn_bCreateMainWindow(HINSTANCE hInstance, int iShowCmd)
{
    WNDCLASSA wc;
    ATOM      atomClass;
    int       iCxFixedFrame, iCyFixedFrame, iCyCaption;
    HWND      hWnd;

    wc.style         = 0x3003;
    wc.lpfnWndProc   = GAM_fn_WndProc;
    wc.cbClsExtra    = 0;
    wc.cbWndExtra    = 0;
    wc.hInstance     = hInstance;
#ifdef RAYMAN2_WINDOW_ICON
    /* the exe's icon group 1 (taskbar, title bar) instead of the system one; DEVIATIONS 12 */
    wc.hIcon         = LoadIconA(hInstance, (LPCSTR)1);
#else
    wc.hIcon         = LoadIconA(NULL, (LPCSTR)0x7F00);
#endif /* RAYMAN2_WINDOW_ICON */
    wc.hCursor       = LoadCursorA(NULL, (LPCSTR)0x7F00);
    wc.hbrBackground = (HBRUSH)6;
    wc.lpszMenuName  = NULL;
    wc.lpszClassName = GAM_PC_SZ_WNDCLASS;  /* 0x0049F0A0 */

    atomClass = RegisterClassA(&wc);
    if (atomClass == 0)
    {
        return 0;
    }

    iCxFixedFrame = GetSystemMetrics(0x20  );
    iCyFixedFrame = GetSystemMetrics(0x21  );
    iCyCaption    = GetSystemMetrics(4     );

    hWnd = CreateWindowExA(
        0,
        GAM_PC_SZ_WNDCLASS,  /* 0x0049F0A0 */
        GAM_PC_SZ_WNDCLASS,
        0x80CF0000UL,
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
    unsigned long *const p_ulHwndGoneFlag    = &GAM_PC_g_ulHwndGoneFlag;  /* 0x004a6aa8 */

    GLD_tdstDeviceAttributes stDevAttrib;
    GLD_tdstViewportAttributes stVpAttrib;
#ifndef USE_SDL
    RECT           rect;
#endif /* USE_SDL */

    if (GLI_PC_bInitDisplayModes() == 0)
        exit(-1);
    if (GLI_fn_lChooseDisplayMode() == 0)
        exit(-1);

    /* 0x422080 */
    GAM_PC_fn_vSetDisplaySize(GLI_fn_lDisplayModeWidth(), GLI_fn_lDisplayModeHeight());

    GAM_PC_fn_vSetDisplayFullScreen(GLI_fn_lIsFullScreenMode());

#ifndef USE_SDL
    /* the rectangle is not read; the SDL window has no Win32 client area to ask */
    GetClientRect((HWND)*g_hWnd, &rect);
#endif /* USE_SDL */

    stDevAttrib.bFullScreen         = (*p_ulHwndGoneFlag == 0);
    stDevAttrib.dwFullScreenModeX   = GAM_PC_fn_ulGetDisplayWidth();
    stDevAttrib.dwFullScreenModeY   = GAM_PC_fn_ulGetDisplayHeight();
    stDevAttrib.hFullScreenModeWnd  = (HWND)*g_hWnd;
    stDevAttrib.hNormalModeWnd      = (HWND)*g_hWnd;
    stDevAttrib.dwFullScreenModeBpp = 0x10;
    stDevAttrib.uiTypeDriver        = 10;

    if (GLD_bCreateDevice(&stDevAttrib, p_hDevice) == 0)
        return 0;

    stVpAttrib.dwClipRightInPerMille  = 1000;
    stVpAttrib.dwClipBottomInPerMille = 1000;
    stVpAttrib.dwClipLeftInPerMille   = 0;
    stVpAttrib.dwClipTopInPerMille    = 0;
    stVpAttrib.dwWidthInPercent       = 100;
    stVpAttrib.dwHeightInPercent      = 100;
    stVpAttrib.iOffsetPosX            = 0;
    stVpAttrib.iOffsetPosY            = 0;

    if (GLD_bCreateViewport((unsigned long)(unsigned short)*p_hDevice, &stVpAttrib, p_hViewport) == 0)
        return 0;

    if (GLD_bGiveSpecificAttributesToViewport((unsigned long)(unsigned short)*p_hDevice,
                                              (unsigned short)*p_hViewport,
                                              p_ulSpecificAttribs) == 0)
        return 0;

    if (*p_ulSpecificAttribs != 0)
        GLI_xAdjustCameraToViewport((unsigned long)(unsigned short)*p_hDevice,
                                    (unsigned short)*p_hViewport,
                                    (struct GLI_tdstCamera_ *)*p_ulSpecificAttribs);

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
        if (uMsg == 0x10)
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
        if (uMsg == 0x1F)
        {
            iReturnFromHandler = GAM_PC_fn_vEnterPauseOnDeactivate(1);
            iHandled = iReturnFromHandler;
        }
        else if (uMsg == 0x1C)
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
        if (uMsg == 0x48)
        {
            iReturnFromHandler =
                GAM_PC_fn_vHandleWmPowerBroadcast(wParam, lParam, &lResult);
            iHandled = iReturnFromHandler;
        }
        else if (uMsg == 0x24)
        {
            int iScreenWidth = GetSystemMetrics(SM_CXFULLSCREEN);
            MINMAXINFO *p_stMinMax = (MINMAXINFO *)lParam;
            if (p_stMinMax->ptMinTrackSize.x < 0x32)
            {
                p_stMinMax->ptMinTrackSize.x = 0x32;
            }
            p_stMinMax->ptMinTrackSize.y = iScreenWidth + 0x32;
            lResult = 0;
            iHandled = 0;
        }
    }
    else if (uMsg < 0xA1)
    {
        if (uMsg == 0xA0)
        {
            if (GAM_PC_g_ulPausePending != 0
                && GAM_PC_g_ulPauseFlag != 0)
            {
                iHandled = 1;
                lResult = 0;
            }
        }
        else if (uMsg == 0x86)
        {
            iHandled = 0;
        }
    }
    else if (uMsg < 0x105)
    {
        if (uMsg == 0x104)
        {
            if (wParam == 0xD)
            {
                IPT_fn_vResetInputEntry();   /* 0x42e090 */
                IPT_PC_fn_vDesactivateAllEntryElements();
            }
            else if (wParam == 0x12
                     && GAM_PC_g_ulPausePending != 0
                     && GAM_PC_g_ulPauseFlag != 0)
            {
                iHandled = 1;
                lResult = 0;
            }
        }
        else if (uMsg >= 0xA1 && uMsg <= 0xA9
                 && GAM_PC_g_ulPausePending != 0
                 && GAM_PC_g_ulPauseFlag != 0)
        {
            iReturnFromHandler = GAM_PC_fn_vEnterPauseOnDeactivate(1);
            iHandled = iReturnFromHandler;
        }
    }
    else if (uMsg < 0x113)
    {
        if (uMsg == 0x112)
        {
            if (wParam < 0xF011)
            {
                if (wParam != 0xF010 && wParam != 0xF000)
                {

                }
            }
            else if (wParam < 0xF061)
            {
                if (wParam == 0xF060)
                {
                    PostMessageA((HWND)*g_hWnd, 2  , 0, 0);
                    iHandled = 1;
                    lResult = 1;
                }
                else if (wParam == 0xF020)
                {
                    iReturnFromHandler = GAM_PC_fn_vEnterPauseOnDeactivate(1);
                    iHandled = iReturnFromHandler;
                }

            }
            else if (wParam == 0xF100)
            {

                if (GAM_PC_g_ulPausePending != 0
                    && GAM_PC_g_ulPauseFlag != 0)
                {
                    iHandled = 1;
                    lResult = 0;
                }
            }
            else if (wParam == 0xF140 || wParam == 0xF170)
            {

                iHandled = 1;
            }
        }
    }
    else
    {
        if (uMsg == 0x218)
        {
            iReturnFromHandler =
                GAM_PC_fn_vHandleWmPowerBroadcast(wParam, lParam, &lResult);
            iHandled = iReturnFromHandler;
        }
        else if (uMsg == 0x400)    /* 0x00402532 */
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
    case 0x001C:
        if (p_msg->wParam != 0)
            iRet = GAM_PC_fn_vRestoreEngineOnActivate();  /* 0x49B1D0 */
        else
            iRet = GAM_PC_fn_vEnterPauseOnDeactivate(1);
        break;
    case 0x0400:
        iRet = GAM_PC_fn_vDispatchWmUser(p_msg->wParam, p_msg->lParam);
        break;
    }
    return iRet;
}
#endif /* USE_SDL */

void __cdecl fn_vCreateFixViewPort(short _hDevice);
void fn_vCreateGameViewPortCamera(void);

void __cdecl fn_vCreateFixCamera(void);
